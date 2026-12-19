# VIKI – Voice-Integrated Keyboard Input

## Erweiterung der Projektarchitektur

VIKI wird als plattformübergreifendes Open-Source-Projekt für
Linux und Android entwickelt.

Projektname: VIKI
Langname: Voice-Integrated Keyboard Input
Leitsatz: Your voice is your keyboard.

Beide Plattformen erhalten eine eigenständige native Anwendung
mit einheitlicher Bedienphilosophie, gemeinsamen technischen
Spezifikationen und konsistentem Erscheinungsbild.

## 1. Projektstruktur

Entwickle das Projekt als Monorepository.

viki/
├── linux/
│   ├── daemon/
│   ├── gui/
│   ├── cli/
│   ├── backends/
│   ├── packaging/
│   └── tests/
├── android/
│   ├── app/
│   ├── keyboard/
│   ├── layouts/
│   ├── themes/
│   └── tests/
├── shared/
│   ├── providers/
│   ├── schemas/
│   ├── layouts/
│   ├── vocabulary/
│   └── testdata/
├── assets/
│   ├── branding/
│   └── icons/
├── docs/
├── scripts/
├── AGENTS.md
├── ARCHITECTURE.md
├── ROADMAP.md
├── SECURITY.md
├── CHANGELOG.md
└── README.md

Gemeinsame Komponenten sollen sinnvoll wiederverwendet werden.
Plattformspezifische Funktionen bleiben unabhängig implementiert.

## 2. Linux-Version

### Zielsetzung

Systemweite Spracheingabe unter Wayland mit automatischer
Anpassung an die jeweilige Desktop-Umgebung.

Wayland ist die primäre Zielplattform.
X11 wird als zusätzliches Backend unterstützt.

### Unterstützte Desktop-Umgebungen

Berücksichtige insbesondere:

- KDE Plasma 6 / KWin
- GNOME / Mutter
- Cinnamon
- Hyprland
- Sway
- COSMIC
- Weston
- Weitere wlroots-basierte Compositoren

Prüfe für jede Umgebung die tatsächlich verfügbaren
Schnittstellen und dokumentiere deren Einschränkungen.

### Automatische Umgebungserkennung

Ermittle beim Programmstart unter anderem:

- XDG_SESSION_TYPE
- XDG_CURRENT_DESKTOP
- XDG_SESSION_DESKTOP
- WAYLAND_DISPLAY
- DISPLAY
- Verfügbare D-Bus-Dienste
- Verfügbare Desktop-Portale
- Unterstützte Wayland-Protokolle
- Verfügbarkeit von /dev/uinput
- Verwendetes Tastaturlayout
- Verfügbare Audio-Backends

Die Auswahl der Backends soll anhand tatsächlich verfügbarer
Funktionen erfolgen. Umgebungsvariablen dienen als zusätzliche
Hinweise.

Eine manuelle Backend-Auswahl muss möglich bleiben.

### Modulare Backends

Implementiere voneinander unabhängige Schnittstellen für:

- GlobalShortcutBackend
- TextInputBackend
- KeyboardLayoutBackend
- WindowFocusBackend
- OverlayBackend
- TrayBackend
- AudioBackend
- NotificationBackend
- SecretStorageBackend

### Globale Tastenkombinationen

Prüfe und unterstütze abhängig von der Umgebung:

- XDG Desktop Portal GlobalShortcuts
- KDE-spezifische Schnittstellen
- GNOME-kompatible Tastenkombinationen
- Compositor-native Tastenkonfigurationen
- Benutzerdefinierte Desktop-Shortcuts über vikictl
- X11-kompatible Hotkeys

Jede zentrale Funktion muss alternativ über die CLI
aufrufbar sein.

Beispiele:

vikictl toggle
vikictl start
vikictl stop
vikictl cancel
vikictl preview

Dadurch kann VIKI auch bei eingeschränkter Unterstützung
globaler Hotkeys über die jeweilige Desktop-Konfiguration
gesteuert werden.

### Texteingabe

Prüfe folgende Ausgabe-Backends:

- Native Wayland-Eingabemethoden
- Autorisierte Desktop-Portal-Schnittstellen
- Wayland Virtual Keyboard Protocol
- dotool
- Linux uinput
- X11 XTest

Verwende bevorzugt das Backend mit den geringsten erforderlichen
Berechtigungen und der zuverlässigsten Unicode-Unterstützung.

Keine pauschale Berechtigung zum Lesen physischer Eingabegeräte.

Die Zwischenablage darf ausschließlich als explizit aktivierter
Fallback verwendet werden.

### Tastaturlayout

Erkenne das aktive Systemlayout möglichst automatisch.

Unterstütze insbesondere:

- XKB-Layouts
- Layoutvarianten
- Mehrere konfigurierte Tastaturlayouts
- Dynamische Layoutwechsel
- AltGr
- Dead Keys
- Compose-Sequenzen
- Unicode-Zeichen

Vermeide fest codierte US-Tastaturbelegungen.

Bei nicht darstellbaren Zeichen muss eine kontrollierte
Fehlerbehandlung oder Vorschau erfolgen.

### Desktop-Integration

Die Oberfläche soll sich möglichst natürlich in die jeweilige
Desktop-Umgebung integrieren.

Berücksichtige:

- Systemweite Hell-/Dunkel-Einstellungen
- Systemfarben
- Skalierung und HiDPI
- Mehrere Monitore
- Unterschiedliche Skalierungsfaktoren
- Native Benachrichtigungen
- StatusNotifierItem
- Desktop-Portale
- Fokusneutrale Overlays

Bei fehlender Tray-Unterstützung muss eine alternative
Bedienmöglichkeit verfügbar sein.

### Diagnose

Implementiere:

vikictl doctor

Die Ausgabe soll beispielsweise enthalten:

- Betriebssystem
- Desktop-Umgebung
- Compositor
- Sitzungstyp
- Aktives Tastaturlayout
- Gewähltes Eingabe-Backend
- Gewähltes Shortcut-Backend
- Gewähltes Audio-Backend
- Mikrofonstatus
- Portalverfügbarkeit
- Fehlende Berechtigungen
- API-Konfigurationsstatus
- Konkrete Lösungsvorschläge

Niemals API-Schlüssel oder andere Zugangsdaten ausgeben.

## 3. Android-Version

### Zielsetzung

VIKI für Android ist eine vollständige alternative
Bildschirmtastatur mit integrierter KI-Spracherkennung.

Sie soll sowohl als primäre Tastatur als auch neben bereits
installierten Tastaturen verwendet werden können.

Keine Root-Rechte erforderlich.
Keine Accessibility-Service-Abhängigkeit für die normale Eingabe.

### Technologie

- Kotlin
- Android InputMethodService
- InputConnection
- Jetpack Compose für die Einstellungsoberfläche
- Für die Tastatur eine latenzarme native Zeichen- und
  Interaktionsimplementierung
- Android Keystore
- Android DataStore

Prüfe die aktuellen stabilen Android-SDK-Versionen und
deren Kompatibilität.

Angestrebte Mindestversion: Android 9, API 28.

### Internationale Tastaturlayouts

Implementiere ein datengetriebenes Layoutsystem.

Tastaturbelegungen dürfen nicht fest in den Programmcode
einprogrammiert werden.

Layouts müssen über deklarative JSON-Dateien definierbar sein.

Initial unterstützte Layouts:

- Deutsch – QWERTZ
- Deutsch Schweiz – QWERTZ
- Deutsch Österreich – QWERTZ
- Englisch USA – QWERTY
- Englisch UK – QWERTY
- Französisch – AZERTY
- Französisch Schweiz
- Spanisch – QWERTY
- Italienisch – QWERTY
- Portugiesisch
- Niederländisch
- Polnisch
- Türkisch

Architektur für spätere Erweiterungen vorbereiten:

- Kyrillische Layouts
- Griechisch
- Arabisch
- Hebräisch
- Rechts-nach-links-Schreibrichtung
- Asiatische Eingabemethoden mit Textkomposition und
  Kandidatenauswahl

Tastaturlayout, Sprache der Benutzeroberfläche und
Transkriptionssprache müssen unabhängig voneinander
konfigurierbar sein.

### Tastaturfunktionen

- Internationale Buchstabenbelegung
- Umschalttaste
- Feststelltaste
- Rücktaste mit Wiederholfunktion
- Leertaste
- Enter und kontextabhängige Aktionstasten
- Zahlenreihe
- Zahlenblock
- Sonderzeichenebenen
- Emoji-Auswahl
- Langdruck für alternative Zeichen
- Umlaute und Akzentzeichen
- Cursorsteuerung durch Wischen über die Leertaste
- Textauswahl
- Ausschneiden, Kopieren und Einfügen
- Rückgängig-Funktion, soweit unterstützt
- Haptisches Feedback
- Optionaler Tastenton
- Konfigurierbare Tastenhöhe
- Konfigurierbare Tastaturhöhe
- Einhandmodus
- Hoch- und Querformat
- Tablet-Unterstützung

Für spätere Versionen vorsehen:

- Lokale Wortvorschläge
- Lokale Rechtschreibkorrektur
- Benutzerwörterbuch
- Mehrsprachige Wortvorhersage
- Wischschreiben

### Layoutwechsel

- Globus-Taste zum Wechsel zwischen aktivierten Layouts
- Optionales Wischen über die Leertaste
- Langdruck für die Layoutauswahl
- Speicherbare bevorzugte Layouts
- Benutzerdefinierte Reihenfolge
- Wechsel zu anderen installierten Android-Tastaturen
- Rückkehr zur vorherigen Eingabemethode

### Integrierte Spracheingabe

Die Mikrofontaste ist zentraler Bestandteil der Tastatur.

Sie muss auch bei normaler Texteingabe unmittelbar erreichbar sein.

Unterstützte Modi:

- Einmal tippen zum Starten und Stoppen
- Gedrückt halten zum Diktieren
- Automatische Beendigung nach konfigurierbarer Sprechpause
- Reiner Diktiermodus mit minimierter Tastatur
- Optionaler Vorschaumodus

Während der Aufnahme:

- Sichtbare Mikrofonanzeige
- Animierte Pegelanzeige
- Aufnahmezeit
- Abbrechen-Schaltfläche
- Anzeige der ausgewählten Sprache

Nach der Transkription:

- Direkte Eingabe über InputConnection.commitText()
- Optional editierbare Vorschau
- Erneute Aufnahme
- Übernehmen oder Verwerfen
- Optionales automatisches Leerzeichen

Kein automatisches Absenden von Nachrichten.

### Kontextabhängige Tastaturen

Berücksichtige Android EditorInfo und InputType.

Passe das Layout automatisch an:

- Normale Textfelder
- Mehrzeilige Textfelder
- E-Mail-Adressen
- URLs
- Telefonnummern
- Numerische Eingaben
- Dezimalzahlen
- Suchfelder
- Passwortfelder

In Passwortfeldern:

- Keine Spracheingabe
- Keine Cloud-Verarbeitung
- Keine Wortvorhersage
- Keine Speicherung
- Keine Protokollierung
- Kein Lernen aus Eingaben

### Android-Datenschutz

Normale Tastatureingaben werden ausschließlich lokal verarbeitet.

Es dürfen keine eingegebenen Texte, Zwischenablageinhalte,
Passwörter oder umgebenden Textinhalte automatisch an einen
externen Dienst übertragen werden.

Nur ausdrücklich gestartete Sprachaufnahmen dürfen an den
konfigurierten Transkriptionsprovider übertragen werden.

Die Tastatur muss ohne Internetverbindung uneingeschränkt für
normale manuelle Texteingaben verwendbar bleiben.

API-Schlüssel werden durch Android-Keystore-gestützte
Verschlüsselung geschützt.

Keine im APK integrierten gemeinsamen API-Schlüssel.

Mikrofonberechtigungen ausschließlich bedarfsgerecht anfordern.

Bei Wechsel des Eingabefeldes oder der aktiven Anwendung während
einer Transkription darf das Ergebnis nicht in ein fremdes
Eingabefeld geschrieben werden.

## 4. Gemeinsame Funktionalität

Beide Plattformen unterstützen:

- OpenAI Speech-to-Text
- Konfigurierbare Transkriptionsprovider
- Eigene API-Endpunkte
- OpenAI-kompatible lokale Server
- Automatische Spracherkennung
- Fest vorgegebene Transkriptionssprache
- Benutzerdefiniertes Fachvokabular
- Textersetzungen
- Optionale Textnachbearbeitung
- Einstellbare Zeichensetzung
- Konfigurierbare Aufnahmezeit
- Vorschau vor der Texteingabe
- Optionale Kostenübersicht
- Lokale Nutzungsstatistik ohne Textinhalte
- Export und Import von Einstellungen ohne Zugangsdaten

### Diktierprofile

Implementiere eine gemeinsame Profilarchitektur.

Vordefinierte Profile:

- Standard
- E-Mail
- Messenger
- Programmierung
- Technische Dokumentation
- Unformatierter Text
- Wörtliche Transkription

Optionale KI-Nachbearbeitung ist separat aktivierbar und darf
keine automatische Ausführung diktierter Anweisungen ermöglichen.

## 5. Design und Branding

VIKI soll modern, minimalistisch und technisch hochwertig wirken.

Gestaltungsprinzipien:

- Ruhige, übersichtliche Oberfläche
- Klare Typografie
- Abgerundete, funktionale Bedienelemente
- Dezente Animationen
- Gute Kontraste
- Barrierearme Bedienung
- Heller und dunkler Modus
- Systemabhängige Farbgebung
- Einheitliche visuelle Identität

Logo-Idee:

Kombination aus dem Buchstaben V, einer Schallwelle
und einer stilisierten Tastaturtaste.

## 6. Entwicklungsprioritäten

Phase 1 – Grundlagen

- Monorepository erstellen
- Architektur und Schnittstellen definieren
- Gemeinsame Datenformate entwickeln
- Provider-Spezifikation erstellen
- Teststrategie festlegen

Phase 2 – Linux MVP

- Wayland-Umgebungserkennung
- Mikrofonaufnahme
- OpenAI-Transkription
- Sichere virtuelle Texteingabe
- Konfigurierbare Hotkeys
- CLI und Hintergrunddienst

Phase 3 – Android MVP

- Native Android-Tastatur
- Deutsches QWERTZ-Layout
- Englisches QWERTY-Layout
- Layoutwechsel
- Mikrofonaufnahme
- OpenAI-Transkription
- Direkte Texteingabe
- Einstellungsoberfläche

Phase 4 – Ausbau

- Weitere internationale Layouts
- Desktop-spezifische Linux-Backends
- Wortvorschläge
- Benutzerwörterbuch
- Diktierprofile
- Themes
- Erweiterte Konfiguration

Phase 5 – Veröffentlichung

- Linux-Installationspakete
- Android-APK
- Reproduzierbare Builds
- Automatisierte Tests
- CI-Pipelines
- Dokumentation
- Versionsverwaltung
- Signierte Releases

## 7. Qualitätsanforderungen

Erstelle eine Kompatibilitätsmatrix für alle unterstützten
Linux-Desktop-Umgebungen und Android-Versionen.

Unterscheide klar zwischen:

- Implementiert und getestet
- Implementiert, aber ungetestet
- Experimentell
- Geplant
- Nicht unterstützt

Verwende für automatisierte Tests Mock-Provider und synthetische
Testdaten.

Führe keine kostenpflichtigen API-Aufrufe ohne ausdrückliche
Freigabe aus.

Dokumentiere alle technischen Einschränkungen der jeweiligen
Plattform.

Erstelle für jede Plattform eigenständige Build-, Test- und
Installationsanleitungen.

## 8. Arbeitsauftrag an Codex

Diese Erweiterung ist verbindlicher Bestandteil der bisherigen
VIKI-Projektspezifikation und hat bei Überschneidungen Vorrang.

Beginne mit der gemeinsamen Projektgrundlage und entwickle
anschließend zuerst das Linux-MVP unter Wayland.

Bereite gleichzeitig die Android-Projektstruktur und gemeinsame
Schnittstellen so vor, dass spätere Erweiterungen ohne
grundlegende Architekturänderungen möglich sind.

Arbeite selbstständig bis zu einem lauffähigen Entwicklungsstand.

Dokumentiere den Fortschritt fortlaufend in ROADMAP.md und
halte abgeschlossene Arbeitsschritte in CHANGELOG.md fest.