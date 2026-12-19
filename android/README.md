# VIKI for Android

Status: native IME architecture specified; no app or APK implemented.
Intended minimum: Android 9 / API 28.

| Directory | Planned responsibility |
| --- | --- |
| app | Compose settings, permissions, Keystore and DataStore |
| keyboard | InputMethodService, InputConnection and native keyboard View |
| layouts | Build integration of shared declarative layout data |
| themes | Platform colors and rendering |
| tests | Future JVM, instrumentation and IME tests |

## Build

There is no Gradle configuration or Android manifest yet. Before phase 3, verify
and pin current stable SDK, Kotlin, Compose, Gradle and plugin versions against
API 28. No untested build compatibility is claimed. See
[docs/sources.md](../docs/sources.md) for sources and outstanding verification.

## Tests

After the setup in the [main README](../README.md), from the repository root:

```sh
.venv/bin/python scripts/validate.py
.venv/bin/python -m unittest discover -s tests -v
```

These check shared contracts, not Android functionality. Device tests must
cover passwords, EditorInfo/InputType, offline input, IME restarts and field/app
changes during transcription. Layouts will come from `shared/layouts`, without
manually maintained copies. Application strings will use native Android resources
with shared catalog keys; no Android runtime integration is implemented yet.

## Installation

No APK or activatable keyboard exists yet. The future guide must explain APK
installation, IME activation, switching back and on-demand microphone permission.
Neither root nor Accessibility Service is required for ordinary input. No shared
API key will be embedded in the APK.
