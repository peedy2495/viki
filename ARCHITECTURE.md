# VIKI – Architektur

Status: Vertragsversion 1; Phase 2 mit Linux-Entwicklungsrelease 0.0.1 begonnen.
Implementierungsumfang und offene Punkte: docs/releases/0.0.1.md.
Die Anforderungen stehen in [description.md](description.md); spätere technische
Entscheidungen dürfen die dortigen Datenschutzgrenzen nicht aufweichen.

## Grenzen und Wiederverwendung

VIKI ist ein Monorepository mit zwei eigenständigen nativen Anwendungen.
Gemeinsam genutzt werden versionierte JSON-Daten, Spezifikationen, Testvektoren
und die Bedienphilosophie. Ein gemeinsamer nativer Laufzeitkern oder eine
Rust/Kotlin-FFI ist für die MVPs nicht erforderlich. Das reduziert insbesondere
die Kopplung von Android-IME-Lebenszyklus und Linux-Sitzungsintegration.

| Bereich | Verantwortung |
| --- | --- |
| `linux/daemon` | Sitzungsdienst, Aufnahmezustand, Provider-Aufruf, Ausgabeabsicherung |
| `linux/cli` | `vikictl`; alle zentralen Aktionen auch ohne Tray oder Hotkey |
| `linux/gui` | Einstellungen, Vorschau, fokusneutrale Statusdarstellung |
| `linux/backends` | Neun unabhängig auswählbare Backend-Verträge |
| `linux/packaging`, `linux/tests` | Spätere Pakete und Integrationstests |
| `android/app` | Einstellungen, Berechtigungsdialoge, Keystore und DataStore |
| `android/keyboard` | InputMethodService, Eingabeverbindung, Rendering, Aufnahme |
| `android/layouts`, `android/themes` | Plattformanbindung gemeinsamer Layoutdaten und Themes |
| `android/tests` | Spätere Geräte- und IME-Tests |
| `shared` | Datenverträge und synthetische, plattformneutrale Testdaten |
| `assets` | Gemeinsames Branding und Icons, noch ohne Produktgrafiken |
| `scripts`, `tests` | Ausführbare Prüfung der Phase-1-Verträge |

## Technologieentscheidungen

- Linux: Rust für Dienst, CLI und Systemadapter. GUI als separater Qt-6/QML-Prozess;
  keine GUI-Bibliothek im Dienst. Systemfarben, Skalierung und Portale werden
  über die GUI-/Backend-Grenzen angebunden. Rust 1.100.0 und Cargo.lock sind für 0.0.1 festgeschrieben. Die Qt-GUI
  ist noch nicht implementiert.
- Android: Kotlin, `InputMethodService`/`InputConnection`, Compose ausschließlich
  für Einstellungen; eigene latenzarme View für Tastaturinteraktion. API 28 ist
  das angestrebte Minimum. Keystore-gestützte Schlüsselablage und DataStore für
  nicht geheime Einstellungen. Kein Root oder Accessibility-Service als Grundlage.
- Austauschdaten: UTF-8-JSON und JSON Schema Draft 2020-12; kein Laufzeit-Python.
  Python ab 3.11 dient ausschließlich der Entwicklung und Vertragsprüfung.
- Anbieter werden über native Adapter derselben Spezifikation angebunden.
  Transportdetails und API-Modellnamen sind kein Bestandteil der Tastaturlogik.

Die eingesetzte Build-Kombination aus SDK, Kotlin, Compose und Gradle wird vor
Phase 3 gegen stabile offizielle Releases geprüft und mit API-28-Gerätetests
abgenommen. Phase 1 behauptet keine verifizierte SDK-Kompatibilität. Quellen
und Prüfgrenzen stehen in [docs/sources.md](docs/sources.md).

## Linux-Datenfluss und Prozessmodell

1. CLI/GUI/Hotkey löst einen semantischen Befehl aus.
2. Der Dienst prüft Aufnahmeberechtigung, Konfiguration und Eingabekontext.
3. Ein Aufnahmeauftrag bindet eine unverwechselbare Sitzung an den Zielkontext.
4. Audio bleibt flüchtig. Erst nach bewusst gestarteter Aufnahme erhält der
   konfigurierte Provider die ausdrücklich freigegebenen Daten.
5. Das Ergebnis wird normalisiert, optional lokal ersetzt und zur Vorschau
   angeboten. Optionale KI-Nachbearbeitung ist ein separater Opt-in-Schritt.
6. Direkt vor der Ausgabe werden Kontextbindung und Ausgabefähigkeit erneut
   geprüft. Keine simulierte Enter-Taste zum automatischen Absenden.

CLI und später die GUI kommunizieren ausschließlich im Benutzer-Sitzungsbus mit dem
Dienst, nicht über einen offenen TCP-Port. Der Dienstname lautet
`io.github.peedy2495.Viki1`, Objektpfad `/io/github/peedy2495/Viki1`, Schnittstelle
`io.github.peedy2495.Viki1.Control`. Der Dienst läuft ohne Root und ohne globale
Leserechte auf physische Eingabegeräte. Methodensignaturen und Lebenszyklen
stehen in [docs/interfaces.md](docs/interfaces.md).

Backend-Auswahl erfolgt pro Fähigkeit, nicht anhand eines einzigen Desktop-Namens.
Eine Umgebungsmeldung ist ein Hinweis; tatsächliche Probes einschließlich
Berechtigungszustand sind entscheidend. Unicode-Unterstützung und geringste
Berechtigungen bestimmen die Auswahl; bei unklarer Sicherheit gibt es keine
automatische Ausgabe. Manuelle Auswahl respektiert dieselben Grenzen.

## Android-Datenfluss

Manuelle Tastendrücke werden ausschließlich lokal über `InputConnection`
verarbeitet. Netzwerkcode erhält weder umgebenden Text noch Zwischenablage oder
manuelle Eingaben. Nur die Mikrofonaktion startet den Sprachpfad.

`onStartInput` erzeugt eine neue Kontextgeneration; `onFinishInput`, Wechsel von
Feld/App, Verbindungsverlust und Passwortklassifikation invalidieren sie.
Asynchrone Ergebnisse dürfen nur mit derselben noch aktiven Generation
übernommen werden. Ein Wechsel weg und zurück legitimiert keinen alten Auftrag.
Eine Vorschau hebt die erneute Prüfung direkt vor `commitText` nicht auf.
Bei Passwortfeldern sind Aufnahme, Cloud, Vorschläge, Lernen, Logging und
Speicherung gesperrt. Der normale Tastaturpfad funktioniert ohne Internet.

## Sitzung und Nebenläufigkeit

Zustände: `idle`, `recording`, `transcribing`, `preview`, `committing`, `error`.
Pro Plattforminstanz ist maximal eine Sprachsitzung aktiv. Jede Sitzung besitzt
eine neue `sessionId`; jeder Provider-Aufruf eine neue `requestId`. Ein späterer lokaler
`targetToken` bindet das Ziel und wird niemals an den Provider gesendet. In 0.0.1
gibt es noch keine Fokus-/Zielerkennung und deshalb keinerlei automatische Ausgabe.
Die manuelle Vorschau ist nicht an ein fremdes Eingabefeld gebunden.

| Ereignis | Vorzustand | Folgezustand |
| --- | --- | --- |
| start | idle/error | recording, nach erfolgreicher Berechtigungsprüfung |
| stop/Sprechpause/Zeitlimit | recording | transcribing, sofern Audio vorhanden |
| Ergebnis | transcribing | preview oder committing gemäß Profil und Kontextprüfung |
| bestätigen | preview | committing, nur mit gültigem Ziel |
| Ausgabe erfolgreich | committing | idle |
| cancel | recording/transcribing/preview | idle; Token invalidieren, Ressourcen freigeben |
| Zielwechsel | recording/transcribing/preview | idle; Auftrag abbrechen, niemals umleiten |
| Fehler | aktiver Zustand | error; Audio und Ausgabeabsicht verwerfen |

`toggle` startet in idle/error und stoppt während recording. In transcribing,
preview oder committing ist toggle ein `busy`-Fehler, kein zweiter Auftrag.
Stop ohne Aufnahme und wiederholtes Cancel sind idempotent. Cancel während
committing kann bereits ausgegebenen Text nicht zurücknehmen; die UI meldet
`busy`, bis der atomare Ausgabeschritt beendet ist. Ein Abbruch invalidiert
Tokens vor dem Beenden des Netzaufrufs; auch spät eintreffende Ergebnisse bleiben
verworfen. Nach Absturz werden keine Audioaufnahmen oder Ausgabeaufträge fortgesetzt.

## Versionierung und Sicherheitsgrenzen

`schemaVersion: 1` ist verpflichtend; unbekannte Versionen und Felder werden
abgewiesen. Schema-IDs unter `https://peedy2495.github.io/viki/schemas/v1/` sind
logische Kennungen, keine veröffentlichten Download-Endpunkte. Validatoren lösen
Referenzen ausschließlich lokal auf. Abwärtsinkompatible Änderungen erhalten
eine neue Hauptversion und explizite Migration. Import erfolgt vollständig
validiert und atomar; ein Fehler lässt bestehende Einstellungen unverändert.

Verträge und semantische Regeln stehen in [docs/data-formats.md](docs/data-formats.md),
der Providervertrag in [shared/providers/SPEC.md](shared/providers/SPEC.md).
Sicherheitsanforderungen und offene Nachweise stehen in
[SECURITY.md](SECURITY.md) und [docs/test-strategy.md](docs/test-strategy.md).

## Implementierungsstand 0.0.1

Rust-Dienst, CLI, PipeWire-Audio, Secret-Service-Abfrage, Provideradapter und
Statusbenachrichtigungen sind implementiert. Kein Settings-Import oder Profilrenderer.
Vorschau ist in 0.0.1 ausschließlich explizit im Terminal verfügbar. D-Bus
transportiert dafür einen privaten UNIX-Dateideskriptor, keinen Text im Body.
Abruf verbraucht die Vorschau; ein neuer Start verwirft eine bestehende Vorschau.
Ohne Abruf verfällt sie nach fünf Minuten. Automatische Ausgabe und die übrigen
Backend-Verträge bleiben geplant; die oben beschriebene Zielbindung ist ihr
verbindliches Abnahmekriterium, keine behauptete Fähigkeit dieses Releases.
