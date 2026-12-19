# Interface contract v1

These contracts guide Rust/Kotlin adapters. The Linux MVP subset is recorded in
[release notes](releases/0.0.2.md); not every backend is implemented. Async work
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

TextInputBackend receives a one-time output intent with TargetContext. Without
reliable focus identity, offer preview only; an unchecked confirmation does not
replace binding. Users may choose an explicitly enabled clipboard fallback for
manual transfer. Never request blanket device reads for layout/focus detection.

Current environment probes cover session type, desktop hints, Wayland/X11,
D-Bus, portals, protocols, uinput, layout and audio. Doctor contains concrete,
redacted findings only.

## Linux D-Bus control

Bus and object identifiers are in ARCHITECTURE.md.

| Method | Input/output | CLI |
| --- | --- | --- |
| BindInput | (b restricted, s layout) -> (h descriptor) | GTK 4 module only |
| Dictate | () -> (s sessionId), direct start or stop | vikictl dictate |
| Start | () -> (s sessionId) | vikictl start |
| Toggle | () -> (s sessionId), started/stopped session | vikictl toggle |
| Stop | () -> () | vikictl stop |
| Cancel | () -> () | vikictl cancel |
| Preview | () -> (h descriptor), single-use private UTF-8 stream | vikictl preview |
| GetStatus | () -> (s state, s sessionId), empty ID without session | vikictl status |
| Doctor | () -> (a{ss} diagnostics) | vikictl doctor |

Signal: `StateChanged(s state, s sessionId)`. Error names use
`io.github.peedy2495.Viki1.Error.<Code>`, e.g. Busy, PermissionDenied or
NotConfigured. Repeated Start while active is busy. D-Bus message bodies never
contain audio, keys or transcript text. Native settings UI and protected
storage handle configuration/keys, not secret-bearing shell arguments.

Ordinary CLI/diagnostics do not disclose content. Explicit `vikictl preview` is
an exception: it reads the private descriptor once and neutralizes terminal
controls before displaying text. D-Bus contains only the descriptor. Start may
discard an old preview; Stop/Cancel remain idempotent.

Protocol keys, state identifiers and error codes stay English and stable.
Current Doctor values use message IDs such as `diag.no-text-input` for guidance;
CLI presentation resolves those IDs in the user's locale. D-Bus clients should
not parse translated CLI text. Localization never changes transcript bytes.

### Linux direct input

BindInput replaces the current focus generation. The descriptor carries a
private Unix stream. Each frame has a four-byte unsigned big-endian byte count,
then UTF-8 data (up to 400000 bytes). Zero length requests a focus/privacy
check. The module replies with one byte of value 1 for a positive check or
after emitting the GTK commit signal. This acknowledges dispatch only. A
widget may still filter or truncate input. Any other response, disconnect or
two-second timeout invalidates the generation. Never retry a missing receipt.

Dictate needs a live unrestricted peer. Focus out, client replacement, a
watched layout change or sensitivity change invalidates the peer. The module
never reads text, key streams or selection content for VIKI. Single-line
Unicode bypasses key mapping. Control characters, line separators and empty
results fall back to preview. The module checks focus and visibility again
synchronously before emitting commit. No simulated keys or submission.
Ordinary Start and Toggle remain preview commands. Recording mode is set at
start and never upgraded by a stop command.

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
