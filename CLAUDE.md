# Hinweise für Claude

## Projekt
CANboss-Firmware für STM32 (Protronic). Das Repository ist im Aufbau; Projektstruktur,
Toolchain und Build-Befehle werden hier ergänzt, sobald sie feststehen.

- `demo/lvgl-canopen/`: LVGL-/CANopen-Demo für STM32H5F5J-DK (eigenes CMake-Projekt mit
  eigener `.settings/`; die Befehle unten dort ausführen). Regeln für das Objektverzeichnis
  (`od/OD.c`, `od/OD.h`, CANopenNode) stehen in `demo/lvgl-canopen/AGENTS.md`, für Anzeigetexte,
  Zugriffsstufen und Menüs (`od/meta.c`, `od/meta.h`, `od/meta_lvgl.*`) in
  `demo/lvgl-canopen/od/AGENTS.md`; generierte Dateien
  in `od/` und `App/ui_font_*.c` nur über `od/regenerate.sh` erneuern. Fremdquellen
  (LVGL, CANopenNode, STM32CubeH5) lädt CMake beim Konfigurieren nach `build/_deps`.
  `native/` ist der native Port für Linux (SDL, SocketCAN) und wird ohne `cube` gebaut:
  `cmake -S native -B build/native -G Ninja`, `cmake --build build/native` (braucht `libsdl2-dev`).

## Befehle
Toolchain: **STM32CubeCLI** (`cube`), im Workflow vorinstalliert, entspricht der
VS-Code-Erweiterung „STM32Cube for VS Code“.
- Tools des Projekts holen: `cube bundle install --project --yes`
  (Versionen in `.settings/bundles.store.json` und `.settings/bundles-lock.store.json`;
  beide Dateien werden committet). Ohne `--yes` bricht `cube` im CI an der Lizenzabfrage ab.
- Neues Projekt: `cube bundle init --project <bundle> --yes`. Verfügbare Bundles u. a.
  `cmake`, `ninja`, `gnu-tools-for-stm32` (GCC), `gnu-gdb-for-stm32`, `st-arm-clang`
  (Liste: `cube bundle list-online`)
- Konfigurieren: `cube cmake --preset Debug`
- Bauen: `cube cmake --build --preset Debug`
- Kein Flashen und kein Debuggen auf Hardware im CI.
- CI: `.github/workflows/build.yml` baut Firmware (Debug, Release) und den nativen Port bei
  Push auf `main` und in Pull Requests. Releases legt ein Mensch an (Tag `v…` oder
  „Run workflow“ mit Version); dafür keine Binärdateien einchecken.

## Arbeiten über GitHub (AI Coding Agent: Labels `ai:claude`, `ai:claude-opus`, `ai:mistral`, `ai:mistral-large` bzw. Kommentar `@…`)
- Antworte in Issues und PRs auf Deutsch.
- Größere Aufträge in unabhängige Teilaufgaben zerlegen und diese parallel an Subagenten geben
  (`worker`, und wo vorhanden `worker-fast` für einfache Teile; verschiedene Dateien pro Worker);
  kleine Aufträge direkt erledigen.
- Nicht selbst committen oder pushen: Das übernimmt der Workflow `ai-agent.yml`
  (Branch `ai/issue-…` plus Pull Request bzw. Commit auf den PR-Branch); gemergt wird
  nach Review durch einen Menschen.
- Ist eine Anforderung unklar, ändere nichts und formuliere die Rückfragen in deiner
  Zusammenfassung, statt zu raten.
- Hardware ist im CI-Runner nicht verfügbar: nichts flashen, nichts auf Zielhardware
  testen. Im PR beschreiben, was auf dem Board zu prüfen ist.
- Keine generierten Dateien (z. B. STM32CubeMX-Code außerhalb der USER-CODE-Blöcke)
  von Hand umschreiben; Änderungen an `.ioc`-Konfigurationen nur, wenn das Issue es verlangt.
