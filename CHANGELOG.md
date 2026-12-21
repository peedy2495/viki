# Changelog

## 0.0.3 – 2026-12-21

- Suppress trailing dictation periods on recognized email and web addresses.

- Keep the live connection across focus changes and suppress stale results.
- Use the supplied silver VIKI logo, a single settings page with section
  navigation and one portal recording toggle suggesting Ctrl+Space.

- Consolidate capture and transcription in the live desktop application.
  Remove vikid, systemd and D-Bus activation, classic preview, GTK input
  module and IBus integration. Route the CLI directly to the running app
  and add optional XDG login startup.

- Limit spoken symbol conversion to CLI mode and support German, English,
  French and Spanish aliases plus explicit shell mode controls.

- Support a spoken Shell prefix through the existing live transcription prompt.

- Keep CLI formatting active across turns and join spoken path separators.

- Prompt for literal Linux CLI syntax and preserve shell punctuation in live dictation.

- Separate case-insensitive Enter and Shift+Enter voice commands. Keep
  previous custom line-break phrases on Shift+Enter.

- Add a fixed live transcription hint for email and web addresses and a local
  formatter for spoken address separators. Normalize spacing after commas
  and sentence-ending periods in live output. Separate consecutive turns
  and prompt for grammatical capitalization across pauses.

- Show light gray audio bars and mark digital full-scale peaks in red.

- Validate the GNOME focus generation separately from the AT-SPI field,
  preventing repeated recording restarts in a stationary editor or terminal.
  Ignore duplicate field notifications and stale focus-out events.
- Replace the desktop tabs and tray with a movable live microphone bar and
  system-themed settings. Show metered speech and paused states separately.
  Keep diagnostics in the CLI.

- Route printable virtual keyboard output through the ambiguous-field policy
  when only the active window is known. Add an optional GNOME 51 focus bridge
  and invalidate old window generations on application switches.

- Accept focused custom editors for virtual keyboard output independently of
  EditableText support. Add a bounded, opt-in field eligibility trace.

- Advertise the key capabilities needed for udev keyboard classification.
  Distinguish missing uinput write access, missing focus and unsupported edits.

- Add experimental live OpenAI transcription, configurable field warnings,
  an editable floating draft and optional XKB-based virtual keyboard output.
  Restrict the transfer command to drafts and never submit messages.

## 0.0.2 – 2026-12-19

- Add a native Qt 6 control window, tray, preview, manual copy, OpenAI key setup
  and opt-in GlobalShortcuts portal bindings with CLI alternatives.
- Add an optional GTK 4 input method and a separate dictate command. Bind each
  request to a focus generation and check privacy before direct Unicode commit.
- Probe desktop services, portal support, Wayland globals and keyboard layout.
- Test HTTP multipart transport, X11/Wayland GTK input and a mock shortcut portal.
- Ship desktop assets, the input module and binaries in DEB/RPM packages.

- Use English for repository documentation, specification, comments and development metadata.
- Add shared English/German application catalogs, locale selection and English fallback;
  keep transcription language and content independent of the UI locale.
- Localize Linux CLI presentation/help and desktop notifications while preserving
  stable command names, IPC identifiers and diagnostic/error codes.
- Adopt the MIT license and include its notice in source, DEB and RPM packages.
- Preserve installed documentation links through complete documentation staging
  and a shared-data symlink; retain that symlink in DEB payloads.
- Flush explicit terminal preview output before process exit.
- Record the pre-push structural review in docs/structure-review.md.

## 0.0.1 – 2026-12-19

- Begin phase 2 with native Rust CLI/session service, diagnostics and cancellable
  voice processing using bounded, transient PipeWire capture.
- Add mock/OpenAI-compatible transcription adapters with Secret Service,
  limits, redirect rejection and redacted error codes.
- Add explicit single-use terminal preview through a private file descriptor;
  automatic text injection remains disabled without reliable focus identity.
- Add native unit tests and private D-Bus tests with synthetic data.
- Build/test x86_64 DEB/RPM, release-commit source archive and SHA-256/SHA-512
  files through GitHub Actions. Tags publish verified prereleases.

## Foundations before 0.0.1

### 2026-12-19 – Phase 1

- Create the complete Linux, Android and shared-data monorepository structure.
- Document architecture, nine Linux backend contracts, CLI/D-Bus interface and
  Android context/lifecycle boundaries.
- Add eight v1 JSON Schema contracts, seven profile templates, provider examples
  and synthetic layout, vocabulary, request, result and error data.
- Specify provider field allowlist, endpoint security, secret boundaries,
  cancellation, limits and error codes.
- Add offline contract validation, positive/negative vectors and acceptance tests.
- Document security, test strategy, compatibility, platform instructions and
  working rules; no native application or subsequent phase was implemented then.

### 2026-12-19 – Initialization

- Create a public GitHub repository with the specification, README and `.gitignore`.
