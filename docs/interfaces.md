# Interface contract v1

These contracts guide Rust/Kotlin adapters. The Linux MVP subset is recorded in
[release notes](releases/0.0.3.md); not every backend is implemented. Async work
requires a deadline and cancellation. Release resources on error, cancellation
and process exit.

## Common types

- `Result<T>`: success or a structured error; never raw HTTP bodies, credentials,
  audio or transcript text as an error message.
- `Availability`: available, permission-required, unavailable or unknown, plus
  stable diagnostic codes and declared capabilities. Probes must not record,
  type or trigger unsolicited permission dialogs.
- `TargetContext`: local opaque token, generation and sensitive/canCommit/
  identityReliable flags; no surrounding text.
- `SessionHandle`: owner of a recording and transient resources.
- `AudioBuffer`: owned bounded memory/stream with MIME type, length and duration;
  no exportable device/file paths.
- `CommitReceipt`: complete or partial, without text content. Never automatically
  retry a partial write.
- Additional platform errors: busy, not-configured, not-available, invalid-state,
  unrepresentable and partial-commit.

## Linux backends

Every backend has `probe() -> Availability`, a stable ID and `close()`.
Capabilities may change during a session and require reselection. Automatic
fallback must neither request higher permissions nor repeat a partial commit.

| Contract | Operations | Obligations |
| --- | --- | --- |
| GlobalShortcutBackend | register(action, chord) -> binding; unregister(binding); activated(action) event | Respect portal/desktop grants, report conflicts, keep CLI alternative |
| TextInputBackend | capabilities() -> Unicode/layout/permission properties; commit(text, target) -> CommitReceipt | Recheck target, never submit automatically; reject unrepresentable characters before output |
| KeyboardLayoutBackend | current() -> layout/variant/group; watch() -> changes | Handle XKB, AltGr, dead keys and Compose; revalidate output plans on layout change |
| WindowFocusBackend | capture() -> TargetContext; isCurrent(target) -> bool; watch() | Do not log titles/content; unreliable identity prevents automatic output |
| OverlayBackend | show(status, target); update(status); hide() | Do not steal focus or change target; alternative GUI if unsupported |
| TrayBackend | publish(status, actions); remove() | StatusNotifierItem where available; failure must not block CLI/cancellation |
| AudioBackend | devices(); start(options) -> SessionHandle; stop(handle) -> AudioBuffer; cancel(handle); level events | On-demand microphone, live size/time limits, release device on cancellation |
| NotificationBackend | notify(code, actions); dismiss(id) | Redacted localized status only, no transcript or secrets |
| SecretStorageBackend | put(providerId, secret); get(providerId) -> SecretHandle; delete(providerId) | Linux Secret Service; locked storage fails, never plaintext fallback; handle is not serializable |

TextInputBackend receives a one-time output intent with TargetContext. Missing identity
pauses live output. The virtual keyboard needs an eligible field or verified
foreground window. Never request blanket device reads for layout detection.

Current environment probes cover session type, desktop hints, Wayland/X11,
D-Bus, portals, protocols, uinput, layout and audio. Doctor contains concrete,
redacted findings only.

## Linux D-Bus control

The running application owns `io.github.peedy2495.Viki.Desktop` on the user
session bus and exports the same interface at `/Window`. No activation file
is shipped. CLI clients address the resolved unique owner.

| Method | Contract |
| --- | --- |
| `Control(s action) → s` | start, toggle, stop or cancel. Returns ok or a stable error code |
| `Status() → s` | idle, paused, connecting, recording or finishing |
| `Doctor() → a{ss}` | state, api-config, text-input and optional last-error. No credentials or content |
| `Show()` | Present settings |
| `Quit()` | Cancel capture, discard pending output and exit |
| `LiveDictation(b cancel) → b` | Compatibility method for toggle or cancel |

A successful control reply acknowledges the action only. Provider completion
is asynchronous. No transcript retrieval or classic recording method exists.

## Android adapters

- EditorContext.capture/invalidate/isCurrent(token): tied to IME lifecycle and
  InputConnection. Classify EditorInfo/InputType before every recording/commit;
  password flags disable voice entirely.
- KeyboardRenderer.render(layout, layer, editorKind): process declarative data
  locally. UI, layout and transcription languages are independent. Composing is
  an extension point, not implemented Asian-IME support.
- TextCommitter.commit(text, target): current InputConnection/commitText only;
  never performEditorAction automatically after transcription.
- AudioCapture, TranscriptionProvider, SecretStorage and SettingsRepository
  follow Linux-equivalent privacy/cancellation boundaries. Keystore protects
  keys; DataStore does not store secrets.
- A manually pressed Enter may perform the appropriate EditorInfo action; that
  manual input path is separate from transcription.

## Repository and provider boundaries

SettingsRepository import/export follows settings.schema.json and checks IDs
against installed layout/profile/vocabulary catalogs. Never export secrets or
platform secret handles. Users configure credentials separately after import.

TranscriptionProvider.capabilities, transcribe(request, AudioBuffer, cancellation)
and cancel(requestId) follow the [provider contract](../shared/providers/SPEC.md).
Post-processing needs a separate future interface; no rewriting provider is enabled.

### GNOME focus bridge

The optional GNOME Shell bridge implements `io.github.peedy2495.Viki.Focus.Current`
at `/io/github/peedy2495/Viki/Focus` on `org.gnome.Shell`. Its string result is
an ephemeral generation UUID or empty when no output is allowed. A lost
bridge invalidates an existing binding. The client never logs the identifier.
