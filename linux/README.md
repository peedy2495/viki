# VIKI for Linux

The [0.0.2 Linux MVP](../docs/releases/0.0.2.md) includes Qt 6 desktop controls,
a Rust service and CLI, and opt-in GTK 4 text input. See the [MIT license](../LICENSE).

## Build

Use Rust 1.100.0 from rust-toolchain.toml, a C compiler and linker. Cargo.lock
pins Rust dependencies. Python is needed for development tests and packaging,
not application use. Add Cargo to PATH. For desktop builds install a C/C++17
toolchain, make, pkg-config, Qt 6 development tools (qmake6) and GTK 4 headers.
Ubuntu packages include build-essential, qt6-base-dev and libgtk-4-dev.

```sh
cargo build --workspace --release --locked
sh scripts/build-desktop.sh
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
sudo apt install ./viki_0.0.2_amd64.deb
# Fedora
sudo dnf install ./viki-0.0.2-1.x86_64.rpm
```

Package dependencies supply PipeWire/Secret Service tools. Real capture also
requires the user session bus, running PipeWire and desktop notifications. Status
notifications contain no transcript or key; recording fails if the notification
service is unreachable.

### Upgrade and use

Finish any active recording. After an upgrade restart the service and reopen the
GUI and editors. The provider file and existing keyring entry remain in place.

```sh
systemctl --user daemon-reload
systemctl --user restart viki.service
viki
```

Open VIKI from the application menu or terminal. Record, stop and choose **Show
preview**. Copy is manual. Closing the window clears the view, as does a
five-minute timer. Clipboard history and terminal scrollback are outside VIKI's
control. Where a tray is available, closing hides the window. Quit from the tray.
On a fresh system, Settings can store an OpenAI key and create a missing default
configuration. Restart the user service afterwards. Custom providers use the
configuration below. No automatic microphone or transcription test is run.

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

VIKI uses shared English/German catalogs for CLI help, status, guidance,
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

### Desktop shortcuts

Choose **Settings → Configure global shortcuts** in VIKI. The desktop controls
permissions and conflicts. Keep the GUI running. Enable reconnect on launch if
desired. If the desktop does not offer a picker, use custom commands in desktop
settings. These work without the GUI. Suggested bindings:

| Command | Example | Action |
| --- | --- | --- |
| `vikictl toggle` | Super+Alt+V | Record for manual preview, then stop |
| `vikictl dictate` | Super+Alt+D | Start direct GTK input, then stop |
| `vikictl cancel` | Super+Alt+X | Discard current work |

### Direct GTK 4 input

Use a fresh editor process with the module explicitly selected. For example,
on GNOME with a native installation of Text Editor:

```sh
GTK_IM_MODULE=viki gnome-text-editor --standalone
```

Focus a normal text field, press the dictate shortcut, speak and press it again.
Keep focus in the same field until insertion. Running the command from another
focused terminal changes the target. Stop also works with `vikictl stop`.
Default maximum duration is 60 seconds. Monitor recording notifications even
when Do Not Disturb might suppress them. Audio can incur provider charges.

Use the module per application. It inherits GTK simple input and Compose handling
and replaces the normal IM for that process. Avoid global overrides, especially
when using IBus or Fcitx. Non-GTK apps, sandboxed editors lacking this module,
custom widgets and sensitive fields cannot receive direct commits. The module
checks GtkText and GtkTextView, emits one Unicode commit and never synthesizes
keys or submits. Widgets may apply their own length limits or reject input.
Never retry an uncertain commit without checking the original field. Control
characters and line breaks divert to explicit preview while focus remains.
Preview mode is independent of the target and never types into a foreign field.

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

After installing the matching package in a disposable Ubuntu session with
xvfb, xauth and weston, also run:

```sh
dbus-run-session -- build/portal-test
QT_QPA_PLATFORM=offscreen dbus-run-session -- viki --smoke-test
dbus-run-session -- sh linux/tests/input.sh build/input-test
dbus-run-session -- xvfb-run -a sh linux/tests/wayland.sh build/input-test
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
