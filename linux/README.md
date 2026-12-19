# VIKI für Linux

Status: Architektur und Schnittstellen definiert, keine native Anwendung
implementiert. Wayland ist primär, X11 ein zusätzliches geplantes Backend.

| Verzeichnis | Geplante Verantwortung |
| --- | --- |
| daemon | Rust-Sitzungsdienst und Sprachpipeline |
| cli | Rust-CLI `vikictl` |
| gui | Separater Qt-6/QML-Prozess für Einstellungen und Vorschau |
| backends | Capability-basierte Systemadapter |
| packaging | Spätere Benutzerinstallation und Pakete |
| tests | Spätere native und Desktop-Integrationstests |

## Build

Es gibt in Phase 1 noch kein Cargo-Workspace, keine GUI-Builddateien und kein
ausführbares `vikictl`. Rust-/Qt-Versionen und Buildbefehle werden mit dem
Linux-MVP festgelegt und anhand eines echten Builds dokumentiert.
Ein systemweiter Dienst oder Root-Installer wird hier nicht eingerichtet.

## Tests

Im Repository-Stamm sind die gemeinsamen Grundlagen bereits prüfbar:

```sh
.venv/bin/python scripts/validate.py
.venv/bin/python -m unittest discover -s tests -v
```

Einmaliges Setup steht in der [Haupt-README](../README.md). Native Tests werden
erst nach Implementierung ergänzt. Desktop-Probes, Audio und Texteingabe wurden
noch nicht getestet; siehe [Kompatibilitätsmatrix](../docs/compatibility.md).

## Installation

Noch keine Pakete oder installierbare Anwendung vorhanden. Keine udev-Regeln,
uinput-Rechte, Eingabegruppen oder Mikrofonberechtigungen pauschal vergeben.
Spätere Installationsschritte müssen das tatsächlich gewählte Backend und die
minimal erforderlichen Rechte erläutern.

Die [Backend-Verträge](../docs/interfaces.md) definieren die sichere Zielbindung,
Unicode-/Layoutbehandlung, CLI-Alternativen und Einschränkungen bei fehlender
Fokus-/Portal-/Tray-Unterstützung.
