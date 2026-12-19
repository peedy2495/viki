# Security and privacy

VIKI 0.0.2 provides opt-in GTK 4 direct dictation and an independent manual
preview. Direct mode trusts the local user session, the selected editor and its
input context. An untrusted same-user process with session bus access is outside
this boundary. No automatic output is available without a registered peer.
A GTK commit receipt confirms dispatch, not acceptance by the application.
Manual preview does not inspect unrelated applications. Terminal scrollback,
copied text, clipboard managers and target documents may retain content.
Unread previews expire after five minutes.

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
| Output to another field | Session/target generation, pre-commit validation, cancellation | GTK focus-loss, away/back and hidden-field tests; wider device checks open |
| Silent manual-input upload | Separate offline/voice paths, transport allowlist | Contract exists; network instrumentation remains open |
| Uncontrolled cost | Explicit start, no automatic retry, limits | Loopback HTTP allowlist and redirect tests; live provider checks open |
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
