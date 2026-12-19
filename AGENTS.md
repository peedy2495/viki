# Working rules for VIKI

## Basis and scope

Local agents also follow `/home/Peedy/Projects/skills/SKILL.md` when available;
resolve its relative references from its own directory. This local tooling
configuration is not a build prerequisite for contributors.
`description.md` is the product specification. Explicit current user requests
limit scope. Phase 2 is authorized; do not begin another phase without a request.

## Language and licensing

- Use English for project documentation, specifications, source comments,
  identifiers, development logs, commit messages and release notes.
- Localize application text through shared message catalogs. English is the
  source and fallback language; German is the first additional locale.
- Keep UI locale, keyboard layout and transcription language independent.
- Translation resources and intentional multilingual test/layout/vocabulary
  content may contain other languages. Never translate a user's transcript
  merely because the UI locale changes.
- Keep command names, IPC identifiers, diagnostic keys and error codes stable
  and English; translate their presentation to users.
- VIKI uses the MIT license in `LICENSE`; retain its copyright and license notice
  when distributing project sources or binaries. Third-party dependencies retain
  their own licenses.

## Project rules

- Architecture and contracts: `ARCHITECTURE.md`, `docs/interfaces.md`,
  `docs/data-formats.md`, `shared/providers/SPEC.md`.
- Linux and Android are independent native applications; shared data belongs
  under `shared/`. Do not replace native applications with a web frontend.
- The security and privacy boundaries in `SECURITY.md` are mandatory.
- Never make paid API calls without explicit authorization. Automated tests use
  synthetic data and mock responses without external network access.
- Never version secrets, real recordings, real transcripts or personal input.
  Diagnostic output must not contain text content.
- Data-format changes need versioned schemas and positive/negative vectors;
  never silently migrate a major schema version.
- Register new JSON catalog data in `shared/testdata/manifest.json`.
- Keep locale catalogs complete with identical message keys and English fallback.
- Track progress in ROADMAP.md and completed changes in CHANGELOG.md. Distinguish
  planned, implemented and tested functionality in the compatibility matrix.

## Checks

After installing `requirements-dev.txt` once:

```sh
python3 scripts/validate.py
python3 -m unittest discover -s tests -v
cargo fmt --all -- --check
cargo clippy --workspace --all-targets --locked -- -D warnings
cargo test --workspace --locked
cargo build --workspace --locked
dbus-run-session -- python3 linux/tests/smoke.py --bin-dir target/debug
git diff --check
```

Use `.venv/bin/python` where appropriate. Platform instructions are in
`linux/README.md` and `android/README.md`. The Linux workspace is buildable;
Android is not yet buildable. Never report unexecuted platform tests as passed.
