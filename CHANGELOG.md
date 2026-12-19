# Changelog

## 0.0.1 – 2026-12-19

- Phase 2 begonnen: native Rust-CLI und Sitzungs-D-Bus-Dienst, Diagnose und
  abbrechbare Sprachpipeline mit flüchtiger PipeWire-Aufnahme.
- Mock- und OpenAI-kompatibler Transkriptionsadapter mit Secret Service, Limits,
  Redirect-Verbot und redigierten Fehlercodes.
- Explizite einmalige Terminalvorschau über privaten Dateideskriptor; automatische
  Texteingabe bleibt ohne verlässliche Fokusidentität gesperrt.
- Native Unit- und isolierte D-Bus-Tests mit synthetischen Daten.
- GitHub Actions baut und prüft DEB/RPM für x86_64, Quellarchiv aus Release-Commit
  und SHA-256-/SHA-512-Dateien. Tags veröffentlichen geprüfte Prereleases.

## Grundlagen vor 0.0.1

### 2026-12-19 – Phase 1: Grundlagen

- Vollständige Monorepository-Struktur für Linux, Android und gemeinsame Daten angelegt.
- Architektur, neun Linux-Backend-Verträge, CLI-/D-Bus-Schnittstelle und
  Android-Kontext-/Lebenszyklusgrenzen dokumentiert.
- Acht JSON-Schema-v1-Verträge, sieben Profilvorlagen, Providerbeispiele und
  synthetische Layout-/Vokabular-/Request-/Result-/Fehlerdaten erstellt.
- Provider-Spezifikation einschließlich Übertragungs-Allowlist, Endpunktsicherheit,
  Geheimnisgrenzen, Abbruch, Limits und Fehlercodes definiert.
- Offline-Vertragsvalidator, positive/negative Testvektoren und Akzeptanztests ergänzt.
- Sicherheitsanforderungen, Teststrategie, Kompatibilitätsmatrix, Plattformanleitungen
  und Arbeitsregeln dokumentiert. Keine native Anwendung oder Folgephase implementiert.

### 2026-12-19 – Initialisierung

- Öffentliches GitHub-Repository mit Projektspezifikation, README und `.gitignore` angelegt.
