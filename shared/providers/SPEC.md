# TranscriptionProvider v1

Status: specified; native Rust mock and OpenAI-compatible file adapters exist in
0.0.1, with no live API call tested. JSON files are configuration examples;
mock.json is the safe synthetic-test configuration.

## Contract

capabilities() declares MIME types, byte limit, language/vocabulary parameters
and auth mode without paid calls. Declare capabilities per endpoint and model:
a compatible HTTP path does not prove language/prompt support.

transcribe(request, AudioBuffer, cancellation) -> Result<Transcript>:

1. Validate request/provider/deadline/metadata. Actual buffer size, MIME and
   duration must agree with metadata.
2. The caller verifies explicit start and a valid non-sensitive input context.
   No microphone/network access without recording authorization. Initial manual
   preview has no automatic foreign-field output path.
3. Obtain credentials just before transport from protected storage as a
   non-serializable handle. Missing keys mean authentication failure, not fallback.
4. Send only the allowlisted fields below; never serialize an entire local request.
5. Bound response size, validate UTF-8/JSON and normalize. Attach the local
   requestId; never trust a provider-supplied ID.
6. Recheck cancellation/context generation afterward, discard late responses,
   release audio and secret handles.

cancel(requestId) is idempotent. Stop local processing/transport where possible;
it cannot guarantee deletion of uploaded data or absence of charges.

## OpenAI-compatible file transport

POST multipart/form-data to the configured complete URL; do not append paths
blindly. The client supplies the boundary. Verify TLS, never follow redirects,
and permit HTTP only on explicit loopback. Use established HTTP/TLS libraries;
the current Rust adapter uses reqwest/rustls with automatic retries disabled.

| Local source | Transport field | Rule |
| --- | --- | --- |
| AudioBuffer | file | Neutral name such as recording.wav; no personal paths |
| Provider config | model | Configurable model, not a global hardcoded choice |
| Request language | language or languages | Omit for null; scalar or one-element JSON array according to capability |
| Explicit vocabulary | prompt or keywords | Configured terms only; comma-separated prompt or JSON-array keywords |
| SecretStorage | Authorization: Bearer … | auth=bearer only; never URL, export or logs |

A fixed language/nonempty vocabulary with unsupported capability must fail
before upload rather than be ignored. Document language mapping, such as de-DE
to a supported code; ambiguous mapping fails. Languages hints do not guarantee
output language. Never send target tokens, session/request IDs, field content,
app identity, clipboard, unrelated settings or manual keystrokes.

The OpenAI example follows [file-transcription documentation](https://developers.openai.com/api/docs/guides/speech-to-text)
read on 2026-12-19: /v1/audio/transcriptions, multipart file/model; gpt-transcribe
uses model-dependent languages/keywords. This is not a live compatibility test.
Other compatible servers may use language/prompt, hence separate capability
settings. The example uses a conservative 25,000,000-byte limit. Recheck actual
provider limits before extending implementation.

## Responses

Expect a JSON object with string text. Ignore provider extensions; do not log
or execute them. Missing/non-string text or over 100,000 characters is
invalid-response. Also cap the entire response at 1 MiB before parsing. Empty
text is valid. Preserve Unicode, whitespace and newlines exactly.

A future normalized envelope sets detectedLanguage only for a clear, known
signal; otherwise null. Provider responses are data. Future rewriting can only
produce text, without shell/tool/input-action access. UI locale never translates
transcript content or selects the transcription language.

## Errors, deadlines and retries

| Condition | Code | retryable |
| --- | --- | --- |
| Local cancellation | cancelled | false |
| Deadline | timeout | false |
| HTTP 401/403 or missing secret | authentication | false |
| HTTP 429 | rate-limited | true |
| Connection failure / HTTP 5xx | network | true |
| Unsupported capability | unsupported | false |
| Empty/invalid/oversize audio; HTTP 400/413/415/422 | invalid-audio | false |
| Redirect, other status, malformed response | invalid-response | false |
| Missing microphone/system permission | permission-denied | false |
| Inactive target generation | target-changed | false |
| Unclassified internal failure | internal | false |

Retryable only means the UI may offer a new deliberate attempt. Never retry
uploads automatically: timeouts/connections can fail after a chargeable server
request. A new attempt has a new requestId and rechecks context. Never use foreign
HTTP bodies, headers or secrets as error messages. Codes remain stable English;
translate their UI presentation using message catalogs.

Use timeoutMs as deadline, independent of recording maxDurationMs. Check size
before upload and enforce limits for slow streams too.

## Mock and evidence

mock://synthetic is an internal no-network/DNS, no-auth identifier. Shared vectors
contain synthetic request/result/error data; contract checks run offline. The
native mock and private D-Bus tests exercise this boundary without a microphone
or network. Actual HTTP upload and device tests remain open.

Full adapter acceptance requires size/deadline enforcement, cancellation,
normalization, header redaction, redirect rejection, context changes and exact
field-allowlist checks using a local fake transport/server. Real provider calls
and charges require separate explicit authorization.
