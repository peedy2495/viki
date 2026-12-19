# Schnittstellenvertrag v1

Diese Verträge sind Vorgaben für Rust-/Kotlin-Adapter. Der Teilumfang von 0.0.1
steht in docs/releases/0.0.1.md; nicht alle Backends sind bereits implementiert. Async-Operationen benötigen Deadline und
Abbruchsignal. Ressourcen werden bei Fehler, Abbruch und Prozessende freigegeben.

## Gemeinsame Typen

- `Result<T>`: Erfolg mit T oder strukturierter Fehler; niemals raw HTTP-Body,
  Zugangsdaten, Audio oder Transkript als Fehlerbeschreibung.
- `Availability`: `available`, `permission-required`, `unavailable`, `unknown`;
  dazu stabiler Diagnosecode und deklarierte Fähigkeiten. Eine Probe ist frei
  von Aufnahmen, Texteingabe und ungefragten Berechtigungsdialogen.
- `TargetContext`: nur lokales, opakes Token, Kontextgeneration und Flags
  `sensitive`, `canCommit`, `identityReliable`; kein umgebender Text.
- `SessionHandle`: Besitzer einer Aufnahme und zugehöriger flüchtiger Ressourcen.
- `AudioBuffer`: besitzender, begrenzter Speicher/Stream plus MIME-Typ, Länge
  und Dauer; keine exportierbaren Geräte- oder Dateipfade.
- `CommitReceipt`: `complete` oder `partial`, ohne Textinhalt. Ein partieller
  Schreibvorgang wird nie automatisch wiederholt.
- Plattformfehler zusätzlich zu Providerfehlern: `busy`, `not-configured`,
  `not-available`, `invalid-state`, `unrepresentable`, `partial-commit`.

## Linux-Backends

Jedes Backend besitzt `probe() -> Availability`, eine stabile ID und `close()`.
Fähigkeiten können sich während einer Sitzung ändern; Ausfälle erfordern eine
erneute Auswahl. Ein automatischer Fallback darf keine höhere Berechtigung
anfordern und niemals eine Ausgabe nach teilweisem Commit wiederholen.

| Vertrag | Operationen | Verpflichtungen |
| --- | --- | --- |
| GlobalShortcutBackend | `register(action, chord) -> binding`; `unregister(binding)`; Ereignis `activated(action)` | Portal-/Desktop-Freigaben beachten; Konflikte melden; CLI bleibt Alternative |
| TextInputBackend | `capabilities() -> Unicode-/Layout-/Berechtigungsmerkmale`; `commit(text, target) -> CommitReceipt` | Ziel unmittelbar prüfen, keine automatische Nachrichtensendung, nicht darstellbare Zeichen vor Ausgabe ablehnen |
| KeyboardLayoutBackend | `current() -> layout/variant/group`; `watch() -> Änderungen` | XKB, AltGr, Dead Keys, Compose berücksichtigen; Ausgabeplan bei Layoutwechsel neu prüfen |
| WindowFocusBackend | `capture() -> TargetContext`; `isCurrent(target) -> bool`; `watch() -> Änderungen` | Keine Titel/Textinhalte protokollieren; unzuverlässige Identität verhindert automatische Ausgabe |
| OverlayBackend | `show(status, target)`; `update(status)`; `hide()` | Fokus nicht stehlen; keine Zieländerung durch Overlay; bei fehlender Fähigkeit alternative GUI |
| TrayBackend | `publish(status, actions)`; `remove()` | StatusNotifierItem sofern vorhanden; Ausfall blockiert weder CLI noch Aufnahmeabbruch |
| AudioBackend | `devices()`; `start(options) -> SessionHandle`; `stop(handle) -> AudioBuffer`; `cancel(handle)`; Pegelereignis | Mikrofon nur bedarfsgerecht; Größen-/Zeitlimit während Aufnahme; Abbruch gibt Gerät frei |
| NotificationBackend | `notify(code, actions)`; `dismiss(id)` | Nur redigierte Statusmeldungen, kein Transkript oder Geheimnis |
| SecretStorageBackend | `put(providerId, secret)`; `get(providerId) -> SecretHandle`; `delete(providerId)` | Linux Secret Service; gesperrter Speicher ist ein Fehler, kein Klartext-Fallback; Handle nicht serialisierbar |

Das TextInputBackend erhält eine einmalige Ausgabeabsicht mit TargetContext.
Ohne verlässliche Fokusinformation darf VIKI nur eine Vorschau anbieten; eine
ungeprüfte Bestätigung ersetzt die Zielbindung nicht. Zur manuellen Übernahme
kann der Benutzer den ausdrücklich aktivierten Zwischenablage-Fallback wählen.
Globale input-device-Leserechte werden auch für Layout-/Fokuserkennung nicht verlangt.

Die spätere Umgebungsprobe erfasst Sitzungstyp, Desktop-Hinweise, Wayland/X11,
D-Bus-Dienste, Portale, Wayland-Protokolle, uinput-Verfügbarkeit, Layout und
Audiofähigkeiten. Nur konkrete, redigierte Befunde gehören in `vikictl doctor`.

## Linux-Control über D-Bus

Schnittstelle und Objekt stehen in ARCHITECTURE.md. V1-Methoden:

| Methode | D-Bus-Ein-/Ausgabe | CLI |
| --- | --- | --- |
| `Start` | `() -> (s sessionId)` | `vikictl start` |
| `Toggle` | `() -> (s sessionId)`; gestoppte oder gestartete Sitzung | `vikictl toggle` |
| `Stop` | `() -> ()` | `vikictl stop` |
| `Cancel` | `() -> ()` | `vikictl cancel` |
| `Preview` | `() -> (h descriptor)`; einmaliger privater UTF-8-Stream | `vikictl preview` |
| `GetStatus` | `() -> (s state, s sessionId)`; leerer String ohne Sitzung | `vikictl status` |
| `Doctor` | `() -> (a{ss} diagnostics)` | `vikictl doctor` |

Signal `StateChanged(s state, s sessionId)`. Fehlernamen verwenden
`io.github.peedy2495.Viki1.Error.<Code>` mit stabilen Codes wie `Busy`,
`PermissionDenied`, `NotConfigured`. Wiederholungen von Start bei aktiver Sitzung
liefern Busy. Der Bus transportiert weder Audio noch API-Schlüssel oder
Transkriptinhalte. Konfigurations-/Schlüsselverwaltung erfolgt über die native
Einstellungsoberfläche und geschützte Speicher, nicht über Shell-Argumente.
Diagnose und normale CLI-Ausgaben dürfen ebenfalls keine Inhalte offenlegen.
Ausnahme ist das ausdrücklich aufgerufene `vikictl preview`: Es liest einmalig
den privaten Stream, neutralisiert Terminal-Steuerzeichen und zeigt den Text an.
Der D-Bus-Body enthält nur den Dateideskriptor; kein Transkript als String.
In 0.0.1 darf Start eine alte Vorschau verwerfen; Stop/Cancel bleiben idempotent.

## Android-Adapter

- `EditorContext.capture()/invalidate()/isCurrent(token)`: an IME-Lebenszyklus und
  InputConnection gebunden. `EditorInfo`/`InputType` klassifiziert vor jeder
  Aufnahme und Ausgabe; Passwortflags sperren die Spracheingabe vollständig.
- `KeyboardRenderer.render(layout, layer, editorKind)`: verarbeitet deklarative
  Daten lokal. UI-Sprache, Layout und Transkriptionssprache sind unabhängig.
  `composing` ist ein Erweiterungspunkt, keine behauptete asiatische IME-Unterstützung.
- `TextCommitter.commit(text, target)`: ausschließlich aktuelle InputConnection,
  `commitText`, niemals automatisches `performEditorAction` nach Transkription.
- `AudioCapture`, `TranscriptionProvider`, `SecretStorage`, `SettingsRepository`
  erfüllen die gleichen Datenschutz-/Abbruchregeln wie Linux; Keystore schützt
  Schlüssel, DataStore speichert keine Geheimnisse.
- Native Tastaturaktionen `enter` dürfen im manuellen Eingabepfad entsprechend
  EditorInfo eine Aktion ausführen; Transkription ist davon strikt getrennt.

## Repository- und Providergrenze

`SettingsRepository.import/export` verwendet settings.schema.json und validiert
IDs gegen die installierten Layout-/Profil-/Vokabularkataloge. Export enthält
keine geheimen Werte und keine plattformspezifischen Secret-Handles. Nach Import
muss der Benutzer Zugangsdaten auf dem Zielgerät separat hinterlegen.

`TranscriptionProvider.capabilities()`, `transcribe(request, AudioBuffer, cancellation)`
und `cancel(requestId)` sind in [der Provider-Spezifikation](../shared/providers/SPEC.md)
definiert. Nachbearbeitung erhält später eine eigene Schnittstelle; Phase 1
aktiviert keinen Nachbearbeitungsprovider.
