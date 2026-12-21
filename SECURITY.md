# Security and privacy

Live capture requires deliberate activation. The running GUI owns the
recording, audio transport, field checks and pending output. The CLI never
auto-starts it. As with other session-bus clients, only use trusted local
applications. The key stays in Secret Service and is looked up for each
new stream. No transcript or key is returned by the control interface.
Closing the bar cancels pending speech and destroys the WebSocket. Audio
already sent cannot be recalled.

## Experimental desktop live mode

The GUI owns a deliberately started WebSocket capture. It watches
AT-SPI focus events and checks the target before insertion. It keeps the session
socket open across target changes but stops capture during validation,
clears partial audio and ignores results from previous targets. The floating editor
can transfer a draft only to its previously bound accessibility object.
Recognized password roles always suspend recording. Some applications omit
protected metadata, including custom PIN widgets and visibility-only masks.
Do not dictate secrets or use untrusted applications. Warning duration never
delays output. Spoken Clear can erase the full contents of a supported field.

The optional uinput backend has broader authority than targeted insertion.
If no focused field is reported, the ambiguous-field rule can allow printable
keystrokes and explicitly spoken Enter or Shift+Enter commands into a verified
active window. Applications can interpret these as submission or execution.
Speech recognition can misidentify a command. No submission key is appended
to ordinary speech or draft transfers. A window identity cannot detect
an unreported same-window caret change or distinguish a hidden password field.
With that rule set to warning only or disabled, audio may reach the cloud
and characters may trigger application actions outside a text editor. Select
Pause for ambiguous fields to avoid window-only capture. Known protected
targets never fall back to a window. The optional GNOME extension runs inside
Shell and exposes only a random focus generation, never a title or text.
A focused object may lack editability metadata. The corresponding warning
rule can be configured to pause instead. The keyboard cannot atomically bind
a kernel key event to a window. A focus race,
held modifiers, Caps Lock or a mismatched layout can redirect or alter input.
Use targeted insertion when this is unacceptable. No device grant, privileged
service, physical key monitoring or automatic submission is installed.

## Mandatory boundaries

- Do not automatically process ordinary keystrokes, surrounding text, clipboard
  content or passwords externally. Manual Android input must work offline.
- Only deliberately started recordings may reach the selected provider; include
  vocabulary only after explicit configuration. Visible capture status, time/size
  limits and cancellation are mandatory.
- Password fields disable voice/cloud processing, suggestions, learning, storage
  and logging. Context/field/app changes invalidate active voice requests.
- Check the bound target generation immediately before committing text. Never
  insert into another field or automatically submit a message.
- Use Linux Secret Service and Android Keystore-backed storage. No shared API
  keys in APKs or plaintext fallback. Use established platform libraries for
  cryptographic primitives.
- Exports must not contain secrets or secret handles. Logs/diagnostics must not
  contain audio, transcripts, keys, headers or foreign error response bodies.
- No root access or blanket physical-input-device read permissions. Request
  only permissions required for the selected capability.
- Keep TLS verification enabled. Never redirect audio or Authorization headers;
  no URL/query credentials. HTTP is limited to explicitly configured loopback.
- Clipboard is an explicit fallback only. Optional AI rewriting has no access to
  commands or tools. Treat transcripts as data, not executable instructions.

## Threats and planned evidence

| Threat | Boundary | Evidence |
| --- | --- | --- |
| Keys in export/log | Protected storage, strict fields, local error codes | Export negative vectors exist; full native log checks remain open |
| Output to another field | Session/target generation, pre-commit validation, cancellation | Synthetic focus-loss, generation and password tests; wider device checks open |
| Silent manual-input upload | Separate offline/voice paths, transport allowlist | Contract exists; network instrumentation remains open |
| Uncontrolled cost | Explicit start, no automatic retry, limits | Synthetic stream tests; live provider checks open |
| Unauthorized input | Capability probes, minimal rights, no blind fallback | Contract exists; desktop tests remain open |
| Malformed imported data | Strict schemas, reference checks, atomic import | Schemas/tooling exist; native import remains open |

Audio belongs in memory only for the active session. A future codec requiring
an audio temporary file would need an explicit architecture review, restrictive
permissions and error cleanup. Releasing memory does not guarantee physically
overwriting every copy. After upload, provider data-handling rules also apply;
local cancellation cannot undo external processing.

## Reporting

Do not put real keys, recordings or private text in public issues. Use GitHub
Private Vulnerability Reporting for confidential reports if enabled. A private
reporting channel has not yet been confirmed; if absent, request confidential
contact first without disclosing details. No response-time commitment is made yet.
