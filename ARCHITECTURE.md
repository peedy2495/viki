# VIKI architecture

Status: Linux MVP 0.0.3. See [release scope](docs/releases/0.0.3.md) and
[changes](CHANGELOG.md).

The product requirements in [description.md](description.md), including privacy
boundaries, take precedence over technical implementation choices.

## Boundaries and reuse

VIKI is a monorepository containing independent native Linux and Android apps.
Share versioned JSON data, specifications, test vectors and interaction principles.
The MVPs do not require a shared native runtime core or Rust/Kotlin FFI. This
keeps the Android IME lifecycle independent of Linux session integration.

| Area | Responsibility |
| --- | --- |
| linux/cli | vikictl; all central controls without tray or global hotkeys |
| linux/gui | Qt recording bar, settings, portal shortcuts, live dictation and key setup |
| linux/backends | Independent native system adapters and shared Rust support |
| linux/packaging, linux/tests | Packages and native integration tests |
| android/app | Settings, permissions, Keystore and DataStore |
| android/keyboard | IME, input connection, rendering and capture |
| android/layouts, android/themes | Platform integration of shared layouts and themes |
| android/tests | Future device/IME tests |
| shared | Platform-neutral schemas, catalogs, locale messages and synthetic vectors |
| assets | Shared branding/icons; the Linux icon ships alongside the GUI |
| scripts, tests | Development validation and acceptance checks |

## Technology choices

- Linux: Qt 6 Widgets, C++17 and a Rust CLI with native diagnostics.
  Rust 1.100.0 and Cargo.lock are pinned.
- Android: Kotlin, InputMethodService/InputConnection, Compose for settings only,
  and a low-latency keyboard View. API 28 is the intended minimum. Keystore-backed
  secrets and DataStore for non-secret settings; no root/Accessibility dependency.
- Exchange data: UTF-8 JSON with Draft 2020-12 schemas. Python 3.11+ is
  development, packaging and desktop-build tooling only, never an application
  runtime dependency.
- Native provider adapters follow one specification. Transport details and model
  names do not belong in keyboard logic.
- English is the repository/source language. Localized messages live in shared
  catalogs; Rust embeds them at build time. Android resource integration remains
  planned. Locale selection never changes a transcript, layout or provider language.

Before phase 3, verify a stable SDK/Kotlin/Compose/Gradle combination using actual
API-28 device tests. No Android SDK compatibility is yet established. See
[verification limits](docs/sources.md).

## Linux flow and processes

The Qt application owns the recording bar, settings, portal, live stream
and output queue. It registers one non-activatable session bus name.
The CLI resolves the unique owner before sending a control request.
Doctor probes local capabilities independently. No process waits for new
requests after the application exits. Optional login startup uses XDG
autostart. Short-lived PipeWire and Secret Service helpers belong to the GUI.

## Android flow

Manual keys are processed locally through InputConnection. Network code receives
no surrounding text, clipboard or ordinary keystrokes. Only the microphone
control starts voice processing.

`onStartInput` creates a context generation; `onFinishInput`, field/app changes,
connection loss and password classification invalidate it. An asynchronous
result may be committed only to the same still-active generation. Switching
away and back does not revive an old request. Preview does not waive the final
check immediately before commitText. Password fields disable capture, cloud,
suggestions, learning, logging and storage. Ordinary input works offline.

## Sessions and concurrency

One live session can be connecting, recording, paused or finishing.
Stop ends capture before draining outstanding transcript turns and keystrokes.
Cancel and exit destroy pending work. Focus changes invalidate pending output for the old target.
The idle state has no WebSocket or audio capture. A session is limited to ten
minutes. See the [control contract](docs/interfaces.md).

## Versioning and security

Require `schemaVersion: 1`; reject unknown fields/versions. IDs under
`https://peedy2495.github.io/viki/schemas/v1/` are logical registry keys, not
published downloads. Resolve references locally. Breaking changes need a new
major version and explicit migration. Validate an entire settings import before
an atomic replacement; failure leaves the existing configuration unchanged.

See [data rules](docs/data-formats.md), [provider contract](shared/providers/SPEC.md),
[security](SECURITY.md) and [test strategy](docs/test-strategy.md).

## Current implementation

Portal actions and CLI requests share the same live control methods.
Settings import and profile rendering remain planned.
The live bar displays normalized energy from the existing 20 ms PCM frames.
It clears its meter on pause or stop and opens no second capture device.

CLI argument/help presentation lives in the CLI options module. Shared
locale lookup has no Clap or GUI dependency. Native diagnostics retain English
keys/codes; the CLI translates their display. Shared schemas/catalogs own data;
packaging copies them and includes the MIT notice without maintaining parallel
translation files. See [localization](docs/localization.md).

## Experimental live Linux session

The desktop controller owns the editable draft, focus generation, visible
capture state and settings. The Rust CLI controls this running application.
The desktop client streams PCM from PipeWire directly to a fixed OpenAI
WebSocket endpoint. It never forwards typed text, application contents or
a draft to the transcription service. One WebSocket belongs to the dictation session.
Switching targets resets local speech detection and clears uncommitted remote
audio. Commit generations are consumed in order alongside completed turns.
Stale completions cannot trigger commands or text insertion.

The speech detector emits local turn boundaries. The transcript queue matches
completed items with server commit IDs before dispatching a standalone command
or text. A timed warning does not delay this queue. The target adapter uses
AT-SPI role, state and caret metadata independently of the output method.
Draft transfer and clearing require targeted editing support. The virtual
keyboard queues preflighted printable text using the configured layout.
An initial `Shell:` marker in a completed transcript selects CLI formatting
without a second model call. Its payload is never dispatched as a voice action.
Only explicit, standalone Enter and line-break commands can queue Return
or Shift+Return. Every queued stroke rechecks the target generation.
