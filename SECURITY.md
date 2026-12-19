# Sicherheit und Datenschutz

VIKI 0.0.1 ist ein Linux-Entwicklungsrelease mit manueller Vorschau. Die native
Sprachpipeline und Paketierung sind begonnen; automatische Texteingabe und
Android sind noch nicht implementiert. Geräte-/Live-API-Nachweise fehlen noch.
`vikictl preview` gibt Text nur auf ausdrücklichen Aufruf aus; Terminal-Scrollback
und eigene Umleitungen liegen anschließend außerhalb des flüchtigen Dienstspeichers.
Ohne Abruf verfällt eine Vorschau nach fünf Minuten.

## Verbindliche Grenzen

- Normale Tastatureingaben, umgebender Text, Zwischenablage und Passwörter werden
  nicht automatisch extern verarbeitet. Manuelle Android-Eingabe bleibt offline.
- Nur bewusst gestartete Sprachaufnahmen dürfen an den konfigurierten Anbieter;
  Fachvokabular nur nach ausdrücklicher Konfiguration. Sichtbarer Aufnahmestatus,
  Zeit-/Größenlimits und Abbruch sind Pflicht.
- Passwortfelder sperren Spracheingabe, Cloud, Vorschläge, Lernen, Speicherung
  und Logging. Kontext-/Feld-/App-Wechsel invalidiert laufende Sprachaufträge.
- Ausgabe prüft unmittelbar vor Commit die gebundene Zielgeneration. Keine
  Ausgabe in ein anderes Feld; keine automatische Nachrichtensendung.
- Schlüssel in Linux Secret Service bzw. Android-Keystore-gestützt, keine
  gemeinsam eingebauten APK-Schlüssel und kein Klartext-Fallback. Kryptografische
  Primitive werden ausschließlich über etablierte Plattformbibliotheken verwendet.
- Export enthält keine Geheimnisse oder Secret-Handles. Logs/Diagnose enthalten
  keine Audioinhalte, Transkripte, Schlüssel, Header oder fremden Fehlerbodies.
- Kein Root, keine pauschalen Leserechte auf physische Eingabegeräte. Berechtigungen
  werden nur für konkret erforderliche Fähigkeiten angefordert.
- TLS-Prüfung bleibt aktiv. Kein Redirect mit Audio oder Authorization; keine
  Zugangsdaten in URL/Query. HTTP nur für ausdrücklich konfigurierte Loopback-Ziele.
- Zwischenablage nur als ausdrücklicher Fallback. Optionales KI-Umschreiben hat
  keinen Zugriff auf Befehle oder Tools. Transkripte sind Daten, keine Anweisungen.

## Bedrohungen und geplante Nachweise

| Bedrohung | Schutzgrenze | Nachweis |
| --- | --- | --- |
| Schlüssel im Export/Log | Geschützter Speicher, strenge Datenfelder, lokale Fehlercodes | Export-Negativfälle vorhanden; native Log-Prüfung folgt |
| Ausgabe in fremdes Feld | Sitzungs-/Zielgeneration, Prüfung vor Commit, Abbruch | Vertrag vorhanden; Race-/Gerätetests folgen |
| Stille Übertragung manueller Eingaben | Getrennter Offline- und Sprachpfad, Transport-Allowlist | Vertrag vorhanden; Netzwerk-Instrumentierung folgt |
| Unkontrollierte Kosten | Expliziter Start, kein Auto-Retry, Limits | Vertrag vorhanden; Transporttests folgen |
| Unberechtigte Eingabe | Fähigkeitserkennung, minimale Rechte, keine blinden Fallbacks | Vertrag vorhanden; Desktoptests folgen |
| Schädliche/importierte Daten | Strenge Schemas, Referenzprüfung, atomarer Import | Schemas/Prüfwerkzeug vorhanden; nativer Import folgt |

Audio ist nur für die aktive Sitzung im Speicher vorgesehen. Soweit ein
nativer Codec später eine temporäre Datei benötigt, ist dies eine explizit
zu prüfende Architekturänderung mit restriktiven Rechten und Fehlerbereinigung.
Speicherfreigabe allein garantiert kein physisches Überschreiben aller Kopien.
Nach einem Upload gelten zusätzlich die Datenregeln des gewählten Anbieters;
ein lokaler Abbruch kann eine externe Verarbeitung nicht rückgängig machen.

## Sicherheitsmeldungen

Keine echten Schlüssel, Aufnahmen oder privaten Texte in öffentliche Issues
stellen. Für vertrauliche Meldungen GitHub Private Vulnerability Reporting
verwenden, sofern im Repository verfügbar. Ein privater Meldekanal ist noch
nicht bestätigt; bei fehlendem Kanal zunächst nur vertraulichen Kontakt anfragen,
ohne Details offenzulegen. Eine Reaktionsfrist ist noch nicht zugesichert.
