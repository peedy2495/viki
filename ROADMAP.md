# VIKI roadmap

## Phase 1 – Foundations: complete

- [x] Create versioned Linux, Android, shared-data, asset, documentation and script directories.
- [x] Document architecture, technology boundaries and responsibilities.
- [x] Define nine Linux backend interfaces, CLI/D-Bus contract and Android context/lifecycle binding.
- [x] Define versioned settings, provider, profile, vocabulary, layout, request, result and error schemas.
- [x] Supply seven profile templates and synthetic catalog/contract data.
- [x] Specify provider transport, field allowlist, secrets, deadlines, cancellation and errors.
- [x] Provide offline validation and acceptance tests for shared contracts.
- [x] Establish test strategy, compatibility matrix, platform instructions and security rules,
  explicitly distinguishing implementation from evidence.

Acceptance: `scripts/validate.py`, `python -m unittest discover -s tests -v` and
`git diff --check`. Historical results are in
[docs/phase1-acceptance.md](docs/phase1-acceptance.md); scope and outstanding
platform evidence are in [docs/test-strategy.md](docs/test-strategy.md).

## Phase 2 – Linux MVP: in progress (0.0.1)

- [x] Pin Rust 1.100.0 and Cargo.lock for the native service, CLI and adapters.
- [ ] Detect Wayland/desktop/portal/audio capabilities and select safe backends.
- [x] Implement bounded transient PipeWire/WAV capture; real microphone tests remain open.
- [x] Implement native mock and OpenAI-compatible adapters with offline field/response tests.
- [ ] Complete HTTP transport tests and separately authorized live API tests.
- [ ] Implement safe context-bound Unicode output without automatic submission.
- [x] Implement `vikictl`, session service, state changes and `vikictl doctor`.
- [x] Allow manually configured desktop shortcuts through the CLI.
- [ ] Implement native portal shortcuts, layout/focus adapters and Qt GUI.
- [x] Add GitHub Actions for DEB/RPM/source/checksum files and development release 0.0.1.
- [x] Establish English repository content and shared English/German application localization.
- [x] Adopt MIT licensing in source and package metadata.
- [ ] Verify desktop compatibility and update the matrix with actual evidence.

## Phase 3 – Android MVP: not started

- [ ] Verify a current stable SDK/Kotlin/Compose/Gradle combination and API 28 support.
- [ ] Implement native IME and settings, Keystore and DataStore.
- [ ] Implement usable German QWERTZ and English QWERTY layouts with switching.
- [ ] Implement microphone, provider, context-bound insertion and password protections.
- [ ] Verify offline manual input and absence of manual-input data transmission.

## Phase 4 – Expansion: not started

- [ ] Add the other eleven international layout variants in description.md.
- [ ] Add Linux backends and desktop-specific integration.
- [ ] Add local suggestions, dictionary, extended profile processing and themes.
- [ ] Expand configuration and other requested keyboard/input features.

## Phase 5 – Publication: not started

- [x] Bring initial Linux DEB/RPM packages and source archive forward into phase 2.
- [ ] Build Android APK and fully reproducible builds.
- [x] Add initial Linux CI with package installation and D-Bus tests.
- [ ] Complete automated platform testing.
- [ ] Complete build, installation and usage documentation.
- [ ] Establish release versioning and signed releases.
- [x] Select the MIT open-source license.
- [ ] Confirm a private vulnerability reporting channel.

Foundation checks do not prove native functionality. Phase 2 is authorized;
subsequent phases need another request. Paid API calls always require separate
explicit authorization.
