# LVGL-/CANopen-Demo für STM32H5F5J-DK

Demo mit Protronic-Branding für die Anzeigetexte (`meta.c` / `meta.h`) aus dem
[CANopenEditor](https://github.com/protronic/CANopenEditor): Das Board ist der Knoten
**Demo-IO** (Node-ID 16, Classic CAN, 500 kbit/s) des
[Demo-Netzwerks](https://github.com/protronic/CANopenEditor/tree/main/demo) und zeigt
und bedient sein Objektverzeichnis auf dem Display. Alle Texte zu
Objektverzeichniseinträgen (Bezeichnungen, Einheiten, Wertetexte, Hilfetexte) und die
Skalierung der Werte kommen aus den generierten Dateien. Die Regeln stehen in
[`AGENTS.md`](AGENTS.md) (Objektverzeichnis mit CANopenNode, aus `demo/AGENTS.md` des
CANopenEditors) und [`od/AGENTS.md`](od/AGENTS.md) (Texte, Zugriffsstufen, Menüs mit
LVGL, aus `demo/meta/AGENTS.md`), Stand `protronic-v4.2.3.15`; angepasst sind nur die
Verweise zwischen den Dateien und die Abschnitte „Regenerating“.

| Baustein | Quelle |
|---|---|
| Oberfläche | [protronic/lvgl](https://github.com/protronic/lvgl) (Stand `master`, meldet sich als 10.0.0-dev) |
| CANopen-Stack | [protronic/canopennode](https://github.com/protronic/canopennode) (CANopenNode v4) |
| CAN-Treiber | `CANopenNode_STM32` aus [protronic/CANopenSTM32](https://github.com/protronic/CANopenSTM32) (FDCAN über HAL) |
| Board | STM32H5F5J-DK (STM32H5F5LJ, Display 480 × 272, Touch) mit CAN-FD-Shield |
| HAL, BSP, CMSIS | [STM32CubeH5](https://github.com/STMicroelectronics/STM32CubeH5) |
| Toolchain | STM32CubeCLI (`cube`), GCC, CMake, Ninja |

## Bauen

```sh
cd demo/lvgl-canopen
cube bundle install --project --yes   # Toolchain laut .settings/
cube cmake --preset Debug             # lädt beim ersten Mal die Fremdquellen
cube cmake --build --preset Debug
```

Ergebnis: `build/Debug/lvgl-canopen-demo.elf` (dazu `.hex`, `.bin`, `.map`).

Die Fremdquellen liegen nicht im Repository. `cmake/dependencies.cmake` lädt sie beim
Konfigurieren mit festem Stand (Commit) nach `build/_deps`; dafür ist Netzzugang
nötig. Von STM32CubeH5 wird nur der benötigte Teil geholt (`cmake/fetch_stm32cubeh5.cmake`).

## Nativer Port (Linux, ohne Board)

`native/` baut dieselbe Demo für den PC: Oberfläche (`App/ui.c`), Prozessabbild
(`App/demo_io.c`) und Objektverzeichnis (`od/`) sind unverändert die der Firmware.
Ersetzt ist nur, was am Board hängt:

| Firmware | Nativer Port |
|---|---|
| `App/lv_port.c` (LTDC, Touch) | `native/lv_port_sdl.c`: SDL-Treiber von LVGL, Fenster 480 × 272, Maus als Touch |
| `App/app_canopen.c` (FDCAN, `CANopenNode_STM32`) | `native/app_canopen_linux.c`: SocketCAN mit [protronic/CANopenLinux](https://github.com/protronic/CANopenLinux) |
| BSP (LEDs, Taster USER) | `native/board_sim.c`: LEDs als Zeile auf der Konsole, Leertaste als Taster |
| `Core/Inc/lv_conf.h`, `CO_driver_custom.h` | `native/lv_conf.h` (bindet die der Firmware ein), `native/CO_driver_custom.h` |

Gebaut wird mit dem Compiler des Rechners, nicht mit `cube`; nötig sind CMake, Ninja,
GCC und SDL2 (Debian/Ubuntu: `libsdl2-dev`):

```sh
cd demo/lvgl-canopen
cmake -S native -B build/native -G Ninja   # lädt die Fremdquellen nach build/native/_deps
cmake --build build/native
```

Start mit einer SocketCAN-Schnittstelle (Vorgabe `can0`), zum Ausprobieren ohne
Hardware mit einem virtuellen Bus:

```sh
sudo modprobe vcan
sudo ip link add dev vcan0 type vcan
sudo ip link set up vcan0
build/native/lvgl-canopen-demo-native vcan0
candump vcan0                              # Heartbeat 0x710, TPDOs 0x190/0x290
cansend vcan0 210#010001000000             # RPDO: Ausgänge 1 und 3 ein
```

Bei einem echten CAN-Adapter legt die Schnittstelle die Bitrate fest
(`sudo ip link set can0 up type can bitrate 500000`); die Kopfzeile zeigt die Bitrate
des Demo-Netzwerks, nicht die der Schnittstelle. Fehlt die Schnittstelle, läuft die
Oberfläche ohne CAN weiter. Das Fenster zu schließen beendet das Programm.

## Flashen mit STM32CubeProgrammer

Ohne eigenen Build: [`release/lvgl-canopen-demo.bin`](release/lvgl-canopen-demo.bin) ist
der fertige Release-Stand (`cube cmake --preset Release`, `cube cmake --build --preset Release`).

1. Board über den ST-LINK-USB-Anschluss verbinden, im STM32CubeProgrammer „ST-LINK“
   wählen und „Connect“.
2. Unter „Erasing & Programming“ die `.bin` auswählen, **Start address `0x08000000`**,
   „Verify programming“ und „Run after programming“ setzen, „Start Programming“.

Auf der Kommandozeile:

```sh
STM32_Programmer_CLI -c port=SWD -w release/lvgl-canopen-demo.bin 0x08000000 -v -rst
```

Nach Änderungen am Code die Datei neu bauen und aus `build/Release/` nach `release/`
kopieren.

## CI und Releases

Der Workflow [`build.yml`](../../.github/workflows/build.yml) baut bei jedem Push auf
`main` und in Pull Requests die Firmware (Debug und Release) und den nativen Port. Die
Ergebnisse hängen als Artefakte am jeweiligen Lauf unter **Actions**.

Ein Release mit der Firmware (`.bin`, `.hex`, `.elf`, `SHA256SUMS.txt`) entsteht so:

- einen Tag `v…` pushen, z. B. `git tag v0.1.0 && git push origin v0.1.0`, oder
- **Actions → Build & Release → Run workflow** und bei „version“ z. B. `v0.1.0` eintragen.

Versionen mit Zusatz (`v0.1.0-rc1`) werden als Vorabversion markiert. Pull Requests, die
der AI-Agent anlegt, starten den Workflow nicht von selbst; dafür den PR einmal schließen
und wieder öffnen.

## Aufbau

| Ordner | Inhalt |
|---|---|
| `od/` | `demo_io.eds` (Objektverzeichnis) und `demo_io.xui` (Anzeigetexte) aus dem CANopenEditor, daraus **generiert**: `OD.c`, `OD.h`, `meta.c`, `meta.h`, `meta.json`, `meta_glyphs.txt`. Dazu der LVGL-Helfer `meta_lvgl.c/.h` (unverändert aus dem CANopenEditor), die Regeln `AGENTS.md` und `regenerate.sh` |
| `App/` | `ui.c` (Oberfläche), `ui_brand.h` (Markenfarben, Wortmarke), `ui_font_*.c` (generierte Schriften), `meta_lvgl_nomenu.c` (bindet `od/meta_lvgl.c` ohne Menüteil ein: der LVGL-Stand der Demo hat kein `lv_menu`), `lv_port.c` (Display und Touch), `app_canopen.c` (CANopen), `demo_io.c` (Prozessabbild) |
| `Core/` | `main.c`, Takt, Interrupts, `board_can.c/.h` (FDCAN, Pins, Bitrate), Konfiguration von HAL, BSP, LVGL und CANopenNode |
| `cmake/` | Toolchain-Datei und Laden der Fremdquellen |
| `native/` | nativer Port für Linux (SDL, SocketCAN), eigenes CMake-Projekt, siehe oben |
| `release/` | fertige Release-`.bin` für den STM32CubeProgrammer |

Generierte Dateien (`OD.*`, `meta.*`, `ui_font_*.c`) nicht von Hand ändern, sondern
EDS/XUI im CANopenEditor bearbeiten und neu erzeugen:

```sh
od/regenerate.sh /pfad/zu/EDSSharp.dll
```

Das Skript braucht `dotnet` (EDSSharp `protronic-v4.2.3.15` oder neuer; `EDSSharp.dll`
steckt in `EDSSharp-portable.zip` des Releases), `npx` (`lv_font_conv`) und einen konfigurierten Build-Ordner (Schriftdateien aus LVGL).

## Was die Demo tut

Das Board hat keine echten Ein- und Ausgänge für das Demo-IO, deshalb bildet
`App/demo_io.c` sie nach:

| Objekt | Verhalten |
|---|---|
| 0x2000 Digitale Ausgänge 1–4 | schalten LED1–LED4; bedienbar am Display und vom Master (RPDO 0x210) |
| 0x2002 Ausgangs-Bitmaske | folgt 0x2000 und umgekehrt (SDO) |
| 0x2003 Digitale Eingänge | D1 = Taster USER, D2–D4 = langsamer Zähler |
| 0x2001 Analoge Eingänge | Dreiecksignale ±1000, geglättet mit der Filterzeit 0x2103 |
| 0x2100 Temperatur | träge Strecke, Stellgröße ist der Sollwert 0x2101 |

Ohne CAN-Bus läuft die Oberfläche weiter; die Kopfzeile zeigt den Zustand des Knotens.

## Auf dem Board zu prüfen

Im CI wird nur gebaut. Auf Hardware ist noch nichts getestet.

1. **CAN-Pins:** `Core/Inc/board_can.h` nimmt FDCAN2 an PB12 (RX) und PB13 (TX) an.
   Das ist eine Annahme ohne Schaltplan von Board und Shield und muss an die Pins
   angepasst werden, auf denen das Shield CAN_RX/CAN_TX führt.
2. Display: Bild, Farben (RGB565) und Ausrichtung; Touch: Lage und Richtung der
   Koordinaten.
3. CAN: Heartbeat 0x710 (1 s) und TPDOs 0x190/0x290 bei 500 kbit/s; Ausgänge über
   RPDO 0x210 bzw. SDO schalten LEDs und Anzeige; Abschlusswiderstand am Shield.
4. Sprachwechsel de/en: alle Texte wechseln, Umlaute und „°“ erscheinen korrekt.
5. Markenfarben und Wortmarke in `App/ui_brand.h` sind Platzhalter.
