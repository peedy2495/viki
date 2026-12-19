# VIKI architecture

Status: Linux MVP 0.0.2. See [release scope](docs/releases/0.0.2.md) and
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
| linux/daemon | Session service, capture state, provider requests and output safeguards |
| linux/cli | vikictl; all central controls without tray or global hotkeys |
| linux/gui | Qt controls, tray, portal shortcuts, preview and key setup |
| linux/input | Optional C GTK 4 input context, focus lifetime and Unicode commit |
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

- Linux: Rust service, CLI and adapters. A separate Qt 6 Widgets GUI uses C++17;
  the service has no GUI dependency. GUI/backend boundaries handle system colors,
  scaling and portals. Rust 1.100.0 and Cargo.lock are pinned; the GTK module subclasses GtkIMContextSimple.
- Android: Kotlin, InputMethodService/InputConnection, Compose for settings only,
  and a low-latency keyboard View. API 28 is the intended minimum. Keystore-backed
  secrets and DataStore for non-secret settings; no root/Accessibility dependency.
- Exchange data: UTF-8 JSON with Draft 2020-12 schemas. Python 3.11+ is development
  tooling only, never an application runtime dependency.
- Native provider adapters follow one specification. Transport details and model
  names do not belong in keyboard logic.
- English is the repository/source language. Localized messages live in shared
  catalogs; Rust embeds them at build time. Android resource integration remains
  planned. Locale selection never changes a transcript, layout or provider language.

Before phase 3, verify a stable SDK/Kotlin/Compose/Gradle combination using actual
API-28 device tests. No Android SDK compatibility is yet established. See
[verification limits](docs/sources.md).

## Linux flow and processes

1. A CLI/GUI/hotkey sends a semantic command.
2. The service checks capture permission, configuration and input context.
3. A recording creates a unique session bound to the target context.
4. Audio stays transient; only explicitly permitted data from a deliberately
   started recording may reach the selected provider.
5. Normalize the response, optionally apply local replacements and offer preview.
   Optional AI rewriting requires a separate opt-in.
6. Recheck context binding and output capability immediately before insertion.
   Never synthesize Enter to submit a message automatically.

The direct GTK path is opt-in. An application started with GTK_IM_MODULE=viki
registers a private socket on focus. Direct dictation checks this generation
before capture, before transport and again before commit. Focus loss closes
the socket and cancels pending work. Normal CLI and GUI recording is a separate
manual preview path. Only explicit copy uses the clipboard.

CLI and GUI use the user session bus, not an open TCP control port.
Service: `io.github.peedy2495.Viki1`; path: `/io/github/peedy2495/Viki1`;
interface: `io.github.peedy2495.Viki1.Control`. No root or blanket input-device
read access. See [interface signatures](docs/interfaces.md).

Select each backend by capabilities, not a single desktop name. Environment
variables are hints; actual probes and permission state decide. Prefer reliable
Unicode and minimal permissions. If safety cannot be established, do not insert
automatically. Manual selection must honor the same boundaries.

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

Target states: `idle`, `recording`, `transcribing`, `preview`, `committing`, `error`.
At most one voice session per platform instance. Each session has a new sessionId;
each future provider request envelope has a requestId. A private duplex socket identifies one focused input generation. Neither its
identity nor the layout, application or field content reaches the provider.

| Event | Before | After |
| --- | --- | --- |
| start | idle/error | recording, after permission checks |
| stop/silence/limit | recording | transcribing if audio exists |
| result | transcribing | preview or committing according to profile and context |
| confirm | preview | committing, only with a valid target |
| successful insertion | committing | idle |
| cancel | recording/transcribing/preview | idle; invalidate tokens, release resources |
| target change | recording/transcribing/preview | idle; cancel, never redirect output |
| failure | active state | error; discard audio and output intent |

Toggle starts in idle/error and stops in recording. It is busy in transcribing,
preview or committing. Stop without recording and repeated Cancel are idempotent.
Cancel cannot undo an already active atomic commit; report busy until it finishes.
Invalidate tokens before stopping transport; discard late responses. Never resume
audio/output intents after a crash. Current Start may discard an old unread preview.

## Versioning and security

Require `schemaVersion: 1`; reject unknown fields/versions. IDs under
`https://peedy2495.github.io/viki/schemas/v1/` are logical registry keys, not
published downloads. Resolve references locally. Breaking changes need a new
major version and explicit migration. Validate an entire settings import before
an atomic replacement; failure leaves the existing configuration unchanged.

See [data rules](docs/data-formats.md), [provider contract](shared/providers/SPEC.md),
[security](SECURITY.md) and [test strategy](docs/test-strategy.md).

## Current implementation

The Rust service owns audio, provider transport, notifications and the
single-use preview. The Qt window uses stable GetStatus responses and delegates
commands to vikictl. Portal actions have a fixed allowlist. Settings import and
profile rendering remain planned. See [wire protocol](docs/interfaces.md).
Preview expires after five minutes. The GUI separately clears displayed text
after five minutes, on close, or when another session begins.

CLI argument/help presentation lives in each binary's options module. Shared
locale lookup has no Clap or GUI dependency. Native diagnostics retain English
keys/codes; the CLI translates their display. Shared schemas/catalogs own data;
packaging copies them and includes the MIT notice without maintaining parallel
translation files. See [localization](docs/localization.md).
