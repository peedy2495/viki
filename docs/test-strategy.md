# Test strategy and foundation acceptance

## Executable contract checks

Setup is in the [README](../README.md). Python/jsonschema are development tools.
After dependency installation, validation uses no network, keys, microphone or
devices. shared/testdata/manifest.json covers every positive/negative catalog
vector; unregistered data makes validation fail.

Checks cover:

- Nine valid Draft-2020-12 schemas, local references and formats including UUID.
- Provider/profile/layout/vocabulary examples and English/German message catalogs.
- Unknown versions/fields, secret fields, implicit recordings, unsafe endpoints,
  inconsistent IDs and dangling layer references.
- Unicode accents, newlines, Greek and emoji; RTL/composition data without claiming
  an actual IME implementation.
- Independent UI/layout/transcription languages.
- The entire data corpus with sockets and DNS blocked.
- Duplicate JSON keys and NaN/Infinity rejection.
- Identical nonempty translation keys and English fallback/locale precedence.

Native tests cover bounded PCM/WAV processing, cancellation, provider fields,
response normalization and redacted errors. Private D-Bus smoke tests cover
service/CLI flow, English/German help/status/errors, unsupported-locale fallback
and unchanged synthetic transcripts. They never open a real microphone/provider.
License/packaging checks require MIT notices and catalogs in package staging.
Loopback tests cover the multipart wire format and redirect handling. A mock
portal checks session activation, including rejection of stale signals. GTK
integration tests use real text widgets inside Xvfb and nested Weston with
synthetic transcripts. See [compatibility](compatibility.md) for limits.

## Subsequent test layers

| Layer | Planned evidence | Prerequisite |
| --- | --- | --- |
| Shared contracts | Same valid/invalid JSON vectors in Rust and Kotlin | Native parsers |
| State machine | Start/Stop/Cancel races, late responses, no double output | Session core |
| Provider | Fake transport/server, allowlist, errors, deadlines, size, redirects, redacted logs | Native adapter, no live account |
| Linux backends | Deterministic probes, layout changes, absent portals/rights/tray | Implemented adapters |
| Linux system | Fresh desktop/compositor sessions; X11 separately; Unicode/AltGr/dead keys/Compose | VM/device, explicit microphone/output permission |
| Android IME | InputType/EditorInfo, passwords, field/app changes including away/back, restart | Emulator/device from API 28 |
| Offline/privacy | No network for typing; no manual/clipboard/password upload; secret-free exports | Native instrumentation |
| UI/accessibility | HiDPI, monitors, TalkBack, contrast, orientation, tablet, RTL, localization | Implemented UI |
| Publication | Packages/APK, reproducible builds, CI and signed releases | Phase 5, with initial Linux packages brought forward |

All automated tests use synthetic audio/text. Never add production data or real
dictation to the repository. Paid API tests never run automatically; live checks
require explicit authorization and separate, unversioned credentials.

## Phase 1 acceptance criteria

1. Version every requested directory.
2. Document responsibilities, technology boundaries, nine backends, CLI,
   context binding and state transitions.
3. Provide versioned data formats with safe examples and negative vectors.
4. Specify transport, auth, field allowlist, errors and cancellation without a live call.
5. Pass contract validator and acceptance tests.
6. Distinguish proven foundations from planned functionality in compatibility,
   platform guides, security, roadmap and changelog.

## Evidence rules

Implemented and tested needs a commit, OS/desktop/SDK version, executed check and
result. Implemented, untested means native code without that evidence.
Experimental means an explicitly limited prototype. Planned is not a support
promise; Unsupported is an intentional boundary. See [compatibility](compatibility.md).
