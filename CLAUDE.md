# Hinweise für Claude

## Projekt
CANboss-Firmware für STM32 (Protronic). Das Repository ist im Aufbau; Projektstruktur,
Toolchain und Build-Befehle werden hier ergänzt, sobald sie feststehen.

## Befehle
_Noch offen — z. B. Build, Flash-freie Prüfung (Größe/Map), Unit-Tests auf dem Host._

## Arbeiten über GitHub (AI Coding Agent: `@claude` = Claude, `@mistral` = Mistral)
- Antworte in Issues und PRs auf Deutsch.
- Nicht selbst committen oder pushen: Das übernimmt der Workflow `ai-agent.yml`
  (Branch `ai/issue-…` plus Pull Request bzw. Commit auf den PR-Branch); gemergt wird
  nach Review durch einen Menschen.
- Ist eine Anforderung unklar, ändere nichts und formuliere die Rückfragen in deiner
  Zusammenfassung, statt zu raten.
- Hardware ist im CI-Runner nicht verfügbar: nichts flashen, nichts auf Zielhardware
  testen. Im PR beschreiben, was auf dem Board zu prüfen ist.
- Keine generierten Dateien (z. B. STM32CubeMX-Code außerhalb der USER-CODE-Blöcke)
  von Hand umschreiben; Änderungen an `.ioc`-Konfigurationen nur, wenn das Issue es verlangt.
