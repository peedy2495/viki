# Changelog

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
