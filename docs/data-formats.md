# Shared data formats v1

All JSON uses UTF-8 and `schemaVersion: 1`. Reject unknown fields, duplicate keys,
non-finite numbers and unknown major versions. Schema defaults must not silently
supply missing settings; required values are explicit.

| Schema in shared/schemas | Purpose | Example |
| --- | --- | --- |
| settings | Portable settings without secrets | shared/testdata/valid/settings.json |
| provider | Endpoint/model and declared transport capabilities | shared/providers/*.json |
| profile | Preview, punctuation, opt-in processing and replacements | shared/profiles/*.json |
| vocabulary | Voluntarily configured domain terms | shared/vocabulary/synthetic.json |
| layout | Declarative layers, rows, keys, Unicode and actions | shared/layouts/synthetic.json |
| transcription-request | Local request envelope without audio bytes | shared/testdata/valid/request.json |
| transcription-result | Normalized transcript | shared/testdata/valid/result.json |
| provider-error | Stable codes without foreign error text | shared/testdata/valid/error.json |
| messages | Locale and flat application-message catalog | shared/locales/en.json, de.json |

Schema IDs are local registry keys, not network dependencies. Draft 2020-12 is
specified [here](https://json-schema.org/draft/2020-12). scripts/validate.py checks
schemas, formats and semantic rules offline. Native implementations must follow
the same vectors; the Python tool is not a production settings importer.

## Settings and identifiers

IDs are stable lowercase identifiers. Provider IDs must be unique within an
export and the selected provider must exist. The active layout must be enabled;
layout/profile/vocabulary IDs must exist in the installed catalog. Development
validation uses shared/ catalogs; user catalog integration remains future work.

UI locale, layout locale and transcription language are independent. Language
syntax is an intentionally restricted BCP-47-like subset, not a complete registry
check. Null transcription language means automatic detection. Native adapters
must also verify the languages actually supported by the selected model.

recording.maxDurationMs limits capture; silenceTimeoutMs null disables silence
stopping. Enforce time/byte limits during capture. Clipboard/statistics are off
in the example. Audio/transcript history storage is forbidden in v1.

Provider data contains an auth mode, never keys/secret references. Endpoints
must not contain userinfo, query or fragment. Require HTTPS; HTTP only on
localhost or numeric loopback. LAN HTTP is not an implicit local-server exception.
Native transport must not disable TLS checks or follow redirects. Apply these
rules to embedded settings providers too.

## Profiles and vocabulary

Seven profile templates share safe defaults: preview on, post-processing off,
punctuation preserved, no trailing space. They do not implement automatic style
transformations yet. Base names are English; UI presentation uses profile.<id>
message keys without changing stored IDs.

Future replacements are ordered, literal, case-sensitive, non-regex operations.
Apply each rule once left-to-right to the previous rule's output. Empty search
terms are forbidden. Verbatim must bypass replacements and rewriting at runtime.
Automatic/none punctuation are requested capabilities to negotiate, not implied
support. A backend must not silently ignore unsupported settings.

Vocabulary is separate from the transcript: up to 500 unique terms of at most
200 characters each. Only explicitly configured terms may accompany audio;
never derive them from manual typing.

## Layouts

Named layers contain rows of keys. Each key defines exactly one of output,
action or targetLayer. Unicode output is independent of label; width is relative,
alternatives are long-press characters. Key IDs are unique per layer. Default
and referenced layers must exist. Direction prepares RTL; inputMode distinguishes
direct input from future composition.

synthetic.json is a tiny contract-test layout, not a usable German/English keyboard.
The 13 requested layouts remain for MVP/expansion phases. Android will build from
the shared source, without manually maintained copies in android/layouts.
Multilingual letters are layout data, not violations of repository language policy.

## Runtime envelopes

Requests contain metadata, IDs, language and permitted vocabulary; audio is a
separate transient buffer. userInitiated true records the explicit-action
requirement but cannot replace real permission/context checks. TargetToken and
sessionId remain local. Only the provider field allowlist may leave the device.

Empty transcript text is valid. Normalization preserves Unicode, whitespace and
newlines. Locally attach/check requestId against active work. Errors carry code
and retryable only; user messages come from local catalogs. Development contract
files are not runtime audio/request history.

## Message catalogs

messages.schema.json defines locale, version and a flat messages map. Require
nonempty strings, identical keys and unique locale identifiers. English is the
source/fallback. Translations, Unicode test vectors, vocabulary and key outputs
are intentional non-English content. See [localization](localization.md).
