# Sources and verification limits

The following primary sources were read on 2026-12-19:

- [JSON Schema Draft 2020-12](https://json-schema.org/draft/2020-12): basis for
  local data contracts, not a runtime network dependency.
- [OpenAI file transcription](https://developers.openai.com/api/docs/guides/speech-to-text):
  multipart uploads and model-dependent language/vocabulary parameters. Only
  documentation was read; no API call or verified live compatibility is claimed.
- [Android InputMethodService](https://developer.android.com/reference/android/inputmethodservice/InputMethodService):
  native IME boundary; implementation details and device behavior remain to test.
- [Android releases](https://developer.android.com/about/versions): orientation for
  the planned API matrix. The supplied overview contained older status dates;
  no current highest stable SDK version was inferred from it.

Linux portal/compositor capabilities and Android toolchain/latest stable SDK
must be verified using official documentation and concrete probes/builds before
the relevant MVP. Linux now pins Rust 1.100.0 and Cargo.lock; Qt integration is
still planned. No new external facts are asserted by the language translation.
