# Changelog — Database

Eigenständige Datenbank-Bibliothek (`app/core`, SQLite-Wrapper). Eigene
Versionsnummer, unabhängig von der SharePortfolioManager-App-Version — siehe
`app/core/CMakeLists.txt` (`project(Database VERSION x.y.z ...)`) und
ARCHITECTURE.md, Abschnitt "Versionierung".

Format angelehnt an [Keep a Changelog](https://keepachangelog.com/de/1.0.0/),
Versionierung nach [Semantic Versioning](https://semver.org/lang/de/).

## [1.7.0] - 2026-12-29

### Hinzugefügt

- Tabelle `fx_rates`: Devisen-Schlusskurse je Anbieter, Basiswährung und
  Tag (`rate` = Einheiten der Währung je 1 EUR, `CHECK(rate > 0)`),
  Schlüssel (provider, currency, date). Kommt per `CREATE TABLE IF NOT
  EXISTS` auch in bestehende Portfolios; Zeilen werden nie gelöscht.
- Tabelle `shares`: Spalte `daily_values_currency` (`TEXT`, NULL = EUR),
  die Währung der Tageswerte-Quelle. Bewusst nicht die vorhandene Spalte
  `currency` (Anzeigewährung, immer EUR).
- Tabelle `daily_values`: Spalten `fx_currency` und `fx_rate_date`
  (`TEXT`, NULL = nicht umgerechnet), Währung wie geliefert und Tag des
  verwendeten Devisenkurses.
- Die drei Spalten kommen über `migrateSchema()` (`ALTER TABLE … ADD
  COLUMN`, idempotent) ans Ende der Tabellen; `createSchema()` legt sie in
  derselben Reihenfolge an. Keine Datenumstellung. Siehe CHANGELOG.md der
  Anwendung, `[1.41.3]`, sowie `docs/architecture/ARCHITECTURE.md`,
  "Tageswerte in Fremdwährung".

## [1.6.0] - 2026-12-16

### Hinzugefügt

- Tabelle `share_tickers`: mögliche Ticker je ISIN und Anbieter (Börse,
  Code, Name, Typ, Handelswährung, Hauptbörse, letzter Schlusskurs mit
  Datum, Abrufzeit). Eindeutig über (provider, isin, exchange, code), weil
  ein Anbieter an einem Börsenplatz mehrere Handelslinien in verschiedenen
  Währungen führen kann. Index `idx_tickers_isin`.
- Tabelle `share_ticker_searches`: Suchstand je ISIN und Anbieter (Zeitpunkt,
  Ergebnis "ok"/"none", Merker "neu suchen").
- Beide Tabellen kommen per `CREATE TABLE IF NOT EXISTS` auch in bestehende
  Portfolios; keine Spaltenmigration, keine Datenumstellung. Siehe
  CHANGELOG.md der Anwendung, `[1.36.1]`, sowie
  `docs/architecture/ARCHITECTURE.md`, "Ticker-Liste je ISIN (EODHD)".

## [1.5.0] - 2026-12-12

### Hinzugefügt

- Tabelle `shares`: Spalten `market_price_symbol`, `market_price_extra`,
  `daily_values_symbol` und `daily_values_extra` (`TEXT`) für Kürzel und
  Zusatz je Verwendung — Grundlage der zentralen API-URL-Vorlagen, siehe
  CHANGELOG.md der Anwendung, `[1.34.0]`, sowie
  `docs/architecture/ARCHITECTURE.md`, "Zentrale URL-Vorlagen und Kürzel je
  Aktie (v1.34.0)". Neue Portfolios bekommen sie per `CREATE TABLE`,
  bestehende über `migrateSchema()` (`ALTER TABLE … ADD COLUMN`, idempotent).
  Keine Datenumstellung: NULL bzw. leer bedeutet "eigene URL", die
  gespeicherten URLs bleiben unverändert.

## [1.4.0] - 2026-09-18

### Behoben

- Depotnummern im alten Format `<Nummer> - <Bank>` (z. B.
  "8006189848 - ING diba"), wie sie die frühere C#-Anwendung speicherte und
  der XML-Import übernahm, werden beim Öffnen eines Portfolios in `buys`,
  `sales` und `dividends` auf die reine Nummer umgestellt. Die Nummer ist der
  eindeutige Schlüssel eines Depots; mit angehängtem Banknamen fanden weder
  die Bestandsprüfung der Dividenden noch die FIFO-Zuteilung von Verkäufen
  die betroffenen Datensätze. Siehe CHANGELOG.md der Anwendung, `[1.21.11]`,
  sowie `docs/architecture/ARCHITECTURE.md`, "Depotnummern im alten Format
  (Nummer - Bank)".

  Neuer Datenschritt `migrateDepotNumbers()` am Ende von `migrateSchema()`.
  Gibt es nichts umzustellen, endet er ohne Spuren (idempotent, ohne
  Versionszähler). Sonst legt er zuerst per `VACUUM INTO` eine Sicherung neben
  der Portfolio-Datei an (`<Name>_vor_Depotnummer_Migration_<Zeitstempel>.<Endung>`)
  und stellt dann in einer Transaktion um. Ohne Sicherung keine Umstellung;
  ein Fehlschlag lässt `open()` nicht scheitern, das nächste Öffnen versucht
  es erneut.

### Hinzugefügt

- `DepotNumberNormalizer.h` (header-only): die Umstellungsregel an einer
  Stelle, genutzt von der Migration und vom XML-Import. Aus
  `<Ziffern> - <Text>` wird `<Ziffern>`, alles andere bleibt unverändert.
- `DepotNumberMigrationReport` und `Database::depotNumberMigrationReport()`:
  Ergebnis der Umstellung beim letzten `open()` (Anzahl je Tabelle,
  Ersetzungen, Sicherungspfad, Fehlertext), damit die Anwendung den Benutzer
  informieren kann. Wird bei jedem `open()` zurückgesetzt.
- `Database::migrationBackupPath(portfolioPath, when)`: öffentlich, damit der
  Fehlschlag der Sicherung im Test herbeigeführt werden kann.

## [1.3.1] - 2026-09-12

### Behoben

- `QSqlDatabase requires a QCoreApplication` am Ende jedes Anwendungs- und
  Testlaufs. `Database` hielt seine `QSqlDatabase` als Member fest und gab sie
  erst im Destruktor frei — der als prozessweiter Singleton erst bei der
  statischen Zerstörung läuft, also nachdem `main()` zurückgekehrt und die
  `QCoreApplication` abgebaut ist. Genau dann schreibt Qt diese Zeile ins
  Protokoll.

  Der Member ist entfallen. Die Verbindung wird über den neuen privaten Helfer
  `connection()` für die Dauer des jeweiligen Aufrufs geholt und per Wert
  zurückgegeben; `open()` und `close()` kapseln ihre lokale Instanz in einen
  eigenen Gültigkeitsbereich, damit vor `QSqlDatabase::removeDatabase()` keine
  Referenz mehr offen ist. Der Destruktor ruft kein `close()` mehr auf.

  Ohne Auswirkung auf das Verhalten: die öffentliche Schnittstelle ist
  unverändert, das ausdrückliche `close()` bleibt nötig, solange die
  `QCoreApplication` lebt (`main()` vor dem Ende, `cleanupTestCase()` der
  Testziele). Siehe `docs/architecture/ARCHITECTURE.md`,
  "QSqlDatabase-Warnung am Ende jedes Testlaufs".

## [1.3.0] - 2026-08-21

### Hinzugefügt

- Spalten `ex_date` und `depot_number` (beide `TEXT`, nullable) in `dividends`
  — Datengrundlage für die Plausibilitätsprüfung der Dividenden-Stückzahl,
  Phase 1 von fünf. Siehe CHANGELOG.md der Anwendung sowie
  `docs/architecture/ARCHITECTURE.md`, "Plausibilitätsprüfung der
  Dividenden-Stückzahl". Bestehende Portfolios bekommen beide Spalten über
  den bestehenden `ensureColumn()`-Migrationsschritt beim nächsten Öffnen,
  ohne Datenverlust — gleiches Vorgehen wie bei `share_splits.document`
  (`[1.2.0]`). Bewusst nullable statt `NOT NULL`: die "Muss"-Eigenschaft für
  neue/bearbeitete Dividenden ist eine Sache der Formularvalidierung in der
  Anwendung, nicht des Datenbankschemas — ein per Migration untergeschobener
  Platzhalterwert für bestehende Zeilen wäre falsche statt fehlender Angabe.

## [1.2.0] - 2026-08-08
### Hinzugefügt
- Schema-Migration für bestehende Portfolios: `migrateSchema()` läuft in
  `open()` unmittelbar nach `createSchema()` und ergänzt über
  `ensureColumn(table, column, definition)` fehlende Spalten in bereits
  vorhandenen Tabellen. Die Prüfung erfolgt über `PRAGMA table_info(<table>)`,
  ergänzt wird per `ALTER TABLE … ADD COLUMN`.

  Hintergrund: `createSchema()` arbeitet durchgehend mit
  `CREATE TABLE IF NOT EXISTS`. Eine komplett neue Tabelle kommt dadurch von
  selbst in bestehende Portfolios — so entstand `share_splits` beim ersten
  Öffnen nach Version 1.1.0. Eine neue Spalte in einer bereits vorhandenen
  Tabelle wird auf diesem Weg jedoch nicht nachgezogen: SQLite sieht die
  Tabelle, vergleicht die Spaltenliste nicht und tut nichts. Bis hierher fiel
  das nie auf, weil jede Tabelle ihre Spalten von Beginn an hatte.

  Bewusst ohne Versionszähler in der Datenbank: die Prüfung "existiert die
  Spalte?" ist idempotent, braucht keinen zusätzlichen Zustand und bleibt auch
  dann verlässlich, wenn ein Portfolio eine oder mehrere Versionen
  übersprungen hat.
- Spalte `document` in `share_splits` — ein Split trägt jetzt einen Beleg wie
  Käufe, Verkäufe, Dividenden und Kosten auch. Bestehende Portfolios bekommen
  die Spalte über den oben beschriebenen Migrationsschritt beim nächsten
  Öffnen, ohne Datenverlust. Siehe CHANGELOG.md der Anwendung, `[1.12.0]`.

## [1.1.0] - 2026-08-07
### Hinzugefügt
- Neue Tabelle `share_splits` für Aktiensplits (`guid`, `share_guid`,
  `date`, `ratio_new`, `ratio_old`, `prices_adjusted`, `comment`,
  `UNIQUE(share_guid, date)`) inkl. Index `idx_splits_share`. Grundlage für
  die Aktiensplit-Behandlung der Anwendung — siehe deren CHANGELOG.md,
  `[1.9.0]`, sowie `docs/architecture/ARCHITECTURE.md`, "Offene Punkte",
  "Aktiensplits werden nicht behandelt".

## [1.0.0] - 2026-07-28
### Hinzugefügt
- Zentrale SQLite-Verbindungsverwaltung (Singleton) über `QSqlDatabase`.
- Automatische Schema-Erstellung (`createSchema()`), WAL-Modus und
  Foreign-Key-Erzwingung.
- Transaktionsunterstützung (`beginTransaction()`/`commitTransaction()`/
  `rollbackTransaction()`).
