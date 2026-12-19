# VIKI – Voice-Integrated Keyboard Input

**Your voice is your keyboard.**

VIKI ist ein geplantes plattformübergreifendes Open-Source-Projekt für
systemweite Spracheingabe unter Linux und eine native Android-Tastatur mit
integrierter Spracherkennung.

Die verbindliche Projektbeschreibung mit Anforderungen und Entwicklungsphasen
steht in [description.md](description.md).

## Projektstatus

Phase 1 – Grundlagen ist abgeschlossen: Monorepository, Architektur,
Schnittstellen, versionierte Datenformate, Provider-Spezifikation und
Teststrategie mit ausführbarer Offline-Vertragsprüfung.

Phase 2 ist mit Entwicklungsrelease **0.0.1** begonnen: nativer Linux-Dienst,
CLI, Diagnose, PipeWire-Aufnahme und Transkription mit expliziter Terminalvorschau.
Automatische Texteingabe, Fokusadapter und Qt-GUI sind noch offen. Android und
die weiteren Ausbauphasen sind nicht begonnen.

[Downloads und Release-Dateien](https://github.com/peedy2495/viki/releases)
mit DEB, RPM, Quellarchiv und SHA-256-/SHA-512-Prüfsummen;
[Umfang und Einschränkungen von 0.0.1](docs/releases/0.0.1.md).

Die geplanten Phasen sind:

1. Grundlagen – abgeschlossen
2. Linux MVP – in Arbeit
3. Android MVP
4. Ausbau
5. Veröffentlichung

Weitere Phasen beginnen erst nach einem gesonderten Auftrag. Details stehen
in [ROADMAP.md](ROADMAP.md) und [CHANGELOG.md](CHANGELOG.md).

## Einstieg

- [Architektur](ARCHITECTURE.md) und [Schnittstellen](docs/interfaces.md)
- [Datenformate](docs/data-formats.md) und [Providervertrag](shared/providers/SPEC.md)
- [Teststrategie](docs/test-strategy.md) und [Kompatibilitätsmatrix](docs/compatibility.md)
- [Linux](linux/README.md) und [Android](android/README.md)
- [Sicherheit und Datenschutz](SECURITY.md)

## Grundlagen prüfen

Benötigt wird Python ab 3.11. Die Entwicklungsabhängigkeiten werden einmalig
installiert; die anschließenden Vertragsprüfungen benötigen kein Netzwerk,
keine Zugangsdaten und keinen API-Aufruf.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
.venv/bin/python scripts/validate.py
.venv/bin/python -m unittest discover -s tests -v
```

Die acht JSON-Schemas werden mit positiven und negativen synthetischen
Beispielen geprüft. Python ist kein Bestandteil der geplanten Anwendungen.
Die Verzeichnisstruktur entspricht der Spezifikation. Native Build-, Nutzungs-
und Testbefehle stehen in [linux/README.md](linux/README.md). GitHub Actions
baut und prüft Linux-Pakete; Android-Unterordner enthalten weiterhin Platzhalter.

## Lizenz

Eine Open-Source-Lizenz wurde noch nicht festgelegt.
