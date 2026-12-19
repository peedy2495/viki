# VIKI – Voice-Integrated Keyboard Input

**Your voice is your keyboard.**

VIKI is a cross-platform open-source project for system-wide voice input on
Linux and a native Android keyboard with integrated speech recognition.
The authoritative requirements and development phases are in
[description.md](description.md).

## Project status

Phase 1 is complete: monorepository, architecture, interfaces, versioned data
formats, provider specification and test strategy with offline contract checks.

Phase 2 delivers the **0.0.2 Linux MVP**. Launch `viki` for Qt desktop controls,
explicit preview and shortcut setup. Bind `vikictl dictate` for direct input
in compatible GTK 4 editors using `GTK_IM_MODULE=viki`. Other applications use
preview and optional manual copy. See the [Linux guide](linux/README.md).

Android and subsequent expansion phases have not started.

[Downloads](https://github.com/peedy2495/viki/releases) include DEB, RPM, a source
archive and SHA-256/SHA-512 checksums. See the
[0.0.2 scope and limitations](docs/releases/0.0.2.md).

1. Foundations – complete
2. Linux MVP – implemented for a limited GTK 4 target, wider testing open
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

Python 3.11 or later is required for development checks only. Install dependencies
once; subsequent contract checks need no network, credentials or provider call.

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
.venv/bin/python scripts/validate.py
.venv/bin/python -m unittest discover -s tests -v
```

JSON schemas and catalogs have positive/negative synthetic examples. Python is
not a runtime dependency of the applications. Native build, usage and test
commands are in [linux/README.md](linux/README.md). GitHub Actions builds and tests
Linux packages; Android directories remain placeholders.

## Project language

Repository documentation, code comments and development metadata use English.
Applications use localized message catalogs with English fallback. UI language,
keyboard layout and transcription language are independent; multilingual test
content and layout data are intentional exceptions to the repository language.

## License

VIKI is available under the [MIT license](LICENSE).
