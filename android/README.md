# VIKI für Android

Status: Native IME-Architektur spezifiziert, keine App oder APK implementiert.
Angestrebtes Minimum: Android 9 / API 28.

| Verzeichnis | Geplante Verantwortung |
| --- | --- |
| app | Compose-Einstellungen, Berechtigungen, Keystore und DataStore |
| keyboard | InputMethodService, InputConnection und native Tastatur-View |
| layouts | Build-Anbindung der gemeinsamen deklarativen Layoutdaten |
| themes | Plattformabhängige Farben und Darstellung |
| tests | Spätere JVM-, Instrumentierungs- und IME-Tests |

## Build

Noch keine Gradle-Konfiguration oder Android-Manifeste vorhanden. Vor Phase 3
werden aktuelle stabile SDK-, Kotlin-, Compose-, Gradle- und Plugin-Versionen
gegen API 28 geprüft und festgeschrieben. Es wird keine ungetestete Build-
Kompatibilität behauptet. Quellen und offene Prüfung siehe
[docs/sources.md](../docs/sources.md).

## Tests

Im Repository-Stamm nach dem Setup aus der [Haupt-README](../README.md):

```sh
.venv/bin/python scripts/validate.py
.venv/bin/python -m unittest discover -s tests -v
```

Diese Tests prüfen gemeinsame Verträge, keine Android-Funktion. Spätere
Gerätetests müssen Passwortsperren, EditorInfo/InputType, Offline-Eingabe,
IME-Neustart und Feld-/App-Wechsel während laufender Transkription nachweisen.
Layouts werden aus `shared/layouts` eingebunden, nicht dupliziert.

## Installation

Noch keine APK vorhanden; keine Tastatur aktivierbar. Die spätere Anleitung
erläutert APK-Installation, Aktivierung als Eingabemethode, Wechsel zur vorherigen
Tastatur und bedarfsgerechte Mikrofonfreigabe. Kein Root oder Accessibility-
Service ist für die normale Eingabe vorgesehen. Kein gemeinsamer API-Schlüssel
wird im APK ausgeliefert.
