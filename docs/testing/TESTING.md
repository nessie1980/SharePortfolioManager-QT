# Test-Dokumentation {#testing}

## Übersicht

Das Projekt verwendet **Qt Test** als Unit-Test-Framework. Tests werden als separate
Executables gebaut und über CMake's `ctest` oder Qt Creators Test-Panel ausgeführt.

---

## Test-Ausführung

### Qt Creator (empfohlen)
1. Tools → Tests → Test-Ergebnisse öffnen
2. Play-Button klicken — alle Tests laufen automatisch
3. Ergebnisse erscheinen farbig (grün ✅ / rot ❌)

### Terminal
```bash
cd build/Desktop_Qt_6_11_1-Debug
ctest --output-on-failure
```

### Einzelnen Test direkt starten
```bash
./bin/tst_logger
./bin/tst_parser
./bin/tst_buyrepository
./bin/tst_salerepository
./bin/tst_dividendrepository
./bin/tst_sharerepository
./bin/tst_brokeragerepository
./bin/tst_dailyvaluesrepository
./bin/tst_sharesplitrepository
./bin/tst_sharetickerrepository
./bin/tst_fxraterepository
./bin/tst_database
./bin/tst_appstartup
./bin/tst_iconprovider
./bin/tst_singleinstanceguard
./bin/tst_websitesconfig
./bin/tst_documentsconfig
./bin/tst_appsettings
./bin/tst_documentsxml
./bin/tst_documentclassifier
./bin/tst_sharecalculator
./bin/tst_portfolioseriescalculator
./bin/tst_calculationreport
./bin/tst_calculationbreakdown
./bin/tst_sharesplitadjuster
./bin/tst_salefifoallocator
./bin/tst_dividendvolumechecker
./bin/tst_documentfieldvalue
./bin/tst_sharesplithint
./bin/tst_valueformatter
./bin/tst_numberparser
./bin/tst_shareapiurl
./bin/tst_isinvalidator
./bin/tst_brokerageassignment
./bin/tst_currencyconverter
./bin/tst_tickercatalog
./bin/tst_eodhduserstatusquery
./bin/tst_tickerlistupdater
./bin/tst_exchangecatalog
./bin/tst_chartpointsearch
./bin/tst_splitpricejumpdetector
./bin/tst_splitaudit
./bin/tst_splitratiochecker
./bin/tst_shareupdaterules
./bin/tst_mainwindow
./bin/tst_shareeditform
./bin/tst_shareaddform
./bin/tst_brokeragesform
./bin/tst_sharesplitsform
./bin/tst_sharedetailsform
./bin/tst_chartform
./bin/tst_portfoliochartform
./bin/tst_calculationoverviewform
./bin/tst_overviewtabwidget
./bin/tst_buysform
./bin/tst_dividendform
./bin/tst_salesform
./bin/tst_ownmessagebox
./bin/tst_backupform
./bin/tst_backupsettingsform
./bin/tst_traysettingsform
./bin/tst_apisettingsform
./bin/tst_documentssettingsform
./bin/tst_xmlportfolioparser
./bin/tst_portfoliovalidator
./bin/tst_portfolioimporter
```

@note Diese Liste wurde am 06.08.2026 vollständig gegen die neun
`add_subdirectory(tests/...)`-Aufrufe der Root-`CMakeLists.txt` und die
darin definierten `qt_add_executable()`-Ziele abgeglichen — in beide
Richtungen — und umfasste zu diesem Zeitpunkt alle 31 Testziele des
Projekts; seit `tst_sharesplitrepository`/`tst_sharesplitadjuster`
(07.08.2026, Phase 1 der Aktiensplit-Behandlung) waren es 33, seit
`tst_salefifoallocator` (07.08.2026, Phase 2c) waren es 34, seit
`tst_sharesplitsform` (08.08.2026, Phase 3a) waren es 35, seit
`tst_sharesplithint` (09.08.2026, Phase 3b) waren es 36, seit
`tst_splitpricejumpdetector` (13.08.2026, "Prüfen"-Knopf im Split-Dialog)
waren es 37, seit `tst_splitaudit` (20.08.2026, Phase 4b —
automatische Nachprüfung nach Tageswert-Abruf) 38 und seit
`tst_dividendvolumechecker` (21.08.2026, Phase 3 der Ex-Tag-Behandlung bei
Dividenden) 39, seit `tst_documentsxml` (21.08.2026, Phase 5 — prüft die
ausgelieferte Documents.xml gegen echte Belegauszüge) 40 und seit
`tst_dividendform` (22.08.2026, Auslagerung von `TestDividendForm` aus
`tst_mainwindow` — kein neuer Test, nur ein neues Ziel für 127 vorhandene)
waren es 42; seit `tst_salesform` (22.08.2026, Auslagerung von
`TestSalesForm` aus derselben Datei — ebenfalls kein neuer Test, ein neues
Ziel für 123 vorhandene) waren es 43, und seit `tst_ownmessagebox`/
`tst_backupform` (22.08.2026, Auslagerung der letzten zwei Klassen
`TestOwnMessageBox`/`TestBackupForm` aus `tst_mainwindow` — wieder kein
neuer Test, zwei neue Ziele für 26 bzw. 14 vorhandene) waren es 45, und
seit `tst_splitratiochecker` (22.08.2026, Punkt 1 der
Split-Plausibilitätsprüfung) sind es 46.
`tst_mainwindow.cpp` enthält damit wieder nur noch `TestMainWindow`. Anlass für den
ursprünglichen Abgleich war der Vorfall vom 05.08.2026, bei dem
`tst_sharecalculator` hier aufgeführt war, aber in keiner `CMakeLists.txt`
stand und deshalb nie gebaut wurde und nie mitlief. Wer ein Testziel
hinzufügt, trägt es bitte auch hier nach; ein Eintrag ohne zugehöriges Ziel
ist der gefährlichere der beiden Fehler, weil er Abdeckung vortäuscht, die
es nicht gibt.

@note Korrektur der laufenden Zahl (22.08.2026): Die Kette oben zählte um eins
zu niedrig — `tst_documentfieldvalue` wurde beim Anlegen zwar in die
Startbefehl-Liste eingetragen, aber nie in dieser Fortschreibung mitgezählt.
Der Abgleich in beide Richtungen wurde am 22.08.2026 wiederholt: 42
`qt_add_executable(tst_…)`-Ziele über alle neun `tests/`-Unterverzeichnisse,
42 Einträge in der Liste oben, deckungsgleich. Die Liste selbst war also nie
falsch, nur die Prosa-Zahl daneben. Mit `tst_salesform` (noch am selben Tag)
sind es 43.

@note Abgleich 16.11.2026: 55 `qt_add_executable(tst_…)`-Ziele, 55 Einträge
in der Liste oben, in beide Richtungen deckungsgleich. Diesmal war die Liste
selbst unvollständig: `tst_appsettings`, `tst_brokeragesform` und
`tst_shareaddform` (26.08.2026, Auslagerung aus `tst_mainwindow`) fehlten
und sind nachgetragen. Fortschreibung der Zahl ab 46: mit diesen dreien 49,
dann `tst_valueformatter` (05.09.2026), `tst_numberparser` (06.09.2026),
`tst_chartpointsearch` (19.09.2026), `tst_calculationreport` (23.10.2026)
sowie `tst_calculationbreakdown` und `tst_calculationoverviewform`
(27.10.2026): 55.

@note Ergänzt 12.12.2026: `tst_shareapiurl` (Refactor v1.33.1, Tests zu
`buildDailyValuesUrl()` aus `tst_mainwindow` herausgelöst) — 56 Ziele, 56
Einträge in der Liste oben.

@note Ergänzt 12.12.2026: `tst_apisettingsform` (v1.35.0, Dialog
"API-Einstellungen") — 57 Ziele, 57 Einträge in der Liste oben.

---

## Implementierte Test-Module

### tests/logger/ — Logger Unit-Tests

Executable: `tst_logger`  
Klasse unter Test: `Logging::Logger`

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_init_success` | Erfolgreiche Initialisierung | `InitState::Initialized`, `LoggerState::Initialized` |
| `test_init_logging_disabled_when_levels_zero` | Beide Level-Masks = 0 → Logging deaktiviert | `LoggerState::LoggingDisabled` |
| `test_addEntry_success` | Eintrag hinzufügen, State/Component/Message prüfen | Ring-Buffer, Feldwerte |
| `test_addEntry_filtered_by_state_level` | Eintrag durch State-Filter herausgefiltert | Kein neuer Eintrag, kein Fehler |
| `test_ring_buffer` | Buffer-Größe wird eingehalten | Älteste Einträge werden entfernt |
| `test_entry_added_signal` | Qt-Signal wird bei neuem Eintrag emittiert | Signal-Count = 1 |
| `test_get_color_of_state_level` | Farbe für State-Level korrekt zurückgegeben | `QColor`-Vergleich |
| `test_file_logging` | Eintrag wird in Datei geschrieben | Datei existiert, Größe > 0 |

---

### tests/parser/ — Parser Unit-Tests

Executable: `tst_parser`

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_parsingValues_text_mode` | Konfiguration im Text-Modus | `LoadType::Text`, `isValid()` |
| `test_parsingValues_web_mode` | Konfiguration im Web-Modus | `LoadType::Web`, `isValid()` |
| `test_parsingValues_invalid_url` | Leere URL ist ungültig | `isValid()` = false |
| `test_regex_parsing_text_mode` | Regex auf direktem Text | Erster Treffer korrekt extrahiert |
| `test_regex_parsing_all_matches` | Alle Treffer sammeln | `foundPosition = -1` liefert alle Matches |
| `test_regex_no_match_result_empty_false` | Pflichtfeld fehlt | `ParserErrorCode::ParsingFailed` |
| `test_regex_no_match_result_empty_true` | Optionales Feld fehlt | `ParserErrorCode::Finished` |
| `test_start_fails_when_noRegexListGiven` | Guard: keine RegExList (bis 06.07.2026 fälschlich `test_start_fails_when_busy` genannt, siehe Hinweis unten) | `ParserErrorCode::NoRegexListGiven` |
| `test_reentrant_start_from_finished_signal_succeeds` | **Regressionstest Bugfix 05.07.2026 (Text-Modus):** reentranter `startParsing()`-Aufruf auf demselben Parser-Objekt aus dem `parserUpdated(Finished)`-Handler heraus (simuliert die Verkettung von "Alle aktualisieren" zur nächsten Aktie) | Zweiter `startParsing()`-Aufruf liefert `true` statt `BusyFailed` (-2); finaler Zustand `Finished` mit den Werten des zweiten Aufrufs; `isBusy() == false` danach |
| `test_onvista_realtime_json_parsing` | OnVista JSON Deserialisierung (direkt, ohne Parser) | Preis, Währung, Vortagskurs korrekt |
| `test_onvista_history_json_parsing` | OnVista Historie JSON (direkt, ohne Parser) | Anzahl Einträge, Eröffnungskurs korrekt |
| `test_yahoo_history_json_parsing` | Yahoo Finance Historie JSON (direkt, ohne Parser) | Timestamps, Schlusskurs korrekt |
| `test_webMode_regexParsing_viaFakeNetwork` | Web-Modus Ende-zu-Ende über `FakeNetworkAccessManager` (neu 07.07.2026) | `createRequest()` wird 1× aufgerufen, korrekte URL, `Finished`, Regex-Ergebnis korrekt |
| `test_webMode_onVistaRealTime_viaFakeNetwork` | Web-Modus, `ParsingType::OnVistaRealTime` über Fake-Netzwerk | `Finished`, `searchResult["Currency"]`/`["Price"]` korrekt |
| `test_webMode_yahooHistory_viaFakeNetwork` | Web-Modus, `ParsingType::YahooHistoryData` über Fake-Netzwerk | `Finished`, `dailyValuesList` korrekt befüllt |
| `test_webMode_networkError_viaFakeNetwork` | Simulierter Netzwerkfehler (`FakeNetworkAccessManager::setError()`) | `ParserErrorCode::NetworkError`, `isBusy() == false` danach |
| `test_start_fails_when_busy_viaFakeNetwork` | **Echter Busy-Guard-Test (neu 07.07.2026):** zweiter `startParsing()`-Aufruf während ein Fake-Download noch aussteht | Zweiter Aufruf liefert `false` mit `ParserErrorCode::BusyFailed` |
| `test_reentrant_start_from_finished_signal_succeeds_viaFakeNetwork` | Wie `test_reentrant_start_from_finished_signal_succeeds`, aber über den echten Web-Modus-Codepfad (`createRequest()` → `onDownloadFinished()` → `doRegexParsing()` → `finish()`) statt der Text-Modus-Abkürzung | Wie oben, zusätzlich `fakeNam.requestCount() == 2` |
| `test_eodhd_history_json_parsing` (**11.12.2026**) | EODHD-Array (gekürzte echte Antwort EUNL.XETRA), direkt ohne Parser | Datum aus Text `yyyy-MM-dd`, Schlusskurs, Hoch, Volumen |
| `test_eodhd_history_json_fund_oneValuePerDay` (**11.12.2026**) | Fonds-Tag (DE0009848119.EUFUND): ein Preis, Volumen 0 | Werte unverändert übernommen |
| `test_eodhd_history_json_usesClose_notAdjustedClose` (**11.12.2026**) | `close` 410.5, `adjusted_close` 205.25 | Übernommen wird `close` (Splits rechnet spm-qt selbst) |
| `test_eodhd_history_json_emptyArray_isValid` (**11.12.2026**) | `[]` | Gültig, keine Einträge (kein Fehler) |
| `test_eodhd_history_json_errorBodies_areInvalid` (**11.12.2026**) | "Unauthenticated", Fehler-Objekt, leerer Body | `isValid()` = false |
| `test_eodhd_history_json_entryWithoutDate_isSkipped` (**11.12.2026**) | Ein Tag ohne lesbares Datum | Nur der Tag mit Datum bleibt |
| `test_webMode_eodhdHistory_apiKeyAsQueryParameter_viaFakeNetwork` (**11.12.2026**) | EODHD über Fake-Netzwerk mit Key und `apiKeyQueryName = "api_token"` | Anfrage-URL endet auf `&api_token=secret-key`, kein `X-API-KEY`-Header, Key weder in `webSite` noch in der gemerkten URL; 2 Tageswerte korrekt |
| `test_webMode_apiKeyWithoutQueryName_staysHeader_viaFakeNetwork` (**11.12.2026**) | Yahoo mit Key, ohne Parameternamen | Bisheriges Verhalten: Key als Header, URL unverändert |
| `test_webMode_eodhdEmptyArray_finishesWithoutEntries_viaFakeNetwork` (**11.12.2026**) | Antwort `[]` | `Finished` mit leerer `dailyValuesList`, nicht busy |
| `test_webMode_eodhdErrorObjectWithHttp200_reportsJsonError_viaFakeNetwork` (**11.12.2026**) | Fehler-Objekt mit HTTP 200 | `JsonError`, `providerMessage` = "Ticker not found" |
| `test_webMode_http401_statusProviderTextAndMaskedKey_viaFakeNetwork` (**11.12.2026**) | HTTP 401, Body "Unauthenticated", Qt-Text mit kompletter URL samt Key | `NetworkError`, `httpStatusCode` 401, `providerMessage` "Unauthenticated", `exceptionMessage` enthält `api_token=***` und nicht den Key |
| `test_webMode_http429_errorObjectMessage_viaFakeNetwork` (**11.12.2026**) | HTTP 429 mit `{"error":{"message":...}}` | Status 429, Text aus `error.message` |
| `test_webMode_httpErrorWithHtmlBody_noProviderMessage_viaFakeNetwork` (**11.12.2026**) | HTTP 503 mit HTML-Seite | Status 503, `providerMessage` leer |
| `test_webMode_networkErrorWithoutHttpStatus_statusIsZero_viaFakeNetwork` (**11.12.2026**) | Netzwerkfehler ohne HTTP-Antwort | Status 0, kein Anbieter-Text, Qt-Text unverändert |
| `test_eodhd_search_json_parsesAllFields` (**16.12.2026**) | EODHD-Suche, echte Antwort für IE00B4L5Y983 (gekürzt, zweimal LSE) | Alle Felder eines Treffers; beide LSE-Handelslinien bleiben erhalten |
| `test_eodhd_search_json_primaryListingAndFund` (**16.12.2026**) | Apple (US mit `isPrimary`, XETRA) und Templeton-Fonds (EUFUND, Code = ISIN) | Hauptbörse, Fonds-Treffer |
| `test_eodhd_search_json_emptyArray_isValidWithoutHits` (**16.12.2026**) | `[]` (echte Antwort für I0000) | Gültig, keine Treffer |
| `test_eodhd_search_json_errorBodies_areInvalid` (**16.12.2026**) | "Unauthenticated", Fehler-Objekt, leerer Body | `isValid()` = false |
| `test_eodhd_search_json_entryWithoutCodeOrExchange_isSkipped` (**16.12.2026**) | Einträge ohne Code bzw. ohne Börse | Nur der vollständige Eintrag bleibt |
| `test_eodhd_userStatus_json_readsCountersOnly` (**16.12.2026**) | Echte `/api/user`-Antwort, Name und E-Mail ersetzt | Tarif, Abrufe, Datum, Tageslimit, Zusatz-Kontingent |
| `test_eodhd_userStatus_json_errorBodies_areInvalid` (**16.12.2026**) | "Unauthenticated", Array, Objekt ohne `dailyRateLimit` | `valid` = false |
| `test_eodhd_tickerNotFoundText` (**16.12.2026**) | "Ticker Not Found." in verschiedenen Schreibweisen | Erkennung ohne Rücksicht auf Groß-/Kleinschreibung |
| `test_webMode_eodhdSearch_finishesWithHits_viaFakeNetwork` (**16.12.2026**) | Suche über Fake-Netzwerk mit Key als `api_token` | `Finished`, drei Treffer, Key nicht in `webSite` |
| `test_webMode_eodhdSearch_emptyArray_finishesWithoutHits_viaFakeNetwork` (**16.12.2026**) | Antwort `[]` | `Finished` ohne Treffer (kein Fehler) |
| `test_webMode_eodhdSearch_errorText_reportsJsonError_viaFakeNetwork` (**16.12.2026**) | "Unauthenticated" mit HTTP 200 | `JsonError`, Anbieter-Text übernommen |
| `test_webMode_eodhdUserStatus_finishesWithCounters_viaFakeNetwork` (**16.12.2026**) | Nutzer-Status über Fake-Netzwerk | `Finished`, `apiUserStatus` befüllt |
| `test_webMode_eodhdHistory_http404TickerNotFound_setsSymbolNotFound_viaFakeNetwork` (**16.12.2026**) | HTTP 404 mit "Ticker Not Found." (echte Antwort) | `NetworkError`, Status 404, `symbolNotFound` gesetzt |
| `test_webMode_eodhdHistory_tickerNotFoundWithHttp200_setsSymbolNotFound_viaFakeNetwork` (**16.12.2026**) | Derselbe Text mit HTTP 200 | `JsonError`, `symbolNotFound` gesetzt |
| `test_webMode_eodhdHistory_otherHttpError_doesNotSetSymbolNotFound_viaFakeNetwork` (**16.12.2026**) | HTTP 401 | `symbolNotFound` bleibt false |
| `test_eodhd_exchangeList_json_readsEntries_skipsWithoutCode` (**17.12.2026**, Parser 1.3.0) | Börsenliste laut EODHD-Doku, ein Eintrag ohne Code | Code, Name, MIC (null = leer), Land, Währung; Eintrag ohne Code übersprungen |
| `test_eodhd_exchangeList_json_errorBodies_areInvalid` (**17.12.2026**) | "Unauthenticated", Objekt, `[]` | nur das Array ist gültig |
| `test_webMode_eodhdExchangeList_finishes_viaFakeNetwork` (**17.12.2026**) | Abruf mit Schlüssel als `api_token` | `Finished`, drei Börsen |
| `test_webMode_eodhdExchangeList_errorText_reportsJsonError_viaFakeNetwork` (**17.12.2026**) | "Unauthenticated" mit HTTP 200 | `JsonError`, Anbieter-Text |

@note Umbenennung `test_start_fails_when_busy` → `test_start_fails_when_noRegexListGiven`
(07.07.2026): Der ursprüngliche Test prüfte trotz seines Namens nie echtes
Busy-Verhalten, sondern ausschließlich den `NoRegexListGiven`-Guard — der
Kommentar im Code ("Can't easily test without a real network — just verify
guard works...") war der ehrliche Grund dafür, aber Name und Testinhalt
liefen dauerhaft auseinander. Mit der Parser-Mocking-Infrastruktur (siehe
ARCHITECTURE.md, "Erledigt / Archiv") ist ein echter Busy-Test jetzt
möglich und wurde als `test_start_fails_when_busy_viaFakeNetwork` ergänzt.

Regressionstest `test_reentrant_start_from_finished_signal_succeeds`
(tst_parser.cpp): Deckt den Bugfix vom 05.07.2026 ab, bei dem
`Parser::finish()` `m_busy` erst *nach* dem synchronen Emit des
`Finished`-Zustands zurücksetzte. Bei "Alle aktualisieren" führte das dazu,
dass eine Aktie ohne Kurswert-Update (nur `ShareUpdateType::DailyValues`)
direkt aus dem `onDailyValuesUpdated()`-Callback heraus in
`startRefreshForShare()` für die nächste Aktie verkettete und
`m_parserDailyValues.startParsing()` auf dem noch als "busy" markierten
Parser-Objekt fehlschlug (`BusyFailed`, -2) — sichtbar als
`"Tageswerte: Fehler beim Abruf von ... (-2)"` direkt nach einer schnell
abgeschlossenen vorherigen Aktie. Der ursprüngliche Test ruft `startParsing()`
reentrant aus dem `parserUpdated`-Signal-Handler heraus auf (Text-Modus, daher
synchron und ohne Netzwerk-Mocking testbar); die Variante
`..._viaFakeNetwork` (07.07.2026) reproduziert dieselbe Verkettung zusätzlich
über den tatsächlichen Web-Modus-Codepfad, den MainWindow in Produktion nutzt.

### tests/parser/FakeNetworkAccessManager — Test-Utility (neu 07.07.2026)

Keine eigene Executable — `FakeNetworkAccessManager.h/.cpp` ist eine
`QNetworkAccessManager`-Subklasse, die über die neue
`Parser(QNetworkAccessManager*, QObject*)`-Konstruktor-Injection
(siehe ARCHITECTURE.md) in `tst_parser` eingebunden wird. Details zur
Funktionsweise (Ownership, `FakeNetworkReply`, `QTimer::singleShot(0, ...)`)
stehen als Doxygen-Kommentare direkt im Header. Gedacht zur Wiederverwendung
durch zukünftige `tst_mainwindow`-Refresh-Flow-Tests (siehe Abschnitt
"Refresh-Flow" weiter unten) — dafür ist noch die Aufnahme der Datei in
`tests/forms/CMakeLists.txt` nötig, was Teil der eigentlichen
Refresh-Flow-Test-Implementierung ist, nicht dieser Vorstufe.

Ergänzt 11.12.2026 (v1.33.0, Parser 1.1.0): `setHttpError(url, status,
body, error, errorString)` simuliert eine abgelehnte Anfrage samt
HTTP-Status (`HttpStatusCodeAttribute`) und lesbarem Fehler-Body, wie ihn
ein Anbieter schickt (EODHD: "Unauthenticated"). `lastRequest()` liefert die
zuletzt gesendete Anfrage mit Headern, damit Tests prüfen können, ob der
API-Schlüssel als URL-Parameter oder als `X-API-KEY`-Header ging.

---

### tests/repositories/ — Repository Unit-Tests

@note Alle Repository-Tests legen in `initTestCase()` einen Test-Share an.
`Database.cpp` wird **nicht** direkt eingebunden — nur gegen die `Database`-Library
gelinkt (verhindert MOC-Konflikte).

Die Repository-Tests decken `BuyRepository`, `SaleRepository`, `DividendRepository`,
`ShareRepository`, `BrokerageRepository`, `DailyValuesRepository` und `ShareSplitRepository`
ab — CRUD-Operationen, Filterung, Sortierung und Transaktionsverhalten je Repository.

@note **Bugfix: `brokerage` fehlte in `tst_salerepository::init()` (16.07.2026,
siehe ARCHITECTURE.md "SalesForm-Details"):** `test_updateBrokerageGuid` legt
einen `brokerage`-Datensatz an, der per Rückwärts-Link auf die `sales`-Zeile
des Tests verweist. Da `init()` `brokerage` nicht mit aufräumte, scheiterte
`DELETE FROM sales` in jedem folgenden Testlauf an der FK-Constraint, und die
Zeile blieb liegen — `test_totalVolume` summierte in der Folge 13,0 statt
8,0. Fix: `init()` löscht jetzt auch `brokerage`, vor `sales`.

**`ShareRepository::maxLastInternetUpdate()` (Feature 21.07.2026, `tst_sharerepository.cpp`):**
Vier neue Tests decken die Grundlage für das Portfolio-Label "Letzte
Aktualisierung" ab:

| Test | Prüft |
| ---- | ----- |
| `test_maxLastInternetUpdate_emptyPortfolio_returnsEmpty` | Leeres Portfolio → leerer String |
| `test_maxLastInternetUpdate_noShareEverUpdated_returnsEmpty` | Aktie ohne jemals gesetztes `last_internet_update` → leerer String (nicht `NULL`-als-Text o.ä.) |
| `test_maxLastInternetUpdate_returnsLatestAcrossShares` | Zwei Aktien mit unterschiedlichen Zeitstempeln → jüngerer Wert wird geliefert (ISO-8601-String-Vergleich) |
| `test_maxLastInternetUpdate_ignoresSharesNeverUpdated` | Eine aktualisierte + eine nie aktualisierte Aktie → Ergebnis ist der Wert der aktualisierten Aktie, nicht leer |

Kürzel und Zusatz je Verwendung (ergänzt 12.12.2026, v1.34.0,
`tst_sharerepository.cpp`):

| Test | Prüft |
| ---- | ----- |
| `test_symbolAndExtra_roundTripInsertAndUpdate` | Kürzel/Zusatz über `insert()` und `update()` gespeichert und gelesen; Zurückstellen auf leer bleibt leer |
| `test_symbolColumns_nullReadsAsEmpty` | NULL in den Spalten (Portfolios nach der Migration) ergibt leeres Kürzel, also eigene URL |

Regressionstest `test_foreignCurrency_isRoundedTwice` (tst_dividendrepository.cpp, seit
30.12.2026, v1.42.4): Fremdwährungs-Dividenden werden zweistufig gerundet (56,19 statt 56,18).
Nutzt die realen Wechselkurse (1,07907 / 1,10526) aus dem Fall, der die 0,02€-Differenz zwischen
Dividenden-Tab-Summe und Depotwert-Tab am 02.07.2026 aufdeckte. Er ersetzt
`test_totalPayoutWithTaxes_matchesDoubleRoundedDividendObjectSum`; die SQL-Summen
`totalPayoutWithTaxes()`, `totalPayout()`, `totalBrokerage()` und `totalBrokerageReduction()` sind
mit ihren Tests entfallen.

`DailyValuesRepository::UpsertStats`-Tests (tst_dailyvaluesrepository.cpp, ab 05.07.2026):
Verifizieren das Change-Tracking von `upsertList()`, das seit dem 05.07.2026 bei jedem
Refresh unnötig wiederholte "Tageswerte aktualisiert"-Meldungen mit identischen Werten
auflösen soll (Hintergrund: `buildDailyValuesUrl()`, seit v1.33.1 in `ShareApiUrl.h`, fragt bei jedem Refresh stets ein
ganzes Zeitfenster ab, nicht nur neue Tage — die Meldung soll daher zwischen tatsächlich
neuen/geänderten und unveränderten Zeilen unterscheiden):

- `test_upsertList_stats_allInserted` — leere DB, alle Zeilen landen in `inserted`.
- `test_upsertList_stats_updatedAndUnchanged` — Mischfall: ein bereits vorhandener Eintrag
  bleibt unverändert (`unchanged`), einer wird mit geänderten Werten überschrieben
  (`updated`), einer ist neu (`inserted`); prüft zusätzlich, dass der unveränderte Eintrag
  in der DB tatsächlich unangetastet bleibt und der geänderte die neuen Werte trägt.
- `test_upsertList_stats_toleratesFloatingPointNoise` — Differenz von `1e-10` im Kurswert
  (reines Fließkomma-Rauschen) muss als `unchanged` gewertet werden.
- `test_upsertList_stats_detectsFifthDecimalChange` — echte Änderung in der 5. Nachkommastelle
  (Auflösung der Kursdaten-APIs) muss zuverlässig als `updated` erkannt werden, darf also
  nicht von der Toleranz (`kValueEpsilon = 1e-9`) verschluckt werden.
- `test_upsertList_backwardCompatible_withoutStats` — Aufruf ohne `stats`-Parameter verhält
  sich unverändert wie vor der Erweiterung.

`test_earliestDate` (tst_dailyvaluesrepository.cpp, ergänzt 12.07.2026):
Gegenstück zu `test_latestDate` — `DailyValuesRepository::earliestDate()` (`MIN(date)`)
liefert bei leerer Tabelle eine ungültige `QDate`, sonst das älteste Datum unabhängig von
der Einfügereihenfolge. Grundlage für die Anzahl-Kappung im Chart-Tab, siehe
`tst_chartform.cpp` unten und ARCHITECTURE.md, "ChartForm-Details".

`ShareSplitRepository`-Tests (tst_sharesplitrepository.cpp, neu 07.08.2026, Phase 1
der Aktiensplit-Behandlung, siehe ARCHITECTURE.md "Offene Punkte"): CRUD plus die
beiden Besonderheiten des Schemas — eigene GUID je Zeile (anders als bei
`DailyValuesRepository`) und `UNIQUE(share_guid, date)`.

| Test | Prüft |
| ---- | ----- |
| `test_insert_andFindByShare_returnsSplit` | Grundfall: einfügen, laden, alle Felder korrekt |
| `test_findByShare_orderedByDateAscending` | Zwei Splits → aufsteigend nach Datum |
| `test_findByShare_noSplits_returnsEmpty` | Aktie ohne Splits → leere Liste |
| `test_findByGuid_found` / `test_findByGuid_notFound_returnsInvalid` | Einzelabruf per GUID |
| `test_existsForDate_true` / `test_existsForDate_false` | Duplikat-Prüfung der Erfassungsmaske (Phase 3a) |
| `test_insert_duplicateDate_fails` | `UNIQUE(share_guid, date)` — zweiter Split am selben Tag scheitert |
| `test_update_changesFields` | Datum, `prices_adjusted` und Kommentar änderbar |
| `test_remove_deletesSplit` / `test_removeByShare_deletesAllSplitsOfShare` | Löschpfade |
| `test_deletingShare_cascadesToSplits` | `ON DELETE CASCADE` über `share_guid` — läuft bewusst als letzter Test, da er die Test-Aktie löscht und danach neu anlegt |

Dokumentspalte (ergänzt 08.08.2026 mit Phase 3a — ein Split trägt jetzt einen
Beleg wie Kauf, Verkauf, Dividende und Kosten auch):

| Test | Prüft |
| ---- | ----- |
| `test_insert_storesDocumentPath` | Pfad wird gespeichert und kommt unverändert zurück |
| `test_insert_withoutDocument_returnsEmptyString` | Kein Beleg → leerer String, kein NULL-Artefakt |
| `test_update_changesDocumentPath` | Pfad über `update()` änderbar |
| `test_updateDocument_changesOnlyDocument` | Nur der Pfad wird angefasst — Verhältnis, Kommentar und `prices_adjusted` bleiben stehen |

@note `documentExists()` wird hier bewusst NICHT geprüft — die Abfrage sitzt in
`ModelShareSplitEdit`, nicht im Repository (dieselbe Platzierung wie bei
`ModelBuyEdit`/`ModelSaleEdit`/`ModelDividendEdit`/`ModelBrokerageEdit`). Die
zugehörigen Tests stehen in `tst_sharesplitsform.cpp`.

@note `test_updateDocument_changesOnlyDocument` ist der Regressionstest für den
Aufruf aus `DocumentRootMigrator`: würde dort versehentlich `update()` statt
`updateDocument()` verwendet, überschriebe ein Root-Wechsel die fachlichen
Felder mit dem, was gerade im Speicher liegt.

`ShareTickerRepository`-Tests (tst_sharetickerrepository.cpp, neu 16.12.2026,
v1.36.1, siehe ARCHITECTURE.md, "Ticker-Liste je ISIN (EODHD)"). In-Memory-
Datenbank wie die übrigen Repository-Tests; Testdaten nach Nessies echter
Suche für IE00B4L5Y983 mit zwei Handelslinien an der LSE. Der Test leert
beide Tabellen vor jedem Testfall.

| Test | Prüft |
| ---- | ----- |
| `test_replaceForIsin_storesAllListings_inclTwoAtSameExchange` | Alle drei Zeilen gespeichert, zweimal LSE, Felder und Abrufzeit korrekt |
| `test_replaceForIsin_replacesPreviousList` | Neue Suche ersetzt die alte Liste vollständig |
| `test_replaceForIsin_keepsOtherIsinsAndProviders` | Andere ISINs und andere Anbieter bleiben unberührt |
| `test_replaceForIsin_ignoresIsinOfGivenTickers` | Anbieter und ISIN kommen aus den Parametern, nicht aus den Tickern |
| `test_replaceForIsin_duplicateListing_firstWins` | Doppelte Handelslinie in der Antwort: die erste bleibt |
| `test_searchState_neverSearched_isNullopt` | Nie gesucht: kein Suchstand |
| `test_searchState_afterSearch_foundOrNone` | Ergebnis "ok" bzw. "none", Zeitpunkt, Merker 0 |
| `test_markNeedsSearch_keepsTickersUntilNextSearch` | Merker gesetzt, Liste und Zeitpunkt bleiben; nächste Suche setzt den Merker zurück |
| `test_markNeedsSearch_withoutPreviousSearch_createsRow` | Vormerken ohne frühere Suche legt den Suchstand an (Zeitpunkt leer) |
| `test_searchStates_orderedByIsin` | Liste je Anbieter, sortiert nach ISIN |
| `test_removeUnused_deletesOldIsinsNotInUse` | Ungenutzte, alte ISIN wird mit Suchstand gelöscht, genutzte bleibt |
| `test_removeUnused_keepsRecentSearchOfCancelledAddDialog` | Ungenutzt, aber jünger als die Grenze: bleibt |
| `test_removeUnused_markedWithoutSearch_isRemovedWhenUnused` | Nur vorgemerkt, nie gesucht, ungenutzt: wird gelöscht |

`FxRateRepository`-Tests (tst_fxraterepository.cpp, neu 29.12.2026,
v1.41.3, siehe ARCHITECTURE.md, "Tageswerte in Fremdwährung"). In-Memory-
Datenbank; Testdaten sind echte EURUSD-Kurse aus Nessies Testabruf vom
18.12.2026. Der Test leert `fx_rates` vor jedem Testfall.

| Test | Prüft |
| ---- | ----- |
| `test_upsertRates_storesAll` | Alle Kurse gespeichert, Rückgabe = Anzahl |
| `test_upsertRates_replacesSameDay` | Ein Kurs desselben Tages ersetzt den alten, keine zweite Zeile |
| `test_upsertRates_skipsUnusableRates` | Kurs 0, negativer Kurs und ungültiges Datum werden übersprungen |
| `test_upsertRates_emptyMap` | Leere Liste: 0, nichts geschrieben |
| `test_table_refusesNonPositiveRate` | CHECK(rate > 0) der Tabelle greift auch an `upsertRates()` vorbei |
| `test_ratesInRange_inclusiveAndPerCurrency` | Zeitraum mit beiden Grenzen, Währungen getrennt |
| `test_ratesInRange_otherProviderSeparate` | Kurse eines anderen Anbieters zählen nicht |
| `test_rateOn_missingDay` | Kurs eines Tages; fehlender Tag ergibt keinen Wert |
| `test_latestRate` | Neuester Kurs mit Datum; ohne Kurse keiner |
| `test_earliestAndLatestDate` | Ältester und neuester Tag je Währung; ohne Kurse ungültig |

Ergänzungen in `tst_dailyvaluesrepository.cpp` und `tst_sharerepository.cpp`
(29.12.2026, v1.41.3, Database 1.7.0), siehe ARCHITECTURE.md, "Tageswerte in
Fremdwaehrung":

| Test | Prüft |
| ---- | ----- |
| `test_dailyValuesObject_fxConversion` | isConverted() und isProvisional() je nach Kursdatum; clearFxConversion() setzt beides zurück |
| `test_fxConversion_roundTrip` | fx_currency und fx_rate_date werden gespeichert und gelesen |
| `test_fxConversion_notConverted_storedAsNull` | Nicht umgerechnete Zeile trägt NULL in beiden Spalten |
| `test_fxConversion_upsertEuroClearsConversion` | Überschreiben ohne Umrechnung (Wechsel auf EUR-Ticker) löscht die alte Angabe |
| `test_upsertList_stats_conversionChangeIsUpdate` | Gleiche Kurse, anderes Kursdatum (nachgerechnet): zählt als Änderung; zweites Mal unverändert |
| `test_findProvisional` | Nur vorläufige Zeilen der Aktie, älteste zuerst |
| `test_dailyValuesCurrency_roundTripInsertAndUpdate` (tst_sharerepository) | Währung der Tageswerte-Quelle über insert/update; leer wird NULL; Anzeigewährung `currency` bleibt EUR |

---

### tests/database/ — Database Unit-Tests

Tabellen-Existenz, Indizes, Foreign Keys, Default-Werte, WAL-Modus, Transaktionen,
Schema- und Datenmigration.

Schema-Migration (ergänzt 08.08.2026, siehe ARCHITECTURE.md,
"Schema-Migration bestehender Portfolios"):

| Test | Prüft |
| ---- | ----- |
| `test_share_splits_table_exists` | Tabelle wird von `createSchema()` angelegt |
| `test_ticker_tables_exist` (**16.12.2026**) | `share_tickers` und `share_ticker_searches` werden von `createSchema()` angelegt (Database 1.6.0) |
| `test_share_tickers_unique_per_listing` (**16.12.2026**) | Zwei Codes an derselben Börse erlaubt, dieselbe Handelslinie doppelt nicht |
| `test_share_splits_has_document_column` | Spalte `document` ist nach `open()` vorhanden |
| `test_migration_addsMissingDocumentColumn` | Alte Tabelle ohne `document` → Spalte wird beim nächsten `open()` nachgezogen, bestehende Zeilen bleiben erhalten |
| `test_migration_isIdempotent` | Zweites und drittes `open()` legen die Spalte nicht erneut an |

@note Die beiden Migrationstests arbeiten als einzige in dieser Datei mit einer
DATEI-Datenbank in einem `QTemporaryDir`, nicht mit `:memory:`. Der Grund ist
zwingend: beim Schliessen einer In-Memory-Datenbank verschwindet ihr gesamter
Inhalt. Der von Hand hergestellte Altzustand (Tabelle ohne `document`) wäre
beim erneuten Öffnen also gar nicht mehr da, und der Test bewiese nichts — er
liefe grün, egal ob `migrateSchema()` existiert oder nicht. Beide Tests stellen
am Ende mit `open(":memory:")` den Ausgangszustand für `cleanupTestCase()`
wieder her.

@note `test_migration_isIdempotent` deckt den Fall ab, der in der Praxis am
häufigsten eintritt: jedes weitere Öffnen eines bereits migrierten Portfolios.
Ein zweites `ALTER TABLE` mit demselben Spaltennamen wäre ein SQL-Fehler und
liesse `open()` scheitern — die Anwendung würde also ab dem zweiten Start nicht
mehr hochkommen.

Kürzel- und Zusatz-Spalten in `shares` (ergänzt 12.12.2026, v1.34.0, siehe
ARCHITECTURE.md, "Zentrale URL-Vorlagen und Kuerzel je Aktie"):

| Test | Prüft |
| ---- | ----- |
| `test_shares_has_symbol_and_extra_columns` | Die vier Spalten sind nach `open()` vorhanden |
| `test_migration_addsMissingShareSymbolColumns_keepsUrls` | Alte `shares`-Tabelle ohne die Spalten → nachgezogen, URL unverändert, Kürzel leer (keine automatische Umstellung); zweites Öffnen legt nichts doppelt an |

Tageswerte in Fremdwährung (ergänzt 29.12.2026, Database 1.7.0, siehe
ARCHITECTURE.md, "Tageswerte in Fremdwaehrung"):

| Test | Prüft |
| ---- | ----- |
| `test_fx_rates_table_exists` | `fx_rates` wird angelegt, Spalten in der erwarteten Reihenfolge |
| `test_fx_rates_onePerProviderCurrencyDay` | Gleicher Tag in anderer Währung erlaubt, doppelt nicht; Kurs 0 abgewiesen |
| `test_fx_columns_exist` | `shares.daily_values_currency`, `daily_values.fx_currency` und `fx_rate_date` sind vorhanden |
| `test_migration_addsFxColumns_keepsDailyValues_sameColumnOrder` | Stand Database 1.6.0 → Spalten nachgezogen, Tageswert unverändert und NULL (nicht umgerechnet), Währung des Papiers NULL, Spaltenreihenfolge von `daily_values` und `shares` wie bei einem frischen Portfolio, zweites Öffnen legt nichts doppelt an |

Depotnummer-Migration (ergänzt 18.09.2026, siehe ARCHITECTURE.md,
"Depotnummern im alten Format (Nummer - Bank)"):

| Test | Prüft |
| ---- | ----- |
| `test_depotNormalizer` (datengetrieben, 11 Zeilen) | Die Regel von `DepotNumberNormalizer` ohne Datenbank: ING/DKB-Format, führende Null, umgebende Leerzeichen, zweites " - " im Banknamen; Gegenproben (schon bereinigt, leer, Buchstaben vor " - ", kein Ziffernblock, Bindestrich ohne Leerzeichen) bleiben unverändert |
| `test_depotMigration_memoryDatabase_nothingToReport` | Frische Datenbank ohne Altwerte → kein Bericht |
| `test_depotMigration_normalizesBuysSalesAndDividends` | Altwerte in allen drei Tabellen werden umgestellt, Gegenproben bleiben |
| `test_depotMigration_reportNamesCountsAndReplacements` | Bericht nennt Anzahl je Tabelle (ohne Gegenproben) und die vorkommenden Ersetzungen — Grundlage des Hinweisdialogs |
| `test_depotMigration_backupHoldsPreviousState` | Sicherung liegt neben dem Portfolio, enthält den Stand VOR der Umstellung, und ihr Name enthält kein `_<Name>_` (sonst griffe die Backup-Rotation) |
| `test_depotMigration_isIdempotent` | Zweites Öffnen: kein Bericht, keine zweite Sicherung |
| `test_depotMigration_nothingToDo_noBackup` | Portfolio ohne Altwerte: weder Bericht noch Sicherungsdatei |
| `test_depotMigration_backupFails_dataUnchanged_retriedOnNextOpen` | Belegter Sicherungspfad → `open()` gelingt trotzdem, nichts umgestellt, fremde Datei unangetastet; nach Freigabe holt das nächste `open()` die Umstellung nach |

@note Die Migrationstests arbeiten mit Datei-Datenbanken, gleiche Begründung
wie oben. Der Fehlschlag der Sicherung wird herbeigeführt, indem der Test die
Sicherungspfade der nächsten zehn Sekunden vorab mit eigenen Dateien belegt;
dafür ist `Database::migrationBackupPath()` öffentlich und nimmt den
Zeitpunkt als Parameter. Ohne diesen Weg bliebe die Zusage "ohne Sicherung
keine Umstellung" ungeprüft.

@note Der Hinweisdialog selbst (`MainWindow::buildDepotNumberMigrationMessage()`)
ist hier nicht abgedeckt; startbezogene Dialoge sind in allen Testzielen
abgeschaltet, geprüft wird der Bericht, auf dem sein Text aufbaut.

---

### tests/app/ — AppStartup + IconProvider + SingleInstanceGuard Unit-Tests

Startverhalten der Applikation (fehlende DB, leerer Pfad, erstes Öffnen), Icon-Verfügbarkeit
aller definierten `IconProvider::IconName`-Werte, sowie die Bezeichner-Logik der
Single-Instance-Sperre — `tst_appstartup`, `tst_iconprovider` und `tst_singleinstanceguard`.

@note `AppStartup::settingsPath()` liefert seit dem Bugfix vom 29.07.2026
(siehe ARCHITECTURE.md, "settings.ini nicht persistent im AppImage") einen
Pfad unter `QStandardPaths::AppConfigLocation` statt neben der Executable —
letzteres brach unter einem Linux-AppImage, dessen FUSE-Mountpunkt bei jedem
Start ein neues, zufälliges Verzeichnis ist. Der bisherige Test
`test_settingsPath_containsAppDir` (prüfte `startsWith(applicationDirPath())`)
wurde durch `test_settingsPath_isInStandardConfigLocation` ersetzt (prüft
`startsWith(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation))`).
Neu hinzugekommen: `test_settingsPath_directoryIsCreated`, da `settingsPath()`
jetzt aktiv `QDir().mkpath(...)` auf das Zielverzeichnis aufruft — bei einem
brandneuen Config-Verzeichnis existiert es sonst noch nicht, und `QSettings`
legt darin ohne existierendes Elternverzeichnis keine Datei an.

@note `AppStartup::openDatabase()` hat seit 19.07.2026 einen zweiten Parameter
`showErrorDialog = true` — bei `false` wird bei einem Öffnungsfehler nur
`qCritical()` geloggt statt eines blockierenden `QMessageBox::critical()`.
`test_openDatabase_invalidPath_returnsFalse` ruft explizit mit `false` auf,
da dieser Test bewusst den Fehlerfall (Pfad zeigt auf ein Verzeichnis statt
eine Datei) auslöst und sonst am Dialog hängen bliebe. Alle anderen
`openDatabase()`-Tests lösen keinen Fehler aus und sind vom Parameter nicht
betroffen. Produktivaufruf in `main.cpp` bleibt unverändert (`showErrorDialog`
defaultet auf `true`).

@note `AppStartup::loadSettings(path)` (neu, Bugfix 24.07.2026 — siehe
ARCHITECTURE.md, "Erstlauf ohne settings.ini") ersetzt den bis dahin direkten
`AppSettings::instance().load(...)`-Aufruf in `main()`. Persistiert die
In-Memory-Defaults sofort per `AppSettings::save()`, falls die Datei am
übergebenen Pfad vor dem Laden noch nicht existierte, und gibt zurück, ob sie
vorher existierte. `test_loadSettings_missingFile_createsFileWithDefaults`
prüft die Neuanlage in einem `QTemporaryDir`-Sandbox-Pfad (nie ein echter
Installations- oder Testbinary-Pfad). `test_loadSettings_existingFile_
returnsTrueAndPreservesValues` ruft `loadSettings()` zweimal auf denselben
Pfad auf und ändert dazwischen `language` — der zweite Aufruf darf die schon
vorhandene Datei nicht mit frischen Defaults überschreiben, was der Test über
den erhalten gebliebenen Wert verifiziert.

@note `SingleInstanceGuard::buildServerName()` (neu, Feature 03.08.2026, "Die
Anwendung darf nur einmal gestartet werden") ist reine, seiteneffektfreie
String-Logik ohne Datei-/Socket-I/O — deswegen `public static` und direkt
testbar, gleiches Muster wie damals `MainWindow::buildDailyValuesUrl()` (seit
v1.33.1 als freie Funktion in `app/utils/ShareApiUrl.h`).
`tryAcquire()`/`activationRequested()` selbst (echtes `QLockFile` +
`QLocalServer`/`QLocalSocket` über mehrere Prozesse) bleiben bewusst
ungetestet — kein sauberer Weg, zwei echte, unabhängige Prozessinstanzen
deterministisch in einem einzelnen QTest-Lauf zu simulieren. Siehe
ARCHITECTURE.md für Details.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_buildServerName_containsOrgAndAppName` | Org- und App-Name im Ergebnis | Beide Teilstrings sowie "SingleInstance" enthalten |
| `test_buildServerName_differentAppNames_produceDifferentNames` | Zwei unterschiedliche App-Namen | Ergebnisse unterscheiden sich |
| `test_buildServerName_sameInputs_areDeterministic` | Zweimaliger Aufruf mit identischen Argumenten | Identisches Ergebnis |
| `test_buildServerName_containsNoSpaces` | Org-/App-Name mit Leerzeichen | Leerzeichen im Ergebnis durch `_` ersetzt |

---

### tests/config/ — Konfiguration Unit-Tests

Laden und Parsen von `WebSites.xml` und `Documents.xml` — `tst_websitesconfig` und `tst_documentsconfig`.

Seit dem 26.08.2026 liegt hier ausserdem `tst_appsettings` (seit 16.12.2026
23 Tests; zwei pruefen die API-URL-Vorlagen, vier die EODHD-Warnschwelle, siehe unten): Setzen und Zuruecklesen von Logger-Farben, -Leveln und
-Komponenten, der Sound-Optionen, des Yahoo- und (seit v1.33.0) des
EODHD-API-Schluessels (`test_apiSettings_saveEodhdKey_writesIniAndSurvivesReload`
prueft den INI-Schluessel `API/KeyEodhd` und das Neuladen), der
API-URL-Vorlagen (v1.35.0: `test_apiUrlTemplate_writesIniAndSurvivesReload`
prueft `API/Yahoo/MarketPriceUrl` in der Datei und nach dem Neuladen,
`test_apiUrlTemplate_emptyRemovesIniEntry_keysUntouched` das Entfernen des
Eintrags bei leerer Vorlage, ohne dass `API/KeyEodhd` aus derselben Gruppe
mit verschwindet), des
Portfolio-Pfades und des Schalters `Debug/ShowDiagnostics`. Fuer letzteren
prueft `test_debugSettings_showDiagnosticsDefaultsToFalse` den Standardwert,
`test_debugSettings_setShowDiagnosticsIsWrittenToIni` den INI-Schluesselnamen
direkt in der Datei und `test_debugSettings_showDiagnosticsIsReadFromIni` den
Praxisweg (Wert von Hand in die INI, dann laden). Der Default-Test steht
bewusst zuerst, weil `load()` fehlende Schluessel aus dem aktuellen Member
uebernimmt und ein einmal gesetztes `true` sonst nicht mehr wegzuladen waere.
Fuer die Zeitraum-Einstellungen der Charts (seit 20.09.2026) pruefen
`test_chartSettings_defaultsMatchPreviousViewDefaults` die Defaults (Monat/1
und Jahr/1), `test_chartSettings_settersAreWrittenToIniSeparately` die vier
Schluessel im Abschnitt `Charts` und `test_chartSettings_readFromIniAndCountBelowOneIsRaised`
das Lesen aus der INI samt Anhebung einer Anzahl unter 1. Die Faelle
standen bis dahin in `tst_mainwindow.cpp` zwischen den MainWindow-Tests,
obwohl sie weder Dialog noch MainWindow beruehren. Das Ziel laeuft mit einer
`QCoreApplication` statt `QApplication` und braucht damit auch in der CI
keinen Offscreen-QPA; `Qt6::Gui` kommt allein wegen `QColor` dazu,
`Qt6::Sql`/`Database` allein wegen des einen Tests, der einen Portfolio-Pfad
oeffnet.

Warnschwelle EODHD-Zusatz-Kontingent (v1.37.0, siehe ARCHITECTURE.md,
"Ticker-Liste je ISIN (EODHD)"):

| Test | Prüft |
| ---- | ----- |
| `test_eodhdExtraLimitWarning_defaultIs200_notInIni` | Standard 200, kein Eintrag in der INI |
| `test_eodhdExtraLimitWarning_deviation_writesIniAndSurvivesReload` | Abweichung steht als `API/Eodhd/ExtraLimitWarning` in der INI und übersteht das Neuladen; zurück auf 200 entfernt den Eintrag |
| `test_eodhdExtraLimitWarning_missingEntryAfterReload_isDefaultAgain` | Fehlt der Eintrag, liefert `load()` wieder 200 statt des alten Werts |
| `test_eodhdExtraLimitWarning_negativeIsZero` | Negative Werte zählen als 0 |

@note Weil `AppSettings` ein prozessweiter Singleton ist, setzen die Tests
jeden geaenderten Wert am Ende wieder auf den Ausgangswert zurueck — das
Muster stammt aus `tst_mainwindow.cpp` und ist unveraendert uebernommen. Ein
`AppSettings::instance().load(QString())` in `cleanupTestCase()` bleibt auch
hier verboten (siehe "Haeufige Fehlerquellen").

Ein `<Bank>`-Eintrag in `Documents.xml` beschreibt genau EIN DEPOT bei einer
Bank; die Depotnummer aus `BankIdentifierValue` ist sein eineindeutiges
Merkmal, der Bankname ist reiner Anzeigetext (Nessies Klarstellung
25.08.2026, siehe ARCHITECTURE.md, "Bankerkennung: Mehrdeutigkeit ueber die
Depotnummer"). Danach richten sich seit dem 25.08.2026 diese Pruefungen in
`tst_documentsconfig`:

| Test | Prüft |
| ---- | ----- |
| `test_findByDepotNumber_found` / `test_findByDepotNumber_notFound` | Nachfolgerin von `findByName()`, das ersatzlos entfallen ist |
| `test_findByDepotNumber_twoDepotsSameBank_areDistinguished` | Zwei Eintraege mit demselben `Name`, verschiedenen Nummern — beide behalten ihren eigenen Regelsatz |
| `test_load_duplicateDepotNumber_returnsError` | Doppelte Depotnummer ist ein Konfigurationsfehler: `LoadResult::DuplicateDepotNumber` |
| `test_load_sameBankNameDifferentDepotNumbers_succeeds` | Gegenprobe — gleicher Bankname bei verschiedenen Nummern ist der ERLAUBTE Fall |

@note Abgewiesen wird die ganze Datei, nicht nur der zweite Eintrag: welcher
der beiden Regelsaetze fuer einen Beleg gilt, waere sonst nicht mehr
entscheidbar, und eine halbierte Konfiguration liefert falsche Werte statt
eines sichtbaren Fehlers.

---

### tests/utils/ — Utility Unit-Tests (neu 27.07.2026)

#### tst_documentclassifier — DocumentClassifier

Executable: `tst_documentclassifier`
Klasse unter Test: `DocumentClassifier` (app/utils/)

Reine Logik-Tests, kein GUI, kein `pdftotext`, keine Datenbank — baut sich
je Testfall ein kleines `Documents.xml`-Fixture per `QTemporaryDir`, exakt
nach demselben Muster wie `tst_documentsconfig` (`writeXml()`-Helper).

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_classify_buyDocument_matched` | BankIdentifier + BuyIdentifier treffen | `matched = true`, `type = Buy` |
| `test_classify_saleDocument_matched` | BankIdentifier + SaleIdentifier treffen | `matched = true`, `type = Sale` |
| `test_classify_dividendDocument_matched` | BankIdentifier + DividendIdentifier treffen | `matched = true`, `type = Dividend` |
| `test_classify_unknownDepot_notMatched` | Kein BankIdentifier trifft | `matched = false` |
| `test_classify_knownDepot_unknownType_notMatched` | Depot erkannt, aber kein Dokumenttyp-Identifier trifft | `matched = false` — bewusst kein Fallback (anders als in den vier Presentern) |
| `test_classify_emptyConfig_notMatched` | `DocumentsConfig` nie geladen | `matched = false`, kein Absturz |
| `test_classify_emptySaleIdentifier_doesNotSwallowDividend` | Bank mit LEERER `SaleIdentifier`-Regel (Aufbau von Cortal Consors) | Die Gutschrift wird als `Dividend` erkannt — ein leeres Muster identifiziert nichts |
| `test_detectDocumentType_emptyIdentifier_isSkipped` | dasselbe für den Presenter-Weg | Leere Kennung wird übersprungen, kein Fehltreffer |
| `test_classify_unknownDocumentType_reportsDepotMatched` / `test_classify_unknownDepot_reportsDepotNotMatched` / `test_classify_success_alsoSetsDepotMatched` | `Result::depotMatched` | Aufrufer kann "Depot unbekannt" von "Belegtyp unbekannt" unterscheiden |
| `test_extractWkn_found` / `test_extractIsin_found` | Regel mit Capture-Gruppe im Text vorhanden | Getrimmter Wert der ersten Capture-Gruppe |
| `test_extractWkn_notPresentInDocType_returnsEmpty` | Dokumenttyp (hier: Sale) hat keine `Wkn`-Regel | Leerer String, kein Absturz |
| `test_extractFieldValue_noMatch_returnsEmpty` | Regel vorhanden, aber Text enthält keinen Treffer | Leerer String |
| `test_extractWkn_honoursFoundIndex` | Regel mit `FoundIndex="1"` (Aufbau der DKB: erstes Klammerpaar ist die Spaltenüberschrift) | Der ZWEITE Treffer zählt — der Bugfix vom 21.08.2026 |
| `test_extractFieldValue_skipsEmptyCaptureGroups` | Ausdruck mit Alternativen, erste Gruppe bleibt leer | Erste NICHT-LEERE Fanggruppe, wie im `Parser` |
| `test_extractWkn_foundIndexBeyondLastMatch_returnsEmpty` | Geforderter Trefferindex existiert im Text nicht | Leerer String — geraten wird nicht |
| `test_extractFieldValue_emptyExpression_returnsEmpty` | Leeres Muster als Regel | Leerer String statt "trifft überall" |
| `test_matchDepotIndex_found` / `test_matchDepotIndex_notFound_leavesIndexUnchanged` | Depot-Erkennung isoliert (ohne Typ-Erkennung) | Index gesetzt bzw. unverändert |
| `test_detectDocumentType_matches_buyIdentifier` | Identifier-Treffer gewinnt gegen einen absichtlich "falschen" Fallback | Erkannter Typ, nicht der Fallback |
| `test_detectDocumentType_noIdentifierMatch_returnsFallback` | Depot erkannt, kein Identifier trifft | Übergebener Fallback-Typ (spiegelt z. B. `PresenterSaleEdit`s Default auf `DocumentType::Sale`) |

Erkennung ueber die Depotnummer (Bugfix 25.08.2026). Das Fixture
`xmlWithTwoDepotsSharingLabel()` baut DKB und Cortal Consors mit ihren
ECHTEN Regeln und Nummern nach — nur ihr Zusammenspiel erzeugt den Fehler:
beide beschriften mit "Depotnummer", die DKB steht zuerst und sucht bis zu
neun Ziffern, was auf der zehnstelligen Consors-Nummer ebenfalls trifft.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_matchDepotIndex_sharedLabel_picksDepotWithMatchingNumber` | Consors-Beleg bei gleicher Beschriftung | Landet bei Consors — vor dem Bugfix bei der DKB |
| `test_matchDepotIndex_sharedLabel_firstDepotStillFound` | DKB-Beleg | Die DKB verliert ihren eigenen Beleg nicht |
| `test_matchDepotIndex_firstDepotRuleStillMatchesForeignDocument` | DKB-Regel gegen den Consors-Text | Sie trifft und faengt `087803142` — der Treffer besteht fort, entscheidet aber nicht mehr |
| `test_matchDepotIndex_alternation_colonForm` | Consors-Schreibweise MIT Doppelpunkt | Wert aus Fanggruppe 2 kommt an — deshalb laeuft die Entnahme ueber `extractFieldValue()` |
| `test_matchDepotIndex_unknownDepotNumber_notFound` | Passende Beschriftung, fremde Nummer | Nicht erkannt, Index unveraendert |
| `test_classify_sharedLabel_usesOwnDocumentRules` | derselbe Befund auf `classify()`-Ebene | Der CONSORS-Regelsatz gilt: `Date` sucht "Valuta", nicht "Zahlbarkeitstag" |
| `test_matchDepotIndex_emptyBankIdentifierRule_notFound` | Leere `BankIdentifier`-Regel | Identifiziert nichts — die Zusage von `regexMatches()` gilt nach der Umstellung auf `extractFieldValue()` weiter |

@note **`matchDepotIndex()`/`detectDocumentType()` (ergänzt 27.07.2026, damals
`matchBankIndex()`):** Diese beiden Bausteine wurden zusätzlich zu
`classify()` eingeführt, damit
`PresenterBuyEdit`/`PresenterSaleEdit`/`PresenterDividendEdit`/
`PresenterShareAdd` nach ihrem Refactoring (s. ARCHITECTURE.md, "Schritt 2")
weiterhin ihren jeweils eigenen Dokumenttyp-Fallback verwenden können, wenn
das Depot erkannt wurde, aber kein Identifier eindeutig trifft — anders als
`classify()`, das für die Direkterfassung bewusst nie rät.

@note Grenze dieser Testziele, festgehalten nach dem Feldtest vom 26.08.2026:
sie arbeiten auf NACHGEBAUTEN Belegtexten — abgetippt aus anonymisierten
Screenshots, formatiert wie `pdftotext -layout` sie liefern sollte. Der Weg
davor bleibt unabgedeckt: echtes PDF, echter `pdftotext`-Aufruf, echte
Zeichenkodierung. Gruene Testlaeufe zeigen, dass die Regel stimmt, nicht dass
die Annahme ueber ihre Eingabe stimmt. Nessie hat deshalb nach den drei
Commits echte Belege durch die Direkte Dokumentenerfassung geschickt; sie
werden ihrem jeweiligen Depot zugeordnet, soweit die Belegart vorliegt.

@note Warum `test_matchDepotIndex_firstDepotRuleStillMatchesForeignDocument`
kein ueberfluessiger Test ist: ohne ihn waere die Aussage der beiden Tests
darueber mehrdeutig. Sie waeren auch dann gruen, wenn die DKB-Regel gar nicht
mehr anschluege — und die ganze Umstellung haette ihre Rechtfertigung
verloren.

@note **Kein Test für `PdfTextExtractor`:** Die Klasse kapselt nur den
`QProcess`-Aufruf von `pdftotext` — konsistent mit der bestehenden
Projektkonvention, `QProcess`-getriebene `pdftotext`-Codepfade nicht direkt
zu automatisieren (siehe z. B. die `onBrowseDocument()`-Methoden der fünf
Editier-Dialoge, ebenfalls ungetestet aus demselben Grund). Ein Test müsste
entweder einen echten `pdftotext`-Aufruf gegen eine mitgelieferte Test-PDF
voraussetzen (Umgebungsabhängigkeit in CI) oder `QProcess` selbst mocken,
was für einen so simplen Wrapper unverhältnismäßigen Aufwand bedeuten würde.

@note Nachtrag 27.08.2026: die Klasse ist seit dem Prozesslebenszyklus-Fix
(siehe ARCHITECTURE.md, "Zurückbleibender pdftotext-Prozess") kein reiner
Wrapper mehr — Abbruch bei erneutem `extract()`, `cancel()`, Destruktor und
die Behandlung von `FailedToStart` sind eigenes Verhalten. Getestet ist es
trotzdem nicht, und zwar mangels Naht: alle vier Zusagen brauchen einen
Prozess, der lange genug lebt, um ihn abzubrechen, oder einen Programmnamen,
der sich nicht starten lässt. Beides setzt voraus, dass der Programmname von
außen setzbar wäre — heute steht `pdftotext` fest im Code. Diese Naht
einzuziehen wäre mehr Maschinerie als die Behebung selbst und würde ein Feld
allein für Tests öffentlich machen. Stattdessen gilt ein Abnahmekriterium für
den Testlauf: die Zeile "QProcess: Destroyed while process is still running"
darf im Protokoll nicht mehr vorkommen.

#### tst_shareupdaterules — ShareUpdateRules (neu 06.08.2026)

Executable: `tst_shareupdaterules`
Klasse unter Test: `ShareUpdateRules` (app/utils/ShareUpdateRules.h)

Der schlankeste Testlauf im Projekt: keine Datenbank, keine Widgets, kein
`QApplication` (`QTEST_APPLESS_MAIN`), im CMake-Ziel nur `Qt6::Test` und
`ShareObject.cpp` wegen der Enum-Definitionen. Genau darum liegt die Regel in
einem eigenen Modul statt in einem der beiden Presenter — sie wird an drei
Stellen gebraucht (`ViewShareEdit`, `PresenterShareEdit`, `MainWindow`) und
muss losgelöst von allen dreien prüfbar bleiben. Siehe ARCHITECTURE.md,
"Erledigt / Archiv", "Tageswert-Historie bei Bestand > 0 erzwingen".

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_requiresDailyValues_zeroVolume_false` | Bestand exakt 0 | `false` |
| `test_requiresDailyValues_positiveVolume_true` | Bestand 1,0 und 0,0001 | `true` in beiden Fällen |
| `test_requiresDailyValues_floatingPointNoise_false` | Bestand `1e-12` sowie exakt `kVolumeEpsilon` | `false` — Grenzfall `>`, nicht `>=` |
| `test_requiresDailyValues_justAboveEpsilon_true` | Bestand `kVolumeEpsilon * 10` | `true` |
| `test_requiresDailyValues_negativeVolume_false` | Negativer Bestand (mehr verkauft als gekauft) | `false` — darf keinesfalls als Bestand durchgehen |
| `test_updateTypeIncludesDailyValues_allFourTypes` | Alle vier `ShareUpdateType`-Werte | `Both`/`DailyValues` = true, `MarketPrice`/`None` = false |
| `test_isUpdateTypeAllowed_withHolding_onlyDailyVariants` | Bestand 12,5 gegen alle vier Typen | Nur `Both` und `DailyValues` zulässig |
| `test_isUpdateTypeAllowed_withoutHolding_everythingAllowed` | Bestand 0 gegen alle vier Typen | Alle vier zulässig — ohne Bestand kostet die fehlende Historie nichts |
| `test_isUpdateTypeAllowed_boundary_epsilonCountsAsNoHolding` | `None` bei `kVolumeEpsilon` bzw. dem Zehnfachen | Zulässig bzw. unzulässig |
| `test_sharesNeedingDailyValues_emptyList_returnsEmpty` | Leere Eingabeliste | Leeres Ergebnis |
| `test_sharesNeedingDailyValues_allCompliant_returnsEmpty` | Vier korrekte Aktien, darunter zwei verkaufte mit `None`/`MarketPrice` | Leeres Ergebnis |
| `test_sharesNeedingDailyValues_mixed_returnsOnlyOffenders` | Vier Aktien, zwei davon Verstöße | Genau 2 Treffer, Eingangsreihenfolge erhalten |
| `test_sharesNeedingDailyValues_keepsAllFields` | Ein Verstoß mit allen Feldern gesetzt | `guid`, `wkn`, `name`, `updateType`, `currentVolume` unverändert im Ergebnis |

@note Die Reihenfolge wird bewusst mitgeprüft: die Startmeldung im
`MainWindow` listet die Aktien in derselben Reihenfolge wie das Grid, weil
`sharesNeedingDailyValues()` die Eingangsreihenfolge von
`ShareRepository::findAll()` (nach Name sortiert) durchreicht.

---

### tests/forms/ — Forms Unit-Tests

#### tst_mainwindow — MainWindow

Executable: `tst_mainwindow`  
Klassen unter Test: `MainWindow`, `Database`

@note Seit dem 26.08.2026 testet dieses Ziel nur noch `MainWindow` selbst.
`ModelShareAdd`/`PresenterShareAdd`/`ViewShareAdd` sind nach
`tst_shareaddform` gewandert, `ModelBrokerageEdit`/`PresenterBrokerageEdit`/
`ViewBrokerageEdit` nach `tst_brokeragesform`, `ModelShareEdit`/
`PresenterShareEdit` nach `tst_shareeditform` und die zehn
AppSettings-Faelle nach `tests/config/tst_appsettings.cpp`. Von 255 Tests
sind 114 geblieben — die Chart- und ShareDetails-Faelle darunter bleiben
bewusst hier, weil sie ein echtes `MainWindow` konstruieren bzw. dessen
Fixture (`seedDepotwertPortfolio()`, `findFinalTable()`) brauchen; sie nach
`tst_chartform`/`tst_sharedetailsform` zu verschieben haette diesen beiden
bewusst schlanken Zielen `MainWindow.cpp`, Qt6::Charts und die Datenbank
aufgehalst.

@note `ModelBuyEdit`/`PresenterBuyEdit`/`ViewBuyEdit` sind weiterhin als
Produktionsquellen Teil von `tst_mainwindow` (Compile-Abhängigkeit über
`ViewShareEdit`), werden dort aber nicht mehr getestet — siehe `tst_buysform`.
Seit 22.08.2026 gilt dasselbe für `ModelDividendEdit`/`PresenterDividendEdit`/
`ViewDividendEdit` (siehe `tst_dividendform`), `ModelSaleEdit`/
`PresenterSaleEdit`/`ViewSaleEdit` (siehe `tst_salesform`) und für
`OwnMessageBox`/`BackupWorker`/`BackupProgressDialog` (siehe `tst_ownmessagebox`
bzw. `tst_backupform`, beide ebenfalls seit 22.08.2026) — alle vier bleiben
Compile-Abhängigkeit von `MainWindow.cpp`, werden aber in `tst_mainwindow`
nicht mehr getestet. `tst_mainwindow.cpp` enthält damit nur noch
`TestMainWindow` — die ursprünglich fünf Testklassen dieser Datei sind
vollständig auf eigene Ziele verteilt.
`ViewShareEdit` wurde in `tst_shareeditform` ausgelagert.

@note Stub-Pattern: Für Presenter-Tests werden `StubView*` und `StubModel*`
verwendet — leichtgewichtige Implementierungen der Interfaces ohne echte UI
oder Datenbank.

CMake-Hinweis: `tst_mainwindow` benötigt `AUTOMOC ON` sowie alle
`.cpp`-Quelldateien neuer Forms in `target_sources` und deren Verzeichnisse
in `target_include_directories`.

MainWindow:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_construction_windowTitleSet` | Fenstertitel nach Konstruktion gesetzt | Enthält "Share Portfolio Manager" |
| `test_construction_windowTitleContainsVersion` | Feature 01.08.2026: Fenstertitel zeigt App-Version | Titel matcht `\(Version \d+\.\d+\.\d+\)` |
| `test_construction_actionsDisabledAtStart` | Menüaktionen ohne Portfolio deaktiviert | `isEnabled()` = false |
| `test_clearPortfolioTables_removesAllRows` | 2 Datentabellen starten leer, 2 Footer behalten ihre 3 Summenzeilen | `emptyCount` = 2, `footerCount` = 2 |
| `test_finalValueTable_showsFinalFields` | Regression Depotwert-Anzeige: Tab zeigt die `…Final`-Felder (mit Brokerage), nicht die brokeragefreien Marktwerte | "Aktuelle Entwicklung" = `profitLossFinal` (-1009,90), "Einzahlung" = `purchaseValueFinal` (1009,90) statt 1000,00 |
| `test_finalValueTable_priceAndCostDividendBottomColorIsNeutral` | Regression Bugfix 03.07.2026: Unterzeile von "Kosten/Dividenden" und "Preis" (Depotwert) nutzt `neutral` statt `muted` | `BottomColor.alpha()` = `neutral.alpha()` für beide Zellen |
| `test_marketValueTable_priceBottomColorIsNeutral` | Regression Bugfix 03.07.2026: Unterzeile von "Preis" (Marktwert) nutzt `neutral` statt `muted` | `BottomColor.alpha()` = `neutral.alpha()` |
| `test_finalValueFooter_costDividendCell` | Depotwert-Footer: Kosten/Dividenden als 2-zeiliger Wert in der Mittelzeile | Zelle (Zeile 1, Spalte Kosten/Dividenden) `TwoLineRole::Top` = `totalBrokerage` (9,90), `Bottom` = `totalDividend` (0,00) |
| `test_updatePortfolioLabel_defaultValues` | Portfolio-Label existiert | `findChild<QLabel*>()` nicht null |
| `test_newPortfolio_databaseCreated` | Neue DB-Datei wird angelegt | `QFileInfo::exists()` = true |
| `test_newPortfolio_schemaCreated` | Schema-Tabellen vorhanden nach Anlage | Tabellen existieren in DB |
| `test_newPortfolio_closePreviousBeforeOpening` | Bestehende DB wird vor Neuanlage geschlossen | Kein Verbindungsleck |
| `test_newPortfolio_settingsPathUpdated` | Pfad in AppSettings gespeichert | `AppSettings::portfolioPath()` = neuer Pfad |
| `test_openPortfolio_existingDatabase_opens` | Bestehende DB wird geöffnet | Kein Fehler |
| `test_openPortfolio_sharesLoadedFromDatabase` | Shares werden aus DB geladen | `findAll().size()` = 2 |
| `test_openPortfolio_emptyDatabase_noShares` | Leere DB → keine Shares | `rowCount()` = 0 |
| `test_startup_missingPortfolioFile_showsWarning` | DB-Datei fehlt → Warnung | Text enthält "Portfolio nicht gefunden" |
| `test_startup_emptyPortfolioPath_showsHint` | Kein Pfad gesetzt → Hinweis | Statusmeldung nicht leer |
| `test_addStatusMessage_appearsInTextEdit` | Statusmeldung erscheint im TextEdit | Text vorhanden |
| `test_addStatusMessage_containsTimestamp` | Zeitstempel im Format HH:MM:SS | Regex `\d{2}:\d{2}:\d{2}` matcht |
| `test_addStatusMessage_startupMessagePresent` | Startmeldung nach Konstruktion vorhanden | TextEdit nicht leer |
| `test_disableAllControls_onConfigError` | Konfigurationsfehler → alle Controls deaktiviert | `isEnabled()` = false |
| `test_shareAddDialog_canBeConstructed` | ShareAdd-Dialog öffnet ohne Absturz | Kein Absturz |
| `test_loggerSettings_saveColors` | Logger-Farben werden gespeichert und geladen | Gespeicherter Wert = gelesener Wert |
| `test_loggerSettings_saveLevels` | Logger-Level werden gespeichert | Level korrekt geladen |
| `test_loggerSettings_saveComponents` | Logger-Komponenten werden gespeichert | Komponenten korrekt geladen |

@note Bugfix (24.07.2026, siehe ARCHITECTURE.md "Log-Meldungsfarben
theme-neutral"): `AppSettings::m_logColors`-Defaults wurden von
Dark-Theme-optimierten auf theme-neutrale Farben umgestellt (u. a. Start/Info
von `#e0e0e0` auf `#808080`), da sie auf hellem Theme (reproduzierbar im
Linux-AppImage mangels Platform-Theme-Plugin) praktisch unlesbar waren.
`test_loggerSettings_saveColors` bleibt unverändert gültig, da er nur einen
expliziten Farbwert rundtestet, nicht den Default. Kein neuer Test für die
konkreten Default-Hex-Werte selbst — Farben sind bewusst frei über den
Logger-Dialog konfigurierbar, ein hartes `QCOMPARE` auf exakte Hex-Strings
wäre bei der nächsten Farbanpassung nur Reibung ohne echten
Regressionsschutz. Verifikation erfolgte visuell (Screenshot vor/nach dem
Fix). `LoggerSettingsForm::k_colorNames` wurde um die neuen Hex-Werte
ergänzt, die alten bleiben zur Abwärtskompatibilität mit bereits
gespeicherten `settings.ini`-Dateien erhalten.

| `test_soundSettings_saveUpdateEnabled` | Sound-Einstellung (Update) gespeichert | `soundUpdateEnabled()` = true |
| `test_soundSettings_saveErrorEnabled` | Sound-Einstellung (Fehler) gespeichert | `soundErrorEnabled()` = true |
| `test_soundSettings_saveUpdateFile` | Sound-Datei (Update) gespeichert | Pfad korrekt geladen |
| `test_soundSettings_saveErrorFile` | Sound-Datei (Fehler) gespeichert | Pfad korrekt geladen |
| `test_soundSettings_scanFallback` | Kein Sound-Gerät → Fallback | Kein Absturz |
| `test_soundFile_missingDisablesSound` | Fehlende Sound-Datei deaktiviert Sound | Sound disabled |
| `test_onRefreshShare_success_playsUpdateSoundOnce_viaFakeNetwork` | Erfolgreicher Einzel-Refresh | `SoundCountingMainWindow::soundPlayCount` = 1 |
| `test_onRefreshShare_error_doesNotPlayUpdateSound_viaFakeNetwork` | Fehlgeschlagener Einzel-Refresh | `soundPlayCount` = 0 |
| `test_onRefreshAll_success_playsUpdateSoundExactlyOnce_viaFakeNetwork` | Erfolgreiches "Alle aktualisieren" (2 Aktien) | `soundPlayCount` = 1 (nicht pro Aktie) |
| `test_onRefreshAll_error_doesNotPlayUpdateSound_viaFakeNetwork` | "Alle aktualisieren" bricht mit Fehler ab | `soundPlayCount` = 0 |

@note **Sound bei erfolgreicher Aktualisierung (implementiert 21.07.2026):**
`MainWindow::playUpdateFinishedSound()` ist `private virtual`, damit die
Testklasse `SoundCountingMainWindow` (definiert direkt vor `TestMainWindow`
in `tst_mainwindow.cpp`) sie per `override` abfangen und Aufrufzeitpunkt/
-anzahl zählen kann, statt von echter `QSoundEffect`-Wiedergabe (benötigt
ein Audio-Gerät, das in CI/Testumgebungen ggf. fehlt) abhängig zu sein.
Siehe ARCHITECTURE.md, Abschnitt "Erledigt / Archiv".

@note **BackupSettingsForm (implementiert 08.07.2026):** eigene Fälle in
`tests/forms/tst_backupsettingsform.cpp` (siehe eigener Abschnitt weiter
unten), nicht in `tst_mainwindow.cpp` — analog `tst_buysform`/
`tst_shareeditform`. Regressionstests für `createBackup()` selbst (Rotation,
Präfix-Änderung, `mkpath()`, Enable/Disable) bleiben dagegen in
`TestBackupForm` (unten in dieser Datei), da `createBackup()` eine private
Methode von `MainWindow` ist und dessen volle Konstruktion braucht.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_aboutForm_appVersionSet` | About-Dialog zeigt App-Version | Version-Label nicht leer |
| `test_aboutForm_pdfConverterDetected` | About-Dialog zeigt PDF-Converter-Status | Label nicht leer |
| `test_deleteShare_removesShareFromDatabase` | Share + Remove → DB leer | `findAll().size()` = 0 |
| `test_deleteShare_nonExistentGuid_returnsFalse` | Nicht-existente GUID → kein Absturz | DB bleibt leer |
| `test_deleteShare_actionDeleteDisabledAtStart` | Entfernen-Aktion ohne Selektion deaktiviert | `isEnabled()` = false |
| `test_deleteShare_actionDeleteEnabledAfterSelection` | Entfernen-Aktion nach Zeilenauswahl aktiv (Bugfix 21./22.07.2026: `seedDepotwertPortfolio()` + `findFinalTable(window, 1)` statt manuellem `ShareRepository::insert()` ohne Buy + `findChildren<QTableWidget*>().first()` — vorher fehlten Buy-Transaktion und `AppSettings::portfolioPath`, wodurch die Aktie nicht zuverlässig mit 1 Zeile erschien und der Test in `QSKIP` lief) | `isEnabled()` = true |
| `test_onPortfolioRowDoubleClicked_nullItem_doesNotCrash` | Doppelklick-Slot mit `item == nullptr` | Kein Absturz |
| `test_onPortfolioRowDoubleClicked_emptyGuid_doesNotCrash` | Zeile mit geleerter GUID (Qt::UserRole) | Kein Absturz, kein modaler Dialog |
| `test_shareDetailsDialog_validShare_constructsAndShowsCloseButtonText` | `ViewShareDetails` direkt konstruiert | `hasValidShare()` = true, Fenstertitel = Aktienname, Close-Button = "Schließen" |
| `test_onPortfolioRowRightClicked_noItemAtPos_doesNotCrash` | `customContextMenuRequested()` mit Position ohne Zeile (leere Datentabelle) | Kein Absturz, kein Popup |
| `test_onPortfolioRowRightClicked_emptyGuid_doesNotCrash` | Zeile mit geleerter GUID (Qt::UserRole), Rechtsklick-Signal genuinely emittiert (nicht per `invokeMethod` direkt auf den Slot, siehe TESTING.md-Detailabschnitt) | Kein Absturz, kein Popup |
| `test_chartPopup_validShare_constructsWithChartChild` | `ChartPopup` direkt konstruiert (kein `show()`/`showAt()`) | Enthält ein `ViewChart`-Kindwidget; dessen `selektionBox` ist `isHidden() == true` (Compact-Modus); `chartPopupHeader`-Label enthält den Aktiennamen |
| `test_onPortfolioRowRightClicked_validGuid_popupCenteredAndNarrowerThanMainWindow` (Bugfix 02.08.2026, siehe ARCHITECTURE.md) | Echter Rechtsklick auf gültige Zeile, `MainWindow` bildschirmgeometrie-bewusst positioniert/dimensioniert | `width() == window.width() - 50`; ist der Bildschirm breit genug für das Popup: horizontal zentriert; ist er das nicht (Popup breiter als verfügbarer Bildschirm, z. B. schmale Offscreen-CI-Umgebung): linksbündig an `avail.left()` geklemmt |
| `test_chartWheel_overCountSpinAndChartView_changesIntervalCountAndRefreshes` | Mausrad-Events (`QWheelEvent`) auf `countSpin` (ohne Fokus) und auf `chartView`-Viewport | Beide erhöhen/verringern `intervalCount()`; löst jeweils einen Refresh aus (siehe ARCHITECTURE.md, "ChartForm-Details") |
| `test_chartCheckboxes_heldAndTradedVolumeAreMutuallyExclusive` | `seriesCheckBox_HeldVolume` per `findChild()` angehakt (ergänzt 12.07.2026, siehe ARCHITECTURE.md "ChartForm-Details") | `seriesCheckBox_TradedVolume` wird `setDisabled(true)` und bekommt einen Tooltip; nach dem Abhaken wieder `isEnabled() == true` und Tooltip leer — Prüfung erfolgt symmetrisch in beide Richtungen |
| `test_resolveShareGuidForDocument_matchesByWkn` | WKN im Dokumenttext vorhanden, Aktie mit dieser WKN in DB | GUID der gefundenen Aktie |
| `test_resolveShareGuidForDocument_matchesByIsin` | Nur ISIN im Dokumenttext, Aktie mit dieser ISIN in DB | GUID der gefundenen Aktie |
| `test_resolveShareGuidForDocument_wknTakesPrecedenceOverIsin` | WKN und ISIN vorhanden, gehören zu unterschiedlichen Aktien | GUID der über WKN gefundenen Aktie |
| `test_resolveShareGuidForDocument_noMatch_returnsEmpty` | WKN/ISIN im Text, aber keine passende Aktie in DB | Leerer String |
| `test_resolveShareGuidForDocument_noWknIsinRuleInDocEntry_returnsEmpty` | `DocumentEntry` ohne Wkn-/Isin-Regel (z. B. Sale/Dividend, falls in `Documents.xml` nicht vorhanden) | Leerer String, kein Absturz |

@note **"Direkte Dokumentenerfassung" (Drag+Drop, Feature 27.07.2026) —
Testabdeckung:** `DocumentClassifier::classify()`/`extractWkn()`/
`extractIsin()` sind in `tst_documentclassifier` abgedeckt (siehe
`tests/utils/`). `MainWindow::resolveShareGuidForDocument()` ist seit
27.07.2026 `public static` (korrigiert von einer ursprünglich privaten,
fälschlich als "direkt testbar" dokumentierten Fassung — eine private
Methode ist von außen schlicht nicht erreichbar) und braucht nur
`ShareRepository` gegen eine echte Test-DB, kein `pdftotext` und keinen
`MainWindow`-Instanz — Tests siehe oben.

**Ergänzung 21.08.2026 (Nessies Bugreport, siehe CHANGELOG.md [1.14.8]):**
Der eigentliche Übergabepunkt — `dlg.presenter()->onDocumentSelected(pdfPath)`
in `openCaptureDialog()` — schrieb den Pfad bislang in keinem der vier
Presenter (`PresenterBuyEdit`, `PresenterSaleEdit`, `PresenterDividendEdit`,
`PresenterShareAdd`) selbst in die View zurück, sodass das Dokument-Feld nach
einem Drag&Drop leer blieb, obwohl geparst wurde. Jetzt durch je einen
Regressionstest pro Dialog abgedeckt:
`test_presenterBuyEdit_onDocumentSelected_writesPathIntoView`
(`tst_buysform.cpp`),
`test_presenterDividendEdit_onDocumentSelected_writesPathIntoView`
(`tst_dividendform.cpp`, seit der Auslagerung am 22.08.2026),
`test_presenterSaleEdit_onDocumentSelected_writesPathIntoView` und
`test_presenterShareAdd_onDocumentSelected_writesPathIntoView` (beide in
`tst_mainwindow.cpp`) — jeder ruft `onDocumentSelected()` direkt am Presenter
auf (ohne `onBrowseDocument()`, exakt der Drag&Drop-Codepfad) und prüft
`view.documentPath()` gegen den übergebenen Pfad.

**Bewusst weiterhin ungetestet:**
- `MainWindow::handleDroppedDocument()` — jetzt `private slot` (analog
  `selectShareRow()`/`selectFirstShareRow()`, testbar per
  `QMetaObject::invokeMethod`), aber ein Test bräuchte einen echten
  `pdftotext`-Aufruf (kein Mock) — konsistent mit der bestehenden
  Projektkonvention, `pdftotext`-`QProcess`-Codepfade nicht direkt zu
  automatisieren.
- `MainWindow::eventFilter()` — würde einen echten Qt-Drag&Drop-Vorgang
  simulieren müssen (`QTest` bietet dafür keine einfache Unterstützung);
  die eigentliche Filter-Logik (Einzeldatei-, PDF-Only-Prüfung) ist bewusst
  simpel gehalten, um das Risiko unentdeckter Bugs dort gering zu halten.
- `MainWindow::openCaptureDialog()` — öffnet echte, modale `QDialog`s
  (`dlg.exec()`); wie der Rest der Codebase testet dieses Projekt keine
  echten `exec()`-Abläufe direkt (vgl. `onBrowseDocument()`-Methoden).

Anzufügender Test-Ausschnitt für `tst_mainwindow.cpp` (private slots-Sektion
der Testklasse; DB-Setup ggf. an das bereits vorhandene Muster in
`initTestCase()`/`init()` dieser Datei anpassen). Nutzt `QUuid::createUuid()`
direkt statt eines evtl. vorhandenen `newGuid()`-Helpers — falls die Datei
bereits einen solchen Helper hat, gerne dafür austauschen, rein kosmetisch:

```cpp
void test_resolveShareGuidForDocument_matchesByWkn()
{
    ShareRepository repo;
    const QString guid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    repo.insert(ShareObject(guid, "BASF11", "DE000BASF111", "BASF SE"));

    DocumentEntry entry;
    entry.regexList.insert("Wkn",
        ParserLib::RegExElement{ "WKN:\\s+([A-Z0-9]{6})", 0, false, {} });

    const QString text = "WKN: BASF11";
    QCOMPARE(MainWindow::resolveShareGuidForDocument(text, entry), guid);
}

void test_resolveShareGuidForDocument_matchesByIsin()
{
    ShareRepository repo;
    const QString guid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    repo.insert(ShareObject(guid, "BASF11", "DE000BASF111", "BASF SE"));

    // Bewusst nur eine Isin-Regel, keine Wkn-Regel — testet den
    // ISIN-only-Pfad (extractWkn() liefert dann "" zurück, kein Absturz).
    DocumentEntry entry;
    entry.regexList.insert("Isin",
        ParserLib::RegExElement{ "ISIN:\\s+([A-Z0-9]{12})", 0, false, {} });

    const QString text = "ISIN: DE000BASF111";
    QCOMPARE(MainWindow::resolveShareGuidForDocument(text, entry), guid);
}

void test_resolveShareGuidForDocument_wknTakesPrecedenceOverIsin()
{
    ShareRepository repo;
    const QString wknGuid  = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString isinGuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
    repo.insert(ShareObject(wknGuid,  "BASF11", "DE000BASF111", "BASF SE"));
    repo.insert(ShareObject(isinGuid, "SIE111", "DE0007236101", "Siemens AG"));

    DocumentEntry entry;
    entry.regexList.insert("Wkn",
        ParserLib::RegExElement{ "WKN:\\s+([A-Z0-9]{6})", 0, false, {} });
    entry.regexList.insert("Isin",
        ParserLib::RegExElement{ "ISIN:\\s+([A-Z0-9]{12})", 0, false, {} });

    // WKN gehört zu BASF, ISIN (absichtlich widersprüchlich) zu Siemens —
    // die WKN muss gewinnen, resolveShareGuidForDocument() darf die ISIN
    // in diesem Fall gar nicht erst nachschlagen.
    const QString text = "WKN: BASF11\nISIN: DE0007236101";
    QCOMPARE(MainWindow::resolveShareGuidForDocument(text, entry), wknGuid);
}

void test_resolveShareGuidForDocument_noMatch_returnsEmpty()
{
    DocumentEntry entry;
    entry.regexList.insert("Wkn",
        ParserLib::RegExElement{ "WKN:\\s+([A-Z0-9]{6})", 0, false, {} });

    const QString text = "WKN: UNKNWN"; // keine Aktie mit dieser WKN in der DB
    QVERIFY(MainWindow::resolveShareGuidForDocument(text, entry).isEmpty());
}

void test_resolveShareGuidForDocument_noWknIsinRuleInDocEntry_returnsEmpty()
{
    DocumentEntry entry; // regexList bewusst leer — simuliert einen
                         // Sale-/Dividend-DocumentEntry ohne Wkn/Isin-Regel
    QVERIFY(MainWindow::resolveShareGuidForDocument("beliebiger Text", entry).isEmpty());
}
```

Text der Start-Meldung (`MainWindow`, statische Helfer):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_updateTypeLabel_allFourValues` | Alle vier `ShareUpdateType`-Werte | Beschriftungen wortgleich zu den Radios in `ViewShareEdit` |
| `test_buildDailyValuesWarningMessage_emptyList_returnsEmpty` | Leere Liste | Leerer String — belegt den Frühausstieg, ohne Verstösse geht kein Dialog auf |
| `test_buildDailyValuesWarningMessage_containsNameWknAndType` | Eine Aktie | Name, WKN und Update-Typ stehen im Text |
| `test_buildDailyValuesWarningMessage_listsAllSharesInOrder` | Zwei Aktien | Beide genannt, Reihenfolge des Grids erhalten |
| `test_buildDailyValuesWarningMessage_explainsConsequenceAndUrgency` | Eine Aktie | Text nennt "Depotwert-Chart" und "dauerhaft verloren" |
| `test_buildSplitAuditWarningMessage_emptyList_returnsEmpty` | Leere Liste | Leerer String — belegt den Frühausstieg, ohne Widerspruch geht kein Dialog auf (Phase 4b, 20.08.2026) |
| `test_buildSplitAuditWarningMessage_containsNameWknAndSplitDescription` | Ein Widerspruch | Aktienname, WKN und Split-Beschreibung (`ShareSplitHint::describeSplit()`) stehen im Text |
| `test_buildSplitAuditWarningMessage_listsAllWarningsInOrder` | Zwei Widersprüche | Beide genannt, Reihenfolge der Eingabeliste erhalten |
| `test_buildSplitAuditWarningMessage_explainsNoAutomaticChange` | Ein Widerspruch | Text stellt klar, dass nichts automatisch geändert wird, und verweist auf den Split-Dialog |
| `test_buildSplitAuditWarningMessage_ratioFromPrices_namesMeasuredRatio` | Verhältnis-Befund aus dem Kurssprung | Das gemessene Verhältnis steht im Text (Punkt 4, 22.08.2026) |
| `test_buildSplitAuditWarningMessage_ratioFromHoldings_namesQuantitiesAndProposal` | Verhältnis-Befund aus der Verkaufshistorie | Beide Mengen, das Depot und der Korrekturvorschlag stehen im Text |
| `test_buildSplitAuditWarningMessage_groupsKindsSeparately` | Gemischte Befundarten | Beide Einleitungen im selben Text — es gibt bewusst nur einen Dialog |
| `test_buildSplitAuditWarningMessage_closingHintAppearsOnlyOnce` | Gemischte Befundarten | Der Schlusssatz gilt für beide Gruppen und steht genau einmal |
| `test_describeFactorAsRatio_normalAndReverseSplit` | Faktor als Verhältnis | "20:1" und "1:10", leer bei ungültigem Faktor |

@note Der letzte Test der ersten Gruppe wirkt zunächst wie eine Prüfung auf
Wortlaut, ist aber der eigentliche Zweck der Meldung: ohne die Folge
(Ausschluss aus dem Chart) und ohne die Dringlichkeit (rückwirkend nicht mehr
abrufbare Historie) wäre sie eine folgenlose Notiz, die der Nutzer wegklickt.
Fiele einer der beiden Teile bei einer späteren Textänderung heraus, bliebe
das sonst unbemerkt — eine Meldung erscheint ja weiterhin. Bei
`buildSplitAuditWarningMessage()` gilt dieselbe Überlegung für
`test_buildSplitAuditWarningMessage_explainsNoAutomaticChange`: die
Zusicherung "automatisch geändert wird hier nichts" ist der Kern von Phase
4b (siehe ARCHITECTURE.md, "Automatische Nachprüfung nach
Tageswert-Abruf") — ohne sie könnte der Nutzer die Meldung für eine bereits
erfolgte Korrektur halten.

@note Zwei Anpassungen an den Stubs waren dafür nötig (06.08.2026).
`StubViewShareEdit::updateType()` lieferte fest `ShareUpdateType::None` und
`StubModelShareEdit::currentVolume()` fest `10,0` — seit
`PresenterShareEdit::validateInput()` beides gegeneinander prüft, ist diese
Kombination unzulässig, und `test_presenterShareEdit_onSave_success_closesView`
wäre am Validierungsfehler gescheitert statt am eigentlichen Prüfgegenstand.
Beide Werte sind jetzt je Test setzbar, die Vorgabe des Update-Typs ist
`Both`. Zusätzlich zeichnet `StubModelShareEdit::saveShare()` über
`saveShareCalled` auf, ob es überhaupt erreicht wurde — nur so lässt sich
belegen, dass die Validierung wirklich vorher abbricht und nicht bloss
nachträglich eine Meldung anzeigt.

ViewShareEdit: Tests wurden in `tst_shareeditform` ausgelagert — siehe Abschnitt unten.

---

#### tst_shareaddform — ShareAddForm (ausgelagert 26.08.2026)

Executable: `tst_shareaddform`
Klassen unter Test: `ModelShareAdd`, `PresenterShareAdd`, `ViewShareAdd`

Aus `tst_mainwindow.cpp` ausgelagert, damit jede Form ihre eigene Executable
hat — gleiche Begruendung wie seinerzeit bei `tst_buysform`. Die 32 Tests sind
unveraendert uebernommen (seit 11.12.2026 34, zwei zur Quellen-Auswahl); `MainWindow` braucht keiner von ihnen.

@note `test_shareAddDialog_canBeConstructed` ist bewusst in `tst_mainwindow`
geblieben: der Test oeffnet den Dialog AUS dem MainWindow heraus und prueft
damit dessen Verdrahtung, nicht den Dialog.

@note Die Helfer `openMemoryDb()`/`loadSandboxedSettings()` sind dupliziert
statt geteilt — siehe "Auslagerung der Form-Tests" weiter unten. Die Tests
uebergeben eine echte `DocumentsConfig` an den Dialog, deshalb kopiert
`tests/forms/CMakeLists.txt` `Documents.xml` per POST_BUILD neben die
Executable.

ModelShareAdd:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_modelShareAdd_saveShareWithBuy_success` | Share + Buy + Brokerage in Transaktion | Share per WKN findbar, Buy-Count = 1 |
| `test_modelShareAdd_saveShareWithBuy_rollsBackOnDuplicateWkn` | Doppelte WKN → Rollback | Nur 1 Share in DB |
| `test_modelShareAdd_wknExists_true` | Vorhandene / nicht vorhandene WKN | `wknExists()` = true / false |
| `test_modelShareAdd_isinExists_true` | Vorhandene / nicht vorhandene ISIN | `isinExists()` = true / false |

PresenterShareAdd (via StubView + StubModel):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenterShareAdd_onSave_success_closesView` | Gültige Eingaben → View wird geschlossen | `view.closed` = true |
| `test_presenterShareAdd_onSave_emptyWkn_showsError` | Leere WKN → Fehler | `view.lastError` nicht leer |
| `test_presenterShareAdd_onSave_emptyName_showsError` | Leerer Name → Fehler | `view.lastError` nicht leer |
| `test_presenterShareAdd_onSave_zeroVolume_showsError` | Anteile = 0 → Fehler | `view.lastError` nicht leer |
| `test_presenterShareAdd_onSave_zeroPrice_showsError` | Kurs = 0 → Fehler | `view.lastError` nicht leer |
| `test_presenterShareAdd_onSave_duplicateWkn_showsError` | Doppelte WKN → Fehler | `view.lastError` nicht leer |
| `test_presenterShareAdd_onSave_duplicateIsin_showsError` | Doppelte ISIN → Fehler | `view.lastError` nicht leer |
| `test_presenterShareAdd_onSave_modelError_showsError` | DB-Fehler → Fehler | `view.lastError` nicht leer |
| `test_presenterShareAdd_onSave_invalidDateTime_showsError` | Ungültiges Datum → Fehler | `view.lastError` nicht leer |
| `test_presenterShareAdd_onDocumentSelected_writesPathIntoView` | Regression 21.08.2026 (Nessies Bugreport): Drag&Drop ruft `onDocumentSelected()` direkt auf, ohne über `onBrowseDocument()` zu laufen | `view.documentPath()` = übergebener Pfad |

ViewShareAdd:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewShareAdd_initialValues` | Alle Felder starten leer / 0 | WKN/ISIN/Name leer, numerische Felder = "0,0000" / "0,00" |
| `test_viewShareAdd_setFieldOk_updatesLineEdit` | `setFieldOk("wkn", ...)` schreibt in QLineEdit | `wkn()` = gesetzter Wert |
| `test_viewShareAdd_setFieldOk_updatesSpinBox_volume` | `setFieldOk("volume", ...)` → SpinBox | `volume()` = gesetzter Wert |
| `test_viewShareAdd_setFieldOk_handlesGermanDecimal` | "245,60" → 245.60 (Komma→Punkt) | `price()` = 245.60 |
| `test_viewShareAdd_setFieldError_doesNotCrash` | Fehler-Icon auf gültigem + unbekanntem Feld | Kein Absturz |
| `test_viewShareAdd_shareType_defaultIsShare` | Standard-Aktientyp ist "Share" | `shareType()` = Share |
| `test_viewShareAdd_parsingType_defaultIsRegex` | Standard-Parsingtyp ist Regex | `parsingType()` = Regex |
| `test_viewShareAdd_buyDateTime_isValid` | Kaufdatum nach Konstruktion gültig | `buyDateTime()` nicht null/leer |
| `test_viewShareAdd_recalc_kurswert` | Kurswert = Anteile × Kurs via textChanged | `volume()` × `price()` = Kurswert |
| `test_viewShareAdd_recalc_gesGebuehren` | Ges. Gebühren = Provision + Courtage + Handelsplatz | Summe korrekt |
| `test_viewShareAdd_recalc_endbetrag` | Endbetrag = Kurswert + Ges. Gebühren − Rabatt | Korrekte Endformel |
| `test_viewShareAdd_keyState_regexNotNeeded` (**12.12.2026**, ersetzt die beiden API-Key-Feld-Tests) | Regex (Vorgabe) | Schlüssel-Stand "nicht nötig" |
| `test_viewShareAdd_dailyParsing_eodhdSelectable_keyStateFromSettings` (**11.12.2026**, angepasst 12.12.2026) | Tageswerte-Liste auf "ApiEodhd" (über `findData()`), Schlüssel gesetzt | `dailyValuesParsingType()` = `ApiEodhd`, Schlüssel-Stand "hinterlegt" |
| `test_viewShareAdd_dailyParsing_eodhdWithoutKey_reportsMissing` (**12.12.2026**) | EODHD ohne Schlüssel | Schlüssel-Stand beginnt mit "fehlt" |
| `test_viewShareAdd_marketParsing_offersNoEodhd_mapsByValue` (**11.12.2026**, angepasst 12.12.2026) | Kurs-Liste ohne "ApiEodhd"; Auswahl Yahoo, dann Regex | Typ über den hinterlegten Wert; Schlüssel-Stand "hinterlegt" bzw. "nicht nötig" |
| `test_viewShareAdd_regex_usesOwnUrlWithoutSymbolField` (**12.12.2026**) | Regex | eigene URL, Kürzel-Feld und Häkchen ausgeblendet, URL editierbar |
| `test_viewShareAdd_eodhd_templateModeShowsPreview` (**12.12.2026**, angepasst 13.12.2026) | EODHD gewählt, Kürzel `EUNL.XETRA` | Vorlagen-Modus, vorher unvollständig; URL-Feld nur lesend mit `…/EUNL.XETRA?fmt=json&from=<heute − 1 Jahr>&api_token=***` |
| `test_viewShareAdd_ownUrlCheck_keepsTypedUrl` (**12.12.2026**) | eigene URL getippt, EODHD + Kürzel, dann "eigene URL" angehakt | getippte URL wieder im Feld, Kürzel leer |
| `test_viewShareAdd_eodhdFund_prefillsIsinEufund` (**12.12.2026**) | Art "Fond", ISIN gesetzt, Quelle EODHD | Kürzel `<ISIN>.EUFUND` |
| `test_viewShareAdd_sameSource_adoptsSymbol` (**12.12.2026**) | Kurs und Tageswerte Yahoo, Kurs-Kürzel eingetragen | Tageswerte-Kürzel übernommen |
| `test_viewShareAdd_templateModeWithoutSymbol_isMissing` (**12.12.2026**) | EODHD ohne Kürzel | "Tages-Werte-Webseite" fehlt |
| `test_presenterShareAdd_onSave_templateMode_savesSymbol` (**12.12.2026**) | Stub: Tageswerte EODHD im Vorlagen-Modus | Aktie mit Kürzel gespeichert, eigene URL bleibt |
| `test_presenterShareAdd_onSave_templateMode_invalidSymbol_showsError` (**12.12.2026**) | Kurs-Kürzel mit Leerzeichen | Meldung "Kurs: … Leerzeichen", kein Speichern |
| `test_presenterShareAdd_onSave_ownUrlEmpty_showsError` (**12.12.2026**) | eigene Tageswerte-URL leer | bisheriger Wortlaut "Bitte die Tages-Werte-Webseite eingeben." |
| `test_viewShareAdd_hasMissingRequiredFields_initiallyTrue` | Direkt nach Konstruktion fehlen Pflichtfelder | `hasMissingRequiredFields()` = true |
| `test_viewShareAdd_hasMissingRequiredFields_falseAfterAllOk` | Nach Setzen aller Pflichtfelder | `hasMissingRequiredFields()` = false |
| `test_viewShareAdd_onParseFinished_setsInfoOnUntouched` | Parse-Ergebnis befüllt unberührte Felder | Felder enthalten geparste Werte |
| `test_viewShareAdd_markMissingFieldsAsFailed_doesNotCrash` | `markMissingFieldsAsFailed()` auf leerem Form | Kein Absturz |
| `test_viewShareAdd_documentPreviewPanel_nonExistentFile_doesNotCrash` | `DocumentPreviewPanel::showDocument()` mit ungültigem Pfad, via `findChild()` | Kein Absturz |
| `test_viewShareAdd_docTypeIcon_existsAndInitiallyEmpty` | Neues Fallback-Icon `m_docTypeIcon`, via `findChild<QLabel*>("docTypeIcon")` | Widget existiert, `pixmap()` vor Dokumentauswahl null |

@note Anders als bei `ViewBuyEdit`/`ViewSaleEdit`/`ViewDividendEdit`/
`ViewBrokerageEdit` ist `openPdfPreview()` bei `ViewShareAdd` kein Teil von
`IViewShareAdd` (nie vom Presenter aufgerufen, siehe ARCHITECTURE.md,
"ViewShareAdd auf DocumentPreviewPanel umgestellt") und existiert seit der
Migration auf `DocumentPreviewPanel` (19.07.2026) gar nicht mehr auf
`ViewShareAdd` selbst. Der Test greift daher über
`dlg.findChild<DocumentPreviewPanel*>()` auf das eingebettete Panel zu und
ruft dessen öffentliches `showDocument()` direkt auf — testet denselben Pfad
wie `test_viewBrokerageEdit_openPdfPreview_nonExistentFile_doesNotCrash`,
ohne den privaten `onBrowseDocument()`-Slot (echter `QFileDialog`) anfassen
zu müssen.

@note **Dokument-Typ-Icon-Fallback ergänzt (20.07.2026):** Analog zu
`ViewBuyEdit`/`ViewSaleEdit`/`ViewDividendEdit`/`ViewBrokerageEdit` zeigt
`ViewShareAdd` jetzt ebenfalls ein Icon je Dateiendung neben dem
Dokumentpfad (`m_docTypeIcon`, siehe ARCHITECTURE.md, "Erledigt / Archiv")
— eine rein defensive Anzeige, aktuell ohne aktiven Auswahlweg, da
alle fünf Dialoge auf PDF-only reduziert sind. Die Icon-Auswahl selbst
sitzt in `onBrowseDocument()` und wird daher wie der übrige Inhalt dieser
Methode nicht direkt getestet (kein automatisiertes Auslösen des echten
`QFileDialog`, gleiche Einschränkung wie bei den anderen vier Dialogen,
siehe ARCHITECTURE.md, "Durchsetzung 'nur Dokumente aus dem Root
auswählbar'"). `test_viewShareAdd_docTypeIcon_existsAndInitiallyEmpty`
deckt daher nur ab, dass das Widget existiert (`findChild<QLabel*>
("docTypeIcon")`) und vor einer Dokumentauswahl korrekt leer ist —
konsistent mit der bewusst unveränderten Testlücke bei
`DocumentPreviewPanel` selbst.

Feldschlüssel-Tabellen (ergänzt 28.08.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_shareAdd_everyKnownXmlNameHasAViewField` | Jeder Name aus `knownXmlNames()` hat einen Feldschlüssel | `xmlNameToViewField()` liefert nie leer |
| `test_shareAdd_everyViewFieldIsRegisteredInTheDialog` | Jeder Feldschlüssel ist im echten Dialog registriert | `setFieldOk(key, "")` = true |
| `test_shareAdd_requiredXmlNamesAreSubsetOfKnown` | Jeder Pflichtname wird auch gesucht | `knownXmlNames().contains(name)` |
| `test_shareAdd_setFieldOk_unknownFieldKey_isRejected` | Tippfehler-Schlüssel wird abgewiesen | `setFieldOk()` = false + `qWarning` |
| `test_shareAdd_setFieldError_unknownFieldKey_warns` | Dasselbe für die `void`-Schwester | `qWarning` kommt |

@note Diese fünf laufen gegen einen ECHTEN `ViewShareAdd`, nicht gegen
`StubViewShareAdd`. Nur der echte Dialog füllt `m_inputWidgets` und
`m_statusLabels`, und genau deren Inhalt ist die Frage. Der Stub würde jeden
Schlüssel entgegennehmen und damit nichts beweisen.

@note Der leere Rohwert in `setFieldOk(key, "")` ist kein Kunstgriff: er ist
die in `IViewShareAdd.h` dokumentierte Aufrufart der Live-Validierung, die nur
das Symbol setzt und den Feldinhalt nicht anfasst. Dadurch gelingt der Aufruf
für jeden registrierten Schlüssel unabhängig vom Zieltyp — ein Datumsfeld
verwirft einen leeren Wert nicht, eine leere Depotnummer wird gar nicht erst
gesucht. Ein `fieldKeys()`-Abfrager an der View wird damit nicht gebraucht.

@note Die beiden `qWarning`-Tests nutzen `QTest::ignoreMessage()`. Das prüft
zugleich, DASS die Warnung kommt, und hält sie aus dem Protokoll heraus —
sonst stünde in jedem Lauf eine Warnung, die keine ist. Ändert sich der
Wortlaut der Meldung, schlagen diese beiden Tests fehl; das ist gewollt.

ISIN mit Prüfziffer und Ticker-Auswahl EODHD (v1.38.0, siehe ARCHITECTURE.md,
"Ticker-Liste je ISIN (EODHD)"). Seitdem kompiliert das Ziel auch
ShareTickerRepository, TickerCatalog, TickerListUpdater und den
FakeNetworkAccessManager und linkt Qt6::Network.

| Test | Prüft |
| ---- | ----- |
| `test_presenterShareAdd_onSave_isinWrongCheckDigit_blocksSave` | falsche Prüfziffer: Meldung nennt sie, nichts gespeichert |
| `test_presenterShareAdd_onSave_isinBadFormat_blocksSave` | falsches Format: kein Speichern |
| `test_presenterShareAdd_onSave_isinSavedNormalized` | " de0008404005 " wird als DE0008404005 gespeichert |
| `test_viewShareAdd_isinEditingFinished_marksCheckDigit` | Feldsymbol beim Verlassen: Tooltip mit erwarteter Prüfziffer bzw. "ISIN gültig" |
| `test_viewShareAdd_eodhd_templateModeShowsPreview` (angepasst) | Vorschau wie bisher; ein getipptes Kürzel ohne Liste gilt nicht mehr als vollständig |
| `test_tickerMode_replacesSymbolField` | EODHD-Tageswerte: Auswahl statt Kürzel-Feld, Zeile "Ticker-Liste" sichtbar; nicht bei Kurs oder eigener URL |
| `test_tickerMode_validIsinNeverSearched_offersSearchOnlyWithKey` | "Ticker suchen" erst mit Schlüssel, Hinweis "Noch keine Ticker-Liste", Auswahl gesperrt |
| `test_tickerSearch_fillsListAndPreselectsXetraEur` | Suche über das Fake-Netz: drei Einträge (XETRA, F, LSE), XETRA vorgewählt, Liste gespeichert; USD-Ticker gewählt: Warnung |
| `test_tickerTestFetch_reportsValues_andNotFoundMarksIsin` | Testabruf: "2 Tageswerte, letzter 08.12.2026 (127,59)"; bei "Ticker Not Found." ISIN vorgemerkt, Kürzel unverändert |

Seit v1.39.0 prüft `test_tickerSearch_fillsListAndPreselectsXetraEur` auch den
Tooltip je Eintrag (Börse, Währung und Art, letzter Schlusskurs); das Ziel
kompiliert dafür ExchangeCatalog.cpp mit.

---

#### tst_buysform — BuysForm

Executable: `tst_buysform`
Klassen unter Test: `ModelBuyEdit`, `PresenterBuyEdit`, `ViewBuyEdit`

@note Zur Auslagerung: `tst_buysform` wurde aus `tst_mainwindow` herausgelöst,
nachdem die Testzahl der BuysForm groß genug geworden war, um eine eigene
Executable zu rechtfertigen. Die Produktionsklassen
`ModelBuyEdit`/`PresenterBuyEdit`/`ViewBuyEdit` bleiben weiterhin auch Teil der
`tst_mainwindow`-Quellen, da `ViewShareEdit` zur Compile-/Link-Zeit von
`ViewBuyEdit` abhängt (Pencil-Button "Käufe" öffnet `ViewBuyEdit` direkt) —
dort existieren dafür aber keine eigenen Tests mehr.

@note Stub-Pattern: `StubViewBuyEdit` und `StubModelBuyEdit` implementieren die
jeweiligen Interfaces ohne echte UI oder Datenbank — identisches Muster wie in
`tst_mainwindow`.

ModelBuyEdit:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_modelBuyEdit_documentExists_notFound_returnsFalse` | Pfad nicht in DB | `documentExists()` = false |
| `test_modelBuyEdit_documentExists_emptyPath_returnsFalse` | Leerer Pfad | `documentExists()` = false (Early Return) |
| `test_modelBuyEdit_addBuy_success` | Buy + Brokerage in Transaktion gespeichert | `loadBuys()` gibt 1 Eintrag zurück, `loadBrokerage()` gültig |
| `test_modelBuyEdit_addBuy_rollsBackOnError` | Fehler bei Brokerage-Insert → Rollback | Kein Buy in DB |
| `test_modelBuyEdit_updateBuy_success` | Buy + Brokerage aktualisiert | Aktualisierte Werte in DB |
| `test_modelBuyEdit_updateBuy_createsBrokerageIfMissing` (erweitert 20.07.2026) | Kein Brokerage vorhanden → wird erstellt | `loadBrokerage()` danach gültig; zusätzlich ist `buys.brokerage_guid` gesetzt (bis v1.42.2 geprüft über die inzwischen entfallene SQL-Summe) — Regression für den Brokerage-Vorwärts-Link-Bugfix (s.u.) |
| `test_modelBuyEdit_removeBuy_deletesBrokerageFirst` | Delete in richtiger Reihenfolge (FK) | Buy + Brokerage entfernt |
| `test_modelBuyEdit_removeBuy_rollsBackOnError` | `removeBuy` auf nicht-existenter GUID → kein Absturz (SQLite DELETE gibt bei 0 Treffern kein Fehler zurück) | Kein Absturz |
| `test_modelBuyEdit_orderNumberExists_true` | Vorhandene Ordernummer erkannt | `orderNumberExists()` = true |
| `test_modelBuyEdit_orderNumberExists_excludeGuid` | Eigene Ordernummer wird ausgeschlossen | `orderNumberExists()` = false beim Edit |
| `test_modelBuyEdit_loadBuys_orderedByDate` | Käufe nach Datum aufsteigend | Datums-Reihenfolge korrekt |
| `test_modelBuyEdit_loadBrokerage_notFound_returnsInvalid` | Kein Brokerage → ungültiges Objekt | `isValid()` = false |

`BuyRepository::updateBrokerageGuid()` selbst hat zusätzlich einen isolierten
Repository-Unit-Test, `test_updateBrokerageGuid` in
`tests/repositories/tst_buyrepository.cpp` (ergänzt 20.07.2026): der Verweis
ist vorher leer und danach gespeichert. Seit v1.42.3 (30.12.2026) liest ihn
keine Rechnung mehr, die Zuordnung prüft `tst_brokerageassignment`.

---

PresenterBuyEdit (via StubView + StubModel):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenterBuyEdit_construction_loadsOverview` | Konstruktor lädt Käufe und befüllt Übersicht | `view.populateOverviewCalled` = true |
| `test_presenterBuyEdit_construction_clearsForm` | Formular nach Konstruktion leer | `view.clearFormCalled` = true |
| `test_presenterBuyEdit_construction_setsButtonStates_noSelection` | Initialer Button-Zustand: keine Selektion | `canRemove=false`, `isLastBuy=false` |
| `test_presenterBuyEdit_onRowSelected_singleBuy_isLastBuy` | Einzelner Kauf ist immer der jüngste | `isLastBuy=true` |
| `test_presenterBuyEdit_onRowSelected_olderBuy_isNotLastBuy` | Älterer Kauf → `isLastBuy=false` | `canRemove=false` (da `isLastBuy=false`) |
| `test_presenterBuyEdit_onRowSelected_newerBuy_isLastBuy` | Jüngster Kauf → `isLastBuy=true` | `canRemove=true` wenn `volumeSold=0` |
| `test_presenterBuyEdit_onRowSelected_latestBuyWithSoldShares_canRemoveFalse` | Jüngster Kauf mit verkauften Anteilen | `canRemove=false` |
| `test_presenterBuyEdit_onRowSelected_latestBuyNoSoldShares_canRemoveTrue` | Jüngster Kauf ohne verkaufte Anteile | `canRemove=true` |
| `test_presenterBuyEdit_onRowSelected_emptyGuid_resetsForm` | Leere GUID → Reset | `view.clearFormCalled` = true |
| `test_presenterBuyEdit_onReset_setsButtonStates_noSelection` | Reset → Button-Zustand zurückgesetzt | `canRemove=false`, `isLastBuy=false` |
| `test_presenterBuyEdit_onReset_jumpsToOverviewTab` | Reset → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterBuyEdit_onSave_newBuy_callsAddBuy` | Neuer Kauf → `addBuy()` | `model.addBuyCalled` = true |
| `test_presenterBuyEdit_onSave_newBuy_emitsDataChanged` | Neuer Kauf → Signal | `dataChanged` emittiert |
| `test_presenterBuyEdit_onSave_newBuy_jumpsToOverviewTab` | Neuer Kauf → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterBuyEdit_onSave_latestBuy_callsUpdateBuy` | Jüngster Kauf edit → `updateBuy()` | `model.updateBuyCalled` = true |
| `test_presenterBuyEdit_onSave_latestBuy_jumpsToOverviewTab` | Jüngster Kauf edit → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterBuyEdit_onSave_nonLatestBuy_callsUpdateBuyDocOnly` | Älterer Kauf → `updateBuy()` (nur Dokument) | `model.updateBuyCalled` = true, kein `addBuy` |
| `test_presenterBuyEdit_onSave_nonLatestBuy_emitsDataChanged` | Älterer Kauf gespeichert → Signal | `dataChanged` emittiert |
| `test_presenterBuyEdit_onSave_nonLatestBuy_jumpsToOverviewTab` | Älterer Kauf gespeichert → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterBuyEdit_onSave_nonLatestBuy_resetsButtonLabel` | Älterer Kauf gespeichert → Button zurückgesetzt | `canRemove=false`, `isEdit=false` |
| `test_presenterBuyEdit_onSave_missingFields_showsError` | Pflichtfelder fehlen → Fehler | `view.lastError` nicht leer, kein `addBuy` |
| `test_presenterBuyEdit_onSave_documentDuplicate_showsError` | Dokument bereits vergeben → Fehler | `view.lastError` nicht leer, kein `addBuy` |
| `test_presenterBuyEdit_onRemove_latestBuyNoSoldShares_callsModel` | Löschen erlaubt → `removeBuy()` | `model.removeBuyCalled` = true |
| `test_presenterBuyEdit_onRemove_latestBuyNoSoldShares_emitsDataChanged` | Löschen → Signal | `dataChanged` emittiert |
| `test_presenterBuyEdit_onRemove_olderBuy_showsError` | Nicht-letzter Kauf → Fehler | `model.removeBuyCalled` = false |
| `test_presenterBuyEdit_onRemove_latestBuyWithSoldShares_showsError` | Verkaufte Anteile → Fehler | `model.removeBuyCalled` = false |
| `test_presenterBuyEdit_onRemove_noSelection_doesNothing` | Kein Buy ausgewählt → kein Aufruf | `model.removeBuyCalled` = false |
| `test_presenterBuyEdit_onOrderNumberEdited_empty_setsError` | Leere Ordernummer → Fehler-Icon | `setFieldError("orderNumber")` aufgerufen |
| `test_presenterBuyEdit_onOrderNumberEdited_valid_setsOk` | Gültige Ordernummer → Ok-Icon | `setFieldOk("orderNumber")` aufgerufen |
| `test_presenterBuyEdit_onOrderNumberEdited_duplicate_setsError` | Doppelte Ordernummer → Fehler-Icon | `setFieldError("orderNumber")` aufgerufen |
| `test_presenterBuyEdit_onDocumentPathEdited_duplicate_setsError` | Duplikat-Dokument → Fehler-Icon | `setFieldError("document")` aufgerufen |
| `test_presenterBuyEdit_onDocumentPathEdited_unique_setsOk` | Eindeutiges Dokument → Ok-Icon | `setFieldOk("document")` aufgerufen |
| `test_presenterBuyEdit_onDocumentSelected_newMode_doesNotEarlyReturn` | Neu-Modus → Vorschau wird geöffnet | `openPdfPreview()` aufgerufen |
| `test_presenterBuyEdit_onDocumentSelected_nonLatestBuy_earlyReturn` | Nicht-letzter Kauf → kein Parse | `setUiBusy(true)` nicht aufgerufen (pdftotext wird nicht gestartet) |
| `test_presenterBuyEdit_onDocumentSelected_writesPathIntoView` | Regression 21.08.2026 (Nessies Bugreport): Drag&Drop ruft `onDocumentSelected()` direkt auf, ohne über `onBrowseDocument()` zu laufen | `view.documentPath()` = übergebener Pfad |

---

ViewBuyEdit:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewBuyEdit_canBeConstructed` | Dialog öffnet ohne Absturz | Fenstertitel enthält "Käufe" |
| `test_viewBuyEdit_initialValues` | Alle Felder starten mit Standardwerten | volume/price = "0,0000", provision/etc. = "0,00" |
| `test_viewBuyEdit_depotNumberCombo_populatedFromConfig` | ComboBox aus Documents.xml befüllt | `count()` > 1 (Placeholder + Einträge) |
| `test_viewBuyEdit_depotNumberCombo_itemDataIsIdentifier` | `itemData` enthält rohen Identifier | `itemData(1)` nicht leer |
| `test_viewBuyEdit_setFieldOk_date_parsesDotFormat` | `setFieldOk("date", "4.2.2026")` → QDateEdit | `date()` = 04.02.2026 |
| `test_viewBuyEdit_setFieldOk_date_parsesISOFormat` | `setFieldOk("date", "2026-02-04")` → QDateEdit | `date()` gültig |
| `test_viewBuyEdit_setFieldOk_time_parsesHMS` | `setFieldOk("time", "19:51:45")` → QTimeEdit | `time()` = 19:51:45 |
| `test_viewBuyEdit_setFieldOk_depotNumber_matchesByItemData` | `setFieldOk("depotNumber", identifier)` wählt korrekten Eintrag | `currentIndex()` > 0 |
| `test_viewBuyEdit_setFieldOk_volume_handlesGermanDecimal` | "15,00" → 15.0 | `volume()` = 15.0 |
| `test_viewBuyEdit_setFieldOk_doesNotOverwriteWithEmptyValue` | `setFieldOk("orderNumber", "")` → Widget-Text unverändert | Bestehender Wert bleibt erhalten |
| `test_viewBuyEdit_setFieldOk_writesValueWhenNonEmpty` | `setFieldOk("orderNumber", "ORD-456")` → Widget aktualisiert | `text()` = "ORD-456" |
| `test_viewBuyEdit_setFieldError_doesNotCrash` | Fehler-Icon auf gültigem + unbekanntem Feld | Kein Absturz |
| `test_viewBuyEdit_setFieldOk_unparsableDate_marksFieldAsError` | Unbrauchbares Datum wird sichtbar statt still verworfen | `setFieldOk()` = false, ein Symbol mehr mit Tooltip „Nicht verwertbar:" |
| `test_viewBuyEdit_setFieldError_tooltipNamesRejectedRawValue` | Der verworfene Rohwert steht im Tooltip (27.08.2026) | Tooltip enthält „Schlusstag 04/02" |
| `test_viewBuyEdit_hasMissingRequiredFields_initiallyTrue` | Direkt nach Konstruktion fehlen Pflichtfelder | Liste enthält date, depotNumber, orderNumber, volume, price |
| `test_viewBuyEdit_hasMissingRequiredFields_depotNumber_checkedByItemData` | Placeholder hat kein itemData → fehlend | `hasMissingRequiredFields()` = true |
| `test_viewBuyEdit_hasMissingRequiredFields_falseAfterAllSet` | Nach Setzen aller Pflichtfelder | `hasMissingRequiredFields()` = false |
| `test_viewBuyEdit_markMissingFieldsAsFailed_doesNotCrash` | Auf leerem Formular | Kein Absturz |
| `test_viewBuyEdit_clearForm_resetsAllFields` | clearForm() → Standardwerte | Alle Felder auf 0/leer/heute |
| `test_viewBuyEdit_clearForm_resetsStatusIcons` | clearForm() → Icons geleert | `m_fieldStates` leer |
| `test_viewBuyEdit_clearForm_resetsParseStatusBar` | clearForm() → Statuszeile transparent | `m_parseProgress` value = 0 |
| `test_viewBuyEdit_clearForm_restoresEditableFields` | Nach `setButtonStates(true,false,true)` + clearForm() | Felder wieder enabled |
| `test_viewBuyEdit_setParseProgress_showsValues` | `setParseProgress(50, "...")` | Progress = 50, Text gesetzt |
| `test_viewBuyEdit_setButtonStates_noSelection_addLabelHinzufuegen` | `setButtonStates(false,false,false)` | Button-Text = "Hinzufügen" |
| `test_viewBuyEdit_setButtonStates_canRemoveTrue_saveLabelSpeichern` | `setButtonStates(true,true,true)` | Button-Text = "Speichern" |
| `test_viewBuyEdit_setButtonStates_nonLatestBuy_saveLabelSpeichern` | `setButtonStates(false,false,true)` | Button-Text = "Speichern" (kein canRemove nötig) |
| `test_viewBuyEdit_setButtonStates_canRemoveFalse_removeDisabled` | `canRemove=false` | Entfernen-Button deaktiviert |
| `test_viewBuyEdit_setButtonStates_canRemoveTrue_removeEnabled` | `canRemove=true` | Entfernen-Button aktiv |
| `test_viewBuyEdit_setButtonStates_notLastBuy_fieldsDisabled` | `isLastBuy=false, isEdit=true` | Ordernummer-Feld deaktiviert |
| `test_viewBuyEdit_setButtonStates_isLastBuy_fieldsEnabled` | `isLastBuy=true` | Ordernummer-Feld aktiv |

---

ViewBuyEdit — populateOverview:

@note Migration auf OverviewTabWidget (16.07.2026, siehe ARCHITECTURE.md):
alle Tests in diesem Abschnitt und in "ViewBuyEdit — Tab-Klick-Logik" wurden
von `findChild<QTabWidget*>()` auf `findChild<OverviewTabWidget*>()`
umgestellt — reiner Typ-Austausch, da `count()/widget()/tabText()/
currentIndex()/setCurrentIndex()` bewusst identisch zur bisherigen
`QTabWidget`-API benannt sind.

Die Kauf-Uebersicht verwendet ein Frozen-Footer-Layout: pro Tab ein Container mit
scrollbarem `dataTable` und fixiertem `footerTable` (Gesamt-Zeile). Die Spaltenbreiten
beider Tables werden ueber `QHeaderView::sectionResized` synchron gehalten.
Alle Zellwerte sind zentriert. Icons in der Dokument-Spalte werden per `setCellWidget`
mit einem zentrierten `QLabel` gesetzt — `QTableWidgetItem::setIcon` ignoriert AlignCenter.
Die Data-Table wird per `container->property("dataTable")` abgerufen (zuverlässiger als
`findChild`, da jeder Container zwei QTableWidgets enthält).
Tab-Reihenfolge: Übersicht-Tab (Index 0), dann Jahres-Tabs **absteigend nach Jahr** (neuestes zuerst).

| Test | Beschreibung | Prueft |
|------|--------------|--------|
| `test_viewBuyEdit_populateOverview_emptyBuys_overviewWithHint` (**19.11.2026**, vorher `_emptyBuys_noTabs`) | Leere Liste → Übersicht mit Hinweis | `tabs->count()` = 1, Titel "Übersicht (…)", eine Zeile "Keine Käufe vorhanden." |
| `test_viewBuyEdit_populateOverview_singleYear_twoTabs` | 1 Kauf in 2024 — 2 Tabs | Tab 0 = "Uebersicht", Tab 1 enthaelt "2024" |
| `test_viewBuyEdit_populateOverview_twoYears_threeTabs` | Kaeufe in 2023 + 2024 — 3 Tabs | 3 Tabs vorhanden |
| `test_viewBuyEdit_populateOverview_jahresTabsDescendingByYear` | Neuestes Jahr zuerst | Tab 1 = 2024, Tab 2 = 2022 |
| `test_viewBuyEdit_populateOverview_uebersichtTabHasTable` | Uebersicht-Tab enthaelt QTableWidget | `findChild<QTableWidget*>()` nicht null, 3 Spalten, 1 Zeile |
| `test_viewBuyEdit_populateOverview_jahresTabHasSixColumns` | Jahres-Tab hat 6 Spalten | `columnCount()` = 6 (Datum, Anteile, Kurswert, Gebuehren, Einzahlung, Dokument) |
| `test_viewBuyEdit_populateOverview_jahresTabRowCount` | Zeilenanzahl = Anzahl Kaeufe (Gesamt nicht in Tabelle) | 3 Kaeufe — `rowCount()` = 3 |
| `test_viewBuyEdit_populateOverview_guidStoredInDateColumn` | GUID in Spalte 0 (Datum), `Qt::UserRole` | `item(0,0)->data(UserRole)` = buy.guid() |
| `test_viewBuyEdit_populateOverview_kurswertIsPrice` | Kurswert-Spalte zeigt Kurs je Aktie, nicht Gesamtwert | `item(0,2)->text()` enthaelt `b.price()`, nicht `b.buyValue()` |
| `test_viewBuyEdit_populateOverview_footerKurswertIsDash` | Gesamt-Zeile Kurswert = "-" | Footer `item(0,2)->text()` = "-" |
| `test_viewBuyEdit_populateOverview_docIconWhenPathSet` | Dokument-Pfad gesetzt — `QLabel` als CellWidget in Spalte 5 | `tbl->cellWidget(0,5)` nicht null |
| `test_viewBuyEdit_populateOverview_docPdfIcon` | Endung ".pdf" — DocPdfImage16-Icon | `cellWidget` hat Pixmap gesetzt |
| `test_viewBuyEdit_populateOverview_docDashWhenNoPath` | Kein Dokument — "-" in Spalte 5 als Item-Text | `item(0,5)->text()` = "-", kein CellWidget |
| `test_viewBuyEdit_populateOverview_tabTitleContainsTotal` | Tab-Titel enthaelt Gesamtbetrag | Titel enthaelt "Euro-Zeichen" |
| `test_viewBuyEdit_populateOverview_repopulateReplacesOldTabs` | Zweiter Aufruf ersetzt alle Tabs | Alte Tabs verschwunden, neue korrekt |

---

ViewBuyEdit — Tab-Klick-Logik:
Klick-Verhalten der Kauf-Uebersicht: Uebersicht-Tab springt bei Zeilenklick zum
Jahres-Tab. Jahres-Tab delegiert an den Presenter. Tab-Wechsel zum Jahres-Tab
selektiert erste Zeile und ruft `onRowSelected()` auf. Tab-Wechsel zu Übersicht
ruft `onReset()` auf → Formular geleert, Button "Hinzufügen".

| Test | Beschreibung | Prueft |
|------|--------------|--------|
| `test_viewBuyEdit_uebersichtClick_jumpsToYearTab` | Klick auf 2024-Zeile im Uebersicht-Tab | `tabs->currentIndex()` = Index des 2024-Tabs |
| `test_viewBuyEdit_uebersichtRowSelection_isEnabled` | Uebersicht-Tab hat SelectRows | `selectionBehavior()` = `SelectRows` |
| `test_viewBuyEdit_jahresTab_hasSelectRows` | Jahres-Tab hat SelectRows | `selectionBehavior()` = `SelectRows` |
| `test_viewBuyEdit_tabChange_clearsOldSelection` | Tab-Wechsel leert Selektion im verlassenen Tab | `selectedItems()` leer nach Wechsel |
| `test_viewBuyEdit_tabChange_selectsFirstRowInJahresTab` | Wechsel zu Jahres-Tab selektiert Zeile 0 | `currentRow()` = 0 |
| `test_viewBuyEdit_tabChange_noAutoSelectInUebersicht` | Wechsel zu Uebersicht-Tab (Index 0) — keine Autoauswahl | `selectedItems()` leer |
| `test_viewBuyEdit_tabChange_toJahresTab_selectsFirstRow` | Wechsel zu Jahres-Tab selektiert Zeile 0 | Selektion nicht leer, `currentRow()` = 0 |
| `test_viewBuyEdit_tabChange_backToUebersicht_clearsJahresSelection` | Zurück zu Übersicht → Jahres-Tab-Selektion geleert | `selectedItems()` leer |

Split-Hinweis (ergänzt 09.08.2026, Phase 3b) — die Formatierung selbst prüft
`tst_sharesplithint`, hier geht es ausschliesslich um die Verdrahtung:

| Test | Prüft |
| ---- | ----- |
| `test_presenterBuyEdit_setsSplitHintOnConstruction` | Hinweis wird beim Öffnen gesetzt |
| `test_presenterBuyEdit_noSplits_hintSaysNoSplit` | `hasSplit` = false, Tooltip leer |
| `test_presenterBuyEdit_splitAfterBuyDate_hintIsActive` | `hasSplit` = true, Text enthält "20:1" |
| `test_presenterBuyEdit_splitBeforeBuyDate_hintIsInactive` | Kauf nach dem Split → `hasSplit` = false |
| `test_presenterBuyEdit_onDateEdited_refreshesHint` | Datumswechsel schaltet den Hinweis um |
| `test_presenterBuyEdit_onValuesChanged_refreshesHint` | Stückzahländerung rechnet neu (10 × 20 = 200) |
| `test_viewBuyEdit_hasSplitHintLabel` | Label `splitHint` existiert |
| `test_viewBuyEdit_setSplitHint_setsTextAndTooltip` | Text und Tooltip landen im Label |
| `test_viewBuyEdit_setSplitHint_labelStaysVisibleWithoutSplit` | Zeile bleibt auch ohne Split stehen |

@note `test_..._onDateEdited_refreshesHint` und `test_..._onValuesChanged_refreshesHint`
sind bewusst getrennt. Der Hinweis hängt an Datum, Stückzahl und Preis, aber
`refreshDerivedValues()` läuft beim Datumswechsel nicht und `onDateEdited()`
nicht beim Ändern von Stückzahl oder Preis. Wer später einen der beiden
Aufrufe entfernt, weil er redundant aussieht, bekommt von genau einem der
beiden Tests Widerspruch.

@note `test_..._labelStaysVisibleWithoutSplit` hält die Platzierungsentscheidung
vom 08.08.2026 fest: die Zeile darf NICHT ausgeblendet werden, wenn kein Split
vorliegt — sonst springt beim Tippen im Datumsfeld das halbe Formular. Ein
naheliegendes `setVisible(hasSplit)` würde hier auffliegen.

Feldschlüssel-Tabellen (ergänzt 28.08.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_buyEdit_everyKnownXmlNameHasAViewField` | Jeder Name aus `knownXmlNames()` hat einen Feldschlüssel | `xmlNameToViewField()` liefert nie leer |
| `test_buyEdit_everyViewFieldIsRegisteredInTheDialog` | Jeder Feldschlüssel ist im echten Dialog registriert | `setFieldOk(key, "")` = true |
| `test_buyEdit_documentFieldKeyIsRegistered` | Reines Statusfeld ohne Eingabefeld | `setFieldOk("document", "")` = true |
| `test_buyEdit_requiredXmlNamesAreSubsetOfKnown` | Jeder Pflichtname wird auch gesucht | `knownXmlNames().contains(name)` |
| `test_buyEdit_setFieldOk_unknownFieldKey_isRejected` | Tippfehler-Schlüssel wird abgewiesen | `setFieldOk()` = false + `qWarning` |
| `test_buyEdit_setFieldError_unknownFieldKey_warns` | Dasselbe für die `void`-Schwester | `qWarning` kommt |

Gleiches Muster wie in `tst_shareaddform`, mit einem Test mehr:
`test_buyEdit_documentFieldKeyIsRegistered`. Der Schlüssel `document` steht in
keiner der XML-Tabellen — der Pfad kommt über `setDocumentPath()`, nicht aus
einer Regel — hat aber ein Symbol ohne Eingabefeld und wird von
`PresenterBuyEdit::onDocumentPathEdited()` benutzt. Genau die Kombination, die
der Wächter durchlassen MUSS. Der Test pinnt sie fest, damit der Wächter beim
nächsten Umbau nicht versehentlich strenger wird.

@note Nicht prüfbar und bewusst nicht geprüft: die fest verdrahteten
Feldschlüssel der Live-Validierung in `PresenterBuyEdit` — besonders die vier,
die `onFeeEdited()` über `connectFee()` aus dem View-Konstruktor bekommt. Sie
stehen in keiner Tabelle und lassen sich nicht aufzählen. Der Wächter deckt
sie trotzdem ab, weil er in der View sitzt und unabhängig davon wirkt, woher
der Schlüssel kam: ein Tippfehler dort erzeugt jetzt eine Warnung im
Protokoll. Siehe ARCHITECTURE.md, "Vierter Satz Feldschlüssel".

---

#### tst_shareeditform — ShareEditForm

Executable: `tst_shareeditform`
Klassen unter Test: `ViewShareEdit`, `ModelShareEdit`, `PresenterShareEdit`

@note `ViewShareEdit.cpp` zieht alle fünf Sub-Form-Trios (`BuysForm`,
`SalesForm`, `DividendForm`, `BrokeragesForm` und seit 08.08.2026
`ShareSplitsForm`) als Compile-Abhängigkeit rein — diese werden in
`tst_shareeditform` nur kompiliert und gelinkt, aber nicht getestet.

@note Seit dem 26.08.2026 liegen auch die `ModelShareEdit`- und
`PresenterShareEdit`-Tests hier statt in `tst_mainwindow` (27 Faelle) — die
Testklasse heisst deshalb `TestShareEditForm` statt `TestViewShareEdit`. Die
uebernommenen Faelle brauchen zwei Helfer, deren Namen mit den hier bereits
vorhandenen kollidierten; sie heissen darum `insertFixedTestShare()`
(feste GUID `share-test-1`, oeffnet die In-Memory-DB selbst) und
`insertTestBuyForShare()`. Das bestehende `insertTestShare(wkn, name)` mit
zufaelliger GUID bleibt unveraendert. `main()` setzt seither
`QLocale::setDefault(QLocale::German)` — das fehlte hier bisher.

ViewShareEdit:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewShareEdit_canBeConstructed` | Dialog öffnet ohne Absturz | Fenstertitel enthält "Aktie" |
| `test_viewShareEdit_hasPencilButtons` (angepasst 13.12.2026) | Fünf Pencil-Buttons vorhanden (Käufe, Verkäufe, Dividenden, Kosten, Splits) | Anzahl Buttons mit Icon und leerem Text = 5; Kopier-Knöpfe (`copyButton_*`) zählen nicht mit |
| `test_viewShareEdit_hasSaveAndCloseButtons` | Speichern- und Schließen-Button vorhanden | Beide Texte gefunden |
| `test_viewShareEdit_loadShare_setsWknAndIsin` | `loadShare()` schreibt WKN + ISIN | `wkn()` = "840400", `isin()` = "DE0008404005" |
| `test_viewShareEdit_loadShare_setsName` | Name wird korrekt gesetzt | `name()` = "Allianz SE" |
| `test_viewShareEdit_loadShare_setsUpdateType` | UpdateType-RadioButton gewählt | `updateType()` = `Both` |
| `test_viewShareEdit_loadShare_setsMarketUrl` | Markt-URL korrekt gesetzt | `marketPriceUrl()` = erwartete URL |
| `test_viewShareEdit_loadShare_setsDailyUrl` | Tages-URL korrekt gesetzt | `dailyValuesUrl()` = erwartete URL |
| `test_viewShareEdit_loadShare_setsMarketParsingType` | Markt-Parsing-Combo gesetzt | `marketPriceParsingType()` = `ApiYahoo` |
| `test_viewShareEdit_loadShare_setsDailyParsingType` | Tages-Parsing-Combo gesetzt | `dailyValuesParsingType()` = `ApiOnVista` |
| `test_viewShareEdit_loadShare_setsShareType` | Typ-Combo gesetzt | `shareType()` = `Etf` |
| `test_viewShareEdit_loadShare_setsDetailsWebsite` | Details-Webseite gesetzt | `detailsWebsite()` = erwartete URL |
| `test_viewShareEdit_copyButtons_presentWithIcon` (**13.12.2026**) | Kopier-Knöpfe | `copyButton_wkn`, `_isin`, `_detailsWebsite`, `_marketUrl`, `_dailyUrl` vorhanden, je mit Icon |
| `test_viewShareEdit_copyWkn_setsClipboardAndEmitsValue` (**13.12.2026**) | Klick auf WKN-Knopf | `valueCopied("840400")` genau einmal; Zwischenablage enthält "840400" |
| `test_viewShareEdit_copyOwnUrl_copiesAsShown` (**13.12.2026**) | Klick auf Markt-URL-Knopf, eigene URL | kopierter Wert = gespeicherte URL |
| `test_viewShareEdit_copyTemplateUrl_keyStaysMasked` (**13.12.2026**) | EODHD mit Kürzel und Schlüssel | kopierter Wert = angezeigte Vorschau, enthält `***`, nicht den Schlüssel |
| `test_viewShareEdit_copyEmptyField_emitsNothing` (**13.12.2026**) | leere Details-Webseite | kein `valueCopied` |
| `test_viewShareEdit_setFirstBuyDate_setsText` | Datum-Feld gesetzt | Mindestens ein QLineEdit enthält den Datumsstring |
| `test_viewShareEdit_setFirstBuyDate_emptyShowsDash` | Leerer String → "-" | QLineEdit mit Text "-" vorhanden |
| `test_viewShareEdit_setCurrentVolume_formatsWithFiveDecimals` | Anteile mit 5 Dezimalstellen (bis 21.12.2026 vier, Test hiess `..._formatsWithFourDecimals`) | QLocale-formatierter Wert in einem QLineEdit |
| `test_viewShareEdit_setTotalBuys_setsEinzahlungAndKaeufe` | `setTotalBuys()` → beide Felder | 2 QLineEdits mit gleichem Geldwert (m_totalBuys + m_einzahlung) |
| `test_viewShareEdit_setTotalSales_setsField` | Verkäufe-Feld gesetzt | Formatierter Wert in einem QLineEdit |
| `test_viewShareEdit_setTotalProfitLoss_positiveIsGreen` | Positiver Wert → grüne Farbe | StyleSheet eines QLineEdit enthält "green" |
| `test_viewShareEdit_setTotalProfitLoss_negativeIsRed` | Negativer Wert → rote Farbe | StyleSheet enthält "red" |
| `test_viewShareEdit_setTotalProfitLoss_zeroNoColor` | Wechsel zu 0 → kein StyleSheet | Kein "red"/"green" nach Reset auf 0 |
| `test_viewShareEdit_setTotalDividends_setsField` | Dividenden-Feld gesetzt | Formatierter Wert gefunden |
| `test_viewShareEdit_setTotalBrokerages_setsField` | Kosten-Feld gesetzt | Formatierter Wert gefunden |
| `test_viewShareEdit_keyState_regexNotNeeded` (**12.12.2026**, ersetzt die vier API-Key-Feld-Tests) | Regex-Modus | Schlüssel-Stand "nicht nötig" |
| `test_viewShareEdit_keyState_fromSettingsForYahoo` (**12.12.2026**) | Yahoo, Schlüssel gesetzt | "hinterlegt"; der Schlüssel steht in keinem Feld |
| `test_viewShareEdit_keyState_onVistaOptional` (**12.12.2026**) | OnVista ohne Schlüssel | "nicht hinterlegt" |
| `test_viewShareEdit_keyState_eodhdWithAndWithoutKey` (**11.12.2026**, angepasst 12.12.2026) | EODHD mit und ohne Schlüssel | "hinterlegt" bzw. "fehlt …" |
| `test_viewShareEdit_loadShare_withSymbol_templateMode` (**12.12.2026**) | Aktie mit Tageswerte-Kürzel | Vorlagen-Modus, Vorschau aus der EODHD-Vorlage, eigene URL bleibt erhalten |
| `test_viewShareEdit_loadShare_withoutSymbol_ownUrlMode` (**12.12.2026**) | Aktie ohne Kürzel | eigene URL, Feld editierbar |
| `test_viewShareEdit_matchingOwnUrl_offersSwitch_keepsUrl` (**12.12.2026**) | eigene EODHD-URL, die zur Vorlage passt | Hinweis mit Kürzel `EUNL.XETRA`; Knopf stellt um, eigene URL bleibt; Zurückstellen bringt sie ins Feld zurück |
| `test_viewShareEdit_nonMatchingOwnUrl_offersNoSwitch` (**12.12.2026**) | eigene URL mit zusätzlichem Parameter | kein Hinweis |
| `test_presenterShareEdit_onSave_templateMode_savesSymbolKeepsUrl` (**12.12.2026**) | Stub: Vorlagen-Modus mit Kürzel | gespeicherte Aktie trägt Kürzel und Quelle |
| `test_presenterShareEdit_onSave_templateModeWithoutSymbol_blocksSave` (**12.12.2026**) | Stub: Vorlagen-Modus ohne Kürzel | kein Speichern, Meldung "Tageswerte: Bitte das Kürzel eintragen." |
| `test_viewShareEdit_eodhdOfferedForDailyValuesOnly` (**11.12.2026**) | Beide Quellen-Listen | Genau eine (Tageswerte) bietet "ApiEodhd" an |
| `test_viewShareEdit_refreshSummary_doesNotCrash` | `refreshSummary()` ohne Absturz | Kein Absturz |

Split-Zeile in "Allgemein" (ergänzt 08.08.2026, Phase 3a der
Aktiensplit-Behandlung) — sechs Tests zu `setSplitInfo()`. Anders als bei den
Update-Radios wird hier gezielt über `objectName` gesucht (`splitsField`,
`btnEditSplits`) statt über alle `QLineEdit` des Dialogs: der Hinweis soll
nachweislich in genau diesem einen Feld neben dem Stift-Button landen, nicht
irgendwo:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewShareEdit_hasSplitsFieldAndButton` | Feld und Button existieren | `splitsField` und `btnEditSplits` per `objectName` gefunden |
| `test_viewShareEdit_setSplitInfo_emptyShowsKeine` | Aktie ohne Splits | Feldtext = "keine" |
| `test_viewShareEdit_setSplitInfo_singleSplitShowsRatioAndDate` | Genau ein Split | Text beginnt mit "20:1", enthält das Datum |
| `test_viewShareEdit_setSplitInfo_multipleShowsCountAndLatest` | Zwei Splits | Text enthält "2 Splits" und das jüngste Verhältnis |
| `test_viewShareEdit_setSplitInfo_tooltipListsAllSplits` | Zwei Splits | Tooltip enthält beide Verhältnisse |
| `test_viewShareEdit_setSplitInfo_reverseSplitKeepsRatioOrder` | Reverse-Split 1:10 | Text beginnt mit "1:10", nicht "10:1" |

@note `test_..._singleSplitShowsRatioAndDate` prüft mit `startsWith("20:1")`
bewusst auch die Formatierung ohne Nachkommastellen. Ein Verhältnis als
"20,00:1,00" darzustellen wäre nicht falsch, aber schwer lesbar — und der Test
schlägt an, sobald jemand die Sonderbehandlung ganzer Zahlen entfernt.

@note `test_..._reverseSplitKeepsRatioOrder` ist der Regressionstest gegen eine
vertauschte Verhältnis-Darstellung. Aus einer Zusammenlegung (1:10) würde
optisch eine Teilung (10:1), was die Bedeutung ins Gegenteil verkehrt — ein
Fehler, der ohne Test lange unbemerkt bliebe, weil beide Formen plausibel
aussehen.

Update-Typ-Sperre bei Bestand (ergänzt 06.08.2026) — sieben Tests zu
`setDailyValuesRequired()`. Die vier Radiobuttons haben bewusst keine
`objectName`-Vergabe (sie entstehen in einer Schleife über eine
Beschriftungstabelle in `createGeneralGroup()`), der Helfer `updateRadio()`
sucht sie daher über `findChildren<QRadioButton*>()` anhand ihrer Beschriftung:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewShareEdit_updateRadios_allPresentAndEnabledByDefault` | Aktie ohne Käufe, Bestand also 0 | Alle vier Radios vorhanden und wählbar |
| `test_viewShareEdit_setDailyValuesRequired_disablesMarketPriceAndNone` | `setDailyValuesRequired(true)` | "Markt-Preis" und "Keine" gesperrt |
| `test_viewShareEdit_setDailyValuesRequired_keepsDailyVariantsSelectable` | Gleicher Aufruf | "Beide" und "Tages-Werte" bleiben wählbar |
| `test_viewShareEdit_setDailyValuesRequired_falseReEnablesAll` | `true` gefolgt von `false` | Sperre wird vollständig zurückgenommen |
| `test_viewShareEdit_setDailyValuesRequired_keepsStoredSelectionChecked` | Gespeichertes `None` geladen, danach Sperre gesetzt | Radio "Keine" bleibt angehakt und ist gesperrt, `updateType()` = `None` |
| `test_viewShareEdit_updateHint_hiddenUntilRequired` | Frisch geöffneter Dialog | `updateHint` existiert, unsichtbar, Text leer |
| `test_viewShareEdit_updateHint_shownWhenRequired` | Nach `setDailyValuesRequired(true)` | Sichtbar, Text nicht leer |

@note **`isVisibleTo()` statt `isVisible()`:** Der Dialog wird in den Tests nie
gezeigt — `isVisible()` wäre für jedes Kind-Widget `false`, unabhängig davon,
ob `setVisible()` korrekt aufgerufen wurde. `isVisibleTo(&dlg)` prüft die
Sichtbarkeit relativ zum Elternwidget und ist damit die einzige Variante, die
hier überhaupt etwas aussagt.

@note `test_..._keepsStoredSelectionChecked` ist der eigentliche
Regressionstest der Altbestands-Entscheidung: eine gespeicherte, jetzt
unzulässige Auswahl darf beim Öffnen NICHT still umgestellt werden (siehe
ARCHITECTURE.md). Er scheitert also bewusst, sobald jemand die View dazu
bringt, den Update-Typ selbstständig zu korrigieren. Die Gegenprobe — dass
das Speichern eines solchen Werts blockiert wird — braucht ein Stub-Paar und
liegt deshalb in `tst_mainwindow.cpp`, siehe dort
`test_presenterShareEdit_onSave_forbiddenUpdateType_showsErrorAndDoesNotSave`.
`tst_shareeditform` selbst arbeitet durchgehend gegen den echten Dialog.

ISIN nachtragen und Ticker-Auswahl (v1.38.0). `StubViewShareEdit` liefert
die ISIN seitdem aus `isinToReturn`, `StubModelShareEdit` die Doppel-Prüfung
aus `isinUsedResult`.

| Test | Prüft |
| ---- | ----- |
| `test_viewShareEdit_isinEditableOnlyWhenEmpty` | ISIN-Feld gesperrt bei vorhandener, offen bei fehlender ISIN |
| `test_presenterShareEdit_onSave_addedIsinWrongCheckDigit_blocksSave` | nachgetragene ISIN mit falscher Prüfziffer: kein Speichern |
| `test_presenterShareEdit_onSave_addedIsinDuplicate_blocksSave` | nachgetragene ISIN einer anderen Aktie: kein Speichern |
| `test_presenterShareEdit_onSave_addedIsin_savedNormalized` | nachgetragene ISIN normalisiert gespeichert |
| `test_presenterShareEdit_onSave_existingIsin_notRechecked` | vorhandene ungültige ISIN wird nicht geprüft und bleibt |
| `test_viewShareEdit_storedTickerGone_keptWithHintAndSuggestion` | gespeichertes Kürzel nicht mehr in der Liste: oben vorausgewählt, bleibt gespeichert, Hinweis mit Vorschlag; Wechsel nur durch Auswahl |

---

Aus `tst_mainwindow` uebernommen (26.08.2026):

ModelShareEdit (Datenbanktests):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_modelShareEdit_loadShare_returnsValidShare` | Share per GUID geladen | `isValid()` = true, WKN/Name korrekt |
| `test_modelShareEdit_loadShare_notFound_returnsInvalid` | Unbekannte GUID | `isValid()` = false, `lastError()` nicht leer |
| `test_modelShareEdit_saveShare_success` | Geänderter Name wird persistiert | Neu geladener Share zeigt neuen Namen |
| `test_modelShareEdit_currentVolume_sumsBuyMinusSold` | Zwei Käufe, einer teilverkauft | Summe `volume − volumeSold` über alle Käufe korrekt |
| `test_modelShareEdit_currentVolume_noBuys_returnsZero` | Keine Käufe vorhanden | `currentVolume()` = 0.0 |
| `test_modelShareEdit_firstBuyDate_returnsEarliestBuyDate` | Zwei Käufe in unterschiedlichen Jahren | Rückgabe = `dateAsStr()` des ältesten Kaufs |
| `test_modelShareEdit_firstBuyDate_noBuys_returnsEmpty` | Keine Käufe vorhanden | `firstBuyDate()` leer |
| `test_modelShareEdit_totalBuyValue_includesCosts` (30.12.2026, v1.42.3) | Zwei Käufe mit je 9,90 Provision und ein freistehender Eintrag | 819,80, der freistehende zählt nicht; `buyCount()` = 2 |
| `test_modelShareEdit_saleTotals_includeCostsAndTaxes` (30.12.2026, v1.42.3) | Ein Verkauf mit Kosten, Rabatt, Steuer und anteiligen Kaufkosten | `totalSaleValue()` = 272,00, `totalProfitLoss()` = 68,04 |
| `test_modelShareEdit_dividendAndCostTotals_areNet` (30.12.2026, v1.42.4) | Eine Dividende mit Steuern, Kaufkosten und ein freistehender Eintrag mit Rabatt | `totalDividendValue()` = 12,00, `totalBrokerageValue()` = 14,90 |

@note `currentVolume()` und `firstBuyDate()` enthalten eigene Aggregationslogik
(Summenbildung bzw. Auswahl des ältesten Eintrags) und sind daher trotz Delegation an
`BuyRepository` separat getestet, ebenso seit v1.42.3 `totalBuyValue()`,
`totalSaleValue()` und `totalProfitLoss()`, seit v1.42.4 auch
`totalDividendValue()` und `totalBrokerageValue()`. Die übrigen Methoden sind
reine 1:1-Weiterleitungen ohne eigene Logik und werden über die bereits bestehenden
Repository-Tests in `tests/repositories/` abgedeckt.

PresenterShareEdit (via StubView + StubModel):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenterShareEdit_loadsShareOnConstruction` | Share wird beim Öffnen geladen | `view.loadShareCalled` = true |
| `test_presenterShareEdit_populatesSummaryOnConstruction` | Aggregate werden befüllt | `setTotalBuys/Sales/...` aufgerufen |
| `test_presenterShareEdit_onSave_success_closesView` | Gültige Eingaben → View akzeptiert | `view.closed` = true |
| `test_presenterShareEdit_refreshSummary_callsPopulate` | `refreshSummary()` aktualisiert Aggregate | `setTotalBuys` erneut aufgerufen |
| `test_presenterShareEdit_onEditBuys_emitsSignal` | Pencil-Button Käufe → Signal | `openBuysRequested` emittiert |
| `test_presenterShareEdit_onEditSales_emitsSignal` | Pencil-Button Verkäufe → Signal | `openSalesRequested` emittiert |
| `test_presenterShareEdit_onEditDividends_emitsSignal` | Pencil-Button Dividenden → Signal | `openDividendsRequested` emittiert |
| `test_presenterShareEdit_onEditBrokerages_emitsSignal` | Pencil-Button Kosten → Signal | `openBrokeragesRequested` emittiert |
| `test_presenterShareEdit_withHolding_requiresDailyValues` | Bestand 12,5 | `setDailyValuesRequired(true)` an die View gereicht |
| `test_presenterShareEdit_withoutHolding_doesNotRequireDailyValues` | Bestand 0 | Aufruf findet statt, Argument `false` |
| `test_presenterShareEdit_onSave_changingToForbiddenType_showsErrorAndDoesNotSave` | Aktiv von "Beide" auf "Keine", Bestand 10,0 | View nicht geschlossen, `saveShare()` NICHT erreicht, Fehlermeldung gesetzt |
| `test_presenterShareEdit_onSave_marketPriceWithoutHolding_saves` | "Markt-Preis", Bestand 0 | Gespeichert und geschlossen — die Sperre greift nicht pauschal |
| `test_presenterShareEdit_onSave_dailyValuesWithHolding_saves` | "Tages-Werte", Bestand 10,0 | Gespeichert und geschlossen |
| `test_presenterShareEdit_onSave_unchangedLegacyType_stillSaves` | Gespeichert "Keine", unverändert gelassen, Bestand 10,0 | Gespeichert und geschlossen, keine Fehlermeldung |
| `test_presenterShareEdit_onSave_legacyTypeChangedToOtherForbidden_blocked` | Gespeichert "Keine", gewählt "Markt-Preis", Bestand 10,0 | Abgewiesen — die Ausnahme gilt nur für den unveränderten Wert |

---

#### tst_sharesplitsform — ShareSplitsForm (neu, 08.08.2026)

Executable: `tst_sharesplitsform`
Klassen unter Test: `ViewShareSplitEdit`, `ModelShareSplitEdit`, `PresenterShareSplitEdit`

@note Stub-Pattern: `StubViewShareSplitEdit` und `StubModelShareSplitEdit` für
alle Presenter-Tests. `StubViewShareSplitEdit::confirm()` liefert einen je Test
setzbaren Wert (`confirmResult`) zurück, statt einen modalen Dialog zu öffnen —
genau dafür sitzt die Löschabfrage im View-Interface und nicht als direkter
`OwnMessageBox::question()`-Aufruf im Presenter. Ohne diesen Umweg wäre der
gesamte Löschpfad nicht testbar.

@note Schlanker als `tst_shareeditform`: die Split-Maske hat keine
Parse-Pipeline und braucht deshalb weder `PdfTextExtractor` noch
`DocumentClassifier` als Compile-Abhängigkeit. `DocumentPreviewPanel` und
`DocumentRootMigrator` kamen am 08.08.2026 mit der Dokumentspalte dazu, ebenso
der `SPM_HAVE_QTPDF`-Zweig im CMake-Ziel.

@note `main()` setzt `QLocale::setDefault(QLocale::German)`. Presenter und View
formatieren Zahlen und Datumsangaben über `QLocale()`; CI-Runner laufen nicht
mit deutschem Locale, ohne diese Zeile schlügen die Vergleiche der
Löschabfrage-Texte dort fehl.

PresenterShareSplitEdit — Konstruktion und Vorschau:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenter_populatesOverviewOnConstruction` | Übersicht wird beim Öffnen gefüllt | `populateOverview()` erhält die Modell-Liste |
| `test_presenter_startsInAddModeWithRemoveDisabled` | Frisch geöffnet | `canRemove` = false, `isEdit` = false |
| `test_presenter_setsFactorPreviewOnConstruction` | Umrechnungs-Vorschau initial gesetzt | Text nicht leer, enthält "20" |
| `test_presenter_factorPreview_reverseSplitUsesSingular` | Reverse-Split 1:10 | Text enthält "wird 1", nicht "werden" |
| `test_presenter_factorPreview_invalidRatioShowsDash` | Verhältnis-Seite = 0 | Vorschau = "-" |

PresenterShareSplitEdit — Validierung beim Speichern:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenter_onSave_validSplit_callsAdd` | Gültige Eingabe | `addSplit()` aufgerufen, Werte korrekt übernommen |
| `test_presenter_onSave_emitsDataChanged` | Gültige Eingabe | `dataChanged()` genau einmal gesendet |
| `test_presenter_onSave_sentinelDate_showsErrorAndDoesNotSave` | Ex-Tag = 01.01.2000 | Kein Speichern, Fehlermeldung |
| `test_presenter_onSave_futureDate_isAllowed` | Ex-Tag ein Jahr in der Zukunft | Speichern erfolgt nach bestätigter Rückfrage, keine Fehlermeldung |
| `test_presenter_onSave_zeroRatio_showsErrorAndDoesNotSave` | Verhältnis-Seite = 0 | Kein Speichern, Fehlermeldung |
| `test_presenter_onSave_ratioOneToOne_isRejected` | Verhältnis 1:1 | Kein Speichern, Fehlermeldung |
| `test_presenter_onSave_equivalentRatio_isAlsoRejected` | Verhältnis 2:2 | Kein Speichern — geprüft wird der Quotient, nicht der Wortlaut |
| `test_presenter_onSave_duplicateDate_showsErrorAndDoesNotSave` | Tag bereits belegt | Kein Speichern, Fehlermeldung |
| `test_presenter_onSave_modelFails_showsError` | Modell meldet Fehler | `showError()` mit der Modell-Meldung |

PresenterShareSplitEdit — Ex-Tag in der Zukunft (Punkt 5 der
Split-Plausibilitätsprüfung, 25.08.2026):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenter_onSave_futureExDate_asksAndNamesTheDate` | Ex-Tag in 30 Tagen | Rückfrage kommt, Text nennt das Datum, danach gespeichert |
| `test_presenter_onSave_futureExDate_declined_doesNotSave` | Rückfrage verneint | Kein Speichern |
| `test_presenter_onSave_todayAsExDate_savesWithoutAsking` | Ex-Tag = heute | Keine Rückfrage |
| `test_presenter_onSave_pastExDate_savesWithoutAsking` | Ex-Tag = gestern | Keine Rückfrage |
| `test_presenter_onSave_editFutureSplitWithUnchangedDate_doesNotAskAgain` | Kommentar an einem angekündigten Split geändert | Keine erneute Rückfrage, `updateSplit()` läuft |
| `test_presenter_onSave_editMovesDateIntoFuture_asksAgain` | Bestehender Split auf ein Zukunftsdatum verschoben | Rückfrage kommt erneut |

@note `test_presenter_onSave_todayAsExDate_savesWithoutAsking` haelt eine
bewusste Entscheidung fest (Nessie, 25.08.2026) und ist kein blosser
Negativtest. Ursprünglich war die Warnung auch für den heutigen Tag
vorgesehen — sie zielte aber allein auf die Vorbelegung des Datumsfeldes mit
"heute", und die gibt es seit demselben Tag nicht mehr. Wer die Warnung
später doch für heute einschaltet, muss an diesem Test vorbei und trifft die
Entscheidung damit erneut.

@note Die beiden Bearbeiten-Faelle sind das Gegenstueck zueinander: unveraendert
kommt die Frage nicht wieder (sonst erschiene sie bei jeder Kommentaraenderung
an einem angekuendigten Split), ein NEU eingetragenes Zukunftsdatum wird
dagegen erneut hinterfragt.

PresenterShareSplitEdit — Bearbeiten:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenter_onRowSelected_loadsSplitAndEnablesRemove` | Zeile ausgewählt | `loadSplit()` aufgerufen, `canRemove` und `isEdit` = true |
| `test_presenter_onRowSelected_olderSplitIsAlsoRemovable` | Ältere von zwei Zeilen | `canRemove` = true — keine Letzter-Eintrag-Sperre |
| `test_presenter_onRowSelected_emptyGuid_resetsForm` | Auswahl aufgehoben | `clearForm()` aufgerufen |
| `test_presenter_onSave_existingSplit_callsUpdate` | Geladener Split gespeichert | `updateSplit()` statt `addSplit()`, GUID erhalten |
| `test_presenter_onSave_existingSplit_unchangedDateIsNoDuplicate` | Nur Verhältnis geändert | Speichern erlaubt trotz `existsForDate()` = true |
| `test_presenter_onSave_existingSplit_changedDateToOccupiedDay_isRejected` | Auf belegten Tag verschoben | Kein Speichern, Fehlermeldung |

Dokument (ergänzt 08.08.2026):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenter_onSave_storesDocumentPath` | Pfad im Feld | Landet unverändert im gespeicherten Objekt |
| `test_presenter_onSave_trimsDocumentPath` | Pfad mit Leerzeichen | Wird getrimmt gespeichert |
| `test_presenter_onDocumentSelected_setsPathAndPreview` | Auswahl im Dateidialog | Feld gesetzt UND Vorschau geladen |
| `test_presenter_onDocumentPathEdited_duplicateShowsHint` | Pfad schon vergeben | Hinweis über `showError()` |
| `test_presenter_onDocumentPathEdited_duplicateDoesNotBlockSaving` | Gleicher Fall, danach speichern | Speichern läuft trotzdem durch |
| `test_presenter_onDocumentPathEdited_emptyPath_noCheck` | Leeres Feld | Keine Prüfung, keine Meldung |
| `test_presenter_onDocumentPathEdited_excludesLoadedSplit` | Geladener Split | Eigene GUID wird als `excludeGuid` durchgereicht |
| `test_presenter_onRowSelected_withDocument_opensPreview` | Zeile mit Beleg | Vorschau wird mit dem Pfad geladen |
| `test_presenter_onRowSelected_withoutDocument_clearsPreview` | Zeile ohne Beleg | Vorschau wird geleert |
| `test_presenter_onReset_clearsPreview` | Reset | Vorschau wird geleert |

@note `test_..._duplicateDoesNotBlockSaving` hält die Entscheidung fest, dass
die Doppelbelegung nur ein Hinweis ist. Zwei Splits können legitim auf
derselben Bankmitteilung stehen; würde jemand die Prüfung später zu einer
Blockade in `validateInput()` hochziehen, schlägt dieser Test an und erzwingt
eine bewusste Entscheidung.

@note `test_..._excludesLoadedSplit` prüft nicht das Ergebnis, sondern das
ÜBERGEBENE ARGUMENT — der Stub merkt sich den `excludeGuid`. Ohne diesen Weg
liesse sich nicht unterscheiden, ob die Ausnahme wirklich gesetzt wurde oder
ob das Modell zufällig `false` geliefert hat.

PresenterShareSplitEdit — Löschen:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenter_onRemove_withoutSelection_doesNothing` | Keine Auswahl | Weder `confirm()` noch `removeSplit()` |
| `test_presenter_onRemove_asksForConfirmation` | Auswahl vorhanden | `confirm()` aufgerufen, danach gelöscht |
| `test_presenter_onRemove_declinedConfirmation_doesNotRemove` | Rückfrage verneint | `removeSplit()` NICHT aufgerufen |
| `test_presenter_onRemove_confirmationNamesTheSplit` | Meldungstext | Enthält "20:1" |
| `test_presenter_onRemove_confirmationShowsVolumeChange` | 100 Stk. vor 20:1-Split | Meldung enthält 2.000,0000 und 100,0000 |
| `test_presenter_onRemove_lotAfterSplitIsUnaffected` | Kauf nach dem Splittag | Bestand vorher = nachher |
| `test_presenter_onRemove_emitsDataChanged` | Erfolgreiches Löschen | `dataChanged()` genau einmal |
| `test_presenter_onRemove_modelFails_showsError` | Modell meldet Fehler | `showError()` mit der Modell-Meldung |

PresenterShareSplitEdit — Reset und Schliessen:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenter_onReset_clearsFormAndButtonStates` | Nach Auswahl zurückgesetzt | `clearForm()`, `canRemove` und `isEdit` = false |
| `test_presenter_onReset_forgetsSelection` | Speichern nach Reset | `addSplit()` statt `updateSplit()` |
| `test_presenter_onClose_closesView` | Schliessen | `acceptAndClose()` aufgerufen |

PresenterShareSplitEdit — Kurssprung-Prüfung ("Prüfen"-Knopf,
`SplitPriceJumpDetector`, 13.08.2026, siehe ARCHITECTURE.md, "Automatische
Erkennung split-bereinigter Kurshistorie"):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenter_onCheckPriceJump_missingDate_showsErrorAndDoesNotDetect` | Ex-Tag = Sentinel (01.01.2000) | Fehlermeldung, kein `setPricesAdjusted()`, kein Hinweistext |
| `test_presenter_onCheckPriceJump_invalidRatio_showsErrorAndDoesNotDetect` | Verhältnis-Seite = 0 | Fehlermeldung, kein `setPricesAdjusted()` |
| `test_presenter_onCheckPriceJump_clearJump_setsCheckedAndHint` | 20:1-Split, Kurs springt von ~1.000 auf ~50 | Haken automatisch AUS, Hinweistext gesetzt, `PriceJumpTone::Adopted` |
| `test_presenter_onCheckPriceJump_noJump_setsCheckedTrueAndHint` | Kurs bleibt über den Ex-Tag hinweg gleich | Haken automatisch AN, `PriceJumpTone::Adopted` |
| `test_presenter_onCheckPriceJump_ambiguous_doesNotTouchCheckbox` | Verhältnis zwischen den Toleranzbändern | Haken UNVERÄNDERT, Hinweistext gesetzt, `PriceJumpTone::ManualDecisionNeeded` |
| `test_presenter_onCheckPriceJump_insufficientData_showsHintNotError` | Keine Kursdaten vorhanden | Kein `showError()` (kein Bedienfehler), sondern Hinweistext, `PriceJumpTone::ManualDecisionNeeded` |
| `test_presenter_onCheckPriceJump_passesLookbackWindowToModel` | Ex-Tag 18.07.2022 | Modell erhält Zeitraum ± `SplitPriceJumpDetector::kDefaultMaxLookbackDays` |
| `test_presenter_onCheckPriceJump_excludesOwnSplitAsNeighbor` | Der gerade bearbeitete Split selbst als einziger vorhandener Split | Grenzt das Suchfenster nicht auf das eigene Datum ein |

@note `test_presenter_onCheckPriceJump_insufficientData_showsHintNotError`
hält eine bewusste Unterscheidung fest: fehlende Kursdaten sind kein
Bedienfehler des Nutzers und laufen deshalb über das Ergebnisfeld, nicht
über `showError()`.

@note `test_presenter_onCheckPriceJump_excludesOwnSplitAsNeighbor` ist ein
Regressionstest für einen Bearbeiten-Sonderfall: ohne den Ausschluss würde
das Suchfenster beim Editieren eines bestehenden Splits auf dessen eigenes
Datum kollabieren, weil `PresenterShareSplitEdit` denselben Split auch als
"Nachbar-Split" an `SplitPriceJumpDetector::detect()` übergeben würde.

ModelShareSplitEdit — gegen die echte In-Memory-Datenbank:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_model_addAndLoadSplit_roundTrip` | Anlegen und Lesen | Verhältnis und Kommentar unverändert zurück |
| `test_model_loadSplits_orderedByDateAscending` | Umgekehrt eingefügt | Rückgabe aufsteigend nach Datum |
| `test_model_existsForDate_findsInsertedSplit` | Belegter und freier Tag | true bzw. false |
| `test_model_updateSplit_changesStoredValues` | Verhältnis und Flag geändert | Werte in der Datenbank aktualisiert |
| `test_model_removeSplit_deletesRow` | Löschen | Liste danach leer |
| `test_model_removeSplit_leavesBuysUntouched` | Löschen bei vorhandenem Kauf | `buys.volume` und `buys.price` unverändert |
| `test_model_openLots_skipsFullySoldBuys` | Ein Kauf voll verkauft, einer teilweise | Nur der offene Posten, Restmenge = 30 |
| `test_model_documentExists_findsAssignedDocument` | Vergebener Beleg, ohne excludeGuid | true — der Fall, der den NULL-Fallstrick aufdeckte |
| `test_model_documentExists_unknownDocument_returnsFalse` | Unbekannter Pfad | false |
| `test_model_documentExists_excludesOwnGuid` | Eigene GUID ausgenommen | false |
| `test_model_documentExists_otherSplitStillCounts` | Fremde GUID ausgenommen | true — die Ausnahme darf nicht zu weit greifen |
| `test_model_documentExists_emptyPath_returnsFalse` | Leerer Pfad | false |
| `test_model_documentExists_trimsPath` | Pfad mit Leerzeichen | true — es wird auch beim Binden getrimmt |

@note `test_..._findsAssignedDocument` und `test_..._otherSplitStillCounts`
sind die Lehre aus dem Bugfix vom 08.08.2026. Die erste Fassung hatte nur den
Ausschluss-Fall getestet — und ein Test, der belegt, dass etwas NICHT gefunden
wird, kann einen Fehler nicht entdecken, bei dem nie etwas gefunden wird. Wo
eine Prüfung beide Antworten liefern muss, braucht es beide Richtungen als
Test, sonst ist der Negativtest wertlos.

@note `test_model_removeSplit_leavesBuysUntouched` ist der Regressionstest der
Grundentscheidung vom 07.08.2026: die Datenbank behält die Beleg-Wahrheit, ein
Split ist nur eine Rechenvorschrift. Sobald jemand beim Löschen anfinge,
`buys` mit umzuschreiben, wäre der Vorgang nicht mehr umkehrbar — und der Test
schlägt an.

ViewShareSplitEdit — Widget-Ebene:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_view_canBeConstructed` | Dialog öffnet ohne Absturz | Fenstertitel enthält "Split" |
| `test_view_hasAllFormFields` | Alle Eingabefelder vorhanden | Sieben `objectName`-Treffer inkl. Tabelle |
| `test_view_hasNoOverviewTabWidget` | Kein `OverviewTabWidget` | Kein `QTabWidget` im Dialog |
| `test_view_loadSplit_populatesFields` | Split geladen | Alle fünf Felder korrekt gefüllt |
| `test_view_clearForm_resetsRatioToOne` | Nach `clearForm()` | Verhältnis 1:1, Flag aus, Kommentar leer |
| `test_view_populateOverview_fillsTable` | Zwei Splits | `rowCount()` = 2, Verhältnis-Zelle = "20:1" |
| `test_view_populateOverview_storesGuidPerRow` | Ein Split | GUID an erster UND letzter Zelle der Zeile |
| `test_view_populateOverview_clearsPreviousRows` | Zweiter Aufruf mit leerer Liste | `rowCount()` = 0 |
| `test_view_setButtonStates_editModeRenamesAddButton` | `isEdit` = true | Button heisst "Speichern" |
| `test_view_setButtonStates_removeDisabledWithoutSelection` | `canRemove` = false | Entfernen-Button gesperrt |
| `test_view_setFactorPreview_setsField` | Vorschautext gesetzt | Feldtext exakt übernommen |
| `test_view_futureDateIsAccepted` | Datum ein Jahr in der Zukunft | `splitDate()` liefert es unverändert |
| `test_view_exDateStartsUnset` | Frisch geöffneter Dialog | Datumsfeld steht auf dem Sentinel 01.01.2000, nicht auf heute |
| `test_view_clearFormResetsExDateToUnset` | Nach `clearForm()` | Wieder Sentinel, nicht heute |
| `test_view_ratioFieldsAcceptGermanDecimalComma` | Eingabe "1,5" | `ratioNew()` = 1.5 |
| `test_view_presenterIsAccessible` | `presenter()`-Getter | Nicht `nullptr` |

Dokument und Vorschau auf Widget-Ebene (ergänzt 08.08.2026):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_view_hasDocumentFieldAndBrowseButton` | Pfadfeld und "…"-Button | Beide per `objectName` gefunden |
| `test_view_loadSplit_populatesDocumentPath` | Split mit Beleg geladen | `documentPath()` = gespeicherter Pfad |
| `test_view_clearForm_clearsDocumentPath` | Nach `clearForm()` | Feld leer |
| `test_view_hasPreviewPanel` | Vorschau eingebettet | `DocumentPreviewPanel` als Kind vorhanden |
| `test_view_clearPdfPreview_doesNotCrash` | Leeren der Vorschau | Kein Absturz, kein modaler Dialog |
| `test_view_overviewTable_hasDocumentColumn` | Tabellenaufbau | 6 Spalten, letzte ohne Überschrift, 36 px breit |
| `test_view_populateOverview_showsDocumentIcon` | Zeile mit und ohne Beleg | Icon plus Tooltip nur bei vorhandenem Beleg |

@note `test_view_clearPdfPreview_doesNotCrash` ist unbedenklich, obwohl er ein
Anzeige-Widget anfasst: `DocumentPreviewPanel` meldet eine fehlende Datei seit
19.07.2026 inline statt über `OwnMessageBox::critical()` — genau damit ein
solcher Aufruf den Testlauf nicht blockiert.

@note Der `onBrowseDocument()`-Pfad selbst bleibt ungetestet — er öffnet einen
`QFileDialog` und meldet den Fehlerfall über `OwnMessageBox::critical()`.
Dieselbe Konvention wie bei den fünf anderen Dialogen; die zugrundeliegende
`isPathWithinRoot()`-Logik ist in `tst_documentssettingsform.cpp` abgedeckt.

@note `test_view_exDateStartsUnset` und
`test_view_clearFormResetsExDateToUnset` sichern den eigentlichen Ertrag von
Punkt 5 der Split-Plausibilitätsprüfung (25.08.2026). Die
Sentinel-Prüfung in `PresenterShareSplitEdit::validateInput()` gab es
vorher schon, sie konnte bei einer Neuanlage aber nie auslösen: das Feld war
mit dem heutigen Datum vorbelegt, und vorbelegt ist nie leer. Genau daraus
entstand der Feldfall Alphabet. Beide Stellen brauchen einen eigenen Test —
eine Vorbelegung nur beim Öffnen zu entschärfen und beim Reset wieder
einzuführen wäre der halbe Weg.

@note `test_view_hasNoOverviewTabWidget` hält die bewusste Abweichung von
BuysForm/SalesForm/DividendForm fest. Er ist kein Selbstzweck: er schlägt an,
sobald jemand die Übersicht "der Einheitlichkeit halber" auf
`OverviewTabWidget` umstellt, und zwingt damit zu einer erneuten Entscheidung
statt zu einer stillen Angleichung (siehe ARCHITECTURE.md,
"ShareSplitsForm-Details").

@note `test_view_populateOverview_storesGuidPerRow` prüft die erste UND die
letzte Spalte. Die GUID hängt absichtlich an jeder Zelle, damit die Auswahl
unabhängig davon auflösbar ist, welche Spalte der Benutzer angeklickt hat —
läge sie nur an Spalte 0, wäre ein Klick auf den Kommentar wirkungslos.

ViewShareSplitEdit — Kurssprung-Prüfung und Reverse-Split-Hinweis
(13./14.08.2026):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_view_hasPriceJumpCheckButtonAndResultField` | "Prüfen"-Knopf und Ergebnisfeld | Beide per `objectName` gefunden (`btnCheckPriceJump`, `priceJumpResult`) |
| `test_view_hasReverseSplitHintButton` | "Hinweis Reverse-Split"-Knopf | Per `objectName` gefunden (`btnReverseSplitHint`), Text exakt, dauerhaft aktiv und nicht ausgeblendet |
| `test_view_pricesAdjustedCheckbox_isFindable` | "Kurshistorie"-Haken | Per `objectName` gefunden (`pricesAdjusted`) |
| `test_view_pricesAdjustedCheckbox_hasSameRowHeightAsOtherFields` | Feste Höhe wie alle anderen einzeiligen Felder | `minimumHeight() == maximumHeight() == 24` |
| `test_view_setPriceJumpHint_setsResultFieldText` | `setPriceJumpHint()` mit Text | Ergebnisfeld übernimmt den Text unverändert |
| `test_view_setPriceJumpHint_adoptedTone_usesGreenText` | `PriceJumpTone::Adopted` | Textfarbe `#388e3c` |
| `test_view_setPriceJumpHint_manualDecisionTone_usesRedText` | `PriceJumpTone::ManualDecisionNeeded` | Textfarbe `#d32f2f` |
| `test_view_setPricesAdjusted_checksCheckbox` | `setPricesAdjusted(true)` | `pricesAdjusted()` liefert true |
| `test_view_clearForm_clearsPriceJumpResult` | Nach `clearForm()` | Ergebnisfeld leer |
| `test_view_clearForm_resetsPriceJumpResultColor` | Eingefärbtes Ergebnis, danach `clearForm()` | Textfarbe wieder auf Ausgangswert |
| `test_view_loadSplit_clearsPriceJumpResult` | Anderen Split geladen | Ergebnis eines vorherigen Prüflaufs bleibt nicht stehen |
| `test_view_loadSplit_resetsPriceJumpResultColor` | Eingefärbtes Ergebnis, danach `loadSplit()` | Textfarbe wieder auf Ausgangswert |
| `test_view_priceJumpResult_hasFixedHeightRegardlessOfTextLength` | Kurzer und langer Ergebnistext | `minimumHeight() == maximumHeight()`, unverändert vor/nach `setPriceJumpHint()` |
| `test_view_priceJumpLabel_isTopAligned` | Label "Prüfung:" | Ausrichtung enthält `Qt::AlignTop` |
| `test_view_priceJumpButton_isTopAlignedInRow` | "Prüfen"-Knopf in seiner Zeile | Layout-Item-Ausrichtung enthält `Qt::AlignTop` |

@note `test_view_priceJumpResult_hasFixedHeightRegardlessOfTextLength`
prüft bewusst `minimumHeight()`/`maximumHeight()` statt `height()` — ohne
`show()` hinge Letzteres vom Zeitpunkt der Layout-Aktivierung ab, der Test
könnte bei einer versehentlich wieder textabhängigen Höhe zufällig grün
bleiben. Regressionstest für die ursprüngliche `QLabel`-Fassung, deren Höhe
je nach Textlänge wechselte und dadurch beim Prüfen/Reset alles darunter im
Dialog nach unten bzw. wieder nach oben springen liess.

@note `test_view_hasReverseSplitHintButton` prüft bewusst `isHidden()`
statt `isVisible()`: der Dialog wird in diesen headless Tests nie `show()`n,
`isVisible()` wäre also unabhängig vom Knopf-Code immer false.

---

#### tst_backupsettingsform — BackupSettingsForm (neu, 08.07.2026)

Executable: `tst_backupsettingsform`
Klasse unter Test: `BackupSettingsForm`, sowie die Backup-Sektion von `AppSettings`

@note Eigene Executable statt Erweiterung von `tst_mainwindow.cpp` — analog
`tst_buysform`/`tst_shareeditform` (siehe ARCHITECTURE.md, "Neue Forms
bekommen ihre eigene Test-Executable"). Deutlich schlanker als die anderen
Form-Tests: `BackupSettingsForm` braucht weder Datenbank noch `MainWindow`,
Compile-Abhängigkeiten sind nur `AppSettings.cpp` und `IconProvider.cpp`.
Alle Widgets tragen zu Testzwecken feste `objectName()`s (keine visuelle
Auswirkung), damit `findChild<T>(name)` eindeutig statt über Konstruktions-
Reihenfolge sucht — bei drei `QLineEdit`s und mehreren `QLabel`s im Dialog
wäre Positions-Suche fehleranfällig gewesen.

@note `AppSettings` ist ein Singleton — jeder Test, der Werte ändert, stellt
am Ende den ursprünglichen Wert wieder her (gleiches Muster wie
`test_loggerSettings_*`/`test_soundSettings_*` in `tst_mainwindow.cpp`).
Regressionstests für `createBackup()` selbst (Rotation, Präfix-Änderung,
`mkpath()`, Enable/Disable) bleiben in `TestBackupForm` (`tst_mainwindow.cpp`),
da `createBackup()` eine private Methode von `MainWindow` ist.

AppSettings — Backup-Sektion (reiner Speichern/Laden-Roundtrip):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_backupSettings_saveEnabled` | `backupEnabled` gespeichert und gelesen | Wert korrekt geladen |
| `test_backupSettings_saveMaxCount` | `backupMaxCount` gespeichert und gelesen | Wert korrekt geladen |
| `test_backupSettings_saveNamePrefix` | `backupNamePrefix` gespeichert und gelesen | Wert korrekt geladen |
| `test_backupSettings_saveDateFormat` | `backupDateFormat` gespeichert und gelesen | Wert korrekt geladen |
| `test_backupSettings_saveDirectory` | `backupDirectory` gespeichert und gelesen | Wert korrekt geladen |

Dialog — Konstruktion & Laden:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_dialog_constructsWithoutCrash` | Dialog öffnet ohne Absturz | Kein Absturz |
| `test_dialog_loadSettings_populatesEnabledCheckbox` | Checkbox nach `loadSettings()` | Checkbox-Zustand = `backupEnabled()` |
| `test_dialog_loadSettings_populatesPrefixAndDateFormat` | Präfix- und Datumsformat-Feld nach `loadSettings()` | Beide Felder = konfigurierte Werte |
| `test_dialog_loadSettings_populatesMaxCountFromKnownValue` | Anzahl-Combobox bei Wert aus der vordefinierten Liste (10) | `currentText()` = "10" |
| `test_dialog_loadSettings_populatesMaxCountFromCustomValue` | Anzahl-Combobox bei freiem Wert außerhalb der Liste (7) | `setCurrentText()`-Fallback greift, `currentText()` = "7" |

Dialog — Speichern:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_dialog_save_persistsAllFieldsToAppSettings` | Alle fünf Felder geändert + Speichern-Klick | `AppSettings` enthält alle fünf neuen Werte |
| `test_dialog_save_emptyPrefixFallsBackToDefault` | Präfix-Feld nur Leerzeichen + Speichern | `backupNamePrefix()` = "Backup" |
| `test_dialog_save_emptyDateFormatFallsBackToDefault` | Datumsformat-Feld leer + Speichern | `backupDateFormat()` = "yyyy_MM_dd_HH_mm_ss" |
| `test_dialog_save_invalidMaxCountFallsBackToFive` | Anzahl-Feld nicht-numerischer Text ("abc") + Speichern | `backupMaxCount()` = 5, nicht 0 |
| `test_dialog_cancel_doesNotPersistChanges` | Checkbox im Dialog geändert, dann Abbrechen-Klick | `AppSettings` unverändert |

Dateinamen-Vorschau:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_preview_updatesOnPrefixChange` | Vorschau reagiert live auf Präfix-Eingabe | Vorschautext beginnt mit neuem Präfix |
| `test_preview_containsPortfolioPlaceholder` | Vorschau enthält erkennbaren Platzhalter | Text enthält `<Portfolioname>` |
| `test_preview_emptyPrefixShowsDefaultInPreview` | Leeres Präfix-Feld → Vorschau zeigt Default | Vorschautext beginnt mit "Backup_" |

---

#### tst_traysettingsform — TraySettingsForm (neu, 03.08.2026)

Executable: `tst_traysettingsform`
Klasse unter Test: `TraySettingsForm`, sowie die Tray-Sektion von `AppSettings`

@note Eigene Executable statt Erweiterung von `tst_mainwindow.cpp`, analog
`tst_backupsettingsform` — braucht weder Datenbank noch `MainWindow`,
Compile-Abhängigkeiten sind nur `AppSettings.cpp` und `IconProvider.cpp`.
Die Checkbox trägt zu Testzwecken eine feste `objectName()`
(`chkTrayOnMinimizeEnabled`), keine visuelle Auswirkung.

@note `AppSettings` ist ein Singleton — `init()` setzt vor jedem Test
`trayOnMinimizeEnabled` explizit auf `false` zurück, gleiches Muster wie in
`tst_backupsettingsform`. Die Entscheidungslogik selbst
(`MainWindow::shouldMinimizeToTray()`) wird nicht hier, sondern in
`tst_mainwindow.cpp` getestet (siehe dort) — dieser Dialog testet nur
Laden/Speichern/Abbrechen der Einstellung.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_loadSettings_disabled_checkboxUnchecked` | Dialog öffnet bei deaktivierter Option | Checkbox unchecked |
| `test_loadSettings_enabled_checkboxChecked` | Dialog öffnet bei aktivierter Option | Checkbox checked |
| `test_save_checkedThenSave_persistsEnabled` | Checkbox aktiviert + Speichern-Klick | `AppSettings::trayOnMinimizeEnabled()` = true |
| `test_save_uncheckedThenSave_persistsDisabled` | Checkbox deaktiviert + Speichern-Klick | `AppSettings::trayOnMinimizeEnabled()` = false |
| `test_cancel_doesNotPersistChange` | Checkbox geändert, dann Abbrechen-Klick | `AppSettings` unverändert |

---

#### tst_apisettingsform — Dialog "API-Einstellungen" (neu, 12.12.2026, v1.35.0)

Executable: `tst_apisettingsform`
Klasse unter Test: `ApiSettingsForm`, dazu `ShareApiUrl::storeTemplate()`/`effectiveTemplate()` und die Vorlagen in `AppSettings`

@note Dritter Schritt der zentralen API-URL-Vorlagen (siehe ARCHITECTURE.md,
"Zentrale URL-Vorlagen und Kuerzel je Aktie"). Eigene Executable analog
`tst_traysettingsform` — kein `MainWindow`; die Datenbank (In-Memory) erst
seit v1.37.0 für die Gruppe "Ticker-Liste" (siehe unten). `initTestCase()`
lenkt `AppSettings` auf eine INI im `QTemporaryDir`, `init()` setzt
Schluessel und Vorlagen vor jedem Test zurueck. Die Felder tragen feste
`objectName()`s je Quelle (`keyEdit_Yahoo`, `urlEditDaily_Eodhd`,
`defaultButtonMarket_Yahoo`, `previewDaily_Eodhd`, `usageLabel_Eodhd`, ...).

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_opensOnRequestedTab` | Öffnen über Yahoo bzw. EODHD | passender Reiter; genau zwei Reiter (OnVista bewusst nicht) |
| `test_loadsKeysAndDefaultTemplates` | Schlüssel gesetzt, keine Abweichungen | Schlüssel im Feld, Standard-Vorlagen, "Speichern" aktiv |
| `test_loadsStoredCustomTemplate` | Abweichende Yahoo-Kurs-Vorlage gespeichert | Feld zeigt sie, Hinweis "angepasst" |
| `test_eodhdMarketPrice_isNotOffered` (erweitert 14.12.2026) | EODHD-Kurs | Feld gesperrt, leer, kein Fehler; "Standard" sichtbar, aber gesperrt; Statuszeile sichtbar mit "noch nicht unterstützt" |
| `test_invalidTemplate_showsErrorAndDisablesSave` (angepasst 14.12.2026) | EODHD-Tageswerte ohne `{VON}`, dann wieder Standard | Statuszeile `statusDaily_Eodhd` rot (`logColorAt(3)`, wie negative Zahlen im Grid) mit `{VON}`, Feldrahmen in derselben Farbe, bzw. grün (`logColorAt(5)`) "Vorlage in Ordnung."; "Speichern" gesperrt bzw. wieder aktiv |
| `test_errorOnOtherTab_alsoDisablesSave` | Fehler auf dem nicht sichtbaren Reiter | "Speichern" gesperrt |
| `test_keyTextInTemplate_isRefused` | Schlüssel-Text steht in der Vorlage | Fehler "API-Schlüssel" |
| `test_defaultButton_restoresBuiltInTemplate` | Knopf "Standard" | erst gesperrt, nach Änderung aktiv, stellt den Standard her |
| `test_preview_usesSampleSymbol` | Beispiel-Kürzel `MSF.XETRA` | Vorschau `…/MSF.XETRA?fmt=json&from=<heute − 1 Jahr>&api_token=***` |
| `test_preview_neverShowsRealKey` (**13.12.2026**) | Schlüssel für EODHD und Yahoo gesetzt | EODHD-Vorschau endet auf `&api_token=***`, ohne echten Schlüssel; Yahoo-Vorschau ohne Schlüssel, Tooltip nennt `X-API-KEY` |
| `test_usageLabel_countsAndUnknown` | ohne und mit Portfolio | "Kein Portfolio geöffnet …" bzw. exakter Text "Genutzt von: …" je Quelle |
| `test_save_writesKeysAndOnlyDeviations` | Schlüssel und Yahoo-Kurs-Vorlage geändert, Speichern | Schlüssel gespeichert, nur die geänderte Vorlage in der INI, `effectiveTemplate()` liefert sie |
| `test_save_backToDefault_removesIniEntry` | gespeicherte Abweichung, "Standard", Speichern | Eintrag aus der INI entfernt |
| `test_cancel_changesNothing` | Schlüssel geändert, Abbrechen | Einstellungen unverändert |

Gruppe "Ticker-Liste" im Reiter EODHD (v1.37.0). Seitdem braucht das
Ziel die Datenbank (In-Memory), den Parser und den
FakeNetworkAccessManager; `init()` schliesst eine offene Datenbank und
setzt die Warnschwelle auf 200 zurueck.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_tickerPanel_onlyInEodhdTab` | Dialog öffnen | Gruppe `groupTickerList` nur im Reiter EODHD |
| `test_tickerPanel_withoutPortfolio_onlyQuotaAndThreshold` | ohne Portfolio, mit Schlüssel | "Kein Portfolio geöffnet", Übersicht und Lauf-Knöpfe gesperrt, Warnschwelle nutzbar; ohne `startEodhdServices()` keine Abfrage |
| `test_tickerPanel_withoutKey_saysSo` | ohne Schlüssel, dann eintippen | Hinweis "Kein EODHD-Schlüssel", verschwindet mit dem eingetippten Schlüssel |
| `test_threshold_savedWithSave_onlyDeviation` | Warnschwelle 1000 bzw. zurück auf 200, Speichern | Wert in AppSettings und INI; 200 entfernt den Eintrag |
| `test_threshold_notSavedOnCancel` | Warnschwelle geändert, Abbrechen | bleibt 200 |
| `test_quota_colorFollowsThreshold` | Tag verbraucht, 150 Zusatz | Text "EODHD-Status: 20 von 20 …", rot bei Schwelle 200, orange bei Schwelle 100, nur eine Anfrage |
| `test_overview_showsPortfolio` | drei Aktien (ohne ISIN, nie gesucht, Ticker weg) | drei Zeilen, Zählung und Zusammenfassung; seit v1.40.0 hat die Aktie ohne ISIN einen Kauf (Bestand), sonst würde sie nicht gezählt |
| `test_overview_withoutHolding_isinNotRequired_rowStays` (v1.40.0) | komplett verkauftes und nie gekauftes Papier, beide ohne ISIN | zwei Zeilen mit "keine ISIN (kein Bestand)", `withoutIsin` 0, `withoutIsinNotHeld` 2, Zusammenfassung nennt sie |
| `test_runOpen_searchesOpenIsins_blocksClosingWhileRunning` | "Offene aktualisieren" über das Fake-Netz | während des Laufs "Speichern"/"Abbrechen" gesperrt, `reject()` schließt nicht; danach Ergebniszeile, Ticker gespeichert, nichts mehr offen; 4 Anfragen (Status, 2 Suchen, Status) |
| `test_runWithoutServices_isRefused` | Lauf ohne `startEodhdServices()` | kein Lauf |

Ticker im Grid wählen und Börsenliste (v1.39.0). `init()` entfernt die
Datei eodhd-exchanges.json neben der Test-INI; das Ziel kompiliert dafür
ExchangeCatalog, EodhdExchangeListQuery und OwnMessageBox mit.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_grid_selectableOnlyForEodhdWithSymbol` | ETF (EODHD mit Kürzel), SAP (EODHD ohne Kürzel), Aktie ohne ISIN | ETF wählbar und sortiert mit Tooltip, SAP nur Ansicht ("1 Ticker"), ohne ISIN keine Liste |
| `test_grid_choose_confirmYes_switchesShare` | anderen Ticker wählen, "Ja" | "alt → neu" im Grid, Frage nennt die Änderung, Aktie umgestellt, Zeile fürs Status-Log |
| `test_grid_choose_confirmNo_savesNothing` | anderen Ticker wählen, "Nein" | Dialog bleibt offen, weder Ticker noch Warnschwelle gespeichert, Auswahl bleibt offen |
| `test_grid_chooseStoredAgain_removesPending` | hin und zurück wählen | keine offene Änderung |
| `test_exchangeList_buttonLoadsAndShowsNames` | "Börsenliste laden" ohne Portfolio | Knopf erst nach `startEodhdServices()`, Datei geschrieben, Anzeige und Zeile fürs Status-Log |

---

#### tst_sharedetailsform — ShareDetailsForm (Depotwert 09.07., Marktwert 10.07., Gewinne/Verluste-/Dividenden-/Kosten-Tabs 13.07.2026)

Executable: `tst_sharedetailsform`
Klasse unter Test: `PresenterShareDetails`

@note Deckt "Komplette Depotbewertung" **und** "Komplette Marktbewertung" ab
(siehe ARCHITECTURE.md, "ShareDetailsForm-Details"). Der Aktien-Chart-Tab
selbst ist seit 12.07.2026 implementiert — seine Tests liegen in einer
eigenen Executable, `tst_chartform` (siehe eigener Abschnitt unten), analog
zur Trennung von `tst_sharedetailsform`/`tst_shareeditform`. Die
Gewinne/Verluste-, Dividenden- und Kosten-Tabs sind seit 13.07.2026
implementiert (siehe ARCHITECTURE.md, "OverviewTabWidget-Details") — auf
Presenter-Ebene (reines Durchreichen der drei neuen
`IModelShareDetails::load*()`-Methoden an `IViewShareDetails::populate*()`)
durch zwei Tests unten abgedeckt. **Nicht** abgedeckt: `DocumentPreviewPanel`
selbst (kein eigenes Test-Target, siehe ARCHITECTURE.md,
"Erledigt / Archiv") — insbesondere die Existenzprüfung in
`DocumentPreviewPanel::showDocument()` ist bislang durch nichts abgesichert.
`OverviewTabWidget` hat seit 14.07.2026 einen fixierten Übersicht-Tab (zwei
`QTabBar`s + `QStackedWidget` statt einem `QTabWidget`, siehe
ARCHITECTURE.md, "OverviewTabWidget-Details") sowie zwei nachgezogene
Bugfixes (Klick-Erkennung über `tabBarClicked` statt `currentChanged`,
dauerhaft fette Spaltenköpfe) — alles abgedeckt durch das eigene
Test-Target `tst_overviewtabwidget` (siehe eigener Abschnitt unten).
`ViewShareDetails::onMainTabChanged()` (Reset auf Jahresübersicht bei
äußerem Tab-Wechsel) ist durch `test_mainTabChanged_resetsOverviewTabsToUebersicht`
in `tst_mainwindow.cpp` abgedeckt (siehe "tests/forms/ — MainWindow" unten).
Der Gewinne/Verluste-Tab existiert seit 14.07.2026 in beiden Modi
(brokeragefrei im Marktwert-Modus, siehe ARCHITECTURE.md, "Marktwert- vs.
Depotwert-Modus") — auf Presenter-Ebene durch
`test_loadAndDisplay_marketMode_populatesOnlyGewinneVerluste` abgedeckt, auf
View-Ebene (Tab-Struktur je Modus) durch `test_marketMode_
hasOnlyGewinneVerlusteOverviewTab`/`test_depotwertMode_
hasAllThreeOverviewTabs` und (tatsächliche brokeragefreie vs. Final-Werte,
über echte DB-Daten statt Fakes) durch `test_marketMode_
gewinneVerlusteTab_usesBrokerageFreeValues`, alle drei in
`tst_mainwindow.cpp`.

@note **Entdeckter und behobener Folgefehler (15.07.2026):** Der letztgenannte
Test schlug beim ersten Durchlauf fehl (490,00 € erwartet, 500,00 € erhalten)
— nicht wegen der Marktwert/Depotwert-Umschaltung selbst, sondern wegen eines
unabhängigen, vorbestehenden Bugs in `ModelSaleEdit::addSale()` (fehlender
Brokerage-Vorwärts-Link `sales.brokerage_guid`, siehe ARCHITECTURE.md,
"SalesForm-Details"). Drei Tests decken den Fix ab: `test_modelSaleEdit_
addSale_success` (erweitert), `test_modelSaleEdit_addSale_
linksBrokerageForwardReference` (neu) und `test_modelSaleEdit_updateSale_
createsBrokerageIfMissing` (erweitert) — alle in `tst_mainwindow.cpp`, siehe
Tabelle unten.

@note Wie schon beim vorherigen Anlauf: **weder** Datenbank **noch**
`QWidget` **noch** `ShareCalculator` werden instanziiert.
`PresenterShareDetails` kennt View und Model ausschließlich über
`IViewShareDetails`/`IModelShareDetails` — `FakeModelShareDetails::
computeShareValues()` liefert ein von Hand befülltes `ShareValues`
zurück, `FakeViewShareDetails` speichert die drei `CalculationRows`-Listen
(`gesamtRows`/`vortagRows`/`aktuelleRows`) nur zwischen. Ein
`findRow(rows, label)`-Helfer sucht Zeilen über ihr (übersetztes) Label,
statt sich auf feste Index-Positionen zu verlassen. Seit 13.07.2026 zusätzlich:
`FakeModelShareDetails` hat `sales`/`dividends`/`brokerages`-Member (je
`QList<SaleObject>`/`QList<DividendObject>`/`QList<BrokerageObject>`,
manuell befüllbar), `FakeViewShareDetails` speichert die drei per
`populateGewinneVerluste()`/`populateDividenden()`/`populateKosten()`
übergebenen Listen in `saleRows`/`dividendRows`/`brokerageRows` sowie je ein
`gewinneVerlusteCalled`/`dividendenCalled`/`kostenCalled`-Flag — getrennt von
den Listen selbst, damit Tests "gar nicht aufgerufen" (Marktwert-Modus) von
"mit leerer Liste aufgerufen" unterscheiden können.

Seit 11.08.2026 (Aktiensplit-Behandlung, Phase 3c) hat `FakeModelShareDetails`
zusätzlich einen `splits`-Member und implementiert `loadSplits()`;
`FakeViewShareDetails` legt die per `populateGewinneVerluste()`/
`populateDividenden()` übergebenen Splits getrennt je Tab in
`gewinneVerlusteSplits`/`dividendenSplits` ab. Damit prüfbar, dass der
Presenter die Splits an beide Tabs durchreicht und im Marktwert-Modus nur an
Gewinne/Verluste (dort existiert der Dividenden-Tab nicht).

@note `tst_sharedetailsform` brauchte dafür `ShareSplitObject.cpp` neu in
seiner Quellenliste in `tests/forms/CMakeLists.txt` — die Fakes konstruieren
echte `ShareSplitObject`-Instanzen. `ShareSplitAdjuster.cpp`/
`ShareSplitHint.cpp` bleiben bewusst draussen: Umrechnung und Marker-Texte
liegen in der View, die hier Fake ist. Das Target bleibt damit das
schlankste im Projekt (keine Widgets, keine Datenbank).

PresenterShareDetails — Split-Übergabe (Phase 3c, 11.08.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_loadAndDisplay_depotwertMode_passesSplitsToGewinneVerlusteAndDividenden` | Depotwert-Modus mit einem 20:1-Split | Beide Tabs erhalten die Splitliste |
| `test_loadAndDisplay_marketValueMode_passesSplitsToGewinneVerluste` | Marktwert-Modus | Gewinne/Verluste erhält die Splits, Dividenden-Tab wird gar nicht aufgerufen |
| `test_loadAndDisplay_withoutSplits_passesEmptySplitList` | Aktie ohne Splits | Leere Liste statt Sonderbehandlung |

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_loadAndDisplay_shareNotFound_showsErrorAndCloses` | Unbekannte GUID | `loadAndDisplay()` liefert `false`, `showError()`/`closeDialog()` aufgerufen, keine Boxen befüllt |
| `test_loadAndDisplay_validShare_setsHeaderAndStatusLine` | Gültige Aktie, kein Internet-Update | Fenstertitel = Aktienname, StatusLine enthält "noch nicht aktualisiert" und "Aktie" |
| `test_loadAndDisplay_lastInternetUpdateSet_appearsInStatusLine` | ISO-8601-Eingabe (`"2026-07-09T20:34:00"`, wie in der DB gespeichert) | StatusLine enthält den über `QLocale::ShortFormat` formatierten Wert, **nicht** den rohen ISO-String; enthält "Fonds" |
| `test_loadAndDisplay_malformedInternetUpdate_fallsBackToRawString` | Nicht als ISO 8601 parsbarer String | StatusLine zeigt den Rohwert (Fallback statt Verschwinden) |
| `test_loadAndDisplay_lastPriceUpdateSet_appearsInWebsiteUpdateLine` | ISO-8601-Eingabe (`"2026-07-10T11:53:00"`) | "Letzte Website-Aktualisierung"-Zeile enthält den lokal formatierten Wert, nicht den rohen ISO-String |
| `test_loadAndDisplay_noPriceUpdate_websiteUpdateLineShowsPlaceholder` | `lastPriceUpdate()` leer | "Letzte Website-Aktualisierung"-Zeile zeigt "noch nicht aktualisiert" |
| `test_loadAndDisplay_gesamtBox_mapsShareValuesFieldsDirectly` | `ShareValues` mit den Depotwert-Screenshot-Werten (40 Stk., 484,40€, ...) | "Aktueller Bestandswert"/"Verkäufe"/"Alle Einzahlungen"/"Gewinn / Verlust (gesamt)"/"Entwicklung" exakt wie im Screenshot, Farbe grün, `emphasize` auf "="-Zeilen |
| `test_loadAndDisplay_gesamtBox_negativeProfitLoss_setsRedColor` | `completeProfitLoss < 0` | Farbe = `Qt::red` |
| `test_loadAndDisplay_vortagBox_computesProfitLossFromVolumeTimesDiff` | `volume=40`, `prevDayDiff=41,90` | "Gewinn / Verlust" = 1676,00€ (40×41,90, exakt wie Screenshot), Farbe grün |
| `test_loadAndDisplay_vortagBox_negativeDiff_setsRedColor` | `prevDayDiff < 0` | Farbe = `Qt::red`, Produkt korrekt negativ |
| `test_loadAndDisplay_aktuelleBox_depotMode_showsHeldPositionOnly` (ersetzt 25.10.2026 `..._sumAddsCurValueDividendAndSaleProfitLoss`) | Rechenbeispiel b aus ARCHITECTURE.md, 80 Stück gehalten, dazu Dividenden und Verkaufsgewinn | 6 Zeilen; "Einzahlungen (Bestand)" = `purchaseValueFinal` (3.899,98), "Gewinn / Verlust (aktuell)" = `profitLossFinal` (19.608,02, grün), "Entwicklung" 502,77 %; keine Zeilen "Dividenden", "Gewinn / Verlust (Verkäufe)", "Summe" (Entscheidung 3) |
| `test_loadAndDisplay_aktuelleBox_fullySold_showsZero` | Rechenbeispiel a, vollständig verkauft, beide Modi | Bestandswert und "Gewinn / Verlust (aktuell)" je 0,00, egal wie hoch Verkaufsgewinn und Dividenden sind |
| `test_loadAndDisplay_marketMode_setsTabTitle` | `marketValueMode = true` | Tab-Titel = "Komplette Marktbewertung" |
| `test_loadAndDisplay_depotwertMode_setsTabTitle` | `marketValueMode = false` (Default) — Regression | Tab-Titel = "Komplette Depotbewertung" |
| `test_loadAndDisplay_marketMode_gesamtBox_matchesScreenshotValues` | `ShareValues` mit den echten Marktwert-Screenshot-Werten (AGIF-Allianz, 168,50796 Stk.) | "Verkäufe"/"Summe"/"Alle Einzahlungen"/"Gewinn / Verlust (gesamt)"/"Entwicklung" exakt wie im Screenshot; "Dividenden" = "-", Farbe `Qt::gray`. Seit 25.10.2026 liest die Box `completeCurValueMarket`/`completeProfitLossMarket`/`completeProfitPctMarket` direkt, die Fixture setzt sie |
| `test_loadAndDisplay_marketMode_aktuelleBox_showsHeldPositionOnly` (ersetzt 25.10.2026 `..._matchesScreenshotValues`) | Rechenbeispiel b, Marktwert-Sicht | "Einzahlungen (Bestand)" = `purchaseValue` (3.887,60), "Gewinn / Verlust (aktuell)" = `profitLoss` (19.620,40), "Entwicklung" 504,69 %; keine Dividenden-, Verkaufs- und Summenzeile |
| `test_loadAndDisplay_marketMode_vortagBox_unaffectedByMode` | Gleiche Fixture, Marktwert-Modus | "Gewinn / Verlust" = 53,59€ (168,50796×0,318, exakt wie im Screenshot) — bestätigt, dass die Vortag-Box modus-unabhängig ist |
| `test_loadAndDisplay_marketMode_populatesOnlyGewinneVerluste` (ergänzt 14.07.2026, ersetzt `..._doesNotPopulateNewTabs`) | `marketValueMode = true`, Model liefert 2 Sales/1 Dividend/3 Brokerages | `gewinneVerlusteCalled = true`, `saleRows.size() == 2`; `dividendenCalled`/`kostenCalled` bleiben `false`, `dividendRows`/`brokerageRows` bleiben leer — Gewinne/Verluste existiert seit 14.07.2026 in beiden Modi, Dividenden/Kosten bleiben Depotwert-only (siehe ARCHITECTURE.md, "Marktwert- vs. Depotwert-Modus") |
| `test_loadAndDisplay_depotwertMode_populatesKaeufeWithMatchingBrokerages` (**19.11.2026**) | Zwei Käufe, nur der zweite hat einen Kosteneintrag (über `buyGuid`), ein Split | `populateKaeufe()` aufgerufen; Käufe und Kosten-Liste gleich lang (2), erster Eintrag ungültig, zweiter `kb2`; Splits durchgereicht |
| `test_loadAndDisplay_marketMode_alsoPopulatesKaeufe` (**19.11.2026**) | Marktwert-Modus, ein Kauf | `populateKaeufe()` auch hier aufgerufen, Dividenden weiterhin nicht |
| `test_loadAndDisplay_depotwertMode_populatesGewinneVerlusteDividendenKosten` | `marketValueMode = false` (Default), gleiche Fixture | Alle drei `*Called`-Flags `true`, `saleRows.size() == 2`/`dividendRows.size() == 1`/`brokerageRows.size() == 3` — reines Durchreichen der Model-Listen, keine Presenter-Logik |

**"Aktie sollte aktualisiert werden!"-Warnzeile (ergänzt 30.07.2026)** —
`previousBusinessDay()`/`needsUpdateWarning()` sind `public static` und
werden direkt mit festen Datums-/Enum-Kombinationen getestet (feste
Referenzwoche 03.–09.08.2026, Montag–Sonntag), unabhängig von
`QDate::currentDate()`:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_previousBusinessDay_monday_returnsPreviousFriday` | Montag 03.08.2026 | Ergebnis = Freitag 31.07.2026 (überspringt das ganze Wochenende) |
| `test_previousBusinessDay_tuesday_returnsMonday` | Dienstag 04.08.2026 | Ergebnis = Montag 03.08.2026 |
| `test_previousBusinessDay_wednesday_returnsTuesday` | Mittwoch 05.08.2026 | Ergebnis = Dienstag 04.08.2026 |
| `test_previousBusinessDay_thursday_returnsWednesday` | Donnerstag 06.08.2026 | Ergebnis = Mittwoch 05.08.2026 |
| `test_previousBusinessDay_friday_returnsThursday` | Freitag 07.08.2026 | Ergebnis = Donnerstag 06.08.2026 |
| `test_previousBusinessDay_saturday_returnsFriday` | Samstag 08.08.2026 | Ergebnis = Freitag 07.08.2026 |
| `test_previousBusinessDay_sunday_returnsFriday` | Sonntag 09.08.2026 | Ergebnis = Freitag 07.08.2026 (überspringt Samstag) |
| `test_needsUpdateWarning_marketPriceOnly_neverWarns` | `ShareUpdateType::MarketPrice`, sowohl ungültiges als auch weit zurückliegendes Datum | `false` in beiden Fällen — bewusste Einstellung, kein Datenproblem |
| `test_needsUpdateWarning_none_neverWarns` | `ShareUpdateType::None`, ungültiges Datum | `false` |
| `test_needsUpdateWarning_dailyValues_noData_warns` | `ShareUpdateType::DailyValues`, ungültiges Datum (keine Tageswerte vorhanden) | `true` |
| `test_needsUpdateWarning_both_noData_warns` | `ShareUpdateType::Both`, ungültiges Datum | `true` |
| `test_needsUpdateWarning_dataExactlyOnPreviousBusinessDay_noWarning` | Heute = Dienstag 04.08.2026, Tageswert genau vom Montag 03.08.2026 (letzter Werktag) | `false` — Grenzfall `>=`, nicht `>` |
| `test_needsUpdateWarning_dataOneBusinessDayOlderThanThreshold_warns` | Gleiches "heute", Tageswert vom Freitag 31.07.2026 (einen Werktag zu alt) | `true` |
| `test_needsUpdateWarning_dataFromToday_noWarning` | Tageswert vom selben Tag wie "heute" | `false` |
| `test_loadAndDisplay_dailyValuesUpdateType_noData_setsUpdateWarningText` | `updateType = DailyValues`, keine Tageswerte (`latestDailyValueDateResult` bleibt ungültig) | `view.updateWarning` enthält exakt "Aktie sollte aktualisiert werden! Daten sind evtl. nicht auf dem aktuellen Stand." |
| `test_loadAndDisplay_marketPriceOnlyUpdateType_noWarningRegardlessOfData` | `updateType = MarketPrice`, keine Tageswerte | `view.updateWarning` bleibt leer |
| `test_loadAndDisplay_dailyValuesUpdateType_freshData_noWarning` | `updateType = Both`, `latestDailyValueDateResult = QDate::currentDate()` | `view.updateWarning` bleibt leer — deterministisch unabhängig vom tatsächlichen Testdatum, da "heute" nie älter als der letzte Werktag vor "heute" sein kann |

@note **`lastInternetUpdate()`-Zweig (erledigt 09.07.2026):** `ShareObject`
besitzt `setLastInternetUpdate(const QString&)` — der zuvor als offen
markierte Test ist jetzt oben in der Tabelle enthalten.

@note **`setWebsiteUpdateLine()`/`lastPriceUpdate()` (erledigt 10.07.2026):**
Von Nessie bestätigt — "Letzte Website-Aktualisierung" ist der Zeitpunkt der
letzten Marktwert-/Kurs-Aktualisierung, `lastPriceUpdate()` ist damit das
richtige Feld. Zwei Tests oben decken den gesetzten und den leeren Fall ab.

@note **Länderschema-Bugfix (11.07.2026):** `lastInternetUpdate()`/
`lastPriceUpdate()` lieferten den rohen ISO-8601-String statt eines
länderschema-formatierten Werts (z. B. `"2026-07-11T00:45:00"` statt
`"11.07.2026 00:45"`) — Nessie ist das im Dialog aufgefallen. Behoben über
einen `formatDateTime()`-Helfer (`QLocale().toString(dt, QLocale::ShortFormat)`,
gleiche Konvention wie `BuyObject::dateAsStr()` usw.). Drei Tests oben decken
den formatierten Normalfall sowie den Fallback bei nicht-ISO-Strings ab.

@note **`tst_mainwindow.cpp` (erledigt 09.07.2026):** Drei Tests decken
`ViewShareDetails`/`onPortfolioRowDoubleClicked()` auf MainWindow-Seite ab —
siehe eigener Abschnitt weiter unten unter "tests/forms/ — MainWindow" bzw.
direkt in `tst_mainwindow.cpp` (Suchbegriff `onPortfolioRowDoubleClicked`/
`shareDetailsDialog`):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_onPortfolioRowDoubleClicked_nullItem_doesNotCrash` | Doppelklick-Slot mit `item == nullptr` | Kein Absturz |
| `test_onPortfolioRowDoubleClicked_emptyGuid_doesNotCrash` | Zeile mit geleerter GUID (Qt::UserRole) | Kein Absturz, kein modaler Dialog |
| `test_shareDetailsDialog_validShare_constructsAndShowsCloseButtonText` | `ViewShareDetails` direkt konstruiert (kein `exec()`, analog `test_shareAddDialog_canBeConstructed`) | `hasValidShare()` = true, Fenstertitel = Aktienname, Close-Button-Text = "Schließen" (Regressionstest für den qtbase-Übersetzungs-Bugfix vom 09.07.2026) |
| `test_mainTabChanged_resetsOverviewTabsToUebersicht` (ergänzt 14.07.2026) | Zwei `insertTestBuy()`-Aufrufe in verschiedenen Jahren (erzeugen je einen Brokerage-Eintrag, siehe `insertTestBuy()`) befüllen den Kosten-Tab mit zwei Jahres-Tabs; ein Jahres-Tab wird ausgewählt, dann das äußere `m_tabs` gewechselt | Das (seit 19.11.2026 über `overviewTabByGroupTitle("Kosten")`, vorher über `count() > 1` identifizierte) Kosten-`OverviewTabWidget` springt bei jedem Wechsel des äußeren Tabs zurück auf `currentIndex() == 0` (Übersicht) — Regressionstest für `ViewShareDetails::onMainTabChanged()`, siehe ARCHITECTURE.md, "OverviewTabWidget-Details" |
| `test_shareDetailsGewinneVerluste_tabChange_selectsFirstRowInJahresTab` (ergänzt 19.07.2026) | Verkauf mit einem Jahr (2024) angelegt, Gewinne/Verluste-`OverviewTabWidget` per `overviewTabByGroupTitle()` gefunden, `setCurrentIndex(1)` (2024-Jahres-Tab) | `ViewShareDetails::wireOverviewTab()` selektiert automatisch Zeile 0 — `tbl->selectedItems()` nicht leer, `tbl->currentRow()` = 0 |
| `test_shareDetailsGewinneVerluste_rowClick_emitsRowActivatedWithDocumentPath` (ergänzt 19.07.2026) | Verkauf mit Dokumentpfad angelegt, Klick auf eine Spalte (nicht die Dokument-Spalte) der Jahres-Tab-Zeile | `OverviewTabWidget::rowActivatedWithDocument` feuert 1× mit dem korrekten Dokumentpfad — Regressionstest für den ersetzten Doppelklick-Mechanismus |
| `test_shareDetailsGewinneVerluste_tabChange_backToUebersicht_clearsSelection` (ergänzt 19.07.2026) | Kosten-`OverviewTabWidget`: Jahres-Tab ausgewählt (Zeile automatisch selektiert), dann zurück zur Übersicht (`setCurrentIndex(0)`) | Jahres-Tab-Selektion ist danach leer (`tbl->selectedItems().isEmpty()`) |
| `test_marketMode_hasOnlyGewinneVerlusteOverviewTab` (ergänzt 14.07.2026, angepasst 19.11.2026) | `ViewShareDetails` im Marktwert-Modus konstruiert | Äußerer Tab-Titel "Gewinne/Verluste" vorhanden, "Dividenden"/"Kosten" nicht; seit v1.32.0 zwei `OverviewTabWidget`-Instanzen (Gewinne/Verluste, Käufe) |
| `test_depotwertMode_hasAllThreeOverviewTabs` (ergänzt 14.07.2026, Regression, angepasst 19.11.2026) | `ViewShareDetails` im Depotwert-Modus (Default) konstruiert | Alle drei äußeren Tab-Titel vorhanden; seit v1.32.0 vier `OverviewTabWidget`-Instanzen (mit Käufe) |
| `test_shareDetails_kaeufeTabFollowsGewinneVerluste_bothModes` (**19.11.2026**) | Beide Modi | Depotwert: 6 Tabs, an Index 2 bis 5 Gewinne / Verluste, Käufe, Dividenden, Kosten; Marktwert: 4 Tabs, Käufe an Index 3 |
| `test_kaeufeTab_depotWithFees_marketWithoutFees` (**19.11.2026**) | Ein Kauf 10 × 100,00 € mit 9,90 € Gebühren | Depotwert: Übersicht und Jahres-Tab Einzahlung 1.009,90 €, Gebühren 9,90 €; Marktwert: Einzahlung 1.000,00 €, Gebühren "-" |
| `test_marketMode_gewinneVerlusteTab_usesBrokerageFreeValues` (ergänzt 14.07.2026, deckte am 15.07.2026 einen unabhängigen `ModelSaleEdit::addSale()`-Bug auf, s.u.) | Ein Verkauf (5 Stk. à 100,00 €) mit eigener Provision (10,00 €) und seit 25.10.2026 20,00 € Kapitalertragsteuer, über `ModelSaleEdit::addSale()` real in die DB eingefügt; Gewinne/Verluste-`OverviewTabWidget` per `overviewTabByGroupTitle()`-Helfer (QGroupBox-Titel statt Index) gefunden | Depotwert-Modus zeigt "Auszahlung" = 470,00 € (500,00 € − 10,00 € Provision − 20,00 € Steuer, über `payoutBrokerageReduction()`); Marktwert-Modus zeigt 500,00 € (rein Kurs, seit 25.10.2026 über `saleValue()`, vorher `payout()` ohne Steuerfall) — für **dieselben** DB-Daten, direkter Beleg für die `market ? ... : ...`-Umschaltung in `ViewShareDetails::populateGewinneVerluste()` |
| `test_modelSaleEdit_addSale_success` (erweitert 15.07.2026) | Verkauf mit Provision 9,90 € über `addSale()` gespeichert | Zusätzlich zu `orderNumber()`: `loaded.first().provision() == 9.90` nach `loadSales()` — Regression für den Brokerage-Vorwärts-Link-Bugfix (s.u.) |
| `test_modelSaleEdit_addSale_linksBrokerageForwardReference` (ergänzt 15.07.2026) | Verkauf ohne Kauf-Anteil, Provision 10,00 € | `payoutBrokerageReduction()` nach `loadSales()` = 490,00 € (nicht 500,00 €, wie vor dem Fix); `loadBrokerage()` (Rückwärts-Link) weiterhin unverändert korrekt |
| `test_modelSaleEdit_updateSale_createsBrokerageIfMissing` (erweitert 15.07.2026) | Provision 15,00 € beim `updateSale()`-Aufruf, der einen fehlenden Brokerage-Eintrag neu anlegt | Zusätzlich zu `loadBrokerage().provision() == 15.0`: `loadSales()` liefert dieselbe Provision — Regression für denselben Bugfix im `updateSale()`-"Brokerage neu anlegen"-Zweig |

Wie `SaleRepository` die Kosten eines Verkaufs lädt, prüfen seit v1.42.3
(30.12.2026) drei Tests in `tests/repositories/tst_salerepository.cpp`; sie
ersetzen `test_updateBrokerageGuid`:

| Test | Prüft |
| ---- | ----- |
| `test_costs_comeFromBrokerageSaleGuid` | nur `brokerage.sale_guid` gesetzt: Kosten zählen; nur `sales.brokerage_guid` gesetzt: gespeichert, aber nicht gerechnet |
| `test_costs_severalEntriesPerSale_areSummedOnce` | zwei Einträge werden addiert, der Verkauf kommt nur einmal zurück |
| `test_costs_entryWithBuyAndSale_belongsToBuy` | Eintrag mit Kauf und Verkauf zählt beim Verkauf nicht |

@note **Mausrad-Steuerung der "Anzahl" (ergänzt 12.07.2026):** Da
`ViewChart` (anders als `PresenterChart`) echte `QWidget`s und Qt-Charts
instanziiert, lebt der Regressionstest dafür in `tst_mainwindow.cpp`
(kompiliert `ViewShareDetails.cpp` → `ViewChart.h` ohnehin bereits, siehe
"Abhängigkeiten" unten), nicht in `tst_chartform` — analog zur Trennung
zwischen View- und Presenter-Tests bei den übrigen Formularen.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_chartWheel_overCountSpinAndChartView_changesIntervalCountAndRefreshes` | Ein `QWheelEvent` (positives `angleDelta().y()`) wird per `QCoreApplication::sendEvent()` erst an `countSpin` (ohne vorherigen Fokus-Aufbau) und dann an `chartView`-Viewport geschickt | Beide Wege erhöhen `intervalCount()` (`m_countSpin->value()`) um 1 und lösen über die bestehende `valueChanged()`-Verbindung einen Refresh aus (Chart-Daten ändern sich sichtbar, z. B. via `findChild<QSpinBox*>("countSpin")->value()`) |

Bewusst weiterhin **nicht** getestet: der "gültige GUID → `dlg.exec()`"-Pfad
in `onPortfolioRowDoubleClicked()` selbst — ein echter modaler `QDialog::exec()`
würde den (headless) Testlauf blockieren, exakt dieselbe Konvention wie bei
`onEditShare()`/`onDeleteShare()` in derselben Datei.

@note **`onPortfolioRowRightClicked()`/`ChartPopup` (ergänzt 31.07.2026,
Feature "ChartPopup — Rechtsklick-Popup-Chart", siehe ARCHITECTURE.md):**
Gleiche Guard-only-Konvention wie bei `onPortfolioRowDoubleClicked()` oben,
mit einer wichtigen Abweichung: `ChartPopup::showAt()` ruft `show()`, nicht
`exec()` — nicht-blockierend. Der "gültige GUID"-Pfad ist deshalb **nicht**
über ein blockierendes Dialogproblem ausgeschlossen; er wird stattdessen
bewusst über eine direkte `ChartPopup`-Konstruktion (ohne `show()`/`showAt()`)
abgedeckt, um von echtem On-Screen-Fenster-/Cursor-Verhalten im headless
Testlauf unabhängig zu bleiben.

Wichtig für die beiden Guard-Tests: `onPortfolioRowRightClicked()` ermittelt
die auslösende Tabelle über `sender()` (siehe ARCHITECTURE.md,
"MainWindow-Verdrahtung" im ChartPopup-Abschnitt) — ein direkter
`QMetaObject::invokeMethod()`-Aufruf auf den Slot (wie bei den
`onPortfolioRowDoubleClicked()`-Tests oben) würde `sender() == nullptr`
liefern und jeden Guard trivial bestehen lassen, ohne die
`itemAt()`/GUID-Logik tatsächlich zu prüfen. Die Tests rufen daher das
generierte Signal direkt auf (`tbl->customContextMenuRequested(pos)`), was
eine echte Emission mit korrekt gesetztem `sender()` auslöst.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_onPortfolioRowRightClicked_noItemAtPos_doesNotCrash` | `customContextMenuRequested(QPoint(5,5))` auf der leeren Datentabelle (0 Zeilen) | Kein Absturz, kein Popup |
| `test_onPortfolioRowRightClicked_emptyGuid_doesNotCrash` | Zeile mit geleerter GUID (Qt::UserRole), Signal auf die reale Zeilenposition (`visualItemRect(item).center()`) emittiert | Kein Absturz, kein Popup |
| `test_chartPopup_validShare_constructsWithChartChild` (erweitert 31.07.2026 um die Überschriften-Prüfung) | `ChartPopup` direkt konstruiert (kein `show()`/`showAt()`) | `findChild<ViewChart*>("ViewChart")` nicht null; dessen `findChild<QGroupBox*>("selektionBox")` ist `isHidden() == true` (Compact-Modus, siehe ARCHITECTURE.md); `findChild<QLabel*>("chartPopupHeader")` enthält den übergebenen Aktiennamen |
| `test_onPortfolioRowRightClicked_validGuid_popupCenteredAndNarrowerThanMainWindow` (ergänzt 31.07.2026, überarbeitet nach mehreren Rückmeldungen — zuletzt "horizontal zentriert ... Hauptfensterbreite − 50px, also auf jeder Seite 25px schmäler"; **Bugfix 02.08.2026**, siehe ARCHITECTURE.md) | Echter Rechtsklick (`customContextMenuRequested`) auf eine gültige Zeile — `MainWindow` wird dafür bewusst relativ zur verfügbaren Bildschirmgeometrie dimensioniert/positioniert (`QGuiApplication::primaryScreen()->availableGeometry()`), nicht fest auf 900×600. Das reicht auf einem schmalen Bildschirm (< Fenster-Mindestbreite 900px + 50px, z. B. der 800px breite CI-Offscreen-Runner) aber nicht aus: `MainWindow` kann wegen `setMinimumSize(900, 600)` nicht darunter schrumpfen, das Popup (`window.width() − 50`) wird dadurch breiter als der verfügbare Bildschirm — eine exakte Zentrierung ist dann unmöglich. Der Test berechnet deshalb dieselbe `avail`-Geometrie wie `ChartPopup::showAt()` und unterscheidet explizit beide Fälle, statt die komplette Klemm-Formel zu duplizieren | `ChartPopup` wird über `QApplication::topLevelWidgets()` gefunden (kein Kind-Widget von `MainWindow`, da ownerlos erzeugt); `width() == window.width() - 50`; passt das Popup auf den verfügbaren Bildschirm (`popup->width() <= avail.width()`, jeder reale Desktop): Popup-Mittelpunkt (`x() + width()/2`) == Hauptfenster-Mittelpunkt in globalen Koordinaten; passt es nicht (z. B. schmaler CI-Runner): `popup->x() == avail.left()` (Linksklemmung) — Regressionstest für `MainWindow::onPortfolioRowRightClicked()`'s Breiten-/Positionsberechnung vor `showAt()` |
| `test_onReferenceLineHovered_fractionalVolume_showsFiveDecimals` (**Bugfix 02.08.2026**, bis 21.12.2026 `..._showsFourDecimals`, siehe ARCHITECTURE.md) | `ChartPopup` direkt konstruiert, `ViewChart`-Kindwidget per `findChild()` geholt, `onReferenceLineHovered()` (seit diesem Bugfix `private slots:`) per `QMetaObject::invokeMethod()` direkt mit einer `ChartReferenceLine` aufgerufen (`volume = 1.5`, bewusst eine Bruchstückzahl — genau der Fall aus Nessies Screenshot) | `QToolTip::text()` enthält `"1,50000 Stk."` (bis 21.12.2026 `"1,5000 Stk."`), nicht mehr `"1 Stk."` (0 Nachkommastellen) |
| `test_onCrosshairMoved_tradedVolumeSeries_fractionalValue_showsFiveDecimals` (**17.10.2026**, bis 21.12.2026 `..._showsFourDecimals`, Cursorlinie, ersetzt `test_onSeriesHovered_heldVolumeSeries_...` vom 02.08.2026, siehe ARCHITECTURE.md) | Drei Tageswerte geseedet, gehandeltes Volumen des mittleren Tages 12,3456; `ViewChart` (nicht kompakt) konstruiert, Checkbox "Gehandelte Anteile" angehakt, `onCrosshairMoved()` per `QMetaObject::invokeMethod()` mit dem mittleren Datum aufgerufen. Gehandelte statt gehaltener Anteile, weil deren Wert ohne Käufe direkt aus den Tageswerten kommt | `QToolTip::text()` enthält `"Gehandelte Anteile: 12,34560"` und den Schluss-Kurs desselben Tages — mehrere Serien in einem Tooltip |
| `test_portfolioChartHovered_offsetBetweenDays_tooltipShowsNearestPoint` (**19.09.2026**, Zusammenführung in `ChartPointSearch`, siehe ARCHITECTURE.md) | `ViewPortfolioChart` direkt konstruiert (In-Memory-DB), drei Punkte über den öffentlichen Setter `setChartData()` gesetzt (Mitte: 250,50 € / 2,50 %), `onSeriesHovered()` per `QMetaObject::invokeMethod()` mit einer Mausposition 5 Stunden nach dem mittleren Tag und Y = 999,99 aufgerufen | `QToolTip::text()` enthält Datum, Eurobetrag und Prozentwert des mittleren Punkts, nicht aber 999,99 — der Einrast-Fix vom 06.08.2026 war auf View-Ebene bis dahin ungetestet |
| `test_portfolioChart_diagnosticsButton_hiddenByDefault` (**19.09.2026**, Diagnose-Knopf hinter `Debug/ShowDiagnostics`, siehe ARCHITECTURE.md) | `ViewPortfolioChart` direkt konstruiert, Schalter auf Standard (`false`) | `portfolioChartExportButton` existiert und ist `isHidden()` — `isHidden()` statt `isVisible()`, weil die View im Test nie angezeigt wird |
| `test_portfolioChart_diagnosticsButton_visibleWhenEnabled` (**19.09.2026**) | `setShowDiagnostics(true)`, dann `ViewPortfolioChart` konstruiert; Schalter vor den Prüfungen wieder auf `false` zurückgesetzt (prozessweiter Singleton) | Knopf existiert und ist nicht ausgeblendet |
| `test_calculationReportAction_hiddenByDefault` (**23.10.2026**, Berechnungsbericht, siehe ARCHITECTURE.md) | `MainWindow` mit Schalter auf Standard (`false`) | Aktion `actionCalculationReport` existiert und ist unsichtbar |
| `test_calculationReportAction_visibleWhenDiagnosticsEnabled` (**23.10.2026**) | `setShowDiagnostics(true)`, `MainWindow` angelegt und wieder zerstört, Schalter vor den Prüfungen zurückgesetzt | Aktion existiert und ist sichtbar |
| `test_portfolioChartSettings_savedValuesAreRestoredAndKeptWhenClamped` (**20.09.2026**, Zeitraum-Einstellungen, siehe ARCHITECTURE.md) | Gespeichert Monat/24, `ViewPortfolioChart` mit leerer DB angelegt (Obergrenze 1) und wieder zerstört | Combo steht auf Monat, Spinbox zeigt gekürzt 1, nach dem Schließen ist weiterhin 24 gespeichert |
| `test_portfolioChartSettings_userChangeIsSavedOnClose` (**20.09.2026**) | Obergrenze auf 50, Spinbox auf 7, Combo auf Woche | Vor dem Schließen noch nichts gespeichert, danach Woche/7 |
| `test_portfolioChartSettings_desiredCountReturnsWhenMaximumGrows` (**20.09.2026**) | Gewählt 5, Obergrenze 2, dann wieder 50 | Spinbox 2, danach wieder 5 |
| `test_shareChartSettings_savedSeparatelyFromPortfolioChart` (**20.09.2026**) | Gespeichert Woche/4 für den Aktien-Chart, `ViewChart` für eine Aktie ohne Tageswerte angelegt und zerstört | Combo Woche, Spinbox 4, danach Woche/4 gespeichert, Depotwert-Chart-Wert unverändert Jahr/1 |
| `test_marketValueChart_tabSitsDirectlyBehindKompletterMarktwert` (**17.10.2026**, Marktwert-Chart, siehe ARCHITECTURE.md) | `MainWindow` mit In-Memory-DB, Portfolio-Tabwidget über seinen Tab "Kompletter Marktwert" gefunden | Seit 27.10.2026 fünf Tabs; die ersten vier in der Reihenfolge Kompletter Depotwert, Depotwert-Chart, Kompletter Marktwert, Marktwert-Chart |
| `test_marketValueChart_createdLazilyInMarketValueMode` (**17.10.2026**) | Wechsel auf Tab 3 | Vorher kein `ViewMarketValueChart`, danach vorhanden mit Modus `MarketValue`; der Depotwert-Chart wird nicht mit angelegt |
| `test_calculationOverview_isLastTabWithoutDiagnosticsSwitch` (**27.10.2026**, Tab "Depot- vs. Marktwert", siehe ARCHITECTURE.md) | `Debug/ShowDiagnostics` aus | Fünfter Tab heißt "Depot- vs. Marktwert" — immer sichtbar, an letzter Stelle |
| `test_calculationOverview_createdLazilyOnFirstVisit` (**27.10.2026**) | Wechsel auf Tab 4 | Vorher kein `ViewCalculationOverview`, danach vorhanden; keiner der beiden Charts wird mit angelegt; Knopf "Bericht speichern…" vorhanden |
| `test_calculationOverview_listsTotalAndShares` (**27.10.2026**) | Eine Aktie ohne Käufe in der DB, Wechsel auf Tab 4 | Liste enthält "Gesamt / Footer" und die Aktie; Vorauswahl "Gesamt / Footer" mit zehn Zeilen Footer-Gegenüberstellung |
| `test_marketValueChart_tooltipShowsDateAndValueWithoutPercent` (**17.10.2026**, angepasst 01.11.2026) | `ViewPortfolioChart(MarketValue)`, zwei Punkte per `setChartData()`, `onSeriesHovered()` per `invokeMethod()` | Tooltip exakt "Datum\nAktuell: Wert €\nKomplett: Wert €", kein "%" |
| `test_portfolioCharts_bothCurvesVisibleByDefault` (**01.11.2026**, zwei Linien) | Beide Chart-Modi | Häkchen "Komplett (alle Aktien)" und "Aktuell (im Depot)" vorhanden, gesetzt, mit Farbsymbol |
| `test_portfolioCharts_lastVisibleCurveCannotBeHidden` (**01.11.2026**) | Beide Häkchen nacheinander abwählen | Die letzte Linie bleibt sichtbar |
| `test_depotChart_tooltipShowsBothCurvesAndHidesUnchecked` (**01.11.2026**) | Depotwert-Chart mit zwei Linien | Tooltip exakt "Datum\nKomplett: … (… %)\nAktuell: … (… %)"; nach Abwahl ohne "Komplett" |
| `test_portfolioCharts_curveSelectionSavedPerChartOnClose` (**01.11.2026**) | Linie "Aktuell" im Depotwert-Chart abgewählt | Erst beim Schließen gespeichert, nur die Depotwert-Schlüssel ändern sich, ein neuer Chart übernimmt die Auswahl |
| `test_portfolioCharts_tooltipMarksCurrentPrice` (**30.10.2026**) | Beide Chart-Modi, Punkt 29.10. Schlusskurs, 30.10. aktueller Kurs | Tooltip am 30.10. beginnt mit "30.10.2026 (aktueller Kurs)", am 29.10. ohne Zusatz |
| `test_marketValueChart_readsSharedPortfolioChartSettings` (**17.10.2026**) | Gespeichert Monat/6 | Der Marktwert-Chart liest denselben Schlüssel wie der Depotwert-Chart |
| `test_portfolioCharts_unchangedChartDoesNotOverwriteSharedSettings` (**17.10.2026**) | Beide Charts angelegt, nur im Depotwert-Chart Anzahl 7 gewählt; der unveränderte Marktwert-Chart wird zuletzt zerstört | Gespeichert bleibt 7 — der Destruktor speichert nur bei einer Änderung |
| `test_onCrosshairMoved_betweenPoints_tooltipShowsActualClosingPrice` (**17.10.2026**, Cursorlinie, ersetzt `test_seriesHovered_offsetAbovePeak_...` vom 19.09.2026, siehe ARCHITECTURE.md) | Drei Tageswerte (Spitze 190,90 in der Mitte, alle vier Kursfelder gleich) auf die letzten drei Tage vor heute geseedet, `ChartPopup` konstruiert, `onCrosshairMoved()` drei Stunden nach dem Spitzendatum aufgerufen | `QToolTip::text()` beginnt mit dem Spitzendatum und enthält `"Schluss-Kurs: "` plus `formatPrice(190.90)` — eingerasteter Wert statt Mausposition |
| `test_onCrosshairMoved_cursorLineSnapsToDataPointAndSpansPlotArea` (**17.10.2026**) | Gleiche Tageswerte, `ViewChart` auf 900×500 gesetzt und ausnahmsweise per `show()` angezeigt (`qWaitForWindowExposed`), weil die Linie eine vermessene Zeichenfläche braucht; Cursorlinie über ihre `data(0)`-Kennung `ViewChart::kCursorLineDataKey` unter den Szenen-Items gefunden (Achsen und Gitter sind ebenfalls `QGraphicsLineItem`s); `onCrosshairMoved()` fünf Stunden nach dem Spitzendatum, danach `QEvent::Leave` an den Viewport | Vorher unsichtbar; danach sichtbar, X beider Endpunkte == `mapToPosition()` des Spitzenpunkts, Y von `plotArea().top()` bis `bottom()`, Stift magenta und gestrichelt; nach `Leave` wieder unsichtbar |
| `test_onCrosshairMoved_referenceLineHovered_keepsMarkerTooltip` (**17.10.2026**) | `ChartPopup` mit Tageswerten, `onReferenceLineHovered(..., true)` für eine Kauf-Markerlinie, danach `onCrosshairMoved()` | `QToolTip::text()` enthält weiterhin `" Stk."` — der Markerlinien-Tooltip wird nicht überschrieben |

@note **Warum diese beiden Tests in `tst_mainwindow.cpp` statt in
`tst_chartform.cpp` (ergänzt 02.08.2026):** `tst_chartform.cpp` testet
bewusst ausschließlich `PresenterChart` über ein Fake-View/Fake-Model-Paar
(kein echtes `ViewChart`/`QChartView`, siehe dortiger Datei-Header-Kommentar)
— die Tooltip-Formatierung sitzt aber ausschließlich in der echten
`ViewChart`-Klasse. `onSeriesHovered()` (seit 17.10.2026 ersetzt durch
`onCrosshairMoved()`) und `onReferenceLineHovered()` sind
deshalb seit diesem Bugfix als `private slots:` deklariert (`ViewChart.h`,
reine Testbarkeits-Maßnahme, kein Verhaltensunterschied — die Verbindung
selbst läuft weiterhin über eine Lambda in `setChartData()`/
`setReferenceLines()`), damit sie hier per `QMetaObject::invokeMethod()`
direkt aufgerufen werden können, statt ein reales Maus-Hover über die im
headless Testlauf nicht verlässlich vermessbare Chart-Zeichenfläche zu
simulieren.


Nessies Rückmeldung "Dialog geht zu, auch wenn die Maus noch auf dem Dialog
ist" — siehe ARCHITECTURE.md, "ChartPopup"):** Bewusst **nicht** durch einen
automatisierten Test abgedeckt. Der Fix prüft `QCursor::pos()` gegen die
tatsächliche Bildschirmgeometrie des Popups — eine verlässliche
automatisierte Prüfung bräuchte eine echte, plattformabhängige
Cursor-Bewegungssimulation (`QCursor::setPos()` verhält sich auf der
Offscreen-QPA-Plattform, mit der die Testsuite läuft, nicht zuverlässig
gleich wie auf einer echten Anzeige), die keine belastbare Aussage liefern
würde. Manuell durch Nessie verifiziert.

---

#### tst_overviewtabwidget — OverviewTabWidget (implementiert 14.07.2026)

Executable: `tst_overviewtabwidget`
Klasse unter Test: `OverviewTabWidget` (echtes `QWidget`, kein Presenter)

@note Bewusste Ausnahme vom Fake-View/Fake-Model-Muster der übrigen
Form-Tests (siehe `tst_sharedetailsform`/`tst_chartform`): `OverviewTabWidget`
hat keinen eigenen Presenter, es ist ein wiederverwendbares, in sich
geschlossenes Anzeige-Widget (Spaltendefinitionen + Populate-Callbacks als
reine `std::function`-Argumente, siehe ARCHITECTURE.md,
"OverviewTabWidget-Details"). Getestet wird daher die echte `QWidget`-
Instanz direkt, analog zu `tst_backupsettingsform` (dort ebenfalls ein
echter `QDialog` statt einer Fake-Schicht). Klick-Signale (`QTabBar::
tabBarClicked`, `QTableWidget::cellClicked`) werden direkt als
Funktionsaufruf ausgelöst (z.B. `yearsBar->tabBarClicked(1)`) statt über
echte Maus-Events — beide sind öffentliche Qt-Signale, ein direkter Aufruf
verhält sich identisch zu einem realen Klick, ohne Tab-Rect-Berechnungen im
Test. Keine Datenbank nötig.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_populateOverview_countWidgetTabText` | 2 Jahre (2025, 2024) | `count()` = 3, `widget(0..2)` nicht null, `widget(3)` null, `tabText(0)` = "Übersicht", `tabText(1/2)` = "2025"/"2024" |
| `test_populateOverview_emptyYears_leavesNoTabs` | Leere Jahres-Liste ohne `emptyText` | `count()` = 0 |
| `test_populateOverview_emptyYearsWithText_showsHintRow` (**19.11.2026**) | Leere Jahres-Liste mit `emptyText` | `count()` = 1, Titel wie übergeben, Gesamt-Zeile befüllt, eine Zeile mit dem Text, `Qt::NoItemFlags`, Span über alle 3 Spalten, Klick bleibt auf Index 0 |
| `test_setCurrentIndex_switchesStackAndBothBars` | `setCurrentIndex(2)` dann `setCurrentIndex(0)` | `currentIndex()`, `yearsBar->currentIndex()` und `pinnedBar->currentIndex()` (immer 0) synchron |
| `test_setCurrentIndex_outOfRange_isIgnored` | `setCurrentIndex(99)` bzw. `(-1)` | Aktueller Index bleibt unverändert |
| `test_pinnedTabClick_afterYearTabClick_returnsToOverview` | Regressionstest Bugfix 1: Klick auf Jahres-Tab, dann Klick auf Übersicht-Tab | `currentIndex()` wechselt zurück auf 0 — vor dem Fix (`currentChanged` statt `tabBarClicked`) blieb der Übersicht-Tab unanwählbar, da `m_pinnedBar` nur einen, nie wechselnden Index hat |
| `test_yearsBarClick_sameYearAsBefore_stillSwitchesBack` | Jahres-Tab anwählen, zurück zur Übersicht, denselben Jahres-Tab erneut anklicken | Wechsel funktioniert trotz unverändertem `yearsBar`-eigenem Index |
| `test_headerColumns_alwaysBold_regardlessOfSelection` | Regressionstest Bugfix 2 | Spaltenköpfe fett **vor und nach** `selectRow()`, `highlightSections() == false` |
| `test_uebersichtRowClick_jumpsToMatchingYearTab` | Klick auf Übersicht-Zeile mit Jahr 2024 | `currentIndex()` wechselt zum passenden Jahres-Tab (Index 2) |
| `test_uebersichtRowClick_unknownYear_doesNothing` | Klick auf eine künstliche Zeile mit einem nicht vorhandenen Jahr | `currentIndex()` bleibt unverändert |
| `test_clear_removesAllTabsAndResetsCount` | `clear()` nach `populateOverview()` | `count()` = 0, beide `QTabBar`s leer |
| `test_populateOverview_calledTwice_replacesOldTabs` | Zweiter `populateOverview()`-Aufruf mit nur einem Jahr | `count()` = 2 (nicht 3+2) — alte Tabs werden vollständig ersetzt, nicht angehängt |
| `test_populateOverview_dataTablesHaveGridSelectionStyle` | Grid-Selektionsfarbe (Feature 29.07.2026) | `dataTable->styleSheet()` jedes Tabs (Übersicht + Jahre) enthält `GridStyle::kSelectionBackground` und `kSelectionForeground` |
| `test_populateOverview_footerTableHasNoGridSelectionStyle` | footerTable ist `NoSelection` | `footerTable->styleSheet()` enthält die Selektionsfarbe NICHT |

**Grid-Selektionsfarbe (ergänzt 29.07.2026, siehe ARCHITECTURE.md,
"GridStyle — App-weite Grid-Selektionsfarbe"):** `OverviewTabWidget` deckt
über `buildFrozenTable()` automatisch alle fünf Edit-Dialoge sowie
`ViewShareDetails` ab, daher genügen die beiden Tests oben für den gesamten
Dialog-Bereich der App. Für die zwei Haupttabellen in `MainWindow`
(Depotwert/Marktwert) existieren die analogen Tests
`test_mainWindow_portfolioTables_haveGridSelectionStyle` und
`test_mainWindow_portfolioFooters_haveNoGridSelectionStyle` in
`tst_mainwindow.cpp` (prüfen `m_finalValueTable`/`m_marketValueTable` auf
dieselben `GridStyle`-Konstanten bzw. die beiden Footer-Tabellen explizit auf
deren Abwesenheit, da nicht selektierbar — kein Seeding nötig, der Stil wird
unabhängig von Daten bereits in `setupCentralWidget()` gesetzt).

`rowActivatedWithDocument()` / `documentActivated()` (ergänzt 19.07.2026,
siehe ARCHITECTURE.md, "ShareDetailsForm: Dokument-Vorschau per Zeilenauswahl
statt Doppelklick"): eigene `populateSampleWithDoc()`-Variante mit einer
dritten Spalte als konfigurierter Dokument-Spalte (`jahresDocColumn = 2`).

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_jahresRowClick_withDocColumn_emitsRowActivatedWithDocumentAndPath` | Klick auf Spalte 1 (nicht die Dokument-Spalte) einer Zeile mit Dokument | `rowActivatedWithDocument` feuert 1×, `userData` = GUID der Zeile, Pfad = Dokumentpfad aus Spalte 2 |
| `test_jahresRowClick_rowWithoutDocument_emitsEmptyPath` | Klick auf eine Zeile ohne Dokument (leerer Pfad in der Dokument-Spalte) | Signal feuert trotzdem, Pfad ist leer |
| `test_jahresRowClick_noDocColumnConfigured_emitsEmptyPath` | Klick in einem Tab ohne konfigurierte Dokument-Spalte (`populateSample()`, `jahresDocColumn` = Default -1) | Signal feuert, Pfad ist leer |
| `test_jahresRowClick_stillEmitsPlainRowActivated` | Derselbe Klick löst weiterhin auch `rowActivated()` aus | Beide Signale sind unabhängig voneinander aktiv |
| `test_documentColumnDoubleClick_stillEmitsDocumentActivated` | Regression: Doppelklick auf die Dokument-Spalte | `documentActivated(path)` feuert weiterhin 1× mit korrektem Pfad — dieser Mechanismus wurde beim Nachziehen von `rowActivatedWithDocument()` versehentlich kurz entfernt (brach den Build von `ViewBuyEdit` & Co.), seither bewusst als Ergänzung statt als Ersatz umgesetzt |
| `test_documentColumnDoubleClick_emptyPath_doesNotEmitDocumentActivated` | Doppelklick auf die Dokument-Spalte einer Zeile ohne Dokument | Signal feuert nicht |
| `test_documentColumnDoubleClick_wrongColumn_doesNotEmitDocumentActivated` | Doppelklick außerhalb der Dokument-Spalte | Signal feuert nicht |
| `test_populateOverview_dataTablesHaveGridSelectionStyle` | Jede `dataTable` — Übersicht wie Jahres-Tabs | trägt `GridStyle::kSelectionBackground` und `kSelectionForeground` im Stylesheet |
| `test_populateOverview_footerTableHasNoGridSelectionStyle` | Die `footerTable` | trägt es bewusst NICHT — sie ist `NoSelection` |

@note Die letzten beiden Tests stammen vom 29.07.2026, liefen aber erst ab
dem 11.09.2026. Sie lagen in `tests/widgets/tst_overviewtabwidget.cpp` —
einem Verzeichnis ohne `CMakeLists.txt`, das von keinem
`add_subdirectory()` erfasst wurde. Sechs Wochen lang geschrieben,
committet und nie ausgeführt. Beim Auflösen des Verzeichnisses hat sich
gezeigt, dass die tote Kopie eine echte Obermenge der gebauten war; sie hat
diese ersetzt. Siehe ARCHITECTURE.md, "Verwaistes Verzeichnis
tests/widgets".

`ViewShareDetails::onMainTabChanged()` ist kein `OverviewTabWidget`-Verhalten mehr, sondern lebt
in `ViewShareDetails` und braucht eine echte Dialog-Instanz mit Mehrjahres-
Testdaten — dafür `test_mainTabChanged_resetsOverviewTabsToUebersicht` in
`tst_mainwindow.cpp` statt dieses schlanken Test-Targets (siehe
"tests/forms/ — MainWindow" oben).

---

#### tst_chartform — ChartForm (implementiert 12.07.2026)

Executable: `tst_chartform`
Klasse unter Test: `PresenterChart`

@note Gleiches Fake-View/Fake-Model-Muster wie `tst_sharedetailsform`: kein
`QWidget`, keine Qt-Charts-Instanziierung, keine Datenbank.
`FakeModelChart::latestBuy()`/`latestSale()` geben direkt ein von Hand
befülltes `ChartReferenceInfo` zurück, ohne echte `BuyObject`/`SaleObject`-
Instanzen zu benötigen. `initTestCase()` setzt `QLocale::setDefault(QLocale::
German)` explizit, da dieses Test-Target (anders als die volle App)
`AppStartup.cpp` nicht mitkompiliert und die Zahlenformat-Assertions sonst
vom System-Locale der Baumaschine abhängen würden.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_loadAndDisplay_noData_showsEmptyAndClearsRangeInfo` | `latestDailyValueDate()` liefert ungültiges `QDate` | `showEmptyChart()` aufgerufen, `setDefaultStartDate()` **nicht** aufgerufen, `setRangeInfo("")` |
| `test_loadAndDisplay_withData_setsDefaultStartDateToLatest` | Ein Tageswert vorhanden | `setDefaultStartDate()` erhält das späteste Datum aus `daily_values` |
| `test_refresh_defaultSelection_onlyClosingPriceSeries` | Default-Selektion der Fake-View (nur `ClosingPrice`) | `setChartData()` enthält genau eine Serie mit den `closingPrice()`-Werten, `axis == ChartAxis::Price` |
| `test_refresh_dayInterval_computesCorrectRangeStart` | `Interval=Day`, `Anzahl=5`, Start-Datum 10.07.2026 | Nur Tageswerte ab (inkl.) 05.07.2026 landen in der Serie — bestätigt `computeRangeStart()` |
| `test_refresh_heldVolumeSeries_usesModelValuesAndVolumeAxis` | `HeldVolume` selektiert | Serie übernimmt `ModelChart::heldVolumeSeries()`-Werte 1:1, `axis == ChartAxis::Volume` |
| `test_refresh_tradedVolumeSeries_usesDailyValuesVolumeAndVolumeAxis` | `TradedVolume` selektiert (ergänzt 12.07.2026) | Serie übernimmt `DailyValuesObject::volume()` direkt (kein Model-Aufruf nötig), `axis == ChartAxis::Volume` |
| `test_refresh_heldAndTradedVolume_shareSameVolumeAxis` | `HeldVolume` **und** `TradedVolume` gleichzeitig selektiert (in der echten UI durch Checkbox-Exklusivität unmöglich, siehe unten) | Beide Serien tragen `ChartAxis::Volume` — Presenter-Ebene kennt keine Exklusivität, das ist bewusst reine View-Logik |
| `test_refresh_noSeriesSelected_showsEmptyMessage` | Alle Selektions-Checkboxen deaktiviert | `showEmptyChart()` statt `setChartData()`, trotz vorhandener Tageswerte |
| `test_refresh_legendEntries_minMaxForClosingPrice` | Zwei Tageswerte (379,70€/422,40€) | Legende-Eintrag "Schluss-Kurs" enthält beide Werte in der Min/Max-Zeile |
| `test_refresh_legendEntries_lastBuyAndSaleReference` | `latestBuy`/`latestSale` gesetzt (12.05.2022, 198,36€ bzw. 27.02.2020, 205,25€), ein einziger Tageswert (422,40€) | Legende enthält "Letzter Kauf"/"Letzter Verkauf" mit Datum, Preis und Entwicklung (224,04€ bzw. 217,15€) relativ zum aktuellsten Schluss-Kurs |
| `test_refresh_legendEntries_referenceUsesLatestNotMaxClosingPrice` | Regressionstest Bugfix 26.09.2026: Hoch 453,50€ in der Mitte des Zeitraums, jüngster Wert 424,40€ (Allianz-Screenshot nachgebildet) | Entwicklung bei "Letzter Kauf"/"Letzter Verkauf" rechnet mit 424,40€ (226,04€ / 113,95 % bzw. 219,15€ / 106,77 %), nicht mit dem Hoch; die Min/Max-Zeile des Schluss-Kurses bleibt bei 410,90/453,50 |
| `test_refresh_legendEntries_rangeEndBeforeLatest_referenceStillLatestClosingPrice` | Start-Datum nach dem Laden auf einen Tag vor dem jüngsten Tageswert gesetzt, Fenster enthält ein höheres Hoch (500,00€) | Bezugskurs bleibt der jüngste Schluss-Kurs (424,40€), den `currentClosingPrice()` gezielt nachlädt — weder letzter Wert noch Hoch des Fensters |
| `test_refresh_noReferenceEntries_whenModelReturnsInvalid` | `latestBuy`/`latestSale` bleiben `ChartReferenceInfo{}` (ungültig) | Keine "Letzter Kauf"/"Letzter Verkauf"-Zeilen in der Legende |
| `test_refresh_referenceLines_latestBuyIsBlueOlderIsTurquoise` | Zwei Käufe im Zeitraum (`buysInRange`, mit Preis+Stückzahl), einer davon der global letzte (ergänzt 12.07.2026) | Global letzter Kauf → `Qt::blue`, älterer Kauf → `QColor(0, 170, 170)` (Türkis); `kind`/`price`/`volume` korrekt aus `ChartReferenceInfo` übernommen |
| `test_refresh_referenceLines_latestSaleIsRedOlderIsOrange` | Zwei Verkäufe im Zeitraum (`salesInRange`), einer davon der global letzte | Global letzter Verkauf → `Qt::red`, älterer Verkauf → `QColor(255, 140, 0)` (Orange); `kind == Sale`, `price` korrekt |
| `test_refresh_referenceLines_onlyDatesWithinComputedRange` | `Interval=Day`, `Anzahl=5`; zwei Käufe, nur einer im berechneten Fenster; zweiter, deutlich älterer Tageswert (01.05.2026) in der Fixture, damit die seit 12.07.2026 bestehende Anzahl-Kappung das Fenster nicht auf 1 zurückstutzt (siehe unten) | Nur das im Fenster liegende Datum erscheint in `setReferenceLines()` |
| `test_loadAndDisplay_noData_clearsReferenceLines` | Keine Tageswerte vorhanden | `setReferenceLines({})` wird trotzdem aufgerufen (leere Liste, kein veralteter Zustand) |
| `test_onControlsChanged_beforeAnyData_doesNotCrashOrRefresh` | `onControlsChanged()` ohne vorheriges `loadAndDisplay()` | Kein `setChartData()`/`showEmptyChart()`-Aufruf (internes `m_hasData`-Guard) |
| `test_onControlsChanged_afterLoad_reflectsNewIntervalCount` | Interval/Anzahl nach dem ersten Laden geändert | Serie wird bei erneutem `onControlsChanged()` mit dem neuen Zeitfenster neu berechnet |

Anzahl-Kappung (ergänzt 12.07.2026 auf Nessies Vorgabe, siehe
ARCHITECTURE.md "ChartForm-Details"): `FakeModelChart::earliestDailyValueDate()`
liefert das kleinste Datum über **alle** `m_dailyValues` hinweg (nicht auf
das gerade abgefragte Fenster beschränkt) — spiegelt damit exakt
`DailyValuesRepository::earliestDate()` gegen die volle Historie in der DB.
`FakeModelChart::lastQueryFrom`/`lastQueryTo` erfassen zusätzlich die zuletzt
an `loadDailyValues()` übergebene Spanne, um zu beweisen, dass wirklich die
*gekappte* Anfrage abgesetzt wird — nicht nur, dass das Ergebnis zufällig
gleich aussieht. `FakeViewChart::setMaxIntervalCount()` klemmt bewusst
**nicht** automatisch (anders als das echte `QSpinBox::setMaximum()`), damit
die Tests wirklich die Presenter-seitige `std::min()`-Klemmung prüfen, nicht
ein zufälliges Zusammenspiel mit View-Verhalten.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_refresh_setsMaxIntervalCount_basedOnEarliestDailyValue` | Ältester Wert 01.07.2026, Start-Datum 10.07.2026, `Interval=Day` | `setMaxIntervalCount(9)` — 9 Tage zwischen ältestem Wert und Start-Datum |
| `test_refresh_intervalCountBeyondMax_clampsQueryToEarliestDate` | `Anzahl=50` angefordert, aber nur 9 Tage Historie vorhanden | `lastMaxIntervalCount == 9`; `FakeModelChart::lastQueryFrom == 01.07.2026` (nicht 22.05.2026, wie die ungekappte Anzahl 50 ergäbe) |
| `test_refresh_singleValueAtRangeEnd_maxIntervalCountStaysAtOne` | Einziger Tageswert exakt am Start-Datum selbst | `setMaxIntervalCount(1)` — nichts Älteres zu erreichen |
| `test_onControlsChanged_countAboveMax_clampsEffectiveQueryRange` | Nach `loadAndDisplay()` wird `Anzahl` per `onControlsChanged()` auf 50 gesetzt (simuliert Mausrad-/Spinbox-Event über die Grenze hinaus) | `lastMaxIntervalCount == 9`, `lastQueryFrom` bleibt auf die gekappte Spanne begrenzt |
| `test_refresh_monthIntervalNotLandingOnEarliestDate_maxIntervalCountStillReachesIt` | Bugfix-Regressionstest (12.07.2026): `Interval=Monat`, ältester Wert am 15. eines Monats, Start-Datum am 10. — die Monatsgrenze trifft den ältesten Wert NICHT exakt | `lastMaxIntervalCount == 6` (nicht 5, der alte Off-by-one-Wert), `lastQueryFrom == 10.01.2026`, ältester Wert (15.01.2026) ist tatsächlich in der `ClosingPrice`-Serie enthalten |
| `test_refresh_weekIntervalNotLandingOnEarliestDate_maxIntervalCountStillReachesIt` | Wie oben, für `Interval=Woche`: ältester Wert (03.06.2026) liegt nicht auf einer vollen 7-Tage-Grenze zum Start-Datum (10.07.2026) | `lastMaxIntervalCount == 6` (nicht 5), `lastQueryFrom == 29.05.2026`, ältester Wert enthalten |
| `test_refresh_yearIntervalNotLandingOnEarliestDate_maxIntervalCountStillReachesIt` | Wie oben, für `Interval=Jahr`: ältester Wert (15.03.2023) liegt nicht auf einer vollen Jahres-Grenze zum Start-Datum (10.07.2026, immer 10.07.) | `lastMaxIntervalCount == 4` (nicht 3), `lastQueryFrom == 10.07.2022`, ältester Wert enthalten |
| `test_refresh_monthIntervalLandingExactlyOnEarliestDate_maxIntervalCountDoesNotOvershoot` | Pendant zum Tag-Exakttreffer-Test, für `Interval=Monat`: ältester Wert (10.01.2026) trifft die Fenstergrenze bei Anzahl=6 exakt | `lastMaxIntervalCount == 6` (NICHT 7) — belegt, dass die korrigierte Schleife im Gleichheitsfall korrekt stoppt und nicht überschießt |
| `test_refresh_dayIntervalWithLongHistory_maxIntervalCountExceedsOldFixedCeiling` | Zweiter Bugfix-Regressionstest (12.07.2026): `Interval=Tag`, ältester Wert und Start-Datum liegen 3843 Tage auseinander (01.01.2016–10.07.2026) — deutlich mehr als die alte feste Grenze von 999 | `lastMaxIntervalCount == 3843` (NICHT 999), `lastQueryFrom == 01.01.2016`, ältester Wert enthalten — belegt die neue dynamische Grenze (`earliestDate.daysTo(rangeEnd)`, zusätzlich `kAbsoluteSafetyCeiling`-abgesichert) |
| `test_refresh_corruptEarliestDate_maxIntervalCountClampedByAbsoluteSafetyCeiling` | Korruptes/unplausibles Datum (Jahr -1000) als ältester Wert — `daysTo(rangeEnd)` läge bei ~1,1 Mio. Tagen | `lastMaxIntervalCount == 1000000` (exakt `kAbsoluteSafetyCeiling`, nicht die volle Tagesspanne) — belegt, dass die absolute Notbremse tatsächlich greift, nicht nur die dynamische Grenze |

Bewusst weiterhin **nicht** getestet: `ViewChart` selbst (QtCharts-Rendering,
Achsen-Rebuild, Legende-Layout, Rendering der Kauf-/Verkauf-Markerlinien via
`setReferenceLines()`) — analog zur bestehenden Konvention, dass reine
Qt-Widgets-Views ohne eigene Logik nicht isoliert unit-getestet werden,
solange der Presenter (der die eigentliche Logik trägt) abgedeckt ist. Der
Hover-Tooltip ist die Ausnahme: Formatierung und Einrasten auf den
Datenpunkt (Bugfix 19.09.2026) sind in `tst_mainwindow.cpp` abgedeckt,
die Suche selbst (`ChartPointSearch`) in `tests/utils/tst_chartpointsearch.cpp`.

---

### tests/forms/ — SalesForm

Executable: `tst_salesform` (Datei `tests/forms/tst_salesform.cpp`)  
Klassen unter Test: `ModelSaleEdit`, `PresenterSaleEdit`, `ViewSaleEdit`

@note Zur Auslagerung (22.08.2026): `TestSalesForm` lief bis dahin in
`tst_mainwindow` mit und ist mit seinen beiden Stubs
(`StubModelSaleEdit`, `StubViewSaleEdit`) und dem Dateihelfer `makeSale()`
unverändert nach `tst_salesform.cpp` umgezogen — 123 Testmethoden, keine
neue, keine weggefallene. Vorlage waren `tst_buysform` und
`tst_dividendform`, die genauso aus derselben Datei herausgelöst wurden. Die
SalesForm-Quellen bleiben in den Quellenlisten von `tst_mainwindow` und
`tst_shareeditform`, weil `MainWindow`/`ViewShareEdit` sie zur Compile-Zeit
brauchen; getestet werden sie dort nicht mehr. Das eigene `main()` setzt
`QLocale::setDefault(QLocale::German)` vor der `QApplication` — die Tests
vergleichen formatierte Beträge und liefen zuvor unter der Locale-Vorgabe
von `tst_mainwindow`. Statt `QTEST_MAIN` steht dort ein handgeschriebenes
`main()`, das genau eine Klasse ausführt.

@note Quellenliste: wie `tst_dividendform`, mit drei Unterschieden —
`SaleFifoAllocator` kommt hinzu (`PresenterSaleEdit` rechnet die
FIFO-Zuteilung des jüngsten Verkaufs live nach); `DailyValuesRepository`
und `DividendVolumeChecker` entfallen, weil sie nur die DividendForm
braucht; `DividendRepository`/`DividendObject` bleiben trotzdem in der
Liste, weil `DocumentRootMigrator::collectAllDocuments()` die Belege ALLER
Buchungsarten einsammelt und sonst der Linker bricht.
`ShareSplitAdjuster`/`ShareSplitHint` bleiben: die Übersichts-Tabs
markieren split-bereinigte Stückzahlen.

@note Stub-Pattern: `StubViewSaleEdit` und `StubModelSaleEdit` implementieren
die jeweiligen Interfaces ohne echte UI oder Datenbank.

`StubModelSaleEdit` implementiert alle Methoden von `IModelSaleEdit` inkl.
`loadAllBuys()` (gibt `availableBuys` zurück) und `loadBrokerageForBuy()`
(gibt `brokerage` zurück) — beide delegieren auf die konfigurierbaren
Stub-Member ohne DB-Zugriff. Seit Phase 2c der Aktiensplit-Behandlung
(07.08.2026) zusätzlich `loadAvailableBuysForDepotExcludingSale()` (gibt
ebenfalls `availableBuys` zurück, erfasst aber zusätzlich Aufruf und
übergebene GUID in `excludingSaleCalled`/`lastExcludeSaleGuid` — mutable,
da die Methode selbst `const` ist) und `loadSplits()` (gibt `splits`
zurück). `addSale()`/`updateSale()` erfassen das übergebene `SaleObject`
zusätzlich in `lastAddedSale`/`lastUpdatedSale`, damit Tests die tatsächlich
berechneten `SaleBuyDetails` prüfen können.

`StubViewSaleEdit` implementiert `setAllBuys()` als No-op — der Aufruf
durch den Presenter im Konstruktor wird damit ohne Seiteneffekt absorbiert. Seit
dem Bugfix zu den anteiligen Kauf-Nebenkosten (11.08.2026) implementiert er
zusaetzlich `showBuyDetails()` und legt den uebergebenen
`SaleBuyDetailSummary` in `lastBuyDetails` ab; `showBuyDetailsCallCount`
zaehlt die Aufrufe. Damit sind Zeilen und Summen des Details-Dialogs ohne
echte UI pruefbar — die Aufbereitung liegt seither im Presenter.
`setSplits()` speichert die übergebenen Splits in `m_splits`. `setKaufwert()`/
`setGewinnVerlust()` erfassen den zuletzt übergebenen Wert in
`lastKaufwert`/`lastGewinnVerlust` (Phase 2c, für Tests der Live-FIFO-Vorschau).

---

PresenterSaleEdit — anteilige Kauf-Nebenkosten (Bugfix 11.08.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenterSaleEdit_onSave_fullyConsumedBuy_carriesCompleteBrokerage` | Kauf vollstaendig verbraucht | `brokeragePart` = 30,95 statt 0,0 |
| `test_presenterSaleEdit_onSave_partialSale_splitsBrokerageProportionally` | Ein Drittel des Kaufs verkauft | `brokeragePart` und `reductionPart` je ein Drittel |
| `test_presenterSaleEdit_onSave_brokerageIsNotScaledBySplit` | Kauf 10 Stk. vor 20:1, Verkauf 200 heutige | `volume` = 10 (Beleg-Skala), `brokeragePart` = 30,95 und NICHT 619,00 |
| `test_presenterSaleEdit_onShowDetails_liveBranch_reportsBuyCosts` | Details-Dialog im Live-FIFO-Zweig | Zeile und Summe tragen 30,95 statt 0,00 |
| `test_presenterSaleEdit_onShowDetails_profitLossSubtractsBuyCosts` | G/V-Summe des Dialogs | Kosten abgezogen, Rabatt gegengerechnet |
| `test_presenterSaleEdit_livePreview_gewinnVerlustIncludesBuyCosts` | Live-Vorschau im Formular | `lastGewinnVerlust` inkl. Kaufkosten, `lastKaufwert` weiterhin OHNE |

@note Der dritte Test ist der eigentliche Regressionsschutz. Ein Geldbetrag
darf nicht mit dem Split-Faktor skaliert werden; der Anteil
`detailVolume / buy.volume()` ist skaleninvariant, weil beide Werte in der
Beleg-Skala desselben Kaufs liegen (siehe ARCHITECTURE.md, "Anteilige
Kauf-Nebenkosten der FIFO-Zuteilung").

@note Der erste Test verwendet bewusst die Zahlen des Feldfalls
(Provision 29,20 + Handelsplatzgebuehr 1,75 = 30,95). Der Fehler war ueber
Unit-Tests nicht aufgefallen, sondern erst beim Vergleich zweier Datenbanken
— 48 historisch erfasste Verkaeufe trugen ihre Kosten korrekt, ein frisch
erfasster nicht.

@note Kein Testziel deckt `ViewSaleEdit::showBuyDetails()` selbst ab. Die
Methode rendert seit der Verlagerung nur noch; die Logik liegt im Presenter
und ist dort abgedeckt. Das entspricht der bestehenden Konvention, reine
Qt-Widgets-Views ohne eigene Logik nicht isoliert zu testen.

---

ViewSaleEdit / PresenterSaleEdit — Split-Marker und Summen (Phase 3c, 11.08.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewSaleEdit_populateOverview_belegRowKeepsBelegVolumeWithMarker` | Verkauf 2021, Split 20:1 danach | Belegzeile bleibt bei 5,0000, trägt Marker und Tooltip |
| `test_viewSaleEdit_populateOverview_belegRowWithoutSplitHasNoMarker` | Aktie ohne Splits | Kein Marker, kein Tooltip |
| `test_viewSaleEdit_populateOverview_uebersichtRowUsesTodayScale` | Übersicht-Tab | Jahreszeile zeigt 100,0000 (heutige Skala) mit Marker |
| `test_viewSaleEdit_populateOverview_splitMidYearSumsOnOneScale` | Zwei Verkäufe 2022, Split dazwischen | Jahres-Fusszeile zeigt 200,0000 (5 × 20 + 100), nicht 105 |
| `test_presenterSaleEdit_populateOverview_passesSplitsAsParameter` | Presenter-Verdrahtung | Splits kommen als Parameter an |

@note Der vierte Test ist der eigentliche Punkt der Änderung. Die frühere rohe
Summe mischte zwei Stückelungen und war damit bedeutungslos — sichtbar wird
das nur, wenn ein Split MITTEN in ein Jahr fällt.

@note Die View-Tests greifen über die dynamischen Eigenschaften `dataTable`
und `footerTable` des Tab-Containers auf die Tabellen zu (Helfer
`dataTableOf()`/`footerTableOf()`). `OverviewTabWidget` erbt von `QWidget`,
nicht von `QTabWidget` — `currentWidget()` gibt es dort nicht.

---

ModelSaleEdit (Datenbanktests):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_modelSaleEdit_addSale_success` | Sale + Brokerage in Transaktion gespeichert | `loadSales()` gibt 1 Eintrag zurück |
| `test_modelSaleEdit_addSale_updatesVolumeSoldOnBuy` | `addSale()` erhöht `volumeSold` auf dem Kauf | `volumeSold` = 10.0 nach Verkauf von 10 Anteilen |
| `test_modelSaleEdit_addSale_rollsBackOnError` | Doppelte GUID → Rollback | Kein zweiter Sale in DB |
| `test_modelSaleEdit_removeSale_revertsVolumeSold` | `removeSale()` setzt `volumeSold` zurück | `volumeSold` = 0 nach Löschen, DB leer |
| `test_modelSaleEdit_orderNumberExists_true` | Vorhandene / nicht vorhandene Ordernummer | `orderNumberExists()` = true / false |
| `test_modelSaleEdit_orderNumberExists_excludeGuid` | Eigene Ordernummer beim Editieren ausgeschlossen | `orderNumberExists()` = false |
| `test_modelSaleEdit_documentExists_notFound_returnsFalse` | Pfad nicht in DB | `documentExists()` = false |
| `test_modelSaleEdit_documentExists_emptyPath_returnsFalse` | Leerer Pfad | Early Return = false |
| `test_modelSaleEdit_loadAvailableBuys_excludesSoldOut` | Vollständig verkaufte Käufe werden ausgeblendet | Nur 1 Kauf mit Restvolumen zurückgegeben |
| `test_modelSaleEdit_loadAvailableBuysForDepot_filtersDepot` | Nur Käufe des gewählten Depots | Je 1 Kauf pro Depot zurückgegeben |
| `test_modelSaleEdit_loadAvailableBuysForDepot_emptyDepot_returnsAll` | Leeres Depot = kein Filter | Alle 2 verfügbaren Käufe zurückgegeben |
| `test_modelSaleEdit_loadAvailableBuysForDepot_oldestFirst` | FIFO-Reihenfolge: ältester Kauf zuerst | `dateTime[0]` < `dateTime[1]` |
| `test_modelSaleEdit_updateSale_success` | Sale + Brokerage aktualisiert | Aktualisierte Werte in DB |
| `test_modelSaleEdit_updateSale_createsBrokerageIfMissing` | Kein Brokerage vorhanden → wird erstellt | `loadBrokerage()` danach gültig |
| `test_modelSaleEdit_loadSales_orderedByDate` | Verkäufe nach Datum aufsteigend | `dateTime[0]` < `dateTime[1]` |
| `test_modelSaleEdit_loadAllBuys_includesSoldOut` | `loadAllBuys()` gibt auch vollst. verkaufte Käufe zurück | Alle Käufe inkl. `volumeSold == volume` enthalten |
| `test_modelSaleEdit_loadBrokerageForBuy_returnsBrokerage` | `loadBrokerageForBuy()` gibt das Brokerage des Kaufs zurück | `brokerageGuid` korrekt |
| `test_modelSaleEdit_loadAvailableBuysForDepotExcludingSale_creditsBackPartialBuy` | Phase 2c, 07.08.2026: Kauf mit 20 Stück, 8 davon durch den zu bearbeitenden Verkauf verkauft | normal: 12 verfügbar; mit Ausschluss: wieder 20 |
| `test_modelSaleEdit_loadAvailableBuysForDepotExcludingSale_restoresFullyConsumedBuy` | Kauf durch GENAU diesen Verkauf vollständig aufgebraucht (fehlt in der normalen Liste) | mit Ausschluss: Kauf erscheint wieder, volle Menge verfügbar |
| `test_modelSaleEdit_loadAvailableBuysForDepotExcludingSale_emptyGuid_behavesLikeNormal` | Leere `excludeSaleGuid` | Ergebnis identisch zu `loadAvailableBuysForDepot()` |
| `test_modelSaleEdit_loadSplits_returnsInsertedSplit` | `loadSplits()` liest über `ShareSplitRepository` | Eingefügter Split wird zurückgegeben |

@note `test_modelSaleEdit_loadAllBuys_includesSoldOut` und
`test_modelSaleEdit_loadBrokerageForBuy_returnsBrokerage` sind dokumentiert
aber noch nicht implementiert.

---

PresenterSaleEdit (via StubView + StubModel):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenterSaleEdit_construction_loadsOverview` | Konstruktor lädt Verkäufe und befüllt Übersicht | `view.populateOverviewCalled` = true |
| `test_presenterSaleEdit_construction_clearsForm` | Formular nach Konstruktion leer | `view.clearFormCalled` = true |
| `test_presenterSaleEdit_construction_setsButtonStates_noSelection` | Initialer Button-Zustand | `canRemove=false`, `isLastSale=false` |
| `test_presenterSaleEdit_onRowSelected_singleSale_isLastSale` | Einzelner Verkauf ist immer der jüngste | `isLastSale=true`, `canRemove=true` |
| `test_presenterSaleEdit_onRowSelected_olderSale_isNotLastSale` | Älterer Verkauf → `isLastSale=false` | `canRemove=false` |
| `test_presenterSaleEdit_onRowSelected_newerSale_isLastSale` | Jüngster Verkauf → `isLastSale=true` | `canRemove=true` |
| `test_presenterSaleEdit_onRowSelected_emptyGuid_resetsForm` | Leere GUID → Reset | `view.clearFormCalled` = true |
| `test_presenterSaleEdit_onReset_setsButtonStates_noSelection` | Reset → Button-Zustand zurückgesetzt | `canRemove=false`, `isLastSale=false` |
| `test_presenterSaleEdit_onReset_jumpsToOverviewTab` | Reset → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterSaleEdit_onSave_newSale_callsAddSale` | Neuer Verkauf → `addSale()` | `model.addSaleCalled` = true |
| `test_presenterSaleEdit_onSave_newSale_emitsDataChanged` | Neuer Verkauf → Signal | `dataChanged` emittiert |
| `test_presenterSaleEdit_onSave_newSale_jumpsToOverviewTab` | Neuer Verkauf → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterSaleEdit_onSave_missingFields_showsError` | Pflichtfelder fehlen → Fehler | `view.lastError` nicht leer, kein `addSale` |
| `test_presenterSaleEdit_onSave_latestSale_callsUpdateSale` | Jüngster Verkauf edit → `updateSale()` | `model.updateSaleCalled` = true |
| `test_presenterSaleEdit_onSave_latestSale_recomputesFifoAllocation` | Phase 2c, 07.08.2026: gespeicherte `SaleBuyDetails` zeigen absichtlich auf einen nicht mehr verfügbaren Kauf, Verkaufsmenge im Formular geändert | `model.lastUpdatedSale.saleBuyDetails()` zeigt auf den frisch berechneten, tatsächlich verfügbaren Kauf |
| `test_presenterSaleEdit_onSave_latestSale_usesExcludingSaleVariant` | `onSave()` muss beim Bearbeiten `loadAvailableBuysForDepotExcludingSale()` mit der GUID des bearbeiteten Verkaufs aufrufen | `model.excludingSaleCalled` = true, `lastExcludeSaleGuid` korrekt |
| `test_presenterSaleEdit_onSave_newSale_doesNotUseExcludingSaleVariant` | Neuer Verkauf hat nichts zurückzubuchen | `model.excludingSaleCalled` = false |
| `test_presenterSaleEdit_onRowSelected_latestSale_livePreviewMatchesFifo` | Live-Vorschau (`refreshDerivedValues()`) muss beim jüngsten Verkauf dieselbe FIFO-Zuteilung zeigen wie `onSave()` später tatsächlich berechnet | `view.lastKaufwert` = Anteile × Kaufkurs des zugeteilten Kaufs |
| `test_presenterSaleEdit_onSave_nonLatestSale_callsUpdateSaleDocOnly` | Älterer Verkauf → `updateSale()` (nur Dokument) | `model.updateSaleCalled` = true, kein `addSale` |
| `test_presenterSaleEdit_onSave_nonLatestSale_jumpsToOverviewTab` | Älterer Verkauf gespeichert → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterSaleEdit_onSave_nonLatestSale_emitsDataChanged` | Älterer Verkauf gespeichert → Signal | `dataChanged` emittiert |
| `test_presenterSaleEdit_onSave_duplicateOrderNumber_showsError` | Doppelte Ordernummer → Fehler | `view.lastError` nicht leer, kein `addSale` |
| `test_presenterSaleEdit_onSave_documentDuplicate_showsError` | Dokument bereits vergeben → Fehler | `view.lastError` nicht leer, kein `addSale` |
| `test_presenterSaleEdit_onRemove_latestSale_callsModel` | Löschen erlaubt → `removeSale()` | `model.removeSaleCalled` = true |
| `test_presenterSaleEdit_onRemove_latestSale_emitsDataChanged` | Löschen → Signal | `dataChanged` emittiert |
| `test_presenterSaleEdit_onRemove_olderSale_showsError` | Nicht-letzter Verkauf → Fehler | `model.removeSaleCalled` = false |
| `test_presenterSaleEdit_onRemove_noSelection_doesNothing` | Kein Verkauf ausgewählt → kein Aufruf | `model.removeSaleCalled` = false |
| `test_presenterSaleEdit_onOrderNumberEdited_empty_setsError` | Leere Ordernummer → Fehler-Icon | `setFieldError("orderNumber")` aufgerufen |
| `test_presenterSaleEdit_onOrderNumberEdited_duplicate_setsError` | Doppelte Ordernummer → Fehler-Icon | `setFieldError("orderNumber")` aufgerufen |
| `test_presenterSaleEdit_onDocumentPathEdited_duplicate_setsError` | Duplikat-Dokument → Fehler-Icon | `setFieldError("document")` aufgerufen |
| `test_presenterSaleEdit_onDocumentPathEdited_unique_setsOk` | Eindeutiges Dokument → Ok-Icon | `setFieldOk("document")` aufgerufen |
| `test_presenterSaleEdit_onOrderNumberEdited_valid_setsOk` | Gültige Ordernummer → Ok-Icon | `setFieldOk("orderNumber")` aufgerufen |
| `test_presenterSaleEdit_onDocumentSelected_writesPathIntoView` | Regression 21.08.2026 (Nessies Bugreport): Drag&Drop ruft `onDocumentSelected()` direkt auf, ohne über `onBrowseDocument()` zu laufen | `view.documentPath()` = übergebener Pfad |
| `test_presenterSaleEdit_onDocumentSelected_newMode_doesNotEarlyReturn` | Neu-Modus → Vorschau wird geöffnet | `openPdfPreview()` aufgerufen |
| `test_presenterSaleEdit_onDocumentSelected_nonLatestSale_earlyReturn` | Nicht-letzter Verkauf → kein Parse | `setUiBusy(true)` nicht aufgerufen |
| `test_presenterSaleEdit_onSave_nonLatestSale_resetsButtonLabel` | Nicht-letzter Verkauf gespeichert → Button zurückgesetzt | `canRemove=false`, `isLastSale=false` |

---

ViewSaleEdit:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewSaleEdit_canBeConstructed` | Dialog öffnet ohne Absturz | Fenstertitel enthält "Verkäufe" |
| `test_viewSaleEdit_initialValues` | Alle Felder starten mit Standardwerten | Alle numerischen Felder = 0.0, Texte leer |
| `test_viewSaleEdit_depotNumberCombo_populatedFromConfig` | ComboBox aus Documents.xml befüllt | `count()` ≥ 1 |
| `test_viewSaleEdit_hasMissingRequiredFields_initiallyTrue` | Direkt nach Konstruktion fehlen Pflichtfelder | Liste enthält depotNumber, orderNumber, volume, salePrice |
| `test_viewSaleEdit_hasMissingRequiredFields_falseAfterAllSet` | Nach Setzen aller Pflichtfelder | `hasMissingRequiredFields()` = false |
| `test_viewSaleEdit_markMissingFieldsAsFailed_doesNotCrash` | Auf leerem Formular | Kein Absturz |
| `test_viewSaleEdit_clearForm_resetsAllFields` | `clearForm()` → Standardwerte | Alle Eingabefelder auf 0 / leer |
| `test_viewSaleEdit_clearForm_restoresEditableFields` | Nach `setButtonStates(false,false,true)` + `clearForm()` | Keine deaktivierten Eingabefelder mehr |
| `test_viewSaleEdit_setFieldOk_doesNotOverwriteWithEmptyValue` | `setFieldOk("orderNumber", "")` → Widget-Text unverändert | Bestehender Wert bleibt erhalten |
| `test_viewSaleEdit_setFieldOk_writesValueWhenNonEmpty` | `setFieldOk("orderNumber", "ORD-S-456")` → Widget aktualisiert | `orderNumber()` = "ORD-S-456" |
| `test_viewSaleEdit_setFieldError_doesNotCrash` | Fehler-Icon auf gültigem + unbekanntem Feld | Kein Absturz |
| `test_viewSaleEdit_setButtonStates_noSelection_addLabelHinzufuegen` | `setButtonStates(false,false,false)` | Button-Text = "Hinzufügen" |
| `test_viewSaleEdit_setButtonStates_isEdit_saveLabelSpeichern` | `setButtonStates(true,true,true)` | Button-Text = "Speichern" |
| `test_viewSaleEdit_setButtonStates_canRemoveFalse_removeDisabled` | `canRemove=false` | Entfernen-Button deaktiviert |
| `test_viewSaleEdit_setButtonStates_canRemoveTrue_removeEnabled` | `canRemove=true` | Entfernen-Button aktiv |
| `test_viewSaleEdit_setButtonStates_notLastSale_fieldsDisabled` | `isLastSale=false, isEdit=true` | Ordernummer-Feld deaktiviert |
| `test_viewSaleEdit_setButtonStates_isLastSale_fieldsEnabled` | `isLastSale=true` | Ordernummer-Feld aktiv |

---

ViewSaleEdit — populateOverview:

@note Migration auf OverviewTabWidget (16.07.2026, siehe ARCHITECTURE.md):
alle Tests in diesem Abschnitt und in "ViewSaleEdit — Tab-Klick-Logik" wurden
von `findChild<QTabWidget*>()` auf `findChild<OverviewTabWidget*>()`
umgestellt — reiner Typ-Austausch, da `count()/widget()/tabText()/
currentIndex()/setCurrentIndex()` bewusst identisch zur bisherigen
`QTabWidget`-API benannt sind. Die beiden vorherigen Klick-Slots
`onOverviewRowActivated()`/`onUebersichtRowActivated()` entfielen ersatzlos;
das beobachtbare Verhalten (siehe "ViewSaleEdit — Tab-Klick-Logik" unten)
bleibt unveraendert, da es jetzt `OverviewTabWidget` intern uebernimmt.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewSaleEdit_populateOverview_emptyList_overviewWithHint` (**19.11.2026**, vorher `_emptyList_noTabs`) | Leere Liste → Übersicht mit Hinweis | `tabs->count()` = 1, Titel "Übersicht (…)", eine Zeile "Keine Verkäufe vorhanden." |
| `test_viewSaleEdit_populateOverview_singleYear_twoTabs` | 1 Verkauf in 2024 → 2 Tabs | Tab 0 = "Übersicht", Tab 1 enthält "2024" |
| `test_viewSaleEdit_populateOverview_twoYears_threeTabs` | Verkäufe in 2023 + 2024 → 3 Tabs | `count()` = 3 |
| `test_viewSaleEdit_populateOverview_jahresTabsDescendingByYear` | Neuestes Jahr zuerst | Tab 1 = 2024, Tab 2 = 2022 |
| `test_viewSaleEdit_populateOverview_jahresTabHasFiveColumns` | Jahres-Tab hat 5 Spalten | `columnCount()` = 5 (Datum, Anteile, Auszahlung, G/V, Dokument) |
| `test_viewSaleEdit_populateOverview_guidStoredInDateColumn` | GUID in Spalte 0, `Qt::UserRole` | `item(0,0)->data(UserRole)` = sale.guid() |
| `test_viewSaleEdit_populateOverview_repopulateReplacesOldTabs` | Zweiter Aufruf ersetzt alle Tabs | Alte Tabs verschwunden, neue korrekt |
| `test_viewSaleEdit_populateOverview_docIconWhenPathSet` | Dokument-Pfad gesetzt → `QLabel` als CellWidget | `tbl->cellWidget(0,4)` nicht null |
| `test_viewSaleEdit_populateOverview_docDashWhenNoPath` | Kein Dokument → "-" in Spalte 4 | `item(0,4)->text()` = "-", kein CellWidget |
| `test_viewSaleEdit_populateOverview_uebersichtTabHasTable` | Übersicht-Tab enthält QTableWidget | `dataTable` nicht null, 4 Spalten, 1 Zeile |
| `test_viewSaleEdit_populateOverview_jahresTabRowCount` | Zeilenanzahl = Anzahl Verkäufe | 3 Verkäufe → `rowCount()` = 3 |
| `test_viewSaleEdit_populateOverview_tabTitleContainsTotal` | Tab-Titel enthält Gesamtbetrag und "€" | Titel enthält "€" |

---

ViewSaleEdit — Tab-Klick-Logik:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewSaleEdit_uebersichtClick_jumpsToYearTab` | Klick auf 2024-Zeile im Übersicht-Tab | `tabs->currentIndex()` = Index des 2024-Tabs |
| `test_viewSaleEdit_uebersichtRowSelection_isEnabled` | Übersicht-Tab hat SelectRows | `selectionBehavior()` = `SelectRows` |
| `test_viewSaleEdit_jahresTab_hasSelectRows` | Jahres-Tab hat SelectRows | `selectionBehavior()` = `SelectRows` |
| `test_viewSaleEdit_tabChange_clearsOldSelection` | Tab-Wechsel leert Selektion im verlassenen Tab | `selectedItems()` leer nach Wechsel |
| `test_viewSaleEdit_tabChange_selectsFirstRowInJahresTab` | Wechsel zu Jahres-Tab selektiert Zeile 0 | `currentRow()` = 0 |
| `test_viewSaleEdit_tabChange_noAutoSelectInUebersicht` | Wechsel zu Übersicht-Tab — keine Autoauswahl | `selectedItems()` leer |
| `test_viewSaleEdit_tabChange_toJahresTab_selectsFirstRow` | Wechsel zu Jahres-Tab selektiert Zeile 0 | Selektion nicht leer, `currentRow()` = 0 |
| `test_viewSaleEdit_tabChange_backToUebersicht_clearsJahresSelection` | Zurück zu Übersicht → Jahres-Tab-Selektion geleert | `selectedItems()` leer |

---

ViewSaleEdit — Details-Button:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewSaleEdit_detailsButton_enabledInNewMode` | Neu-Modus → Details-Button aktiv | `btn->isEnabled()` = true |
| `test_viewSaleEdit_detailsButton_enabledInEditMode` | Edit-Modus → Details-Button aktiv | `btn->isEnabled()` = true |
| `test_viewSaleEdit_detailsButton_enabledForNonLatestSale` | Älterer Verkauf (Read-only) → Details-Button aktiv | `btn->isEnabled()` = true |
| `test_viewSaleEdit_loadSale_clearedByReset` | `loadSale()` befüllt Felder; `clearForm()` setzt zurück | volume/salePrice = 0, orderNumber leer |

PresenterSaleEdit — Herkunft der FIFO-Zuteilung (neu 05.09.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenterSaleEdit_buyDetails_newSale_originIsPreview` | Neuer Verkauf, nichts geladen | `origin` = `PreviewNewSale` |
| `test_presenterSaleEdit_buyDetails_latestSale_originIsRecalculated` | Jüngster Verkauf geladen, Zuteilung wird live neu gerechnet | `origin` = `RecalculatedLatestSale` |
| `test_presenterSaleEdit_buyDetails_olderSale_originIsStored` | Älterer, read-only Verkauf | `origin` = `StoredAllocation` |

@note Diese drei Tests prüfen den Zustand, der über
`IViewSaleEdit::showBuyDetails()` an die View geht — `StubViewSaleEdit`
schneidet die `SaleBuyDetailSummary` ohnehin schon mit
(`lastBuyDetails`). Die Zuordnung von Zustand zu Beschriftungstext liegt in
`ViewSaleEdit::showBuyDetails()` hinter `QDialog::exec()` und bleibt
manuell zu prüfen (siehe unten). Vor dem Bugfix vom 05.09.2026 stand hier
ein einzelnes `bool editMode`, das die beiden unteren Fälle nicht
unterscheiden konnte.

Nicht unit-testbar (bewusste Entscheidung):
`onShowDetails()` öffnet `QDialog::exec()` und blockiert die Ereignisschleife —
der Dialog selbst ist daher nicht direkt unit-testbar. Dies betrifft:

- Die 13-spaltige "Verwendete Käufe"-Tabelle
  (Datum | Anteile | x | Kaufkurs | = | Kaufsumme | + | Kosten | - | Rabatt | = | Gesamt | Dokument-Icon, seit 17.07.2026 ohne Spaltenkopf-Text)
- Den Doppelklick-Dokument-Vorschau-Dialog
- Die 5-gliedrige G/V-Zusammenfassung
  (Ges. Anteile . Ges. Verkauf - Ges. Kauf inkl. Kosten - Verkaufsgebuehren/Steuern = G/V)
- Die Beschriftung der Kopfzeile und des kursiven Fuss-Hinweises je
  `FifoAllocationOrigin` (05.09.2026). Der zugrunde liegende Zustand ist
  ueber die drei Presenter-Tests oben abgedeckt, die daran haengenden Texte
  und Farben nicht.

Die Dok-Icon-Logik (`setCellWidget` + Icon-Auswahl nach Dateiendung) ist identisch
zum bereits abgedeckten `populateOverview`-Muster
(`test_viewSaleEdit_populateOverview_docIconWhenPathSet` /
`test_viewSaleEdit_populateOverview_docDashWhenNoPath`). Neue Tests wuerden
keinen zusaetzlichen Mehrwert bringen.

Der Dokumentpfad-Lookup für ältere, nicht editierbare Verkäufe verwendet
`m_allBuys` (alle Käufe inkl. vollständig verkaufter) — befüllt durch
`setAllBuys()` im Presenter-Konstruktor. Dadurch können auch Käufe mit
`volumeSold == volume` korrekt nachgeschlagen werden. Für neue Verkäufe und
für das Bearbeiten des jüngsten Verkaufs (seit Phase 2c der
Aktiensplit-Behandlung, 07.08.2026, siehe ARCHITECTURE.md "SalesForm-
Details") läuft der Lookup stattdessen über `m_availableBuys`, befüllt über
`loadAvailableBuysForDepotExcludingSale()`.

---

Konfiguration & Settings:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_configurations_webSitesLoaded` | WebSites.xml ladbar | `Success`, `count()` > 0 |
| `test_configurations_documentsLoaded` | Documents.xml ladbar | `Success`, `count()` > 0 |
| `test_apiSettings_saveYahooKey` | Yahoo API-Key gespeichert | `apiKeyYahoo()` = gesetzter Wert |

Split-Hinweis (ergänzt 09.08.2026, Phase 3b) — wortgleiche Verdrahtung wie in
BuysForm:

| Test | Prüft |
| ---- | ----- |
| `test_presenterSaleEdit_setsSplitHintOnConstruction` | Hinweis wird beim Öffnen gesetzt |
| `test_presenterSaleEdit_noSplits_hintSaysNoSplit` | `hasSplit` = false, Tooltip leer |
| `test_presenterSaleEdit_splitAfterSaleDate_hintIsActive` | `hasSplit` = true, Text enthält "20:1" |
| `test_presenterSaleEdit_splitBeforeSaleDate_hintIsInactive` | Verkauf nach dem Split → false |
| `test_presenterSaleEdit_onDateEdited_refreshesHint` | Datumswechsel schaltet den Hinweis um |
| `test_presenterSaleEdit_usesSalePriceNotBuyPrice` | Verkaufspreis geht ein (2.000 / 20 = 100) |

@note `test_..._usesSalePriceNotBuyPrice` fängt den wahrscheinlichsten Fehler
beim Übertragen aus der Buy-Variante ab. Der Test prüft die konkrete Zahl
statt nur die Anwesenheit eines Textes — sonst liefe er auch dann grün, wenn
versehentlich die Stückzahl statt des Preises umgerechnet würde.

Feldschlüssel-Tabellen (ergänzt 28.08.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_saleEdit_everyKnownXmlNameHasAViewField` | Jeder Name aus `knownXmlNames()` hat einen Feldschlüssel | `xmlNameToViewField()` liefert nie leer |
| `test_saleEdit_everyViewFieldIsRegisteredInTheDialog` | Jeder Feldschlüssel ist im echten Dialog registriert | `setFieldOk(key, "")` = true |
| `test_saleEdit_priceMapsToSalePriceNotPrice` | Die Abweichung dieses Formulars | `Price` → `salePrice`, und `"price"` wird abgewiesen |
| `test_saleEdit_documentFieldKeyIsRegistered` | Reines Statusfeld ohne Eingabefeld | `setFieldOk("document", "")` = true |
| `test_saleEdit_requiredXmlNamesAreSubsetOfKnown` | Jeder Pflichtname wird auch gesucht | `knownXmlNames().contains(name)` |
| `test_saleEdit_setFieldOk_unknownFieldKey_isRejected` | Tippfehler-Schlüssel wird abgewiesen | `setFieldOk()` = false + `qWarning` |
| `test_saleEdit_setFieldError_unknownFieldKey_warns` | Dasselbe für die `void`-Schwester | `qWarning` kommt |

Gleiches Muster wie in `tst_shareaddform`/`tst_buysform`, hier aber mit dem
höchsten Ertrag der drei Runden. Dieses Formular ist das einzige, dessen
Feldschlüssel von den Namen im Beleg abweichen: `Price` wird zu `salePrice`,
und drei Steuerfelder kommen hinzu, die es sonst nirgends gibt.

@note `test_saleEdit_priceMapsToSalePriceNotPrice` prüft beide Richtungen, und
die zweite ist die interessantere: `"price"` muss vom Dialog ABGEWIESEN
werden. Der Test hält damit eine Abwesenheit fest — die Sorte Zusage, die beim
nächsten Vereinheitlichungsversuch als Erstes verlorengeht. Kopierte jemand
die Tabelle aus `PresenterBuyEdit` herüber, weil sie zu neun Zehnteln gleich
aussieht, ginge ausgerechnet der Verkaufspreis still verloren.

---

### tests/forms/ — DividendForm

Executable: `tst_dividendform` (Datei `tests/forms/tst_dividendform.cpp`)  
Klassen unter Test: `ModelDividendEdit`, `PresenterDividendEdit`, `ViewDividendEdit`

@note Zur Auslagerung (22.08.2026): `TestDividendForm` lief bis dahin in
`tst_mainwindow` mit und ist mit seinen beiden Stubs unverändert nach
`tst_dividendform.cpp` umgezogen — 127 Testmethoden, keine neue, keine
weggefallene. Vorlage war `tst_buysform`, das genauso aus derselben Datei
herausgelöst wurde. Die DividendForm-Quellen bleiben in den Quellenlisten von
`tst_mainwindow` und `tst_shareeditform`, weil `MainWindow`/`ViewShareEdit` sie
zur Compile-Zeit brauchen; getestet werden sie dort nicht mehr.
Das eigene `main()` setzt `QLocale::setDefault(QLocale::German)` vor der
`QApplication` — die Tests vergleichen formatierte Beträge (`"1,50"`,
`"0,0000 %"`) und liefen zuvor unter der Locale-Vorgabe von `tst_mainwindow`.

@note Stub-Pattern: `StubViewDividendEdit` und `StubModelDividendEdit` implementieren
die jeweiligen Interfaces ohne echte UI oder Datenbank.
`StubModelDividendEdit::loadShare()` gibt ein ungültiges `ShareObject{}` zurück —
die WKN/ISIN-Prüfung im Presenter wird damit übersprungen (korrekt für Unit-Tests).
`StubModelDividendEdit::findClosingPriceForDate()` ist über `hasClosingPrice` /
`closingPriceToReturn` konfigurierbar und zeichnet den letzten Aufruf auf
(`findClosingPriceForDateCalled`, `lastClosingPriceShareGuid`, `lastClosingPriceDate`).
`StubViewDividendEdit::setFieldOk()` zeichnet Feld, Wert und Tooltip des letzten
Aufrufs auf (`lastFieldOkField/-Value/-Tooltip`) und schreibt den Wert für
`priceAtPayday` zusätzlich zurück in `m_priceAtPayday`, analog zum echten
`ViewDividendEdit`-Verhalten.

Seit 11.08.2026 (Phase 3c) hat `StubModelDividendEdit` einen `splits`-Member
und implementiert `loadSplits()`; `StubViewDividendEdit::populateOverview()`
legt die übergebenen Splits in `lastOverviewSplits` ab.

ViewDividendEdit / PresenterDividendEdit — Split-Marker (Phase 3c, 11.08.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewDividendEdit_populateOverview_belegRowKeepsBelegVolumeWithMarker` | Ausschüttung 2021, Split 20:1 danach | Belegzeile bleibt in Beleg-Skala, trägt Marker und Tooltip |
| `test_viewDividendEdit_populateOverview_withoutSplitHasNoMarker` | Aktie ohne Splits | Kein Marker, kein Tooltip |
| `test_viewDividendEdit_populateOverview_footerVolumeIsDash` | Zwei Ausschüttungen im selben Jahr, kein Split | Anteile-Summe ist "-" mit Tooltip, Dividenden-Summe wird weiterhin gebildet |
| `test_presenterDividendEdit_populateOverview_passesSplitsAsParameter` | Presenter-Verdrahtung | Splits kommen als Parameter an, nicht über einen Setter |

@note Der Strich in der Fusszeile steht unabhängig von Splits — die Summe war
schon vorher bedeutungslos (Anteile verschiedener Auszahlungstage). Genau das
prüft der dritte Test bewusst OHNE Split.

ModelDividendEdit (Datenbanktests):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_modelDividendEdit_addDividend_success` | Dividende gespeichert | `loadDividends()` gibt 1 Eintrag zurück |
| `test_modelDividendEdit_updateDividend_success` | Dividende aktualisiert | Neuer Rate-Wert in DB |
| `test_modelDividendEdit_removeDividend_success` | Dividende gelöscht | `loadDividends()` leer danach |
| `test_modelDividendEdit_documentExists_notFound_returnsFalse` | Pfad nicht in DB | `documentExists()` = false |
| `test_modelDividendEdit_documentExists_emptyPath_returnsFalse` | Leerer Pfad | Early Return = false |
| `test_modelDividendEdit_loadDividends_orderedByDate` | Dividenden nach Datum aufsteigend | `dateTime[0]` < `dateTime[1]` |
| `test_modelDividendEdit_findClosingPriceForDate_found_returnsTrue` | Schlusskurs für Datum in `daily_values` vorhanden | Rückgabe `true`, `outPrice` = gespeicherter Closing-Wert |
| `test_modelDividendEdit_findClosingPriceForDate_notFound_returnsFalse` | Kein Eintrag für Datum in `daily_values` | Rückgabe `false` |
| `test_modelDividendEdit_findClosingPriceForDate_zeroClosing_returnsFalse` | Eintrag vorhanden, aber `closing` = 0 | Rückgabe `false` (kein sinnvoller Kurs) |

---

PresenterDividendEdit (via StubView + StubModel):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenterDividendEdit_construction_loadsOverview` | Konstruktor lädt Dividenden und befüllt Übersicht | `view.populateOverviewCalled` = true |
| `test_presenterDividendEdit_construction_clearsForm` | Formular nach Konstruktion leer | `view.clearFormCalled` = true |
| `test_presenterDividendEdit_construction_setsButtonStates_noSelection` | Initialer Button-Zustand | `canRemove=false`, `isEdit=false` |
| `test_presenterDividendEdit_onSave_newDividend_callsAddDividend` | Neue Dividende → `addDividend()` | `model.addDividendCalled` = true |
| `test_presenterDividendEdit_onSave_newDividend_emitsDataChanged` | Neue Dividende → Signal | `dataChanged` emittiert |
| `test_presenterDividendEdit_onSave_newDividend_jumpsToOverviewTab` | Neue Dividende → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterDividendEdit_onSave_missingFields_showsError` | Pflichtfelder fehlen → Fehler | `view.lastError` nicht leer, kein `addDividend` |
| `test_presenterDividendEdit_onSave_documentDuplicate_showsError` | Dokument bereits vergeben → Fehler | `view.lastError` nicht leer, kein `addDividend` |
| `test_presenterDividendEdit_onSave_modelError_showsError` | DB-Fehler beim Speichern → Fehler | `view.lastError` nicht leer, kein `addDividend` |
| `test_presenterDividendEdit_onRowSelected_loadsAndSetsButtonStates` | Dividende laden → Felder befüllt, Button-Zustand gesetzt | `loadDividendCalled` = true, `canRemove=true`, `isEdit=true` |
| `test_presenterDividendEdit_onRowSelected_emptyGuid_resetsForm` | Leere GUID → Reset | `view.clearFormCalled` = true |
| `test_presenterDividendEdit_onSave_existingDividend_callsUpdateDividend` | Bestehende Dividende → `updateDividend()` | `model.updateDividendCalled` = true, kein `addDividend` |
| `test_presenterDividendEdit_onSave_existingDividend_emitsDataChanged` | Bestehende Dividende gespeichert → Signal | `dataChanged` emittiert |
| `test_presenterDividendEdit_onSave_existingDividend_jumpsToOverviewTab` | Bestehende Dividende → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterDividendEdit_onRemove_callsModel` | Löschen → `removeDividend()` | `model.removeDividendCalled` = true |
| `test_presenterDividendEdit_onRemove_emitsDataChanged` | Löschen → Signal | `dataChanged` emittiert |
| `test_presenterDividendEdit_onRemove_anyDividend_canBeRemoved` | **Jede** Dividende löschbar (auch ältere) | `canRemove=true` für älteren Eintrag; kein Fehler |
| `test_presenterDividendEdit_onRemove_noSelection_doesNothing` | Kein Eintrag ausgewählt → kein Aufruf | `model.removeDividendCalled` = false |
| `test_presenterDividendEdit_onReset_setsButtonStates_noSelection` | Reset → Button-Zustand zurückgesetzt | `canRemove=false`, `isEdit=false` |
| `test_presenterDividendEdit_onReset_jumpsToOverviewTab` | Reset → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterDividendEdit_onDocumentPathEdited_duplicate_setsError` | Duplikat-Dokument → Fehler-Icon | kein Absturz, Error-Pfad ausgeführt |
| `test_presenterDividendEdit_onDocumentPathEdited_unique_setsOk` | Eindeutiges Dokument → Ok-Icon | kein Absturz, Ok-Pfad ausgeführt |
| `test_presenterDividendEdit_onDocumentSelected_writesPathIntoView` | Regression 21.08.2026 (Nessies Bugreport): Drag&Drop ruft `onDocumentSelected()` direkt auf, ohne über `onBrowseDocument()` zu laufen | `view.documentPath()` = übergebener Pfad |
| `test_presenterDividendEdit_onClose_closesView` | `onClose()` → View geschlossen | `view.closed` = true |
| `test_presenterDividendEdit_onForeignCurrencyToggled_callsView` | FC-Toggle → kein Absturz | true/false beide ohne Fehler |

---

ViewDividendEdit — Fremdwaehrungs-Modus:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewDividendEdit_fcFieldsDisabledByDefault` | FC-Felder initial deaktiviert | `enableForeignCurrency()` = false, `exchangeRatio()` = 1.0 |
| `test_viewDividendEdit_setForeignCurrencyEnabled_true_enablesFields` | `setForeignCurrencyEnabled(true)` → kein Absturz | `exchangeRatio()` lesbar |
| `test_viewDividendEdit_setForeignCurrencyEnabled_false_disablesFields` | true → false → kein Absturz | Felder deaktiviert |
| `test_viewDividendEdit_clearForm_resetsFcCheckbox` | `clearForm()` nach FC-Dividende laden | `enableForeignCurrency()` = false |
| `test_viewDividendEdit_loadDividend_withFC_setsCheckbox` | Dividende mit FC laden | Checkbox angehakt, `exchangeRatio()` korrekt |
| `test_viewDividendEdit_loadDividend_withoutFC_checkboxUnchecked` | Dividende ohne FC laden | Checkbox nicht angehakt |
| `test_presenterDividendEdit_onDateEdited_validDate_setsOk` | Gültiges Datum → Ok-Icon | kein Fehler-Dialog |
| `test_presenterDividendEdit_onDateEdited_sentinelDate_setsError` | Sentinel 2000-01-01 → Error-Icon | Icon-Only, kein Dialog |
| `test_presenterDividendEdit_onDateEdited_dailyValueFound_fillsPriceAtPayday` | Datum geändert, Model liefert Schlusskurs | `findClosingPriceForDate` aufgerufen mit korrektem shareGuid/Datum, `priceAtPayday()` = gelieferter Preis, Tooltip gesetzt |
| `test_presenterDividendEdit_onDateEdited_writesGermanFourDecimalPrice` | Der uebernommene Kurs geht als "204,7150" ins Feld — geprueft wird der geschriebene String, nicht nur der zurueckgelesene Wert (Regression 06.09.2026) |
| `test_presenterDividendEdit_onDateEdited_fourDigitPriceSurvivesReadBack` | 1003,0 wird ohne Tausendertrennzeichen geschrieben und kommt beim Zuruecklesen unveraendert an |
| `test_presenterDividendEdit_onDateEdited_noDailyValue_leavesPriceAtPaydayUnchanged` | Datum geändert, kein Treffer in `daily_values` | `priceAtPayday()` bleibt unverändert (bereits manuell gesetzter Wert bleibt erhalten) |
| `test_presenterDividendEdit_onDateEdited_invalidDate_doesNotQueryDailyValue` | Sentinel-Datum → ungültig | `findClosingPriceForDate` wird **nicht** aufgerufen |

@note Die Lookup-Logik sitzt in der gemeinsamen privaten Hilfsmethode
`applyDailyValuePriceAtPayday()`, die sowohl von `onDateEdited()` als auch von
`populateFromResult()` (direkt nach dem Parsen, mit dem tatsächlich geparsten Datum)
aufgerufen wird. Der zweite Aufrufpfad ist nicht separat unit-getestet — die
Parse-Pipeline hängt an `ParserLib::Parser`/`QProcess` (pdftotext) und ist wie beim
Refresh-Flow (siehe "Erledigt / Archiv") noch nicht gemockt. Manuell verifiziert
am 07.07.2026: Preis wird nach dem Einlesen eines Dividenden-Dokuments korrekt anhand
des geparsten Auszahlungsdatums gesetzt, auch wenn zuvor durch einen beiläufigen
Fokuswechsel auf das Datumsfeld (noch mit Default "heute") ein abweichender
Zwischenwert gesetzt wurde.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenterDividendEdit_onRateEdited_valid_setsOk` | Rate > 0 → Ok-Icon | kein Fehler-Dialog |
| `test_presenterDividendEdit_onRateEdited_zero_setsError` | Rate = 0 → Error-Icon | Icon-Only, kein Dialog |
| `test_presenterDividendEdit_onVolumeEdited_valid_setsOk` | Volume > 0 → Ok-Icon | kein Fehler-Dialog |
| `test_presenterDividendEdit_onPriceAtPaydayEdited_valid_setsOk` | Preis > 0 → Ok-Icon | kein Fehler-Dialog |
| `test_presenterDividendEdit_onPriceAtPaydayEdited_zero_setsError` | Preis = 0 → Error-Icon | Icon-Only, kein Dialog |
| `test_presenterDividendEdit_onTaxEdited_negative_setsError` | Negativer Steuerwert → Error-Icon | Icon-Only, kein Dialog |
| `test_presenterDividendEdit_onTaxEdited_zero_setsOk` | Steuerwert = 0 → Ok-Icon (optional, valide) | kein Fehler-Dialog |
| `test_presenterDividendEdit_onExchangeRatioEdited_valid_setsOk` | FC aktiv + Kurs > 0 → Ok-Icon | kein Fehler-Dialog |
| `test_presenterDividendEdit_onExchangeRatioEdited_zero_setsError` | FC aktiv + Kurs = 0 → Error-Icon | Icon-Only, kein Dialog |
| `test_presenterDividendEdit_onExchangeRatioEdited_fcDisabled_noValidation` | FC nicht aktiv → keine Validierung | kein Fehler trotz Kurs = 0 |

---

ViewDividendEdit:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewDividendEdit_canBeConstructed` | Dialog öffnet ohne Absturz | Fenstertitel enthält "Dividende" |
| `test_viewDividendEdit_initialValues` | Alle Felder starten mit Standardwerten | rate/volume/taxAtSource/priceAtPayday = 0.0, documentPath leer |
| `test_viewDividendEdit_hasMissingRequiredFields_initiallyTrue` | Direkt nach Konstruktion fehlen Pflichtfelder | Liste enthält Dividendensatz, Anteile, Preis der Aktie |
| `test_viewDividendEdit_hasMissingRequiredFields_falseAfterAllSet` | Nach Setzen aller Pflichtfelder | `hasMissingRequiredFields()` = false |
| `test_viewDividendEdit_clearForm_resetsAllFields` | `clearForm()` → Standardwerte | rate = 0.0, volume = 0.0, documentPath leer |
| `test_viewDividendEdit_setButtonStates_noSelection_addLabelHinzufuegen` | `setButtonStates(false, false)` | Button-Text = "Hinzufügen" |
| `test_viewDividendEdit_setButtonStates_isEdit_saveLabelSpeichern` | `setButtonStates(true, true)` | Button-Text = "Speichern" |
| `test_viewDividendEdit_setButtonStates_canRemoveFalse_removeDisabled` | `canRemove=false` | Entfernen-Button deaktiviert |
| `test_viewDividendEdit_setButtonStates_canRemoveTrue_removeEnabled` | `canRemove=true` | Entfernen-Button aktiv |
| `test_viewDividendEdit_allFieldsAlwaysEnabled` | `setButtonStates(true, true)` — kein readOnlyMode | Alle editierbaren Felder aktiviert |
| `test_viewDividendEdit_setFieldOk_depotNumber_unknownIsRejected` | Depotnummer ohne Eintrag in Documents.xml wird abgewiesen (27.08.2026) | `setFieldOk()` = false, `depotNumber()` leer |
| `test_viewDividendEdit_setFieldOk_depotNumber_unknownMarksFieldAsMissing` | Kehrseite: Speichern bleibt blockiert | `hasMissingRequiredFields()` enthält „Depotnummer" |
| `test_viewDividendEdit_markMissingFieldsAsFailed_doesNotCrash` | Auf leerem Formular | Kein Absturz |
| `test_viewDividendEdit_setFieldOk_doesNotOverwriteWithEmptyValue` | `setFieldOk("rate", "")` → Widget-Text unverändert | Bestehender Wert bleibt erhalten |
| `test_viewDividendEdit_setFieldOk_writesValueWhenNonEmpty` | `setFieldOk("rate", "2,00")` → Widget aktualisiert | `rate()` = 2.0 |
| `test_viewDividendEdit_setFieldOk_date_parsesISOFormat` | `setFieldOk("date", "2024-06-15")` → QDateEdit | `date()` = 2024-06-15 |
| `test_viewDividendEdit_setFieldOk_volume_handlesGermanDecimal` | "165,0000" → 165.0 | `volume()` = 165.0 |
| `test_viewDividendEdit_setFieldOk_rate_handlesGermanDecimal` | "1,50" → 1.5 | `rate()` = 1.5 |
| `test_viewDividendEdit_setFieldError_doesNotCrash` | Fehler-Icon auf gültigem + unbekanntem Feld | Kein Absturz |
| `test_viewDividendEdit_clearForm_resetsStatusIcons` | `clearForm()` → alle Felder Untouched | `hasMissingRequiredFields()` = true danach |
| `test_viewDividendEdit_clearForm_resetsDerivedFields` | `clearForm()` nach gesetzten Werten | alle read-only-Felder zeigen 0,00 |
| `test_viewDividendEdit_clearForm_resetsParseStatusBar` | `clearForm()` nach `setParseProgress()` | Kein Absturz |
| `test_viewDividendEdit_setParseProgress_showsValues` | `setParseProgress(50, "...")` | `QProgressBar::value()` = 50 |
| `test_viewDividendEdit_populateOverview_emptyList_overviewWithHint` (**19.11.2026**, vorher `_emptyList_noTabs`) | Leere Liste → Übersicht mit Hinweis | `tabs->count()` = 1, Titel "Übersicht (…)", eine Zeile "Keine Dividenden vorhanden." |
| `test_viewDividendEdit_populateOverview_singleYear_twoTabs` | 1 Dividende in 2024 → 2 Tabs | Tab 0 = "Übersicht", Tab 1 enthält "2024" |
| `test_viewDividendEdit_populateOverview_twoYears_threeTabs` | Dividenden in 2023 + 2024 → 3 Tabs | `count()` = 3 |
| `test_viewDividendEdit_populateOverview_jahresTabsDescendingByYear` | Neuestes Jahr zuerst | Tab 1 = 2024, Tab 2 = 2022 |
| `test_viewDividendEdit_populateOverview_jahresTabHasFiveColumns` | Jahres-Tab hat 5 Spalten | `columnCount()` = 5 (Datum, Rate, Anteile, Dividende, Dokument-Icon ohne Spaltenkopf-Text seit 17.07.2026) |
| `test_viewDividendEdit_populateOverview_jahresTabRowCount` | Zeilenanzahl = Anzahl Dividenden | 3 Dividenden → `rowCount()` = 3 |
| `test_viewDividendEdit_populateOverview_guidStoredInDateColumn` | GUID in Spalte 0, `Qt::UserRole` | `item(0,0)->data(UserRole)` = dividend.guid() |
| `test_viewDividendEdit_populateOverview_docDashWhenNoPath` | Kein Dokument → "-" in Spalte 4 | `item(0,4)->text()` = "-", kein CellWidget |
| `test_viewDividendEdit_populateOverview_tabTitleContainsTotal` | Tab-Titel enthält "€" | Titel enthält "€" |
| `test_viewDividendEdit_populateOverview_repopulateReplacesOldTabs` | Zweiter Aufruf ersetzt alle Tabs | Alte Tabs verschwunden, neue korrekt |
| `test_viewDividendEdit_uebersichtTab_hasTable` | Übersicht-Tab enthält QTableWidget | `dataTable` nicht null, 2 Spalten, 1 Zeile |
| `test_viewDividendEdit_uebersichtClick_jumpsToYearTab` | Klick auf Zeile im Übersicht-Tab | `tabs->currentIndex()` > 0 |
| `test_viewDividendEdit_tabChange_selectsFirstRowInJahresTab` | Wechsel zu Jahres-Tab selektiert Zeile 0 | `currentRow()` = 0 |

Keine Letzter-Eintrag-Einschränkung:
`test_viewDividendEdit_allFieldsAlwaysEnabled` prüft explizit dass nach
`setButtonStates(true, true)` alle editierbaren Felder aktiviert bleiben.
In BuysForm/SalesForm würde dieselbe Konstellation (`isLastBuy=false, isEdit=true`)
den `readOnlyMode` auslösen — im DividendForm gibt es diesen Modus nicht.

Feldschlüssel-Tabellen (ergänzt 28.08.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_dividendEdit_everyKnownXmlNameHasAViewField` | Jeder Name aus `knownXmlNames()` hat einen Feldschlüssel | `xmlNameToViewField()` liefert nie leer |
| `test_dividendEdit_everyViewFieldIsRegisteredInTheDialog` | Jeder Feldschlüssel ist im echten Dialog registriert | `setFieldOk(key, "")` = true |
| `test_dividendEdit_currencyIsRegisteredButSharesItsSymbol` | Der Fund vom 28.08.2026 | `currency` bekannt, aber ohne eigenes Symbol |
| `test_dividendEdit_documentFieldKeyIsRegistered` | Reines Statusfeld ohne Eingabefeld | `setFieldOk("document", "")` = true |
| `test_dividendEdit_requiredXmlNamesAreSubsetOfKnown` | Jeder Pflichtname wird auch gesucht | `knownXmlNames().contains(name)` |
| `test_dividendEdit_setFieldOk_unknownFieldKey_isRejected` | Tippfehler-Schlüssel wird abgewiesen | `setFieldOk()` = false + `qWarning` |
| `test_dividendEdit_setFieldError_unknownFieldKey_warns` | Dasselbe für die `void`-Schwester | `qWarning` kommt |
| `test_dividendEdit_setFieldHint_unknownFieldKey_warns` | Dritter Eingang, nur in diesem Dialog | `qWarning` kommt |

Diese Runde ist die einzige der vier, die einen bestehenden Fehler
aufgedeckt hat: `test_dividendEdit_everyViewFieldIsRegisteredInTheDialog`
wäre vor dem 28.08.2026 an `currency` gescheitert. Der Schlüssel war in
`ViewDividendEdit` nirgends registriert, `setFieldOk()` meldete für ihn
trotzdem Erfolg, und die Optional-Zählung nahm ihn mit. Siehe
ARCHITECTURE.md, "Der Fund: currency war nirgends registriert".

@note `test_dividendEdit_currencyIsRegisteredButSharesItsSymbol` prüft zwei
Dinge in einem: dass der Schlüssel bekannt ist, UND dass er kein eigenes
Statussymbol hat. Der zweite Teil läuft über `setFieldError()` ohne
`QTest::ignoreMessage()` — bliebe die Warnung aus dem Wächter aus, wäre der
Schlüssel unbekannt und der Test fiele über den ersten Teil; käme eine
Warnung, stünde sie im Protokoll. Beides ist die gewünschte Aussage: bekannt,
aber nichts zu färben.

@note Der Dialog wird hier ohne `DocumentsConfig` gebaut (`nullptr`), wie in
den übrigen View-Tests dieser Datei. Die Depotnummern-Liste bleibt dadurch
leer; die Registrierung der Feldschlüssel hängt nicht daran.

### tests/forms/ — BrokeragesForm

Executable: `tst_brokeragesform` (ausgelagert aus `tst_mainwindow` am
26.08.2026, 72 Tests)
Klassen unter Test: `ModelBrokerageEdit`, `PresenterBrokerageEdit`,
`ViewBrokerageEdit`

Der Block lag in `tst_mainwindow.cpp` zusammenhaengend und ist unveraendert
uebernommen. `MainWindow` braucht keiner der Tests, `MainWindow.cpp` ist
deshalb keine Compile-Abhaengigkeit dieses Ziels. Dupliziert wurden die
Helfer `openMemoryDb()`, `insertTestShare()`, `loadSandboxedSettings()` und
`dataTableFromContainer()` — letzterer liest die `QTableWidget`, die
`OverviewTabWidget` als Property `dataTable` am Tab-Container ablegt.

@note Stub-Pattern: `StubViewBrokerageEdit` und `StubModelBrokerageEdit` implementieren
die jeweiligen Interfaces ohne echte UI oder Datenbank.

Linked-Record-Besonderheit: `StubModelBrokerageEdit` kann so konfiguriert werden,
dass `loadBrokerages()` Einträge mit gesetztem `buyGuid` oder `saleGuid` zurückgibt —
damit lässt sich die `isLinkedRecord()`-Logik des Presenters testen.

---

ModelBrokerageEdit (Datenbanktests):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_modelBrokerageEdit_addBrokerage_success` | Standalone-Eintrag gespeichert | `loadBrokerages()` gibt 1 Eintrag zurück |
| `test_modelBrokerageEdit_updateBrokerage_success` | Eintrag aktualisiert | Aktualisierte Werte in DB |
| `test_modelBrokerageEdit_updateDocument_success` | Nur Dokumentpfad aktualisiert | `document()` enthält neuen Pfad |
| `test_modelBrokerageEdit_removeBrokerage_success` | Eintrag gelöscht | `loadBrokerages()` leer danach |
| `test_modelBrokerageEdit_documentExists_notFound_returnsFalse` | Pfad nicht in DB | `documentExists()` = false |
| `test_modelBrokerageEdit_documentExists_emptyPath_returnsFalse` | Leerer Pfad | Early Return = false |
| `test_modelBrokerageEdit_documentExists_excludeGuid` | Eigene GUID beim Editieren ausgeschlossen | `documentExists()` = false |
| `test_modelBrokerageEdit_loadBrokerages_orderedByDate` | Einträge nach Datum aufsteigend | `dateTime[0]` < `dateTime[1]` |

---

PresenterBrokerageEdit (via StubView + StubModel):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_presenterBrokerageEdit_construction_loadsOverview` | Konstruktor lädt Einträge und befüllt Übersicht | `view.populateOverviewCalled` = true |
| `test_presenterBrokerageEdit_construction_clearsForm` | Formular nach Konstruktion leer | `view.clearFormCalled` = true |
| `test_presenterBrokerageEdit_construction_setsButtonStates_noSelection` | Initialer Button-Zustand | `canRemove=false`, `isEdit=false`, `readOnly=false` |
| `test_presenterBrokerageEdit_onSave_newBrokerage_callsAddBrokerage` | Neuer Eintrag → `addBrokerage()` | `model.addBrokerageCalled` = true |
| `test_presenterBrokerageEdit_onSave_newBrokerage_emitsDataChanged` | Neuer Eintrag → Signal | `dataChanged` emittiert |
| `test_presenterBrokerageEdit_onSave_newBrokerage_jumpsToOverviewTab` | Neuer Eintrag → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterBrokerageEdit_onSave_missingFields_showsError` | Pflichtfelder fehlen → Fehler | `view.lastError` nicht leer, kein `addBrokerage` |
| `test_presenterBrokerageEdit_onSave_allFieldsZero_showsError` | Alle vier Felder = 0 → Fehler | `view.lastError` nicht leer, kein `addBrokerage` |
| `test_presenterBrokerageEdit_onSave_onlyRabattSet_success` | Nur Rabatt > 0 (100% Rabatt) → erfolgreich | `model.addBrokerageCalled` = true |
| `test_presenterBrokerageEdit_onSave_onlyProvisionSet_success` | Nur Provision > 0 → erfolgreich | `model.addBrokerageCalled` = true |
| `test_presenterBrokerageEdit_onSave_documentDuplicate_showsError` | Dokument bereits vergeben → Fehler | `view.lastError` nicht leer, kein `addBrokerage` |
| `test_presenterBrokerageEdit_onSave_existingStandalone_callsUpdateBrokerage` | Standalone-Edit → `updateBrokerage()` | `model.updateBrokerageCalled` = true, kein `addBrokerage` |
| `test_presenterBrokerageEdit_onSave_linkedRecord_showsError` | Linked-Edit → vollständig read-only, `showError()` | kein `updateBrokerage`, kein `updateDocument` |
| `test_presenterBrokerageEdit_onRowSelected_standaloneRecord_canRemoveTrue` | Standalone → `canRemove=true` | `readOnly=false` |
| `test_presenterBrokerageEdit_onRowSelected_linkedRecord_canRemoveFalse` | Linked Record → `canRemove=false` | `readOnly=true`, `isEdit=true` |
| `test_presenterBrokerageEdit_onRowSelected_withDocument_opensPdfPreview` | Eintrag mit Dokument → Vorschau geöffnet | `view.openPdfPreviewCalled` = true |
| `test_presenterBrokerageEdit_onRowSelected_withoutDocument_clearsPdfPreview` | Eintrag ohne Dokument → Vorschau geleert | `view.clearPdfPreviewCalled` = true |
| `test_presenterBrokerageEdit_onRowSelected_emptyGuid_resetsForm` | Leere GUID → Reset | `view.clearFormCalled` = true |
| `test_presenterBrokerageEdit_onRemove_standalone_callsModel` | Standalone löschen → `removeBrokerage()` | `model.removeBrokerageCalled` = true |
| `test_presenterBrokerageEdit_onRemove_standalone_emitsDataChanged` | Standalone löschen → Signal | `dataChanged` emittiert |
| `test_presenterBrokerageEdit_onRemove_linkedRecord_showsError` | Linked Record löschen → Fehler | `model.removeBrokerageCalled` = false |
| `test_presenterBrokerageEdit_onRemove_noSelection_doesNothing` | Kein Eintrag ausgewählt → kein Aufruf | `model.removeBrokerageCalled` = false |
| `test_presenterBrokerageEdit_onReset_clearsForm` | Reset → Formular geleert | `view.clearFormCalled` = true |
| `test_presenterBrokerageEdit_onReset_clearsPdfPreview` | Reset → PDF-Vorschau geleert | `view.clearPdfPreviewCalled` = true |
| `test_presenterBrokerageEdit_onReset_jumpsToOverviewTab` | Reset → Übersicht-Tab | `showOverviewTab()` aufgerufen |
| `test_presenterBrokerageEdit_onReset_setsButtonStates_noSelection` | Reset → Button-Zustand zurückgesetzt | `canRemove=false`, `isEdit=false`, `readOnly=false` |
| `test_presenterBrokerageEdit_onValuesChanged_updatesGesamtGebuehren` | Fee-Änderung → `setGesamtGebuehren()` | Wert = provision + brokerFee + traderFee |
| `test_presenterBrokerageEdit_onDocumentPathEdited_duplicate_showsError` | Duplikat-Dokument → Fehler | `view.lastError` nicht leer |
| `test_presenterBrokerageEdit_onDocumentPathEdited_unique_noError` | Eindeutiges Dokument → kein Fehler | `view.lastError` leer |
| `test_presenterBrokerageEdit_onClose_closesView` | `onClose()` → View geschlossen | `view.closed` = true |

---

ViewBrokerageEdit:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewBrokerageEdit_canBeConstructed` | Dialog öffnet ohne Absturz | Fenstertitel enthält "Kosten" |
| `test_viewBrokerageEdit_initialValues` | Alle Felder starten mit Standardwerten | provision/brokerFee/traderFee/reduction = 0.0, documentPath leer |
| `test_viewBrokerageEdit_hasMissingRequiredFields_initiallyTrue` | Datum defaultet auf "heute" (kein Sentinel) → direkt nach Konstruktion fehlt nichts; Laden eines Datensatzes mit Sentinel-Datum löst die Pflichtfeld-Prüfung aus | `hasMissingRequiredFields()` = false nach Konstruktion, = true nach Laden des Sentinel-Datums, Liste enthält "date" |
| `test_viewBrokerageEdit_hasMissingRequiredFields_falseAfterDateSet` | Nach Setzen des Datums | `hasMissingRequiredFields()` = false |
| `test_viewBrokerageEdit_clearForm_resetsAllFields` | `clearForm()` → Standardwerte | provision = 0.0, documentPath leer |
| `test_viewBrokerageEdit_clearForm_restoresEditableFields` | Nach `setButtonStates(false,true,true)` + `clearForm()` | Alle Felder wieder enabled |
| `test_viewBrokerageEdit_setButtonStates_noSelection_addLabelHinzufuegen` | `setButtonStates(false,false,false)` | Button-Text = "Hinzufügen" |
| `test_viewBrokerageEdit_setButtonStates_isEdit_saveLabelSpeichern` | `setButtonStates(true,true,false)` | Button-Text = "Speichern" |
| `test_viewBrokerageEdit_setButtonStates_canRemoveFalse_removeDisabled` | `canRemove=false` | Entfernen-Button deaktiviert |
| `test_viewBrokerageEdit_setButtonStates_canRemoveTrue_removeEnabled` | `canRemove=true` | Entfernen-Button aktiv |
| `test_viewBrokerageEdit_setButtonStates_readOnly_feeFieldsDisabled` | `readOnly=true` | Provision/Courtage/Handelsplatz/Rabatt/Datum, Browse-Button **und Speichern-Button** deaktiviert |
| `test_viewBrokerageEdit_setButtonStates_notReadOnly_feeFieldsEnabled` | `readOnly=false` | Alle Felder enabled |
| `test_viewBrokerageEdit_setGesamtGebuehren_updatesField` | `setGesamtGebuehren(12.50)` | read-only Feld zeigt "12,50" |
| `test_viewBrokerageEdit_setBrokerageReduction_positiveGreen` | Positiver Wert → grüner Hintergrund | StyleSheet enthält grüne Farbe |
| `test_viewBrokerageEdit_setBrokerageReduction_negativeRed` | Negativer Wert → roter Hintergrund | StyleSheet enthält rote Farbe |
| `test_viewBrokerageEdit_clearPdfPreview_doesNotCrash` | `clearPdfPreview()` ohne geladenes Dokument | Kein Absturz |
| `test_viewBrokerageEdit_openPdfPreview_nonExistentFile_doesNotCrash` | `openPdfPreview()` mit ungültigem Pfad | Kein Absturz |
| `test_viewBrokerageEdit_markMissingFieldsAsFailed_doesNotCrash` | Auf leerem Formular | Kein Absturz |

---

ViewBrokerageEdit — populateOverview:

@note Migration auf OverviewTabWidget (16.07.2026, siehe ARCHITECTURE.md):
alle Tests in diesem Abschnitt (inkl. "Linked-Record / readOnly-Besonderheit"
unten) wurden von `findChild<QTabWidget*>()` auf
`findChild<OverviewTabWidget*>()` umgestellt — reiner Typ-Austausch, da
`count()/widget()/tabText()/currentIndex()/setCurrentIndex()` bewusst
identisch zur bisherigen `QTabWidget`-API benannt sind. Die beiden
vorherigen Klick-Slots `onOverviewRowActivated()`/`onUebersichtRowActivated()`
entfielen ersatzlos; das beobachtbare Verhalten (Klick auf Jahres-Zeile lädt
Kosteneintrag, Klick auf Übersicht-Zeile springt zum Jahres-Tab) bleibt
unverändert, da es jetzt `OverviewTabWidget` intern übernimmt. Die
Dokument-Spalte (Index 5) war zunächst fest auf `120`px gesetzt statt
Stretch, analog zum Bugfix in `ViewSaleEdit`; seit der globalen
Vereinheitlichung am 17.07.2026 (siehe ARCHITECTURE.md, "Dokument-Spalten:
Breite auf 36px vereinheitlicht") fix `36`px, ohne Spaltenkopf-Text.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_viewBrokerageEdit_populateOverview_emptyList_overviewWithHint` (**19.11.2026**, vorher `_emptyList_noTabs`) | Leere Liste → Übersicht mit Hinweis | `tabs->count()` = 1, Titel "Übersicht (…)", eine Zeile "Keine Kosten vorhanden." |
| `test_viewBrokerageEdit_populateOverview_amountsWithEuroAndFooterDash` (**19.11.2026**) | Ein Eintrag 2024 | Ges. Gebühren, Rabatt, Netto-Kosten enden auf " €" (vorher ohne); Fußzeile Netto mit " €", Dokument-Spalte "-" (vorher leer) |
| `test_viewBrokerageEdit_populateOverview_singleYear_twoTabs` | 1 Eintrag in 2024 → 2 Tabs | Tab 0 = "Übersicht", Tab 1 enthält "2024" |
| `test_viewBrokerageEdit_populateOverview_twoYears_threeTabs` | Einträge in 2023 + 2024 → 3 Tabs | `count()` = 3 |
| `test_viewBrokerageEdit_populateOverview_jahresTabsDescendingByYear` | Neuestes Jahr zuerst | Tab 1 = 2024, Tab 2 = 2022 |
| `test_viewBrokerageEdit_populateOverview_uebersichtTabHasTable` | Übersicht-Tab enthält QTableWidget | `dataTable` nicht null, 2 Spalten |
| `test_viewBrokerageEdit_populateOverview_jahresTabHasSixColumns` | Jahres-Tab hat 6 Spalten | Datum, Typ, Ges. Gebühren, Rabatt, Netto-Kosten, Dokument-Icon ohne Spaltenkopf-Text seit 17.07.2026 |
| `test_viewBrokerageEdit_populateOverview_guidStoredInDateColumn` | GUID in Spalte 0, `Qt::UserRole` | `item(0,0)->data(UserRole)` = brokerage.guid() |
| `test_viewBrokerageEdit_populateOverview_typColumnStandaloneIsSonstig` | Standalone-Eintrag → "Sonstig" | `item(0,1)->text()` = "Sonstig" |
| `test_viewBrokerageEdit_populateOverview_typColumnLinkedBuyIsKauf` | `buyGuid` gesetzt → "Kauf" | `item(0,1)->text()` = "Kauf" |
| `test_viewBrokerageEdit_populateOverview_typColumnLinkedSaleIsVerkauf` | `saleGuid` gesetzt → "Verkauf" | `item(0,1)->text()` = "Verkauf" |
| `test_viewBrokerageEdit_populateOverview_docIconWhenPathSet` | Dokument-Pfad gesetzt → `QLabel` als CellWidget | `tbl->cellWidget(0,5)` nicht null |
| `test_viewBrokerageEdit_populateOverview_docDashWhenNoPath` | Kein Dokument → "-" in Spalte 5 | `item(0,5)->text()` = "-", kein CellWidget |
| `test_viewBrokerageEdit_populateOverview_tabTitleContainsTotal` | Tab-Titel enthält "€" | Titel enthält "€" |
| `test_viewBrokerageEdit_populateOverview_repopulateReplacesOldTabs` | Zweiter Aufruf ersetzt alle Tabs | Alte Tabs verschwunden, neue korrekt |
| `test_viewBrokerageEdit_uebersichtClick_jumpsToYearTab` | Klick auf Zeile im Übersicht-Tab | `tabs->currentIndex()` > 0 |
| `test_viewBrokerageEdit_tabChange_selectsFirstRowInJahresTab` | Wechsel zu Jahres-Tab selektiert Zeile 0 | `currentRow()` = 0 |

Linked-Record / readOnly-Besonderheit:
`test_viewBrokerageEdit_setButtonStates_readOnly_feeFieldsDisabled` prüft explizit
dass bei `readOnly=true` alle Gebührenfelder und Datum/Uhrzeit deaktiviert werden.
Im Gegensatz zu BuysForm/SalesForm (wo `readOnlyMode` über `isLastBuy` gesteuert wird)
kommt der `readOnly`-Parameter hier direkt von der Linked-Record-Erkennung im Presenter.

@note Zur Testklasse: Anders als SalesForm und DividendForm (beide seit
22.08.2026 mit eigenem Testziel, `tst_salesform` bzw. `tst_dividendform`)
laufen alle BrokeragesForm-Tests in `TestMainWindow`, da
BrokeragesForm zusammen mit BuysForm im selben `tst_mainwindow`-Abschnitt geführt wird.
`StubViewBrokerageEdit` und `StubModelBrokerageEdit` sind entsprechend dort als
file-globale Klassen vor `TestMainWindow` definiert.

---

### tests/forms/ — OwnMessageBox

Executable: `tst_ownmessagebox` (eigenes Ziel seit 22.08.2026, zuvor Teil von
`tst_mainwindow`)

@note Stub-Pattern: Kein Stub nötig — `OwnMessageBox` hat keine externe
Abhängigkeit zu Datenbank oder komplexen Interfaces. Alle Tests arbeiten
direkt mit dem Widget.

@note Zu statischen Methoden: `critical()`, `information()` und
`question()` rufen intern `exec()` auf und blockieren die Ereignisschleife —
sie sind daher nicht direkt unit-testbar. Stattdessen wird der Konstruktor
direkt verwendet und das Ergebnis von Button-Klicks über
`QMetaObject::invokeMethod` mit `Qt::DirectConnection` geprüft.

TestOwnMessageBox:
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_critical_canBeConstructed` | Dialog öffnet ohne Absturz | Fenstertitel korrekt |
| `test_critical_hasSingleOkButton` | Genau ein Button vorhanden | `buttons.size()` = 1, Text = "Ok" |
| `test_critical_hasNoYesNoButtons` | Kein Ja/Nein-Button | Text ≠ "Ja", Text ≠ "Nein" |
| `test_critical_okButtonAcceptsDialog` | OK-Klick → `Accepted` | `result()` = `QDialog::Accepted` |
| `test_critical_hasIconLabel` | Icon-Label mit Pixmap vorhanden | `pixmap().isNull()` = false |
| `test_critical_okButtonHasNoIcon` (14.08.2026, Nessies Vorgabe) | Ok-Knopf ohne Icon | `icon().isNull()` = true |
| `test_critical_messageTextVisible` | Meldungstext in Label sichtbar | Label-Text = gesetzter Text |
| `test_information_canBeConstructed` | Dialog öffnet ohne Absturz | Fenstertitel korrekt |
| `test_information_hasSingleOkButton` | Genau ein OK-Button | `buttons.size()` = 1 |
| `test_information_hasIconLabel` | Icon-Label mit Pixmap vorhanden | `pixmap().isNull()` = false |
| `test_information_okButtonHasNoIcon` (14.08.2026, Nessies Vorgabe) | Ok-Knopf ohne Icon | `icon().isNull()` = true |
| `test_question_canBeConstructed` | Dialog öffnet ohne Absturz | Fenstertitel korrekt |
| `test_question_hasTwoButtons` | Genau zwei Buttons vorhanden | `buttons.size()` = 2 |
| `test_question_hasYesAndNoButtons` | Ja- und Nein-Button vorhanden | Labels enthalten "Ja" und "Nein" |
| `test_question_hasNoOkButton` | Kein OK-Button | Text ≠ "Ok" |
| `test_question_yesButtonAcceptsDialog` | Ja-Klick → `Accepted` | `result()` = `QDialog::Accepted` |
| `test_question_noButtonRejectsDialog` | Nein-Klick → `Rejected` | `result()` = `QDialog::Rejected` |
| `test_question_hasIconLabel` | Icon-Label mit Pixmap vorhanden | `pixmap().isNull()` = false |
| `test_staticCritical_doesNotCrash` | Konstruktion des Critical-Typs | Kein Absturz |
| `test_staticInformation_doesNotCrash` | Konstruktion des Information-Typs | Kein Absturz |
| `test_staticQuestion_doesNotCrash` | Konstruktion des Question-Typs | Kein Absturz |
| `test_minimumWidth_isAtLeast360` | Mindestbreite eingehalten | `minimumWidth()` ≥ 360 |
| `test_buttonHeight_matchesUiConstants` | Button-Höhe = `kButtonHeight` | `height()` = 24 |
| `test_isModal` | Dialog ist modal | `isModal()` = true |
| `test_longMessageText_doesNotCrash` | 500 Zeichen Meldungstext | Kein Absturz, Text korrekt |
| `test_multilineMessage_doesNotCrash` | Mehrzeiliger Meldungstext | Kein Absturz |
| `test_sections_noneByDefault` (v1.39.0) | Ohne `setSections()` | keine Gruppenbox, Meldung sichtbar |
| `test_sections_titlesTextsColorsInOrder` (v1.39.0) | "Hinweis" ohne Farbe, "EODHD-Status" orange | Reihenfolge, Titel, Text, Farbe nur bei gesetzter Farbe; Dialog mindestens so breit wie die Boxen; Frage darunter sichtbar |
| `test_sections_textGetsHeightForItsWidth` (v1.39.0) | Langer Text, Breite 300 | feste Breite, Mindesthöhe passt zum umbrochenen Text |
| `test_sections_emptyListRemovesBoxes_emptyQuestionHidden` (v1.39.0) | Ohne Frage, dann leere Liste | leere Frage verborgen; leere Liste entfernt die Boxen |

@note `test_critical_okButtonHasNoIcon`/`test_information_okButtonHasNoIcon`
(14.08.2026, Nessies Vorgabe): der Ok-Knopf trug zuvor das
`ButtonSave`-Icon (Diskette) — irreführend, da der Knopf nur den Dialog
schließt und nichts speichert. Betrifft nur Critical/Information; Ja/Nein
im Question-Typ behalten ihre Icons, ungetestet blieb das schon vorher.

---

### tests/forms/ — BackupProgressForm

Executable: `tst_backupform` (eigenes Ziel seit 22.08.2026, zuvor Teil von
`tst_mainwindow`). Die drei `test_createBackup_*`-Fälle konstruieren dabei
weiterhin ein echtes `MainWindow` — `createBackup()` ist eine private
`MainWindow`-Methode, siehe `tst_backupsettingsform` für die Begründung,
warum das nicht dort getestet wird.

@note Zu BackupWorker-Tests: `BackupWorker::run()` wird in den Tests synchron direkt
aufgerufen — kein Thread nötig. Signals werden via `QSignalSpy` geprüft.

@note Zu BackupProgressDialog-Tests: Der Dialog startet einen `QThread` im Konstruktor.
`%BackupProgressDialog::~BackupProgressDialog()` wartet seit dem Destruktor-Race-Fix
selbst aktiv (`quit()` + `wait()`) auf das tatsächliche Thread-Ende, bevor `~QObject()`
das `m_thread`-Kindobjekt zerstört — ein Test darf den Dialog daher inzwischen auch ohne
`waitForDialog()` gefahrlos zerstören (siehe `test_backupProgressDialog_destroyedImmediately_doesNotCrash`).
Die übrigen Tests rufen `waitForDialog()` trotzdem weiterhin auf — nicht zur Crash-Vermeidung,
sondern weil sie danach `wasSuccessful()` bzw. die kopierte Zieldatei prüfen wollen, was ohne
Warten auf den Abschluss des Kopiervorgangs nicht deterministisch wäre.
`waitForDialog()` ist eine statische Hilfsmethode in `TestBackupForm` die Events verarbeitet
bis `wasSuccessful()` true ist (max. 5 Sekunden).

TestBackupForm — BackupWorker:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_backupWorker_copiesFileSuccessfully` | Datei wird vollständig kopiert | Zieldatei existiert, Größe identisch |
| `test_backupWorker_emitsProgressSignal` | progress-Signal wird emittiert | `spy.count()` ≥ 1, letzter bytesWritten = totalBytes |
| `test_backupWorker_emitsFinishedWithSuccess` | finished-Signal mit success=true | `spy.at(0).at(0).toBool()` = true |
| `test_backupWorker_missingSource_emitsFailure` | Fehlende Quelldatei → finished(false) | success = false, Zieldatei nicht erstellt |
| `test_backupWorker_cancel_removesPartialFile` | cancel() vor run() → Abbruch | success = false, Zieldatei gelöscht |

TestBackupForm — BackupProgressDialog:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_backupProgressDialog_canBeConstructed` | Dialog öffnet ohne Absturz | Titel enthält "Backup" |
| `test_backupProgressDialog_isModal` | Dialog ist modal | `isModal()` = true |
| `test_backupProgressDialog_hasCancelButton` | Abbrechen-Button vorhanden | Text enthält "Abbrechen" |
| `test_backupProgressDialog_hasProgressBar` | Fortschrittsbalken vorhanden | Range 0–100 |
| `test_backupProgressDialog_successfulCopy_wasSuccessfulTrue` | Erfolgreiche Kopie | `wasSuccessful()` = true, Zieldatei existiert |
| `test_backupProgressDialog_destroyedImmediately_doesNotCrash` | Regression: Dialog wird zerstört bevor der Worker-Thread sein `finished()`/`quit()` durchlaufen hat (`wasSuccessful()` ggf. noch `false`) — Destruktor muss aktiv auf Thread-Ende warten statt einen laufenden `QThread` zu zerstören | Destruktor kehrt zurück ohne Absturz/Warnung; kein `waitForDialog()`-Aufruf |

TestBackupForm — createBackup via MainWindow:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_createBackup_createsBackupFile` | Backup-Datei wird angelegt | `Backup_MyPortfolio_*.db` existiert |
| `test_createBackup_filenameContainsOriginalName` | Dateiname enthält Original-Namen | Dateiname beginnt mit `Backup_ShareList_` |
| `test_createBackup_keepsMaxFiveBackups` | Rotation auf max. 5 Backups | `backups.size()` ≤ 5 nach 6. Backup |

---

### PortfolioSeriesCalculator (tests/utils/tst_portfolioseriescalculator.cpp)

Executable: `tst_portfolioseriescalculator`
Klasse unter Test: `PortfolioSeriesCalculator` — der Rechenkern des
Depotwert-Charts (Feature 05.08.2026) und seit 17.10.2026 auch des
Marktwert-Charts (Tests `test_marketValue_*`).

Anders als `tst_sharecalculator` braucht dieser Test **keine** Datenbank: der
Rechenkern ist bewusst datenbankfrei, alle Eingangsdaten kommen als einfache
Structs herein. Genau dafür wurde er aus dem Model herausgelöst. Die
Repository- und Model-Quellen hängen nur als Link-Abhängigkeit mit dran, weil
der Kern für die Rundung `ShareCalculator::roundAway()` verwendet und
`ShareCalculator.cpp` die Repositories einbindet.

Der zentrale Test ist `test_referenceScenario_twoSharesWithPartialSale` — das
mit Nessie Schritt für Schritt durchgerechnete Zwei-Aktien-Beispiel, dessen
Sollwerte er bestätigt hat (siehe ARCHITECTURE.md,
"PortfolioChartForm-Details"). Schlägt er fehl, hat sich die Formel geändert,
nicht der Test.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_buildDateGrid_unionOfPriceAndTransactionDates` | Datumsraster über zwei Aktien | Vereinigungsmenge, sortiert, duplikatfrei |
| `test_buildDateGrid_includesTransactionDateWithoutPrice` | Kosteneintrag an einem Tag ohne Kurs | Der Tag wird trotzdem Rasterpunkt |
| `test_buildDateGrid_respectsWindow` | Fensterbegrenzung | Nur Daten in [from, to] |
| `test_closingPriceAt_forwardFillsLastKnownPrice` | Vorwärts-Fortschreibung | Letzter bekannter Kurs gilt weiter |
| `test_closingPriceAt_zeroBeforeFirstEntry` | Vor dem ersten Kurs | 0,00 |
| `test_forwardFill_gapDayDoesNotDentThePortfolioSum` | Aktie ohne Eintrag am Stichtag | Summe bricht nicht ein (150,00) |
| `test_referenceScenario_twoSharesWithPartialSale` | Referenzbeispiel | -10 / +82 / +114 / +160 / +259 |
| `test_referenceScenario_componentsOfLastPoint` | Bestandteile des letzten Punkts | Bestandswert 1794, realis. 65, Div 22, Kosten 22, gehalten 1600, gesamt 2000 |
| `test_referenceScenario_percentUsesInvestedCapital` (umbenannt 25.10.2026, vorher `..._percentUsesTotalPurchaseValue`) | Prozent-Nenner = eingesetztes Kapital (Entscheidung 5) | 259 / 2018 = 12,83 % (Kaufwert 2000 + Kaufkosten 10 + 8, die Verkaufskosten 4 zählen nicht; bis 25.10.2026 259 / 2000 = 12,95 %) |
| `test_buyDoesNotMoveTheLine` | Nachkauf über 5.000 Euro | Linie unverändert (+100,00 nur aus dem Kursgewinn) |
| `test_completeSale_lineStaysFlatAfterwards` | Komplettverkauf | -10 / +90 / +105 / +205 / +170 / +170; gehalten 0, gesamt 1000, eingesetzt 1010, 170 / 1010 = 16,83 % (bis 25.10.2026 17,00 %) |
| `test_fifo_usesOldestLotFirst` | Zwei Lots zu 100 und 200 | Realis. 200,00 (FIFO), nicht 100,00 und kein Mittelwert |
| `test_shareWithoutHistory_isExcludedAndReported` | Aktie ohne Tageswerte | Vollständig ausgeschlossen, Name gemeldet, ihre Kosten fliessen nicht ein |
| `test_shareContributesNothingBeforeItsFirstPriceDate` | Kauf vor Historienbeginn | Kein Phantom-Verlust am linken Rand |
| `test_emptyInput_yieldsEmptyResult` | Leeres Portfolio | Keine Punkte, keine Meldung |
| `test_percentIsZeroWhenNothingWasEverInvested` (umbenannt 25.10.2026) | Kaufwert 0, nur verkaufsgebundene Kosten | `investedTotal` 0, Guard greift, 0,00 % statt Division durch null |
| `test_percent_freestandingCostCountsAsInvested` (ergänzt 25.10.2026) | freistehender Kosteneintrag | zählt zum Nenner wie im Depotwert-Footer: `investedTotal` 1010, 100 / 1010 |
| `test_unsortedInputIsSortedInternally` | Unsortierte Eingangslisten | Werden intern sortiert, FIFO bleibt korrekt |
| `test_windowLimitsPointsButNotAccumulatedState` | Fenster ab März | Drei Punkte, aufgelaufener Zustand bleibt erhalten |
| `test_marketValue_referenceScenario` (**17.10.2026**, Marktwert-Linie) | Referenzbeispiel | 1000 / 2100 / 2110 / 1695 / 1794 — Gebühren, Dividende und Verkaufssteuer bewegen die Linie nicht |
| `test_marketValue_buyDayUsesPurchasePriceNotClose` (**17.10.2026**) | Kauf 10 x 100, Schlusskurs am Kauftag 105 | Kauftag 1000 (Kaufpreis), Folgetag 1100; Bestandswert der Depotwert-Linie am Kauftag weiterhin 1050 |
| `test_marketValue_additionalBuyOnlyTodaysLotAtPurchasePrice` (**17.10.2026**) | Nachkauf 5 x 120 bei Schlusskurs 130 | Alte 10 Stück zum Schlusskurs, nur die neuen 5 zum Kaufpreis: 1900, Folgetag 2100 |
| `test_marketValue_partialSaleRemovesOnlySoldShares` (**17.10.2026**) | Von 10 Stück werden 4 verkauft | 1000 / 720 / 750 — die übrigen 6 zählen weiter |
| `test_marketValue_completeSaleDropsToZeroAndStays` (**17.10.2026**) | Komplettverkauf, danach Kursanstieg | 1000 / 0 / 0 |
| `test_marketValue_sameDayBuyAndSale_fifoSellsOlderSharesFirst` (**17.10.2026**) | Am selben Tag 5 x 120 gekauft und 10 verkauft | FIFO verkauft die älteren Stücke, die übrigen 5 zählen mit Kaufpreis: 600, Folgetag 700 |
| `test_marketValue_shareWithoutHistoryIsExcluded` (**17.10.2026**) | Zweite Aktie ohne Tageswerte | Trägt nichts bei, wird in `sharesWithoutHistory` gemeldet |
| `test_marketValue_nothingBeforeFirstPriceDate` (**17.10.2026**) | Kauf vor dem ersten Tageswert | 0 am Kauftag, 1100 ab dem ersten Tageswert |
| `test_marketValue_perShareDetailSumsToPoint` (**17.10.2026**) | Diagnose-Daten je Aktie | Summe der Aktien-Marktwerte am 01.02. = Punktwert 2100 |
| `test_applyCurrentPrice_newerDateIsAppended` (**30.10.2026**, aktueller Kurs am rechten Rand) | Kursabruf 02.05. nach Tageswert 30.04. | Dritter Kurspunkt 63,00 am 02.05., als aktueller Kurs markiert; Schlusskurs unberührt |
| `test_applyCurrentPrice_sameDayReplacesClose` (**30.10.2026**) | Kursabruf am Tag des letzten Tageswerts | Schlusskurs 62,00 durch 64,00 ersetzt und markiert, keine zusätzliche Zeile |
| `test_applyCurrentPrice_olderDateKeepsDailyValue` (**30.10.2026**) | Kursabruf älter als der letzte Tageswert | Liste unverändert, nichts markiert |
| `test_applyCurrentPrice_unsortedListComparesWithNewestDate` (**30.10.2026**) | Jüngster Tageswert steht vorn | Ersetzt wird der jüngste Eintrag, nicht der letzte der Liste |
| `test_applyCurrentPrice_noChangeWithoutUsableInput` (**30.10.2026**) | Leere Kursliste, ungültiges Datum, Kurs 0 | Keine Änderung — eine Aktie ohne Tageswerte bleibt ausgeschlossen |
| `test_currentPrice_newerValueEndsTheLineAndIsMarked` (**30.10.2026**) | Referenz-Fixture, A mit aktuellem Kurs 63 am 02.05. | Sechster Punkt 02.05. mit Marktwert und Bestandswert 1806, `usesCurrentPrice`; Punkte davor unmarkiert |
| `test_currentPrice_sameDayReplacesCloseOfLastPoint` (**30.10.2026**) | Aktueller Kurs 64 am 30.04. | Weiter fünf Punkte, letzter Marktwert 1818 statt 1794, markiert |
| `test_currentPrice_soldShareIsNotMarked` (**30.10.2026**) | Vollständig verkaufte Aktie mit neuerem aktuellem Kurs | Punkt nicht markiert, Marktwert 0; Einzelwert nennt den Kurs als aktuellen Kurs |
| `test_substitutePrices_oneEventPerTransactionDay` (**31.10.2026**, Ersatzkurse) | Zwei Käufe, ein Verkauf an drei Tagen | Drei Kurspunkte mit den Transaktionskursen, als Ersatzkurs markiert |
| `test_substitutePrices_sameDayIsVolumeWeighted` (**31.10.2026**) | 3 × 100 und 1 × 120 am selben Tag | Ein Kurspunkt 105 |
| `test_substitutePrices_skipsUnusableEntries` (**31.10.2026**) | Ungültiges Datum, Stückzahl 0, Kurs 0 | Keine Kurspunkte |
| `test_substitutePrices_soldShareEndsOnItsCompleteResult` (**31.10.2026**, Fall Sparplan-Fonds) | Zwei Käufe, Verkauf mit Steuer, Dividende, negative Kosten | Nicht ausgeschlossen, Entwicklung am Ende 399 (= Komplette Entwicklung), Marktwert 0, Stufenwert 1840 am 2. Kauftag, kein Tooltip-Zusatz |
| `test_heldCurve_proportionalBuyCostsAfterPartialSale` (**01.11.2026**, zweite Linien) | Kauf 10 × 100 mit Gebühren 10 und Rabatt 2, Verkauf 4, Kurs 110 | Einzahlung gehalten 604,80, Entwicklung im Depot 55,20, Prozent darauf |
| `test_heldCurve_ignoresDividendsAndRealized` (**01.11.2026**) | Dividende 30 am selben Tag | Linie "Aktuell" 42,00 ohne Dividende, Linie "Komplett" 72,00 mit |
| `test_completeMarketCurve_keepsGrossSales` (**01.11.2026**) | Teilverkauf 4 × 120 | Marktwert fällt auf 720, Kpl. Marktwert 1200 bzw. 1140 behält den Erlös |
| `test_heldCurve_fullySoldIsZero` (**01.11.2026**) | Vollständig verkauft | Einzahlung gehalten und Entwicklung im Depot 0, Prozent 0, Kpl. Marktwert 1200, Verkäufe brutto je Aktie 1200 |
| `test_applyCurrentPrice_sameDayOnSubstituteBecomesRealPrice` (**31.10.2026**) | Aktueller Kurs am Tag eines Ersatzkurses | Punkt ist danach aktueller Kurs, kein Ersatzkurs |

---

### CalculationReport (tests/utils/tst_calculationreport.cpp)

Executable: `tst_calculationreport`
Klasse unter Test: `CalculationReport` — der Berechnungsbericht (ergänzt
23.10.2026, siehe ARCHITECTURE.md "Berechnungsbericht").

`build()` und `replayFifoSold()` werden datenbankfrei mit von Hand befüllten
Eingangsdaten geprüft; `collect()` läuft gegen eine In-Memory-SQLite-Datenbank,
`writeToFile()` gegen ein `QTemporaryDir`. Geprüft wird nicht der genaue
Wortlaut des Berichts, sondern dass die Abschnitte vorhanden sind und
Abweichungen zwischen Tabelle, Footer und Chart erkannt und in Teil 3 gelistet
werden. `main()` setzt `QLocale::setDefault(German)` wie die Anwendung.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_build_containsAllThreeParts` | Eine Aktie mit stimmigen Werten | Kopf, Teil 1 mit Aktienblock, Teil 2 mit beiden Footern, Teil 3 |
| `test_build_consistentValues_noFindings` | Tabelle, Footer und Chart passen | Kein "ABWEICHUNG", Teil 3 meldet "Keine" |
| `test_build_realizedGain_doesNotMoveFooterDepotstand` (ersetzt 25.10.2026 `..._footerWithRealizedGain_flagsDeviationAgainstChart`) | Realisierter Gewinn 65,00 (Fall vom 19.10.2026) | seit dem Bugfix keine Abweichung mehr: Footer "Aktueller Depotstand" = Σ Kurswert 744,00, nicht 809,00 |
| `test_build_volumeDifference_isReportedPerShare` | Chart-Bestand 10 statt 12 | Teil 3 nennt "Aktie A: Bestand (Stück)" |
| `test_build_priceDifference_isOnlyAHint` | Letzter Tageswert 61,50 statt aktueller Kurs 62,00 | Als "Hinweis" geführt, nicht als Abweichung |
| `test_build_priceDifferenceExplainsMarketValueDiff` | Chart bewertet mit 61,00, Tabelle mit 62,00, sonst alles gleich | Differenz 12,00 als "durch Kurs erklärt", keine Abweichung und kein "Rest" in Teil 3 |
| `test_build_marketDiffBeyondPriceEffect_showsRest` (ersetzt 25.10.2026 `..._footerDiffBeyondPriceEffect_showsRest`) | Kursunterschied 12,00, Marktwert-Chart 44,00 unter der Tabelle | bleibt Abweichung, Teil 3 nennt "Rest 32,00" |
| `test_build_buysTableShowsCostsAndSumRow` | Kauf 12 × 50,00 mit zugeordneten Kosten 12,00 − 2,00 Rabatt | Käufe-Tabelle zeigt Kosten 10,00 €, Kaufwert mit Kosten 610,00 €, Kurs mit "€", Summenzeile mit "Stk.", ohne Splits keine Spalte "Stück heute" |
| `test_build_longDepotNumber_keepsColumnsAligned` (**Bugfix 23.10.2026**) | Neunstellige Depotnummer in der Käufe-Tabelle (Nessies Screenshot) | Kopf-, Daten- und Summenzeile gleich lang — die Spalte wächst mit statt die Zeile zu verschieben |
| `test_build_salesTableHasSumRow` (**23.10.2026**) | Zwei Verkäufe 4 × 60 und 2 × 70 | Verkäufe-Tabelle mit Summenzeile: 6,0000 Stk., 380,00 € |
| `test_build_dividendsTableShowsTaxesAndSumRow` (**23.10.2026**) | Dividende 12 Stück × 1,00 mit Quellensteuer 1,00, Kapitalertragsteuer 2,00, Soli 0,11 | Steuerspalten aufgeschlüsselt, Einheiten, Summenzeile mit Steuern 3,11 € und Netto 8,89 € |
| `test_build_longTable_repeatsHeaderEvery40Rows` (**23.10.2026**) | 85 Käufe | Titelleiste dreimal: am Anfang, direkt nach der 40. und nach der 80. Datenzeile, jeweils mit Linie darunter; vor der Summenzeile nicht |
| `test_build_shortTable_headerOnlyOnce` (**23.10.2026**) | Ein Kauf | Titelleiste genau einmal |
| `test_build_calculationWaysStandNextToTheirRow` (**23.10.2026**) | Marktwert-/Depotwert-Tabelle einer Aktie | Keine Liste "Rechenwege:" mehr; Rechenweg Marktwert in der Zeile, Depotwert in der Folgezeile an derselben Spalte; bei gleichem Rechenweg eine Zeile mit "beide:" |
| `test_build_sideBySideTable_ruleAfterEveryItem` (**23.10.2026**) | Marktwert-/Depotwert-Tabelle einer Aktie | 15 Trennlinien: unter der Überschrift und nach jedem der 14 Punkte |
| `test_build_foreignCurrencyDividend_rateShowsCurrency` (**Bugfix 24.10.2026**) | Dividende 0,20 USD je Stück (Nessies Bericht) | Satz je Stück mit "USD" statt "€" |
| `test_build_tinyDifferenceIsNotShownAsNegativeZero` (**Bugfix 24.10.2026**) | Rechendifferenz −1e-9 | Kein "-0,00" im Bericht |
| `test_anonymize_replacesIdentifiersKeepsValues` (**24.10.2026**) | Zwei Aktien, Depotnummer 501403950 in beiden, 8006189848 in einer | Aktie 1/2, WKN-1, ISIN-2, Pfad "(anonymisiert)", gleiche Depotnummer = gleiches "Depot n" über Aktien hinweg, Kurse und Stückzahlen unverändert |
| `test_anonymize_reportContainsNoRealIdentifiers` (**24.10.2026**) | Realer und anonymisierter Bericht derselben Daten | Name, WKN, ISIN, Depotnummer und Pfad nur im realen Bericht; Hinweis "ANONYMISIERT" nur im anonymisierten; Beträge gleich |
| `test_anonymizedFilePath` (**24.10.2026**) | Dateinamen mit, ohne und mit mehrfacher Endung | "-anonymisiert" vor der letzten Endung, ohne Endung ".txt" |
| `test_build_soldShareIsListedAndMarked` | Bestand 0 nach Verkauf | Aktie erscheint mit "vollständig verkauft" und Verkaufstabelle |
| `test_build_shareWithoutDailyValues_isNamedInFindings` | Aktie ohne Tageswerte | Teil 3 nennt sie |
| `test_build_excludedShare_explainsFooterDifference` (ergänzt 26.10.2026) | Verkaufte Aktie ohne Tageswerte mit Kompletter Entwicklung 1.279,86 (Nebenbefund aus Nessies Testdepot) | Footer-Differenz steht als "(Hinweis, durch Aktien o. Kursdaten erklärt)" (bis v1.29.0 "o. Tageswerte"), nicht unter Abweichungen; "keine Tageswerte" bleibt Abweichung |
| `test_build_excludedShare_restBeyondItStaysDeviation` (ergänzt 26.10.2026) | Wie oben, Chart zusätzlich 10,00 darunter | Abweichung nennt "durch Aktien ohne Kursdaten 1.279,86" (bis v1.29.0 "ohne Tageswerte") und "Rest 10,00" |
| `test_build_emptyPortfolio` | Keine Aktien | Hinweis "Keine Aktien im Portfolio.", Teil 3 vorhanden |
| `test_replayFifoSold_oldestBuyFirst` | Zwei Käufe à 10, Verkauf 15 | 10 / 5 |
| `test_replayFifoSold_ignoresStoredVolumeSold` | Gespeichert 7 verkauft, tatsächlich 4 | Nachrechnung liefert 4 |
| `test_replayFifoSold_onlyBuysOfTheSameDepot` | Verkauf aus Depot 222 | Nur der Kauf aus Depot 222 wird belastet |
| `test_replayFifoSold_buyAfterSaleIsNotUsed` | Kauf nach dem Verkaufsdatum | Bleibt unberührt, Rest des Verkaufs offen |
| `test_collect_tableAndChartValuesForOneShare` | Aktie mit Kauf 10 × 100 und zwei Tageswerten (100, 110) in der Datenbank | Bestand 10, Chart-Stichtag 01.02., Marktwert 1.100 je Aktie und gesamt, Bericht enthält die Aktie |
| `test_collect_secondCurvesEndOnTableValues` (**01.11.2026**) | Kauf 10 × 100 mit Gebühren 10 und Rabatt 2, Verkauf 4 × 120, Kursabruf 120 | Aktuelle Entwicklung 115,20 und Kpl. Marktwert 1.200 in Tabelle und Chart gleich, alle sieben Abgleichzeilen ok |
| `test_collect_shareWithoutDailyValues_usesSubstitutePrices` (**31.10.2026**) | Kauf 10 × 88, Verkauf 10 × 111, keine Tageswerte | Nicht ausgeschlossen, Ersatzkurse; Komplette Entwicklung 230 in Tabelle und Chart; Bericht nennt "Kurs (Ersatzkurs aus Kauf/Verkauf)" und den Hinweis, nicht mehr "fehlt in beiden Charts" |
| `test_collect_currentPriceEndsChartOnTableValue` (**30.10.2026**) | Wie oben, zusätzlich Kursabruf 03.02. mit 120,00 | Chart-Stichtag 03.02., Kurs 120,00 als aktueller Kurs, Marktwert 1.200 = Kurswert der Tabelle; Bericht nennt "Kurs (aktueller Kurs)", kein Kurs-Hinweis |
| `test_writeToFile_utf8WithBom` | Text mit Umlauten | Datei beginnt mit UTF-8-BOM, Inhalt korrekt |
| `test_writeToFile_reportsErrorForInvalidPath` | Nicht existierendes Verzeichnis | `false` und Fehlermeldung gesetzt |

---

### CalculationBreakdown (tests/utils/tst_calculationbreakdown.cpp)

Executable: `tst_calculationbreakdown`
Klasse unter Test: `CalculationBreakdown` — das gemeinsame Zeilenmodell von
Berechnungsbericht und Tab "Depot- vs. Marktwert" (ergänzt 27.10.2026, siehe
ARCHITECTURE.md "Tab Depot- vs. Marktwert").

Datenbankfrei mit von Hand befüllten Eingangsdaten (gleiche Muster-Aktie wie
`tst_calculationreport`: 12 Stück à 50,00, Kurs 62,00, Kosten 10,00).
Dass der Berichtstext durch den Umbau gleich geblieben ist, sichert das
unveränderte `tst_calculationreport`. `main()` setzt
`QLocale::setDefault(German)`.

Seit v1.30.1 (17.11.2026) auch die Transaktionstabellen je Aktie
(`buyTable()` bis `stockSummary()`, siehe ARCHITECTURE.md "Transaktionen und
Bestand"). Dafür gibt es die Helfer `buy()`, `sale()`, `plainShare()` (Aktie
nur mit Transaktionen) und `fifoShare()`: zwei Käufe zu 10 und 5 Stück, ein
Verkauf über 12 Stück, gespeichert absichtlich 8 und 4 statt FIFO 10 und 2.
Weil `tst_calculationreport` nur Ausschnitte prüft, gehört zur Abnahme des
Umbaus zusätzlich ein Vergleich je eines Berichts vor und nach dem Umbau
(Realwerte und anonymisiert).

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_shareRows_fourteenRowsInReportOrder` | Zeilen je Aktie | 14 Bezeichnungen in Berichtsreihenfolge |
| `test_shareRows_valuesComeFromTheMatchingFields` | Zuordnung zu `ShareValues` | Einzahlung Markt/Depot aus `purchaseValue`/`purchaseValueFinal`, Kosten nur Depotwert, Prozentzeilen markiert |
| `test_shareRows_everyRowNamesWhereItIsUsed` | "Fließt ein in" | Jede Zeile nennt mindestens eine Stelle |
| `test_shareRows_usedInNamesTabColumnAndFooter` | Wortlaut | Zeile 1 nennt Tab, Spalte, oben und den Footer als Summand; Zeile 2 den Marktwert-Chart, Zeile 12 den Depotwert-Chart |
| `test_shareRows_derivedRowsCarryFigures` | Rechnung mit Zahlen | Aktuelle Entwicklung "744,00 − 600,00 = 144,00" bzw. "− 610,00 = 134,00"; Summen ohne Zahlenrechnung |
| `test_footerTotals_matchSumsOfBothShares` | Zwei Aktien | Einzahlung, Depotstand, Entwicklung, Kosten, Dividenden und Komplette Entwicklung beider Footer |
| `test_footerRows_tenRowsCostsOnlyInDepot` | Footer-Gegenüberstellung | Zehn Zeilen, Kosten nur Depotwert, Depotstand 744,00 in beiden, jede Zeile mit "Fließt ein in" |
| `test_check_results` | `check()` | ok, Hinweis, Abweichung, durch Kurs erklärt; Rest 2,00 bei teilweiser Erklärung |
| `test_shareChecks_sevenChecksAllOkForConsistentShare` (umbenannt 01.11.2026, vorher `..._five...`) | Stimmige Aktie | Sieben Abgleichzeilen (mit den zweiten Linien beider Charts), alle ok |
| `test_shareChecks_emptyWithoutDailyValues` | Aktie ohne Tageswerte | Kein Abgleich, Befund "keine Tageswerte, fehlt in beiden Charts" |
| `test_findings_sharesFirstThenTotal` | Abweichung je Aktie und im Gesamt | Erst die Aktie, zuletzt "GESAMT:" |
| `test_findings_sameAsReportPartThree` | Bericht gegen Zeilenmodell | Jede Zeile aus `findings()` steht genau so in Teil 3 des Berichts |
| `test_totalChecks_noChartPoint_noChecks` | Kein Chartpunkt | Kein Abgleich Footer gegen Chart |
| `test_priceEffect_heldVolumeTimesPriceDifference` | Kurs 62,00 gegen Schlusskurs 61,00 | 12,00 |
| `test_shareChecks_soldShare_priceDifferenceIsNotReported` (**31.10.2026**, Punkt A) | Bestand 0, Kurs 27,52 gegen Schlusskurs 167,70 | Kurszeile "ohne Bestand", ok; keine Auffälligkeit |
| `test_shareChecks_heldShare_priceDifferenceStaysHint` (**31.10.2026**) | Bestand 12, Schlusskurs 61,50 | Kurszeile bleibt Hinweis |
| `test_shareFindings_substitutePricesIsHintNotDeviation` (**31.10.2026**) | Aktie mit Ersatzkursen | Ein Hinweis "keine Tageswerte, in den Charts mit Kauf- und Verkaufskursen bewertet (Ersatzkurse)", keine Abweichung |
| `test_buyTable_valuesCostsAndSums` (**17.11.2026**, geändert 30.12.2026) | Zwei Käufe, Kosten über `buyGuid`; ein Eintrag, auf den nur `BuyObject::brokerageGuid()` zeigt, und ein freistehender | Kaufwert 600,00 und 102,00; Kosten 10,00 und 0,00 (bis v1.42.2 5,00); Summen 702,00 / 10,00 / 712,00 |
| `test_buyTable_fifoSoldMatchesReplay` (**17.11.2026**) | `fifoShare()` | FIFO 10 und 2 wie `replayFifoSold()`, gespeichert 8 und 4 unverändert, Rest 0 und 3 |
| `test_buyTable_withSplits_todayColumnsAndSums` (**17.11.2026**) | Kauf vor einem 2:1-Split, Kauf danach | Beleg-Skala bleibt; heute 20 Stück à 25,00; Summe 26 Stück; verkauft gespeichert in heutiger Skala |
| `test_saleTable_payoutAndSums` (**17.11.2026**) | Verkauf mit Gebühren, Rabatt und Steuern | Auszahlung = 700,00 − 10,00 + 2,00 − 21,10; Summen über zwei Verkäufe |
| `test_dividendTable_foreignCurrencyAndSums` (**17.11.2026**) | Euro- und USD-Dividende | Währung "€" bzw. "USD", Beträge wie `DividendObject`, Summen |
| `test_brokerageTable_assignmentAndSums` (**17.11.2026**) | Kauf-, Verkaufs- und freistehender Eintrag | Zuordnung, Brutto 13,00, Netto 11,00, alle sechs Summen |
| `test_stockSummary_fiveValues` (**17.11.2026**) | `fifoShare()` | gekauft 15, verkauft 12, rechnerisch 3, FIFO 3, Tabelle 3 |

---

### ShareCalculator (tests/utils/tst_sharecalculator.cpp)

`ShareCalculator::compute()` ist eine reine Berechnungsfunktion ohne UI oder
Netzwerk. Da sie Käufe, Verkäufe, Brokerage und Dividenden frisch aus den
Repositories liest, läuft der Test gegen eine echte In-Memory-SQLite-Datenbank
(`Database::instance().open(":memory:")`) — dasselbe Muster wie die
Repository-Tests. Die Helfer `addBuy()`/`addSale()` legen Käufe samt verknüpfter
Kauf-Brokerage (`brokerage.buy_guid`) bzw. Verkäufe samt Verkaufs-Brokerage
(geladen via JOIN über `brokerage_guid`) an; `addDividend()` legt eine Dividende
an (`rate * volume` abzüglich Steuer). `init()` räumt FK-sicher auf
(`sale_buy_details`, `sales`, `brokerage`, `buys`, `dividends`).

Geprüft wird vor allem der Marktwert-Tab inklusive der beim Port korrigierten
Logik. Die Sollwerte sind gegen die C#-Referenz abgeglichen.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_roundAway_halfAwayFromZero` | Cent-Rundung | half-away-from-zero, positiv/negativ |
| `test_marktwert_coreScenario` | Kernbeispiel (2 Käufe, 1 Verkauf) | `purchaseValue` (1200,00), `curValue`, `profitLoss` (175,00), seit 25.10.2026 rein Kurs: `completeProfitLossMarket` (295,00), `completeCurValueMarket` (1895,00), `salePayoutMarket` (520,00 brutto), `saleProfitLoss` (120,00) + Depotwert-Basis |
| `test_depotwert_finalFields` | Depotwert-Tab (mit Brokerage), per-Lot-Zuordnung — gleiche Fixture | `profitLossFinal` (166,06), `profitLossPctFinal`, `purchaseValueFinal` (1208,94), `completeCurValue` (1885,00), `completeProfitLoss` (272,10), `completeProfitPct` |
| `test_depotwert_partialLotBrokerageAndReduction` | Brokerage UND Rabatt anteilig auf teilverkauftem Lot (6/10 gehalten) | `purchaseValueFinal` (602,65, nicht 604,43), `purchaseValue` (600,00 — Marktwert schließt jetzt auch Rabatt aus), `profitLossFinal` (-2,65) — Voll-Zuordnung explizit ausgeschlossen |
| `test_depotwert_dividendInCompleteValue` | Netto-Dividende fliesst in die Komplett-Spalten | `completeCurValue` (1012,00 statt 1000,00), `completeProfitLoss` (12,00) |
| `test_marktwert_emptyDetails_sameResult` | Regression "viel zu hoch" | Ergebnis identisch trotz **leerer** `SaleBuyDetails` (Aggregat-basiert); `completeProfitLossMarket` (295,00) |
| `test_marktwert_columnIdentity` | Spalten-Identität | `Kpl. Marktwert = Kpl. Einzahlung + Kpl. Entwicklung` |
| `test_marktwert_fullySold` | Position komplett verkauft | `volume = 0`, `purchaseValue = 0`, seit 25.10.2026 rein Kurs: Kpl. Marktwert 1300,00, Kompl. Entw. 300,00 (Kosten zählen nicht) |
| `test_depotwert_saleProfitLossFinal_matchesRealizedWhenFullySold` | Wie `test_marktwert_fullySold` (gleiche Fixture) | `saleProfitLossFinal == completeProfitLoss` (Algebra-Invariante, held = 0, keine Dividenden; bis 25.10.2026 gegen `completeProfitLossMarket`), `salePayoutFinal` (1292,00) |
| `test_marktwert_noSales` | keine Verkäufe | reine unrealisierte Entwicklung, `Kpl. Marktwert == curValue` |
| `test_prevDay_diffAndPct` | Vortagswerte | `prevDayDiff`, `prevDayPct` |
| `test_split_heldVolumeAndCurValueUseTodayScale` | Aktiensplit Phase 2a, 07.08.2026: Kauf vor einem 20:1-Split (Alphabet-Fixture, 5 Stück à 1.003,00 €), keine Verkäufe | `volume` (100,0), `curValue`/`purchaseValue` (5.015,00), `profitLoss` (0,00) |
| `test_split_reverseSplit_scalesDownHeldVolume` | Reverse-Split 1:10 (100 Stück à 5,00 € → 10 Stück à 50,00 €) | `volume` (10,0), `curValue`/`purchaseValue` (500,00) |
| `test_split_realizedAndHeldValuesUseTodayScale` | Kauf vor dem Split (teilverkauft in Beleg-Skala), Verkauf danach — Bestands- **und** realisierte Seite in einer split-übergreifenden Position | `volume` (60,0), `curValue` (3.300,00), `purchaseValue` (3.000,00), `profitLoss` (300,00), `saleProfitLoss` (400,00), `completePurchaseMarket` (5.000,00), `completeProfitLossMarket` (700,00), `completeCurValueMarket` (5.700,00) |
| `test_split_brokerageStaysUnscaled` | Brokerage ist ein Geldbetrag, nicht stückbezogen — nur die Pro-Lot-Fraktion nutzt die split-bereinigten Stückzahlen | `purchaseValueFinal` (3.012,00 = heldBuyValue 3.000,00 + heldBrokerage round(20,00×0,6)=12,00) |
| `test_freestandingCost_addedToCompletePurchaseOnly` | Footer-Lücke-Fix (20.08.2026): freistehender Kosteneintrag (kein `buyGuid`/`saleGuid`), `addFreestandingCost(15,00, 5,00)` | `completePurchase` (1.010,00, +10,00 gegenüber ohne Eintrag), `completePurchaseMarket` unverändert (1.000,00), `totalBrokerage` (10,00 = 15,00 − 5,00; bis v1.42.1 ohne Rabattabzug 15,00) |
| `test_totalBrokerage_isNetOfReduction` (ergänzt 30.12.2026, v1.42.2) | Kosten netto: zwei Käufe, ein Verkauf und ein freistehender Eintrag, jeweils mit Rabatt | `totalBrokerage` (27,40, nicht 36,90); `completePurchase` (1.621,90), `salePayoutFinal` (511,50), `completeProfitLoss` (264,60); Gegenprobe Marktwert minus Depotwert = Kosten netto + Steuern |
| `test_oneSidedSaleLink_costsCountExactlyOnce` (ergänzt 30.12.2026, v1.42.3) | Verkaufskosten nur in einer Richtung verknüpft, beide Fälle | `completeProfitLoss` 190,00 in beiden Fällen (bis v1.42.2 180,00 bzw. 200,00), `totalBrokerage` 10,00; `completePurchase` / `salePayoutFinal` 810,00 / 1.000,00 bzw. 800,00 / 990,00 |
| `test_severalCostEntriesPerBuy_areSummed` (ergänzt 30.12.2026, v1.42.3) | Zwei Kosteneinträge zu einem Kauf (10,00 und 5,00) | `completePurchase` und `purchaseValueFinal` 1.015,00, `totalBrokerage` 15,00 |
| `test_trace_sumsMatchValues` (ergänzt 30.12.2026, v1.42.4) | Protokoll mit Teilverkauf, Rabatt, Steuern, Dividende und freistehenden Kosten | Summe jeder Spalte = Wert in `ShareValues`; Kauf 1 mit Einzahlung 1.009,90, Bestand 605,94; Verkauf 511,50; Kosten je Art 2 / 1 / 1 |
| `test_trace_split_usesTodayScale` (v1.42.4) | Kauf vor einem 20:1-Split, teilweise verkauft | Stück 100 / 40 / 60, Kurs 50,15, anteilige Gebühr 12,00 (nicht skaliert) |
| `test_trace_fullySoldBuy_hasNoHeldPart` (v1.42.4) | Vollständig verkaufter Kauf | Einzahlung 808,90, Bestandsteil 0 |
| `test_trace_doesNotChangeResult` (v1.42.4) | Gleiche Daten mit und ohne Protokoll | alle Felder von `ShareValues` bitgenau gleich |
| `test_trace_isClearedOnReuse` (v1.42.4) | Dasselbe Protokoll mehrfach übergeben | wird vorher geleert |
| `test_freestandingCost_reducesCompleteEntwicklungDepotOnly` (umbenannt 25.10.2026, vorher `..._BothTabs`) | Gleiche Fixture — Auswirkung auf beide Tabs | `completeProfitLoss` -10,00, `completeProfitLossMarket` 0,00 (Marktwert rein Kurs kennt keine Kosten) |
| `test_freestandingCost_doesNotDoubleCountLinkedBrokerage` | Regression: Kernfixture ohne freistehende Einträge, nur kauf-/verkaufsgebundene Brokerage | `completePurchase` unverändert (1.612,90, wie in `test_marktwert_coreScenario`) |
| `test_beispielA_vollstaendigVerkauft` (ergänzt 25.10.2026) | Rechenbeispiel a aus ARCHITECTURE.md, "Rechenregeln Depotwert und Marktwert" (Alphabet, echte Zahlen) | Aktuell alles 0; Depotwert 9.749,95 / 23.871,34 / 23.981,14 / 14.231,19 / 145,96 %; Marktwert 9.719,00 / 29.000,00 / 19.281,00 / 198,38 % |
| `test_beispielB_teilverkauf` (ergänzt 25.10.2026) | Rechenbeispiel b, 80 von 200 Stück gehalten | Einzahlung gehalten 3.899,98 / 3.887,60, Kpl. Wert 37.920,02, Kpl. Marktwert 40.908,00, beide Gegenproben (realisiert + Dividenden + aktuell = komplett) |
| `test_beispielC_fifoKostenJeKauf` (ergänzt 25.10.2026) | Rechenbeispiel c, zwei Käufe mit eigenen Kosten, Kauf 1 vollständig verkauft | gehaltene Kosten 10,95 × 80/100 = 8,76 (nicht pauschal 12,38) |

@note **Test-Fixture-Bug in `addSale()` aufgedeckt durch den Footer-Lücke-Fix
(20.08.2026, CI-Lauf nach dem ursprünglichen Fix schlug in 6 von 20 Tests
fehl):** Der Helfer `addSale()` legte den verkaufsgebundenen
`BrokerageObject`-Datensatz bislang mit leerem `saleGuid` an — abweichend von
der Produktion (`ModelSaleEdit::addSale()` setzt dort immer `sale.guid()`).
Vor dem Footer-Lücke-Fix fiel das nie auf, weil nichts `brokerage.saleGuid()`
auswertete. Der neue freistehende-Kosten-Zweig in `ShareCalculator::compute()`
erkennt "freistehend" aber genau an `buyGuid().isEmpty() &&
saleGuid().isEmpty()` — mit dem alten Helfer sah dadurch jede verkaufs-
gebundene Brokerage wie ein freistehender Eintrag aus und wurde doppelt
gezählt (einmal über `sale.brokerage()`, einmal über den neuen Zweig).
Betraf `test_marktwert_coreScenario`, `test_depotwert_finalFields`,
`test_marktwert_emptyDetails_sameResult`, `test_marktwert_fullySold`,
`test_depotwert_saleProfitLossFinal_matchesRealizedWhenFullySold` und
`test_freestandingCost_doesNotDoubleCountLinkedBrokerage` — alle mit
Verkaufs-Brokerage > 0. Fix: `addSale()` übergibt jetzt `saleGuid` an den
`BrokerageObject`-Konstruktor, wie die Produktion es tut; an
`SaleRepository`s eigenem JOIN über `sales.brokerage_guid` (unverändert das,
was `loadSales()`/`findByShare()` tatsächlich zum Anzeigen nutzen) ändert
sich dadurch nichts.

@note **Bugfix Footer-Lücke bei freistehenden Kosteneinträgen (20.08.2026,
siehe ARCHITECTURE.md "Erledigt / Archiv"):** Kosteneinträge ohne Kauf- oder
Verkaufsbezug (`buy_guid`/`sale_guid` beide leer, angelegt über die
Kosten-Verwaltung) flossen bislang nur in `totalBrokerage` ein, nicht in
`completePurchase` — "Komplette Entwicklung" war dadurch in beiden Tabs um
den Betrag der freistehenden Einträge zu hoch. Neuer Helfer
`addFreestandingCost()` legt einen `BrokerageObject`-Datensatz mit leerem
`buyGuid`/`saleGuid` an; die drei Tests oben decken Zugehörigkeit
(`completePurchase` ja, `completePurchaseMarket` nein), Auswirkung auf beide
"Komplette Entwicklung"-Felder sowie die Abwesenheit von Doppelzählung ab.

@note **Rückwärtskompatibilität:** Alle Tests oberhalb dieser Zeile legen
keine Splits an und decken damit ab, dass `ShareCalculator::compute()` ohne
gespeicherte Splits bitgenau dasselbe Ergebnis liefert wie vor der
Split-Umrechnung (Faktor 1,0 überall, Division/Multiplikation mit 1,0 ist in
IEEE 754 exakt) — kein einziger bestehender Test musste für Phase 2a
angepasst werden.

`TwoLineDelegate` und `CenterIconDelegate` sind Header-only ohne `Q_OBJECT` —
kein eigenständiger Test nötig.

@note **Bugfix Grid-Selektionsfarbe (29.07.2026, siehe ARCHITECTURE.md,
"TwoLineDelegate"):** Ein erster Fixversuch in `TwoLineDelegate::paint()`
(`opt.widget->style()` statt `QApplication::style()`) reichte nicht aus, da
Qt eine per Stylesheet gesetzte `item:selected`-Farbe nicht in eine über
`QPalette` abfragbare Farbe zurückspiegelt. Endgültiger Fix verwendet bei
Selektion direkt `GridStyle::kSelectionBackground`/`kSelectionForeground`
statt Style/Palette-Abfragen. Kein eigener automatisierter Test ergänzt —
reine `QPainter`-Zeichenlogik ohne öffentliches Zustands-API, Verifikation
weiterhin visuell durch Nessie, analog zu den übrigen Farb-Defaults dieser
Delegates.

@note **Bugfix (10.07.2026):** Rabatt (`reduction`) wurde in den Marktwert-
Feldern (`purchaseValueMarket`, `completePurchaseMarket`, `salePayoutMarket`)
weiterhin verrechnet, obwohl Brokerage dort schon ausgeschlossen war —
inkonsistent, da Rabatt fachlich zur Brokerage gehört (Kosten-Rabatt-Paar in
der C#-Referenz). Von Nessie bestätigt und behoben. Betrifft `test_marktwert_
coreScenario`, `test_depotwert_partialLotBrokerageAndReduction` und
`test_marktwert_emptyDetails_sameResult` — Sollwerte oben entsprechend neu
durchgerechnet (`completeCurValueMarket` bleibt bei 100%-gehaltenen Buys
algebraisch unverändert, `completePurchaseMarket`/`completeProfitLossMarket`
einzeln ändern sich). Alle anderen Tests nutzen Fixtures mit `reduction = 0`
und sind unverändert.

@note **`salePayoutFinal`/`saleProfitLossFinal` (erledigt 09.07.2026),
`salePayoutMarket` (erledigt 10.07.2026):** `test_depotwert_finalFields`
prüft `salePayoutFinal` (510,00€) und `saleProfitLossFinal` (106,04€) anhand
der Kernfixture, mit Cross-Check gegen `completeProfitLoss`.
`test_marktwert_coreScenario` prüft zusätzlich `salePayoutMarket` (517,00€,
gleiche Fixture, ohne Brokerage und ohne Rabatt). Ergänzend prüft
`test_depotwert_saleProfitLossFinal_matchesRealizedWhenFullySold` die reine
Algebra-Invarianz `saleProfitLossFinal == completeProfitLossMarket` im
Fully-Sold-Fall (held = 0), unabhängig von Hand nachgerechneten Zahlen.

@note **Erledigt 25.10.2026:** `marketValue` ist entfallen, `saleProfitLoss`
ist in `test_marktwert_coreScenario`, `test_split_realizedAndHeldValuesUseTodayScale`
und `test_beispielB_teilverkauf` direkt geprüft. Ursprünglicher Stand:

@note **Offen (bis 25.10.2026):** `saleProfitLoss` und `marketValue` (beide bereits vor dieser
Iteration vorhanden) werden jetzt auch von `PresenterShareDetails` für die
Marktwert-"Aktuelle Bestandsberechnung"-Box verwendet, haben in
`tst_sharecalculator.cpp` aber weiterhin keine direkte, isolierte Prüfung —
nur indirekt über `completeProfitLossMarket`/`completeCurValueMarket`, die
denselben `saleProfitLossMarket`-Rohwert anders verrechnen. Vorbestehende
Lücke, keine Regression durch diese Iteration, aber jetzt mit höherer
praktischer Relevanz.

---

### ShareSplitAdjuster (tests/utils/tst_sharesplitadjuster.cpp)

Executable: `tst_sharesplitadjuster`
Klasse unter Test: `ShareSplitAdjuster` — der Rechenkern der Aktiensplit-
Behandlung, Phase 1 (siehe ARCHITECTURE.md, "Offene Punkte", "Aktiensplits
werden nicht behandelt").

Anders als `tst_sharecalculator` braucht dieser Test **keine** Datenbank:
`ShareSplitAdjuster` ist bewusst zustandslos und datenbankfrei, alle
Eingangsdaten kommen als `QList<ShareSplitObject>` herein — gleicher Ansatz
wie `PortfolioSeriesCalculator`. Die Fixture-Werte spiegeln den Alphabet-
Fall aus der Architektur-Doku: ein Kauf von 5 Stück zu 1.003,00 € am
18.03.2020, 20:1-Split zum Ex-Tag 18.07.2022.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_volumeFactor_noSplits_returnsOne` | Keine Splits | Faktor 1,0 |
| `test_volumeFactor_splitAfterDate_applies` | Split nach dem Stichtag | Faktor 20,0 |
| `test_volumeFactor_splitOnOrBeforeDate_doesNotApply` | Split am/vor dem Stichtag | Faktor bleibt 1,0 — der Beleg des Splittags selbst liegt fachlich vor dem Split |
| `test_volumeFactor_multipleSplits_cumulate` | Zwei Splits (4:1, dann 20:1), Stichtag vor beiden | Faktor 80,0 (kumuliert) |
| `test_volumeFactor_dateBetweenTwoSplits_onlyLaterApplies` | Stichtag zwischen den beiden Splits | Faktor 20,0, nicht 80,0 |
| `test_volumeFactor_reverseSplit_isFractional` | Reverse-Split 1:10 | Faktor 0,1 |
| `test_volumeFactor_unsortedInput_stillCumulatesCorrectly` | Splits in beliebiger Reihenfolge übergeben | Ergebnis unverändert (80,0) |
| `test_volumeFactor_dateAfterAllSplits_returnsOne` | Stichtag nach allen Splits | Faktor 1,0 |
| `test_priceFactorForHistory_unadjustedSplit_applies` | `pricesAdjusted = false` | Faktor 20,0 |
| `test_priceFactorForHistory_adjustedSplit_doesNotApply` | `pricesAdjusted = true` | Faktor 1,0 — Gegenstück zum Alphabet-Fall |
| `test_priceFactorForHistory_mixedSplits_onlyUnadjustedCumulate` | Ein bereinigter + ein unbereinigter Split | Nur der unbereinigte trägt bei (20,0, nicht 80,0) |
| `test_adjustedVolume_scalesUp` | 5 Stück, Faktor 20 | 100,0 |
| `test_adjustedTransactionPrice_scalesDown` | Alphabet-Fall: 1.003,00 € Beleg-Kurs | 50,15 € |
| `test_adjustedTransactionPrice_valueInvariant` | Stückzahl × Preis vor/nach Umrechnung | Exakt gleich (Algebra-Invariante) |
| `test_adjustedTransactionPrice_noSplits_isUnchanged` | Keine Splits | Preis unverändert |
| `test_adjustedHistoryPrice_unadjustedHistory_isScaledDown` | Alphabet-Fall, Tageswert | 1.003,00 € → 50,15 € |
| `test_adjustedHistoryPrice_alreadyAdjustedHistory_isUnchanged` | Bereits bereinigte Historie | Kurs unverändert |
| `test_dateAfterSplit_pricesAndVolumesUnchanged` | Stichtag nach dem Split | Stückzahl und beide Preis-Umrechnungen unverändert |

---

### ChartPointSearch (tests/utils/tst_chartpointsearch.cpp)

Executable: `tst_chartpointsearch`
Klasse unter Test: `ChartPointSearch`

Gemeinsame Naechster-Datenpunkt-Suche fuer die Chart-Tooltips (19.09.2026,
siehe ARCHITECTURE.md, "Nächster-Datenpunkt-Suche liegt in beiden Charts
doppelt vor" unter "Erledigt / Archiv"). Fuehrt die getrennten Umsetzungen
aus `ViewChart` und `ViewPortfolioChart` zusammen; die Grenzfaelle standen
vorher als `test_nearestDataPoint_boundaryCases` in `tst_mainwindow.cpp`.

@note Kein `QCoreApplication`, keine `.cpp` aus `app/` im Testziel --
header-only und zustandslos, gleiche Bauweise wie `tst_valueformatter`. Die
Verdrahtung in den beiden Views pruefen weiterhin die Hover-Tests in
`tst_mainwindow.cpp`.

| Test | Prueft |
| ---- | ----- |
| `test_points_emptyListReturnsMinusOne` | leere Liste ergibt -1 |
| `test_points_beforeFirstReturnsFirst` | Maus vor dem ersten Punkt |
| `test_points_afterLastReturnsLast` | Maus nach dem letzten Punkt |
| `test_points_exactHit` | exakter Treffer |
| `test_points_closerToPrevious` | naeher am linken Nachbarn |
| `test_points_closerToNext` | naeher am rechten Nachbarn |
| `test_points_tieGoesToLaterPoint` | bei gleichem Abstand gewinnt der spaetere Punkt |
| `test_points_singlePointAlwaysWins` | einzelner Punkt, Maus links und rechts davon |
| `test_msecs_emptyListReturnsMinusOne` | leere Liste bei der Millisekunden-Ueberladung |
| `test_msecs_boundariesAndNeighbours` | dieselben Faelle fuer `QList<qint64>` -- die Umrechnung nach double verschiebt nichts |
| `test_msecs_realisticDayTimestamps` | echte Tageszeitstempel, Maus knapp vor und knapp nach der Tagesmitte |
| `test_template_customProjection` | allgemeine Vorlage mit eigener X-Funktion liefert den passenden Index |

---

### BrokerageAssignment (tests/utils/tst_brokerageassignment.cpp)

Executable: `tst_brokerageassignment`
Klasse unter Test: `BrokerageAssignment`

Zentrale Regel, welcher Kosteneintrag wozu gehört (30.12.2026, v1.42.3, siehe
ARCHITECTURE.md, "Zuordnung der Kosteneinträge"). Keine Datenbank, im Testziel
nur `BrokerageObject.cpp`.

| Test | Prüft |
| ---- | ----- |
| `test_kindOf_threeKinds` | Kauf, Verkauf, freistehend |
| `test_kindOf_buyAndSale_countsAsBuy` | beide Verweise gesetzt: Kauf |
| `test_forBuy_singleEntry_isReturnedUnchanged` | ein Eintrag je Kauf kommt unverändert zurück, netto 10,00 bei 12,50 Gebühr und 2,50 Rabatt |
| `test_forBuy_unknownBuy_isInvalidAndZero` | Kauf ohne Kosten: ungültiges Objekt, alle Beträge 0 |
| `test_forBuy_severalEntries_areSummed` | zwei Einträge: 15 / 3 / 1, Rabatt 3, netto 16; GUID vom ersten |
| `test_standalone_onlyEntriesWithoutLink` | nur Einträge ohne Verweis, Reihenfolge bleibt |
| `test_emptyList` | leere Liste |

---

### NumberParser (tests/utils/tst_numberparser.cpp)

Executable: `tst_numberparser`
Klasse unter Test: `NumberParser`

Zentrale Umwandlung von Feldtext in Zahlen (06.09.2026, siehe
ARCHITECTURE.md, "Zahlenfelder verlieren Werte ab 1.000 beim Zuruecklesen").
Ersetzt sieben Kopien in sechs Formularen, von denen sechs ein
Tausendertrennzeichen nicht verkrafteten.

@note Kein `QCoreApplication`, keine `.cpp` aus `app/` im Testziel --
header-only und zustandslos, gleiche Bauweise wie `tst_valueformatter`.
`QLocale::setDefault(QLocale::German)`, weil ueber `QLocale()` gelesen wird.

| Test | Prueft |
| ---- | ----- |
| `test_parse_thousandsSeparatorIsRead` | "1.003,00" ergibt 1003,0 -- der eigentliche Bugfix |
| `test_parse_millionsWithTwoSeparators` | "1.234.567,89" mit zwei Trennzeichen |
| `test_parse_germanDecimal` | "48,5950" |
| `test_parse_plainInteger` | "50" ohne Nachkommastellen |
| `test_parse_withoutGroupingIsAlsoValid` | Gruppierung ist erlaubt, aber nicht verlangt |
| `test_parse_trimsSurroundingWhitespace` | Leerraum um den Wert |
| `test_parse_negativeValue` | negatives Vorzeichen |
| `test_parse_emptyIsZeroAndOk` | leeres Feld ist 0,0 MIT Erfolg -- sonst waere jede nicht ausgefuellte Gebuehr ein Fehler |
| `test_parse_whitespaceOnlyIsZeroAndOk` | dasselbe fuer reinen Leerraum |
| `test_parse_cStyleDecimalIsRejected` | "204.71" ist keine gueltige deutsche Zahl |
| `test_parse_malformedGroupingIsRejected` | "1.5" wird gemeldet statt zu 15 zu werden |
| `test_parse_lettersAreRejected` | "abc" |
| `test_parse_trailingUnitIsRejected` | "48,59 €" -- aus einer Tabelle kopiert |
| `test_parse_okPointerIsOptional` | Aufruf ohne Flag stuerzt nicht ab |
| `test_parse_roundTripWithFormatPriceForInput` | was geschrieben wird, muss gelesen werden koennen |

Dazu drei Regressionstests auf Formularebene, die den vollstaendigen Kreis
pruefen -- laden, anzeigen, zuruecklesen. Sie liegen bewusst bei den
Formularen und nicht hier, weil nur dort das Zusammenspiel aus
`formatMoney()`/`formatVolume()` beim Schreiben und `parseDouble()` beim
Lesen entsteht; der Parser allein haette den Fehler nie gezeigt.

| Test | Datei |
| ---- | ----- |
| `test_viewBuyEdit_loadBuy_fourDigitValuesSurviveReadBack` | `tst_buysform.cpp` |

Rueckmeldung unlesbarer Eingaben (07.09.2026, je drei Presenter-Tests in vier
Formularen). Der Stub haelt die Antwort auf `hasUnreadableFields()` in
`unreadableFields` vor, `setFieldError()` schneidet die markierten
Feldschluessel in `fieldErrors` mit — beides ergaenzt fuer diese Runde.

| Test (je Formular mit eigenem Praefix) | Prueft |
| ---- | ----- |
| `..._unreadableField_blocksSave` | onSave() zeigt eine Meldung und schliesst den Dialog nicht |
| `..._unreadableField_isMarkedInTheMask` | der Presenter ruft setFieldError() fuer genau dieses Feld |
| `..._unreadableField_messageDiffersFromMissingField` | die Meldung nennt nicht "Pflichtangaben", sondern die Zahl — beides verlangt verschiedene Abhilfen |

Kosten und Aktiensplits (09.09.2026) haben keine Feldanzeige und pruefen
deshalb anderes — dort liefert `hasUnreadableFields()` Anzeigenamen:

| Test | Prueft |
| ---- | ----- |
| `test_presenterBrokerageEdit_unreadableField_blocksSave` / `test_presenter_unreadableField_blocksSave` | onSave() zeigt eine Meldung |
| `..._unreadableField_messageNamesTheField` | die Meldung nennt den Feldnamen — ohne rote Markierung ist das die einzige Ortsangabe |
| `..._unreadableField_messageDiffersFromValueCheck` / `..._messageDiffersFromRatioCheck` | nicht die bestehende Wertpruefung mit unzutreffender Begruendung |
| `test_viewBuyEdit_hasUnreadableFields_detectsNonNumericText` | die View selbst erkennt unlesbaren Feldinhalt (nur im Kaufformular, stellvertretend fuer alle vier) |
| `test_viewBuyEdit_numericValidators_useStandardNotation` | kein Zahlenfeld steht auf wissenschaftlicher Notation (07.09.2026, stellvertretend fuer alle sechs Formulare) |
| `test_viewBuyEdit_numericValidators_rejectGroupSeparator` | "20.02" ist fuer jeden Zahlenfeld-Validator Invalid, "20,02" bleibt Acceptable (08.09.2026) |
| `test_viewBuyEdit_loadBuy_inputFieldsHaveNoGroupSeparator` | was die Anwendung in ein Eingabefeld schreibt, kommt unveraendert zurueck — auch vierstellig |
| `test_viewBuyEdit_loadBuy_fiveDecimalVolumeSurvivesReadBack` | eine Stueckzahl 0,56153 steht nach loadBuy() unverkuerzt im Feld und wird so zurueckgelesen (21.12.2026, vorher kuerzte das Befuellen auf vier Stellen) |
| `test_viewSaleEdit_loadSale_fiveDecimalVolumeSurvivesReadBack` (`tst_salesform.cpp`) | dasselbe fuer loadSale() |
| `test_viewDividendEdit_loadDividend_fiveDecimalVolumeSurvivesReadBack` (`tst_dividendform.cpp`) | dasselbe fuer loadDividend() |

@note Nicht abgedeckt: dass die rote Markierung tatsaechlich am richtigen
Widget erscheint. Das haengt an den Statussymbolen der echten View und
bleibt Sichtpruefung — gleiche Lage wie bei der Beschriftung des
Details-Dialogs.
| `test_viewSaleEdit_loadSale_fourDigitValuesSurviveReadBack` | `tst_salesform.cpp` |
| `test_viewBrokerageEdit_loadBrokerage_fourDigitValuesSurviveReadBack` | `tst_brokeragesform.cpp` |

---

### ShareApiUrl (tests/utils/tst_shareapiurl.cpp)

Executable: `tst_shareapiurl`
Funktionen unter Test: `ShareApiUrl::buildMarketPriceUrl()`,
`ShareApiUrl::buildDailyValuesUrl()`, `ShareApiUrl::normaliseTemplate()`,
`ShareApiUrl::eodhdEarliestStartDate()`

Refactor v1.33.1 (12.12.2026), erster Schritt der zentralen
API-URL-Vorlagen (siehe ARCHITECTURE.md, "URL-Bau für Kurs und Tageswerte
(ShareApiUrl)"). Die Tests zu `MainWindow::buildDailyValuesUrl()` aus
`tst_mainwindow` sind hierher umgezogen. Weil "heute" jetzt ein Parameter
ist, prüfen sie feste Daten (Stichtag 12.12.2026) statt Abständen zu
`QDate::currentDate()`; dazugekommen sind die Grenzfälle "genau ein Monat",
"Tag davor" und "genau 60 Monate", die vorher nicht zuverlässig prüfbar
waren.

@note Kein `QCoreApplication`, keine `.cpp` aus `app/` im Testziel --
`ShareApiUrl.h` ist header-only; aus `models/ShareObject.h` wird nur die
Aufzaehlung `ShareParsingType` gebraucht.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_buildMarketPriceUrl_xmlEscapedAmpersand_isResolved` | Kurs-URL mit `&amp;` | Zu `&` aufgelöst |
| `test_buildMarketPriceUrl_otherwiseUnchanged` | Kurs-URL mit `{0}`, leere URL | Unverändert (kein Platzhalter-Ersatz bei Kurs-URLs), leer bleibt leer |
| `test_normaliseTemplate_convertsCSharpPlaceholdersAndAmpersand` | `{0}`/`{1}` und `&amp;` | `%1`/`%2` und `&` |
| `test_buildDailyValuesUrl_normalizesPlaceholdersAndAmpersand` | OnVista-Vorlage mit `{0}`/`{1}`/`&amp;`, keine Tageswerte | Exakte URL `from=2021-12-12&period=Y5` |
| `test_buildDailyValuesUrl_noExistingData_onVista_returns5YearWindow` | OnVista, keine Tageswerte | `from=2021-12-12&period=Y5` |
| `test_buildDailyValuesUrl_noExistingData_yahoo_returns20yPeriod` | Yahoo, keine Tageswerte | `range=20y` |
| `test_buildDailyValuesUrl_periodWindows` (10 Datenzeilen) | Letzter Tageswert 5 Tage, Tag vor einem Monat, genau 1 Monat, 2, 4, 9, 20, 40, genau 60 und 70 Monate zurück | Je Zeile Yahoo-`range` und OnVista-`from`/`period` exakt (1mo/M1 … 5y/Y5, ab 60 Monaten Rückfall-Zweig) |
| `test_buildDailyValuesUrl_regexParsingType_returnsEmptyString` | `ShareParsingType::Regex` | Leerer String, mit und ohne vorhandene Tageswerte |
| `test_eodhdEarliestStartDate_is1900` | Startdatum ohne Tageswerte | 01.01.1900 |
| `test_buildDailyValuesUrl_eodhd_noExistingData_requestsMaximumHistory` | EODHD, keine Tageswerte | `from=1900-01-01` |
| `test_buildDailyValuesUrl_eodhd_existingData_startsAtLatestDate` | EODHD, letzter Tag 04.12.2026 | `from=2026-12-04`, kein Zeitfenster |
| `test_buildDailyValuesUrl_eodhd_ignoresToday` | Zwei verschiedene Stichtage | Gleiche URL (EODHD kennt keine Zeitfenster) |
| `test_buildDailyValuesUrl_eodhd_missingFmt_isAdded` | Vorlage ohne `fmt` | `&fmt=json` angehängt |
| `test_buildDailyValuesUrl_eodhd_xmlEscapedAmpersand_isNormalised` | `&amp;` in der Vorlage | Zu `&` aufgelöst |
| `test_buildDailyValuesUrl_eodhd_templateWithoutPlaceholder_keptAsIs` | Vorlage ohne `{0}` | Unverändert benutzt |
| `test_buildDailyValuesUrl_eodhd_emptyTemplate_returnsEmpty` | Leere Vorlage | Leerer String |
| `test_supportsTemplate_matrix` (**v1.34.0**) | Alle Quellen × Kurs/Tageswerte | Vorlagen nur bei Yahoo (beide) und EODHD (Tageswerte) |
| `test_defaultTemplates_areValid` (**v1.34.0**) | Eingebaute Vorlagen | `validateTemplate()` ohne Fehler |
| `test_placeholdersIn_and_templateUsesExtra` (**v1.34.0**) | Vorlage mit drei Platzhaltern | Namen in Reihenfolge, `{ZUSATZ}` erkannt |
| `test_validateTemplate_rejects` (11 Datenzeilen, **v1.34.0**) | leer, kein http, unbekannter Platzhalter, `{0}`, `{VON}` beim Kurs, `{ZEITRAUM}` bei EODHD, fehlende Pflicht-Platzhalter, `api_token`, Quelle ohne Vorlage | passender Fehlertext |
| `test_validateTemplate_acceptsOptionalPlaceholders` (**v1.34.0**) | EODHD mit allen optionalen Platzhaltern | gültig |
| `test_buildDailyValuesUrl_share_eodhdTemplate_noData_maximumHistory` / `…_startsAtLatestDate` (**v1.34.0**) | Kürzel bei EODHD | `from=1900-01-01` bzw. letzter Tag |
| `test_buildDailyValuesUrl_share_ownUrlIgnoredInTemplateMode` (**v1.34.0**) | Kürzel und eigene URL | Vorlage gilt |
| `test_buildDailyValuesUrl_share_yahooTemplate_periodCodes` (**v1.34.0**) | Yahoo-Vorlage | `range=20y` bzw. `3mo` |
| `test_buildMarketPriceUrl_share_yahooTemplate` / `…_symbolIsPercentEncoded` (**v1.34.0**) | Yahoo-Kurs | `symbols=AZHB.F`; `^GDAXI` → `%5EGDAXI` |
| `test_buildUrls_share_withoutSymbol_useOwnUrlAsBefore` (**v1.34.0**) | ohne Kürzel | Verhalten wie bis v1.33.1, leere Kurs-URL kein Fehler |
| `test_buildDailyValuesUrl_share_emptyOwnUrl_isReported` (**v1.34.0**) | leere eigene Tageswerte-URL | Fehler "Ungültige Tageswerte-URL" |
| `test_buildUrls_share_symbolForSourceWithoutTemplate_isError` (**v1.34.0**) | Kürzel bei Regex | Fehler "nicht mit Vorlagen" |
| `test_fillTemplate_allPlaceholders` / `…_missingExtra_isError` (**v1.34.0**) | eigene Vorlage mit allen Platzhaltern | exakte URL; ohne Zusatz Fehler |
| `test_checkTemplateInput` (**v1.34.0**) | gültig, leer, Leerzeichen, URL statt Kürzel, Quelle ohne Vorlage | Meldungen mit "Kurs: " bzw. "Tageswerte: " vorn |
| `test_storeTemplate_onlyDeviationIsStored` (**v1.35.0**) | abweichende EODHD-Vorlage speichern, dann Standard | gespeichert und wirksam; der Standard selbst entfernt den Eintrag |
| `test_storeTemplate_sourceWithoutTemplate_isIgnored` (**v1.35.0**) | OnVista | keine Vorlage, auch nicht aus der INI |
| `test_customTemplate_isUsedForAllSharesWithSymbol` (**v1.35.0**) | geänderte Yahoo-Kurs-Vorlage, zwei Kürzel | beide URLs aus der neuen Vorlage; eigene URL unberührt |
| `test_invalidStoredTemplate_isReportedAtBuild` (**v1.35.0**) | von Hand kaputte Vorlage in der INI | Fehler "ungültig" vor dem Abruf |
| `test_validateTemplate_rejectsStoredKeyText` (**v1.35.0**) | Schlüssel-Text in der Vorlage | Fehler "API-Schlüssel" |
| `test_maskedPreviewUrl_queryKeyAppendedLikeParser` (**v1.35.0**, 13.12.2026) | EODHD-URL mit und ohne `?` | `api_token=***` hinten angehängt wie im Parser |
| `test_maskedPreviewUrl_headerKeySources_unchanged` (**v1.35.0**, 13.12.2026) | Yahoo, OnVista, leere URL | URL unverändert; Hinweistexte nennen `X-API-KEY` bzw. `api_token=***` |
| `test_customTemplate_extractSymbolUsesIt` (**v1.35.0**) | Umstell-Hinweis mit geänderter Vorlage | Kürzel aus der neuen Vorlage |
| `test_extractSymbol` (12 Datenzeilen, **v1.34.0**) | gespeicherte URLs (EODHD mit/ohne `fmt`, `&amp;`, zusätzlicher Parameter, ohne Startdatum, anderer Host, Yahoo-Kurs auch umsortiert, Yahoo-Tageswerte mit `%1` und `%2C`, OnVista, EODHD-Kurs, leer) | Kürzel bzw. leer |

### ValueFormatter (tests/utils/tst_valueformatter.cpp)

Executable: `tst_valueformatter`
Klasse unter Test: `ValueFormatter`

Zentrale Kurs-Formatierung (05.09.2026, siehe ARCHITECTURE.md, "Kurs-Anzeige
durchgaengig mit vier Nachkommastellen"). Die Tests halten die eine
Eigenschaft fest, um die es geht: ein Kurs bekommt vier Nachkommastellen,
nicht zwei. Seit 21.12.2026 ausserdem: eine Stueckzahl bekommt fuenf
Nachkommastellen, in Anzeige und Eingabe (ARCHITECTURE.md, "Stückzahl mit
fünf Nachkommastellen").

@note Kein `QCoreApplication` in `main()` und keine einzige `.cpp` aus `app/`
im Testziel — der Helfer ist header-only und zustandslos, gleiche Bauweise
wie `tst_sharesplitadjuster`/`tst_sharesplithint`.
`QLocale::setDefault(QLocale::German)` wird gesetzt, weil ueber `QLocale()`
formatiert wird und die CI-Runner nicht deutsch laufen.

| Test | Prueft |
| ---- | ----- |
| `test_formatPrice_hasFourDecimals` | 48,595 wird zu "48,5950" |
| `test_formatPrice_padsShortValues` | 50,0 wird zu "50,0000" — die Spalte springt nicht je Zeile |
| `test_formatPrice_doesNotRoundAwayTheFourthDecimal` | Regression fuer den Feldfall: die vierte Stelle bleibt stehen |
| `test_formatPrice_usesGroupSeparatorForLargeValues` | 1003,0 wird zu "1.003,0000" (vierstellige Kurse gibt es) |
| `test_formatPrice_negativeKeepsSign` | Kursdifferenzen koennen negativ sein |
| `test_formatPrice_zeroIsNotEmpty` | 0,0 wird zu "0,0000" |
| `test_formatPrice_hasNoUnitSuffix` | kein Euro-Zeichen — die Einheit haengt die Aufrufstelle an |
| `test_formatPriceForInput_omitsGroupSeparator` | 1003,0 wird zu "1003,0000" — kein Tausendertrennzeichen |
| `test_formatPriceForInput_keepsGermanDecimalSeparator` | nur das Gruppierungszeichen faellt weg, das Komma bleibt |
| `test_formatPriceForInput_matchesFormatPriceBelowThousand` | unterhalb 1.000 sind beide Funktionen deckungsgleich |
| `test_formatPriceForInput_doesNotLeakOptionIntoDefaultLocale` | die NumberOption wirkt nur lokal, nicht auf die Standard-Locale |
| `test_formatMoney_hasTwoDecimals` | Geldbetrag 1.234,50 |
| `test_formatMoney_keepsGroupSeparator` | in der ANZEIGE bleibt das Tausendertrennzeichen |
| `test_formatVolume_hasFiveDecimals` | 168,50796 bleibt "168,50796" — der Fall, der die Zusammenlegung ausgeloest hat; bis 21.12.2026 vier Stellen ("168,5080") |
| `test_formatVolume_keepsGroupSeparator` | in der ANZEIGE 2.500,00000 mit Tausendertrennzeichen |
| `test_formatVolumeForInput_omitsGroupSeparator` | im EINGABEFELD 2500,00000 ohne Tausendertrennzeichen |
| `test_formatVolumeForInput_keepsFifthDecimal` | 0,56153 bleibt "0,56153" — der Fall, der beim Bearbeiten gekuerzt wurde |
| `test_formatVolumeForInput_zeroIsPadded` | Vorbelegung und Reset der Stueckzahlfelder: "0,00000" |
| `test_volumeDecimals_isFive` | `ValueFormatter::kVolumeDecimals` ist 5 |
| `test_formatPercent_hasTwoDecimals` | Prozentwert 3,46 |
| `test_formatMoney_hasNoUnitSuffix` | keine Einheit — die haengt die Aufrufstelle an |
| `test_formatMoney_andFormatPriceDifferInPrecision` | ein Kurs ist kein Geldbetrag |
| `test_formatExchangeRate_hasFourDecimals` | Devisenkurs 1,0834 |
| `test_formatExchangeRate_neutralRatioIsPadded` | Vorgabe 1,0 wird zu "1,0000" |

---

### ShareSplitHint (tests/utils/tst_sharesplithint.cpp)

Executable: `tst_sharesplithint`
Klasse unter Test: `ShareSplitHint`

Formatierung der Split-Hinweise unter den Kauf- und Verkaufsdaten, Phase 3b
der Aktiensplit-Behandlung (09.08.2026, siehe ARCHITECTURE.md,
"Split-Hinweis in den Editier-Dialogen").

@note Kein `QCoreApplication` in `main()` — der Helfer ist zustandslos, greift
nicht auf Qt SQL zu und instanziiert keine Widgets, gleiche Bauweise wie
`tst_sharesplitadjuster`. `QLocale::setDefault(QLocale::German)` wird
trotzdem gesetzt: der Helfer formatiert über `QLocale()`, und CI-Runner laufen
nicht mit deutschem Locale.

hasSplitAfter():

| Test | Prüft |
| ---- | ----- |
| `test_hasSplitAfter_emptyList_false` | Keine Splits → false |
| `test_hasSplitAfter_splitLater_true` | Split nach dem Belegdatum → true |
| `test_hasSplitAfter_splitEarlier_false` | Split vor dem Belegdatum → false |
| `test_hasSplitAfter_splitOnSameDay_false` | Split AM Belegdatum → false |
| `test_hasSplitAfter_invalidDate_false` | Ungültiges Datum → false, kein Absturz |

footerText():

| Test | Prüft |
| ---- | ----- |
| `test_footerText_noSplits_mentionsCurrentState` | Text ist auch ohne Split belegt |
| `test_footerText_onlyEarlierSplits_mentionsCurrentState` | Frühere Splits zählen nicht |
| `test_footerText_singleSplit_showsRatioDateAndConversion` | Verhältnis, Datum, umgerechnete Stückzahl und Preis |
| `test_footerText_singleSplit_productStaysEqual` | 5 × 1.003,00 € = 100 × 50,15 € |
| `test_footerText_reverseSplit_scalesDown` | 1:10 → aus 100 à 5,00 € werden 10 à 50,00 € |
| `test_footerText_multipleSplits_showsCountAndLatest` | "2 Splits", jüngstes Verhältnis, kumulierter Faktor 80 |
| `test_footerText_multipleSplits_onlyCountsThoseAfterTheDate` | Beleg zwischen zwei Splits sieht nur den späteren |
| `test_footerText_unsortedSplits_stillNamesTheLatest` | Unsortierte Eingabe liefert dasselbe Ergebnis |
| `test_footerText_pricesAdjustedFlag_isIrrelevantHere` | `prices_adjusted` verändert den Hinweis nicht |
| `test_footerText_zeroVolume_doesNotCrash` | Frisch geöffnetes Formular (0 Stück, 0 €) |
| `test_footerText_fractionalRatio_keepsDecimals` | 3:2 wird nicht auf ganze Zahlen gerundet |

tooltipText() und Formatierung:

| Test | Prüft |
| ---- | ----- |
| `test_tooltipText_noSplits_isEmpty` | Leerer Tooltip ohne Splits |
| `test_tooltipText_listsAllSplitsAfterTheDate` | Beide Splits, eine Zeile je Split |
| `test_tooltipText_skipsSplitsBeforeTheDate` | Frühere Splits fehlen |
| `test_describeSplit_wholeRatioHasNoDecimals` | "20:1", nicht "20,00:1,00" |
| `test_describeSplit_reverseSplitKeepsOrder` | "1:10", nicht "10:1" |
| `test_formatRatioPart_fractionalKeepsTwoDecimals` | 1,5 bleibt 1,50 |
| `test_formatRatioPart_wholeNumberHasNoDecimals` | 20,0 wird "20" |

@note `test_footerText_pricesAdjustedFlag_isIrrelevantHere` sichert eine
Unterscheidung, die leicht verrutscht: `prices_adjusted` betrifft
ausschliesslich die Tageswert-Historie (`priceFactorForHistory()`). Belege
liegen IMMER in Beleg-Skala vor. Würde der Hinweis versehentlich den
History-Faktor verwenden, zeigte er bei einem bereits bereinigten Split gar
keine Umrechnung mehr an — obwohl die Stückzahl auf dem Beleg sehr wohl eine
alte ist.

@note `test_footerText_unsortedSplits_stillNamesTheLatest` prüft eine
Eigenschaft, die im laufenden Betrieb nie gebraucht wird —
`ShareSplitRepository::findByShare()` liefert stets sortiert. Der Helfer ist
aber öffentlich und wird von zwei Presentern aufgerufen; verlässt er sich
stillschweigend auf die Sortierung, nennt er beim ersten Aufrufer mit anderer
Reihenfolge den falschen Splittag.

@note `test_footerText_singleSplit_productStaysEqual` ist der Test, der den
eigentlichen Zweck des Hinweises festhält. Stückzahl mal Preis muss über einen
Split hinweg gleich bleiben; würde nur die Stückzahl umgerechnet, sähe der
Nutzer eine scheinbare Wertvervielfachung.

---

### SplitPriceJumpDetector (tests/utils/tst_splitpricejumpdetector.cpp)

Executable: `tst_splitpricejumpdetector`
Klasse unter Test: `SplitPriceJumpDetector` — zustandsloser, DB-freier
Heuristik-Helfer hinter dem "Prüfen"-Knopf im Split-Dialog (13.08.2026,
siehe ARCHITECTURE.md, "Automatische Erkennung split-bereinigter
Kurshistorie"). Fixture-Werte lehnen sich lose an den Alphabet-Fall an
(20:1-Split, Ex-Tag 18.07.2022).

@note Kein `QCoreApplication` in `main()` — gleiche Bauweise wie
`tst_sharesplitadjuster`/`tst_sharesplithint`: der Helfer ist zustandslos
und greift nicht auf Qt SQL zu.

Sprung erkannt (`Result::NotAdjusted`):

| Test | Prüft |
| ---- | ----- |
| `test_detect_clearJump_returnsNotAdjusted` | Kurs springt vor/nach dem Ex-Tag um ~Faktor 20 |
| `test_detect_reverseSplit_smallFactor_stillDetectsJump` | Reverse-Split 1:10 (Faktor 0,1): Kurs steigt statt zu fallen |

Kein Sprung (`Result::Adjusted`):

| Test | Prüft |
| ---- | ----- |
| `test_detect_noJump_returnsAdjusted` | Kurs bleibt über den Ex-Tag hinweg im selben Bereich |

Uneindeutig (`Result::Ambiguous`):

| Test | Prüft |
| ---- | ----- |
| `test_detect_ratioBetweenBands_returnsAmbiguous` | Verhältnis 5,0 liegt weder nah bei 1,0 noch nah beim Faktor 20 |
| `test_detect_smallFactor_overlappingBands_returnsAmbiguous` | Faktor 1,25 (5:4): Toleranzbänder um 1,0 (±15 %) und um 1,25 (±20 %) überlappen sich |

Nicht genug Daten (`Result::InsufficientData`):

| Test | Prüft |
| ---- | ----- |
| `test_detect_noDataAtAll_returnsInsufficientData` | Leere Kurshistorie |
| `test_detect_onlyDataBefore_returnsInsufficientData` | Nur ein Kurs vor dem Ex-Tag, keiner danach |
| `test_detect_onlyDataAfter_returnsInsufficientData` | Nur ein Kurs nach dem Ex-Tag, keiner davor |
| `test_detect_dataOutsideLookbackWindow_ignored` | Kurs weit außerhalb des Standardfensters (15 Tage) zählt nicht |
| `test_detect_invalidExDate_returnsInsufficientData` | Ungültiges Ex-Tag-Datum |
| `test_detect_zeroFactor_returnsInsufficientData` | Faktor 0,0 |

Ex-Tag und Nachbar-Splits als Fenstergrenzen:

| Test | Prüft |
| ---- | ----- |
| `test_detect_priceOnExDateItself_countsAsBefore` | Ein Kurs GENAU am Ex-Tag zählt als "davor" — dieselbe Konvention wie `ShareSplitAdjuster::volumeFactor()` |
| `test_detect_previousSplitDate_boundsWindowStart` | Ein früherer Nachbar-Split begrenzt das Suchfenster nach hinten |
| `test_detect_nextSplitDate_boundsWindowEnd_inclusive` | Ein Kurs genau am späteren Nachbar-Split zählt noch mit (inklusive) |
| `test_detect_dataAfterNextSplitDate_excluded` | Ein Kurs nach dem späteren Nachbar-Split zählt nicht mehr |

Nächstgelegener Kurs:

| Test | Prüft |
| ---- | ----- |
| `test_detect_picksNearestPriceOnEachSide` | Wählt den jeweils nächstgelegenen Kurs vor/nach dem Ex-Tag, nicht irgendeinen aus dem Fenster |

@note `test_detect_priceOnExDateItself_countsAsBefore` sichert dieselbe
Randregel wie `ShareSplitAdjuster::volumeFactor()` — siehe auch
"Bruchstücke bei Reverse-Splits nicht abgedeckt" in ARCHITECTURE.md, wo
genau diese Regel die Grundlage für das dortige Vorgehen ist.

Gegenprobe des Verhältnisses (Punkt 3 der Split-Plausibilitätsprüfung,
22.08.2026): passt der gemessene Sprung besser zu einem anderen Verhältnis
als zu dem eingetragenen? Das ist eine deutlich feinere Frage als die
Ja/Nein-Einordnung darüber — deren Toleranzbänder sind mit plus/minus 20
Prozent so weit, dass bei eingetragenen 19 auch ein gemessener Sprung von
19,98 als Treffer durchgeht. Verglichen wird deshalb gegen 3 Prozent.

| Test | Prüft |
| ---- | ----- |
| `test_detect_enteredRatioTooSmall_reportsMismatch` | Feldfall: 19 eingetragen, gemessen 19,98 → Hinweis auf 20 |
| `test_detect_enteredRatioCorrect_noMismatch` | 20 eingetragen und gemessen → still |
| `test_detect_enteredRatioTooLarge_reportsMismatch` | 21 eingetragen → Hinweis auf 20 |
| `test_detect_adjustedHistory_neverReportsMismatch` | Ohne Sprung kein Verhältnis ablesbar |
| `test_detect_insufficientData_neverReportsMismatch` | Ohne Kurse erst recht nicht |
| `test_detect_ambiguousResult_canStillReportMismatch` | 5:1 gemessen bei 20:1 eingetragen: Haken-Frage uneindeutig, Verhältnis benennbar |
| `test_detect_reverseSplit_wrongRatio_reportsMismatch` | Reverse-Split: Kandidat ist der Kehrwert der nächsten ganzen Zahl |
| `test_detect_reverseSplit_correctRatio_noMismatch` | Reverse-Split mit richtigem Verhältnis bleibt still |
| `test_detect_noisyPriceWithinTolerance_staysSilent` | 20,5 gemessen bei 20 eingetragen: 2,5 % sind Tagesschwankung |
| `test_detect_smallFactorSplit_staysSilent` | 5:4-Split: die nächste ganze Zahl wäre 1, also gar kein Split |

@note `test_detect_enteredRatioTooLarge_reportsMismatch` haelt fest, warum
diese Stufe ueberhaupt existiert. Ein zu grosses Verhaeltnis erzeugt nie eine
Unterdeckung — die Bestandspruefungen der Punkte 1 und 2 koennen es
grundsaetzlich nicht sehen. Der gemessene Kurssprung ist dafuer die einzige
Gegenprobe.

@note `test_detect_noisyPriceWithinTolerance_staysSilent` und
`test_detect_smallFactorSplit_staysSilent` sichern die Zurueckhaltung nach
unten ab: lieber kein Hinweis als ein falscher. Ohne sie waere die Toleranz
frei verstellbar, ohne dass ein Test widerspricht.

Die Anbindung an den "Prüfen"-Knopf prüfen fünf Tests in
`tst_sharesplitsform.cpp`, Abschnitt "Gegenprobe des Verhältnisses":
Hinweistext bei zu kleinem und bei zu grossem Verhältnis, Wechsel der
Einfärbung auf "manuelle Entscheidung nötig", kein Zusatz bei richtigem
Verhältnis, und kein Zusatz ohne gemessenen Sprung.

@note `test_presenter_onCheckPriceJump_ratioMismatch_switchesTone` hält
fest, dass der "Kurshistorie bereinigt"-Haken trotz Verhältnis-Verdacht
gesetzt wird. Das sind zwei verschiedene Fragen; nur die Einfärbung wechselt,
damit die Zeile nicht Entwarnung signalisiert, während etwas zu prüfen ist.

---

### SplitAudit (tests/utils/tst_splitaudit.cpp)

Executable: `tst_splitaudit`
Klasse unter Test: `SplitAudit` — zustandsloser, DB-freier
Helfer hinter Phase 4b der Aktiensplit-Behandlung (20.08.2026, siehe
ARCHITECTURE.md, "Automatische Nachprüfung nach Tageswert-Abruf"). Baut auf
`SplitPriceJumpDetector` auf: `check()` vergleicht dessen Ergebnis je Split
gegen das gespeicherte `ShareSplitObject::pricesAdjusted()` und meldet
Widersprüche, schreibt selbst nichts. Fixture-Werte teils identisch mit
`tst_splitpricejumpdetector` (Alphabet-Fall, 20:1-Split, Ex-Tag 18.07.2022).

Hiess bis zum 22.08.2026 `SplitAdjustmentAudit` und prüfte nur den
`prices_adjusted`-Zustand. Mit Punkt 4 der Split-Plausibilitätsprüfung kamen
zwei Verhältnis-Prüfungen dazu, weshalb der alte Name nicht mehr zutraf. Die
Signatur nimmt seither zusätzlich Käufe und Verkäufe; ohne sie entfällt die
Bestandsprüfung.

@note Kein `QCoreApplication` in `main()`, gleiche Bauweise wie
`tst_splitpricejumpdetector`.

Bereinigungs-Zustand (`Kind::AdjustmentFlag`, unveraendert seit Phase 4b):

| Test | Prüft |
| ---- | ----- |
| `test_check_noSplits_returnsEmpty` | Leere Split-Liste -> leeres Ergebnis |
| `test_check_storedNotAdjusted_detectedAdjusted_reportsDiscrepancy` | Gespeichert unbereinigt, aber kein Kurssprung erkannt -> Widerspruch |
| `test_check_storedAdjusted_detectedNotAdjusted_reportsDiscrepancy` | Gespeichert bereinigt, aber Kurssprung um den Faktor erkannt -> Widerspruch |
| `test_check_storedNotAdjusted_detectedNotAdjusted_noDiscrepancy` | Gespeicherter Zustand passt zur Historie -> kein Widerspruch |
| `test_check_storedAdjusted_detectedAdjusted_noDiscrepancy` | Gespeicherter Zustand passt zur Historie -> kein Widerspruch |
| `test_check_ambiguousResult_neverReportsAdjustmentFlag` | `Ambiguous`-Ergebnis wird nie zum Bereinigungs-Befund, unabhängig vom gespeicherten Zustand |
| `test_check_insufficientData_neverReportsDiscrepancy` | `InsufficientData`-Ergebnis zählt nie als Widerspruch, unabhängig vom gespeicherten Zustand |
| `test_check_multipleSplits_onlyContradictingOneReported` | Von zwei Splits landet nur der tatsächlich widersprechende im Ergebnis |
| `test_check_neighborSplit_boundsWindow_perSplit` | Nachbar-Splits begrenzen das Suchfenster je geprüftem Split — dieselbe Logik wie `PresenterShareSplitEdit::onCheckPriceJump()` |
| `test_check_resultOrder_matchesInputOrder` | Mehrere Widersprüche erscheinen in der Reihenfolge der Eingabeliste |

Verhältnis gegen den gemessenen Kurssprung (`Kind::RatioFromPrices`,
22.08.2026) — kostet nichts, weil `detect()` die Gegenprobe ohnehin
mitrechnet:

| Test | Prüft |
| ---- | ----- |
| `test_check_ratioMismatchFromPrices_reportsFinding` | 19:1 eingetragen, gemessen 19,98 -> ein Befund, Vorschlag 20 |
| `test_check_correctRatio_noRatioFinding` | Richtiges Verhältnis -> kein Befund |
| `test_check_flagAndRatio_reportedSeparately` | Beides zugleich -> zwei Befunde, sie sagen Verschiedenes |
| `test_check_flagDiscrepancy_hasAdjustmentFlagKind` | Aggregat-Initialisierung ohne `kind` ergibt weiterhin `AdjustmentFlag` |

Verhältnis gegen die Verkaufshistorie (`Kind::RatioFromHoldings`,
22.08.2026):

| Test | Prüft |
| ---- | ----- |
| `test_check_holdingsConflict_reportsFinding` | Feldfall in der Datenbank: 10 gekauft, 19:1, Verkauf über 200 |
| `test_check_holdingsConflict_withoutProposal_notReported` | Unzuordenbarer Widerspruch bleibt still |
| `test_check_noBuysOrSales_skipsHoldingsCheck` | Ohne Belege keine Bestandsprüfung — alle drei Kombinationen |
| `test_check_holdingsConflict_reportedOncePerShare` | Zwei ungedeckte Verkäufe -> ein Befund, die früheste Fundstelle |
| `test_check_twoSplitsBetween_holdingsConflictNotAttributable` | Zwei Splits dazwischen -> nicht zuzuordnen, kein Befund |

@note `test_check_holdingsConflict_withoutProposal_notReported` ist hier der
wichtigste Test. Anders als in den Dialogen erscheint dieser Befund als
modaler Dialog bei JEDEM Programmstart, den niemand abstellen kann, solange
er besteht. Eine unvollständig erfasste Kaufhistorie — etwa nach einem
Depotübertrag — erzeugt denselben rechnerischen Widerspruch, ohne dass es
etwas zu korrigieren gäbe.

@note `test_check_flagDiscrepancy_hasAdjustmentFlagKind` sichert, dass das
neue `kind`-Feld hinter `split` und `outcome` steht. Andernfalls hätten alle
bestehenden `Discrepancy{ split, outcome }`-Initialisierungen still eine
andere Bedeutung bekommen.

@note `test_check_ambiguousResult_neverReportsAdjustmentFlag` und
`test_check_insufficientData_neverReportsDiscrepancy` sind der eigentliche
Kern der Klasse: falscher Alarm bei unsicherer Datenlage wäre schädlicher
als ein übersehener echter Widerspruch, weil er das Vertrauen in die
Startmeldung untergräbt (dieselbe Vorsicht wie beim "Prüfen"-Knopf, siehe
`tst_splitpricejumpdetector` oben).

@note Der erste der beiden prüft seit dem 25.08.2026 die BEFUNDART statt die
Anzahl, und hiess bis dahin `..._neverReportsDiscrepancy`. Seine Fixture
(Sprung 100 auf 20 bei eingetragenen 20:1) lässt die Haken-Frage
unbeantwortet, misst aber ein sauberes 5:1 und liefert deshalb einen
`RatioFromPrices`-Befund — das Ergebnis ist nicht mehr leer. Die alte
Fassung schlug nach Punkt 4 fehl, ohne dass etwas kaputt war; sie fiel erst
auf, als der Testlauf wieder durchlief.

---

### Documents.xml, ausgelieferte Datei (tests/config/tst_documentsxml.cpp)

Executable: `tst_documentsxml`
Geprüft wird: der INHALT von `app/config/Documents.xml` — also die
ausgelieferten regulären Ausdrücke selbst, angewandt auf Auszüge echter
Dividendengutschriften (Phase 5 der Ex-Tag-Behandlung, 21.08.2026).

Abgrenzung zu `tst_documentsconfig`: dort geht es um den XML-PARSER
(Fehlerfälle, fehlende Attribute, mehrere Banken) mit synthetischen
Fixtures — hier um die Frage, ob die konfigurierten Ausdrücke auf einem
echten Beleg das Richtige treffen. Bis Phase 5 war die ausgelieferte
Konfiguration an keiner Stelle getestet: ein Tippfehler in einem Regex fiel
erst auf, wenn ein Benutzer ein Dokument einlas.

Die Belegtexte stammen aus anonymisierten Screenshots realer Abrechnungen
(Nessie, 21.08.2026) und sind so formatiert, wie `pdftotext -layout` sie
liefert — genau das verwendet `PdfTextExtractor`. Ausgeführt wird mit dem
echten `ParserLib::Parser` (im Textmodus synchron, kein Ereignisschleifen-
Umweg nötig), damit auch dessen Auswahlregel mitgeprüft ist: `FoundIndex`
wählt den Treffer, daraus die erste nicht-leere Fanggruppe. Den Pfad zur
echten Datei liefert die Compile-Definition `SPM_DOCUMENTS_XML`.

| Test | Prüft |
| ---- | ----- |
| `test_ing_eur_exDate` / `test_ing_usd_exDate` | Ex-Tag aus beiden ING-Belegen |
| `test_dkb_usd_exDate` / `test_dkb_eur_exDate` | Ex-Tag aus beiden DKB-Belegen |
| `test_exDate_isNotConfusedWithPayday` | Ex-Tag und Zahltag stehen direkt beieinander und dürfen nicht vertauscht werden |
| `test_dkb_paydayIsZahlbarkeitstag` | DKB-Zahltag kommt aus "Zahlbarkeitstag", nicht aus Bestandsstichtag oder Ex-Tag |
| `test_ing_usd_exchangeRate` / `test_dkb_usd_exchangeRate` | Devisenkurs beider Banken |
| `test_eurDocuments_haveNoExchangeRate` | Euro-Beleg liefert KEINEN Kurs — sonst würde der Fremdwährungs-Modus fälschlich anspringen |
| `test_exchangeRateDirection_matchesApplicationSemantics` | Kursrichtung: FC-Betrag GETEILT durch Kurs ergibt Euro, so wie `refreshDerivedValues()` rechnet |
| `test_ing_currency` / `test_dkb_currency` | Währungskürzel USD bzw. EUR |
| `test_ing_depotNumber` / `test_dkb_depotNumber` | Depotnummer aus dem Briefkopf |
| `test_ing_volumeAndRate` / `test_dkb_volumeAndRate` | Stückzahl und Dividendensatz (Regressionsschutz, nicht neu in Phase 5) |
| `test_ing_taxes` | Quellensteuer, Kapitalertragsteuer, Solidaritätszuschlag der ING |
| `test_ing_usd_endToEndAmountMatchesDocument` | Aus den geparsten Werten entsteht der auf dem Beleg ausgewiesene Auszahlungsbetrag (51,53 EUR) |
| `test_capture_dkb_extractWknIsTheNumberNotTheHeading` | DKB-WKN über `FoundIndex="1"`: geliefert wird die Kennnummer, nicht die Spaltenüberschrift `(WKN)` |
| `test_capture_ing_extractWkn` | WKN und ISIN der ING über den Weg der Dokumentenerfassung |
| `test_capture_extractWknMatchesParserResult_allDepots` | Beide Lesewege — `ParserLib::Parser` (Dialog) und `DocumentClassifier` (Drag&Drop) — holen aus derselben Regel denselben Wert, für jedes hinterlegte Depot |
| `test_capture_dkb_buyAndSaleUseTheSamePositionalRule` | Kauf und Verkauf der DKB teilen die positionsabhängige WKN-Regel — der Fehler betraf alle drei Belegarten |
| `test_dkb_sale_date` / `test_dkb_sale_time` | "Schlusstag/-Zeit" liefert Datum und Uhrzeit getrennt an ihre Felder |
| `test_dkb_sale_dateDoesNotDependOnNeighbouringColumn` | Die Regel hängt an ihrer eigenen Beschriftung, nicht am Wort "Auftraggeber" der Nachbarspalte |
| `test_dkb_sale_dateComesFromSchlusstagNotFromLetterhead` | Nicht das Briefkopfdatum, sondern der Schlusstag |
| `test_dkb_sale_oldRuleReturnedDateAndTimeTogether` | Hält fest, WORAN es im Feld lag: die alte Regel traf, lieferte aber beides in einem Stück |
| `test_dkb_sale_orderNumberKeepsItsDot` | "267621/08.00" — der Punkt gehört zur Nummer |
| `test_dkb_sale_volumeAndPrice` | Regressionsschutz für die übrigen Pflichtfelder dieses Belegtyps |
| `test_dkb_sale_wkn` / `test_capture_dkb_sale_extractWkn` | Auch der Verkaufsbeleg trägt die WKN in Klammern neben der ISIN — beide Lesewege finden sie, die Direkte Dokumentenerfassung kann den Beleg also zuordnen |

Depoterkennung gegen echte Belege (Bugfix 25.08.2026). Diese fuenf
Pruefungen sind das eigentliche Netz der Umstellung, und sie stehen hier und
nicht in `tst_documentclassifier`: nur dieses Ziel arbeitet gegen die
AUSGELIEFERTE `Documents.xml` und gegen nachgebaute echte Belegtexte. Ein
synthetisches Fixture beweist, dass die Regel stimmt — nicht, dass sie auf
Nessies Belegen greift.

| Test | Prüft |
| ---- | ----- |
| `test_bankDetection_everyDocumentMatchesItsOwnDepot` | Jeder hinterlegte Beleg landet bei SEINEM Depot; laeuft ueber alle Eintraege und meldet fehlende Belegtexte |
| `test_bankDetection_consorsDocumentIsNotAssignedToDkb` | Die Gegenprobe zum Feldfall, beim Namen genannt |
| `test_bankDetection_dkbRuleStillMatchesConsorsDocument` | Die DKB-Regel trifft auf dem Consors-Beleg sehr wohl — nur mit der falschen Nummer |
| `test_bankDetection_dkbSaleDocumentMatchesDkb` | Auch der Verkaufsbeleg mit eingerueckter Depotnummer im Briefkopf |
| `test_bankDetection_unknownDepotNumber_notMatched` | Ein Beleg aus einem nicht eingetragenen Depot gilt als nicht erkannt |

@note Mit `kDkbSale` liegt seit dem 22.08.2026 der erste VERKAUFSbeleg im
Fixture-Bestand; bis dahin prüfte dieses Ziel ausschliesslich
Dividendengutschriften. Dafür ist `parseDividend()` zu `parseDocument(depot,
type, text)` verallgemeinert — `parseDividend()` bleibt als Kurzform.

@note Die Helfer schlagen den Regelsatz seit dem 25.08.2026 ueber die
DEPOTNUMMER nach, nicht mehr ueber den Banknamen (Konstanten `kDepotDkb`,
`kDepotIng`, `kDepotConsors`). Der Name ist nicht eindeutig, sobald eine Bank
ein zweites Depot fuehrt — dieses Ziel haette dann heimlich den falschen
Regelsatz geprueft.

@note Das Fixture `kCortalEur` trug bis zum 25.08.2026 die Consors-
Depotnummer OHNE ihre fuehrende Null. Folgenlos, solange die Erkennung nur
die Beschriftung prueft; sobald sie die Nummer vergleicht, waere der Beleg
seinem eigenen Depot nicht mehr zugeordnet worden, und der Test haette einen
Fehler gemeldet, den es nicht gibt. Lehre: ein Fixture, das an der
entscheidenden Stelle von der Wirklichkeit abweicht, prueft nicht die
Wirklichkeit.

@note Seit dem 21.08.2026 wird `DocumentClassifier.cpp` mit übersetzt. Grund
ist der Bugfix "Zwei Lesewege, zwei Auswahlregeln" (siehe ARCHITECTURE.md):
die Direkte Dokumentenerfassung wertet dieselben Regeln über
`DocumentClassifier::extractWkn()` aus statt über den `Parser`, und diese
zweite Auswertung ignorierte `FoundIndex`. Ein DKB-Beleg, der im Dialog
einwandfrei gelesen wurde, meldete deshalb per Drag&Drop "Keine passende
Aktie im Portfolio gefunden". Der Gleichlauf beider Wege gehört genau hierher
geprüft — an der Stelle, wo die ausgelieferte Konfiguration auf echte
Belegtexte trifft.

@note Die STEUER-Felder der DKB werden bewusst NICHT geprüft. Ihre Regeln
arbeiten positionsbasiert (`FoundIndex` 2/4/5 auf `([0-9., ]{1,})-`), und wie
viele solcher Treffer vor den Steuerzeilen liegen, hängt auch vom Briefkopf
ab — der ist auf den Screenshots geschwärzt. Ein Fixture ohne diesen Bereich
verschiebt die Indizes und würde ein Scheitern melden, das nichts über echte
Belege aussagt. Genau deshalb suchen alle in Phase 5 ergänzten Regeln über
die BESCHRIFTUNG statt über die Position.

Belegart-Kennungen gegen sich selbst (ergaenzt 12.09.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_documentType_everyIdentifierClassifiesAsItsOwnType` | Abgeleitete Textprobe je Kennung | Keine früher geprüfte Kennung verschluckt eine spätere |
| `test_documentType_realDocumentsAreClassifiedCorrectly` | Die hinterlegten Belegtexte | Jeder Beleg wird seiner eigenen Belegart zugeordnet |

`detectDocumentType()` prüft die vier Kennungen eines Depots in fester
Reihenfolge, und die erste Übereinstimmung gewinnt; die Ausweichregel des
Dialogs greift nur, wenn überhaupt keine trifft. Eine zu breit gefasste
Kennung schlägt damit jede spätere. Der erste Test baut aus jedem Muster eine
wörtliche Textprobe — `(Verkauf)` wird zu `Verkauf`,
`(ORDERABRECHNUNG\s+KAUF)` zu `ORDERABRECHNUNG KAUF` — und verlangt, dass die
Einstufung genau die eigene Belegart liefert. Kein echter Beleg nötig.

@note Was der Test wirklich schützt, ist ein einzelnes Attribut. ING führt
`(Kauf)` vor `(Verkauf)`; dass ein Verkaufsbeleg trotzdem als Verkauf
durchgeht, liegt allein an `RegexOptions="None"` und daran, dass "Verkauf" ein
kleines k trägt. Steht dort eines Tages `IgnoreCase`, wird jeder
ING-Verkaufsbeleg zum Kauf — und am Muster selbst sieht man das nicht. Genau
dieser Rückbau lässt den Test fehlschlagen.

@note Nicht pruefbare Kennungen werden uebersprungen und per `qInfo()`
benannt, nicht geraten. Betrifft heute Consors' leere `SaleIdentifier`-Regel
und würde jedes Muster betreffen, das sich nicht verlustfrei in Text
zurückübersetzen lässt. Eine Selbstprobe stellt vorher sicher, dass die
abgeleitete Textprobe ihre eigene Kennung überhaupt trifft — schlägt sie fehl,
ist die Ableitung schuld und nicht die Konfiguration.

Feldnamen gegen die Formularlisten (ergänzt 28.08.2026):
| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_fieldNames_everyBuyTagIsReadByAForm` | Jeder Tag im Kaufblock wird gelesen | `buyKnown()` ∪ `shareAddKnown()` ∪ Ausnahmen |
| `test_fieldNames_everySaleTagIsReadByAForm` | Jeder Tag im Verkaufsblock wird gelesen | `saleKnown()` ∪ Ausnahmen |
| `test_fieldNames_everyDividendTagIsReadByAForm` | Jeder Tag im Dividendenblock wird gelesen | `dividendKnown()` ∪ Ausnahmen |
| `test_fieldNames_everyBrokerageTagIsReadBySomeForm` | Kostenbelege — bewusst schwächer | `buyKnown()` ∪ `saleKnown()` ∪ Ausnahmen |
| `test_fieldNames_everyKnownNameExistsInDocumentsXml` | Gegenrichtung, je Formular | Jeder Name kommt in mindestens einem passenden Block vor |
| `test_fieldNames_requiredIsSubsetOfKnown` | Alle vier Listenpaare auf einmal | Pflichtnamen stehen in der known-Liste |

Die Gegenrichtung zu den Prüfungen in den vier Form-Zielen. Dort lautet die
Frage: kennt die Maske jeden Feldschlüssel, den ihre Tabelle nennt? Hier:
kennt ein Formular jeden Tag, den die ausgelieferte Datei führt — und
umgekehrt.

@note `test_fieldNames_everyKnownNameExistsInDocumentsXml` ist der wertvollere
der beiden. Er hat den `CapitalGainTax`-Fehler gefunden, bevor er als Test
geschrieben war: `PresenterSaleEdit` suchte `CapitalGainsTax` MIT s, die Datei
schreibt ihn an allen 15 Stellen OHNE. Die Prüfungen der vier Form-Ziele
können so etwas strukturell nicht sehen — sie vergleichen die Tabellen mit der
Maske, nie mit der Konfigurationsdatei. Beide Richtungen dieses Tests
schlagen fehl, wenn man den Fehler zurückbaut.

@note Die Ausnahmeliste `readByOtherMeans()` ist der eigentliche Ertrag, nicht
ein Zugeständnis. `Wkn` und `Isin` zieht `DocumentClassifier` für die Direkte
Dokumentenerfassung direkt aus der `regexList`, ohne ParserLib und ohne
Formular — deshalb stehen sie in jeder Belegart, auch wo das zugehörige
Formular keine Stammdaten kennt. `RecordDate` liest `PresenterDividendEdit`
direkt aus dem Ergebnis und hängt es über `setFieldHint()` als Erklärung an
das Ex-Tag-Feld. Dass diese drei benannt und begründet dastehen, macht die
"wird-anders-gelesen"-Pfade sichtbar; ein neuer Tag, den niemand liest, fällt
dadurch auf, statt still in der Datei zu liegen.

@note Das Testziel linkt dafür `../../app/config/DocumentFieldNames.cpp` — eine
Übersetzungseinheit, die an nichts ausser `QStringList` hängt. Lägen die
Listen weiterhin an den Presentern, zöge dieselbe Prüfung `IView`, `IModel`,
die Models, `ShareSplitAdjuster`, `SaleFifoAllocator`, `PdfTextExtractor` und
`Parser` nach sich. Das war der Grund für die Auslagerung.

---

### DocumentFieldValue (tests/utils/tst_documentfieldvalue.cpp)

Executable: `tst_documentfieldvalue`
Einheit unter Test: `app/utils/DocumentFieldValue.h` — die Umwandlung der
ROHWERTE aus `Documents.xml` in Widget-taugliche Werte (22.08.2026, siehe
ARCHITECTURE.md, "Rohwerte aus Belegen: eine Regel je Zieltyp").

Header-only wie `ShareUpdateRules.h`: reine Funktionen, kein Zustand, kein
Qt-Objekt. Im CMake-Ziel steht deshalb keine `.cpp` und nur `Qt6::Test`, und
der Testlauf kommt mit `QTEST_APPLESS_MAIN` ohne `QApplication` aus.

Anlass sind zwei Feldfälle desselben Tages:

- Die Ordernummer "670835/66.00" wurde zu "670835/66,00" — die Views
  behandelten jedes einzeilige Feld als Zahlenfeld.
- Der DKB-Verkaufsbeleg beschriftet Datum und Uhrzeit gemeinsam; der ganze
  Fang landete in `QDate::fromString(…, "d.M.yyyy")`, schlug fehl, und im
  Formular blieb still das HEUTIGE Datum stehen.

| Test | Prüft |
| ---- | ----- |
| `test_toDate_plainGermanDate` / `test_toDate_singleDigitDayAndMonth` / `test_toDate_isoFormat` | Die drei gängigen Schreibweisen |
| `test_toDate_combinedDateAndTime` / `test_toDate_surroundedByText` | Datum wird aus einem Fang geholt, in dem noch mehr steht |
| `test_toDate_twoDigitYear_isRejected` | "27.02.20" wird NICHT geraten — ein falsches Jahrhundert verschöbe die ganze FIFO-Zuordnung |
| `test_toDate_impossibleDate_isRejected` / `test_toDate_noDateAtAll_isInvalid` | Ungültiges `QDate` statt Notlösung |
| `test_toTime_plain` / `test_toTime_withoutSeconds` / `test_toTime_combinedDateAndTime` | Gegenstück für die Uhrzeit; Sekunden optional |
| `test_forTextField_keepsDotInOrderNumber` | Der gemeldete Fall: "670835/66.00" bleibt, wie die Bank es druckt |
| `test_forTextField_keepsDotsInUrl` | Dieselbe Falle bei den URL-Feldern von "Aktie hinzufügen" |
| `test_forTextField_collapsesWhitespaceFromPdftotext` | Zeilenumbrüche und Mehrfach-Leerzeichen kommen weg |
| `test_forNumericField_dotBecomesComma` | Bei ZAHLENfeldern ist der Punkt sehr wohl der Dezimaltrenner |
| `test_forNumericField_germanValueUnchanged` | Deutsche Schreibweise bleibt unangetastet |
| `test_forNumericField_thousandsSeparatorIsRemoved` | "1.234,56" → "1234,56"; vorher wurde daraus 0,00 |

---

### SplitRatioChecker (tests/utils/tst_splitratiochecker.cpp)

Executable: `tst_splitratiochecker`
Klasse unter Test: `SplitRatioChecker` — zustandsloser, DB-freier Rechenkern
hinter Punkt 1 der Split-Plausibilitätsprüfung (22.08.2026, siehe
ARCHITECTURE.md, "Plausibilitätsprüfung des Split-Verhältnisses"). Deutet
eine bereits von `SaleFifoAllocator::isSaleVolumeCovered()` festgestellte
Mengen-Unterdeckung als möglichen Fehler im Split-Verhältnis und rechnet
zurück, welches Verhältnis die Rechnung aufgehen liesse.

Wie `tst_sharesplitadjuster` zustandslos und datenbankfrei — `BuyObject.cpp`
wird nur wegen dessen Konstruktor gebraucht, weder `Qt6::Sql` noch die
Database-Bibliothek.

Bezugsfall aller Tests ist der Feldfall Alphabet: 10 Stück gekauft, Split am
18.07.2022 aus der Bank-Schreibweise "1:19" fälschlich als 19:1 erfasst,
Verkaufsbeleg über 200 Stück. Richtig wäre 20:1 gewesen.

Zwei Gruppen tragen die Klasse:

- **Welche Splits überhaupt zählen.** Nur Splits echt NACH dem ältesten
  offenen Kauf und bis einschliesslich zum Stichtag. Ein Split davor wirkt
  auf keinen der verfügbaren Käufe, ein Split danach skaliert beide Seiten
  des Vergleichs gleich und kürzt sich heraus.
- **Wann ein Verhältnis vorgeschlagen werden darf.** Bewusst eng: genau ein
  Split dazwischen, alte Seite 1, kein Reverse-Split, und das
  zurückgerechnete Verhaeltnis exakt eins groesser als das eingetragene.

| Test | Prüft |
| ---- | ----- |
| `test_diagnose_noSplits_noSuspicion` | Ohne Split ist die Unterdeckung schlicht eine zu hohe Menge |
| `test_diagnose_noOpenBuys_noSuspicion` | Vollständig verkaufter Kauf → kein Bezugspunkt |
| `test_diagnose_splitBeforeAllBuys_noSuspicion` | Split vor dem Kauf kann nichts erklären |
| `test_diagnose_splitOnBuyDay_noSuspicion` | Split AM Kauftag wirkt auf diesen Kauf nicht mehr |
| `test_diagnose_splitAfterReferenceDate_noSuspicion` | Split nach dem Verkauf kürzt sich im Vergleich heraus |
| `test_diagnose_invalidReferenceDate_noSuspicion` | Ungültiger Stichtag → keine Rechnung |
| `test_diagnose_fieldCase_proposesRatioTwentyToOne` | Feldfall: 19:1 eingetragen → Vorschlag 20:1 |
| `test_diagnose_fieldCase_proposedVolumeMatchesRequested` | Die genannte Stückzahl trifft die angeforderte exakt |
| `test_diagnose_correctRatio_stillSuspicionButNoProposal` | Richtiges 20:1, echter Mengenfehler → Nennung ohne Zahl |
| `test_diagnose_typoInVolume_doesNotProposeAbsurdRatio` | 2.000 statt 200 → Rückrechnung 190:1 wird NICHT vorgeschlagen |
| `test_diagnose_partiallySoldBuy_usesRemainingVolume` | Gerechnet wird mit dem Restbestand, nicht mit `volume()` |
| `test_diagnose_buyAfterSplit_countedWithoutFactor` | Kauf nach dem Split trägt den Faktor nicht |
| `test_diagnose_twoSplitsBetween_namesThemWithoutProposal` | Bei mehreren Splits ist nicht zuzuordnen, welcher gemeint ist |
| `test_diagnose_splitsBetween_sortedByDateAscending` | Sortierung ist Zusage — der Text nennt den jüngsten Split |
| `test_diagnose_reverseSplit_namesItWithoutProposal` | Reverse-Split 1:10 → alte Seite ist nicht 1 |
| `test_diagnose_ratioOldNotOne_namesItWithoutProposal` | Verhältnis 19:2 → Bank-Notation greift nicht |
| `test_diagnose_reverseSplitAsFraction_namesItWithoutProposal` | Reverse als 0,1:1 → neue Seite kleiner 1 |
| `test_diagnose_soldOutBuyBeforeSplit_isNotTheReference` | Nur der älteste OFFENE Kauf zählt als Bezugspunkt |

Seit 22.08.2026 kommt `checkAgainstHistory()` dazu (Punkt 2 — Prüfung beim
Speichern und Löschen eines Splits). Sie sucht die Unterdeckung selbst, statt
sie gereicht zu bekommen: je Depot ein Bestandsverlauf, und an der ersten
Fundstelle derselbe `diagnose()`-Aufruf wie oben. Ein zweiter Rechenweg
entsteht dadurch nicht.

| Test | Prüft |
| ---- | ----- |
| `test_checkAgainstHistory_fieldCase_findsConflictAndProposesRatio` | Feldfall: Fundstelle, beide Mengen, Vorschlag 20:1 |
| `test_checkAgainstHistory_correctRatio_noConflict` | Richtiges 20:1 geht auf |
| `test_checkAgainstHistory_usesFullBuyVolume_notRemainder` | Kauf zählt mit `volume()`, nicht mit dem Restbestand |
| `test_checkAgainstHistory_saleBeforeExDate_ignored` | Verkauf vor dem Ex-Tag bleibt aussen vor |
| `test_checkAgainstHistory_buyAndSaleOnSameDay_isCovered` | Kauf AM Verkaufstag zählt noch mit |
| `test_checkAgainstHistory_secondSaleTipsItOver` | Gemeldet wird die Stelle, an der es kippt |
| `test_checkAgainstHistory_otherDepotSale_isNotOffsetByForeignBuy` | Fremdes Depot deckt nicht |
| `test_checkAgainstHistory_depotNumbersAreTrimmed` | Depotnummern getrimmt verglichen |
| `test_checkAgainstHistory_earliestConflictWinsAcrossDepots` | Früheste Fundstelle über alle Depots |
| `test_checkAgainstHistory_sameDate_firstDepotAlphabetically` | Bei gleichem Datum entscheidet die Depotnummer |
| `test_checkAgainstHistory_removedSplit_reportsConflictWithoutProposal` | Löschfall: Widerspruch ja, Vorschlag nein |
| `test_checkAgainstHistory_unattributableShortfall_hasNoProposal` | Unvollständige Kaufhistorie wird nicht gedeutet |
| `test_checkAgainstHistory_noSales_noConflict` | Der normale Ablauf meldet nichts |
| `test_checkAgainstHistory_invalidFromDate_noConflict` | Ungültiger Ex-Tag: keine Rechnung |

@note `test_checkAgainstHistory_usesFullBuyVolume_notRemainder` haelt den
Fallstrick fest, an dem diese Methode als einzige haette scheitern koennen:
`volume_sold` traegt die Verkaeufe bereits. Wuerde der Verlauf mit dem
Restbestand rechnen, waeren sie doppelt abgezogen und JEDE korrekte Historie
meldete einen Widerspruch.

@note `test_..._sameDate_firstDepotAlphabetically` sichert die
Reproduzierbarkeit: ohne feste Reihenfolge haenge die gemeldete Fundstelle an
der Reihenfolge der Datenbankzeilen, und derselbe Datenstand ergaebe mal die
eine, mal die andere Meldung.

@note `test_diagnose_typoInVolume_doesNotProposeAbsurdRatio` ist der
wichtigste Test der Datei. Dieselbe Rückrechnung liefert auch bei einem
reinen Tippfehler ein formal sauberes Verhältnis (190:1), das den Benutzer
auf eine völlig falsche Fährte führte — lieber kein Vorschlag als ein
irreführender. Siehe ARCHITECTURE.md, "Warum die Vorschlagsregel bewusst eng
ist".

Die Anbindung an das Verkaufsformular prüfen vier Tests in
`tst_salesform.cpp`, Abschnitt "Split-Diagnose in der Unterdeckungs-Meldung":
Vorschlag im Feldfall inklusive Bank-Schreibweise, Erhalt der bisherigen
Mengenzeile, kein Split-Hinweis ohne Split, und Nennung ohne Zahl beim
Tippfehler.

Die Anbindung an den Split-Dialog prüfen elf Tests in
`tst_sharesplitsform.cpp`, Abschnitte "Historienprüfung beim Speichern" und
"... beim Löschen": stiller Durchlauf ohne Verkäufe und bei stimmiger
Historie, Rückfrage mit Verhältnis-Vorschlag im Feldfall, Speichern nach
Bestätigung, Abbruch bei Ablehnung (ohne Fehlermeldung — ein Abbruch ist kein
Fehler), Depot und beide Mengen im Text, Rückfrage ohne Zahl bei
unzuordenbarem Widerspruch, getrennte Depots, Ausklammerung des eigenen alten
Stands beim Bearbeiten sowie die drei Löschfälle.

Nicht dazu gehören die sechs Tests des Abschnitts "Ex-Tag in der Zukunft" in
derselben Datei: sie prüfen Punkt 5 und damit das DATUM, nicht das
Verhältnis. Beide Rückfragen sitzen zwar in `onSave()`, beantworten aber
verschiedene Fragen — die Zukunfts-Rückfrage läuft zuerst, weil bei einem
Ex-Tag nach heute ohnehin keine Verkäufe dahinter liegen können und so nie
zwei Dialoge hintereinander erscheinen.

@note `test_presenter_onSave_editedSplit_comparesAgainstNewRatioOnly` sichert
die Ausklammerung von `m_currentGuid`: ohne sie träte beim Bearbeiten der alte
Stand desselben Splits gegen seine eigene neue Fassung an, und ein
korrigiertes Verhältnis meldete weiterhin einen Widerspruch — also genau dann,
wenn der Benutzer den Fehler gerade behebt.

---

### DividendVolumeChecker (tests/utils/tst_dividendvolumechecker.cpp)

Executable: `tst_dividendvolumechecker`
Klasse unter Test: `DividendVolumeChecker` — zustandsloser, DB-freier
Rechenkern hinter Phase 3 der Ex-Tag-Behandlung bei Dividenden (21.08.2026,
siehe ARCHITECTURE.md, "Plausibilitätsprüfung der Dividenden-Stückzahl").
Vergleicht die im Dividenden-Dialog eingetragene Stückzahl mit dem Bestand
des gewählten Depots am Ex-Tag.

Wie `tst_sharesplitadjuster` zustandslos und datenbankfrei — `BuyObject.cpp`
und `SaleObject.cpp` werden nur wegen deren Konstruktoren gebraucht, weder
`Qt6::Sql` noch die Database-Bibliothek.

Zwei Regeln tragen die Klasse und stehen deshalb im Mittelpunkt der Tests:

- **Stichtag `< exDate`, nicht `<= exDate`.** Der Ex-Tag ist der erste
  Handelstag ohne Dividendenanspruch: ein Kauf AM Ex-Tag zählt nicht mehr,
  ein Verkauf AM Ex-Tag zählt noch mit.
- **Skalenumrechnung.** Käufe/Verkäufe liegen in der Beleg-Skala ihres
  eigenen Datums vor; bei einem Split dazwischen wäre ein direktes
  Aufsummieren genau um den Split-Faktor falsch (derselbe Fallstrick wie in
  `SaleFifoAllocator`).

| Test | Prüft |
| ---- | ----- |
| `test_holdings_singleBuyBeforeExDate_counts` | Ein Kauf vor dem Ex-Tag zählt voll mit |
| `test_holdings_buyAfterExDate_ignored` | Ein Kauf nach dem Ex-Tag bleibt unberücksichtigt |
| `test_holdings_buyOnExDate_ignored` | Kauf AM Ex-Tag zählt nicht — Stichtagsregel |
| `test_holdings_saleBeforeExDate_subtracted` | Verkauf vor dem Ex-Tag mindert den Bestand |
| `test_holdings_saleOnExDate_notSubtracted` | Verkauf AM Ex-Tag mindert NICHT — Dividende steht dem Verkäufer noch zu |
| `test_holdings_otherDepotBuy_ignored` | Käufe fremder Depots zählen nicht mit |
| `test_holdings_otherDepotSale_ignored` | Verkäufe fremder Depots mindern nicht |
| `test_holdings_depotComparisonIsTrimmed` | Depotnummern werden getrimmt verglichen |
| `test_holdings_splitBetweenBuyAndExDate_scalesToExDate` | Kauf 100 + Split 2:1 → 200 am Ex-Tag |
| `test_holdings_splitAfterExDate_doesNotAffectResult` | Ein Split NACH dem Ex-Tag ändert die damalige Stückzahl nicht |
| `test_holdings_reverseSplitBetweenBuyAndExDate` | Reverse-Split 1:10 → aus 1000 werden 100 |
| `test_holdings_buyBeforeAndAfterSplit_mixedScales` | Zwei Käufe in verschiedenen Skalen → 250 statt naiver 150 |
| `test_holdings_saleBeforeSplit_scaledToo` | Auch Verkäufe werden skaliert (100→200, −20→−40 = 160) |
| `test_holdings_counters_reportConsideredRows` | Die Zähler nennen nur die tatsächlich eingegangenen Zeilen |
| `test_holdings_invalidExDate_returnsZero` | Ungültiger Ex-Tag → 0, keine Rechnung |
| `test_check_noExDate_notCheckable` | Ohne Ex-Tag ist die Prüfung nicht möglich |
| `test_check_noDepotNumber_notCheckable` | Ohne Depotnummer ist die Prüfung nicht möglich |
| `test_check_noBuysAtAll_notCheckable` | Aktie ohne Kaufhistorie → Prüfung wird übersprungen statt zu blockieren |
| `test_check_matchingVolume_matches` | Passende Stückzahl → Treffer, Abweichung 0 |
| `test_check_tooManyShares_doesNotMatch` | Zu viel eingetragen → Abweichung positiv |
| `test_check_tooFewShares_doesNotMatch` | Zu wenig eingetragen → Abweichung negativ |
| `test_check_wrongDepotSelected_doesNotMatch` | Käufe im anderen Depot → Bestand 0, Abweichung gemeldet |
| `test_check_withinTolerance_matches` | 33,33333 gegen 33,333333… → innerhalb `kVolumeTolerance` (seit v1.41.2 1e-5; bis dahin 33,3333 gegen 1e-4) |
| `test_check_justOutsideTolerance_doesNotMatch` | Knapp ausserhalb der Toleranz → Abweichung |
| `test_check_splitBetweenBuyAndExDate_matchesSplitAdjustedVolume` | Praxisfall: Abrechnung nennt 200, Kauf war 100 vor 2:1-Split → Treffer |
| `test_check_fullySoldBeforeExDate_expectsZero` | Vor dem Ex-Tag komplett verkauft → Bestand 0 |
| `test_check_otherDepotNumbers_distinctSortedTrimmedWithoutSelected` | Diagnose (18.09.2026): andere Depots getrimmt, ohne Dubletten, sortiert, ohne das gewählte |
| `test_check_otherDepotNumbers_legacyFormatAndEmptyAreListed` | Altformat "Nummer - Bank" und leere Depotnummer erscheinen in der Liste — Nessies Bugreport-Fall |
| `test_check_buysOnOrAfterExDate_countsOnlySelectedDepot` | Käufe am und nach dem Ex-Tag werden nur im gewählten Depot gezählt; das Prüfergebnis bleibt unverändert |
| `test_check_notCheckable_diagnosisStaysEmpty` | Nicht prüfbar (keine Depotnummer) → Diagnosefelder bleiben leer |
| `test_check_buyOnExDateExplainsDifference_matches` | Zweite Stufe (23.12.2026), Nessies Fall: 0,84566 Stk. am Ex-Tag erklären die Differenz → Treffer mit `matchesWithExDateBuys`, Bestand nach Stichtagsregel unverändert |
| `test_check_buyOnExDateDoesNotExplainDifference_mismatch` | Kauf am Ex-Tag erklärt die Differenz nicht → Abweichung, `exDateBuys` gefüllt |
| `test_check_strictMatch_doesNotUseExDateBuys` | Passt es schon ohne Ex-Tag-Käufe, bleibt `matchesWithExDateBuys` false |
| `test_check_multipleBuysOnExDate_summed` | Mehrere Käufe am Ex-Tag werden summiert |
| `test_check_buyOnExDateInOtherDepot_notUsed` | Kauf am Ex-Tag in einem anderen Depot zählt nicht |
| `test_check_buyAfterExDate_notUsedBySecondStage` | Nur Käufe GENAU am Ex-Tag, nicht danach |

@note `test_check_noBuysAtAll_notCheckable` ist die bewusste Notbremse der
Blockade: eine Aktie, deren Kaufhistorie nicht erfasst ist, bliebe sonst
dauerhaft unspeicherbar. Siehe die zugehörige Anmerkung in ARCHITECTURE.md,
"Phase 3 — Umsetzungsdetails".

---

### SaleFifoAllocator (tests/utils/tst_salefifoallocator.cpp)

Executable: `tst_salefifoallocator`
Klasse unter Test: `SaleFifoAllocator` — die gemeinsame, split-bewusste
FIFO-Verkaufszuteilung, Phase 2c der Aktiensplit-Behandlung (07.08.2026,
siehe ARCHITECTURE.md "Offene Punkte"). Ersetzt die vormals dreifach
duplizierte FIFO-Schleife in `PresenterSaleEdit`/`ViewSaleEdit`.

Wie `tst_sharesplitadjuster` zustandslos und datenbankfrei — `BuyObject.cpp`
wird nur wegen dessen Konstruktor gebraucht. Die split-übergreifenden
Fixture-Werte sind gegen eine unabhängige Python-Simulation der
Zuteilungslogik gegengerechnet.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_allocate_singleBuy_fullyCovers` | Ein Kauf deckt die Verkaufsmenge vollständig | 1 Zeile, Volumen = Verkaufsmenge |
| `test_allocate_multipleBuys_fifoOrder` | Zwei Käufe, älterer zuerst voll, Rest vom jüngeren | 2 Zeilen, `10,0` dann `5,0` |
| `test_allocate_insufficientVolume_stopsWhenExhausted` | Weniger verfügbar als nachgefragt | 1 Zeile, Rest bleibt offen (unverändertes Altverhalten) |
| `test_allocate_fullyConsumedBuy_isSkipped` | Ein Kauf mit `volumeSold == volume` | Wird übersprungen, nur der offene Kauf erscheint |
| `test_allocate_zeroSaleVolume_returnsEmpty` | Verkaufsmenge 0 | Leeres Ergebnis |
| `test_allocate_emptyAvailableBuys_returnsEmpty` | Keine verfügbaren Käufe | Leeres Ergebnis |
| `test_allocate_splitBetweenBuyAndSale_scalesToBuysBelegSkala` | Kauf vor, Verkauf nach einem 20:1-Split | Zugeteiltes Volumen in der Beleg-Skala des Kaufs (2,0 statt 40,0) |
| `test_allocate_splitBetweenBuyAndSale_valueInvariant` | Derselbe Fall | Euro-Wert (Volumen × Kaufkurs) bleibt exakt 2.000,00 € |
| `test_allocate_reverseSplitBetweenBuyAndSale` | Reverse-Split 1:10 zwischen Kauf und Verkauf | Zugeteiltes Volumen 90,0 (Beleg-Skala) |
| `test_allocate_multipleBuysAcrossSplitBoundary` | Ein Kauf vor, einer nach demselben Split | Beide Zeilen korrekt in ihrer jeweils eigenen Beleg-Skala |
| `test_allocate_noSplits_matchesLegacyBehavior` | Ohne Splits | Bitgenau wie die ursprüngliche, unskalierte FIFO-Schleife |

---

### IsinValidator (tests/utils/tst_isinvalidator.cpp)

Executable: `tst_isinvalidator`
Klasse unter Test: `IsinValidator`

Neu 16.12.2026 (v1.36.1), siehe ARCHITECTURE.md, "Ticker-Liste je ISIN
(EODHD)". Header-only, nur `Qt6::Test`. Die Prüfziffern der Testdaten wurden
vorab unabhaengig nachgerechnet.

| Test | Prüft |
| ---- | ----- |
| `test_isValid_realIsins` (datengetrieben, 8 Zeilen) | Echte ISINs (Aktien, ETF, Fonds, mit Buchstaben im Nutzteil) sind gültig, kein Fehlertext |
| `test_computeCheckDigit_matchesLastDigit` | Berechnete Prüfziffer gleich der letzten Stelle |
| `test_wrongCheckDigit_isInvalid` | Format in Ordnung, Prüfziffer falsch; Fehlertext nennt die erwartete Ziffer |
| `test_swappedDigits_isInvalid` | Zwei vertauschte Ziffern werden erkannt |
| `test_normalized_trimsAndUppercases` | Leerzeichen und Kleinbuchstaben werden bereinigt |
| `test_invalidFormat` (datengetrieben, 8 Zeilen) | Leer, zu kurz, zu lang, Ziffer im Länderteil, Buchstabe als Prüfziffer, Leer- und Sonderzeichen; Prüfziffer -1 |
| `test_errorText_emptyAsksForInput` | Leere Eingabe: "Bitte eine ISIN eingeben." |

### CurrencyConverter (tests/utils/tst_currencyconverter.cpp)

Executable: `tst_currencyconverter`
Klasse unter Test: `CurrencyConverter`

Neu 29.12.2026 (v1.41.3), siehe ARCHITECTURE.md, "Tageswerte in
Fremdwährung". Header-only, nur `Qt6::Test` und `DailyValuesObject.cpp`.
Testdaten sind echte EURUSD-Schlusskurse aus Nessies Testabruf vom
18.12.2026 (Wochenende 12./13.12. mit duennen Kursen, letzter Kurs 17.12.).

| Test | Prüft |
| ---- | ----- |
| `test_isEuro` | EUR und leer gelten als EUR, auch mit Leerzeichen und klein geschrieben |
| `test_unitOf` (datengetrieben, 10 Zeilen) | ISO-Codes mit Faktor 1; GBX, GBp, ZAc/ZAC, ILA mit Basiswährung und Faktor 0,01; GBP bleibt das Pfund |
| `test_unitOf_unknown` (datengetrieben, 5 Zeilen) | Leer, falsche Länge, Ziffer, Sonderzeichen: unbekannt |
| `test_rateFor_sameDay` | Kurs desselben Tages |
| `test_rateFor_today_takesYesterday` | Heute ohne Kurs: Kurs von gestern |
| `test_rateFor_exactlyFiveDaysBack` | Fünf Tage zurück: noch im Fenster |
| `test_rateFor_sixDaysBack_notFound` | Sechs Tage zurück: kein Kurs |
| `test_rateFor_ignoresNonPositiveRate` | Kurs 0 zählt nicht, der Vortag gilt |
| `test_rateFor_invalidDay` | Ungültiges Datum: kein Kurs |
| `test_rateRangeStart` | Fünf Tage vor dem ersten Tageswert |
| `test_toEuro` | USD und GBX (über Pfund) richtig umgerechnet; Kurs 0 ergibt 0 |
| `test_convert_usd_allFieldsButVolume` | Eröffnung, Schluss, Hoch, Tief umgerechnet, Volumen unverändert, Währung und Kursdatum gesetzt |
| `test_convert_todayWithYesterdaysRate_isProvisional` | Mit dem Vortageskurs umgerechnet und als vorläufig erkennbar |
| `test_convert_gbx_keepsDeliveredCode` | Pence über Pfund umgerechnet; die Zeile trägt GBX, nicht GBP |
| `test_convert_euro_passesThroughUnchanged` | EUR und leer: Werte unverändert, alte Umrechnungsangabe gelöscht |
| `test_convert_unknownCurrency_errorNoValues` | Unbekannter Code: Fehler mit Code im Text, keine Werte |
| `test_convert_missingRate_allOrNothing` | Ein Tag ohne Kurs: gar keine Werte, der Tag in der Liste und im Text |
| `test_convert_emptyList_ok` | Leere Liste ist kein Fehler |
| `test_recomputed_matchesDirectConversion` | Nachgerechnete vorläufige Zeile gleich der direkten Umrechnung mit dem genauen Kurs; Kursdatum = Tag |
| `test_recomputed_invalidRates_unchanged` | Kurs 0: Zeile unverändert |
| `test_missingRatesText_listsAtMostFiveDays` | Text nennt die Anzahl und höchstens fünf Tage, danach "…" |

### Tageswerte in Fremdwährung, Schritt 2 (verschiedene Testziele)

Neu 29.12.2026 (v1.42.0), siehe ARCHITECTURE.md, "Tageswerte in
Fremdwährung", Abschnitt "Abruf und Umrechnung". Die Abruf-Tests laufen über
`FakeNetworkAccessManager` mit echten EURUSD-Kursen aus Nessies Testabruf
vom 18.12.2026; der Kurs des 08.12. fehlt bewusst, damit der Rückblick
greift.

| Testziel | Test | Prüft |
| ---- | ---- | ----- |
| tst_mainwindow | `test_onRefreshShare_eodhdUsd_fetchesFxRatesAndStoresEuro_viaFakeNetwork` | Devisenabruf ab fünf Tage vor dem ersten Tageswert, Kurse ungerundet gespeichert (1,08576), Werte in EUR, 08.12. vorläufig mit dem Kurs vom 05.12., Meldungen im Status-Log |
| tst_mainwindow | `test_onRefreshShare_eodhdUsd_secondRun_recomputesProvisionalValue_viaFakeNetwork` | Zweiter Lauf: Kurse ab dem letzten gespeicherten Tag, vorläufiger Wert mit dem genauen Kurs nachgerechnet |
| tst_mainwindow | `test_onRefreshAll_eodhdUsd_fxRatesFetchedOncePerRun_viaFakeNetwork` | Zwei USD-Papiere: nur ein Devisenabruf, auch wenn der Anbieter vor dem 02.12. keinen Kurs hat |
| tst_mainwindow | `test_onRefreshAll_eodhdUsd_noFxRate_savesNothingAndAbortsQueue_viaFakeNetwork` | Kein Kurs: nichts gespeichert, Fehlermeldung, Lauf bricht ab |
| tst_mainwindow | `test_onRefreshShare_euroShare_fetchesNoFxRates_viaFakeNetwork` | Gegenprobe EUR: kein Devisenabruf, keine Umrechnungsangabe |
| tst_mainwindow | `test_refetchDailyValues_fullHistory_convertsDeliveredDays_reportsOlder_viaFakeNetwork` | Neuabruf ab dem frühesten Datum, gelieferte Tage umgerechnet überschrieben, älterer Tag bleibt und wird gemeldet |
| tst_mainwindow | `test_startup_takesDailyValuesCurrencyFromTickerList` | Beim Öffnen: USD aus der Liste übernommen, EUR bleibt leer, unbekannt nur gemeldet, Ticker unverändert |
| tst_apisettingsform | `test_grid_choose_usdTicker_setsDailyValuesCurrency` | Umstellen im Reiter EODHD setzt die Währung (USD) und wieder zurück (EUR = leer) |
| tst_shareeditform | `test_presenterShareEdit_onSave_eodhdTicker_takesCurrencyFromTickerList` | Speichern mit Ticker der Liste: dessen Währung |
| tst_shareeditform | `test_presenterShareEdit_onSave_ownUrl_takesCurrencyFromDialog` | Ohne EODHD-Ticker: die Auswahl im Dialog |
| tst_shareeditform | `test_viewShareEdit_dailyCurrency_ownUrl_editableAndLoaded` | Zeile "Währung" vorbelegt und wählbar, EUR = leer, Häkchen "neu abrufen", keine Währungszeile beim Kurs |
| tst_shareaddform | `test_tickerSearch_fillsListAndPreselectsXetraEur` (Ergänzung) | Ticker in Fremdwährung: Hinweis auf die Umrechnung statt Warnung, Währung aus der Liste, Auswahl gesperrt |
| tst_shareapiurl | `test_fxRateSymbol`, `test_buildFxRatesUrl_defaultTemplate`, `test_buildFxRatesUrl_usesCustomEodhdTemplate`, `test_buildFxRatesUrl_templateWithIsin_fallsBackToDefault` | Kürzel und URL der Devisenkurse, auch mit geänderter Vorlage |
| tst_tickercatalog | `test_currencyOf_listedSymbol_caseInsensitive`, `test_currencyOf_notListedOrEmpty` | Währung eines Tickers laut Liste |

### TickerCatalog (tests/utils/tst_tickercatalog.cpp)

Executable: `tst_tickercatalog`
Klasse unter Test: `TickerCatalog`

Neu 16.12.2026 (v1.36.1). Reine Logik ohne Datenbank und Netz; Testliste
nach Nessies echter Suche fuer IE00B4L5Y983, ergaenzt um weitere Boersen.

| Test | Prüft |
| ---- | ----- |
| `test_sorted_euroFirst_xetraThenFrankfurtThenAlphabetical` | EUR zuerst (XETRA, F, Rest alphabetisch), dann CHF, GBX, USD |
| `test_sorted_sameExchange_byCode` | Gleiche Börse: nach Code |
| `test_sorted_currencyCaseInsensitive_euroFirst` | "eur" zählt als EUR |
| `test_sorted_emptyList` | Leere Liste bleibt leer |
| `test_splitSymbol_atLastDot` | Trennung am letzten Punkt (`BRK.B.US`) |
| `test_splitSymbol_withoutDot_fails` | Ohne Punkt: false, beide Teile leer |
| `test_indexOfSymbol_caseInsensitive` | Suche ohne Rücksicht auf Groß-/Kleinschreibung, -1 wenn fehlend |
| `test_symbolState_allCases` | Kein Kürzel, nie gesucht, in der Liste, nicht in der Liste (auch bei leerer Liste nach Suche) |
| `test_suggestion_onlyOtherTickerAtSameExchange` | Genau ein anderer Ticker an der Börse: wird vorgeschlagen |
| `test_suggestion_twoAtSameExchange_isEmpty` | LSE mit IWDA und SWDA: kein Vorschlag |
| `test_suggestion_noneAtExchange_orStillListed_isEmpty` | Keine passende Börse, Kürzel noch gelistet oder leer: kein Vorschlag |
| `test_usedToday_staleDate_meansZero` | Zählerstand vom Vortag zählt als 0 |
| `test_quotaLevel` (datengetrieben, 7 Zeilen) | Alle Farbfälle: grau, orange (auch genau an der Schwelle), rot, Fehlschlag rot |
| `test_quotaMessage_withExtra_germanThousands` | "EODHD-Status: Verfügbare 19 Abrufe von 20 Abrufen (+ 100.486 Zusatzkontingent)" (Wortlaut seit v1.39.0) |
| `test_quotaMessage_withoutExtra_noBracket` | Ohne Zusatzkontingent keine Klammer |
| `test_quotaMessage_overDaily_remainingNotNegative` | Mehr verbraucht als erlaubt: "Verfügbare 0 Abrufe" |
| `test_quotaMessage_failed` | "EODHD-Status: Abfrage fehlgeschlagen." |
| `test_quotaAvailableText_withExtra` (v1.39.0) | "Verfügbare 20 Abrufe von 20 Abrufen (+ 100.459 Zusatzkontingent)" |
| `test_quotaAvailableText_withoutExtra_overDailyNotNegative` (v1.39.0) | ohne Zusatzkontingent keine Klammer; nie weniger als 0 |
| `test_quotaStatusText_isStatusLogTextWithoutPrefix` (v1.39.0) | Inhalt der Gruppenbox "EODHD-Status": Kontingent oder "Abfrage fehlgeschlagen."; Status-Log = "EODHD-Status: " + derselbe Text |
| `test_quotaExhausted` (v1.37.0) | Erschöpft nur ohne Tages- und ohne Zusatz-Abrufe |
| `test_isinsToSearch_open_markedFirstThenNever_skipsInvalidAndDuplicates` (v1.37.0) | Offen: erst vorgemerkte, dann nie gesuchte; Alle: jede gültige ISIN einmal |
| `test_isinsToSearch_nothingOpen_isEmpty` (v1.37.0) | Alles gesucht: leere Liste |
| `test_overview_hintsAndCounts` (v1.37.0) | Alle Hinweise und Zählungen, Vorschlag nur bei eindeutiger Börse, Sortierung nach Name |
| `test_overview_summary` (v1.37.0) | Zusammenfassung "Stand: …", Nullen weggelassen |
| `test_overview_invalidIsinWithoutHolding_neutralHint_notCounted` (v1.40.0) | Ohne Bestand: keine oder ungültige ISIN ergibt `None` mit "(kein Bestand)", Zählung in `withoutIsinNotHeld` statt `withoutIsin`, Zeile bleibt; mit Bestand weiter `NoValidIsin`; gültige ISIN ohne Bestand unverändert "nie abgefragt"; Zusammenfassung "2 ohne ISIN, kein Bestand" |
| `test_overview_heldDefaultsToTrue` (v1.40.0) | `ShareRef::held` ist standardmäßig `true`, die strenge Prüfung bleibt |

### ExchangeCatalog (tests/utils/tst_exchangecatalog.cpp)

Executable: `tst_exchangecatalog`
Klassen unter Test: `ExchangeCatalog`, `EodhdExchangeListQuery`

Neu 17.12.2026 (v1.39.0). Datei in einem QTemporaryDir, Abruf über das
Fake-Netz aus tests/parser.

| Test | Prüft |
| ---- | ----- |
| `test_withoutFile_emptyAndStatusSaysNotLoaded` | ohne Datei leer, "Börsenliste: nicht geladen" |
| `test_save_writesFile_andReloadReadsIt` | Speichern und frisch Einlesen, Suche ohne Rücksicht auf Groß-/Kleinschreibung, Stand |
| `test_brokenFile_isEmpty` | kaputte Datei: leere Liste |
| `test_exchangeLabel_nameOrFallback` | Name, sonst Code mit Hinweis "nicht geladen" bzw. "nicht in der Börsenliste" |
| `test_tickerTooltip_format` | Tooltip vierzeilig; ohne Schlusskurs-Datum dreizeilig |
| `test_query_ok_savesFile` | Abruf speichert die Datei, Meldung "EODHD-Börsenliste geladen: 2 Börsen." |
| `test_query_http401_failsWithoutFile` | HTTP 401: Fehler mit Grund, keine Datei |
| `test_query_withoutKey_refused` | ohne Schlüssel keine Anfrage |

### EodhdUserStatusQuery (tests/utils/tst_eodhduserstatusquery.cpp)

Executable: `tst_eodhduserstatusquery`
Klasse unter Test: `EodhdUserStatusQuery`

Neu 16.12.2026 (v1.37.0). Fake-Netz aus tests/parser, keine Datenbank.

| Test | Prüft |
| ---- | ----- |
| `test_statusUrl` | URL ohne Schlüssel |
| `test_ok_deliversCounters` | echte Antwort: Zähler, Schlüssel als `api_token` |
| `test_withoutKey_noRequest` | ohne Schlüssel keine Anfrage |
| `test_secondStartWhileRunning_isRefused` | keine zweite Abfrage parallel |
| `test_http401_isFailure` | HTTP 401: fehlgeschlagen |
| `test_answerWithoutCounters_isFailure` | Antwort ohne Zähler: fehlgeschlagen |

### TickerListUpdater (tests/utils/tst_tickerlistupdater.cpp)

Executable: `tst_tickerlistupdater`
Klasse unter Test: `TickerListUpdater`

Neu 16.12.2026 (v1.37.0). Fake-Netz und In-Memory-Datenbank; Antworten
nach Nessies echten Abrufen vom 15.12.2026.

| Test | Prüft |
| ---- | ----- |
| `test_searchUrl` | Such-URL ohne Schlüssel |
| `test_start_withoutKeyOrIsins_returnsFalse` | kein Lauf ohne Schlüssel oder ISINs |
| `test_start_whileRunning_returnsFalse` | kein zweiter Lauf |
| `test_run_savesEachIsin_foundAndNone` | Treffer und leere Liste gespeichert, doppelte und leere ISINs übersprungen, Signale |
| `test_run_resetsNeedsSearchFlag` | Merker "neu suchen" nach der Suche zurückgesetzt |
| `test_run_quotaExhausted_stopsAndKeepsRestOpen` | HTTP 402: Ende, Rest offen und ungesucht |
| `test_run_http429_countsAsQuota` | HTTP 429 zählt als Kontingent |
| `test_run_http401_stopsWithError_keyNotInText` | HTTP 401: Fehler mit Grund, ohne Schlüssel |
| `test_run_unexpectedAnswer_stopsWithError` | unerwartete Antwort: Fehler, nichts gespeichert |
| `test_cancel_finishesCurrentIsinThenStops` | Abbruch: laufende ISIN gespeichert, Rest offen |
| `test_describe_completed` / `test_describe_cancelled_namesOpen` | Texte der Ergebniszeile |

### Refresh-Flow (Kursdaten-Abruf) — teilweise umgesetzt (07.07.2026)

Der Kursdaten-Abruf (`onRefreshShare`, `onRefreshAll`,
`onMarketValuesUpdated`, `onDailyValuesUpdated`) ist direkt in `MainWindow`
implementiert (der URL-Bau seit v1.33.1 in `app/utils/ShareApiUrl.h`, siehe
"ShareApiUrl" bei den Utility-Tests) und erfordert echte Netzwerkzugriffe. Der bisherige Blocker —
kein Weg, `ParserLib::Parser` in Tests von echtem Netzwerk zu entkoppeln — ist
seit 07.07.2026 vollständig behoben:

1. `Parser` besitzt einen Konstruktor zur `QNetworkAccessManager`-Injection;
   `ParserTestUtils::FakeNetworkAccessManager` (`tests/parser/FakeNetworkAccessManager.h/.cpp`)
   liefert vorab definierte Antworten ohne echten Netzwerkzugriff (siehe
   ARCHITECTURE.md, "Erledigt / Archiv", sowie den `tst_parser`-Testblock
   weiter oben).
2. `MainWindow` besitzt jetzt ebenfalls einen Test-Konstruktor:
   `MainWindow(QNetworkAccessManager* networkManagerForTesting, QWidget* parent = nullptr)`
   reicht den injizierten (Fake-)`QNetworkAccessManager` an **beide** internen
   Parser (`m_parserMarketValues`, `m_parserDailyValues`) durch. Umgesetzt als
   verhaltensneutraler Refaktor: der komplette bisherige Konstruktor-Body
   wurde in eine private `initialize()`-Methode ausgelagert, die von beiden
   Konstruktoren aufgerufen wird — einzig die Parser-Member-Initialisierung
   unterscheidet sich zwischen den beiden Konstruktoren (Member-Initializer-
   Liste, vor `initialize()`). Der Produktions-Konstruktor
   `MainWindow(QWidget*)` ist dadurch unverändert im Verhalten.
   `tests/forms/CMakeLists.txt` bindet `FakeNetworkAccessManager.h/.cpp` aus
   `tests/parser/` sowie `Qt6::Network` für `tst_mainwindow` ein.

Erste Tests, die den kompletten Pfad `startRefreshForShare()` →
`onMarketValuesUpdated()` → Grid-Update über die echte Produktionslogik (kein
Fake der Geschäftslogik, nur der Netzwerkantwort) abdecken:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_onRefreshShare_iconRegression_updatesChartIconsViaFakeNetwork` | **Regressionstest Bugfix 06.07.2026:** Aktie mit initial negativem `prevDayPct` (Icon `NegativStrong`), Fake-Netzwerk liefert Kurs mit `prevDayPct = +20%` | Nach `onRefreshShare()` zeigen `PrevDayChart` **und** `CompleteChart` in **beiden** Tabellen (Depotwert + Marktwert) das Icon `PositivStrong`; `fakeNam.requestCount() == 1` |
| `test_onRefreshShare_busyGuard_selectionDuringRefreshDoesNotReenableActions` | `enableShareActions`-Busy-Guard (`setupCentralWidget()`): `onRefreshShare()` deaktiviert die Aktionen, `startRefreshForShare()` → `selectShareRow()` selektiert `m_marketValueTable` zum ersten Mal (echtes `selectionChanged()`), **bevor** ein Parser `startParsing()` aufruft | `m_actionEdit` bleibt disabled — deckte beim ersten Lauf einen echten Bugfix-07.07.2026-Regressionsfall auf, siehe unten |

Icon-Vergleich: `QIcon` hat kein sinnvolles `operator==` (vergleicht
Engine-Pointer-Identität, nicht Pixelinhalt) — `IconProvider::icon()` baut bei
jedem Aufruf ein frisches `QIcon` aus demselben Ressourcenpfad, daher sind
zwei "gleiche" Icons nie `==`. Der Testhelper `iconsEqual()` vergleicht
stattdessen `icon.pixmap(24,24).toImage()`.

### onDailyValuesUpdated()-Pfad — erledigt (08.07.2026)

Bislang war über `FakeNetworkAccessManager` nur der `MarketPrice`-Zweig
(`onMarketValuesUpdated()`) end-to-end abgedeckt. Analog dazu jetzt auch der
`DailyValues`-Zweig: Yahoo-History-JSON über Fake-Netzwerk, volle
Produktionslogik (`ShareApiUrl::buildDailyValuesUrl()` → `ParserLib::Parser` →
`DailyValuesRepository::upsertList()`), keine eigene Attrappe der
Geschäftslogik.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_onRefreshShare_dailyValuesOnly_upsertsIntoDailyValuesRepository_viaFakeNetwork` | Einzel-Aktie, `ShareUpdateType::DailyValues`, Yahoo-History mit 2 Handelstagen | `DailyValuesRepository::findByShare()` liefert 2 Einträge (aufsteigend nach Datum, closingPrice 141.5 / 143.0); Statusmeldung "Tageswerte aktualisiert: ... 2 Einträge geholt (Eingefügt: 2 / Aktualisiert: 0 / Unverändert: 0)" erscheint im Status-Log |
| `test_onRefreshAll_dailyValuesQueue_chainsAcrossTwoShares_viaFakeNetwork` | 2-Aktien-Queue, beide `DailyValues`-only | Reentrante Verkettung analog zu den `MarketPrice`-Queue-Tests (`m_marketDone` ist bei `DailyValues`-only von vornherein `true`, sodass `onDailyValuesUpdated()` allein `onRefreshShareFinished()` auslöst); `requestCount() == 2`; Selektion springt danach via `selectFirstShareRow()` auf Zeile 0; beide Aktien haben je 2 Tageswerte-Einträge |
| `test_onRefreshShare_bothUpdateType_updatesMarketPriceAndDailyValues_viaFakeNetwork` | Einzel-Aktie, `ShareUpdateType::Both` (OnVista-Realtime + Yahoo-History gleichzeitig) | Beide Parser laufen unabhängig; `onRefreshShareFinished()` (sichtbar über `finaliseRefresh()`/Re-Enable der Action) feuert erst nachdem **beide** `m_marketDone` und `m_dailyDone` `true` sind; `ShareObject::curPrice()` UND `DailyValuesRepository`-Einträge sind beide aktualisiert |
| `test_onRefreshShare_dailyValuesOnly_splitAuditFinding_addsStatusMessage_viaFakeNetwork` | Einzel-Aktie mit einem `ShareSplitObject` (Ex-Tag 15.01.2024, 20:1, `pricesAdjusted=false`), dieselbe Yahoo-History-Fixture wie oben (141.5 am 15.01. / 143.0 am 16.01.) | `refreshSplitAuditWarningsForShare()` (Phase 4b, siehe ARCHITECTURE.md "Automatische Nachprüfung nach Tageswert-Abruf") erkennt den Widerspruch — kein Kurssprung, aber als unbereinigt gespeichert — direkt nach dem Abruf; Statusmeldung "... — 1 auffällige(r) Split(s) erkannt" erscheint im Status-Log (Wortlaut seit Punkt 4 befundartneutral, weil dieselbe Zeile auch Verhältnis-Befunde meldet) |

Da für frisch angelegte Aktien noch keine `daily_values` existieren, löst
`ShareApiUrl::buildDailyValuesUrl()` für `ApiYahoo` deterministisch immer den
"noch keine Daten"-Zweig auf (`tpl.arg("20y")` → `...?range=20y`) — die
finale Request-URL ist damit ohne Sonderfall pro Aktie vorhersagbar. Das GUID
wird dazu bewusst NICHT als `%`-Platzhalter ins URL-Template eingebaut
(`QString::arg()` würde bei mehrfachem `%1` alle Vorkommen ersetzen, was mit
dem einzigen vom URL-Bau selbst gefüllten `%1` = Periodencode
kollidieren würde), sondern per einfacher String-Konkatenation vor dem
verbleibenden `%1`.

### Tageswerte über EODHD — erledigt (11.12.2026, v1.33.0)

Gleiches Muster wie der Yahoo-Zweig oben: Fake-Netzwerk, volle
Produktionslogik (`ShareApiSource` → `ShareApiUrl::buildDailyValuesUrl()` →
`ParserLib::Parser` → `DailyValuesRepository`). Neue Aktien haben keine
Tageswerte, die Anfrage beginnt also bei `ShareApiUrl::eodhdEarliestStartDate()`; der
Parser haengt den Key als `api_token` an. `init()` setzt den EODHD-Key vor
jedem Test zurueck.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_onRefreshShare_eodhdDailyValues_upsertsAndKeepsKeyOutOfStatus_viaFakeNetwork` | Einzel-Aktie mit Quelle EODHD und Key | Genau eine Anfrage an `...from=1900-01-01&api_token=<key>`, kein Header; 2 Tageswerte gespeichert (130.52 / 127.59); Erfolgsmeldung, Key nicht im Status-Log |
| `test_onRefreshAll_eodhdWithoutApiKey_abortsBeforeAnyRequest_viaFakeNetwork` | 2 Aktien, kein Key hinterlegt | Keine einzige Anfrage, Meldung "Kein API-Schlüssel für EODHD hinterlegt", die zweite Aktie wird nicht begonnen, der Lauf endet sauber |
| `test_onRefreshAll_eodhdHttp401_abortsQueueWithClearMessage_viaFakeNetwork` | 4 Aktien, Aktie B bekommt HTTP 401 "Unauthenticated" | Genau 2 Anfragen (C und D nie), A gespeichert, Meldung "API-Schlüssel ungültig oder abgelaufen ... — Anbieter: Unauthenticated", Key nicht im Status-Log |
| `test_onRefreshShare_eodhdWithSymbol_requestsTemplateUrl_viaFakeNetwork` (**12.12.2026**, v1.34.0) | Aktie mit Tageswerte-Kürzel `EUNL.XETRA` (eigene URL bleibt gespeichert) | Genau eine Anfrage an `https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from=1900-01-01&api_token=<key>`, 2 Tageswerte gespeichert |
| `test_onRefreshAll_symbolForSourceWithoutTemplate_abortsBeforeRequest_viaFakeNetwork` (**12.12.2026**, v1.34.0) | Kürzel bei Quelle Regex (nur per Hand in der DB möglich) | Keine Anfrage, Meldung "Tageswerte: Die Quelle Regex arbeitet bei den Tageswerten nicht mit Vorlagen …", Lauf endet |

Ticker-Liste (v1.37.0, siehe ARCHITECTURE.md, "Ticker-Liste je ISIN
(EODHD)"). `init()` schaltet die EODHD-Statusabfrage wieder aus
(`MainWindow::setEodhdStatusQueryEnabled(false)`) und setzt die
Warnschwelle zurueck.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_onRefreshShare_eodhdTickerNotFound_marksIsinForNewSearch_viaFakeNetwork` | HTTP 404 "Ticker Not Found." | ISIN vorgemerkt, keine Ticker, URL der Aktie unverändert, Meldung nennt die ISIN; genau eine Anfrage (Statusabfrage aus) |
| `test_onRefreshShare_otherEodhdError_doesNotMarkIsin_viaFakeNetwork` | HTTP 401 | nichts vorgemerkt |
| `test_eodhdStatus_atStartAndAfterRefresh_writesQuotaLine_viaFakeNetwork` | Statusabfrage eingeschaltet | Zeile "EODHD-Status: 1 von 20 …" beim Start und erneut nach dem Abruf; 3 Anfragen, Schlüssel nicht im Status-Log |
| `test_eodhdStatus_queryFails_writesFailureLine_viaFakeNetwork` | `/api/user` mit HTTP 401 | "EODHD-Status: Abfrage fehlgeschlagen." |
| `test_eodhdStatus_withoutKey_noQueryAndNoLine_viaFakeNetwork` | eingeschaltet, kein Schlüssel | keine Anfrage, keine Zeile |
| `test_buildTickerStartupMessage_nothingToReport_isEmpty` | nichts offen | leerer Text (kein Dialog) |
| `test_buildTickerStartupMessage_allThreeBlocks` | ISIN fehlt, offene Suchen, Ticker weg | alle drei Blöcke, Vorschlag nur wenn eindeutig; seit v1.39.0 keine Kontingentzeile im Text |
| `test_buildTickerStartupMessage_withoutSearches_omitsOpenBlock` | ohne Schlüssel | kein Block "Ticker-Liste EODHD" |
| `test_buildTickerStartupMessage_quotaExhausted_saysSo` | Kontingent erschöpft | Hinweis statt Angebot |
| `test_buildTickerStartupMessage_longList_isShortened` | 13 Papiere ohne ISIN | zehn genannt, "… und 3 weitere" |
| `test_startup_tickerListFindings_writeStatusLines` | Programmstart mit Portfolio-Datei | Einträge "ohne gültige ISIN" und "1 Papier(e) offen"; keine Anfrage; seit v1.40.0 hat die Aktie ohne ISIN einen Kauf (Bestand) |
| `test_startup_soldShareWithoutIsin_noIsinLine` (v1.40.0) | Programmstart, einziges Papier ohne ISIN komplett verkauft | kein Eintrag "ohne gültige ISIN"; keine Anfrage |
| `test_startup_withoutKey_noOpenSearchLine` | ohne Schlüssel, nur gültige ISIN | kein Eintrag zur Ticker-Liste |
| `test_startup_exchangeListMissing_withKey_writesStatusLine` (v1.39.0) | Börsenliste fehlt, Schlüssel da | Eintrag "EODHD-Börsenliste fehlt"; keine Frage und kein Abruf in Tests |
| `test_startup_exchangeListMissing_withoutKey_noLine` (v1.39.0) | ohne Schlüssel | kein Eintrag |
| `test_startup_exchangeListPresent_noLine` (v1.39.0) | Datei vorhanden | kein Eintrag |
| `test_quotaColor_followsStatusLogColors` (v1.39.0) | Kontingent normal, über Schwelle, unter Schwelle, Abfrage gescheitert | normal ohne Farbe (Textfarbe), sonst Log-Farbe Warnung, Fehler, Fehler |

### Grid-Selektion während "Alle aktualisieren" — erledigt (07.07.2026)

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_onRefreshAll_gridSelectionFollowsQueueProgress_viaFakeNetwork` | 2-Aktien-Queue über Fake-Netzwerk | Selektion folgt in **beiden** Tabellen jedem Queue-Schritt (Aktie A → Aktie B); nach erfolgreichem Abschluss springt die Selektion via `selectFirstShareRow()` auf Zeile 0 |
| `test_onRefreshAll_errorMidQueue_selectionStaysOnFailedShare_viaFakeNetwork` | 4-Aktien-Queue, Aktie B (Index 1) liefert `QNetworkReply::HostNotFoundError` | Aktien C/D werden nie angefragt (`fakeNam.requestCount() == 2`, Queue wird bei Fehler geleert statt pausiert); Selektion bleibt auf der fehlgeschlagenen Aktie B stehen, `selectFirstShareRow()` wird **nicht** aufgerufen |

@note Aktienanzahl bewusst **nie 3**: sowohl die Datentabelle als auch die
Footer-Tabelle (feste 3 Summenzeilen) haben bei 3 Zeilen dieselbe Spalten-
**und** Zeilenanzahl — `findFinalTable(window, 3)`/`findMarketTable(window, 3)`
wären dadurch zwischen Daten- und Footer-Tabelle mehrdeutig. Der Helper
`seedRefreshQueuePortfolio(shareCount, dbPath)` erzwingt das über einen
`Q_ASSERT`.

@note Reentrancy (Bugfix 05.07.2026) bedeutet, dass eine abgeschlossene Aktie
direkt aus demselben Callback heraus in `startParsing()` der nächsten Aktie
verkettet — ein Zwischenzustand mitten in der Queue lässt sich daher nicht
über einen festen `QTest::qWait()` zuverlässig einfangen (Race). Stattdessen
dient `fakeNam.requestCount()` als deterministischer Checkpoint:
`createRequest()` zählt synchron genau in dem Moment hoch, in dem
`startParsing()` aufgerufen wird — und das passiert in `startRefreshForShare()`
unmittelbar **nach** `selectShareRow()`. Sobald `requestCount()` auf den
erwarteten Wert gestiegen ist, steht die Selektion also bereits fest.

### Footer-Update bei Refresh — erledigt (07.07.2026)

`refreshPortfolioFooters()` wird aus `onRefreshShareFinished()` nur im
Erfolgsfall aufgerufen (vor dem Verketten zur nächsten Aktie in der Queue,
falls vorhanden) — im Fehlerfall (`m_errorOccurred`) kehrt die Methode vorher
zurück.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_onRefreshShare_footerUpdatesImmediately_viaFakeNetwork` | Einzel-Refresh (keine Queue), Kurs springt von 0 auf 300 | Depotwert-Footer "Aktueller Depotstand" (Zeile 2) ändert sich gegenüber dem Vorher-Zustand |
| `test_onRefreshAll_footerUpdatesBetweenEachShare_viaFakeNetwork` | 2-Aktien-Queue, unterschiedliche neue Kurse pro Aktie | Footer ändert sich bereits zum Zeitpunkt, an dem Aktie B ihre Anfrage stellt (`fakeNam.requestCount() == 2`, Aktie B selbst also noch nicht fertig) — `refreshPortfolioFooters()` läuft für Aktie A nachweislich **vor** dem Verketten zu Aktie B, nicht erst am Ende der Queue; ändert sich danach ein weiteres Mal nach Abschluss von Aktie B |
| `test_onRefreshShare_footerNotUpdated_onNetworkError_viaFakeNetwork` | Einzel-Refresh liefert `QNetworkReply::HostNotFoundError` | Footer "Aktueller Depotstand" bleibt exakt unverändert |

@note Bewusst keine hartkodierten Erwarteten-Summen: Der Footer-Gesamtwert
wird von `ShareCalculator::portfolioTotalsFinal()` über Brokerage-/Dividenden-/
FIFO-Logik berechnet, die bereits an anderer Stelle eigenständig getestet ist
(siehe `tests/utils/tst_sharecalculator.cpp`). Eine zweite, von Hand
hergeleitete Erwartungssumme hier hätte primär das Risiko, die eigene
(möglicherweise falsche) Testarithmetik statt der eigentlichen Verdrahtungs-
frage zu prüfen — nämlich schlicht: läuft `refreshPortfolioFooters()`
überhaupt, und zu welchem Zeitpunkt. Die Tests vergleichen daher den
Footer-Text vor/nach Refresh auf Änderung/Gleichheit statt auf einen
bestimmten Zahlenwert.

### Vortag-Tooltip (Gesamtänderung) — erledigt (02.08.2026)

Feature (siehe ARCHITECTURE.md, "Vortag-Spalte + Piktogramm-Spalte: Tooltip
mit Gesamtänderung"): Hovern über die "Vortag"-Spalte **und** über die
Entwicklungs-Pfeil-Icon-Spalte davor (`PrevDayChart`) zeigt einen
zweizeiligen Tooltip — Zeile 1 nur die Beschriftung "Gesamtänderung Aktie:",
Zeile 2 der Rechenweg (`Anteile × Kurswert-Entw. = Ergebnis`, Anteile wie
in der Anteile-Spalte mit 5 Nachkommastellen; bis 21.12.2026 mit 4 statt der
2 der Spalte). Pro-Stück-Wert **und** Gesamtergebnis sind jeweils
**unabhängig voneinander** nach ihrem eigenen Vorzeichen eingefärbt
(grün/rot; HTML-`<span>` via `colorizeToolTip()`). Bei exakt 0 wird weder
Farbe noch führendes "+" angezeigt (`formatSignedMoney()` zeigt "+" nur bei
`value > 0.0`; `formatSignedMoneyMaybeColored()` lässt bei
`qFuzzyIsNull(value)` den Farb-Span ganz weg, sonst rendert `QToolTip`
aufgrund seiner eigenen `ToolTipText`-Palette sichtbar grau statt schwarz).
Zeile 2 steckt in einem `white-space:nowrap`-`<div>`, damit sie nicht
umbricht. Gesetzt in `populatePortfolioTables()`, `onMarketValuesUpdated()`
und (als Portfolio-Gesamtsumme, einzeilig — Beschriftung + farbiger Wert in
einer Zeile, ohne Rechenweg) `updatePortfolioFooters()`.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_populatePortfolioTables_prevDayTooltip_showsVolumeTimesDiff` | Aktie mit 40 Stk., Kurs +12,30 € zum Vortag | `item(row, PrevDay)->toolTip()` **und** `item(row, PrevDayChart)->toolTip()` sind byte-für-byte identisch zum vollständig konstruierten erwarteten HTML-String (Beschriftung, 5-Nachkommastellen-Anteile, beide Werte grün eingefärbt, Ergebnis 492,00 €) — in beiden Tabellen (Depotwert + Marktwert); seit 21.12.2026 ausserdem: die Anteile-Spalte beider Tabellen zeigt denselben Text "40,00000" |
| `test_populatePortfolioTables_prevDayTooltip_colorsIndependently` | Aktie mit `prevDayDiff = +10,00 €`, aber ohne jeden Kauf (`volume == 0`, Gesamtergebnis daher 0) | Pro-Stück-Wert trägt den grünen Hex-Farbcode aus `AppSettings::instance().logColorAt(5)`, das Gesamtergebnis dagegen `"0,00 €"` ganz ohne Farb-Span und ohne "+" — exakter `QCOMPARE()` gegen den vollständigen erwarteten Tooltip-String, belegt die Unabhängigkeit beider Farben |
| `test_populatePortfolioTables_prevDayTooltip_neutralWhenPriceUnchanged` | Aktie mit 20 Stk., aber `curPrice == prevDayPrice` (`prevDayDiff == 0`) | Beide Werte (Pro-Stück **und** Gesamtergebnis) erscheinen als `"0,00 €"` ohne "+" und ohne `color:`-Span, exakter `QCOMPARE()` |
| `test_onRefreshShare_prevDayTooltip_updatesAfterRefresh_viaFakeNetwork` | Aktie startet flach (0,00 €/0,00 €), Einzel-Refresh liefert `prevDayDiff = +30,00 €` (10 Stk. → +300,00 €) | Tooltip vor und nach dem Refresh je exakt gegen den erwarteten HTML-String geprüft (`QCOMPARE`) — Rechenweg, beide Farben **und** die `PrevDayChart`-Icon-Spalte ändern sich korrekt, nicht nur die Text-/Farb-Rollen der Zelle |
| `test_updatePortfolioFooters_prevDayTooltip_sumsAllShares` | Zwei Aktien (+50,00 € / −10,00 €, Summe +40,00 €) | Footer-Tooltip (Span-Anker `FC::Price` im Depotwert-, `MC::Icon` im Marktwert-Footer, alle drei Zeilen je Footer) exakt `"Gesamtänderung Portfolio: <farbig +40,00 €>"`, einzeilig — Summe der pro Aktie gerundeten Einzelwerte |

@note Alle fünf Tests nutzen bewusst runde, FIFO-/Brokerage-freie Testwerte
und prüfen daher per exaktem `QCOMPARE()` gegen den vollständig
konstruierten erwarteten HTML-Tooltip-String, statt nur auf einzelne
Text-Fragmente zu prüfen (anders als z. B. die Footer-Summen-Tests unter
"Footer-Update bei Refresh" oben, die aus Komplexitätsgründen bewusst nur auf
Änderung statt auf einen bestimmten Zahlenwert prüfen).

### Portfolio-Label "Letzte Aktualisierung" — erledigt (21.07.2026)

`updatePortfolioLabel(entryCount, formatLastPortfolioUpdate())` wird an
derselben Stelle in `onRefreshShareFinished()` aufgerufen wie
`refreshPortfolioFooters()` (siehe Abschnitt "Footer-Update bei Refresh"
oben) — direkt danach, vor dem Verketten zur nächsten Aktie bzw. vor
`finaliseRefresh()`. Grundlage ist `ShareRepository::maxLastInternetUpdate()`
(siehe `tests/repositories/tst_sharerepository.cpp`), nicht ein eigener
Persistenz-Mechanismus — der Zeitstempel lebt also in `shares.
last_internet_update` und übersteht dadurch auch einen Neustart der
Anwendung (dieselbe Portfolio-Datei erneut geöffnet).

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_populatePortfolioTables_neverUpdated_labelShowsDash` | Frisches Portfolio, Aktie ohne jemals gesetztes `last_internet_update` | Label enthält "Letzte Aktualisierung: -" |
| `test_onRefreshShare_marketPriceSuccess_labelShowsCurrentTimestamp_viaFakeNetwork` | Erfolgreicher Einzel-Refresh (MarketPrice) | Label wechselt von "-" zu einem echten Zeitstempel |
| `test_onRefreshShare_dailyValuesOnlySuccess_labelShowsCurrentTimestamp_viaFakeNetwork` | Erfolgreicher Einzel-Refresh, `ShareUpdateType::DailyValues`-only | Regressionstest für die geschlossene Lücke in `onDailyValuesUpdated()` (siehe ARCHITECTURE.md) — Label wechselt ebenfalls von "-" zu einem Zeitstempel |
| `test_onRefreshShare_networkError_labelStaysAtDash_viaFakeNetwork` | Einzel-Refresh liefert `QNetworkReply::HostNotFoundError` | Label bleibt exakt bei "Letzte Aktualisierung: -" |
| `test_populatePortfolioTables_afterRefresh_timestampPersistsAcrossReload_viaFakeNetwork` | Erfolgreicher Refresh gegen eine echte Datei-DB, Fenster geschlossen, DB erneut geöffnet, neues `MainWindow` konstruiert | Zeitstempel bleibt nach dem simulierten Neustart erhalten (nicht zurück auf "-") |

@note Wie bei den Sound-Tests wird `window.findChild<QLabel*>()` ohne
Namensfilter verwendet — `m_portfolioLabel` ist das erste `QLabel`, das
`setupCentralWidget()` erzeugt, dasselbe Muster wie bereits in
`test_updatePortfolioLabel_defaultValues` etabliert.

### buildDailyValuesUrl() — erledigt (07.07.2026), umgezogen (12.12.2026)

Die Tests standen bis v1.33.0 in `tst_mainwindow`. Mit dem Refactor v1.33.1
ist der URL-Bau aus `MainWindow` nach `app/utils/ShareApiUrl.h` umgezogen und
die Tests in das eigene Ziel `tst_shareapiurl`, siehe "ShareApiUrl
(tests/utils/tst_shareapiurl.cpp)" bei den Utility-Tests. Dort sind sie auf
einen festen Stichtag umgestellt; das hier früher beschriebene Restrisiko an
Monatsenden entfällt.

`refreshPortfolioFooters()` (aufgerufen aus `onRefreshShareFinished()` bei
Erfolg, siehe ARCHITECTURE.md) lädt alle Aktien neu und ruft
`updatePortfolioFooters()` auf — dieser Pfad sollte zusammen mit den
Refresh-Flow-Tests (Parser-Mocking) mitgetestet werden: nach Abschluss einer
einzelnen Aktie (`onRefreshShare`) ebenso wie zwischen den einzelnen Aktien
während `onRefreshAll()` müssen beide Footer (Depotwert- und Marktwert-Tab)
bereits die aktualisierten Summen zeigen, nicht erst nach dem letzten Element
der Queue. Im Fehlerfall (`m_errorOccurred`) darf der Footer für die
betroffene Aktie nicht aktualisiert werden.

Grid-Selektion folgt dem Refresh (Feature vom 05.07.2026) — vollständig
umgesetzt und getestet (siehe "Grid-Selektions-Testplan vollständig" unten).

### describeFetchError() — erledigt (11.12.2026, v1.33.0)

Reine Funktion ihrer Argumente, daher `public static`
und direkt getestet. Prueft den Wortlaut je HTTP-Status (siehe
ARCHITECTURE.md, "Fehlgeschlagene Abrufe und Abbruch von Alle
aktualisieren") und dass alle anderen Fehlercodes ihren bisherigen Wortlaut
behalten.

| Test | Prüft |
|------|-------|
| `test_describeFetchError_http401_keyInvalidWithProviderText` | Exakter Text inkl. "— Anbieter: Unauthenticated" |
| `test_describeFetchError_http402_notInPlan` | Tarif-Hinweis und "(HTTP 402)" |
| `test_describeFetchError_http404_symbolUnknown` | Hinweis auf das Kürzel in der URL |
| `test_describeFetchError_http429_quotaExhausted` | Kontingent-Hinweis |
| `test_describeFetchError_http503_providerProblem` | Störung beim Anbieter mit Status |
| `test_describeFetchError_noHttpStatus_keepsQtTextLikeBefore` | Ohne HTTP-Antwort wie vor v1.33.0 |
| `test_describeFetchError_otherCodes_unchangedWording` | Kein Inhalt, JSON-Fehler (jetzt mit Anbieter-Text), sonstiger Code |

### Schutz beim Kurs (tst_mainwindow, 29.12.2026, v1.42.1)

Siehe ARCHITECTURE.md, "Schutz beim aktuellen Kurs". Die Entscheidung
steckt in `MainWindow::marketPriceRejection()` (`public static`, direkt
getestet); zwei Abruf-Tests prüfen die Wirkung mit Yahoo-Antworten über
`FakeNetworkAccessManager`.

| Test | Prüft |
|------|-------|
| `test_marketPriceRejection` (datengetrieben, 10 Zeilen) | EUR (auch klein und mit Leerzeichen) angenommen; USD, GBp, fehlende Währung, Kurs 0, negativ und NaN abgelehnt; fehlender Preis geht vor Fremdwährung |
| `test_onRefreshAll_unusableYahooQuote_keepsPriceAndAbortsQueue` (datengetrieben, 3 Zeilen) | USD, ohne Währung, ohne Preis: Kurs, Vortag und Zeitstempel in der Datenbank unverändert, Grund im Status-Log, zweite Aktie nicht mehr abgerufen |
| `test_onRefreshShare_yahooEuroQuote_storesPrice_viaFakeNetwork` | Gegenprobe: Yahoo-Kurs in EUR wird gespeichert |

### shouldMinimizeToTray() — erledigt (03.08.2026)

Reine, seiteneffektfreie Entscheidungsfunktion ihrer zwei `bool`-Parameter —
kein `QSystemTrayIcon`, keine `MainWindow`-Instanzzustände. Deswegen
`public static` gemacht, gleiches Muster wie `describeFetchError()`/
`resolveShareGuidForDocument()`: direkt testbar ohne echtes Tray-Icon und
unabhängig davon, ob in der Test-/CI-Umgebung tatsächlich ein Infobereich
verfügbar ist (z. B. offscreen QPA in der CI meldet üblicherweise keinen
verfügbaren Tray).

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_shouldMinimizeToTray_settingEnabledAndTrayAvailable_returnsTrue` | Option aktiv + Tray verfügbar | `true` |
| `test_shouldMinimizeToTray_settingDisabled_returnsFalse` | Option inaktiv, Tray verfügbar | `false` |
| `test_shouldMinimizeToTray_trayNotAvailable_returnsFalse` | Option aktiv, Tray nicht verfügbar | `false` |
| `test_shouldMinimizeToTray_settingDisabledAndTrayNotAvailable_returnsFalse` | Option inaktiv, Tray nicht verfügbar | `false` |

Die Dialog-Tests für `TraySettingsForm` selbst (Laden/Speichern/Abbrechen der
Einstellung) laufen in `tst_traysettingsform` (eigene Executable, siehe dort).


@note Korrektur (07.07.2026): Diese Datei behauptete bis dahin fälschlich,
`selectShareRow()`/`selectFirstShareRow()` seien `private` (keine
`private slots`) und ungetestet. Tatsächlich wurden beide Methoden bereits
am 05.07.2026 zu `private slots` refaktoriert — verhaltensneutral, einzig um
`QMetaObject::invokeMethod()`-Aufrufe aus Tests zu ermöglichen, unabhängig
vom restlichen (Parser-abhängigen) Refresh-Flow — und dafür existieren
bereits zwei Tests in `tst_mainwindow.cpp`:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_selectShareRow_selectsMatchingGuidInBothTables` | `selectShareRow(guid)` per `QMetaObject::invokeMethod` aufgerufen | `currentRow()` in beiden Tabellen (`m_finalValueTable`, `m_marketValueTable`) zeigt auf die Zeile mit passender GUID |
| `test_selectShareRow_switchingGuid_movesSelectionToOtherShare` | Zweiter `selectShareRow()`-Aufruf mit anderer GUID (simuliert Queue-Fortschritt bei "Alle aktualisieren") | Selektion wandert zur neuen Aktie |

Beide Tests kommen komplett ohne Parser/Netzwerk aus — die Methoden selbst
haben keine solche Abhängigkeit, nur ihre *Aufrufer* (`startRefreshForShare()`,
`onRefreshShareFinished()`) schon. Das war der Grund für den Slot-Refaktor:
die Selektionslogik isoliert testbar zu machen, ohne auf die
Parser-Mocking-Infrastruktur warten zu müssen.

Erledigt (07.07.2026) — mit `MainWindow(QNetworkAccessManager*, ...)` +
`FakeNetworkAccessManager` (siehe oben):

- Regressionstest für Icon-Update bei Einzel-Refresh (Bugfix 06.07.2026):
  `test_onRefreshShare_iconRegression_updatesChartIconsViaFakeNetwork` —
  Aktie mit zuvor negativem Vortagswert (Icon `NegativStrong`), Refresh
  liefert einen positiven `prevDayPct` (+20 %) → Icon wechselt in **beiden**
  Tabellen (`PrevDayChart` und `CompleteChart`) auf `PositivStrong`. Dieser
  Fall wurde vor dem Fix nicht abgedeckt, weil `onMarketValuesUpdated()` die
  Icon-Zellen schlicht nie anfasste (nur `setTwoLine()` für die
  Text-Spalten) — Text und Icon liefen dadurch nach einem Einzel-Refresh
  dauerhaft auseinander, bis der nächste volle `populatePortfolioTables()`-
  Aufbau (z. B. Neustart) das Icon wieder korrigierte.
- `enableShareActions`-Lambda-Busy-Guard — Regressionstest, deckte Bugfix
  07.07.2026 auf: `test_onRefreshShare_busyGuard_selectionDuringRefreshDoesNotReenableActions`.
  `startRefreshForShare()` ruft `selectShareRow()` auf, **bevor** einer der
  beiden Parser `startParsing()` aufruft. Wurde eine Tabelle (typischerweise
  `m_marketValueTable`) zuvor noch nie selektiert, löst `selectShareRow()`
  dort ein echtes `selectionChanged()` aus — zu diesem Zeitpunkt waren
  `m_parserMarketValues.isBusy()`/`m_parserDailyValues.isBusy()` noch beide
  `false`, der reine Busy-Guard griff also nicht und `enableShareActions`
  schaltete Edit/Delete/Refresh genau in dem Moment wieder frei, in dem
  `onRefreshShare()` sie eben erst deaktiviert hatte. Behoben durch ein
  zusätzliches Flag `m_refreshInProgress`, gesetzt in `startRefreshForShare()`
  vor `selectShareRow()`, zurückgesetzt in `finaliseRefresh()` (siehe
  ARCHITECTURE.md für Details).
- Grid-Selektion während `onRefreshAll()` folgt jeder Aktie in der Queue, und
  springt nach erfolgreichem Abschluss (Queue leer, kein Fehler) in beiden
  Tabellen auf Zeile 0:
  `test_onRefreshAll_gridSelectionFollowsQueueProgress_viaFakeNetwork`.
- Fehlerfall während `onRefreshAll()`: Selektion bleibt unverändert auf der
  Aktie stehen, bei der der Fehler auftrat — `selectFirstShareRow()` wird
  nicht aufgerufen, unabhängig davon ob noch weitere Aktien in der Queue
  standen:
  `test_onRefreshAll_errorMidQueue_selectionStaysOnFailedShare_viaFakeNetwork`.
- Abgeschlossener Einzel-Refresh (`onRefreshShare()`, kein "Alle
  aktualisieren"): Selektion bleibt auf der aktualisierten Aktie stehen,
  `selectFirstShareRow()` wird nicht aufgerufen (ergänzt 20.07.2026, bis
  dahin als einziger der vier Grid-Selektions-Punkte noch offen):
  `test_onRefreshShare_completed_selectionStaysOnUpdatedShare_viaFakeNetwork`.

@note **Grid-Selektions-Testplan vollständig (20.07.2026):** Mit dem letzten
der vier oben genannten Tests ist der ursprünglich zurückgestellte
Refresh-Flow-Selektions-Testplan (siehe "Grid-Selektion folgt dem Refresh"
oben) komplett abgedeckt. Es gibt aktuell keine offenen Punkte mehr zur
Grid-Selektion beim Refresh.

---

## Konventionen

### Modale Start-Dialoge sind in Tests abgeschaltet (04.09.2026)

`MainWindow` zeigt beim Start bis zu drei modale Hinweise: fehlende
Tageswert-Historie, Befunde der Split-Prüfung, und seit 1.21.0 ein fehlender
PDF-Wandler. Jeder davon würde ein Testziel an einem `exec()` festhalten, auf
das niemand klickt — der Lauf endet dann im Zeitablauf statt in einem
Fehlschlag.

Abgeschaltet werden sie über einen prozessweiten Schalter, dessen Vorgabe AUS
ist:

@code{.cpp}
MainWindow::setStartupDialogsEnabled(true);   // nur in main.cpp
@endcode

@note Testziele müssen dafür nichts tun, auch neu angelegte nicht. Genau
deshalb ist die Vorgabe AUS und nicht AN: vergisst jemand die Zeile in
`main.cpp`, fehlt ein Dialog — ärgerlich, aber sofort sichtbar. Wäre es
andersherum und ein Testziel vergäße das Abschalten, hinge die CI an einem
Klick.

@note Vorher setzte allein der Test-Konstruktor mit dem
`QNetworkAccessManager` das Kennzeichen `m_showStartupWarnings` auf `false`.
`tst_mainwindow` benutzt aber 36-mal den Produktivkonstruktor. Dass die
beiden älteren Hinweise trotzdem nie gestört haben, lag daran, dass ihr Text
in diesen Tests leer bleibt und die Methoden vorher aussteigen — kein Schutz,
sondern Zufall. Der PDF-Wandler-Dialog hat das sichtbar gemacht, weil er
diese Ausstiegsbedingung nicht hat.

@note Wer einen neuen modalen Start-Hinweis ergänzt, hängt ihn hinter
`m_showStartupWarnings` und verzögert ihn per `QTimer::singleShot(0, …)`,
damit er nicht vor einem noch leeren Hauptfenster erscheint.

### Testmethoden-Benennung
```
test_<was>_<erwartetes Ergebnis>

Beispiele:
  test_modelBuyEdit_addBuy_success
  test_viewBuyEdit_setFieldOk_date_parsesDotFormat
  test_presenterBuyEdit_onSave_emptyDepotNumber_showsError
```

### Assertions
| Makro | Verwendung |
|-------|------------|
| `QCOMPARE(actual, expected)` | Wertvergleich |
| `QVERIFY(condition)` | Boolesche Bedingung |

### Häufige Fehlerquellen

`AppSettings::instance().load(...)` mit leerem Pfad oder dem echten
`AppStartup::settingsPath()` in `cleanupTestCase()`, "um die echte
settings.ini für den nächsten Lauf wiederherzustellen" — **falsche
Absicherung, tut das Gegenteil** (gemeldet und behoben 19.07.2026, siehe
`tst_mainwindow.cpp`/`tst_appstartup.cpp`). `AppSettings` ist ein
prozesslokaler Singleton; er stirbt mit dem Testprozess, ein "Zurücksetzen"
ist dafür nicht nötig. Enthält ein Testbinary aber — wie `tst_mainwindow` —
mehrere `QObject`-Testklassen, die im selben Prozess sequenziell laufen
(eigene `main()` mit mehreren `QTest::qExec()`-Aufrufen statt `QTEST_MAIN`),
leitet ein solcher Reset den Singleton auf die **echte** `settings.ini` um —
jeder `setXxx()`-Aufruf einer später laufenden Testklasse landet dann direkt
in der echten Konfigurationsdatei des Benutzers (Portfolio-Pfad,
Dokument-Root, ...) statt in einer Sandbox. Regel: `cleanupTestCase()`
schließt höchstens die Datenbank — AppSettings nie mit einem "echten" Pfad
neu laden. Jede Testklasse, die `AppSettings`-Werte setzt, muss außerdem
ihr **eigenes** `loadSandboxedSettings()` (eigene `QTemporaryDir`-INI) in
`initTestCase()`/`init()` aufrufen, statt sich auf den Zustand einer
vorher gelaufenen Klasse im selben Prozess zu verlassen.

`QSqlDatabase::database()` ohne Argument — gibt die Default-Verbindung zurück, die im
Projekt nicht existiert. Immer `QSqlDatabase::database(Database::connectionName())` verwenden.

Presenter vor `setupUi()` erstellt — führt zu Absturz. Immer erst `setupUi()`, dann
Presenter anlegen.

Fehlende Quelldateien in `tst_mainwindow` — jede neue Form muss in
`tests/forms/CMakeLists.txt` mit allen `.cpp`-Dateien und ihrem Verzeichnis in
`target_include_directories` eingetragen werden. Symptom: vtable-Linker-Fehler.

`AUTOMOC ON` fehlt — `Q_OBJECT`-Klassen in Unterverzeichnissen werden nicht
verarbeitet. Symptom: vtable-Linker-Fehler.

@note In der Praxis tritt dieses Symptom im Projekt aktuell nicht auf: Die
Root-`CMakeLists.txt` ruft `qt_standard_project_setup()` auf, bevor irgendein
`add_subdirectory()` folgt. Das setzt `CMAKE_AUTOMOC` (und `CMAKE_AUTOUIC`)
projektweit auf `ON` und vererbt sich an alle danach definierten Targets —
auch ohne expliziten Eintrag pro Target. Trotzdem setzt jedes Target im
Projekt (Stand 07.07.2026) zusätzlich `set_target_properties(<target>
PROPERTIES AUTOMOC ON)` explizit, rein defensiv/dokumentierend: falls die
Reihenfolge in der Root-`CMakeLists.txt` sich künftig ändert oder ein Target
isoliert in ein anderes Projekt übernommen wird, bleibt das Verhalten
nachvollziehbar statt implizit vom globalen Default abhängig.

`ViewBuyEdit`/`ViewShareEdit` brauchen `DocumentsConfig*` — Konstruktoren verlangen
einen gültigen (oder `nullptr`-) Zeiger. In Tests kann `nullptr` übergeben werden
wenn keine Parsing-Funktionalität getestet wird.

`populateOverview`-Tests: Data-Table abrufen — per `dataTableFromContainer(container)`
(Hilfsmethode in `TestMainWindow`), nicht per `findChild<QTableWidget*>()`. Jeder Container
enthält zwei QTableWidgets (data + footer); `findChild` liefert das erste, was zufällig
korrekt ist, aber `property("dataTable")` ist zuverlässiger.

`populateOverview`-Tests: Dokument-Icon — das Icon wird per `setCellWidget` als
`QLabel` gesetzt, nicht per `QTableWidgetItem::setIcon`. Deshalb muss in Tests
`tbl->cellWidget(row, 5)` geprueft werden, nicht `tbl->item(row, 5)->icon()`.

`QVERIFY(ptr != nullptr)` reicht dem Clang Static Analyzer nicht — er modelliert
`QVERIFY` als normalen Funktionsaufruf, der zurückkehren kann. Der Analyzer hält den Zeiger
danach weiterhin für potenziell null und meldet `core.CallAndMessage`. Abhilfe:
`if (!ptr) QFAIL("...")` — das ist für den Analyzer transparent als echter Return-Guard.
Beispiel: `if (!tabs) QFAIL("QTabWidget not found");` statt `QVERIFY(tabs != nullptr);`.

Live-Validierungsaufrufe
übergeben immer einen leeren Value. Das ist gewollt: nur der Parser darf Widget-Inhalte
per `setFieldOk` setzen. Tests die prüfen ob Widget-Text nach Validierung erhalten bleibt,
müssen den Text vor dem `setFieldOk`-Aufruf setzen.

---

## Abhängigkeiten

| Paket | Zweck |
|-------|-------|
| `Qt6::Test` | Qt Test Framework |
| `Qt6::Sql` | SQLite-Datenbankzugriff |
| `Qt6::Widgets` | Widget-Tests |
| `Qt6::Charts` | `tst_mainwindow` (kompiliert `ViewShareDetails.cpp` → `ViewChart.h`) |
| `Logger` (statisch) | Logger-Lib |
| `Parser` (statisch) | Parser-Lib |
| `Database` (statisch) | Database-Lib — wird gelinkt, nicht direkt eingebunden |

CMake-Integration (`tests/forms/CMakeLists.txt`):
```cmake
find_package(Qt6 REQUIRED COMPONENTS Test Sql Widgets Multimedia)

qt_add_executable(tst_mainwindow tst_mainwindow.cpp
    ../../app/forms/MainForm/MainWindow.cpp
    ../../app/forms/ShareAddForm/ModelShareAdd.cpp
    ../../app/forms/ShareAddForm/PresenterShareAdd.cpp
    ../../app/forms/ShareAddForm/ViewShareAdd.cpp
    ../../app/forms/ShareEditForm/ModelShareEdit.cpp
    ../../app/forms/ShareEditForm/PresenterShareEdit.cpp
    ../../app/forms/ShareEditForm/ViewShareEdit.cpp
    ../../app/forms/BuysForm/ModelBuyEdit.cpp
    ../../app/forms/BuysForm/PresenterBuyEdit.cpp
    ../../app/forms/BuysForm/ViewBuyEdit.cpp
    ../../app/forms/SalesForm/ModelSaleEdit.cpp
    ../../app/forms/SalesForm/PresenterSaleEdit.cpp
    ../../app/forms/SalesForm/ViewSaleEdit.cpp
    ../../app/forms/DividendForm/ModelDividendEdit.cpp
    ../../app/forms/DividendForm/PresenterDividendEdit.cpp
    ../../app/forms/DividendForm/ViewDividendEdit.cpp
    ../../app/forms/BrokeragesForm/ModelBrokerageEdit.cpp
    ../../app/forms/BrokeragesForm/PresenterBrokerageEdit.cpp
    ../../app/forms/BrokeragesForm/ViewBrokerageEdit.cpp
    ../../app/forms/OwnMessageBoxForm/OwnMessageBox.cpp
    ../../app/forms/BackupProgressForm/BackupWorker.cpp
    ../../app/forms/BackupProgressForm/BackupProgressDialog.cpp
    ../../app/utils/ShareCalculator.cpp
    # ... Repositories, Models, Config, AppStartup, IconProvider
)

target_include_directories(tst_mainwindow
    PRIVATE ../../app
            ../../app/forms/ShareEditForm
            ../../app/forms/BuysForm
            ../../app/forms/SalesForm
            ../../app/forms/DividendForm
            ../../app/forms/BrokeragesForm
            ../../app/forms/OwnMessageBoxForm
            ../../app/forms/BackupProgressForm
            # ...
)

set_target_properties(tst_mainwindow PROPERTIES
    AUTOMOC ON
    AUTORCC ON
)

target_link_libraries(tst_mainwindow
    PRIVATE Qt6::Test Qt6::Sql Qt6::Widgets Qt6::Multimedia Database Logger Parser
)

add_test(NAME tst_mainwindow COMMAND tst_mainwindow)

# BuysForm-Quellen bleiben im tst_mainwindow-Target (Compile-Dep. via ViewShareEdit).
# Die eigentlichen BuysForm-Tests laufen in tst_buysform:

qt_add_executable(tst_buysform tst_buysform.cpp
    ../../app/forms/BuysForm/ModelBuyEdit.cpp
    ../../app/forms/BuysForm/PresenterBuyEdit.cpp
    ../../app/forms/BuysForm/ViewBuyEdit.cpp
    ../../app/forms/OwnMessageBoxForm/OwnMessageBox.cpp
    ../../app/config/AppSettings.cpp
    ../../app/config/DocumentsConfig.cpp
    ../../app/IconProvider.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/BrokerageObject.cpp
    ../../app/repositories/BuyRepository.cpp
    ../../app/repositories/BrokerageRepository.cpp
    ../../app/repositories/ShareRepository.cpp
    # ...
)

target_link_libraries(tst_buysform
    PRIVATE Qt6::Test Qt6::Sql Qt6::Widgets Database Logger Parser
)

add_test(NAME tst_buysform COMMAND tst_buysform)

# Dasselbe Muster für DividendForm (ausgelagert 22.08.2026). Zusätzlich zur
# tst_buysform-Liste: DailyValuesRepository/DailyValuesObject (Kurs am Zahltag)
# und DividendVolumeChecker (Stückzahl-Plausibilität am Ex-Tag).

qt_add_executable(tst_dividendform tst_dividendform.cpp
    ../../app/forms/DividendForm/ModelDividendEdit.cpp
    ../../app/forms/DividendForm/PresenterDividendEdit.cpp
    ../../app/forms/DividendForm/ViewDividendEdit.cpp
    ../../app/widgets/OverviewTabWidget.cpp
    ../../app/forms/OwnMessageBoxForm/OwnMessageBox.cpp
    ../../app/repositories/DailyValuesRepository.cpp
    ../../app/models/DailyValuesObject.cpp
    ../../app/utils/DividendVolumeChecker.cpp
    # ... übrige Repositories, Models, Config, IconProvider wie tst_buysform
)

target_link_libraries(tst_dividendform
    PRIVATE Qt6::Test Qt6::Sql Qt6::Widgets Database Logger Parser
)

add_test(NAME tst_dividendform COMMAND tst_dividendform)

# ViewShareEdit zieht alle vier Sub-Form-Trios als Compile-Abhängigkeit rein:

qt_add_executable(tst_shareeditform tst_shareeditform.cpp
    ../../app/forms/ShareEditForm/ModelShareEdit.cpp
    ../../app/forms/ShareEditForm/PresenterShareEdit.cpp
    ../../app/forms/ShareEditForm/ViewShareEdit.cpp
    ../../app/forms/BuysForm/ModelBuyEdit.cpp
    ../../app/forms/BuysForm/PresenterBuyEdit.cpp
    ../../app/forms/BuysForm/ViewBuyEdit.cpp
    ../../app/forms/SalesForm/ModelSaleEdit.cpp
    ../../app/forms/SalesForm/PresenterSaleEdit.cpp
    ../../app/forms/SalesForm/ViewSaleEdit.cpp
    ../../app/forms/DividendForm/ModelDividendEdit.cpp
    ../../app/forms/DividendForm/PresenterDividendEdit.cpp
    ../../app/forms/DividendForm/ViewDividendEdit.cpp
    ../../app/forms/BrokeragesForm/ModelBrokerageEdit.cpp
    ../../app/forms/BrokeragesForm/PresenterBrokerageEdit.cpp
    ../../app/forms/BrokeragesForm/ViewBrokerageEdit.cpp
    ../../app/forms/OwnMessageBoxForm/OwnMessageBox.cpp
    # ... Repositories, Models, Config, IconProvider
)

target_link_libraries(tst_shareeditform
    PRIVATE Qt6::Test Qt6::Sql Qt6::Widgets Qt6::Multimedia Database Logger Parser
)

add_test(NAME tst_shareeditform COMMAND tst_shareeditform)

# Auslagerung 26.08.2026 — BrokeragesForm und ShareAddForm. Beide Ziele
# brauchen KEIN MainWindow.cpp: keiner ihrer Tests konstruiert ein
# MainWindow. Quellenliste deshalb wie bei tst_buysform zugeschnitten,
# ShareAddForm zusaetzlich mit WebSitesConfig.cpp (der Dialog bietet die
# hinterlegten Kursseiten zur Auswahl an).

qt_add_executable(tst_brokeragesform tst_brokeragesform.cpp
    ../../app/forms/BrokeragesForm/ModelBrokerageEdit.cpp
    ../../app/forms/BrokeragesForm/PresenterBrokerageEdit.cpp
    ../../app/forms/BrokeragesForm/ViewBrokerageEdit.cpp
    ../../app/widgets/OverviewTabWidget.cpp
    ../../app/forms/OwnMessageBoxForm/OwnMessageBox.cpp
    # ... Repositories, Models, Config, IconProvider wie tst_buysform
)

add_test(NAME tst_brokeragesform COMMAND tst_brokeragesform)

qt_add_executable(tst_shareaddform tst_shareaddform.cpp
    ../../app/forms/ShareAddForm/ModelShareAdd.cpp
    ../../app/forms/ShareAddForm/PresenterShareAdd.cpp
    ../../app/forms/ShareAddForm/ViewShareAdd.cpp
    ../../app/config/WebSitesConfig.cpp
    # ... Repositories, Models, Config, IconProvider wie tst_buysform
)

add_test(NAME tst_shareaddform COMMAND tst_shareaddform)

# tests/config/CMakeLists.txt — schlankstes Form-freies Ziel: kein
# Qt6::Widgets, laeuft mit QCoreApplication.

qt_add_executable(tst_appsettings tst_appsettings.cpp
    ../../app/config/AppSettings.cpp
)

target_link_libraries(tst_appsettings
    PRIVATE Qt6::Test Qt6::Core Qt6::Gui Qt6::Sql Database
)

add_test(NAME tst_appsettings COMMAND tst_appsettings)
```

### Tooltip-Texte als Pruefgegenstand (27.08.2026)

`test_viewBuyEdit_setFieldOk_unparsableDate_marksFieldAsError()` zaehlt die
Fehlersymbole ueber ihren Tooltip, weil `m_fieldStates` privat ist. Dieser
Umweg ist am Tooltip-Umbau zerbrochen: `setFieldError()` bekommt seither den
verworfenen Rohwert und zeigt ihn an (`Nicht verwertbar: "..."`), der
allgemeine Text `Ungültige oder fehlende Eingabe` steht nur noch bei den
Aufrufen aus der Live-Validierung. Der Test zaehlte also weiter den alten
Text und fand null.

Er prueft jetzt auf `Nicht verwertbar:` und zusaetzlich den Rueckgabewert von
`setFieldOk()`. Ein zweiter Test
(`test_viewBuyEdit_setFieldError_tooltipNamesRejectedRawValue`) haelt fest,
dass der Rohwert selbst im Tooltip auftaucht - das ist die Auskunft, die die
Statuszeile seit der Umstellung auf "uebernommen statt gefunden" nicht mehr
gibt.

@note Wer einen Anzeigetext aendert, muss die Tests durchsuchen, die ihn als
Erkennungsmerkmal benutzen. Ein Zaehler ueber Tooltips schlaegt nicht fehl,
wenn der Text sich aendert - er zaehlt einfach null, und das sieht aus wie
"die Funktion tut nichts mehr". Hier war es genau umgekehrt: die Funktion tat
mehr als vorher.

---

### Unbekannte Depotnummer: was sich in den Tests geaendert hat (27.08.2026)

Seit `setFieldOk()` eine Depotnummer abweist, die nicht in der Auswahlliste
steht, sind zwei Sorten bestehender Tests betroffen.

Erstens Tests, die das alte Verhalten festschrieben.
`test_viewDividendEdit_setFieldOk_depotNumber_selectsUnknownValue` pruefte
woertlich, dass eine unbekannte Depotnummer trotzdem ankommt. Er heisst jetzt
`..._unknownIsRejected` und prueft das Gegenteil; ein zweiter Test
(`..._unknownMarksFieldAsMissing`) haelt die Kehrseite fest, dass das Feld
danach eine fehlende Pflichtangabe bleibt und das Speichern blockiert.

Zweitens Tests, die eine Depotnummer nur als Mittel zum Zweck setzten, um ein
Formular vollstaendig zu fuellen — etwa
`test_viewDividendEdit_hasMissingRequiredFields_falseAfterAllSet` und sein
Gegenstueck in `tst_salesform`. Sie bauen den Dialog mit `nullptr` statt einer
geladenen `DocumentsConfig`, die Auswahlliste ist also leer, und die
Depotnummer wurde stillschweigend angenommen. Sie legen den Eintrag jetzt
direkt an:

```cpp
for (auto* combo : dlg.findChildren<QComboBox*>()) {
    const int before = combo->currentIndex();
    combo->addItem(QStringLiteral("Testdepot"), QStringLiteral("DE123456789"));
    combo->setCurrentIndex(combo->count() - 1);
    if (dlg.depotNumber() == QStringLiteral("DE123456789"))
        break;                       // richtige Combobox gefunden
    combo->removeItem(combo->count() - 1);
    combo->setCurrentIndex(before);
}
QCOMPARE(dlg.depotNumber(), QStringLiteral("DE123456789"));
```

@note Welche der Comboboxen die Depot-Auswahl ist, wird bewusst nicht ueber
`objectName()` oder die Zahl der Eintraege geraten — beides waere eine stille
Annahme, die beim naechsten Umbau der Maske kippt, ohne dass der Test es
sagt. Stattdessen wandert der Eintrag reihum durch alle Comboboxen, und der
oeffentliche Lesezugriff `depotNumber()` entscheidet, wann die richtige
getroffen ist. Der abschliessende `QCOMPARE` faengt den Fall ab, dass keine
passt.

@note Tests, die mit einer echten `DocumentsConfig` arbeiten und ihre
Depotnummer aus `itemData()` der Combobox holen — etwa
`test_viewBuyEdit_setFieldOk_depotNumber_matchesByItemData` — waren nicht
betroffen: sie verwenden von vornherein einen konfigurierten Wert.

---

### Unbekannte Depotnummer beim Laden (18.09.2026)

Gegenstück zum Abschnitt oben: dort ging es um `setFieldOk()` beim Einlesen
eines Belegs, hier um `loadBuy()`/`loadSale()`/`loadDividend()` beim Laden
eines gespeicherten Datensatzes (siehe ARCHITECTURE.md, "Unbekannte
Depotnummern fallen beim Laden nicht auf"). Die drei Testdateien teilen sich
dafür drei kleine Hilfen vor der Testklasse: `addTestDepot()` legt ein
gültiges Depot nach dem Reihum-Muster oben an, `depotComboShowingUnknown()`
findet die Combobox am Hinweistext, `unknownDepotEntries()` zählt
Hinweis-Einträge über `DepotComboSelection::UnknownValueRole`.

Die Tests im Einzelnen:

| Test | Prüft |
| ---- | ----- |
| `test_viewBuyEdit_loadBuy_unknownDepot_visibleButBlocksSave` | Unbekannte Nummer bleibt sichtbar, `depotNumber()` ist leer, Pflichtfeld fehlt |
| `test_viewBuyEdit_loadBuy_unknownDepot_noAccumulation_clearedByClearForm` | Mehrfaches Laden hinterlässt genau einen Hinweis-Eintrag; `clearForm()` entfernt ihn |
| `test_viewBuyEdit_loadBuy_knownDepot_afterUnknown_selectsAndRemovesHint` | Laden eines bekannten Depots wählt es aus und entfernt den Hinweis |
| `test_viewBuyEdit_loadBuy_emptyDepot_selectsPlaceholder` | Leere Nummer wählt den Platzhalter, statt die vorige Auswahl stehen zu lassen |
| `test_viewSaleEdit_loadSale_unknownDepot_visibleButBlocksSave` | Wie beim Kauf, mit dem Altformat "8006189848 - ING diba" als Wert |
| `test_viewSaleEdit_loadSale_unknownDepot_noAccumulation_clearedByClearForm` | Wie beim Kauf |
| `test_viewSaleEdit_loadSale_knownDepot_afterUnknown_selectsAndRemovesHint` | Wie beim Kauf |
| `test_viewDividendEdit_loadDividend_unknownDepot_visibleButBlocksSave` | Wie beim Kauf, zusätzlich `clearForm()` |
| `test_viewDividendEdit_loadDividend_unknownDepot_noAccumulation` | Drei unbekannte Depots nacheinander: ein Hinweis-Eintrag, der letzte Wert |
| `test_presenterDividendEdit_onSave_noBuyConsidered_messageNamesOtherDepots` | Meldung nennt die Depots, unter denen die Käufe liegen, auch "(ohne Depotnummer)" |
| `test_presenterDividendEdit_onSave_noBuyConsidered_messageNamesBuysAfterExDate` | Meldung nennt Käufe am oder nach dem Ex-Tag (Kauf seit v1.41.1 einen Tag NACH dem Ex-Tag, weil ein Kauf genau am Ex-Tag über die zweite Stufe passt) |
| `test_presenterDividendEdit_onSave_buyOnExDateExplainsDifference_saves` | Zweite Stufe (v1.41.1), Nessies Fall: Kauf am Ex-Tag erklärt die Differenz → Speichern |
| `test_presenterDividendEdit_onSave_buyOnExDateDoesNotExplain_messageNamesIt` | Kauf am Ex-Tag erklärt die Differenz nicht → blockiert, Meldung nennt den Kauf am Ex-Tag mit 0,84566 Stk. |
| `test_presenterDividendEdit_onSave_someBuysConsidered_noDiagnosis` | Mindestens ein Kauf mitgezählt: kein Hinweis auf andere Depots |

@note `test_viewDividendEdit_loadDividend_withExDateAndDepotNumber_populatesFields`
hat das alte Verhalten stillschweigend vorausgesetzt: der Dialog lief mit
`nullptr` statt `DocumentsConfig`, die Nummer "DE123456789" wurde beim Laden
einfach übernommen. Der Test legt das Depot jetzt vorher über
`addTestDepot()` an — dieselbe Sorte Anpassung wie am 27.08.2026.

---

### Sichtbarkeit zugunsten der Testbarkeit

`populateFromResult()` ist in allen vier Parse-Presentern (`PresenterShareAdd`,
`PresenterBuyEdit`, `PresenterSaleEdit`, `PresenterDividendEdit`) seit dem
27.08.2026 `public` statt `private`.

Der Grund ist derselbe, aus dem auch statische Helfer im Projekt `public` sind:
ohne direkten Zugriff bliebe die Methode ungetestet. Sie ist kein Slot,
`QMetaObject::invokeMethod` kommt also nicht heran, und der einzige andere Weg
- `onDocumentSelected()` mit einem echten PDF - braucht `pdftotext` auf dem
Runner und macht aus einem Zaehl-Test einen Integrationstest mit Datei-Fixture.

@note Der Stub-View bekommt fuer diese Tests drei Aufzeichnungsfelder, die er
vorher verwarf: `failingFields` (laesst gezielt ein Feld scheitern),
`lastProgressText` und `lastStatusIcon`. Ohne den Schalter waere der
false-Zweig in `populateFromResult()` von keinem Test erreichbar; ohne die
beiden anderen liesse sich "Analyse OK - 5/5 Pflicht" nicht von "Analyse
fehlgeschlagen - 4/5 Pflicht" unterscheiden.

@note Die Statuszeile wird in allen vier Presentern ueber
`QTimer::singleShot(0, ...)` gesetzt. Die Tests pruefen sie mit
`QTRY_COMPARE`, nicht mit `QCOMPARE` nach einem einzelnen
`QCoreApplication::processEvents()`. Ein Durchlauf reicht nicht zuverlaessig:
liegen noch Aufraeum-Ereignisse eines frueheren Tests in der Schlange - etwa
der `pdftotext`-Prozess aus einem Dokument-Test -, wird der Nullzeit-Timer
erst beim naechsten Durchlauf zugestellt, und den gibt es nicht, weil mit dem
Presenter als Kontextobjekt der Timer am Ende des Tests stirbt. Genau so ist
`test_presenterShareAdd_populateFromResult_allFieldsTaken_reportsOk` beim
ersten Lauf fehlgeschlagen (27.08.2026).

@note `QTRY_COMPARE` ist hier kein Rueckfall auf zeitabhaengiges Warten: es
endet, sobald die Bedingung zutrifft, und die Zeitschranke greift nur im
Fehlerfall. Das unterscheidet es von einem `qWait()` mit geratener Wartezeit,
das im Projekt weiterhin gemieden wird.

@note Die Ursache ist seit dem 27.08.2026 behoben — der `pdftotext`-Prozess
bleibt nicht mehr zurueck (siehe ARCHITECTURE.md, "Zurueckbleibender
pdftotext-Prozess"). `QTRY_COMPARE` bleibt hier trotzdem stehen: die Pruefung
ist unabhaengig von der Ursache die robustere, und zurueckzubauen waere ein
Risiko ohne Gewinn.

| Test (je Formular zweimal) | Prueft |
| --- | --- |
| `test_presenter*_populateFromResult_allFieldsTaken_reportsOk` | Alle Pflichtwerte uebernommen: Symbol 0 (SearchOk), Text "Analyse OK", volle Pflichtzahl |
| `test_presenter*_populateFromResult_rejectedRequiredField_reportsFailed` | Ein Pflichtfeld von der View verworfen: Symbol 1 (SearchFailed), Text "Analyse fehlgeschlagen", Pflichtzahl um eins niedriger |

Die Pflichtzahl ist je Formular verschieden: fuenf bei Kauf, Verkauf und
Dividende, acht bei "Aktie hinzufuegen" - dort sind WKN, ISIN und Name
zusaetzlich Pflicht. `PresenterShareAdd` hat als einziger keinen WKN-/ISIN-
Waechter am Anfang von `populateFromResult()`: der Dialog legt die Aktie erst
an, es gibt noch keine, gegen die sich pruefen liesse.

---

### Auslagerung der Form-Tests — Helfer werden dupliziert, nicht geteilt

Jede Auslagerung aus `tst_mainwindow.cpp` bringt dieselbe Frage mit: die
neuen Ziele brauchen `openMemoryDb()`, `loadSandboxedSettings()`,
`insertTestShare()` und Verwandte, die in `TestMainWindow` schon existieren.
Sie werden bewusst kopiert statt in einen gemeinsamen Test-Header gezogen.

Ein geteilter Header koppelt jedes Test-Target an jede Aenderung eines
anderen: wer den Seeding-Helfer fuer einen neuen Fall in `tst_salesform`
anpasst, baut damit ungewollt `tst_mainwindow`, `tst_buysform` und alle
uebrigen um. Der Preis der Kopie ist Redundanz an genau einer, gut sichtbaren
Stelle je Datei — der Preis der Kopplung waere ein schwer zu ueberblickendes
Fehlerbild ueber siebzehn Executables.

Wo ein Name bereits vergeben ist, bekommt der Zuwanderer einen eigenen: in
`tst_shareeditform` heissen die aus `tst_mainwindow` uebernommenen Helfer
`insertFixedTestShare()` und `insertTestBuyForShare()`, weil das dortige
`insertTestShare(wkn, name)` eine andere Semantik hat (zufaellige GUID, DB
muss bereits offen sein).

---

### Auslagerung einer Testklasse: Vorgehen und Prüfungen (22.08.2026)

Fünfmal so gelaufen (Buys, Dividend, Sales, OwnMessageBox, Backup) und jedes
Mal bis zur grünen Pipeline durchgezogen. Gilt für jede weitere Testklasse,
die ein eigenes Ziel bekommt. Hintergrund und Einzelfälle stehen in
ARCHITECTURE.md, "tst_mainwindow.cpp in eigene Testdateien aufteilen".

1. Grenzen im Original bestimmen: die Klasse, ihre Stubs und die nur von ihr
   benutzten Dateihelfer. Gegenprobe in beide Richtungen — werden diese
   Stubs und Helfer außerhalb des Klassenblocks benutzt, und benutzt der
   Block fremde Stubs? Beides muss null ergeben, sonst ist der Schnitt nicht
   sauber. Auch "keine eigenen Stubs" ist ein Ergebnis dieses Schritts, kein
   Grund, ihn auszulassen.
2. Blockweise kopieren, nie nachbauen. Der teuerste Fehler der
   SalesForm-Auslagerung war ein von Hand geschriebener statt kopierter Stub:
   abweichende Signaturen, rund 40 Compilerfehler.
3. Aus der Ursprungsdatei entfernen: Klassenblock, Stubs, verwaiste Helfer
   und den `QTest::qExec`-Aufruf im gemeinsamen `main()`.
4. CMake-Quellenliste von einem Vorbild mit passender Abhängigkeitstiefe
   ableiten. Die meisten Formulare brauchen nur ihr MVP-Trio plus
   Repositories; wer ein echtes `MainWindow` konstruiert (`tst_backupform`),
   braucht praktisch die Quellenliste von `tst_mainwindow`.
5. Doku nachziehen: ARCHITECTURE.md (Abhängigkeitsblock unter
   "Build-Struktur", Zählung, Querverweise), hier Startbefehl, Zählung und
   Abschnitt der Form — vorher prüfen, ob es den Abschnitt schon gibt —,
   CHANGELOG.md unter "Unreleased". Schon veröffentlichte Einträge, auch
   frühere "Unreleased"-Einträge derselben Kette, bleiben unverändert.
6. Erst nach lokalem Build, Testlauf und grüner Pipeline gilt die
   Auslagerung als abgeschlossen.

Zwei Prüfungen haben Fehler schon vor dem ersten Build gefunden:

- Testmethoden-Bilanz: verbleibende plus ausgelagerte Testmethoden ergeben
  genau die Zahl vor der Auslagerung.
- Include-Abschluss der Quellenliste: für jede gelistete `.cpp` die
  `#include "…"` rekursiv auflösen; gibt es zu einem Header eine `.cpp` im
  `app/`-Baum, muss sie in der Liste stehen (`app/core/Database.cpp`
  ausgenommen, sie kommt aus der Bibliothek `Database`). Ein kleines Skript
  ist dafür zuverlässiger als der Blick von Hand.

@note Stolperstellen: `DividendRepository` gehört in jedes Ziel, das
`DocumentRootMigrator.cpp` übersetzt, weil `collectAllDocuments()` die Belege
aller Buchungsarten sammelt. `QLocale::setDefault(QLocale::German)` muss vor
der `QApplication` ins eigene `main()`, sobald formatierte Beträge verglichen
werden oder ein `MainWindow` entsteht; reine Vergleiche fester Texte kommen
mit `QTEST_MAIN` aus. `Version.h` und `${CMAKE_BINARY_DIR}/app` braucht nur
der Versionstest des Fenstertitels in `TestMainWindow`.

---

### tests/xml-importer/ — XML-Importer Unit-/Integrationstests

@note `tools/xml-importer` ist ein eigenständiges Console-Tool (kein Teil des
`SharePortfolioManager`-Targets), das dieselben Models/Repositories der
Hauptanwendung wiederverwendet. Die Tests spiegeln das: `tst_xmlportfolioparser`
prüft den reinen XML-Parser ohne DB, `tst_portfoliovalidator` (neu, 05.07.2026)
prüft die Vorab-Validierung isoliert vom eigentlichen Import, `tst_portfolioimporter`
folgt exakt dem Muster aus `tests/repositories/` (In-Memory-SQLite via `:memory:`).

#### tst_xmlportfolioparser

Executable: `tst_xmlportfolioparser`
Klasse unter Test: `XmlPortfolioParser` (reines XML → Struct-Mapping, keine DB)

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_parse_minimalShare_readsBasicAttributesAndFields` | Ein `<Share>` mit allen Basis-Feldern | WKN/ISIN/Name/Update, Datumsfelder, `MarketValue`/`DailyValues`-Parsing-Attribute korrekt extrahiert, `parseWarnings` leer |
| `test_parse_marketValueWebSite_doubleEscapedAmpersand_isAutoCorrected` | `MarketValue@WebSite` mit `&amp;amp;` in der Quelle (Regressionstest Nvidia, gemeldet 05.07.2026) | Literales `&amp;` im Rohwert wird zu `&` korrigiert, genau eine Warnung mit Feldbezeichner "MarketValue.WebSite" |
| `test_parse_dailyValuesWebSite_doubleEscapedAmpersand_isAutoCorrected` | `DailyValues@WebSite` mit `&amp;amp;` in der Quelle (Regressionstest Wacker Chemie, gemeldet 05.07.2026) | Analog korrigiert, Warnung mit Feldbezeichner "DailyValues.WebSite" |
| `test_parse_detailsWebSite_doubleEscapedAmpersand_isAutoCorrected` | `<DetailsWebSite>` mit `&amp;amp;` in der Quelle | Analog korrigiert, Warnung mit Feldbezeichner "DetailsWebSite" (vorsorglich abgedeckt, kein bekannter Realfall) |
| `test_parse_marketValuePluralTag_isReportedAsErrorNotImported` | `<MarketValues>` (Plural) statt `<MarketValue>` (Singular) in der Quelle (Regressionstest Wacker Chemie, gemeldet 05.07.2026) | Wird NICHT übernommen (`marketValueWebSite`/`marketValueParsing` bleiben leer), stattdessen genau ein Eintrag in `parseErrors` |
| `test_parse_marketValuePluralTag_doesNotSuppressOtherFieldWarnings` | Plural-Tag bei `MarketValue` (→ `parseErrors`) **und** doppelt-escaptes Ampersand bei `DailyValues` (→ `parseWarnings`) gleichzeitig (Regressionstest Nvidia, Originalwerte aus dem Report vom 05.07.2026) | Beide Erkennungen laufen unabhängig voneinander an unterschiedlichen Feldern, ohne sich gegenseitig zu beeinflussen |
| `test_parse_singleEscapedAmpersand_isLeftUnchanged_noWarning` | Korrekt einfach escapte URL, Kontrollfall (analog BMW.DE aus demselben Bestand) | Wert unverändert nach dem Unescape, `parseWarnings` bleibt leer — kein Fehlalarm |
| `test_parse_buysSalesBrokerages_mapsAttributesCorrectly` | Ein Buy + eine Sale mit `UsedBuys` + zwei Brokerages | Anzahl je Kategorie, `UsedBuy.buyGuid`/`brokerage`, `Brokerage.buyPart`/`salePart`/`guidBuySale` |
| `test_parse_dividendWithForeignCurrency_setsFcFields` | Eine Dividende mit `<ForeignCurrency>`, eine ohne | `hasForeignCurrency`, `fc.enabled`, `fc.exchangeRatio`, `fc.currency` nur bei vorhandenem Element gesetzt |
| `test_parse_dailyValuesEntries_mapsAttributesCorrectly` | Zwei `<Entry D/C/O/T/B/V>` | Korrektes Mapping der Kurzattribute auf `date/close/open/top/bottom/volume` |
| `test_parse_multipleShares_areAllCollected` | Zwei `<Share>`-Blöcke in einem `<Portfolio>` | `portfolio.shares.size() == 2`, Reihenfolge erhalten |
| `test_parse_missingRootElement_fails` | XML ohne `<Portfolio>`-Wurzel | `parse()` liefert `false`, Fehlermeldung nicht leer |
| `test_parse_fileNotFound_fails` | Nicht existierender Pfad | `parse()` liefert `false`, Fehlermeldung nicht leer |
| `test_parse_malformedXml_fails` | Nicht geschlossenes `<Share>`-Tag | `parse()` liefert `false` (QXmlStreamReader-Fehler) |

#### tst_portfolioimporter

Executable: `tst_portfolioimporter`
Klasse unter Test: `PortfolioImporter` (gegen In-Memory-SQLite `:memory:`)

@note Da `importBuys()`/`importSales()`/`importBrokerages()`/... privat sind,
laufen alle Tests über den einzigen öffentlichen Einstiegspunkt
`importPortfolio()` — das sind bewusst Integrations- statt Einzelmethodentests.
Seit 05.07.2026 gibt `importPortfolio()` `bool` zurück (siehe
`PortfolioValidator` weiter unten); alle Tests prüfen diesen Rückgabewert
explizit per `QVERIFY`/`QVERIFY(!...)`.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_importShare_insertsNewShare` | Neue Aktie importieren | Genau eine Zeile in `shares`, Felder korrekt |
| `test_importShare_reusesExistingShareByWkn_masterDataUntouched` | Zweiter Import derselben WKN mit geändertem Namen | Keine Dublette, GUID wiederverwendet, Stammdaten **nicht** überschrieben |
| `test_importBuy_isIdempotentOnRerun` | Identischer Import zweimal ausgeführt | Kein doppelter Buy-Datensatz (GUID-Dedupe), zweiter Lauf liefert weiterhin `true` (Regressionstest 05.07.2026 — `PortfolioValidator` darf einen Re-Import derselben GUID/OrderNumber nicht als Kollision werten) |
| `test_importBuy_orderNumberCollision_abortsEntireImport` | Zwei Buys mit gleicher `OrderNumber`, unterschiedlicher GUID | `importPortfolio()` liefert `false`, **gar nichts** wird importiert — auch nicht die Aktie selbst (umbenannt von `..._skipsSecondButContinues`: Verhalten seit 05.07.2026 komplett geändert, ursprünglicher Regressionstest AGIF/Facebook-Fall vom 01.07.2026) |
| `test_importPortfolio_oneShareInvalid_abortsWholeImportIncludingValidShares` | Eine valide Aktie + eine mit nicht parsbarem Datum, in derselben Datei (ergänzt 05.07.2026) | `importPortfolio()` liefert `false`, **keine** der beiden Aktien landet in der DB — Kernverhalten der Validate-then-Import-Architektur |
| `test_importBrokerage_correctsWrongBuyPartFlag` | `BuyPart="True"`, `GuidBuySale` zeigt aber auf eine Sale | `sale_guid` korrekt gesetzt, `buy_guid` leer (Regressionstest Mensch u. Maschine/Procter & Gamble, 01.07.2026) |
| `test_importBrokerage_correctsWrongSalePartFlag` | Spiegelfall: `SalePart="True"`, zeigt auf einen Buy | `buy_guid` korrekt gesetzt, `sale_guid` leer |
| `test_importBrokerage_correctFlags_areAcceptedUnchanged` | Korrekte Flags (Kontrollfall) | Zuordnung wie erwartet, kein falscher Fehlalarm |
| `test_importBrokerage_guidBuySaleNotFoundInEitherTable_abortsEntireImport` | `GuidBuySale` existiert weder als Buy noch als Sale | `importPortfolio()` liefert `false`, weder Brokerage noch die Aktie selbst landen in der DB (umbenannt von `..._isSkipped`, gleicher Grund wie oben) |
| `test_importDividend_foreignCurrencyFieldsAreStored` | Dividende mit `ForeignCurrency` | `enable_fc`, `exchange_ratio`, `currency` korrekt in der DB |
| `test_dryRun_writesNothing` | Import mit `dryRun=true` | Alle Zieltabellen bleiben leer, `importPortfolio()` liefert trotzdem `true` (Validierung läuft unabhängig von `dryRun` und findet hier nichts) |
| `test_dailyValues_upsertReplacesExistingValueOnRerun` | Gleicher Tag zweimal mit unterschiedlichem Schlusskurs importiert | Keine Dublette, Wert wurde aktualisiert (`INSERT OR REPLACE`) |
| `test_importDailyValues_logsInsertedUpdatedUnchangedBreakdown` | Zweiter Import mit einem unveränderten, einem geänderten und einem neuen Tageswert-Eintrag (ergänzt 05.07.2026) | Log enthält "3 Tageswert(e) geholt (Eingefügt: 1 / Aktualisiert: 1 / Unverändert: 1)" |
| `test_importBuyAndSale_legacyDepotNumber_storesNumberOnly` | Kauf und Verkauf mit `DepotNumber="8006189848 - ING diba"`, dazu ein Kauf mit `"D1"` als Gegenprobe (ergänzt 18.09.2026) | In `buys` und `sales` steht nur `8006189848`; `D1` bleibt unverändert |
| `test_importLegacyDepotNumber_logsOneInfoLinePerShareAndRecordType` | Zwei Käufe und ein Verkauf im alten Format (ergänzt 18.09.2026) | Genau zwei INFO-Zeilen ("bei 2 Kauf/Käufe", "bei 1 Verkauf/Verkäufe") mit der Ersetzung, nicht eine je Datensatz |

#### tst_portfoliovalidator (neu, 05.07.2026)

Executable: `tst_portfoliovalidator`
Klasse unter Test: `PortfolioValidator` (reine Vorab-Prüfung gegen In-Memory-SQLite `:memory:`, kein Import)

Isoliert von `tst_portfolioimporter`, damit jeder Validierungsfall einzeln und
ohne den Umweg über einen vollständigen Import-Lauf geprüft werden kann.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_validate_completelyValidPortfolio_noIssues` | Vollständig valide Aktie mit Buy/Brokerage/Dividend/DailyValue (Kontrollfall) | `validate()` liefert `true`, `issues` leer |
| `test_validate_missingWkn_isReported` | Aktie ohne WKN | Problem gemeldet, Meldung erwähnt "WKN" |
| `test_validate_unknownUpdateValue_isReported` | `Update="Sometimes"` (Tippfehler-Simulation) | Problem mit `recordId == "Update"` |
| `test_validate_unknownShareType_isReported` | `ShareType="9"` | Problem mit `recordId == "ShareType"` |
| `test_validate_unknownParsingValue_isReported` | `Parsing="ApiYaho"` (Tippfehler-Simulation) | Problem mit `recordId == "MarketValue.Parsing"` |
| `test_validate_emptyParsingValue_isAccepted` | Leerer `Parsing`-Wert | **Kein** Problem — leer ist ein legitimer "nicht konfiguriert"-Zustand |
| `test_validate_regexParsingValue_isAccepted` | `Parsing="Regex"` | **Kein** Problem — laut `ARCHITECTURE.md` ein regulärer dritter Parsing-Typ, kein Tippfehler |
| `test_validate_unparsableShareDate_isReported` | `StockMarketLaunchDate="32.13.2024"` | Problem mit `recordId == "StockMarketLaunchDate"` |
| `test_validate_parseErrorsFromXmlParser_areIncluded` | Simulierter `RawShare::parseErrors`-Eintrag (z. B. `<MarketValues>`-Tag) | Fließt 1:1 in die Validierungsprobleme ein |
| `test_validate_buyMissingGuid_isReported` | Buy ohne GUID | Problem mit `category == "Buy"`, erwähnt "GUID" |
| `test_validate_buyUnparsableDate_isReported` | Buy mit `Date="31.02.2024"` (31. Februar existiert nicht) | Problem mit `category == "Buy"`, erwähnt "Datum" |
| `test_validate_duplicateOrderNumberAmongBuysInSameFile_isReported` | Zwei Buys derselben Aktie, gleiche `OrderNumber`, unterschiedliche GUID, in derselben Datei | Problem mit `category == "Buy"`, `recordId` = die doppelte OrderNumber |
| `test_validate_duplicateGuidAcrossCategoriesInSameShare_isReported` | Ein Buy und eine Dividende derselben Aktie mit identischer GUID | Problem erwähnt "mehrfach", `recordId` = die kollidierende GUID |
| `test_validate_brokerageGuidBuySaleNotFound_isReported` | `GuidBuySale` zeigt auf keine existierende Buy/Sale-GUID | Problem erwähnt "weder als Buy noch als Sale" |
| `test_validate_brokerageGuidBuySaleAmbiguous_isReported` | Eine GUID wird absichtlich sowohl als Buy- als auch als Sale-GUID verwendet | Problem erwähnt "sowohl als Buy als auch als Sale" |
| `test_validate_dailyValueUnparsableDate_isReported` | `DailyValue` mit nicht parsbarem Datum | Problem mit `category == "DailyValue"` |
| `test_validate_shareUnparsableSharePrice_isReported` | `SharePrice="nicht-eine-zahl"` (ergänzt 08.07.2026) | Problem mit `category == "Share"`, `recordId == "SharePrice"` |
| `test_validate_buyUnparsableVolume_isReported` | Buy mit `Volume="zehn"` (ergänzt 08.07.2026) | Problem mit `category == "Buy"`, erwähnt "Volume" |
| `test_validate_saleUnparsableSalePrice_isReported` | Sale mit `SalePrice="11,00,00"` (doppeltes Komma, ergänzt 08.07.2026) | Problem mit `category == "Sale"`, erwähnt "SalePrice" |
| `test_validate_usedBuyUnparsableBuyPrice_isReported` | `<UsedBuy BuyPrice="??">` (ergänzt 08.07.2026) | Problem mit `category == "Sale"`, erwähnt "UsedBuy" und "BuyPrice" |
| `test_validate_brokerageUnparsableProvision_isReported` | Brokerage mit `Provision="neun-neunzig"` (ergänzt 08.07.2026) | Problem mit `category == "Brokerage"`, erwähnt "Provision" |
| `test_validate_dividendUnparsableRate_isReported` | Dividende mit `Rate="fünfzig-cent"` (ergänzt 08.07.2026) | Problem mit `category == "Dividend"`, erwähnt "Rate" |
| `test_validate_dividendForeignCurrencyUnparsableExchangeRatio_isReported` | Fremdwährungs-Dividende mit `ExchangeRatio="ein Euro achtzig"` (ergänzt 08.07.2026) | Problem mit `category == "Dividend"`, erwähnt "ExchangeRatio" |
| `test_validate_dailyValueUnparsableClose_isReported` | `DailyValue` mit `C="hundert"` (ergänzt 08.07.2026) | Problem mit `category == "DailyValue"`, erwähnt "C" |
| `test_validate_emptyNumericFields_areAccepted` | Diverse numerische Felder (Share/Buy/Brokerage/Dividend) leer statt gesetzt (ergänzt 08.07.2026) | **Kein** Problem — leer ist laut `Documents.xml` (`ResultEmpty="true"`) ein legitimer "nicht gesetzt"-Zustand, kein Datenfehler |
| `test_validate_orderNumberAlreadyExistsInDb_isReported` | Neuer Buy mit `OrderNumber`, die bereits unter einer **anderen** GUID in der DB existiert | Problem mit `category == "Buy"`, erwähnt "Datenbank" |
| `test_validate_brokerageResolvesAgainstExistingDbBuy_noIssue` | Brokerage referenziert einen Buy, der bereits aus einem früheren Import in der DB steht (nicht in der aktuellen Datei) | **Kein** Problem — `GuidBuySale`-Auflösung berücksichtigt auch bereits importierte Daten |
| `test_validate_sameGuidReimportedWithSameOrderNumber_noIssue` | Derselbe Buy (gleiche GUID, gleiche `OrderNumber`) wird erneut importiert | **Kein** Problem — Idempotenz-Regressionstest (Bug gefunden 05.07.2026 durch `test_importBuy_isIdempotentOnRerun`: DB-Abgleich unterschied ursprünglich nicht zwischen "andere GUID, gleiche OrderNumber" und "dieselbe GUID nochmal") |

---

### tests/forms/ — DocumentsSettingsForm & DocumentRootMigrator

@note `AppSettings` ist ein Singleton — jeder Test, der `documentsRootPath`
ändert, stellt am Ende den ursprünglichen Wert wieder her. `DocumentRootMigrator`-
Tests brauchen eine echte (temporäre) SQLite-DB mit ein paar Shares/
Buys/Sales, da die Repositories direkt gegen `Database::instance()` arbeiten.

AppSettings — Documents-Sektion (reiner Speichern/Laden-Roundtrip):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_documentsSettings_saveRootPath` | `documentsRootPath` gespeichert und gelesen | Wert korrekt geladen |
| `test_documentsSettings_defaultIsEmpty` | Frisch geladene INI ohne Eintrag | `documentsRootPath()` = "" |

DocumentsSettingsForm — Konstruktion & Vorbefüllung:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_dialog_constructsWithoutCrash` | Dialog öffnet ohne Absturz | Kein Absturz |
| `test_dialog_alwaysHasCancelButton` | Abbrechen-Button immer vorhanden (kein Zwangsmodus mehr) | `findChild<QPushButton*>` mit Text "Abbrechen" ≠ nullptr |
| `test_dialog_cancel_doesNotChangeSettings` | Abbrechen-Klick | `AppSettings::documentsRootPath()` unverändert, kein DB-Write |
| `test_dialog_loadSettings_prefillsOldRootFromConfigured` | Root bereits gesetzt | "Alter Root-Pfad"-Feld = `AppSettings::documentsRootPath()` |
| `test_dialog_loadSettings_prefillsOldRootFromDetection` | Kein Root gesetzt, Dokumente mit gemeinsamem Ordner in DB | "Alter Root-Pfad"-Feld = erkannter Ordner |
| `test_dialog_loadSettings_ambiguousShowsHintNoAutofill` | Dokumente mit unterschiedlichen Ordnern | Hinweistext sichtbar, Feld bleibt leer |
| `test_dialog_onOk_emptyOldRoot_savesWithoutRewrite` | Altes Feld leer, neues gesetzt (existierendes Verzeichnis) | `AppSettings::documentsRootPath()` = neuer Pfad, `accept()`, keine `changeRoot()`-Aufrufe/DB-Änderungen |
| `test_dialog_onOk_sameOldAndNewRoot_savesWithoutConfirmation` | Altes und neues Feld identisch | `accept()` ohne Bestätigungsdialog, `documentsRootPath()` = Pfad |

@note Bewusst NICHT implementiert: `onOk()`s Fehler-/Bestätigungs-Zweige
(leerer oder nicht existierender neuer Pfad → `OwnMessageBox::critical()`;
abweichender alter Pfad → `OwnMessageBox::question()`) — beide rufen intern
`exec()` auf und würden den headless Testlauf blockieren, exakt dieselbe
Konvention wie bei `onPortfolioRowDoubleClicked()` in `tst_mainwindow.cpp`.
Die zugrundeliegende Validierungslogik (leerer/nicht-existierender Pfad,
Präfix-Vergleich) ist über die `DocumentRootMigrator`-Tests unten trotzdem
abgedeckt — nur der UI-Dialog-Aufruf selbst bleibt ungetestet.

DocumentRootMigrator — `changeRoot()`:

@note Das VERHALTEN von `changeRoot()` wird ausschließlich über
`BuyObject`/`BuyRepository` geprüft, nicht zusätzlich über
Sale/Brokerage/Dividend/ShareSplit — `DocumentRootMigrator` behandelt alle fünf
Tabellen strukturell identisch (derselbe Switch über `DocumentEntry::Table` in
`rewrite()`/`collectAllDocuments()`).

@note Davon zu unterscheiden ist der ANSCHLUSS einer Tabelle, und hier wurde
die Begründung oben am 08.08.2026 nachgeschärft: dass eine Tabelle sich wie die
anderen verhält, sagt nichts darüber, ob sie überhaupt angeschlossen IST. Wer
eine Tabelle ergänzt und dabei nur den Switch in `updateDocument()` anfasst,
aber die Sammelschleife in `collectAllDocuments()` vergisst, bekommt von den
Verhaltenstests keinen Widerspruch — die Dokumente werden dann schlicht nie
eingesammelt, und der Fehler fällt erst Monate später an einem toten Pfad auf.
Für jede neu hinzukommende Tabelle gibt es deshalb einen eigenen
Anschlusstest.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_migrator_changeRoot_rewritesMatchingPaths` | Buy-Dokument unter altem Root | Neuer Pfad in DB, `Result::rewritten` = 1 |
| `test_migrator_changeRoot_rewritesShareSplitDocuments` | Split-Dokument unter altem Root (Anschlusstest, 08.08.2026) | `rewritten` = 1, `updateFailed` = 0, neuer Pfad in `share_splits` |
| `test_migrator_changeRoot_leavesOutsidePathsUntouched` | Dokument außerhalb des alten Root | `Result::outsideRoot` = 1, Pfad unverändert in DB |
| `test_migrator_changeRoot_alreadyCorrectPath_notCounted` | Pfad bereits identisch zum Zielpfad | `Result::alreadyInRoot` erhöht, kein DB-Write |
| `test_migrator_changeRoot_oldRootNeedNotExistOnDisk` | Alter Root ist ein Windows-Pfad, der auf dem Testrechner nicht existiert | Umschreibung funktioniert trotzdem (reiner String-Vergleich) |
| `test_migrator_changeRoot_windowsBackslashPaths_matchedCorrectly` | Gespeicherte Pfade mit `\` (z. B. `B:\Depot\...`) | Werden korrekt erkannt und umgeschrieben, unabhängig vom Test-Betriebssystem |
| `test_migrator_changeRoot_noDocuments_returnsZeroResult` | Leere Datenbank | Alle Zähler = 0 |

DocumentRootMigrator — `detectCommonRoot()`:

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_migrator_detect_commonParentDetected` | Alle Dokumente unter einem gemeinsamen Ordner | `suggestedRoot` korrekt, `ambiguous` = false |
| `test_migrator_detect_windowsPathsOnLinuxHost_stillDetected` | Nur `B:\...`-Pfade, Test läuft auf Linux | `absoluteCount` = Anzahl Dokumente, `suggestedRoot` korrekt ermittelt (Regressionstest für den 18.07.2026 gemeldeten Bug) |
| `test_migrator_detect_noCommonParent_setsAmbiguous` | Dokumente in unabhängigen Ordnern | `ambiguous` = true, `suggestedRoot` leer |
| `test_migrator_detect_relativePaths_excludedFromDetection` | Gemischt: absolute und rein relative Pfade (bloße Dateinamen) | `relativeCount` korrekt, diese fließen nicht in `suggestedRoot` ein |
| `test_migrator_detect_emptyDatabase_returnsZeroResult` | Keine Aktien/Dokumente vorhanden | Alle Zähler = 0 |

DocumentRootMigrator — `isPathWithinRoot()` (19.07.2026, Durchsetzung "nur
Root auswählbar" in ViewBuyEdit/ViewSaleEdit/ViewDividendEdit/
ViewBrokerageEdit/ViewShareAdd):

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_isPathWithinRoot_emptyRoot_alwaysTrue` | Kein Root konfiguriert | `true`, unabhängig vom Pfad |
| `test_isPathWithinRoot_exactRootPath_true` | Pfad == Root | `true` |
| `test_isPathWithinRoot_directChild_true` | Datei direkt im Root | `true` |
| `test_isPathWithinRoot_nestedSubdirectory_true` | Datei mehrere Ebenen unter Root | `true` |
| `test_isPathWithinRoot_outsideRoot_false` | Datei in unabhängigem Ordner | `false` |
| `test_isPathWithinRoot_similarPrefixNotSubdirectory_false` | Ordner mit ähnlichem Namen ohne Trennzeichen (z. B. "Belege2" vs. "Belege") | `false` — kein reiner `startsWith()`-Bug |
| `test_isPathWithinRoot_windowsBackslashPath_crossPlatform_true` | Windows-Pfad mit `\`, Root mit `/` | `true`, unabhängig vom Test-Betriebssystem |

@note Die `onBrowseDocument()`-Methoden der fünf Editier-Dialoge selbst
sind NICHT unit-getestet — der Fehlerfall (Datei außerhalb des Root) ruft
`OwnMessageBox::critical()` auf und würde einen headless Testlauf
blockieren (bekannte Konvention, siehe `TestDocumentsSettingsForm`-Klassendoku
oben). Die zugrundeliegende Logik ist über `isPathWithinRoot()` vollständig
abgedeckt — nur der UI-Dialog-Aufruf selbst bleibt ungetestet.

### ShareDetailsForm: Dokument-Vorschau per Zeilenauswahl (19.07.2026) — Testabdeckung nachgezogen

`rowActivatedWithDocument(userData, documentPath)` (`OverviewTabWidget`,
additiv neben dem unverändert bestehenden `documentActivated()`, siehe
ARCHITECTURE.md, "ShareDetailsForm: Dokument-Vorschau per Zeilenauswahl statt
Doppelklick") und `ViewShareDetails::wireOverviewTab()` (Erst-Zeilen-Auswahl
+ Dokument-Laden bei Tab-Wechsel, Vorschau-Leeren bei Rückkehr zur Übersicht)
sind jetzt abgedeckt:

- `tst_overviewtabwidget.cpp`: sieben neue Tests für
  `rowActivatedWithDocument()`/`documentActivated()` (Doppelklick-Regression),
  siehe eigener Tabellenabschnitt oben im `tst_overviewtabwidget`-Kapitel.
- `tst_mainwindow.cpp`: drei neue Tests direkt an
  `test_mainTabChanged_resetsOverviewTabsToUebersicht` angehängt (siehe
  unten, "tests/forms/ — MainWindow"):
  `test_shareDetailsGewinneVerluste_tabChange_selectsFirstRowInJahresTab`,
  `test_shareDetailsGewinneVerluste_rowClick_emitsRowActivatedWithDocumentPath`,
  `test_shareDetailsGewinneVerluste_tabChange_backToUebersicht_clearsSelection`.

Bewusst weiterhin **nicht** abgedeckt: `DocumentPreviewPanel` selbst zeigt
tatsächlich das richtige Dokument an (`showDocument()`/`clearDocument()`
haben kein öffentliches, testbares Zustands-API, siehe ARCHITECTURE.md,
"DocumentPreviewPanel") — die drei `tst_mainwindow.cpp`-Tests prüfen daher
die Zeilenauswahl-/Signal-Ebene (Tabellen-Selektion, `rowActivatedWithDocument`-
Payload), nicht die tatsächliche Panel-Anzeige. Bekannte, bewusste Lücke,
identisch zur bereits bestehenden Einschränkung bei den Editier-Dialogen.

---

### PortfolioChartForm (tests/forms/tst_portfoliochartform.cpp)

Executable: `tst_portfoliochartform`
Klasse unter Test: `PresenterPortfolioChart`

Fake-View/Fake-Model-Paar wie `tst_chartform` — keine echte Datenbank, kein
`QWidget`, keine QtCharts-Instanziierung. Die eigentliche Rechenlogik ist in
`tst_portfolioseriescalculator` abgedeckt; hier geht es um das Zusammenspiel:
welche Setter der Presenter in welcher Reihenfolge bedient, wie er den
Zeitraum umrechnet und wie er die Texte aufbaut. `FakeViewPortfolioChart`
schreibt dafür zusätzlich die Aufrufreihenfolge in ein `callLog` mit.

Wie in `tst_chartform` klemmt `setMaxIntervalCount()` im Fake bewusst **nicht**
automatisch den Zählwert — anders als das echte `QSpinBox::setMaximum()`.
Die presenter-seitige Begrenzung muss unabhängig davon greifen.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_loadAndDisplay_setsTodayAsDefaultStartDate` | Vorgabe-Start-Datum | `QDate::currentDate()` |
| `test_loadAndDisplay_drawsCurveAndRangeInfo` | Erster Aufbau | Zwei Punkte (0,00 / 100,00), Kopfzeile mit Zeitraum und Entwicklung |
| `test_loadAndDisplay_showsCalculatingBeforeChartData` | Reihenfolge | `showCalculating()` vor `setChartData()` |
| `test_loadAndDisplay_noSharesAtAll_showsEmptyChart` | Leeres Portfolio | Hinweis statt Chart |
| `test_loadAndDisplay_onlySharesWithoutPrices_showsEmpty` (**31.10.2026**, ersetzt `..._onlySharesWithoutHistory_warnsAndShowsEmpty`) | Nur Aktien ganz ohne Kurse | Hinweis "Keine Kursdaten vorhanden.", keine Warnzeile mehr |
| `test_shareWithoutPrices_isLeftOutSilently` (**31.10.2026**, ersetzt `test_warningNamesExcludedShares` und `test_warningIsClearedWhenAllSharesHaveHistory`) | Gemischtes Portfolio | Chart nur aus Aktie A (1100), ohne Warnzeile |
| `test_onControlsChanged_recomputesWithNarrowerWindow` | Fenster auf einen Tag | Hinweis statt Chart |
| `test_reload_readsTheModelAgain` | `reload()` | Model wird ein zweites Mal gelesen |
| `test_onControlsChanged_doesNotReadTheModelAgain` | Datencache | Model wird genau einmal gelesen |
| `test_refresh_intervalCountBeyondMax_rangeUsesClampedCount` (**Bugfix 20.09.2026**) | Monat, Anzahl 24, Historie gut drei Monate | Obergrenze gesetzt, Kopfzeile nennt den Zeitraumbeginn zur geklemmten Anzahl statt zu 24, `setMaxIntervalCount()` vor `setRangeInfo()` — Erwartung datumsunabhängig über `computeMaxIntervalCount()`/`computeRangeStart()` berechnet |
| `test_computeRangeStart_allUnits` | Zeitraumbeginn | Tag/Woche/Monat/Jahr rückwärts vom Start-Datum |
| `test_computeRangeStart_countBelowOneIsTreatedAsOne` | Anzahl 0 | Wird als 1 behandelt |
| `test_computeMaxIntervalCount_stopsAtOldestValue` | Obergrenze | 10 bei zehn Tagen Historie |
| `test_computeMaxIntervalCount_withoutHistoryReturnsOne` | Keine Historie | 1 |
| `test_computeMaxIntervalCount_oldestNotBeforeRangeEndReturnsOne` | Ältester Wert = Start-Datum | 1 |
| `test_computeMaxIntervalCount_yearsAreCounted` | Interval Jahr | 3 bei drei Jahren Historie |
| `test_buildRangeInfo_withoutPointsShowsOnlyRange` | Ohne Punkte | Nur Zeitraum, kein Entwicklungsteil |
| `test_buildRangeInfo_usesLastPoint` | Mit Punkten | Werte des letzten Punkts, lokalisiert formatiert |
| `test_chartData_carriesSecondCurves` (**01.11.2026**) | 10 × 100, Kurs 110 | Letzter Punkt: im Depot 100,00 (10 %), Kpl. Marktwert 1.100,00; Kopfzeile nennt "im Depot:" |
| `test_buildRangeInfo_bothCurvesPerChart` (**01.11.2026**) | Ein Punkt mit beiden Linien | Depotwert-Kopfzeile mit "im Depot: 40,00", Marktwert-Kopfzeile mit "Kpl. Marktwert: 1.300,00" und ohne "%" |
| `test_marketMode_chartDataCarriesMarketValue` (**17.10.2026**, Marktwert-Chart) | Presenter im Modus `MarketValue`, 10 Stück zu 100, Kurs 110 | Punkte tragen Marktwert 1000 (Kauftag, Kaufpreis) und 1100 |
| `test_marketMode_rangeInfoShowsMarketValueWithoutPercent` (**17.10.2026**) | Kopfzeile im Marktwert-Modus | "Zeitraum:" und "Marktwert: 1.100,00", weder "Entwicklung:" noch "%" |
| `test_defaultMode_isDevelopment` (**17.10.2026**) | Presenter ohne Modus-Angabe | Modus `Development` — der Depotwert-Chart bleibt unverändert |
| `test_buildRangeInfo_marketMode_usesMarketValueOfLastPoint` (**17.10.2026**) | Statischer Textaufbau | Marktwert des letzten Punkts mit "€", kein Prozentwert |
| `test_diagnosticsCsv_marketMode_titleAndMarketValueColumn` (**17.10.2026**) | Diagnose im Marktwert-Modus | Überschrift "Marktwert-Chart Diagnose", Spalte "Marktwert" in Block 2 und 3, Wert 1.100,00 |
| `test_chartData_carriesCurrentPriceMarker` (**30.10.2026**) | Letzter Kurs als aktueller Kurs markiert | Letzter Chart-Punkt mit `currentPrice`, erster ohne |

---

### CalculationOverviewForm (tests/forms/tst_calculationoverviewform.cpp)

Executable: `tst_calculationoverviewform`
Klasse unter Test: `PresenterCalculationOverview` — Tab "Depot- vs.
Marktwert" (ergänzt 27.10.2026).

Fake-View/Fake-Model-Paar wie `tst_portfoliochartform` — keine Datenbank,
kein `QWidget`. Der Fake-Model liefert von Hand befüllte Eingangsdaten und
zählt die Ladevorgänge; die Fake-View hält Liste, Auswahl, Kopfzeile und
Detail fest. Die Zahlen selbst prüft `tst_calculationbreakdown`, die echte
View `tst_mainwindow`.

Seit v1.31.0 (18.11.2026) auch die Gruppen zum Aufklappen: Reihenfolge,
Spalten, Kurzinfos und welche Gruppe der Presenter aufklappt. Helfer
`shareWithBuy()` (stimmige Aktie mit passendem Kauf) und `fifoShare()` (zwei
Käufe, gespeichert 8 und 4 statt FIFO 10 und 2). Die View mit
`CollapsibleSection` selbst wird wie bisher nur über `tst_mainwindow`
aufgebaut.

Seit v1.30.1 (17.11.2026) übersetzt das Ziel zusätzlich
`SaleFifoAllocator.cpp`, weil `CalculationBreakdown` die FIFO-Nachrechnung
selbst enthält (vorher in `CalculationReport.cpp`).

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_loadAndDisplay_selectsTotalByDefault` | Erster Aufbau | Auswahl "Gesamt / Footer", zehn Footer-Zeilen, fünf Abgleichzeilen (seit 01.11.2026), keine Auffälligkeiten |
| `test_entries_totalFirstThenHeldAndSold` | Eine Aktie mit, eine ohne Bestand | Reihenfolge Gesamt, Bestand, verkauft; Titel "Name (WKN)"; Kopfzeile mit Anzahl und Stand |
| `test_entries_deviationIsMarked` | Chart-Bestand weicht ab | Aktie und Gesamt als Abweichung markiert, Tooltip "1 Abweichung" |
| `test_selectShare_showsComparisonAndChecks` | Auswahl einer Aktie | 14 Zeilen, sieben Abgleichzeilen ok (seit 01.11.2026), "Fließt ein in" nennt beide Tabs |
| `test_selectGroupHeader_keepsDetail` | Auswahl ohne Schlüssel | Detail wird nicht neu gesetzt |
| `test_reload_keepsSelectionAndReadsModelAgain` | `reload()` | Model ein zweites Mal gelesen, Auswahl und Detail bleiben |
| `test_reload_fallsBackToTotalWhenShareIsGone` | Aktie nach dem Neuladen weg | Zurück auf "Gesamt / Footer" |
| `test_shareWithoutDailyValues_noChecksButNote` | Aktie ohne Tageswerte | Kein Abgleich, Hinweiszeile, eine Abweichung |
| `test_priceDifference_isHintInChecksAndFindings` | Schlusskurs 61,50 | Kurszeile "Hinweis", Auffälligkeit als Hinweis |
| `test_comparisonRow_waysAndDash` | `toComparisonRow()` | "beide:" bei gleichem Rechenweg, sonst zwei Zeilen; "–" ohne Wert; Tooltip nur für vorhandene Sicht |
| `test_totalDetail_withoutChartPoint_showsNote` | Kein Chartpunkt | Kein Abgleich, Hinweis "Kein Chartpunkt" |
| `test_emptyPortfolio_onlyTotalEntry` | Keine Aktien | Nur "Gesamt / Footer", Kopfzeile "0 Aktien" |
| `test_shareDetail_sixGroupsInOrder` (**18.11.2026**) | Aktie ohne Transaktionen | Sechs Gruppen in der Reihenfolge Käufe, Verkäufe, Dividenden, Kosten, Splits, Bestand / FIFO; Titel mit Anzahl; leere Arten mit "keine" und ohne Tabelle |
| `test_totalDetail_noTransactionGroups` (**18.11.2026**) | "Gesamt / Footer" | Keine Gruppen; Abgleich offen, "alles ok" |
| `test_defaultExpansion_onlyCheckOpen` (**18.11.2026**) | Stimmige Aktie mit passendem Kauf | Abgleich offen und "alles ok"; Auffälligkeiten zu und "keine"; alle Gruppen zu; "Bestand ok" |
| `test_findings_hintOnly_expandsFindings` (**18.11.2026**) | Schlusskurs 61,50 | Auffälligkeiten offen mit "1 Hinweis" (Nessies Punkt 8a); Abgleich "1 Hinweis" |
| `test_checkDeviation_keepsCheckOpen_summaryNamesIt` (**18.11.2026**) | Chart-Bestand weicht ab | Abgleich offen, Bewertung Abweichung, Kurzinfo nennt sie; Auffälligkeiten offen |
| `test_fifoDeviation_expandsStockGroup_notInFindings` (**18.11.2026**) | Zwei Käufe, gespeichert 8 und 4 statt FIFO 10 und 2 | "Bestand / FIFO" offen, "2 Käufe abweichend · Bestand ok", Differenz −2 rot; keine Auffälligkeit, Aktie links ok (Punkt 4b) |
| `test_buysGroup_soldColumnsAndSumRow` (**18.11.2026**) | Dieselbe Aktie | Käufe mit "verk. gespeich." und "verk. FIFO" (Punkt 3b), ohne "Stück heute"; Summe 800,00; Kurzinfo Stück und Betrag; zu |
| `test_splits_addTodayColumns` (**18.11.2026**) | Kauf vor einem 2:1-Split | Elf Spalten, "Stück heute" 24; Gruppe "Splits (1)" mit Faktor in der Kurzinfo |

---

### ModelPortfolioChart (tests/forms/tst_portfoliochartform.cpp, Klasse TestModelPortfolioChart)

Executable weiterhin `tst_portfoliochartform` — Aktiensplit-Behandlung,
Phase 2b (07.08.2026, siehe ARCHITECTURE.md "Offene Punkte"). Anders als
`TestPortfolioChartForm` oben läuft diese Klasse gegen eine echte
In-Memory-SQLite-Datenbank; die Datei hat deshalb seit dieser Phase einen
eigenen, mehrklassigen `main()` (Muster wie `tst_mainwindow.cpp`) statt
`QTEST_MAIN`. Geprüft wird, dass `ModelPortfolioChart::loadPortfolioInput()`
Splits beim Laden tatsächlich anwendet — die Rechenlogik selbst ist bereits
eigenständig in `tst_portfolioseriescalculator.cpp` und
`tst_sharesplitadjuster.cpp` getestet.

| Test | Beschreibung | Prüft |
|------|--------------|-------|
| `test_loadPortfolioInput_noSplits_matchesRawValues` | Keine Splits | Kauf und Tageswert unverändert |
| `test_loadPortfolioInput_split_scalesBuyAndPriceToTodayScale` | Alphabet-Fixture: Kauf und Tageswert vor einem 20:1-Split, beide unbereinigt gespeichert | Beide landen auf derselben heutigen Skala (100 Stück à 50,15 €) |
| `test_loadPortfolioInput_split_saleAfterSplitStaysInTodayScale` | Verkauf nach dem Split | Werte unverändert, keine weitere Umrechnung nötig |
| `test_loadPortfolioInput_split_costsStayUnscaled` | Brokerage-Kosten trotz Split | Betrag bleibt exakt 9,90 € |
| `test_loadPortfolioInput_costInvestmentFlag` (ergänzt 25.10.2026) | je ein kauf-, verkaufsgebundener und freistehender Kosteneintrag | `PortfolioCostEvent::investment` true für Kauf und freistehend, false für Verkauf (Prozent-Nenner, Entscheidung 5) |
| `test_loadPortfolioInput_reverseSplit_scalesDown` | Reverse-Split 1:10 | 100 Stück à 5,00 € → 10 Stück à 50,00 € |
| `test_loadPortfolioInput_currentPriceNewerThanDailyValue_isAppended` (**30.10.2026**) | Tageswert 29.10., Kursabruf 30.10. mit 104,50 | Zweiter Kurspunkt 30.10. mit 104,50, als aktueller Kurs markiert |
| `test_loadPortfolioInput_dailyValueNewerThanCurrentPrice_isKept` (**30.10.2026**) | Tageswert 30.10., Kursabruf 28.10. | Nur der Tageswert, unmarkiert |
| `test_loadPortfolioInput_noPriceTimestamp_keepsDailyValues` (**30.10.2026**) | Kursabruf ohne Zeitstempel | Nur der Tageswert, unmarkiert |
| `test_loadPortfolioInput_withoutDailyValues_usesSubstitutePrices` (**31.10.2026**) | Kauf 21.09.2016 zu 88, Verkauf 17.12.2019 zu 111, keine Tageswerte | Zwei Kurspunkte 88 und 111, beide als Ersatzkurs markiert |
| `test_loadPortfolioInput_withDailyValues_noSubstitutePrices` (**31.10.2026**) | Ein Tageswert vorhanden | Nur der Tageswert, kein Ersatzkurs |
| `test_loadPortfolioInput_buyCarriesItsBrokerage` (**01.11.2026**) | Kauf mit zugeordnetem Kosteneintrag 9 + 1, Rabatt 2 | Kauf trägt Gebühren 10 und Rabatt 2; Kosten-Term unverändert 8 |
| `test_currentPriceDate_readsIsoTimestamp` (**30.10.2026**) | ISO-Zeitstempel und deutsches Format | 30.10.2026 bzw. ungültiges Datum |

@note Bugfix 08.08.2026 — dieser Block war von seiner Einführung an nie
lauffähig. Der von Hand geschriebene `main()` legte keine `QCoreApplication`
an; ohne die verweigert `QSqlDatabase::addDatabase()` die Arbeit, warnt nur
("QSqlDatabase requires a QCoreApplication") und gibt ein ungültiges
`QSqlDatabase` zurück, dessen `open()` dann in einen SIGSEGV läuft. Das
`QVERIFY` in `initTestCase()` kam gar nicht erst zum Zug.

Unbemerkt blieb das, weil `TestPortfolioChartForm` davor mit 23 Tests grün
durchläuft — die Klasse arbeitet ausschliesslich mit Fake-View und Fake-Model
und fasst Qt SQL nie an. Wer nur auf die Zusammenfassung schaut, sieht erst
Erfolge und dann einen Absturz, der nach einem Umgebungsproblem aussieht.

Lehre für künftige mehrklassige `main()`: Wenn eine Testklasse mit
Datenbankzugriff zu einer bis dahin reinen Fake-Datei dazukommt, muss die
`QCoreApplication` mitkommen. `QTEST_MAIN` erzeugt sie automatisch — genau
diese Absicherung entfällt beim Handschreiben von `main()`. Betroffen sind
davon `tst_mainwindow.cpp`, `tst_shareeditform.cpp`, `tst_sharesplitsform.cpp`,
`tst_buysform.cpp`, `tst_sharesplithint.cpp`, `tst_portfoliochartform.cpp` und
seit 22.08.2026 `tst_dividendform.cpp`; alle ausser `tst_portfoliochartform.cpp`
hatten ihre `QApplication` von Anfang an.

@note Korrektur 22.08.2026: `tst_documentssettingsform.cpp` stand hier, nutzt
aber `QTEST_MAIN` und schreibt sein `main()` gar nicht selbst;
`tst_buysform.cpp` und `tst_sharesplithint.cpp` fehlten.
