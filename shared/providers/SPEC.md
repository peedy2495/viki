# TranscriptionProvider v1

Status: spezifiziert; nativer Rust-Mock und OpenAI-kompatibler Datei-Adapter
in 0.0.1 implementiert, ohne echten API-Aufruf getestet. Die
JSON-Dateien in diesem Verzeichnis sind Konfigurationsbeispiele; `mock.json`
ist der sichere Standard für synthetische Vertragsprüfungen.

## Vertrag

`capabilities()` liefert unterstützte MIME-Typen, Byte-Grenze, Sprachenparameter,
Vokabularparameter und Authentifizierungsart ohne kostenpflichtigen API-Aufruf.
Fähigkeiten sind pro Endpunkt **und Modell** zu deklarieren. Ein kompatibler
HTTP-Pfad allein beweist weder Sprachen- noch Prompt-Unterstützung.

`transcribe(request, AudioBuffer, cancellation) -> Result<Transcript>`:

1. Request, Provider, Deadline und Audio-Metadaten gegen die lokalen Verträge
   prüfen; reale Bufferlänge, MIME-Typ und Dauer dürfen Metadaten nicht widersprechen.
2. Expliziten Benutzerstart und gültigen, nicht sensiblen Kontext durch den
   Aufrufer prüfen lassen. Ohne Aufnahmefreigabe kein Mikrofon-/Netzzugriff.
3. Optionales Geheimnis nur unmittelbar vor Transport aus geschütztem Speicher
   als nicht serialisierbaren Handle beziehen. Ein fehlender Schlüssel ist
   `authentication`, kein Anlass für einen externen Fallback.
4. Nur die nachfolgende Feld-Allowlist senden; keine automatische Weitergabe
   beliebiger Felder aus dem lokalen Request.
5. Antwortgrößen begrenzen, UTF-8/JSON prüfen und normalisieren. Die lokale
   requestId übernehmen, nie eine vom Anbieter gelieferten ID vertrauen.
6. Cancellation und Kontextgeneration nach der Antwort erneut prüfen. Späte
   Antworten verwerfen. Audio und Geheimnis-Handles anschließend freigeben.

`cancel(requestId)` ist idempotent. Es stoppt die lokale Verarbeitung und den
Transport soweit möglich; es garantiert nicht, dass bereits übertragene Daten
beim Anbieter gelöscht werden oder keine Kosten entstanden sind.

## OpenAI-kompatibler Datei-Transport

Ein konfigurierter vollständiger Endpunkt erhält ein `POST` mit multipart/form-data.
`endpoint` ist die vollständige URL; es wird kein Pfad blind angehängt.
Der HTTP-Client setzt die Multipart-Boundary. Transport ist TLS-geprüft und
verfolgt keine Redirects. HTTP ist nur am expliziten Loopback-Endpunkt erlaubt.
Das native TLS-/HTTP-Backend wird später über eine etablierte Bibliothek integriert.

| Lokale Quelle | Transportfeld | Regel |
| --- | --- | --- |
| AudioBuffer | `file` | Neutraler Dateiname `recording.wav` o. ä.; keine Benutzerpfade |
| Provider-Konfiguration | `model` | Konfigurierbarer Modellname, nicht global hardcodiert |
| Request-Sprache | `language` oder `languages` | Bei null weglassen; Einzelwert bzw. JSON-Array mit einer Sprache gemäß Adapterfähigkeit |
| Explizites Vokabular | `prompt` oder `keywords` | Nur konfigurierte Begriffe; Prompt als kommagetrennte Liste, Keywords als JSON-Array |
| SecretStorage | `Authorization: Bearer …` | Nur bei auth=bearer, niemals in URL, Export oder Logs |

Bei einer festen Sprache oder nicht leerem Vokabular und `unsupported` muss der
Adapter vor Übertragung `unsupported` liefern, statt Einstellungen zu ignorieren.
Sprachabbildung (etwa `de-DE` auf einen unterstützten Sprachcode) ist explizit
zu dokumentieren; unklare Abbildung ist ein Fehler. `languages` ist ein
modellabhängiger Sprachenhinweis, keine Garantie der Ausgabesprache.
Keine Übertragung von Zieltoken, Session-/Request-ID, Feldinhalt, App-Identität,
Zwischenablage, anderen Einstellungen oder manuellen Tastatureingaben.

Die OpenAI-Beispielkonfiguration basiert auf der am 2026-12-19 abgerufenen
[Dateitranskriptions-Dokumentation](https://developers.openai.com/api/docs/guides/speech-to-text):
`/v1/audio/transcriptions`, multipart, `file` und `model`; das dort beschriebene
`gpt-transcribe` verwendet u. a. `languages`/`keywords`. Das Beispiel ist kein
ausgeführter Kompatibilitätstest. Andere OpenAI-kompatible Server können
`language`/`prompt` verwenden; deshalb sind diese Fähigkeiten getrennt konfiguriert.
Das Beispiel limitiert Dateien konservativ auf 25.000.000 Bytes. Tatsächliche
Providergrenzen werden vor einer Implementierung erneut geprüft.

## Antwort und Normalisierung

Erwartet wird ein JSON-Objekt mit `text` als String. Providerzusätze werden
ignoriert und nie protokolliert oder als Befehle interpretiert. Ein fehlendes,
falsch typisiertes oder über 100.000 Zeichen langes `text` ergibt
`invalid-response`; die native Implementierung begrenzt zusätzlich die gesamte
Antwort auf 1 MiB, bevor sie JSON parst. Leerer Text ist ein gültiges Ergebnis.

Bei eindeutigem Sprachsignal wird `detectedLanguage` gesetzt; bei fehlender,
mehrdeutiger oder unbekannter Kennung bleibt es null. Text einschließlich
Whitespace und Unicode bleibt unverändert. Providerantworten werden niemals
ausgeführt; spätere Nachbearbeitung darf nur Text erzeugen und hat keinen
Zugriff auf Shell, Tools oder Eingabeaktionen.

## Fehler, Zeitlimits und Wiederholungen

| Situation | Code | retryable |
| --- | --- | --- |
| Lokaler Abbruch | cancelled | false |
| Deadline erreicht | timeout | false |
| HTTP 401/403 oder fehlendes Geheimnis | authentication | false |
| HTTP 429 | rate-limited | true |
| Verbindungsfehler / HTTP 5xx | network | true |
| Nicht unterstützte Fähigkeit | unsupported | false |
| Leere/ungültige/zu große Audiodaten; HTTP 400/413/415/422 | invalid-audio | false |
| Unzulässiger Redirect, sonstiger HTTP-Status oder fehlerhafte Antwort | invalid-response | false |
| Mikrofon-/Systemfreigabe fehlt | permission-denied | false |
| Zielgeneration nicht mehr aktiv | target-changed | false |
| Nicht klassifizierbarer interner Fehler | internal | false |

`retryable` bedeutet nur, dass die UI einen neuen bewussten Versuch anbieten
kann. Es gibt keine automatischen Upload-Wiederholungen, da ein erfolgter
Serveraufruf trotz Timeout/Verbindungsabbruch kostenpflichtig sein kann.
Ein neuer Versuch bekommt eine neue requestId und muss erneut den Zielkontext
prüfen. HTTP-Bodies, Header und Zugangsdaten sind keine Fehlermeldungen.

Deadline stammt aus `timeoutMs`; Aufnahmeende wird unabhängig davon über
`maxDurationMs` begrenzt. Die Größenbegrenzung greift vor dem Upload. Die
zukünftigen Clients müssen beide Limits auch bei langsamen Streams einhalten.

## Mock und Nachweis

`mock://synthetic` ist eine interne Kennung ohne Netzwerk-/DNS-Auflösung und
ohne Authentifizierung. Der Phase-1-Testkorpus liefert synthetische Request-,
Ergebnis- und Fehlerobjekte unter `shared/testdata`; der Vertragsvalidator
prüft diese ohne Netz. Der native Mock-Adapter und der isolierte D-Bus-Test nutzen diese synthetische
Grenze bereits ohne Aufnahme oder Netz. HTTP-Upload-/Gerätetests sind noch offen.

Abnahme eines späteren Adapters erfordert Größen-/Deadlineprüfungen, Abbruch,
Fehlernormalisierung, Header-Redaktion, Redirect-Verbot, Kontextwechsel und
Bytegenauigkeit der Feld-Allowlist mit einem lokalen Fake-HTTP-Server. Echte
Provideraufrufe und Kosten erfordern einen gesonderten ausdrücklichen Auftrag.
