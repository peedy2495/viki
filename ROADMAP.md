# VIKI – Roadmap

## Phase 1 – Grundlagen: abgeschlossen

- [x] Monorepository mit Linux-, Android-, Shared-, Asset-, Dokumentations-
  und Skriptverzeichnissen anlegen.
- [x] Architektur, Technologiegrenzen und Verantwortlichkeiten dokumentieren.
- [x] Neun Linux-Backend-Schnittstellen, CLI-/D-Bus-Vertrag und Android-
  Lebenszyklus-/Kontextbindung definieren.
- [x] Gemeinsame versionierte Schemas für Einstellungen, Provider, Profile,
  Vokabular, Layouts, Anfragen, Ergebnisse und Fehler erstellen.
- [x] Sieben Profilvorlagen und synthetische Katalog-/Vertragsdaten anlegen.
- [x] Providervertrag mit Transport, Daten-Allowlist, Geheimnisbehandlung,
  Deadline, Abbruch und Fehlernormalisierung spezifizieren.
- [x] Offline-Validierung und Akzeptanztests für die gemeinsamen Verträge bereitstellen.
- [x] Teststrategie, Kompatibilitätsmatrix, Plattformanleitungen und Sicherheitsregeln
  festlegen; Implementierungs- und Testgrenzen ausdrücklich kennzeichnen.

Abnahme: `scripts/validate.py`, `python -m unittest discover -s tests -v` und
`git diff --check`; Ergebnisse in [docs/phase1-acceptance.md](docs/phase1-acceptance.md).
Umfang und offene Plattformnachweise stehen in
[docs/test-strategy.md](docs/test-strategy.md).

## Phase 2 – Linux MVP: in Arbeit (0.0.1)

- [x] Rust 1.100.0, Workspace und Cargo.lock für Dienst, CLI und Adapter festlegen.
- [ ] Wayland-/Desktop-/Portal-/Audio-Fähigkeiten erkennen; sichere Backendauswahl.
- [x] Begrenzte flüchtige PipeWire-/WAV-Audiopipeline implementieren; reale Mikrofontests offen.
- [x] Nativen Mock- und OpenAI-kompatiblen Adapter implementieren; Allowlist-/Antworttests ohne Netz.
- [ ] Vollständige HTTP-Transporttests und ausdrücklich freigegebene Live-API-Tests.
- [ ] Sichere, kontextgebundene Unicode-Ausgabe ohne automatisches Absenden.
- [x] `vikictl`, Sitzungsdienst, Zustandswechsel und `vikictl doctor`.
- [x] Manuell konfigurierbare Desktop-Shortcuts über CLI ermöglichen.
- [ ] Native Portal-Hotkeys, Layout-/Fokusadapter und Qt-Oberfläche.
- [x] GitHub Actions für DEB/RPM/Quellarchiv und SHA-256-/SHA-512-Dateien, Releaseversion 0.0.1.
- [ ] Tatsächliche Desktopkompatibilität nachweisen und Matrix aktualisieren.

## Phase 3 – Android MVP: nicht begonnen

- [ ] Aktuelle stabile SDK-/Kotlin-/Compose-/Gradle-Kombination prüfen; API 28 verifizieren.
- [ ] Native IME und Einstellungen, Keystore und DataStore.
- [ ] Nutzbare deutsche QWERTZ-/englische QWERTY-Layouts und Layoutwechsel.
- [ ] Mikrofon, Provider, direkte kontextgebundene Ausgabe, Passwortsperren.
- [ ] Offline-Eingabe und ausbleibende Übertragung manueller Daten nachweisen.

## Phase 4 – Ausbau: nicht begonnen

- [ ] Weitere elf internationale Layoutvarianten gemäß description.md.
- [ ] Weitere Linux-Backends und desktopabhängige Integration.
- [ ] Lokale Vorschläge, Wörterbuch, erweiterte Profilverarbeitung und Themes.
- [ ] Erweiterte Konfiguration und weitere Bedien-/Tastaturfunktionen.

## Phase 5 – Veröffentlichung: nicht begonnen

- [x] Erste Linux-DEB-/RPM-Pakete und Quellarchiv in Phase 2 vorziehen.
- [ ] Android-APK und vollständig reproduzierbare Builds.
- [x] Erste Linux-CI-Pipeline mit Paketinstallations- und D-Bus-Tests.
- [ ] Vollständige automatisierte Plattformtests.
- [ ] Vollständige Build-/Installations-/Nutzungsdokumentation.
- [ ] Release-Versionierung und signierte Veröffentlichungen.
- [ ] Open-Source-Lizenz festlegen und privaten Sicherheitsmeldekanal bestätigen.

Die Grundlagenprüfung ersetzt keine native Funktionalität. Phase 2 ist beauftragt. Weitere Folgephasen werden
nur nach weiterem Auftrag umgesetzt; echte kostenpflichtige API-Aufrufe bleiben
gesondert freigabepflichtig.
