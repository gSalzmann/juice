# Changelog

🇺🇸 English · 🇧🇷 [Português](#-português)

All notable changes to Juice. Versions follow [Semantic Versioning](https://semver.org/).

## [1.3.0] — 2026-12-10

### Added
- **Galaxy Buds: each earbud and the case** (Buds+ and later), read from the earbuds' own channel: one row with
  the earbud that runs out first, each earbud and the case in the status (optional, off by default; the channel
  is opened at most every 10 minutes). Tested with the Galaxy Buds2.

### Changed
- Logitech devices that only report "critical / low / good / full" show "full" as 90%, and 100% only when the
  charge is complete (it was 100% for the whole upper range) *(not tested yet)*.
- **AirPods and Beats** report their level in tens: the level shown is the middle of each range (35% for
  30–39%), as on PlayStation controllers, instead of its lower end *(not tested yet)*.

### Fixed
- **G933: the level now matches Logitech G HUB.** The headset reports its battery voltage, which was read with
  a generic curve: too low on battery (about 15% shown with more than half left, so the low battery warning
  came far too early) and too high on the charger (100% and the full charge notification at about 80%). It
  now has its own curves for battery, charging and the end of the charge.
- **G935, G733 and G533** had the same problem and also get their own curves: the G935 and G733 use the
  G933's (as HeadsetControl does), the G533 its own, from the maps published by g933-utils *(not tested yet)*.
- **Logitech mice that report their voltage** (feature `0x1001`): on the charger the level now stops at 99%
  until the mouse says the charge is complete; it reached 100%, and the full charge notification, well
  before that *(not tested yet)*.
- **Older Logitech devices** (feature `0x1000`) only report their level while discharging: on the charger
  they showed 0%, and a low battery warning when the charge completed. Now the last level stays while they
  charge, and a complete charge is 100% *(not tested yet)*.

### Tested
- G933 on the charger, against Logitech G HUB, from 66% to a complete charge (on battery not compared yet);
  Edifier W800BT (Bluetooth).

## [1.2.0] — 2026-11-25

### Added
- **PlayStation controllers** over Bluetooth: DualSense, DualSense Edge and DualShock 4 *(not tested yet)*.
- **AirPods and Beats** from their Bluetooth LE advertisements: one row with the earbud that runs out first,
  each earbud and the case in the status (optional, off by default; *not tested yet*).
- **Time left estimate** ("~2 days left") from how fast the level drops since the last charge.
- **Full charge notification** when a charging device reaches 100% (on by default).
- **One tray icon per device** (optional).
- **Portable mode**: a `juice.ini` next to `Juice.exe` is used instead of `%APPDATA%\Juice`.
- **Program icon** (the juice box) and version info in `Juice.exe`.
- Release builds by **GitHub Actions**, with `Juice.exe.sha256`; **winget** manifests.

### Changed
- **Settings** reorganized in sections (Devices, Icons, Refresh and warnings, General), following the Windows
  light/dark theme; the device list only has the names.
- JBL speakers are listened for ~5 s on each refresh (was ~2.5 s, which sometimes missed the speaker).

## [1.1.0] — 2026-11-24

### Added
- **JBL speakers** over Bluetooth LE (optional, off by default: *Settings → Read the battery of JBL speakers*).
  Tested with the JBL Flip 7.
- **Xbox Wireless Controller** over Bluetooth, from the battery report the controller sends by itself
  (4 steps: 10/40/70/100%, charging when on USB power).
- **Last known level** of disconnected devices, greyed out with how long ago it was read, kept across
  restarts (*Settings → Show the last level of disconnected devices*, on by default).
- **Remove a device** from the list: hover over a disconnected device and click **×**.
- New **speaker** and **controller** illustrations and tray icons.
- `probe.exe` also lists JBL speakers, Xbox controllers and the serial number of Logitech devices.

### Changed
- Each device's type is remembered, so an offline device keeps its icon (e.g. a headset that is turned off).
- Logitech devices are identified by their serial number: a mouse used on its dongle and on Bluetooth
  (like the G309) is a single row, and its Windows Bluetooth battery entry is merged into it.
- A paired device that is not connected only shows up after it connects at least once.

### Fixed
- Two Logitech receivers of the same model (e.g. two LIGHTSPEED dongles) shared the same device key, so
  one mouse hid the other.
- The name and type of a device that answers but has no battery reading (a headset turned off) are now
  kept.

### Tested
- Galaxy Buds2 and Galaxy Buds3 Pro (Bluetooth), G309 (LIGHTSPEED and Bluetooth), JBL Flip 7, Xbox One S
  controller.

## [1.0.0] — 2026-11-24

First release: battery of Logitech HID++ devices and Bluetooth headsets on the taskbar button (progress bar
and badge), compact window, tray icon when closed, low battery notification, lowest / fixed / rotating
device, English and Portuguese.

---

## 🇧🇷 Português

Todas as mudanças relevantes do Juice. As versões seguem o [Versionamento Semântico](https://semver.org/lang/pt-BR/).

## [1.3.0] — 10/12/2026

### Novidades
- **Galaxy Buds: cada fone e o estojo** (Buds+ e mais novos), pelo canal próprio dos fones: uma linha com o fone
  que acaba primeiro, cada fone e o estojo no status (opcional, desligado por padrão; o canal é aberto no máximo a
  cada 10 minutos). Testado com o Galaxy Buds2.

### Mudanças
- Dispositivos Logitech que só informam "crítico / baixo / bom / cheio" mostram "cheio" como 90%, e 100% só
  quando a carga termina (era 100% em toda a faixa de cima) *(ainda não testado)*.
- **AirPods e Beats** informam o nível em dezenas: o nível mostrado é o meio de cada faixa (35% para 30–39%),
  como nos controles PlayStation, em vez do início dela *(ainda não testado)*.

### Correções
- **G933: o nível agora bate com o Logitech G HUB.** O headset informa a tensão da bateria, que era lida com
  uma curva genérica: baixa demais na bateria (uns 15% com mais da metade sobrando, então o aviso de bateria
  fraca vinha cedo demais) e alta demais no carregador (100% e o aviso de carga completa com uns 80%). Agora
  ele tem curvas próprias para bateria, carga e fim da carga.
- **G935, G733 e G533** tinham o mesmo problema e também passam a ter curvas próprias: o G935 e o G733 usam as
  do G933 (como faz o HeadsetControl), o G533 as dele, dos mapas publicados pelo g933-utils *(ainda não
  testado)*.
- **Mouses Logitech que informam a tensão** (feature `0x1001`): no carregador o nível agora para em 99% até o
  mouse avisar que a carga terminou; ele chegava a 100%, e ao aviso de carga completa, bem antes disso
  *(ainda não testado)*.
- **Dispositivos Logitech mais antigos** (feature `0x1000`) só informam o nível enquanto descarregam: no
  carregador apareciam com 0%, e com aviso de bateria fraca quando a carga terminava. Agora o último nível
  fica enquanto carregam, e a carga completa vale 100% *(ainda não testado)*.

### Testado
- G933 no carregador, comparado com o Logitech G HUB, de 66% até a carga completa (na bateria ainda não
  comparado); Edifier W800BT (Bluetooth).

## [1.2.0] — 25/11/2026

### Novidades
- **Controles PlayStation** pelo Bluetooth: DualSense, DualSense Edge e DualShock 4 *(ainda não testado)*.
- **AirPods e Beats** pelos anúncios Bluetooth LE: uma linha com o fone que acaba primeiro, cada fone e o estojo
  no status (opcional, desligado por padrão; *ainda não testado*).
- **Estimativa de duração** ("~2 dias restantes") pela velocidade com que o nível cai desde a última carga.
- **Aviso de carga completa** quando um dispositivo carregando chega a 100% (ligado por padrão).
- **Um ícone na bandeja por dispositivo** (opcional).
- **Modo portátil**: um `juice.ini` ao lado do `Juice.exe` é usado no lugar de `%APPDATA%\Juice`.
- **Ícone do programa** (a caixinha de suco) e informações de versão no `Juice.exe`.
- Compilação das releases pelo **GitHub Actions**, com `Juice.exe.sha256`; manifestos do **winget**.

### Mudanças
- **Configurações** reorganizadas em seções (Dispositivos, Ícones, Atualização e avisos, Geral), seguindo o tema
  claro/escuro do Windows; a lista de dispositivos tem só os nomes.
- As caixas JBL são procuradas por ~5 s a cada atualização (antes ~2,5 s, que às vezes não achavam a caixa).

## [1.1.0] — 24/11/2026

### Novidades
- **Caixas de som JBL** pelo Bluetooth LE (opcional, desligado por padrão: *Configurações → Ler bateria de
  caixas de som JBL*). Testado com a JBL Flip 7.
- **Controle Xbox Wireless** pelo Bluetooth, a partir do relatório de bateria que o controle envia sozinho
  (4 níveis: 10/40/70/100%, carregando quando alimentado pelo USB).
- **Último nível conhecido** dos dispositivos desconectados, em cinza e com há quanto tempo foi lido, guardado
  entre reinícios (*Configurações → Mostrar o último nível de dispositivos desconectados*, ligado por padrão).
- **Remover um dispositivo** da lista: passe o mouse sobre um dispositivo desconectado e clique no **×**.
- Novas ilustrações e ícones da bandeja de **caixa de som** e **controle**.
- O `probe.exe` também lista caixas JBL, controles de Xbox e o número de série dos dispositivos Logitech.

### Mudanças
- O tipo de cada dispositivo é lembrado, então um dispositivo desconectado mantém o ícone (ex.: um headset
  desligado).
- Dispositivos Logitech são identificados pelo número de série: um mouse usado pelo dongle e pelo Bluetooth
  (como o G309) vira uma linha só, e a entrada de bateria Bluetooth do Windows é unificada a ele.
- Um dispositivo pareado mas não conectado só aparece depois de se conectar pelo menos uma vez.

### Correções
- Dois receptores Logitech do mesmo modelo (ex.: dois dongles LIGHTSPEED) usavam a mesma chave, e um mouse
  escondia o outro.
- Nome e tipo de um dispositivo que responde mas não tem leitura de bateria (headset desligado) agora são
  guardados.

### Testado
- Galaxy Buds2 e Galaxy Buds3 Pro (Bluetooth), G309 (LIGHTSPEED e Bluetooth), JBL Flip 7, controle do Xbox
  One S.

## [1.0.0] — 24/11/2026

Primeira versão: bateria de dispositivos Logitech HID++ e fones Bluetooth no botão da barra de tarefas (barra
de progresso e selo), janela compacta, ícone na bandeja ao fechar, aviso de bateria baixa, dispositivo de menor
bateria / fixo / alternando, inglês e português.

[1.3.0]: https://github.com/gSalzmann/juice/releases/tag/v1.3.0
[1.2.0]: https://github.com/gSalzmann/juice/releases/tag/v1.2.0
[1.1.0]: https://github.com/gSalzmann/juice/releases/tag/v1.1.0
[1.0.0]: https://github.com/gSalzmann/juice/releases/tag/v1.0.0
