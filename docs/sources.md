# Quellen und Prüfgrenzen

Am 2026-12-19 wurden folgende Primärquellen zur Spezifikation abgerufen:

- [JSON Schema Draft 2020-12](https://json-schema.org/draft/2020-12): Grundlage
  für die lokalen Datenverträge, keine Laufzeit-Netzabhängigkeit.
- [OpenAI File transcription](https://developers.openai.com/api/docs/guides/speech-to-text):
  Multipart-Upload und modellabhängige Sprachen-/Vokabularparameter. Nur Dokumentation
  gelesen; kein API-Aufruf und kein Anspruch auf getestete Providerkompatibilität.
- [Android InputMethodService](https://developer.android.com/reference/android/inputmethodservice/InputMethodService):
  native IME-Grenze; Implementierungsdetails und Geräteverhalten bleiben zu testen.
- [Android Releases](https://developer.android.com/about/versions): Orientierung
  für die geplante API-Matrix. Die gelieferte Übersichtsseite enthält ältere
  Standangaben; daraus wird kein aktueller höchster stabiler SDK-Stand abgeleitet.

Linux-Portal-/Compositorfähigkeiten, native Bibliotheksversionen sowie Android-
Build-Toolchain und neuester stabiler SDK-Stand werden erst vor dem jeweiligen
MVP anhand offizieller Dokumentation und konkreter Probes/Builds festgelegt.
