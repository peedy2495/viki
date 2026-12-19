# Pre-push structural review

Date: 2026-12-19. Reviewed in the currently selected Codex session as requested;
no separate model, delegated reviewer or additional development phase was started.

## Scope and conclusions

The monorepository keeps independent native platform roots and shared versioned
data. Application localization belongs in shared catalogs; CLI argument handling
belongs in each binary's options module. The Rust message resolver depends on
neither Clap nor a GUI. English fallback is explicit, never another available
translation chosen for an unsupported system language.

Stable English command/IPC/error identifiers are separate from translated
presentation. Transcripts remain content, not UI strings. Android resource
integration remains planned and no Android implementation is implied.

## Findings resolved before push

| Finding | Resolution |
| --- | --- |
| Mixed repository and application languages | English documents/base metadata; shared en/de application catalogs and policy |
| Hardcoded notifications and inconsistent CLI language | Message IDs, localized options/help/status/errors and English fallback tests |
| Incomplete installed docs broke relative links | Stage the full documentation tree and share data through a relative symlink |
| DEB staging would dereference the shared-data link | Preserve symlinks; check staged links and installed DEB/RPM links |
| Asynchronous preview output could remain pending at exit | Flush stdout explicitly before returning |
| No declared license or packaged notice | MIT LICENSE, inherited Cargo metadata, RPM SPDX field and installed notices |

The message schema and manifest cover both catalogs. Validation requires matching
nonempty keys, matching locale filenames and existing native message references.
Package payload tests compare actual staged MIT notices/catalogs and resolve
documentation links. CI additionally compares files after package installation.

## Evidence and limits

Before push: nine schemas and 30 contract vectors pass, 15 Python tests and
16 Rust tests pass, fmt/clippy and the isolated D-Bus smoke test pass. The smoke
test covers English/German CLI, unsupported-locale fallback and unchanged
synthetic transcripts. No microphone, external provider or paid API was used.

No blocking structural issue remains for this scope. Actual desktop notification
rendering, Android resources, focus-safe insertion and the Qt GUI remain outside
the verified implementation. The existing session engine can be extracted from
the daemon entry point when further backend/state complexity justifies it.
The published 0.0.1 tag and assets are not replaced by this change.
