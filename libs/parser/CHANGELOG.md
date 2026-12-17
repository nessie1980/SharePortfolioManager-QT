# Changelog — Parser

Eigenständige, wiederverwendbare Parsing-Bibliothek (`libs/parser`). Eigene
Versionsnummer, unabhängig von der SharePortfolioManager-App-Version — siehe
`libs/parser/CMakeLists.txt` (`project(Parser VERSION x.y.z ...)`) und
ARCHITECTURE.md, Abschnitt "Versionierung".

Format angelehnt an [Keep a Changelog](https://keepachangelog.com/de/1.0.0/),
Versionierung nach [Semantic Versioning](https://semver.org/lang/de/).

## [Unreleased]

## [1.3.0] - 2026-12-17
### Hinzugefügt
- Parsing-Typ `EodhdExchangeList` für den EODHD-Endpunkt
  `/api/exchanges-list` (JSON-Array, ein Eintrag je Börse). Ergebnis in
  `ParserInfoState::exchanges` (`ExchangeInfo`: Code, Name, Operating-MIC,
  Land, Währung). Einträge ohne Code werden übersprungen; alles außer einem
  Array ist ungültig und endet mit `JsonError`.

## [1.2.0] - 2026-12-16
### Hinzugefügt
- Parsing-Typ `EodhdSearch` für den EODHD-Endpunkt `/api/search/{ISIN}`
  (JSON-Array, ein Eintrag je Börsenplatz bzw. Handelslinie). Ergebnis in
  `ParserInfoState::tickerSearchHits` (`TickerSearchHit`: Code, Börse,
  Name, Typ, Land, Währung, ISIN, Hauptbörse, letzter Schlusskurs mit
  Datum). Eine leere Liste `[]` heißt "nichts gefunden" und endet normal.
- Parsing-Typ `EodhdUserStatus` für `/api/user`. Ergebnis in
  `ParserInfoState::apiUserStatus` (`ApiUserStatus`: Tarif, heute
  verbrauchte Abrufe mit Datum, Tageslimit, Zusatz-Kontingent). Name und
  E-Mail des Kontos werden bewusst nicht gelesen.
- `ParserInfoState::symbolNotFound`: Bei `EodhdHistoryData` gesetzt, wenn
  der Anbieter das Kürzel nicht kennt (HTTP 404 oder Text "Ticker Not
  Found.").

## [1.1.0] - 2026-12-11
### Hinzugefügt
- Parsing-Typ `EodhdHistoryData` für den EODHD-Endpunkt `/api/eod`
  (JSON-Array, älteste Tage zuerst, Datum als Text). Übernommen wird `close`,
  nicht `adjusted_close`; ein leeres Array ist kein Fehler.
- `ParsingValues`: optionaler Parameter `apiKeyQueryName`. Ist er gesetzt,
  geht der API-Schlüssel als URL-Parameter dieses Namens in die Anfrage
  (EODHD: `api_token`) statt als `X-API-KEY`-Header. Ohne ihn bleibt alles
  wie bisher.
- `ParserInfoState::httpStatusCode` und `ParserInfoState::providerMessage`:
  HTTP-Status und Fehlertext des Anbieters bei einem fehlgeschlagenen Abruf.

### Geändert
- Netzwerkfehler werden im `finished()`-Signal ausgewertet statt in
  `errorOccurred()`, damit Status und Fehler-Body vollständig vorliegen.
- Der API-Schlüssel wird in `exceptionMessage` und `providerMessage` durch
  `***` ersetzt (Qts Fehlertexte enthalten die komplette URL).
- Die Tageswerte-Parser für neue Quellen melden den Fortschritt nur noch,
  wenn sich der Prozentwert ändert.

## [1.0.0] - 2026-07-28
### Hinzugefügt
- Asynchrones Parsing über `QNetworkAccessManager`, nicht-blockierend.
- Drei Parsing-Modi: Regex auf Text, OnVista-JSON, Yahoo-JSON.
- Test-Seam über zweiten Konstruktor (`Parser(QNetworkAccessManager*, ...)`)
  für Netzwerk-Mocking in Unit-Tests.
