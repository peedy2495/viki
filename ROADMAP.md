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

## Phase 2 – Linux MVP: implemented in 0.0.2

- [x] Pin Rust and Cargo.lock for the daemon, CLI and adapters.
- [x] Probe desktop, portal, audio, Wayland and layout capabilities with conservative fallback.
- [x] Bound transient PipeWire/WAV capture and implement configurable OpenAI-compatible transport.
- [x] Test synthetic HTTP requests, response handling, allowlists and redirect rejection.
- [x] Implement the session service, CLI and doctor, Qt controls and optional tray.
- [x] Provide desktop-configured CLI shortcuts and optional portal bindings.
- [x] Implement context-bound GTK 4 Unicode commits, focus invalidation and password rejection.
- [x] Verify GTK 4 widgets under nested Weston and Xvfb. Document desktop limits.
- [x] Package DEB/RPM, tracked sources, checksums, MIT license and localized application text.
- [ ] Verify physical desktop sessions, microphone, portal grants, tray and separately authorized live API use.

Direct input currently covers compatible GTK 4 editors. Additional desktop
backends belong to phase 4. See [evidence](docs/compatibility.md).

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
