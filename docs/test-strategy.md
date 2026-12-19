# Teststrategie und Phase-1-Abnahme

## Ausführbare Vertragsprüfungen

Setup und Befehle stehen in der [README](../README.md). Python und jsonschema
sind ausschließlich Entwicklungswerkzeuge; die Vertragsprüfung arbeitet nach
Installation ihrer Abhängigkeiten ohne Netz, API-Schlüssel, Mikrofon oder Geräte.
Positiv- und Negativfälle sind in `shared/testdata/manifest.json` vollständig
verzeichnet. Neue Katalogdaten ohne Manifest-Eintrag lassen die Prüfung scheitern.

Die Prüfungen umfassen:

- Alle acht Schemas sind gültige Draft-2020-12-Schemas; Referenzen werden lokal
  aufgelöst, Formatangaben einschließlich UUID geprüft.
- Alle Provider-, Profil-, Layout- und Vokabularbeispiele sind abgedeckt.
- Unbekannte Versionen/Felder, Geheimnisfelder, nicht explizite Aufnahmeanfragen,
  unsichere URLs, inkonsistente IDs und Layer-Verweise werden abgewiesen.
- Unicode inklusive Akzenten, Zeilenumbrüchen, griechischem Text und Emoji bleibt
  unverändert. RTL-/Kompositionsdaten sind darstellbar, noch keine IME-Implementierung.
- UI-/Layout-/Transkriptionssprache sind voneinander unabhängig.
- Der vollständige Testkorpus läuft mit blockierten Sockets und blockiertem DNS.
- Doppelte JSON-Schlüssel sowie NaN/Infinity werden abgelehnt.

Tests prüfen Datenverträge und Sicherheitsgrenzen; sie belegen keine funktionierende
Audioaufnahme, Texteingabe, Passworterkennung oder native Providerintegration.

## Prüfpyramide für die Folgephasen

| Ebene | Geplante Nachweise | Voraussetzung |
| --- | --- | --- |
| Gemeinsame Vertragsvektoren | Dieselben gültigen/ungültigen JSON-Fälle in Rust und Kotlin | Native Parser vorhanden |
| Zustandsmaschine | Start/Stop/Cancel, Race zwischen Ergebnis und Abbruch, keine doppelte Ausgabe | Linux-/Android-Sitzungskern |
| Provider-Vertrag | Lokaler Fake-Server; Feld-Allowlist, Fehler, Deadline, Größenlimit, Redirects, redigierte Logs | Nativer Adapter, kein echtes API-Konto |
| Linux-Backends | Deterministische Fake-Probes, Layoutwechsel, fehlende Portale/Berechtigungen, Tray-Ausfall | Implementierte Adapter |
| Linux-Systemtests | Frische Sitzungen je Desktop/Compositor, X11 separat; Unicode/AltGr/Dead Keys/Compose | VM oder Testgerät, explizite Mikrofon-/Ausgabefreigabe |
| Android-IME | InputType/EditorInfo, Passwortfelder, Feld-/App-Wechsel auch weg und zurück, IME-Prozessneustart | Emulator/Hardware ab API 28 |
| Offline/Datenschutz | Kein Netzwerk bei manueller Eingabe; keine Text-/Clipboard-/Passwortweitergabe; Export ohne Geheimnisse | Instrumentierung der nativen Anwendungen |
| UI/Zugänglichkeit | HiDPI, mehrere Monitore, TalkBack, Kontrast, Landscape, Tablet, RTL | Implementierte Oberfläche |
| Veröffentlichung | Pakete/APK, reproduzierbare Builds, CI und signierte Releases | Phase 5 |

Alle automatisierten Tests verwenden synthetisches Audio und synthetische Texte.
Produktivdaten oder echte Diktate werden nicht ins Repository übernommen.
Kostenpflichtige API-Tests laufen niemals automatisch. Ein späterer Live-Test
braucht ausdrückliche Freigabe und getrennte, nicht versionierte Zugangsdaten.

## Abnahmekriterien für Phase 1

1. Alle in description.md geforderten Verzeichnisse sind versioniert.
2. Verantwortlichkeiten, Technologiegrenzen, neun Backends, CLI-Vertrag,
   Kontextbindung und Zustandsübergänge sind dokumentiert.
3. Versionierte Datenformate mit sicheren Beispielen und negativen Fällen existieren.
4. Provider-Transport, Authentifizierung, Daten-Allowlist, Fehler und Abbruch
   sind eindeutig spezifiziert, ohne produktiven API-Aufruf.
5. Vertragsvalidator und Akzeptanztests laufen erfolgreich.
6. Kompatibilitätsmatrix, Plattformanleitungen, Sicherheitsgrenzen, Roadmap und
   Changelog unterscheiden nachgewiesene Grundlagen von geplanter Funktionalität.

## Nachweisregeln

Ein Kompatibilitätseintrag erhält „Implementiert und getestet“ erst mit
Commit, Betriebssystem-/Desktop-/SDK-Version, ausgeführtem Test und Ergebnis.
„Implementiert, aber ungetestet“ bezeichnet vorhandenen nativen Code ohne diesen
Nachweis; „Experimentell“ einen ausdrücklich eingeschränkten Prototyp.
„Geplant“ ist kein Supportversprechen. „Nicht unterstützt“ kennzeichnet eine
bewusste Plattformgrenze. Aktuelle Einträge stehen in der
[Kompatibilitätsmatrix](compatibility.md).
