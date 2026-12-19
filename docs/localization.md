# Language and localization

## Repository policy

Use English for documentation, product requirements, source comments, identifiers,
commit messages, release notes and development logs. Non-English text belongs in
locale resources or intentional layout/vocabulary/Unicode test content.
VIKI is MIT licensed; retain the [license notice](../LICENSE) in redistribution.

## Single source for application messages

shared/locales/en.json is the English source/fallback; de.json is the initial
German translation. Both use messages.schema.json and identical flat message keys.
Their metadata and keys stay English. Message namespaces distinguish CLI/help,
notification, diagnostics, errors, states and profile names. English base profile
names are data defaults; future UIs resolve profile.<id> without changing IDs.

The Rust i18n module and Qt resources embed these files at build time. There is no runtime file
lookup, external translation service or separate hand-maintained Linux catalog.
Packaged JSON comes from the same source; editing an installed JSON file does
not change an already compiled executable. Add a locale to the schema-valid
catalog set, native selection and tests, then rebuild.

## Linux locale selection

Use the first nonempty value in this order:

1. VIKI_UI_LANGUAGE
2. LC_ALL
3. LC_MESSAGES
4. LANG

Resolve region/encoding/modifier suffixes to the supported base language, e.g.
de_CH.UTF-8 -> de. C/POSIX and unsupported locales use English. An explicit but
unsupported override falls back to English rather than a lower-priority variable.
Missing individual translations also fall back to English defensively; CI still
requires complete catalogs.

```sh
VIKI_UI_LANGUAGE=de vikictl --help
VIKI_UI_LANGUAGE=en vikictl doctor
VIKI_UI_LANGUAGE=de vikid --demo
```

GUI, CLI and daemon select independently from their own startup environment. Configure
the user service environment if desktop notifications need a different locale.
This does not change `vikid --language`, keyboard layout or transcription content.
The portable uiLocale setting is specified but not yet imported by the native
runtime. Current locale configuration is environmental, not an implemented GUI.

## Protocol versus presentation

Commands, flags, D-Bus method names, state identifiers, diagnostic keys and error
codes remain stable English. Doctor carries message IDs for human guidance;
the CLI resolves them locally. Status labels, state display, errors, help and
notification text are localized. Routine service logs keep English technical
codes. Never parse translated CLI text as an IPC contract.

Transcripts and domain terms are user content. Preserve them even when they are
in a different language from the interface. Do not send UI messages, locale
preferences or arbitrary settings to a transcription provider. UI changes never
imply cloud rewriting, different output text or a new transcription language.

## Android boundary

Android has no implemented runtime yet. Its eventual UI must use native resource
localization derived from/reconciled with these shared semantic keys, including
RTL/accessibility requirements. This work does not start phase 3 or claim a
working Android localization adapter. Plural/interpolation support should be
added with an established localization mechanism when real messages require it.

## Checks

Contract validation verifies metadata, key parity and nonblank messages. Native
unit tests verify precedence/region fallback and message lookup. Private D-Bus
smoke tests verify English/German CLI help, status, diagnostics, errors and
unchanged synthetic transcript content without microphones or external services.
