# Kompatibilitätsmatrix

Stand: 0.0.1, 2026-12-19. Native CLI/Dienst und Demo-Ablauf sind implementiert
und auf privatem D-Bus getestet. Automatische Desktop-Texteingabe fehlt; die
folgenden Desktopzeilen bleiben deshalb geplant. Kein Mikrofon-/Live-API-Test.

Zulässige Status: **Implementiert und getestet**, **Implementiert, aber ungetestet**,
**Experimentell**, **Geplant**, **Nicht unterstützt**.

## Linux

| Umgebung | Sitzung | Status | Noch nachzuweisen |
| --- | --- | --- | --- |
| KDE Plasma 6 / KWin | Wayland | Geplant | Portale, Shortcuts, Fokusidentität, Unicode-Ausgabe |
| GNOME / Mutter | Wayland | Geplant | Tatsächlich autorisierte Ausgabe-/Shortcut-Wege, Tray-Alternative |
| Cinnamon | Wayland, sofern verfügbar | Geplant | Sitzung und Compositor-Fähigkeiten konkret prüfen |
| Hyprland | Wayland | Geplant | Native Shortcuts, angebotene Protokolle, sichere Zielbindung |
| Sway | Wayland | Geplant | Native Shortcuts, Layout-/Protokollverfügbarkeit |
| COSMIC | Wayland | Geplant | Portale, Protokolle, Fokus-/Layoutinformationen |
| Weston | Wayland | Geplant | Eingabemethoden, autorisierte Ausgabe und Hotkeys |
| Weitere wlroots-Compositoren | Wayland | Geplant | Keine pauschale Gleichsetzung mit Sway/Hyprland |
| X11-Sitzungen | X11 | Geplant | XTest, Hotkeys, Fokus, Unicode und XKB |

Keine Tabellenzeile bescheinigt ein vorhandenes Portal oder bestimmtes Protokoll.
Fehlende Fokusidentität verhindert automatische Ausgabe. Die Zwischenablage
bleibt ein explizit aktivierter Fallback; CLI-Steuerung ist verbindlich auch ohne Tray.

## Android

| Android | API-Level | Status | Noch nachzuweisen |
| --- | --- | --- | --- |
| 9 | 28 | Geplant | Mindestversion: IME, Keystore, Audio, Bibliothekskompatibilität |
| 10 | 29 | Geplant | IME, Berechtigungen, Feldwechsel |
| 11 | 30 | Geplant | IME, Berechtigungen, Feldwechsel |
| 12 / 12L | 31 / 32 | Geplant | IME, Mikrofonanzeige, Tablet |
| 13 | 33 | Geplant | IME und Berechtigungen |
| 14 | 34 | Geplant | IME-Lebenszyklus und Audio |
| 15 | 35 | Geplant | IME-Lebenszyklus und Audio |
| 16 | 36 | Geplant | Stabile SDK-/Toolchain-Kombination erneut verifizieren |
| Neuere stabile Releases | bei Phase 3 ermitteln | Geplant | Release- und API-Stand anhand offizieller Quellen prüfen |
| 8.1 und älter | ≤27 | Nicht unterstützt | Unterhalb der angestrebten Mindestversion |

Die Liste ist eine Testplanung, keine Festlegung von compileSdk/targetSdk oder
Behauptung, Android 16 sei die neueste stabile Version. Der Release-Stand wird
beim tatsächlichen Android-Build geprüft. Passwortsicherheit, Offline-Eingabe und
Kontextbindung sind auf jedem unterstützten API-Level separat abzunehmen.

## Linux-Grundfunktionen 0.0.1

| Bereich | Status | Nachweis/Grenze |
| --- | --- | --- |
| Rust-CLI, Dienst, Zustandswechsel, Demo-Vorschau | Implementiert und getestet | cargo test und isolierter D-Bus-Smoke-Test; kein Mikrofon |
| Provider-Feld-Allowlist und Antwortnormalisierung | Implementiert und getestet | Offline-Unit-Tests; kein tatsächlicher HTTP-Upload |
| PipeWire-Recorder, Desktopbenachrichtigung, Secret-Service-Abfrage | Implementiert, aber ungetestet | Reader-/WAV-Tests vorhanden; echter Desktop-/Mikrofonlauf offen |
| Automatische Eingabe, Fokus-/Layoutadapter, Portalkürzel, Qt-GUI | Geplant | In 0.0.1 gesperrt/nicht enthalten |
| DEB/RPM und Release-Dateien | Implementiert | GitHub Actions führt Build-, Installations- und Hashprüfungen aus |
