# VIKI – Voice-Integrated Keyboard Input

**Your voice is your keyboard.**

VIKI is a cross-platform open-source project for system-wide voice input on
Linux and a native Android keyboard with integrated speech recognition.
The authoritative requirements and development phases are in
[description.md](description.md).

## Project status

Phase 1 is complete: monorepository, architecture, interfaces, versioned data
formats, provider specification and test strategy with offline contract checks.

Phase 2 now runs live Linux dictation in one desktop application. Start
`viki`, focus your editor and use the microphone or `vikictl toggle`.
The gear opens settings. The CLI controls only the running application.
Closing the bar ends the session. No VIKI background service is required.
See the [Linux guide](linux/README.md) for upgrades and limitations.

Android and subsequent expansion phases have not started.

[Downloads](https://github.com/peedy2495/viki/releases) include DEB, RPM, a source
archive and SHA-256/SHA-512 checksums. See the
[0.0.3 scope and limitations](docs/releases/0.0.3.md).

1. Foundations – complete
2. Linux MVP – live desktop build, wider testing open
3. Android MVP – planned
4. Expansion – planned
5. Publication – planned, with initial Linux packaging brought forward

Further phases require a separate request. See [ROADMAP.md](ROADMAP.md) and
[CHANGELOG.md](CHANGELOG.md).

## Documentation

- [Architecture](ARCHITECTURE.md) and [interfaces](docs/interfaces.md)
- [Data formats](docs/data-formats.md) and [provider contract](shared/providers/SPEC.md)
- [Test strategy](docs/test-strategy.md) and [compatibility](docs/compatibility.md)
- [Linux](linux/README.md) and [Android](android/README.md)
- [Localization](docs/localization.md) and [security](SECURITY.md)

## Validate the foundations

Python 3.11 or later is required for development checks and packaging. It is not a runtime dependency
of the applications. Install dependencies once; subsequent contract checks
need no network, credentials or provider call.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
.venv/bin/python scripts/validate.py
.venv/bin/python -m unittest discover -s tests -v
```

JSON schemas and catalogs have positive/negative synthetic examples. Native
build, usage and test commands are in [linux/README.md](linux/README.md). GitHub
Actions builds and tests Linux packages; Android directories remain placeholders.

## Project language

Repository documentation, code comments and development metadata use English.
Applications use localized message catalogs with English fallback. UI language,
keyboard layout and transcription language are independent; multilingual test
content and layout data are intentional exceptions to the repository language.

## License

VIKI is available under the [MIT license](LICENSE).
