# VIKI für Linux – 0.0.1

Erster Entwicklungsstand aus Phase 2: nativer Rust-Sitzungsdienst und CLI,
PipeWire-Aufnahme, konfigurierbarer Transkriptionsadapter und manuelle Vorschau.
Automatische Texteingabe und ein vollständiges Linux-MVP sind noch offen.

## Build

Benötigt werden die in `rust-toolchain.toml` festgelegte Rust-Version 1.100.0,
C-Compiler und Linker. Cargo.lock bindet die Rust-Abhängigkeiten. Python ist nur
für Entwicklungstests und Paketierung erforderlich, nicht zur Nutzung.

```sh
cargo build --workspace --release --locked
./target/release/vikid --version
./target/release/vikictl --version
```

Das Quellpaket enthält alle getrackten Dateien des Release-Commits. Beim ersten
Build lädt Cargo die gebundenen Crates; ein Offline-Vendorpaket ist noch nicht enthalten.

## Installation

Release-Dateien und SHA256SUMS/SHA512SUMS von GitHub herunterladen und prüfen.
DEB ist für x86_64-Systeme mit glibc ab 2.39 vorgesehen (Ubuntu 24.04+), RPM wird
auf Fedora 45 geprüft. Es werden keine Eingabegruppen oder udev-Regeln verändert
und kein Service automatisch aktiviert. Keine Anwendung startet bei der Installation.

```sh
# Ubuntu/Debian mit kompatibler glibc
sudo apt install ./viki_0.0.1_amd64.deb
# Fedora
sudo dnf install ./viki-0.0.1-1.x86_64.rpm
```

Die Paketverwaltung installiert PipeWire-Werkzeuge und Secret-Service-Hilfsmittel.
Ein laufender Benutzer-D-Bus, PipeWire und Desktop-Benachrichtigungsdienst sind
für tatsächliche Aufnahme nötig. Die Desktopbenachrichtigung enthält keine Texte
oder Schlüssel; bei Nichterreichbarkeit wird keine Aufnahme begonnen.

## Sicherer Demo-Einstieg

In einem Terminal ohne laufenden VIKI-Dienst:

```sh
vikid --demo --max-seconds 10
```

In einem zweiten Terminal derselben Sitzung:

```sh
vikictl doctor
vikictl start
vikictl status
vikictl stop
vikictl status
vikictl preview
vikictl cancel
```

Status kann zunächst `transcribing` zeigen; Vorschau erst bei `preview` abrufen.
Der Demo-Modus nutzt weder Mikrofon noch Netz und liefert gekennzeichneten
synthetischen Text. `preview` liest die Vorschau einmalig und verwirft danach
bereits die Dienstkopie; ohne Abruf verfällt sie nach fünf Minuten.

## Provider konfigurieren

Die Beispieldateien unter `/usr/share/viki/providers/` enthalten keine Geheimnisse.
`openai.example.json` oder `local.example.json` nach
`${XDG_CONFIG_HOME:-$HOME/.config}/viki/provider.json` kopieren. Endpunkt, Modell
und tatsächlich unterstützte Parameter prüfen; Konfiguration wird beim Dienststart
gelesen. Remote-HTTP, URL-Zugangsdaten, Queries und Redirects sind gesperrt.
Der erste Release unterstützt WAV-Aufnahmen und optionale Sprache über
`vikid --language de`; Vokabular-/Profiloberfläche und Import folgen später.
Proxy-Umgebungsvariablen werden vom Provider-Client nicht verwendet.

API-Schlüssel ausschließlich im Linux Secret Service hinterlegen:

```sh
secret-tool store --label='VIKI transcription provider' application viki provider openai
```

Der Befehl fragt den Schlüssel über Standardeingabe ab; er gehört nicht in die
Kommandozeile, Konfigurationsdatei oder Shell-History. `openai` muss der ID in
provider.json entsprechen. Secret Service muss für VIKI zugänglich sein;
Schlüssel werden nicht exportiert und bei Fehlern nicht angezeigt.

Der bewusst gestartete Befehl `vikictl start` kann bei real konfiguriertem Provider
Audio hochladen und Kosten verursachen. Die Projekt-Tests tun dies niemals.
Für eigene Loopback-Server kann `auth: none` gewählt werden, sofern der Server
keine Authentifizierung benötigt. HTTP ist nur auf localhost/numerischem Loopback erlaubt.

```sh
systemctl --user daemon-reload
systemctl --user start viki.service
vikictl doctor
```

Optional `systemctl --user enable viki.service` für spätere Sitzungen. Bei
manuellem Start des Dienstes vorher einen bestehenden Benutzer-Service stoppen.
Änderungen an provider.json benötigen einen Neustart des Dienstes.

## Bedienung und Shortcuts

`start` beginnt Aufnahme, `stop` beendet sie und startet Transkription, `cancel`
verwirft den aktiven Auftrag. `toggle` startet aus idle/error und stoppt während
recording; in transcribing/preview meldet es busy. `start` darf eine ungenutzte
Vorschau durch eine neue Sitzung ersetzen. Keine automatischen Upload-Wiederholungen.

Desktop-Shortcuts manuell auf `vikictl toggle` und `vikictl cancel` legen. Der
Dienst liest keine physischen Eingabegeräte. Aufnahmezustand steht in `status`
und der Desktopbenachrichtigung; maximale Dauer standardmäßig 60 Sekunden,
konfigurierbar per `vikid --max-seconds 1..600`. „Nicht stören“ kann Desktopmeldungen
unterdrücken; daher Aufnahmezustand aktiv kontrollieren.

Es gibt noch keinen sicheren Ziel-/Fokusadapter und daher keine virtuelle
Texteingabe, kein automatisches Absenden und keinen automatischen Clipboard-
Fallback. Explizites `preview` zeigt Text im Terminal und kann durch Terminal-
Scrollback oder eigene Umleitung gespeichert werden. Terminal-Steuerzeichen
werden escaped; Unicode und normale Zeilenumbrüche bleiben sichtbar.
Qt-GUI, Layoutwechselüberwachung und Portalkürzel folgen im weiteren Phase-2-Ausbau.

## Tests

```sh
.venv/bin/python scripts/validate.py
.venv/bin/python -m unittest discover -s tests -v
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --locked -- -D warnings
cargo test --workspace --locked
cargo build --workspace --locked
dbus-run-session -- python3 linux/tests/smoke.py --bin-dir target/debug
```

Der isolierte D-Bus-Test verwendet nur Demo-Audio/-Antworten und keine echte
Aufnahme oder Provider-API. Transporttests prüfen Allowlist/Antwortnormalisierung
in Prozess, noch keinen tatsächlichen HTTP-Upload. Geräte-/Desktop-/Live-API-
Nachweise stehen separat in der [Kompatibilitätsmatrix](../docs/compatibility.md).

## Paketierung und Release

Auf einem x86_64-Linux mit dpkg-deb, rpmbuild, Python und den getesteten Binaries:

```sh
python3 scripts/package.py
python3 scripts/release_assets.py
```

Das Quellarchiv verwendet ausschließlich HEAD, daher vor Paketierung einen
sauberen, committed Stand verwenden. `SOURCE_DATE_EPOCH` auf den Commitzeitpunkt
setzen. GitHub Actions führt Builds, Tests, Installation auf Ubuntu/Fedora und
Hashprüfung aus. Ein Tag `v0.0.1` veröffentlicht erst nach erfolgreichen Prüfungen
alle Dateien unter `dist/` als Prerelease. Nachfolgende Tags müssen zur VERSION
und Workspace-Version passen; passende Release-Notizen sind erforderlich.
Details: [Release 0.0.1](../docs/releases/0.0.1.md).
