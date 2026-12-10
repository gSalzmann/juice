#include "devices.h"

#include <algorithm>
#include <memory>

namespace {

constexpr ULONGLONG SLEEP_GRACE_MS = 60ull * 60 * 1000;  // keep a sleeping device visible for 1h

Kind KindFromHidpp(int t) {
    switch (t) {
        case 0: case 2:         return Kind::Keyboard;
        case 3: case 4: case 5: return Kind::Mouse;
        case 8:                 return Kind::Headset;
        default:                return Kind::Other;
    }
}

Kind KindFromBt(int major, int minor) {
    if (major == 4)                                   // audio/video: loudspeaker, portable audio, hi-fi
        return minor == 5 || minor == 7 || minor == 10 ? Kind::Speaker : Kind::Headset;
    if (major == 5) {                                 // peripheral
        int sub = (minor >> 4) & 3;
        if (sub == 2) return Kind::Mouse;
        if (sub == 1 || sub == 3) return Kind::Keyboard;
        if ((minor & 0x0F) == 2) return Kind::Gamepad;
    }
    return Kind::Other;
}

// Kind names stored in the ini ([kinds] section); Other is never stored.
const wchar_t* const KIND_NAMES[] = { L"mouse", L"keyboard", L"headset", L"speaker", L"gamepad" };   // Kind order
constexpr int KIND_COUNT = sizeof(KIND_NAMES) / sizeof(KIND_NAMES[0]);

struct ThreadArgs { HWND hwnd; UINT msg; bool jbl, apple, galaxy; };

DWORD WINAPI ScanThread(LPVOID p) {
    std::unique_ptr<ThreadArgs> a((ThreadArgs*)p);
    auto* r = new ScanResult;
    r->hid = HidppScan();
    r->bt  = BtBatteryScan(nullptr, a->galaxy);
    if (a->jbl || a->apple) r->ble = BleScan(a->jbl, a->apple);
    if (!PostMessageW(a->hwnd, a->msg, 0, (LPARAM)r)) delete r;
    return 0;
}

}  // namespace

bool IsPadKey(const std::wstring& key) { return key.rfind(L"xbox:", 0) == 0 || key.rfind(L"ps:", 0) == 0; }

Device* DeviceManager::Find(const std::wstring& key) {
    for (auto& d : devices_) if (d.key == key) return &d;
    return nullptr;
}

Device& DeviceManager::FindOrAdd(const std::wstring& key) {
    if (Device* d = Find(key)) return *d;
    Device d;
    d.key = key;
    auto it = cfg_.known.find(key);
    if (it != cfg_.known.end()) d.name = it->second;
    d.kind = KnownKind(key);
    devices_.push_back(d);
    return devices_.back();
}

bool DeviceManager::IsHidden(const std::wstring& key) const {
    auto it = cfg_.hidden.find(key);
    return it != cfg_.hidden.end() && it->second;
}

bool DeviceManager::Adopt(const std::wstring& from, const std::wstring& to) {
    bool changed = false;
    auto move = [&](auto& m) {
        auto it = m.find(from);
        if (it == m.end()) return;
        if (m.find(to) == m.end()) m[to] = it->second;
        m.erase(it);
        changed = true;
    };
    move(cfg_.known);
    move(cfg_.kinds);
    move(cfg_.hidden);
    move(cfg_.last);
    move(cfg_.drain);
    if (cfg_.barDevice == from) { cfg_.barDevice = to; changed = true; }
    devices_.erase(std::remove_if(devices_.begin(), devices_.end(),
                                  [&](const Device& d) { return d.key == from; }), devices_.end());
    return changed;
}

void DeviceManager::Forget(const std::wstring& key) {
    cfg_.known.erase(key);
    cfg_.kinds.erase(key);
    cfg_.hidden.erase(key);
    cfg_.last.erase(key);
    cfg_.drain.erase(key);
    if (cfg_.barDevice == key) cfg_.barDevice.clear();
    for (auto* m : { &cfg_.slots, &cfg_.aliases })
        for (auto it = m->begin(); it != m->end();)
            it = it->first == key || it->second == key ? m->erase(it) : std::next(it);
    devices_.erase(std::remove_if(devices_.begin(), devices_.end(),
                                  [&](const Device& d) { return d.key == key; }), devices_.end());
    cfg_.Save();
}

long long UnixNow() {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    return (long long)((((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime) / 10000000ull) - 11644473600ll;
}

bool DeviceManager::RecordLast() {
    if (!keepLast) return false;
    bool save = false;
    const ULONGLONG tick = GetTickCount64();
    for (auto& d : devices_) {
        if (d.present && d.percent >= 0 && d.lastGood) {
            const long long when = UnixNow() - (long long)((tick - d.lastGood) / 1000);
            std::wstring& e = cfg_.last[d.key];
            // Saved on every level change; the time alone only goes to disk when the device leaves.
            if (e.empty() || _wtoi(e.c_str()) != d.percent) save = true;
            e = std::to_wstring(d.percent) + L"," + std::to_wstring(when);

            // Start of the current discharge: reset when charging or when the level went up (charged
            // elsewhere); a small rise is reading noise (voltage-based levels wobble).
            auto it = cfg_.drain.find(d.key);
            if (d.charging) {
                if (it != cfg_.drain.end()) { cfg_.drain.erase(it); save = true; }
            } else if (it == cfg_.drain.end() || d.percent > _wtoi(it->second.c_str()) + 3) {
                cfg_.drain[d.key] = e;
                save = true;
            }
        }
        if (d.wasPresent && !d.present) save = true;
        d.wasPresent = d.present;
    }
    return save;
}

bool DeviceManager::TimeLeft(const Device& d, long long& seconds) const {
    if (d.charging || d.percent < 0) return false;
    auto it = cfg_.drain.find(d.key);
    if (it == cfg_.drain.end()) return false;
    const wchar_t* comma = wcschr(it->second.c_str(), L',');
    if (!comma) return false;
    const int startPct = _wtoi(it->second.c_str());
    const long long startTime = _wtoi64(comma + 1);
    const long long elapsed = UnixNow() - (long long)((GetTickCount64() - d.lastGood) / 1000) - startTime;
    const int drop = startPct - d.percent;
    if (drop < 5 || elapsed < 30 * 60) return false;   // too little to tell
    seconds = (long long)d.percent * elapsed / drop;
    return true;
}

bool DeviceManager::LastKnown(const std::wstring& key, int& percent, long long& unixTime) const {
    auto it = cfg_.last.find(key);
    if (it == cfg_.last.end() || it->second.empty()) return false;
    const wchar_t* s = it->second.c_str();
    const wchar_t* comma = wcschr(s, L',');
    if (!comma) return false;
    percent = _wtoi(s);
    unixTime = _wtoi64(comma + 1);
    return percent >= 0 && percent <= 100;
}

Kind DeviceManager::KnownKind(const std::wstring& key) const {
    auto it = cfg_.kinds.find(key);
    if (it != cfg_.kinds.end())
        for (int i = 0; i < KIND_COUNT; i++) if (it->second == KIND_NAMES[i]) return (Kind)i;
    return Kind::Other;
}

void DeviceManager::StartScan(HWND notify, UINT msg) {
    notify_ = notify;
    msg_ = msg;
    if (scanning_) { rescan_ = true; return; }
    scanning_ = true;
    auto* args = new ThreadArgs{ notify, msg, cfg_.jbl, cfg_.apple, cfg_.galaxy };
    HANDLE t = CreateThread(nullptr, 256 * 1024, ScanThread, args, STACK_SIZE_PARAM_IS_A_RESERVATION, nullptr);
    if (t) CloseHandle(t);
    else { delete args; scanning_ = false; }
}

void DeviceManager::OnScanDone(ScanResult* raw) {
    std::unique_ptr<ScanResult> r(raw);
    scanning_ = false;
    const ULONGLONG now = GetTickCount64();
    std::vector<std::wstring> seen;
    bool knownChanged = false;

    auto remember = [&](Device& d) {
        if (!d.name.empty() && cfg_.known[d.key] != d.name) { cfg_.known[d.key] = d.name; knownChanged = true; }
        if (d.kind != Kind::Other && cfg_.kinds[d.key] != KIND_NAMES[(int)d.kind]) {
            cfg_.kinds[d.key] = KIND_NAMES[(int)d.kind];
            knownChanged = true;
        }
    };

    // A device is keyed by its serial when it reports one, so the same mouse is one row whether it is
    // on its dongle or on Bluetooth, and two dongles of the same model never mix their devices up.
    // A slot that does not answer (asleep) is resolved through the serial last seen there.
    auto idOf = [&](const HidppDeviceInfo& h) -> std::wstring {
        if (!h.unit.empty()) {
            if (cfg_.slots[h.key] != h.unit) { cfg_.slots[h.key] = h.unit; knownChanged = true; }
            if (h.key != h.unit && Adopt(h.key, h.unit)) knownChanged = true;
            // Receiver keys before 1.1 had no receiver hash ("hidpp:C547:1"); take that entry over only
            // if it carries this device's name, since two dongles of the same model shared it.
            if (std::count(h.key.begin(), h.key.end(), L':') == 3) {
                std::wstring legacy = h.key.substr(0, h.key.rfind(L':'));
                auto it = cfg_.known.find(legacy);
                if (it != cfg_.known.end() && it->second == h.name && Adopt(legacy, h.unit)) knownChanged = true;
            }
            // The Bluetooth entry of the same physical device (BLE mice) shares the container id.
            if (!h.container.empty())
                for (auto& b : r->bt)
                    if (b.key == L"bt:" + h.container && cfg_.aliases[b.key] != h.unit) {
                        cfg_.aliases[b.key] = h.unit;
                        Adopt(b.key, h.unit);
                        knownChanged = true;
                    }
            return h.unit;
        }
        auto it = cfg_.slots.find(h.key);
        return it != cfg_.slots.end() && !it->second.empty() ? it->second : h.key;
    };

    // Answers first: an asleep dongle slot must not override the same mouse answering over Bluetooth.
    std::vector<const HidppDeviceInfo*> order;
    for (auto& h : r->hid) if (h.online && h.battery.percent >= 0) order.push_back(&h);
    for (auto& h : r->hid) if (!(h.online && h.battery.percent >= 0)) order.push_back(&h);
    std::vector<std::wstring> answered, chargingNoLevel;
    auto in = [](const std::vector<std::wstring>& v, const std::wstring& k) {
        return std::find(v.begin(), v.end(), k) != v.end();
    };

    for (const HidppDeviceInfo* hp : order) {
        const HidppDeviceInfo& h = *hp;
        std::wstring id = idOf(h);
        if (in(answered, id)) continue;
        // A slot never seen answering has no name to show; wait until it wakes up.
        if (!Find(id) && cfg_.known.find(id) == cfg_.known.end() && !(h.online && h.battery.percent >= 0)) continue;
        Device& d = FindOrAdd(id);
        seen.push_back(id);
        d.asleep = false;
        // Name and type come from the device even when its battery cannot be read (headset turned off).
        if (h.online && !h.name.empty()) d.name = h.name;
        if (Kind k = KindFromHidpp(h.deviceType); h.online && k != Kind::Other) d.kind = k;
        if (h.online && h.battery.percent >= 0) {
            d.percent = h.battery.percent;
            d.charging = h.battery.charging;
            d.lastGood = now;
            d.present = true;
            answered.push_back(id);
        } else if (h.online && h.battery.levelUnknown) {
            // It answered but cannot tell its level now (older Logitech devices while charging): the last
            // level stays, with the charging state it reports. While it charges that can be the level
            // saved by a previous run, which is all there is if Juice started after the cable went in.
            int saved;
            long long when;
            if (d.percent < 0 && h.battery.charging && LastKnown(id, saved, when)) d.percent = saved;
            d.present = d.percent >= 0 && (h.battery.charging || d.lastGood);
            d.charging = h.battery.charging;
            if (d.charging) chargingNoLevel.push_back(id);
        } else if (h.noResponse) {
            d.present = d.lastGood && now - d.lastGood < SLEEP_GRACE_MS;
            d.asleep = d.present;
        } else {
            d.present = false;
        }
        remember(d);
    }
    for (auto& b : r->bt) {
        if (auto al = cfg_.aliases.find(b.key); al != cfg_.aliases.end() && !al->second.empty()) {
            // Same device as a HID++ one: HID++ wins (it knows the charging state); the Windows
            // Bluetooth value only fills in when HID++ did not read it this time.
            if (in(answered, al->second) || !b.connected || b.percent < 0) continue;
            Device& d = FindOrAdd(al->second);
            seen.push_back(d.key);
            d.asleep = false;
            d.present = true;
            d.percent = b.percent;
            d.charging = in(chargingNoLevel, d.key);   // HID++ may still have told that it is charging
            d.lastGood = now;
            continue;
        }
        // Paired but not connected, and not in the list (never seen or forgotten): wait until it connects.
        if (!Find(b.key) && cfg_.known.find(b.key) == cfg_.known.end() && !(b.connected && b.percent >= 0)) continue;
        Device& d = FindOrAdd(b.key);
        seen.push_back(b.key);
        if (!b.name.empty()) d.name = b.name;
        if (Kind k = KindFromBt(b.majorClass, b.minorClass); k != Kind::Other) d.kind = k;
        d.asleep = false;
        d.present = b.connected && b.percent >= 0;
        if (d.present) { d.percent = b.percent; d.charging = b.charging; d.lastGood = now; }
        for (int i = 0; i < 3; ++i) { d.parts[i] = b.parts[i]; d.partCharging[i] = b.partCharging[i]; }
        remember(d);
    }
    for (auto& j : r->ble) {   // JBL speakers and Apple earbuds
        Device& d = FindOrAdd(j.key);
        seen.push_back(j.key);
        if (!j.name.empty()) d.name = j.name;
        d.kind = j.speaker ? Kind::Speaker : Kind::Headset;
        d.asleep = false;
        d.present = j.percent >= 0;
        if (d.present) { d.percent = j.percent; d.charging = j.charging; d.lastGood = now; }
        for (int i = 0; i < 3; ++i) { d.parts[i] = j.parts[i]; d.partCharging[i] = j.partCharging[i]; }
        remember(d);
    }
    // Devices whose receiver/adapter disappeared entirely (or speakers not advertising: turned off).
    for (auto& d : devices_) {
        if (IsPadKey(d.key)) continue;   // MergePads
        bool found = false;
        for (auto& k : seen) if (k == d.key) { found = true; break; }
        if (!found) d.present = false;
    }

    MergePads();
    if (RecordLast()) knownChanged = true;
    if (knownChanged) cfg_.Save();
    if (rescan_) { rescan_ = false; StartScan(notify_, msg_); }
}

void DeviceManager::MergePads() {
    const std::vector<PadInfo> pads = PadsSnapshot();
    bool changed = false;
    for (auto& d : devices_)
        if (IsPadKey(d.key)) d.present = false;
    for (auto& x : pads) {
        if (x.percent < 0 && !Find(x.key) && cfg_.known.find(x.key) == cfg_.known.end()) continue;
        Device& d = FindOrAdd(x.key);
        d.name = x.name;
        d.kind = Kind::Gamepad;
        d.asleep = false;
        d.present = x.percent >= 0;     // connected but no report yet: shown once it arrives (~20 s)
        if (d.present) { d.percent = x.percent; d.charging = x.charging; d.lastGood = GetTickCount64(); }
        if (cfg_.known[d.key] != d.name) { cfg_.known[d.key] = d.name; changed = true; }
        if (cfg_.kinds[d.key] != L"gamepad") { cfg_.kinds[d.key] = L"gamepad"; changed = true; }
    }
    if (RecordLast()) changed = true;
    if (changed) cfg_.Save();
}

std::vector<std::pair<Device*, bool>> DeviceManager::TakeAlerts() {
    std::vector<std::pair<Device*, bool>> out;
    for (auto& d : devices_) {
        if (!d.present || d.percent < 0 || IsHidden(d.key)) continue;
        if (d.charging || d.percent > cfg_.lowThreshold + 5) d.lowNotified = false;
        if (cfg_.lowWarning && !d.charging && d.percent <= cfg_.lowThreshold && !d.lowNotified) {
            d.lowNotified = true;
            out.push_back({ &d, false });
        }
        // Full: some devices keep "charging" at 100%, others switch to "full" (not charging) on the
        // cable, so it is the end of a charge seen in this session.
        if (d.charging) d.chargeCycle = true;
        if (!d.charging && d.percent < 95) d.chargeCycle = d.fullNotified = false;
        if (cfg_.fullWarning && d.chargeCycle && d.percent >= 100 && !d.fullNotified) {
            d.fullNotified = true;
            out.push_back({ &d, true });
        }
    }
    return out;
}
