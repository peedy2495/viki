# Arbeitsregeln für VIKI

## Grundlage und Umfang

Für lokale Agenten gilt zusätzlich `/home/Peedy/Projects/skills/SKILL.md`, sofern
vorhanden; relative Verweise darin werden von dessen Verzeichnis aus aufgelöst.
Diese lokale Werkzeugkonfiguration ist keine Build-Voraussetzung für Mitwirkende.
Die Produktspezifikation ist `description.md`. Explizite aktuelle Benutzeraufträge
begrenzen den Umfang. Phase 2 ist beauftragt; keine weitere Phase ohne weiteren Auftrag beginnen.

## Projektregeln

- Architektur und Verträge: `ARCHITECTURE.md`, `docs/interfaces.md`,
  `docs/data-formats.md`, `shared/providers/SPEC.md`.
- Linux und Android sind eigenständige native Anwendungen; gemeinsame Daten
  liegen unter `shared/`. Kein Web-Frontend als Ersatz für die native Anwendung.
- Sicherheits- und Datenschutzgrenzen in `SECURITY.md` sind verbindlich.
- Niemals kostenpflichtige API-Aufrufe ohne ausdrückliche Freigabe. Automatische
  Tests nutzen synthetische Daten und Mock-Antworten ohne Netzwerk.
- Keine Geheimnisse, echten Aufnahmen, Transkripte oder persönlichen Eingaben
  versionieren. Keine Textinhalte in Diagnoseausgaben.
- Änderungen an Datenformaten erfordern versionierte Schemas und passende
  positive/negative Testvektoren; keine stillen Hauptversionsmigrationen.
- Neue JSON-Katalogdaten in `shared/testdata/manifest.json` aufnehmen.
- Fortschritt in ROADMAP.md, abgeschlossene Änderungen in CHANGELOG.md festhalten.
  Geplantes, Implementiertes und Getestetes in der Kompatibilitätsmatrix unterscheiden.

## Prüfungen

Nach einmaliger Installation von `requirements-dev.txt`:

```sh
python3 scripts/validate.py
python3 -m unittest discover -s tests -v
git diff --check
```

Mit einer virtuellen Umgebung entsprechend `.venv/bin/python` verwenden.
Plattformspezifische Build-/Test-/Installationsanleitungen stehen unter
`linux/README.md` und `android/README.md`. Der Linux-Workspace ist buildbar; ergänzend cargo fmt, clippy, cargo test und
den isolierten D-Bus-Smoke-Test ausführen. Android ist noch nicht buildbar.
Keine nicht ausgeführten Plattformtests als bestanden melden.
