# VIKI on Linux

The current development build runs one Qt desktop application. The Rust CLI
controls that instance over the session bus. There is no background daemon,
systemd unit, D-Bus activation file, GTK input module or IBus engine.

## Build

Use the pinned Rust toolchain, a C++17 compiler, make, pkg-config, qmake6,
Qt 6 Widgets, D-Bus, WebSockets, AT-SPI and xkbcommon development packages.
On Ubuntu install build-essential, qt6-base-dev, qt6-websockets-dev,
libatspi2.0-dev and libxkbcommon-dev. Python 3.11+ is for tests and packaging.

```sh
cargo build --workspace --release --locked
sh scripts/build-desktop.sh
./target/release/vikictl --version
```

## Installation

Verify the release checksums before installing the matching DEB or RPM.
To upgrade from the classic build, finish any recording, close the old
application and stop its user service before updating the package.
Remove old per-app GTK_IM_MODULE=viki overrides and switch away from the
old VIKI IBus source if configured. The new packages do not modify desktop
input settings or device permissions.

```sh
systemctl --user disable --now viki.service  # old installations only
# Install the appropriate package using apt or dnf, then refresh user units.
systemctl --user daemon-reload
viki
```

The OpenAI key stays in Secret Service. The existing provider configuration
at `$XDG_CONFIG_HOME/viki/provider.json` (default `~/.config/viki/provider.json`)
is reused. Its legacy OpenAI endpoint identifies the supported configuration.
Live audio goes to the fixed OpenAI realtime transcription endpoint only.
Custom HTTP transcription providers and classic preview have been retired.

### Upgrade and use

Open VIKI from the application menu or terminal. Focus the destination and
click the white microphone to start live dictation. Click again to finish.
A red microphone indicates an enabled live session. Light gray bars show
loudness. Only bars containing a digital full-scale sample turn red.
Connecting, paused and finishing states replace the meter. Drag the
middle of the bar to move it. The gear button opens settings, which follow
the desktop light/dark preference. Closing settings leaves the bar running.
The bar’s X cancels live dictation, discards pending draft text and quits VIKI.
Use `vikictl doctor` for diagnostics. Enable **Show the VIKI bar at login**
in settings for optional XDG desktop autostart. It is off by default and
never begins recording. Quitting leaves the application closed until the
next explicit launch or enabled login startup.

On GNOME with XWayland available, VIKI selects Qt's X11 backend for the
desktop process to keep the bar above normal windows without taking focus.
This includes the settings and draft windows. Use only a trusted X session.
An explicit `QT_QPA_PLATFORM` takes precedence. Native Wayland compositors
may restrict positioning, focus and stacking. Use a shortcut if needed.
On a fresh system, Settings can store an OpenAI key and create a missing default
configuration. Changes apply on the next live session. Diagnostics never
start a recording or send audio.

## UI language

The application and CLI independently select English or German using
VIKI_UI_LANGUAGE, LC_ALL, LC_MESSAGES and LANG in order. Other languages
fall back to English. This is independent of audio language and keyboard layout.

## Controls and shortcuts

| Command | Effect |
| --- | --- |
| `vikictl start` | Start an idle session |
| `vikictl live`, `toggle`, `dictate` | Toggle live input |
| `vikictl stop` | Stop capture and finish pending output |
| `vikictl cancel`, `live-cancel` | Cancel and discard the active draft |
| `vikictl status` | Read live state without transcript content |
| `vikictl doctor` | Inspect local capabilities and the running app if available |
| `vikictl show` | Open settings |
| `vikictl quit` | Discard pending input and close the application |

Use **Choose global shortcut** to request a single recording toggle.
The suggested binding is Ctrl+Space. The portal controls the final shortcut
and may retain a previous grant. Enable reconnection at startup to reuse it.
If unavailable or reserved, bind `vikictl toggle` in desktop settings. Only doctor, help and version work without the GUI.
CLI calls never start the application.

### Live dictation (experimental)

The live session prompt describes continuous dictation, grammatical casing
after pauses and spoken address separators. It asks the model to join
username parts pronounced as a unit. These are hints, not guarantees.
The prompt includes no editor text, personal examples or previous results.

#### Shell dictation

Say `Shell` followed by the command in one utterance. The prompt asks the
model to mark recognized commands with `Shell:`. VIKI also accepts an
unmarked Shell prefix followed by a single command name or a familiar tool.
A short phrase like `Shell` plus one word can therefore be ambiguous.
A common command name alone, with command syntax or in a terminal can also
activate CLI mode. Terminal focus by itself does not activate symbol conversion.
No executable lookup or additional model call is made.

For an unrecognized tool, say `Shell Mode`, `Shell Modus`, `Mode Shell` or
`Modo Shell` separately. Enter ends CLI mode. To exit without sending a key,
say `End Shell`, `Shell Ende`, `Fin du shell` or `Fin de shell`.
The mode persists through pauses and Shift+Enter. Clear, focus changes and
stopping discard the formatting state.

VIKI converts spoken character names only during CLI mode. Normal dictation
keeps the words, except for recognized addresses. The vocabulary supports
German, English, French and Spanish independently of the UI language.
Speak multi-word names in one turn. Examples in German and English follow.

~~~text
< kleiner als / less than          > größer als / greater than
, Komma / comma                    . Punkt / dot
- Minus / dash                     _ Unterstrich / underscore
: Doppelpunkt / colon              | Pipe / vertical bar
/ Schrägstrich / slash             \ Rückstrich / backslash
( Klammer auf / open paren         ) Klammer zu / close paren
{ geschweifte Klammer auf / open brace
} geschweifte Klammer zu / close brace
[ eckige Klammer auf / open bracket
] eckige Klammer zu / close bracket
~ Tilde                            # Raute / hash
' Hochkomma / single quote         " Anführungszeichen / double quote
$ Dollar                           & kaufmännisches Und / ampersand
^ Zirkumflex / caret               = gleich / equals
~~~

Speak `slash` for `/`, `backslash` for `\`, and `Punkt` or `dot` for `.`.
These words join path fragments, including across turns. Say `space` between
paths to start a new argument. For example, `cp slash src slash file dot txt
space slash dst slash file dot txt` produces `cp /src/file.txt /dst/file.txt`.
Check the text, then say your Enter key command separately to run it.
A pause alone never presses Enter. Speech recognition can mishear case,
punctuation or commands. CLI formatting bypasses prose and address rewriting.

After command detection, VIKI formats spoken addresses in each final result
before insertion into the draft or destination. For example, `info at example
Punkt de` becomes `info@example.de` and `www dot example dot com` becomes
`www.example.com`. Live output adds one space after sentence-ending periods and commas,
including at the end of a completed turn. Existing line breaks, decimal
separators and punctuation inside recognized addresses are preserved.
A sentence period immediately after a recognized email or web address is
omitted, including a separate period at the start of the next turn.
Within the same target, VIKI adds a missing space between successive turns
when the next text arrives. It keeps formatting flags only, without
retaining the previous transcript. The formatter never rewrites the
existing field, changes the case of ordinary words, or guesses whether two
names belong together in a username.

The formatter checks the last label against a bundled
[IANA root list](https://data.iana.org/TLD/tlds-alpha-by-domain.txt).
It performs no network lookup and cannot verify that an address exists.
Ambiguous words such as `ist` are skipped for plain domains without a
`www` prefix. Addresses split across completed turns may need correction.
Check the spelling before sending mail.

Use the sidebar to jump to input, warnings or voice commands on the
settings page. Save these changes while idle. Invoke shortcuts
with your intended field focused. A terminal command can change the target.

Configure the OpenAI provider and its Secret Service credential first.
Speech is streamed to OpenAI and can incur charges. The desktop client uses
[gpt-live-transcribe](https://developers.openai.com/api/docs/guides/realtime-transcription)
with 24 kHz mono PCM16, local speech detection and manual turn commits.
Pause briefly after a phrase. Only completed turns are inserted, in order.
The live indicator remains visible during the session. Stopping drains pending
turns. A focus change discards unfinished speech and late results for the
old destination. The same WebSocket stays open while VIKI rechecks the
destination or pauses recording. Resume speaking when the meter returns.
The ten-minute deadline and audio byte limit apply across all targets. Connection errors end the session.

Focus the target **after** starting VIKI. The default backend uses the AT-SPI
EditableText interface. It needs a writable field with a caret and no
selection. Optional virtual keyboard output requires write access to
`/dev/uinput` and the matching XKB layout, for example `de+nodeadkeys`.
It never reads a physical keyboard. It handles printable characters mapped
by the selected layout and falls back to targeted insertion for unsupported
characters. No automatic device permissions are installed. Never run the
desktop application as root. Terminals require virtual keyboard output.
Virtual keyboard output accepts a focused custom editor even if its accessibility
object lacks the standard editable, showing, sensitive or PID metadata. The
ambiguous-field rule applies when the editable flag is missing. If the editor
reports no focused field, the virtual keyboard can use an independently
verified foreground window. VIKI checks the GNOME focus bridge when available
and otherwise looks for one active AT-SPI top-level window. The warning-only
default allows printable output immediately. Select Pause for ambiguous fields
to disable that behavior. Recognized passwords and explicit read-only fields
still block output. No window-only target supports Clear or draft
transfer. If neither a field nor a foreground window can be verified, VIKI
pauses until it can identify a target again.

The optional GNOME Shell 51 extension lives in
`/usr/share/viki/gnome/viki-focus@peedy2495.github.io`. Packages do not install
it into the user profile. Copy the directory under
`~/.local/share/gnome-shell/extensions/`, sign out and back in if GNOME has
not discovered it, then use `gnome-extensions enable viki-focus@peedy2495.github.io`.
The extension returns a fresh random identifier on every window switch and
an empty response in the overview, during Shell dialogs or without a regular
window. The GUI discards queued keystrokes and old speech on target changes.
See [security limitations](../SECURITY.md) before enabling keyboard output.

Run `bash linux/tests/window-gnome.sh` after building on a GNOME 51 host with
Zenity to test window changes in a private headless session.

For one local diagnostic run only, start the desktop process with
`--test-focus-once`. It creates `$XDG_RUNTIME_DIR/viki-focus-test.log`
exclusively, with owner-only permissions. Existing files are never overwritten.
The trace records attempt numbers, relative times, role and state flags, the
previous eligibility verdict and pipeline stages. It contains no text, audio,
application names or keys. Logging stops after one hour, at 128 KiB or on exit.
A drained queue confirms event dispatch only, not application acceptance.

The three-second countdown for unknown fields and terminals controls warning
visibility only. Ambiguous focus shows a warning. Password roles pause capture
even if their warning is disabled. See [limitations](../SECURITY.md).

Speak a command as a separate utterance. Edit alternatives in settings, using
`|` as a separator. `input field` opens an editable floating draft. Type or
dictate at its current cursor. `Send Text` transfers that draft to the original
field through EditableText and never submits a message. The command does
nothing in direct mode. `direct input` switches back to external insertion.
`Delete all` clears the active draft or the complete supported external field.
All command aliases are case-insensitive. Say `Enter` or `Return` for Enter
and `Zeilenumbruch` for Shift+Enter. Existing custom line-break aliases stay
on Shift+Enter. The floating editor handles the keys locally. External key
presses require the virtual keyboard. Their effect depends on the application.
Enter can submit a message or execute a terminal command. No key is appended
automatically to dictated text or draft transfers.

## Tests

Use the desktop build above. Offline checks use synthetic data without
real microphone capture or an API request.

```sh
cargo test --workspace --locked
dbus-run-session -- build/portal-test
QT_QPA_PLATFORM=offscreen build/live-test --smoke-test
sh linux/tests/live-focus.sh
python3 linux/tests/smoke.py --bin-dir target/release
```

The focus test needs Xvfb, xauth, dbus-run-session and at-spi2-core.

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
