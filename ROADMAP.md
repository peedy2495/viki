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

- [x] Add multilingual shell symbol formatting with prose and address tests (unreleased).

- [x] Handle prompt-marked CLI commands beyond the local command list (unreleased).

- [x] Support multi-turn CLI path dictation and explicit argument spaces (unreleased).

- [x] Add CLI dictation hints and test shell text preservation offline (unreleased).

- [x] Separate the Enter and Shift+Enter live voice commands (unreleased).

- [x] Add live address and casing hints and test turn spacing offline (unreleased).

- [x] Pin Rust and Cargo.lock for the daemon, CLI and adapters.
- [x] Probe desktop, portal, audio, Wayland and layout capabilities with conservative fallback.
- [x] Bound transient PipeWire/WAV capture and implement configurable OpenAI-compatible transport.
- [x] Test synthetic HTTP requests, response handling, allowlists and redirect rejection.
- [x] Implement the session service, CLI and doctor, Qt controls and optional tray in 0.0.2.
- [x] Replace the tray and tabs with a floating live meter and settings-only window (unreleased).
- [x] Provide desktop-configured CLI shortcuts and optional portal bindings.
- [x] Implement context-bound GTK 4 Unicode commits, focus invalidation and password rejection.
- [x] Verify GTK 4 widgets under nested Weston and Xvfb. Document desktop limits.
- [x] Package DEB/RPM, tracked sources, checksums, MIT license and localized application text.
- [ ] Verify physical desktop sessions, microphone, portal grants, floating bar and separately authorized live API use.

## Phase 2 – Live-only Linux architecture (0.0.3)

- [x] Remove the classic daemon, preview transport, GTK module, IBus engine and activation files.
- [x] Route controls and diagnostics directly to the running application.
- [x] Reuse the session connection across focus changes and reject stale turns.
- [x] Combine settings on one page and request one global recording toggle.
- [x] Add optional desktop login startup and check shutdown on an isolated bus.

## Phase 2 extension – Continuous dictation (experimental)

See the [Linux dictation requirements](description.md#continuous-linux-dictation-phase-2-design).

- [x] Separate streaming transcription, target tracking and optional uinput output.
- [x] Keep sentence periods out of recognized email and web addresses.
- [x] Process synthetic audio turns and ordered completion events without a provider call.
- [x] Add per-category warnings, timed display and recording pauses.
- [x] Add configurable spoken commands, editable drafts and draft-only transfer without submission.
- [x] Check synthetic caret insertion, password detection and XKB mapping.
- [ ] Verify authorized live audio, real WebSocket service behavior and device delivery.
- [x] Add an opt-in diagnostic run for field eligibility and output stages.
- [x] Support ambiguous-field keyboard output using a verified foreground window and optional GNOME 51 bridge.
- [x] Test combined field and GNOME window validation, real generation changes and passive desktop status checks.
- [ ] Verify direct input in Brave and T3 Code, including switching between applications.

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
