# Gemeinsame Datenformate v1

Alle JSON-Dateien verwenden UTF-8 und `schemaVersion: 1`. Unbekannte Felder,
doppelte JSON-Schlüssel, nicht endliche Zahlen und unbekannte Hauptversionen
sind Fehler. JSON-Schema-`default` wird nicht zum stillen Ergänzen von Werten
verwendet. Erforderliche Einstellungen müssen explizit vorliegen.

| Schema in `shared/schemas` | Zweck | Beispiel |
| --- | --- | --- |
| `settings` | Portabler Export ohne Geheimnisse | `shared/testdata/valid/settings.json` |
| `provider` | Endpunkt, Modell und deklarierte Transportfähigkeiten | `shared/providers/*.json` |
| `profile` | Vorschau, Zeichensetzung, optionale Nachbearbeitung, Ersetzungen | `shared/profiles/*.json` |
| `vocabulary` | Freiwillig bereitgestelltes Fachvokabular | `shared/vocabulary/synthetic.json` |
| `layout` | Deklarative Ebenen, Reihen, Tasten, Unicode und Aktionen | `shared/layouts/synthetic.json` |
| `transcription-request` | Nur lokaler Auftragsumschlag, ohne Audiodaten | `shared/testdata/valid/request.json` |
| `transcription-result` | Normalisiertes Ergebnis | `shared/testdata/valid/result.json` |
| `provider-error` | Stabile Fehlercodes ohne fremde Meldungstexte | `shared/testdata/valid/error.json` |

Schema-IDs sind lokale Registry-Schlüssel, keine Netzabhängigkeit. Draft 2020-12
ist in [der offiziellen Spezifikation](https://json-schema.org/draft/2020-12)
beschrieben. `scripts/validate.py` prüft Schemas, Formatangaben und die folgenden
semantischen Regeln offline. Native Anwendungen müssen dieselben Regeln später
gegen diese Testvektoren erfüllen; der Python-Validator ist kein Produktimporter.

## Einstellungen und IDs

IDs sind kleingeschriebene stabile Bezeichner. Provider-IDs müssen innerhalb
eines Exports eindeutig sein. Der gewählte Provider muss darin vorhanden sein.
Aktives Layout muss aktiviert sein; Layout-/Profil-/Vokabular-IDs müssen im
installierten Katalog existieren. Der Entwicklungsvalidator nutzt die Kataloge
unter `shared/`; Benutzerkataloge werden erst in späteren Phasen integriert.

`uiLocale`, Layout-`locale` und `transcription.language` sind unabhängig.
Sprachkennungen verwenden einen bewusst eingeschränkten BCP-47-artigen Syntax-
Teilbereich; die Syntaxprüfung behauptet keine vollständige Registry-Prüfung.
`null` bedeutet automatische Transkriptionsspracherkennung. Der native Adapter
prüft zusätzlich die tatsächlich unterstützten Sprachen des gewählten Modells.

`recording.maxDurationMs` begrenzt Aufnahmen, `silenceTimeoutMs: null` deaktiviert
automatisches Stoppen bei Stille. Byte-/Dauergrenzen werden auch während der
Aufnahme kontrolliert. Die Zwischenablage und lokale Statistik sind im Beispiel
deaktiviert; Audio- und Transkriptspeicherung sind in v1 ausdrücklich verboten.

Provider-Konfigurationen enthalten nur die Authentifizierungsart, keine Schlüssel
oder Secret-Referenzen. Endpunkte enthalten weder Benutzerinfo, Query noch
Fragment. HTTPS ist Pflicht; HTTP ist nur für `localhost` oder numerische
Loopback-Adressen erlaubt. LAN-HTTP ist kein implizit erlaubter lokaler Server.
Ein nativer Transport darf weder TLS-Prüfung abschalten noch Redirects verfolgen.
Diese Regeln gelten auch für eingebettete Provider in Einstellungen.

## Profile und Vokabular

Die sieben benannten Profile sind Datenvorlagen mit sicheren gemeinsamen
Voreinstellungen: Vorschau an, Nachbearbeitung aus, Zeichensetzung unverändert,
kein automatisches Leerzeichen. Unterschiedliche automatische Stiltransformationen
werden damit noch nicht implementiert oder behauptet.

`replacements` wird später als geordnete Liste wörtlicher, groß-/kleinschreibungs-
sensitiver Ersetzungen ohne reguläre Ausdrücke oder Befehlsausführung angewandt.
Jede Regel wird einmal von links nach rechts auf das Ergebnis der vorherigen
angewandt; leere Suchbegriffe sind verboten. `verbatim` muss bei späterer
Laufzeitintegration Ersetzungen und Nachbearbeitung überspringen.
`punctuation: automatic/none` sind gewünschte, noch auszuhandelnde Fähigkeiten;
ein Adapter darf sie nicht stillschweigend als unterstützt ausgeben.

Vokabular ist absichtlich vom Transkript getrennt und auf 500 Begriffe zu je
200 Zeichen begrenzt. Es darf nach ausdrücklicher Konfiguration zusammen mit
Audio übertragen werden; es wird nicht aus manuellen Eingaben abgeleitet.

## Layouts

Ein Layout enthält benannte Ebenen mit Reihen und Tasten. Jede Taste definiert
genau eines von `output`, `action` oder `targetLayer`; Unicode-Ausgabe ist von
der Beschriftung unabhängig. `width` ist eine relative Breite. `alternatives`
definiert Langdruckzeichen. Tasten-IDs sind pro Ebene eindeutig; Standardebene
und Zielverweise müssen existieren. `direction` bereitet RTL vor; `inputMode`
unterscheidet direkte Eingabe und spätere Textkomposition.

`synthetic.json` ist ein winziges Vertrags-Testlayout, kein nutzbares deutsches
oder englisches Tastaturlayout. Die 13 angeforderten internationalen Layouts
bleiben den MVP-/Ausbauphasen vorbehalten. Android lädt später dieselbe Quelle
über Build-Assets; es gibt keine manuell gepflegten Kopien in `android/layouts`.

## Laufzeitumschläge

Request enthält Audio-Metadaten, IDs, Sprache und freigegebenes Vokabular; das
Audio selbst bleibt ein flüchtiger, separater Buffer. `userInitiated: true`
bezeichnet die Anforderung einer expliziten Benutzeraktion, ersetzt jedoch
keine echte Berechtigungs-/Kontextprüfung. `targetToken` und `sessionId` bleiben
lokal. Nur die explizite Allowlist im Providervertrag darf das Gerät verlassen.

Ergebnisse dürfen leeren Text enthalten (keine erkannte Sprache). Unicode,
Zeilenumbrüche und Leerzeichen werden beim Normalisieren nicht verändert.
`requestId` wird lokal ergänzt und mit dem laufenden Auftrag abgeglichen.
Fehler tragen nur `code` und `retryable`; UI-Texte werden lokal daraus erzeugt.
Die Vertragsdateien werden zur Entwicklung gelesen, zur Laufzeit aber weder
Audio noch Umschläge als Verlauf gespeichert.
