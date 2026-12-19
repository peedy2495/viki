# VIKI for Linux

Initial phase-2 development preview: native Rust session service/CLI, diagnostics,
PipeWire capture, configurable transcription and explicit terminal preview.
Automatic text insertion and the complete Linux MVP remain open. See
[released 0.0.1](../docs/releases/0.0.1.md) and [unreleased changes](../CHANGELOG.md).
The project is [MIT licensed](../LICENSE).

## Build

Use Rust 1.100.0 from rust-toolchain.toml, a C compiler and linker. Cargo.lock
pins Rust dependencies. Python is needed for development tests and packaging,
not application use. Ensure Cargo is on PATH after installing Rust.

```sh
cargo build --workspace --release --locked
./target/release/vikid --version
./target/release/vikictl --version
```

Source archives include tracked release sources. Cargo downloads locked crates
on the first build; there is no vendored offline crate bundle yet.

## Installation

Download release files and SHA256SUMS/SHA512SUMS from GitHub and verify them.
DEB targets x86_64/glibc 2.39+ (Ubuntu 24.04+); RPM installation is tested on
Fedora 45. Packages do not modify input groups/udev rules or automatically enable
VIKI. No VIKI process starts during installation.

```sh
# Ubuntu/Debian with compatible glibc
sudo apt install ./viki_0.0.1_amd64.deb
# Fedora
sudo dnf install ./viki-0.0.1-1.x86_64.rpm
```

Package dependencies supply PipeWire/Secret Service tools. Real capture also
requires the user session bus, running PipeWire and desktop notifications. Status
notifications contain no transcript or key; recording fails if the notification
service is unreachable.

Current package builds include the MIT notice at
/usr/share/licenses/viki/LICENSE and /usr/share/doc/viki/copyright, complete
linked documentation and the shared message catalogs. The original 0.0.1 release
files are not replaced by unreleased language/licensing changes.

## Safe demo

In a terminal without another running VIKI service:

```sh
vikid --demo --max-seconds 10
```

In another terminal in the same session:

```sh
vikictl doctor
vikictl start
vikictl status
vikictl stop
vikictl status
vikictl preview
vikictl cancel
```

Status can briefly be transcribing; read preview only once it reaches preview.
Demo uses neither microphone nor network, returning marked synthetic text.
Preview consumes the service copy; unread content expires after five minutes.

## UI language

Current main uses shared English/German catalogs for CLI help, status, guidance,
errors and notifications. English is always the fallback for unsupported system
languages or missing translations. Regional German variants use the German base
catalog. Select the first nonempty VIKI_UI_LANGUAGE, LC_ALL, LC_MESSAGES or LANG;
C/POSIX uses English. An unsupported explicit override falls back to English.

```sh
VIKI_UI_LANGUAGE=de vikictl --help
VIKI_UI_LANGUAGE=en vikictl doctor
VIKI_UI_LANGUAGE=de vikid --demo
```

CLI and daemon use their own environment. Set the user service environment if
notifications need a different language. Rebuild to change embedded catalogs;
editing installed JSON is not hot reload. Command names, flags and IPC codes
remain English. UI choice never changes transcription language/content or layout.
Full policy and Android boundary: [localization](../docs/localization.md).

## Provider configuration

Examples in /usr/share/viki/providers/ have no secrets. Copy openai.example.json
or local.example.json to ${XDG_CONFIG_HOME:-$HOME/.config}/viki/provider.json.
Check endpoint, model and actually supported parameters. Configuration is read
at service startup. Reject remote HTTP, userinfo, query and redirects.
Current capture is WAV; `vikid --language de` fixes transcription language,
independently of UI locale. Vocabulary/profile UI and import are future work.
Provider clients do not use proxy environment variables.

Store keys only in Linux Secret Service:

```sh
secret-tool store --label='VIKI transcription provider' application viki provider openai
```

Enter the key through standard input, not a command argument, config file or
shell history. The provider ID (openai here) must match provider.json. Secret
Service must be accessible; keys are neither exported nor printed on error.

With a real provider, deliberate vikictl start may upload audio and incur costs.
Project tests never do this. Local servers may use auth=none if supported;
plain HTTP is restricted to localhost/numeric loopback.

```sh
systemctl --user daemon-reload
systemctl --user start viki.service
vikictl doctor
```

Optionally enable viki.service for later sessions. Stop an existing user service
before a manual daemon start. Restart after provider.json changes.

## Controls and shortcuts

Start records, Stop ends capture and transcribes, Cancel discards active work.
Toggle starts from idle/error and stops recording; it is busy in transcribing/
preview. Start may replace an unused preview. No automatic upload retries.

Manually bind vikictl toggle/cancel in desktop settings. VIKI does not read
physical input devices. Monitor status and desktop notifications; the default
limit is 60 seconds, configurable through `vikid --max-seconds 1..600`.
Do Not Disturb may hide notifications, so monitor recording status deliberately.

There is no reliable target/focus adapter and therefore no virtual insertion,
automatic submission or automatic clipboard fallback. Explicit preview prints
to the calling terminal; scrollback/redirection can retain that content. Escape
terminal controls while preserving Unicode and ordinary newlines. Qt GUI,
layout watching and portal shortcuts remain phase-2 work.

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

Private D-Bus tests use demo audio/responses only. They verify English/German CLI
and English fallback, not desktop notification rendering. Provider tests inspect
fields/normalization in process, not real HTTP uploads. Device/live API evidence
is separate in the [compatibility matrix](../docs/compatibility.md).

## Packaging and releases

On x86_64 Linux with dpkg-deb, rpmbuild, Python and tested release binaries:

```sh
python3 scripts/package.py
python3 scripts/release_assets.py
```

Source archives use committed HEAD; begin from a clean committed tree. Set
SOURCE_DATE_EPOCH to the commit timestamp. GitHub Actions builds, tests, installs
on Ubuntu/Fedora, checks MIT notices/catalogs and verifies hashes. A matching
version tag publishes only after all checks pass. Future tags must match VERSION
and Cargo workspace version and have release notes. Pushing main alone does
not replace or create a release. See [0.0.1](../docs/releases/0.0.1.md).
