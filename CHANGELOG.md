# Changelog

Alle nennenswerten Änderungen an diesem Projekt werden in dieser Datei
dokumentiert.

Format angelehnt an [Keep a Changelog](https://keepachangelog.com/de/1.0.0/),
Versionierung nach [SemVer](https://semver.org/lang/de/).

## [Unreleased]

## [1.42.4] - 2026-12-30

### Changed

- **Rechner schreibt die Herleitung mit (Refactor).**
  `ShareCalculator::compute()` kann je Kauf, Verkauf, Dividende und
  Kosteneintrag die Beträge ausgeben, die in die Summen eingehen. Grundlage
  für die aufklappbaren Gruppen in den Aktiendetails; an der Oberfläche
  ändert sich noch nichts.
- Dividenden und Kosten einer Aktie summiert der Rechner jetzt selbst,
  ebenso "Aktie editieren". Die SQL-Summen dafür sind entfallen, jede Formel
  steht nur noch an einer Stelle.

## [1.42.3] - 2026-12-30

### Changed

- **Zuordnung der Kosten zentral gelesen (Refactor).** Welcher Kosteneintrag
  zu welchem Kauf oder Verkauf gehört oder freistehend ist, entscheidet
  jetzt überall dieselbe Regel: Es zählt, worauf der Kosteneintrag selbst
  zeigt. Tabellen, Charts, Berechnungsbericht, Aktiendetails und "Aktie
  editieren" lasen die Verknüpfung bisher teils in die eine, teils in die
  andere Richtung. Bei vollständig verknüpften Daten ändert sich kein Wert;
  einseitig verknüpfte Kosten zählen nicht mehr doppelt oder gar nicht, und
  mehrere Einträge zu einem Beleg werden addiert.

## [1.42.2] - 2026-12-30

### Fixed

- **Kosten einer Aktie mit Rabattabzug.** Die Spalte "Kosten / Dividenden"
  im Depotwert-Tab, "Kosten (ges.)" in der Fußzeile sowie "Kosten gesamt"
  im Tab "Depot- vs. Marktwert" und im Berechnungsbericht zeigten die
  Gebühren ohne Abzug des Rabatts. Sie zeigen jetzt die tatsächlich
  bezahlten Kosten (Gebühren minus Rabatt), wie schon die Kosten-Übersicht,
  "Aktie editieren" und die Aktiendetails. Einzahlung, Verkäufe, Depotwert
  und Gewinn rechneten bereits mit Rabatt und bleiben unverändert.

## [1.42.1] - 2026-12-29

### Fixed

- **Aktueller Kurs: Schutz bei Fremdwährung und fehlendem Preis.** Die
  Währung in der Antwort der Kurs-Quelle wurde bisher nicht beachtet, ein
  Kurs in USD wurde als EUR gespeichert; fehlte der Preis in der Antwort,
  stand danach der Kurs 0 im Portfolio. Kommt ein Kurs jetzt nicht in EUR,
  ohne Währung oder ohne gültigen Preis, wird nichts gespeichert: der
  bisherige Kurs bleibt, das Status-Log nennt den Grund, und "Alle
  aktualisieren" bricht wie bei jedem fehlgeschlagenen Abruf ab.

## [1.42.0] - 2026-12-29

Tageswerte in Fremdwährung (Schritt 2 von 3).

### Added

- **Tageswerte in Fremdwährung werden beim Abruf in EUR umgerechnet.**
  Liefert die Quelle eines Papiers z. B. USD, holt der Abruf die nötigen
  Devisenkurse von EODHD (`EURUSD.FOREX`, nur fehlende Tage, je Währung
  höchstens ein Abruf je Lauf), rechnet mit dem Kurs desselben Tages um und
  speichert EUR. Fehlt der Kurs des Tages, gilt der eines der fünf Tage
  davor; solche Werte werden beim nächsten Abruf mit dem genauen Kurs
  nachgerechnet. Ohne Kurs wird für das Papier nichts gespeichert.
- **Währung der Tageswerte je Papier.** Bei einem EODHD-Ticker aus der
  Ticker-Liste kommt sie aus der Liste (auch beim Umstellen im Reiter
  EODHD); bei eigener URL oder anderer Quelle wird sie in der neuen Zeile
  "Währung" der Aktien-Dialoge gewählt. Bestehende Papiere bekommen sie
  beim Öffnen des Portfolios aus der Ticker-Liste; das Status-Log meldet
  übernommene und unbekannte Währungen.
- **"Tageswerte beim Speichern neu abrufen"** in "Aktie editieren": holt
  die ganze Historie neu und überschreibt die gelieferten Tage; ältere,
  nicht umgerechnete Tage werden gemeldet.

### Changed

- Die Ticker-Auswahl warnt bei einem Ticker in Fremdwährung nicht mehr,
  sondern weist auf die Umrechnung hin (Warnung nur noch bei unbekannter
  Währung).

## [1.41.3] - 2026-12-29

Grundlage für Tageswerte in Fremdwährung (Schritt 1 von 3). Noch ohne
Wirkung auf Abruf und Oberfläche; das Programm verhält sich wie vorher.

### Added

- **Devisenkurse und Herkunft je Tageswert in der Datenbank** (Database
  1.7.0). Neue Tabelle `fx_rates` für Devisen-Schlusskurse je Anbieter,
  Währung und Tag; je Tageswert halten `fx_currency` und `fx_rate_date`
  fest, ob und mit dem Kurs welchen Tages er umgerechnet wurde; je Papier
  nennt `daily_values_currency` die Währung der Tageswerte-Quelle (leer =
  EUR). Bestehende Portfolios bekommen alles beim nächsten Öffnen, ohne
  Datenumstellung.
- **`CurrencyConverter`**: rechnet Tageswerte einer Fremdwährung in EUR um
  (Kurs desselben Tages, sonst höchstens fünf Tage zurück und dann als
  vorläufig markiert; Unterwährungen wie GBX über das Pfund; ohne Kurs wird
  gar nichts umgerechnet) und rechnet vorläufige Werte mit dem genauen Kurs
  nach.
- **`FxRateRepository`** zum Speichern und Lesen der Devisenkurse;
  `DailyValuesRepository::findProvisional()` liefert die vorläufig
  umgerechneten Tageswerte eines Papiers.

## [1.41.2] - 2026-12-25

### Changed

- **Toleranzen der Stückzahl auf fünf Nachkommastellen.** Die
  Stückzahlprüfung der Dividenden (1e-4 → 1e-5) und der Berechnungsbericht
  samt Herleitung (0,00005 → 0,000005) vergleichen Stückzahlen jetzt so fein,
  wie sie seit 1.41.0 erfasst werden. Kurse behalten ihre bisherige
  Toleranz von 0,00005 über eine eigene Konstante. Erst jetzt umgestellt,
  weil die Datenbank nach der Reparatur aus den Belegen durchgängig
  fünfstellige Stückzahlen hat.

## [1.41.1] - 2026-12-23

### Fixed

- **Dividenden: Käufe am Ex-Tag in der Stückzahlprüfung.** Die Prüfung
  zählte nur Käufe vor dem Ex-Tag und meldete eine Abweichung, wenn die
  Abrechnung auch am Ex-Tag gekaufte Anteile enthielt — etwa bei einem
  Fonds-Sparplan, der genau am Ex-Tag ausgeführt wurde. Passt die
  Stückzahl nach dieser Regel nicht, prüft sie jetzt als Nächstes, ob Käufe
  desselben Depots am Ex-Tag die Differenz erklären; dann gilt die
  Stückzahl als passend. Erklären auch sie die Differenz nicht, bleibt die
  Meldung und nennt zusätzlich die Käufe am Ex-Tag.

## [1.41.0] - 2026-12-21

Stückzahlen mit fünf Nachkommastellen, wie auf den Belegen.

### Changed

- Stückzahlen (Anteile) werden überall mit fünf statt vier
  Nachkommastellen eingegeben und angezeigt: in den Formularen für Kauf,
  Verkauf, Dividende und "Aktie hinzufügen", in den Übersichten, Tooltips,
  Charts, Meldungen und im Berechnungsbericht. Die Spalte "Anteile" der
  Hauptübersicht zeigt fünf statt bisher zwei Stellen. Kurse bleiben bei
  vier Nachkommastellen.
- Die Stellenzahl steht an einer einzigen Stelle
  (`ValueFormatter::kVolumeDecimals`); alle Stückzahl-Anzeigen laufen über
  `formatVolume()`, die Eingabefelder über das neue
  `formatVolumeForInput()`.

### Fixed

- Beim Bearbeiten von Kauf, Verkauf oder Dividende wurde die Stückzahl
  mit nur vier Nachkommastellen ins Feld geschrieben. Wer einen Eintrag
  öffnete und speicherte, kürzte eine fünfstellige Stückzahl aus dem Beleg
  (z. B. 0,56153 auf 0,5615) stillschweigend in der Datenbank.
  Bereits gekürzte Einträge behebt diese Version nicht; dafür ist eine
  eigene Reparatur aus den Belegen vorgesehen (siehe ARCHITECTURE.md,
  offener Punkt "Reparatur aus den Belegen").

## [1.40.0] - 2026-12-20

Die ISIN-Prüfung der Ticker-Liste gilt nur noch für Papiere mit Bestand.

### Changed

- Papiere ohne Bestand (komplett verkauft oder nie gekauft) brauchen keine
  gültige ISIN mehr: Der Starthinweis "Datenquellen prüfen" und das
  Status-Log melden sie nicht mehr. Im Reiter EODHD der API-Einstellungen
  bleiben sie sichtbar, mit dem neutralen Hinweis "keine ISIN (kein
  Bestand)" bzw. "ISIN ungültig (kein Bestand)"; die Zusammenfassung zählt
  sie als "ohne ISIN, kein Bestand". Wird ein solches Papier wieder gekauft,
  meldet der nächste Start die fehlende ISIN erneut.
- Den Bestand liefert `ShareCalculator` mit derselben Regel wie der Hinweis
  "Aktien ohne Tageswerte" (`ShareUpdateRules::requiresDailyValues()`).
- Tests: `tst_tickercatalog`, `tst_apisettingsform` (jetzt mit
  `ShareCalculator` und den Repositories) und `tst_mainwindow` erweitert.

## [1.39.0] - 2026-12-17

Erweiterung der Ticker-Liste je ISIN (EODHD): ausgeschriebene Börsennamen und
Auswahl der Ticker im Reiter EODHD.

### Added

- Tooltip je Ticker in der Auswahlliste von "Aktie hinzufügen"/"Aktie
  editieren" und im Grid des Reiters EODHD: Kürzel, Börse ausgeschrieben,
  Währung und Art, letzter Schlusskurs.
- EODHD-Börsenliste (`/api/exchanges-list`) als Datei `eodhd-exchanges.json`
  neben der settings.ini; Knopf "Börsenliste laden" im Reiter EODHD. Fehlt die
  Datei und ist ein EODHD-Schlüssel hinterlegt, fragt die Anwendung bei jedem
  Start, ob sie jetzt geladen werden soll.
- Grid im Reiter EODHD: Spalte "Gefundene Ticker" mit Dropdown je Papier.
  Bei Papieren, deren Tageswerte schon über EODHD mit Kürzel kommen, lässt
  sich der Ticker dort wählen; "Speichern" stellt nach einer
  Sicherheitsabfrage alle geänderten Papiere um. Bei allen anderen Papieren
  (auch EODHD mit eigener URL) ist die Liste nur zum Ansehen.
- Startdialoge "Datenquellen prüfen" und "EODHD-Börsenliste" mit den
  Gruppenboxen "Hinweis" und "EODHD-Status". Der Status hat denselben
  Wortlaut wie die Zeile im Status-Log, bei Warnung orange bzw. rot, sonst
  in der Textfarbe. Die Frage zur Börsenliste wartet dafür auf das
  Kontingent und entfällt, wenn es erschöpft ist. `OwnMessageBox` nimmt
  dafür Gruppenboxen (Titel, Text, Farbe) entgegen.
- Neue Klassen `ExchangeCatalog` und `EodhdExchangeListQuery`, Test
  `tst_exchangecatalog`; Erweiterungen in `tst_parser`, `tst_ownmessagebox`,
  `tst_tickercatalog`, `tst_apisettingsform`, `tst_shareaddform` und
  `tst_mainwindow`.

### Changed

- Die Zeile "EODHD-Status: ..." im Status-Log und im Reiter EODHD hat
  denselben Wortlaut wie die Startdialoge (bisher "1 von 20 Abrufen heute
  verbraucht, noch 19 (+ ... Zusatz-Kontingent)").
- Parser 1.2.0 -> 1.3.0: Parsing-Typ `EodhdExchangeList`.

## [1.38.0] - 2026-12-16

Ticker-Liste je ISIN (EODHD), Schritt 3 von 3: Auswahl in den
Aktien-Dialogen. Damit ist der offene Punkt "Ticker-Kürzel ermitteln und
Datenquellen prüfen" erledigt.

### Added

- "Aktie hinzufügen" und "Aktie editieren": Bei Tageswerten über EODHD wird
  der Ticker aus einer Auswahlliste gewählt (EUR zuerst, XETRA vor
  Frankfurt), dazu "Ticker suchen" bzw. "Liste neu laden", "Testabruf" (die
  letzten 14 Tage, speichert nichts) und eine Statuszeile mit Warnung bei
  Fremdwährung und dem Hinweis "existiert nicht mehr" samt Vorschlag. "eigene
  URL" bleibt als Ausweg.
- Ergebnisse von Suche und Testabruf landen nach dem Dialog im Status-Log,
  danach das EODHD-Kontingent.
- "Aktie editieren": Eine fehlende ISIN lässt sich nachtragen; geprüft
  werden Format, Prüfziffer und Doppelte.

### Changed

- "Aktie hinzufügen": Die ISIN muss eine gültige Prüfziffer haben und wird
  normalisiert gespeichert; das Feldsymbol prüft schon beim Verlassen des
  Feldes. Bei EODHD-Tageswerten gilt nur ein Ticker aus der Liste als
  gewählt.
- Kennt EODHD beim Testabruf das Kürzel nicht, wird die ISIN zur neuen Suche
  vorgemerkt; das gespeicherte Kürzel bleibt unverändert.

## [1.37.0] - 2026-12-16

Ticker-Liste je ISIN (EODHD), Schritt 2 von 3: Reiter EODHD, Starthinweis
und Kontingent im Status-Log. Die Auswahl in den Aktien-Dialogen folgt mit
1.38.0.

### Added

- Dialog "API-Einstellungen", Reiter EODHD: Gruppe "Ticker-Liste" mit
  Kontingent, Warnschwelle für das Zusatz-Kontingent, Übersicht aller Papiere
  (Aktie, ISIN, gewählter Ticker, Währung, letzte Suche, Hinweis) und den
  Knöpfen "Offene aktualisieren", "Alle neu abfragen" und "Lauf abbrechen".
  Gesucht wird eine ISIN nach der anderen, jedes Ergebnis wird sofort
  gespeichert. Bei erschöpftem Kontingent endet der Lauf sauber, der nächste
  macht bei den offenen ISINs weiter. Während eines Laufs lässt sich der
  Dialog nicht schließen.
- Status-Log: Zeile "EODHD-Status: …" mit dem Kontingent beim Start, nach dem
  Öffnen eines Portfolios, nach jeder Aktualisierung und nach dem Dialog
  "API-Einstellungen", sofern ein EODHD-Schlüssel hinterlegt ist. Grau,
  solange Tages-Abrufe übrig sind, danach orange bzw. rot je nach
  Zusatz-Kontingent und Warnschwelle; rot, wenn die Abfrage fehlschlägt.
- Warnschwelle für das Zusatz-Kontingent (Standard 200) in der settings.ini als
  `API/Eodhd/ExtraLimitWarning`, nur wenn sie abweicht.
- Starthinweis nach dem Laden eines Portfolios: Einträge im Status-Log zu
  Papieren ohne gültige ISIN, offenen Ticker-Suchen und Tickern, die es nicht
  mehr gibt; dazu ein gemeinsamer Hinweis, der auf Wunsch den Reiter EODHD
  öffnet und "Offene aktualisieren" startet. Kein Dialog, wenn nur offene
  Suchen anstehen und das Kontingent erschöpft ist.
- Neue Klassen `EodhdUserStatusQuery`, `TickerListUpdater` und
  `TickerListPanel`; `TickerCatalog` um Auswahl der ISINs, Übersicht und
  `quotaExhausted()` erweitert.
- Tests `tst_eodhduserstatusquery` und `tst_tickerlistupdater`;
  Erweiterungen in `tst_tickercatalog`, `tst_appsettings`,
  `tst_apisettingsform` und `tst_mainwindow`.

### Changed

- Kennt EODHD das Kürzel einer Aktie beim Tageswerte-Abruf nicht (HTTP 404
  bzw. "Ticker Not Found."), wird ihre ISIN für eine neue Ticker-Suche
  vorgemerkt; die Fehlermeldung sagt das. Das Kürzel bleibt unverändert,
  "Alle aktualisieren" bricht wie bisher ab.
- Die EODHD-Statusabfrage ist wie die modalen Start-Dialoge prozessweit
  gesperrt, bis `main.cpp` sie freischaltet
  (`MainWindow::setEodhdStatusQueryEnabled()`), damit Tests weder ins echte
  Netz gehen noch zusätzliche Anfragen zählen.

## [1.36.1] - 2026-12-16

Datenschicht der Ticker-Liste je ISIN (EODHD), Schritt 1 von 3 des
Konzepts "Ticker-Liste je ISIN (EODHD)". Noch ohne Oberfläche: Die neuen
Teile werden erst mit 1.37.0 (Reiter EODHD, Starthinweis, Kontingent) und
1.38.0 (Aktien-Dialoge) genutzt.

### Added

- Modell `ShareTicker` und `TickerSearchState` (`app/models/ShareTicker.h`).
- `ShareTickerRepository`: Ticker-Liste je ISIN ersetzen, lesen, als "neu
  suchen" markieren und nicht mehr genutzte Listen aufräumen.
- `IsinValidator`: Format und Prüfziffer einer ISIN (Grundlage für die
  Pflicht-ISIN in den Aktien-Dialogen).
- `TickerCatalog`: Reihenfolge der Auswahlliste (Euro zuerst, XETRA vor
  Frankfurt), Abgleich eines gespeicherten Kürzels mit der Liste, Vorschlag
  bei genau einem anderen Ticker an derselben Börse, Farbe und Text der
  EODHD-Kontingentzeile für das Status-Log.
- Tests `tst_isinvalidator`, `tst_tickercatalog`,
  `tst_sharetickerrepository`; Erweiterungen in `tst_parser` und
  `tst_database`.

### Changed

- Database 1.5.0 -> 1.6.0: neue Tabellen `share_tickers` und
  `share_ticker_searches` (kommen ohne Migration auch in bestehende
  Portfolios).
- Parser 1.1.0 -> 1.2.0: EODHD-Suche je ISIN, EODHD-Nutzerstatus und
  Erkennung "Kürzel unbekannt".

## [1.36.0] - 2026-12-14

### Added

- Dialog "Aktie editieren": Kopier-Knöpfe hinter WKN, ISIN,
  Details-Webseite und den beiden Datenquellen-URLs. Kopiert wird der Text
  wie angezeigt (Schlüssel bleibt maskiert); jedes Kopieren erscheint im
  Status-Log.
- Neues Icon `edit_info_24.png` (IconProvider und resources.qrc).

### Changed

- Dialog "Aktie hinzufügen": Die Starthöhe richtet sich nach dem Formular,
  begrenzt auf den Bildschirm, damit ohne Scrollbar alles sichtbar ist. Die
  Datenquellen stehen in zwei Gruppen "Datenquelle Markt-Werte" und
  "Datenquelle Tages-Werte" mit kurzen Beschriftungen.
- Dialog "Aktie editieren": GroupBoxen so breit wie in "Aktie hinzufügen"
  (700 px); die Datenquellen stehen wie dort in zwei eigenen Gruppen
  "Datenquelle Markt-Werte" und "Datenquelle Tages-Werte" statt in
  "Allgemein". Speichern/Schließen stehen jetzt unter allen Gruppen. Fällt
  der Umstell-Hinweis weg (oder kommt hinzu), passt sich die Höhe des
  Dialogs an.
- Dialog "API-Einstellungen": Je Reiter eine Gruppe "Markt-Werte" und
  "Tages-Werte", jeweils mit Vorlage, Hinweis und Vorschau; Schlüssel und
  Beispiel-Kürzel stehen oben. Der Dialog ist breiter (Start 1200 px) und
  ohne leeren Platz unter "Genutzt von". Unter jeder Vorschau zeigt eine
  Statuszeile "Vorlage in Ordnung." oder den Fehler, in den Farben der
  positiven bzw. negativen Zahlen der Übersicht (auch der Fehler-Rahmen des
  Felds). Beide Reiter sehen gleich aus; beim EODHD-Kurs ist nur
  alles gesperrt und als "noch nicht unterstützt" beschriftet.
- Aktien-Dialoge: Der Schlüssel-Stand lautet nur noch "hinterlegt", ohne
  Haken-Zeichen.
- Dialog "Aktie editieren": Der Hinweis "Diese URL passt zur Vorlage." hat
  hinter dem Knopf ein Info-Icon (`edit_info_24.png`) statt des Zeichens "ℹ"
  vor dem Text.
- Doku: Neuer offener Punkt "Farben zentral und benannt" in ARCHITECTURE.md
  (Ist-Zustand aller Farbstellen, Probleme, Lösungsidee, offene Fragen).
- Doku: Neuer offener Punkt "Ticker-Kürzel ermitteln und Datenquellen
  prüfen" in ARCHITECTURE.md.
- Doku: In ARCHITECTURE.md, "Offene Punkte", ist der Punkt "Komplette
  Depotbewertung: Herleitung in aufklappbaren Gruppen" nachgetragen, mit
  Ziel, geplanten Schritten, Entscheidungen vom 24.11.2026 und den drei
  offenen Fragen. Er stand bisher nur im Chat vom 24.11.2026. Der Abschnitt
  "EODHD auch für den aktuellen Kurs" nennt jetzt die nötige
  Standard-Kurs-Vorlage in `ShareApiUrl::defaultTemplate()`.

## [1.35.0] - 2026-12-12

### Added

- Zentrale URL-Vorlagen, Schritt 3: Der Dialog "API-Einstellungen" hat je
  Quelle einen Reiter (Yahoo, EODHD) mit API-Schlüssel, Kurs- und
  Tageswerte-Vorlage, Knopf "Standard", Prüfung, Vorschau mit einem
  Beispiel-Kürzel und der Angabe, wie viele Aktien die Quelle nutzen (davon
  mit eigener URL). Eine geänderte Vorlage wirkt ohne neuen Build für alle
  Aktien mit Kürzel.
- In der settings.ini steht eine Vorlage nur, wenn sie vom Standard abweicht
  (`API/<Quelle>/<Verwendung>`); "Standard" entfernt den Eintrag wieder.

### Changed

- Menü "API-Einstellung": "Yahoo Finance..." und "EODHD..." öffnen jetzt
  denselben Dialog direkt auf dem passenden Reiter statt eines einzelnen
  Schlüssel-Feldes.
- Vorlagen dürfen auch den hinterlegten Schlüssel-Text nicht enthalten.
- Die URL-Vorschau in den Aktien-Dialogen und im Dialog "API-Einstellungen"
  zeigt bei EODHD den Schlüssel-Parameter mit `***` an der Stelle, an die er
  beim Abruf kommt (`…&from=2025-12-13&api_token=***`). So lässt sich die URL
  kopieren und nach Einsetzen des Schlüssels z. B. mit curl testen; der echte
  Schlüssel erscheint nie. Bei Yahoo geht der Schlüssel als Header
  `X-API-KEY`, der Tooltip der Vorschau sagt das.

## [1.34.0] - 2026-12-12

### Added

- Zentrale URL-Vorlagen, Schritt 2: Eine Aktie kann für Kurs und Tageswerte
  statt einer eigenen URL ein Kürzel tragen (z. B. `EUNL.XETRA`,
  `LU1508476725.EUFUND`, `AZHB.F`). Die URL entsteht dann beim Abruf aus der
  Vorlage der Quelle; eine geänderte Vorlage wirkt für alle Aktien mit
  Kürzel. Vorlagen gibt es für Yahoo (Kurs und Tageswerte) und EODHD
  (Tageswerte); OnVista und Regex arbeiten weiter nur mit eigener URL. In
  diesem Schritt sind die Vorlagen fest eingebaut, änderbar werden sie im
  nächsten Schritt.
- Aktien-Dialoge: je Datenquelle Kürzel, bei Bedarf Zusatz, Häkchen "eigene
  URL" und eine Vorschau der entstehenden URL. Bei EODHD und einem Fonds mit
  ISIN wird das Kürzel `<ISIN>.EUFUND` vorbelegt; bei gleicher Quelle für Kurs
  und Tageswerte wird ein eingetragenes Kürzel übernommen.
- "Aktie bearbeiten": Passt eine gespeicherte eigene URL zur Vorlage, bietet
  ein Knopf an, auf das Kürzel umzustellen. Umgestellt wird nur von Hand und
  erst mit "Speichern"; bestehende Aktien laufen unverändert weiter.

### Changed

- Die Aktien-Dialoge zeigen den API-Schlüssel nicht mehr im Klartext,
  sondern nur, ob er hinterlegt ist ("hinterlegt ✓", "fehlt – …",
  "nicht hinterlegt", "nicht nötig").
- Datenbank 1.5.0: vier neue Spalten in `shares` für Kürzel und Zusatz;
  bestehende Portfolios bekommen sie beim Öffnen, die gespeicherten URLs
  bleiben unverändert.

## [1.33.1] - 2026-12-12

### Changed

- Umbau ohne Verhaltensänderung: Der Bau der Abruf-URLs für Kurs und
  Tageswerte steht jetzt in `app/utils/ShareApiUrl.h` statt im Hauptfenster
  (`MainWindow::buildDailyValuesUrl()` und die Kurs-URL-Zeile in
  `startRefreshForShare()`). Erster Schritt der zentralen API-URL-Vorlagen.
- Der URL-Bau bekommt das heutige Datum übergeben, statt es selbst zu lesen.
  Die Tests dazu stehen im neuen Testziel `tst_shareapiurl` und prüfen die
  Zeitfenster an festen Daten, einschließlich der Grenzfälle "genau ein
  Monat" und "genau 60 Monate"; das Restrisiko an Monatsenden entfällt.

## [1.33.0] - 2026-12-11

### Added

- Neue Tageswerte-Quelle EODHD (eodhd.com) für Aktien, ETFs und Fonds.
  Anlass: OnVista sperrt seit Dezember 2026 den Abruf der Tageswerte für
  Programme ohne Browser-Sitzung (HTTP 429). Auswahl "ApiEodhd" in der
  Tageswerte-Liste beim Anlegen und Bearbeiten einer Aktie, URL-Vorlage wie
  `https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from={0}`. Ohne vorhandene
  Tageswerte wird die maximale Historie abgerufen, danach ab dem letzten
  gespeicherten Tag. Der aktuelle Kurs kommt vorerst weiter von OnVista.
- Menü "API-Einstellung": neuer Eintrag "EODHD..." für den API-Schlüssel
  (`API/KeyEodhd` in der settings.ini).
- Verständliche Fehlermeldungen bei abgelehnten Abrufen: Der HTTP-Status
  entscheidet über den Text (Schlüssel ungültig, nicht im Tarif, Kürzel
  unbekannt, Kontingent erschöpft, Störung beim Anbieter), ergänzt um die
  Meldung des Anbieters (z. B. "— Anbieter: Unauthenticated").

### Changed

- "Alle aktualisieren" bricht jetzt auch bei Fehlern vor dem Abruf ab:
  ungültige Tageswerte-URL, fehlender API-Schlüssel oder eine Kurs-Quelle
  ohne Kurse. Vorher lief der Durchlauf bei einer ungültigen Tageswerte-URL
  weiter.
- Die Zuordnung von Quelle zu API-Schlüssel und Parser steht an einer Stelle
  (`app/utils/ShareApiSource.h`) statt viermal als Weiche "Yahoo, sonst
  OnVista" im Code.
- Dialog "Aktie hinzufügen": Die Quellen-Auswahl wird über den hinterlegten
  Wert gelesen statt über die Listenposition, und das API-Schlüssel-Feld
  zeigt wie im Bearbeiten-Dialog den Schlüssel aus den Einstellungen an
  (nur lesend; eine Eingabe dort wurde nie übernommen).
- Der API-Schlüssel erscheint nicht in Statuszeile und Log: Qts
  Fehlertexte enthalten die komplette Anfrage-URL, der Schlüssel wird darin
  durch `***` ersetzt. In den gespeicherten URL-Vorlagen steht er nie.
- Parser-Bibliothek 1.1.0, siehe `libs/parser/CHANGELOG.md`.

## [1.32.0] - 2026-11-19

### Added

- Aktiendetails-Dialog: neuer Tab "Käufe" direkt nach "Gewinne / Verluste",
  in beiden Modi. Er zeigt dieselbe Übersicht wie der Käufe-Editier-Dialog
  (Übersicht nach Jahren mit Anteilen und Einzahlung, Jahres-Tabs mit Datum,
  Anteilen, Kurswert, Gebühren, Einzahlung und Dokument samt Vorschau). Im
  Marktwert-Modus ist die Einzahlung der Kaufwert ohne Gebühren, die Spalte
  "Gebühren" zeigt "-".

### Changed

- Käufe-Editier-Dialog und Tab "Käufe" nutzen dieselbe Funktion
  (`OverviewTabFiller::fillBuys()`). Ohne Käufe zeigt auch der
  Editier-Dialog jetzt die Übersicht mit dem Hinweis "Keine Käufe
  vorhanden." statt eines leeren Bereichs.

## [1.31.2] - 2026-11-19

### Changed

- Umbau: Die Übersichten der Verkäufe, Dividenden und Kosten (Übersicht nach
  Jahren und Jahres-Tabs) standen doppelt im Code, je einmal im
  Editier-Dialog und nachgebaut im Aktiendetails-Dialog. Beide nutzen jetzt
  dieselbe Klasse `OverviewTabFiller`. Die Berechnungen bleiben unverändert.
- Dabei angeglichen: Ohne Einträge zeigen beide Dialoge jetzt die Übersicht
  mit "0,00 €" und dem Hinweis "Keine Verkäufe vorhanden." (bzw. Dividenden,
  Kosten) statt eines leeren Bereichs. In den Kosten-Jahres-Tabs des
  Editier-Dialogs stehen die Beträge mit " €" und in der Fußzeile "-" in der
  Dokument-Spalte; im Aktiendetails-Dialog ist die Spalte "Jahr" der
  Kosten-Übersicht so breit wie in den übrigen Übersichten.
- Build: `widgets/CollapsibleSection.h` in `app/CMakeLists.txt` aufgeführt
  wie die übrigen Header unter `widgets/`, damit er im Projektbaum der IDE
  erscheint. Am Programm ändert sich nichts.

## [1.31.1] - 2026-11-18

### Changed

- Tab "Depot- vs. Marktwert": Teiler und Gruppen zum Aufklappen liegen jetzt
  mit in der Groupbox der Gegenüberstellung, statt frei darunter zu stehen.
  Ein Rahmen umschließt damit den ganzen Block; Verhalten und Inhalt sind
  unverändert.
- Die Tabellen in den Gruppen füllen die volle Breite: Textspalten wie
  Datum und Depot bleiben so breit wie ihr Inhalt, die Zahlenspalten teilen
  sich den übrigen Platz gleichmäßig. In "Bestand (heutige Skala)" nimmt
  die Textspalte den Rest auf.

## [1.31.0] - 2026-11-18

### Added

- Tab "Depot- vs. Marktwert": Unter dem Teiler steht ein eigener
  Bildlaufbereich mit Gruppen zum Aufklappen. Neu sind je Aktie die Gruppen
  Käufe, Verkäufe, Dividenden, Kosten und Splits mit den Spalten und
  Summenzeilen des Berechnungsberichts sowie "Bestand / FIFO" mit
  gespeicherter und nach FIFO nachgerechneter Verkaufsmenge je Kauf und den
  fünf Bestandszeilen. Jede Kopfzeile zeigt auch zugeklappt eine Kurzinfo,
  z. B. Anzahl und Summe oder "2 Käufe abweichend".

### Changed

- Abgleich und Auffälligkeiten des Tabs sind ebenfalls Gruppen. Bei jeder
  Auswahl gilt: Abgleich offen, Auffälligkeiten offen, sobald es einen
  Eintrag gibt, jede Gruppe mit Abweichung offen, alle übrigen zu. Der
  Zustand wird nicht gespeichert.
- Eine Abweichung zwischen gespeicherter und nach FIFO nachgerechneter
  Verkaufsmenge zeigt sich nur in "Bestand / FIFO"; sie zählt nicht als
  Auffälligkeit, Bericht und Symbole der Aktienliste bleiben unverändert.

## [1.30.1] - 2026-11-17

### Changed

- Umbau ohne Verhaltensänderung: Die Zahlen der Tabellen Käufe, Verkäufe,
  Dividenden und Kosten sowie des Blocks "Bestand (heutige Skala)" im
  Berechnungsbericht rechnet jetzt `CalculationBreakdown` (`buyTable()`,
  `saleTable()`, `dividendTable()`, `brokerageTable()`, `stockSummary()`);
  auch die FIFO-Nachrechnung (`replayFifoSold()`) liegt jetzt dort. Der
  Bericht formatiert nur noch, sein Text bleibt unverändert. Vorbereitung
  dafür, dass der Tab "Depot- vs. Marktwert" dieselben Tabellen zeigt.
- Dokumentation: Die offenen Punkte stehen jetzt an genau einer Stelle,
  unter "Offene Punkte" in `ARCHITECTURE.md`, mit einer Übersichtstabelle
  samt Priorität. Zwei Punkte, die bisher nur in Notizen ausserhalb des
  Repositorys standen, sind dort nachgetragen. Die Zählung der Testziele ist
  abgeglichen (55) und in beiden Dokumenten korrigiert. Am Programm ändert
  sich nichts.
- Dokumentation: Das Vorgehen beim Auslagern einer Testklasse in ein eigenes
  Ziel steht jetzt in `TESTING.md` unter "Konventionen", das Ergebnis der
  Prüfung von v1.30.0 mit echten Daten in `ARCHITECTURE.md`. Beides stand
  bisher nur in Notizen ausserhalb des Repositorys.
- Dokumentation: Neuer offener Punkt "Kennzahl Gewinn seit Kauf auf
  Netto-Kapital" aus dem Vergleich mit einem anderen Depot-Programm
  (09.11.2026), samt Ergebnis der Analyse: keine Korrektur nötig.
- Qt in allen Jobs von Build-Pipeline und Paketierung von 6.7.0 auf 6.8.3
  (LTS) angehoben; Windows-Jobs nutzen dafuer das MSVC-2022-Paket statt
  MSVC 2019. Installer und AppImage enthalten damit Qt 6.8.3. Am Verhalten
  der Anwendung aendert sich nichts.
- Der Linux-Build der Pipeline laeuft wieder auf `ubuntu-latest` statt fest
  auf `ubuntu-24.04`. Qt 6.7.0 scheiterte mit dem GCC von Ubuntu 26 am
  Linker; der Fehler ist ab Qt 6.7.3 behoben. Der AppImage-Build bleibt
  bewusst auf `ubuntu-22.04` (Linux Mint 21).
- Build-Pipeline beschleunigt: apt installiert nur noch `poppler-utils`,
  gebaut wird mit `--parallel 4` statt 2, die Build-Jobs nutzen ccache und
  alle Jobs einen Qt-Cache. Paketierung ohne ccache, mit eigenem
  Qt-Cache. Gemessen: Build & Test mit warmem Cache 2:44 (Linux) bzw.
  4:01 (Windows) statt 17:50 bzw. 31:35.

### Removed

- Der Platzhalter `app/forms/ChartForm/ChartForm.h`/`.cpp` ist entfernt. Er
  enthielt nur einen Kommentar, stand in keiner `CMakeLists.txt` und wurde
  nirgends eingebunden; der Aktien-Chart liegt in `ModelChart`,
  `PresenterChart` und `ViewChart`. Am Programm ändert sich nichts.

## [1.30.0] - 2026-11-01

### Added

- Depotwert- und Marktwert-Chart zeigen je zwei Linien, entsprechend den
  Spaltengruppen der Tabellen: "Komplett (alle Aktien)" und "Aktuell (im
  Depot)". Neu sind im Depotwert-Chart die Entwicklung der am jeweiligen Tag
  gehaltenen Stuecke (wie "Aktuelle Entwicklung", inkl. anteiliger
  Kaufkosten, ohne Dividenden; endet auf "Entwicklung (gesamt)") und im
  Marktwert-Chart der Marktwert plus alle Verkaeufe brutto (wie "Kpl.
  Marktwert"; endet auf dem gleichnamigen Footer).
- Block "Kurven" unter "Zeitraum" mit zwei Haekchen zum Ein- und Ausblenden
  der Linien; Farbsymbole statt Legende, mindestens eine Linie bleibt
  sichtbar, die Auswahl wird je Chart gespeichert.
- Die neue Depotwert-Linie ist nach Vorzeichen dunkelblau bzw. hellblau
  eingefaerbt, die neue Marktwert-Linie grau-gruen.
- Tooltip und Tab-Tooltip nennen die Werte beider Linien; der
  Diagnose-Export hat Spalten fuer die neuen Linien.
- Berechnungsbericht und Tab "Depot- vs. Marktwert" gleichen die neuen
  Linien je Aktie und gegen die Footer ab.

## [1.29.1] - 2026-10-31

### Fixed

- Berechnungsbericht und Tab "Depot- vs. Marktwert": Die Aktien, die im
  Abgleich Footer gegen Chart als Erklaerung dienen, heissen jetzt "Aktien
  ohne Kursdaten" statt "Aktien ohne Tageswerte". Seit den Ersatzkursen in
  1.29.0 sind das nur noch Aktien ohne Tageswerte und ohne Transaktionen;
  die alte Bezeichnung passte nicht mehr. Die Werte sind unveraendert.

## [1.29.0] - 2026-10-31

### Changed

- Depotwert- und Marktwert-Chart bewerten am rechten Rand mit dem aktuellen
  Kurs der Aktie, wie die Tabellen und Footer. Ist der letzte Kursabruf
  neuer als der letzte Tageswert, kommt ein zusaetzlicher Punkt hinzu; am
  selben Tag ersetzt der aktuelle Kurs den Schlusskurs; ist er aelter,
  gilt weiter der Tageswert. Beide Charts enden damit auf den
  Footer-Werten, und die Hinweise "durch Kurs erklaert" im Tab "Depot- vs.
  Marktwert" und im Berechnungsbericht entfallen in diesem Fall.
- Ein Chart-Punkt mit aktuellem Kurs traegt im Tooltip "(aktueller Kurs)"
  hinter dem Datum.
- Berechnungsbericht und Tab "Depot- vs. Marktwert" nennen beim Chartwert,
  ob es der aktuelle Kurs oder der Schlusskurs ist.
- Der Aktien-Chart in den Aktiendetails bleibt bewusst beim Schlusskurs.
- Aktien ohne Tageswerte fallen nicht mehr aus den Portfolio-Charts heraus,
  sondern werden mit den Kursen ihrer eigenen Kaeufe und Verkaeufe bewertet
  (Ersatzkurse). Nach einem Verkauf endet ihr Beitrag im Depotwert-Chart
  damit genau auf der Kompletten Entwicklung der Tabelle. Die Warnzeile
  unter den Charts entfaellt; Bericht, Tab "Depot- vs. Marktwert" und
  Diagnose-Export kennzeichnen Ersatzkurse, und je solcher Aktie bleibt ein
  Hinweis statt der bisherigen Abweichung.
- Der Diagnose-Export der Charts nennt im dritten Block in der Spalte
  "Kursart", ob der Kurs ein Schlusskurs, der aktuelle Kurs oder ein
  Ersatzkurs ist.
- Die Startwarnung fuer Aktien im Bestand ohne Tageswerte erklaert, dass
  diese in den Charts nur angenaehert bewertet werden.

### Fixed

- Abgleich im Tab "Depot- vs. Marktwert" und im Berechnungsbericht: bei
  vollstaendig verkauften Aktien wird ein Kursunterschied zwischen Tabelle
  und Chart nicht mehr gemeldet, da der Kurs ohne Bestand in keinen Wert
  eingeht.

## [1.28.0] - 2026-10-30

### Added

- Neuer Tab "Depot- vs. Marktwert" an letzter Stelle, immer sichtbar. Er
  stellt Marktwert- und Depotwert-Sicht nebeneinander, je Aktie (14 Zeilen
  wie im Berechnungsbericht) und fuer beide Footer (10 Zeilen), mit
  Differenz, Rechenweg und der Spalte "Fliesst ein in": an welcher Stelle
  der Tabs "Kompletter Depotwert" und "Kompletter Marktwert", ihrer Footer
  und der Charts der Wert erscheint. Darunter der Abgleich gegen die Charts
  und die Auffaelligkeiten. Links eine Auswahl "Gesamt / Footer", "Im
  Bestand" und "Vollstaendig verkauft" mit Markierung fuer Abweichungen und
  Hinweise. Stand ist immer heute.
- Der Tab hat einen Knopf "Bericht speichern...", der den
  Berechnungsbericht wie ueber das Hilfe-Menue schreibt; damit ist der
  Bericht auch ohne `Debug/ShowDiagnostics` erreichbar.

### Changed

- Gegenueberstellung, Footer-Werte, Abgleich gegen die Charts und
  Auffaelligkeiten des Berechnungsberichts kommen aus dem neuen
  `CalculationBreakdown`, demselben Zeilenmodell wie der neue Tab. Der
  Berichtstext bleibt unveraendert.

## [1.27.0] - 2026-10-26

### Added

- Berechnungsbericht als Textdatei (Hilfe -> "Berechnungsbericht
  speichern..."), sichtbar nur mit `Debug/ShowDiagnostics`. Er listet je
  Aktie, auch fuer vollstaendig verkaufte, alle Transaktionen, den Bestand mit
  FIFO-Nachrechnung, alle Tabellenwerte mit Rechenweg und die Chartwerte,
  danach eine Gesamtuebersicht mit beiden Footern, den Chart-Endwerten und
  allen Abweichungen. Dient der Analyse der Abweichung zwischen dem Tab
  "Kompletter Marktwert" und dem Marktwert-Chart.
- Im Bericht stehen Marktwert- und Depotwert-Sicht je Aktie nebeneinander
  mit Differenzspalte und dem Rechenweg rechts neben jeder Zeile; die Kaeufe-Tabelle zeigt je Kauf die zugeordneten
  Kosten und den Kaufwert mit Kosten, eine Summenzeile und Einheiten an allen
  Werten. Verkaeufe, Dividenden (Steuern aufgeschluesselt) und Kosten
  ebenfalls mit Summenzeile und Einheiten. Lange Tabellen wiederholen alle
  40 Zeilen ihre Titelleiste.
- Der Bericht wird zweimal geschrieben: mit Realwerten unter dem gewaehlten
  Namen und anonymisiert daneben ("-anonymisiert"). Ersetzt werden
  Aktiennamen, WKN, ISIN, Depotnummern und der Portfolio-Pfad; Betraege,
  Kurse, Stueckzahlen und Daten bleiben unveraendert.

### Fixed

- Marktwert rechnet durchgaengig "rein Kurs": Kpl. Marktwert = Kurswert +
  Verkaeufe brutto (Stueck x Verkaufskurs), Komplette Entwicklung = Kpl.
  Marktwert - Kpl. Einzahlung, ohne Kosten, Steuern und Dividenden. Bisher
  wurde der realisierte Gewinn MIT Kosten und Steuern auf die Einzahlung OHNE
  Kosten gerechnet.
- Footer "Aktueller Depotstand" im Tab "Kompletter Marktwert" zeigt die Summe
  der Kurswerte wie im Depotwert-Tab. Bisher kam der realisierte Gewinn
  hinzu, bei leerem Depot also ein Betrag ungleich 0.
- Detailansicht einer Aktie, Box "Aktuell" (beide Modi): nur noch der
  Bestand, Bestandswert - Einzahlungen (Bestand) = Gewinn / Verlust
  (aktuell) mit Entwicklung in Prozent. Dividenden und Verkaufsgewinne stehen
  nur noch in der Box "Gesamt". Box "Gesamt" im Marktwert-Modus und der Tab
  "Gewinne / Verluste" im Marktwert-Modus rechnen ohne Steuern.
- Depotwert-Chart: der Prozentwert bezieht sich auf das eingesetzte Kapital
  mit Kauf- und freistehenden Kosten, wie "Kpl. Einzahlung" im Footer. Am
  rechten Rand stimmen Chart und Footer damit auch im Prozentwert ueberein.
- Berechnungsbericht: Zeilen und Rechenwege folgen den neuen Regeln. Aktien
  ohne Tageswerte, die im Footer zaehlen, aber im Chart fehlen, gelten im
  Abgleich Footer gegen Chart als Erklaerung und erscheinen nicht mehr als
  Abweichung.

### Changed

- Die verbindlichen Rechenregeln fuer Depotwert und Marktwert stehen mit drei
  durchgerechneten Beispielen (vollstaendig verkauft, Teilverkauf, FIFO mit
  Kosten je Kauf) in ARCHITECTURE.md, "Rechenregeln Depotwert und Marktwert";
  jedes Beispiel ist als Test festgehalten.

## [1.26.0] - 2026-10-17

### Added

- Neuer Tab "Marktwert-Chart" direkt hinter "Kompletter Marktwert". Er zeigt
  den Wert der Aktien, die gerade im Depot liegen: ein Kauf wird mit
  Stueckzahl mal Kaufpreis eingebucht, danach zaehlt der Schlusskurs,
  verkaufte Stuecke fallen heraus (bei Teilverkauf nur die verkauften).
  Kosten, Steuern, Dividenden und Verkaufserloese fliessen nicht ein.
- Tooltip des Marktwert-Charts mit Datum und Wert in Euro, Tab-Tooltip mit
  Zeitraum und aktuellem Marktwert. Aktien ohne Tageswerte fehlen wie im
  Depotwert-Chart und werden in einer Warnzeile genannt.
- Diagnose-Export auch im Marktwert-Chart (hinter `Debug/ShowDiagnostics`);
  beide Exporte enthalten zusaetzlich eine Spalte "Marktwert".

### Changed

- Depotwert- und Marktwert-Chart teilen sich die gespeicherte
  Zeitraum-Einstellung. Gespeichert wird beim Programmende nur noch, wenn
  sich Interval oder Anzahl in dem jeweiligen Chart geaendert haben.
- Die Startwarnung zu Aktien ohne Tageswerte nennt jetzt beide Charts.

## [1.25.0] - 2026-10-17

### Added

- Aktien-Chart: vertikale Cursorlinie (magenta, gestrichelt) an der
  Mausposition. Sie springt von Datenpunkt zu Datenpunkt und markiert so den
  Tag, dessen Werte gerade angezeigt werden. Gilt auch fuer das
  Rechtsklick-Popup.

### Changed

- Aktien-Chart: der Tooltip erscheint, sobald die Maus irgendwo in der
  Zeichenflaeche steht, nicht mehr nur knapp an einer Kurve. Er zeigt das
  Datum und darunter die Werte aller sichtbaren Serien dieses Tages. Die
  Tooltips der Kauf-/Verkauf-Markerlinien bleiben unveraendert.

## [1.24.1] - 2026-09-26

### Fixed

- Aktien-Chart: die Entwicklung bei "Letzter Kauf" und "Letzter Verkauf"
  rechnete mit dem hoechsten Schluss-Kurs im angezeigten Zeitraum statt mit
  dem aktuellen Kurs. Im gemeldeten Fall stand dort 453,50 EUR statt 424,40
  EUR, Gewinn und Prozentwert fielen entsprechend zu hoch aus. Bezugskurs
  ist jetzt immer der juengste Tageswert der Aktie, auch wenn das
  Start-Datum zurueckgesetzt wurde. Die Min/Max-Angabe des Schluss-Kurses
  bleibt unveraendert.

## [1.24.0] - 2026-09-20

### Added

- Aktien-Chart und Depotwert-Chart merken sich Interval und Anzahl ueber
  einen Neustart hinweg, je Chart-Art getrennt. Details-Dialog und
  Rechtsklick-Popup teilen sich den Wert des Aktien-Charts. Das Start-Datum
  wird nicht gespeichert. Gespeichert wird beim Schliessen des Charts, beim
  Depotwert-Chart also beim Programmende. Neue Schluessel im Abschnitt
  `[Charts]` der `settings.ini`.
- Wird die Anzahl nur wegen zu kurzer Kurshistorie gekuerzt, bleibt der
  gewaehlte Wert erhalten und kehrt zurueck, sobald die Historie wieder
  reicht.

### Fixed

- Depotwert-Chart: nach einem Wechsel des Intervals, bei dem die Anzahl
  gekuerzt werden musste, wurde der Zeitraum noch mit der alten Anzahl
  berechnet und in der Kopfzeile angezeigt, waehrend die Spinbox schon den
  gekuerzten Wert zeigte.

## [1.23.0] - 2026-09-19

### Changed

- Depotwert-Chart: der Knopf "Diagnose speichern..." ist standardmaessig
  ausgeblendet. Er erscheint nur, wenn in `settings.ini` der neue Schluessel
  `Debug/ShowDiagnostics=true` gesetzt ist; die Aenderung greift nach einem
  Neustart. Der Schalter ist bewusst allgemein benannt, damit spaetere
  Diagnose-Funktionen ihn mitnutzen koennen.

## [1.22.2] - 2026-09-19

### Changed

- Interne Zusammenfuehrung: Aktien-Chart und Depotwert-Chart suchen den
  naechstgelegenen Datenpunkt fuer den Hover-Tooltip jetzt ueber denselben
  Helfer `ChartPointSearch` statt ueber zwei getrennte Kopien. Die
  Doppelung hatte den in 1.22.1 behobenen Fehler erst ermoeglicht, weil der
  Fix im Depotwert-Chart nicht auf den Aktien-Chart uebertragen worden war.
  Keine sichtbare Verhaltensaenderung.

## [1.22.1] - 2026-09-19

### Fixed

- Aktien-Chart (Details-Dialog und Rechtsklick-Popup): der Hover-Tooltip
  zeigte die Cursorposition statt des Datenpunkts, weil
  `QLineSeries::hovered()` Achsenkoordinaten liefert. An Kursspitzen lag der
  angezeigte Wert dadurch ueber dem Max-Wert der Legende (z. B. 191,0226 EUR
  statt 190,90 EUR). Der Tooltip rastet jetzt wie schon im Depotwert-Chart
  auf den naechstgelegenen Datenpunkt ein.

## [1.22.0] - 2026-09-18

### Changed

- **Unbekannte Depotnummern beim Laden sind jetzt ein Fehler.** Kauf-,
  Verkaufs- und Dividendendialog uebernahmen eine gespeicherte Depotnummer,
  die nicht in `Documents.xml` steht, bisher still als zusaetzlichen Eintrag
  der Auswahl; der Datensatz sah normal aus und liess sich unveraendert
  wieder speichern. Genau so blieb das Altformat "Nummer - Bank" lange
  unbemerkt. Jetzt bleibt der Wert sichtbar, markiert als "(nicht in
  Documents.xml)", das Feld wird rot, und gespeichert werden kann erst nach
  Wahl eines gueltigen Depots. Beim Durchblaettern sammeln sich keine
  Eintraege mehr an. Eine leere Depotnummer zeigt jetzt in allen drei
  Dialogen "bitte waehlen", statt das Depot des zuvor angesehenen Eintrags
  stehen zu lassen.

### Added

- **Die Stueckzahl-Pruefung bei Dividenden erklaert "0 Kaeufe".** Wurde kein
  einziger Kauf beruecksichtigt, nennt die Meldung jetzt die Depots, unter
  denen die Kaeufe der Aktie tatsaechlich liegen, und wie viele Kaeufe des
  gewaehlten Depots erst am oder nach dem Ex-Tag erfolgt sind.

## [1.21.11] - 2026-09-18

### Fixed

- **Dividenden liessen sich bei importierten Aktien nicht speichern.** Die
  Bestandspruefung am Ex-Tag meldete "Bestand 0,0000 Stk." und "0 Kaeufe",
  obwohl Kaeufe vorhanden waren. Die alte C#-Anwendung hatte die Depotnummer
  als "8006189848 - ING diba" gespeichert, der XML-Import uebernahm das
  unveraendert; heute ist die reine Nummer der Schluessel eines Depots. Jeder
  Vergleich ueber die Depotnummer ging deshalb an diesen Datensaetzen vorbei
  -- neben der Dividendenpruefung auch die FIFO-Zuordnung neuer Verkaeufe.

  Beim naechsten Oeffnen eines Portfolios werden solche Werte in Kaeufen,
  Verkaeufen und Dividenden auf die Nummer vor dem Bindestrich umgestellt
  (Database-Bibliothek 1.4.0, siehe `app/core/CHANGELOG.md`). Vorher legt die
  Anwendung neben der Portfolio-Datei eine Sicherung des alten Stands an,
  unabhaengig von den Backup-Einstellungen; ohne Sicherung wird nicht
  umgestellt. Ein Hinweis nennt Anzahl, Grund, die vorgenommenen Ersetzungen
  und den Pfad der Sicherung. Stueckzahlen, Kurse und Daten bleiben
  unveraendert.

  Der XML-Import kuerzt die Depotnummer kuenftig schon beim Einlesen und
  protokolliert das als INFO.

## [1.21.10] - 2026-09-11

### Removed

- **Verwaistes Verzeichnis `tests/widgets/` aufgeloest.** Es enthielt eine
  zweite Kopie von `tst_overviewtabwidget.cpp`, wurde aber mangels
  `CMakeLists.txt` nie kompiliert.

### Fixed

- **Zwei Testfaelle liefen sechs Wochen lang nicht.** Die tote Kopie war die
  neuere: sie enthielt zwei Pruefungen zur einheitlichen Grid-Selektionsfarbe
  (Feature vom 29.07.2026), die der gebauten Kopie fehlten. Sie sind jetzt
  Teil des laufenden Testziels. Das gepruefte Verhalten selbst war in
  Ordnung -- die Tests bestaetigen es, sie decken keine Regression auf.

## [1.21.9] - 2026-09-11

### Removed

- **`ShareDetailsForm.cpp/.h` geloescht.** Die beiden Dateien wurden nirgends
  kompiliert -- weder in `app/CMakeLists.txt` noch in einem Testziel gelistet,
  und kein `#include` verwies auf sie. Rest des ersten Anlaufs an der
  Aktien-Detailansicht, den das MVP-Trio um `ViewShareDetails` ersetzt hat.
  Keine Auswirkung auf die Anwendung.

## [1.21.8] - 2026-09-09

### Changed

- **Die Zahlenformatierung liegt vollstaendig in `ValueFormatter`.** Fuenf
  Formulare hatten je eine eigene, zeichengleiche `formatMoney()`, vier davon
  zusaetzlich ein eigenes `formatVolume()`; die Aktien-Detailansicht
  formatierte in Lambdas und freien Funktionen. Diese Kopien sind entfernt,
  alle rund 130 Aufrufstellen gehen jetzt ueber die zentrale Klasse.

  Reiner Umbau ohne sichtbare Aenderung -- mit einer Ausnahme, die schon in
  1.21.1 behoben wurde und hier nur nicht wiederkommen kann: das lokale
  `formatVolume()` der Aktien-Detailansicht stand jahrelang auf zwei statt
  vier Nachkommastellen, in einer Box, die "Anteile mal Kurs ergibt
  Bestandswert" rechnet. Genau diese Art Abweichung kann jetzt nicht mehr
  entstehen.

## [1.21.7] - 2026-09-09

### Added

- **Kosten und Aktiensplits melden unlesbare Zahleneingaben.** Damit gilt in
  allen sechs Formularen dieselbe Regel: ein Feldinhalt, der keine gueltige
  Zahl ist, ergibt nicht mehr stillschweigend 0,00, sondern bricht das
  Speichern mit einer eigenen Meldung ab.

  Diese beiden Dialoge haben keine Feldanzeige (keine Statussymbole je
  Zeile), deshalb nennt die Meldung die betroffenen Felder beim Namen --
  "Provision", "Verhaeltnis (neu)" -- statt auf rote Markierungen zu
  verweisen wie in den vier uebrigen Formularen.

  Ohne diese Pruefung liefe ein unlesbarer Wert in die bestehende
  Wertpruefung und bekaeme eine Begruendung, die nicht zutrifft:
  "mindestens ein Wert ... groesser als 0,00 EUR" beziehungsweise "Beide
  Seiten des Verhaeltnisses muessen groesser als 0 sein", obwohl etwas im
  Feld steht.

## [1.21.6] - 2026-09-08

### Fixed

- **Aus der Eingabe "20.02" wurde 2002.** Der Validator der Zahlenfelder
  deutete einen Punkt als Tausendertrennzeichen um, ohne die Gruppengroesse zu
  pruefen. Aus 20,02 EUR wurden damit 2002 EUR, stillschweigend um den Faktor
  100 daneben. Mit 1.21.5 war nur die abwegige Anzeige "2,00E+03" beseitigt,
  der Rechenfehler blieb.

  Ein Punkt ist in einem Zahlenfeld jetzt gar keine zulaessige Eingabe mehr:
  er laesst sich nicht tippen, Einfuegen wird abgewiesen, und Qt hat beim
  Verlassen des Feldes nichts mehr umzuschreiben. Damit gilt beim Eintippen
  genau die Regel, die `NumberParser` beim Lesen anwendet -- vorher setzte der
  Validator sie ausser Kraft, weil er dem Parser zuvorkam.

### Changed

- **Eingabefelder zeigen keine Tausendertrennzeichen mehr.** Ein Kauf zu
  2500 Stueck steht im Formular jetzt als "2500,0000" statt "2.500,0000". Das
  ist die Kehrseite der Aenderung oben: was die Anwendung selbst in ein
  Eingabefeld schreibt, muss dasselbe sein, was der Benutzer dort eintippen
  koennte -- sonst waere ihr eigener Text fuer ihren eigenen Validator
  ungueltig.

  Betrifft die editierbaren Zahlenfelder aller sechs Formulare. In Tabellen,
  Uebersichten und den nur anzeigenden Feldern (Kurswert, Endbetrag,
  Auszahlung, Gesamtgebuehren) bleibt das Trennzeichen -- dort ist es eine
  Lesehilfe und wird nie zurueckgelesen.

## [1.21.5] - 2026-09-07

### Fixed

- **Aus der Eingabe "20.02" wurde "2,00E+03".** `QDoubleValidator` steht ohne
  Zutun auf wissenschaftlicher Notation und haelt "2,00E+03" damit fuer eine
  gueltige Zahl -- er erzeugt sie auch selbst. Beim Verlassen des Feldes ruft
  Qt `fixup()` des Validators auf, liest den Text mit deutscher Locale, deutet
  den Punkt als Tausendertrennzeichen (ohne die Gruppengroesse zu pruefen) und
  schreibt ihn neu. Aus 20,02 EUR wurden auf diesem Weg 2000 EUR, ohne jede
  Meldung.

  Alle 31 Validator-Stellen der sechs Formulare laufen jetzt ueber eine
  gemeinsame Fabrik, die ausnahmslos die Standard-Notation setzt. Kurse,
  Gebuehren und Stueckzahlen sind keine physikalischen Messwerte.

  Nicht behoben ist damit die Umdeutung des Punktes selbst: aus "20.02" wird
  jetzt "2002,00" statt "2,00E+03" -- die Anzeige ist nicht mehr abwegig, der
  Wert aber weiterhin stillschweigend falsch. Das verlangt, dass die
  Eingabefelder auch durchgaengig ohne Tausendertrennzeichen befuellt werden,
  und folgt getrennt.

## [1.21.4] - 2026-09-07

### Added

- **Unlesbare Zahleneingaben werden gemeldet und blockieren das Speichern.**
  Bisher ergab ein Feldinhalt, der keine gueltige Zahl ist, stillschweigend
  0,00. Bei den Pflichtfeldern fiel das noch auf, weil sie damit als fehlend
  galten -- bei den optionalen Gebuehren-, Steuer- und Rabattfeldern nicht,
  denn dort ist 0,00 ein voellig gueltiger Wert. Die Eingabe bekam sogar den
  gruenen Haken: ihr wurde ausdruecklich bescheinigt, in Ordnung zu sein,
  waehrend ihr Inhalt verworfen wurde.

  Betroffene Felder werden jetzt beim Verlassen rot markiert, und der
  Speicherversuch bricht mit einer eigenen Meldung ab, die den Fehler benennt
  und die erwartete Schreibweise zeigt. Die Meldung ist bewusst von
  "Es fehlen noch Pflichtangaben" verschieden: ein leeres Feld und ein Feld
  mit unlesbarem Inhalt verlangen verschiedene Abhilfen.

  Umgesetzt in den Formularen Kauf, Verkauf, Dividende und Aktie anlegen.
  Kosten und Aktiensplits folgen -- dort gibt es bislang keine Feldanzeige.

## [1.21.3] - 2026-09-06

### Fixed

- **Betraege ab 1.000 fielen beim Speichern lautlos auf null.** Die Formulare
  schreiben ihre Eingabefelder mit deutschem Tausendertrennzeichen ("1.003,00").
  Gelesen wurden sie von einer Umwandlung, die lediglich das Komma durch einen
  Punkt ersetzte und das Trennzeichen stehen liess -- aus "1.003,00" wurde
  "1.003.00", also keine Zahl mehr, und das Feld lieferte 0,00 zurueck. Ohne
  Meldung.

  Praktische Folge: ein Kauf zu 1.003,50 EUR je Stueck, eine Dividende mit
  einem Kurs am Zahltag ueber tausend Euro oder eine Provision von 1.234,56 EUR
  wurden korrekt angezeigt, beim naechsten Speichern aber als 0,00
  zurueckgeschrieben. Bei den Gebuehrenfeldern faellt das besonders unangenehm
  aus, weil 0,00 EUR dort ein gueltiger Wert ist und nichts auf den Verlust
  hindeutete.

  Betroffen waren die Formulare Kauf, Verkauf, Dividende, Kosten und Aktie
  anlegen. Aktiensplits nicht -- dessen Umwandlung war als einzige der sechs
  richtig gebaut.

### Changed

- **Zahlen in Eingabefeldern werden streng deutsch gelesen.** Der Punkt ist
  ausnahmslos Tausendertrennzeichen, das Komma Dezimaltrenner; "1.003" sind
  eintausenddrei. Eine Eingabe, die als deutsche Zahl nicht aufgeht ("204.71",
  "1.5"), wird nicht mehr geraten, sondern als unlesbar behandelt. Werte aus
  Bankbelegen sind davon nicht betroffen, sie werden beim Einlesen weiterhin
  in die deutsche Schreibweise uebersetzt.

  Die Meldung an den Benutzer folgt in einer eigenen Aenderung; bis dahin
  verhaelt sich eine unlesbare Eingabe wie bisher, sie ergibt 0,00.

## [1.21.2] - 2026-09-06

### Fixed

- **Der aus den Tageswerten uebernommene Kurs am Auszahlungstag wurde
  abweichend formatiert.** Er ging mit zwei Nachkommastellen und einem Punkt
  als Dezimaltrenner ins Feld, waehrend derselbe Wert beim Laden der
  Dividende deutsch und vierstellig erschien. Dieselbe Zahl sah damit je
  nach Weg unterschiedlich aus. Nachzuegler zum Kurs-Rollout aus 1.21.1 —
  die Stelle verwendet `QString::number()` statt `QLocale::toString()` und
  war deshalb bei der Bestandsaufnahme durchgerutscht.

  Geschrieben wird jetzt ohne Tausendertrennzeichen. Der Grund ist unschoen:
  die `parseDouble()`-Implementierungen der Views ersetzen beim Zuruecklesen
  das Komma durch einen Punkt und lassen ein Gruppierungszeichen stehen,
  woraus "1.003.0000" wird — keine Zahl mehr. Ein vierstelliger Kurs waere
  beim Speichern verschwunden. Das dahinterliegende Problem betrifft jedes
  Zahlenfeld der Anwendung und wird getrennt behandelt.

## [1.21.1] - 2026-09-05

### Fixed

- **Kurse wurden mit zwei Nachkommastellen angezeigt und ergaben sichtbar
  falsche Rechnungen.** Aufgefallen im Details-Dialog des Verkaufsformulars:
  die Zeile ist als Gleichung aus Anteilen, Kaufkurs und Kaufsumme aufgebaut,
  laedt damit zum Nachrechnen ein und ging nicht auf. 200,0000 Stk. mal
  angezeigte 48,59 EUR ergibt 9.718,00 EUR, in der Summenspalte stand
  korrekt 9.719,00 EUR — der tatsaechliche Kurs betraegt 48,595 EUR. Kurse
  laufen jetzt projektweit ueber `ValueFormatter::formatPrice()` und werden
  mit vier Nachkommastellen angezeigt, genau wie die Stueckzahl daneben.
  Geldbetraege, Gebuehren, Steuern und Prozentwerte behalten ihre zwei
  Stellen. Betroffen waren neben dem Details-Dialog auch die Spalte
  "Kurswert" im Jahres-Tab der Kauf-Uebersicht (sie enthaelt entgegen ihrem
  Namen den Kurs je Aktie), der Vortag-Tooltip im Hauptfenster, die
  Bestandsbewertungs-Boxen der Aktien-Details, die Kurse in den
  Chart-Tooltips, die Kurse vor und nach einem Ex-Tag in der
  Split-Pruefung sowie der Preis am Auszahlungstag im Dividendenformular,
  dessen Eingabefeld zusaetzlich nur zwei Stellen zuliess.

- **Der Details-Dialog beschriftete neu berechnete Werte als gespeichert.**
  Beim Bearbeiten des juengsten Verkaufs rechnet der Dialog die
  FIFO-Zuteilung live aus den aktuellen Eingaben neu, behauptete in der
  Kopfzeile aber "Tatsaechliche FIFO-Zuteilung des gespeicherten Verkaufs".
  Wer die Verkaufsmenge aenderte und dann die Details oeffnete, sah die
  Zuteilung fuer die neue Menge unter einer Ueberschrift, die sie als
  festgeschrieben auswies — ausgerechnet in dem Fall, in dem die Zahlen
  noch nicht feststehen. Der Dialog unterscheidet jetzt drei Zustaende:
  Vorschau eines neuen Verkaufs, Neuberechnung des juengsten Verkaufs und
  gespeicherte Zuteilung eines aelteren Verkaufs. Der kursive Hinweis unter
  der Tabelle nennt den FIFO-Weg entsprechend auch beim juengsten Verkauf,
  wo er bisher fehlte.

- **Stueckzahlen in den Bestandsbewertungs-Boxen der Aktien-Details standen
  auf zwei Nachkommastellen**, waehrend sie im Rest der Anwendung vier
  haben. Bei einem Fondsbestand von 168,50796 Anteilen war damit auch der
  zweite Faktor der Gleichung gerundet dargestellt.

## [1.21.0] - 2026-09-04

### Fixed

- **Fehlendes pdftotext wurde als Dokumentfehler ausgegeben.** Alle fuenf
  Aufrufstellen zeigten "PDF-Konvertierung fehlgeschlagen oder kein Text
  extrahierbar" — dieselbe Meldung wie bei einem Beleg ohne Textebene. Der
  Benutzer suchte den Fehler beim Dokument, probierte den naechsten Beleg, und
  der scheiterte genauso. Auf eine fehlende Installation kam er so nicht. Fuer
  eine frische Windows-Installation ohne Poppler war das der Regelfall.

### Added

- `PdfTextExtractor::converterInfo()` ermittelt einmalig je Programmlauf, ob
  und welcher PDF-Wandler installiert ist. Die Ermittlung lag bis hierhin als
  private statische Methode samt privat verschachtelter Struktur in
  `AboutForm` — ein Anzeigefenster ist kein Ort fuer Systempruefungen, und sie
  hat jetzt einen zweiten Aufrufer.
- `PdfTextExtractor::converterMissingMessage()` liefert den Text, den alle
  sechs Stellen zeigen. An einer Stelle definiert, damit sie nicht
  auseinanderlaufen und nur ein `tr()`-Eintrag entsteht.
- Startpruefung in `MainWindow::checkAndLoadConfigurations()`, nach dem Muster
  des Sounddatei-Abschnitts: `MessageType::Error`, aber ohne `allOk`
  anzufassen — die Anwendung bleibt voll bedienbar, nur Belege lassen sich
  nicht einlesen. Zusaetzlich ein modales `OwnMessageBox::critical`: eine
  Zeile im Meldungsbereich ist fuer diesen Fall zu leise, wer sie ueberliest,
  sucht spaeter an der falschen Stelle. Der Eintrag im Meldungsbereich bleibt
  trotzdem stehen.

  @note Verzoegert per `QTimer::singleShot(0, …)`, damit das Hauptfenster
  fertig gezeichnet ist, und gegated ueber `m_showStartupWarnings`.

- `MainWindow::setStartupDialogsEnabled()` — prozessweiter Freischalter fuer
  modale Start-Meldungen, Vorgabe AUS, von `main.cpp` eingeschaltet. Bis
  hierhin setzte nur der Test-Konstruktor mit dem `QNetworkAccessManager` das
  Kennzeichen auf false; `tst_mainwindow` benutzt aber 36-mal den
  Produktivkonstruktor, der Schutz war dort wirkungslos.

  @note Dass die beiden bestehenden Start-Hinweise trotzdem nie gestoert
  haben, lag daran, dass ihr Text in diesen Tests leer bleibt und die
  Methoden vorher aussteigen — kein Schutz, sondern Zufall. Der neue Dialog
  hat das sichtbar gemacht, weil er diese Ausstiegsbedingung nicht hat.

  @note Vorgabe AUS statt AN, weil die Fehlermodi unsymmetrisch sind: eine
  vergessene Zeile in `main.cpp` kostet einen Dialog, eine vergessene Zeile in
  einem Testziel haengt die CI an einem Klick, den niemand macht. Keine
  Testdatei musste angefasst werden.
- Vorpruefung an allen fuenf Aufrufstellen (vier Presenter plus
  `MainWindow::handleDroppedDocument()`). In den vier Presentern sitzt sie
  unmittelbar vor dem Auswerten, NICHT vor dem Anhaengen: `onDocumentSelected()`
  haengt das Dokument an (Pfad, Vorschau, Dublettenpruefung) und wertet es
  aus — nur das zweite braucht `pdftotext`. Der Pfad landet unabhaengig davon
  in der Datenbank, und die Felder lassen sich von Hand fuellen. In
  `handleDroppedDocument()` steht sie ganz oben, dort gibt es nichts
  anzuhaengen: die Auswertung entscheidet erst, welcher Dialog geoeffnet wird.

### Changed

- `AboutForm::PdfConverterInfo` heisst jetzt `PdfTextExtractor::ConverterInfo`
  und hat ein Feld `available` bekommen. Vorher liess sich der Fall "kein
  Wandler" nur daran ablesen, dass `name` auf dem uebersetzten Text "nicht
  gefunden" stand — ein Anzeigetext als Zustandsmerkmal, der bei jeder
  Sprachumstellung gebrochen waere.
- Wartezeit der Ermittlung von drei Sekunden auf eine gesenkt. Ein fehlendes
  Programm meldet `FailedToStart` und wartet gar nicht; die Schranke greift
  allein bei einem vorhandenen, aber haengenden `pdftotext`.

@note Das Ergebnis wird in beiden Richtungen gemerkt. Wird `pdftotext` waehrend
des Betriebs nachinstalliert, bemerkt die Anwendung das bis zum Neustart
nicht — auch der Ueber-Dialog zeigt dann weiterhin "nicht gefunden". Deshalb
nennt die Meldung den Neustart ausdruecklich.

@note Keine CMake-Aenderung noetig: jedes Testziel, das `AboutForm.cpp`
kompiliert, kompiliert `PdfTextExtractor.cpp` bereits mit. Deshalb liegt die
Ermittlung in der bestehenden Klasse und nicht in einer neuen Datei.

## [1.20.0] - 2026-09-02

Feldschluessel-Pruefung fuer die vier belegverarbeitenden Formulare, in fuenf
Runden. MINOR statt PATCH: die Kette hat zwei Fehler zutage gefoerdert, die
Benutzer bemerken werden, und sie aendert das Verhalten aller vier Views.

### Fixed

- **Unbekannter Feldschluessel meldete Erfolg (ShareAdd).**
  `ViewShareAdd::setFieldOk()` lief fuer einen Schluessel, den der Dialog gar
  nicht kennt, durch alle Zweige hindurch und gab `true` zurueck. Der
  Presenter zaehlte den Wert als Treffer, die Statuszeile meldete "Analyse OK
  — 8/8 Pflicht", und an der Maske stand nicht einmal ein Symbol — der Wert
  war schlicht verschwunden. Ein Tippfehler auf der rechten Seite von
  `xmlNameToViewField()` war damit vollstaendig unsichtbar. `setFieldOk()`
  und `setFieldError()` weisen einen unbekannten Schluessel jetzt ab und
  melden ihn per `qWarning`.

  @note Der am 27.08.2026 eingefuehrte Rueckgabewert deckte den VERWORFENEN
  Wert ab (unbrauchbares Datum, unbekannte Depotnummer), nicht den unbekannten
  Schluessel. Die Beschreibung in ARCHITECTURE.md warf beide Faelle zusammen
  und ist korrigiert.

### Changed

- **Dritte Feldschluessel-Tabelle beseitigt.**
  `PresenterShareAdd::startParserForText()` fuehrte fuer den Fall "kein Depot
  erkannt" eine eigene, von Hand gepflegte Liste derselben acht
  Feldschluessel. Sie entsteht jetzt aus `requiredXmlNames()` ueber dieselbe
  Uebersetzung, die auch `populateFromResult()` benutzt, und kann damit nicht
  mehr auseinanderlaufen.

- `PresenterShareAdd::knownXmlNames()` und `requiredXmlNames()` sind aus
  `populateFromResult()` heraus in oeffentliche statische Funktionen
  gewandert, `xmlNameToViewField()` von `private` nach `public` — sonst kaeme
  kein Test an die Tabellen heran. Inhalt unveraendert.

### Added

- Fuenf Tests in `tst_shareaddform` sperren die Tabellen gegeneinander ab:
  jeder bekannte XML-Name hat einen Feldschluessel, jeder Feldschluessel ist
  im echten Dialog registriert, jeder Pflichtname wird auch gesucht, und beide
  Waechter melden sich. Sie laufen gegen einen echten `ViewShareAdd` — der
  Stub wuerde jeden Schluessel entgegennehmen und nichts beweisen.

- **Runde 2 — BuyEdit.** Derselbe Waechter in `ViewBuyEdit::setFieldOk()` und
  `setFieldError()`, dieselbe Beseitigung der dritten Tabelle in
  `PresenterBuyEdit::startParserForText()`, `knownXmlNames()` /
  `requiredXmlNames()` / `xmlNameToViewField()` oeffentlich. Sechs Tests in
  `tst_buysform`, einer mehr als bei ShareAdd:
  `test_buyEdit_documentFieldKeyIsRegistered` pinnt den Schluessel `document`
  fest, der absichtlich ein Symbol ohne Eingabefeld hat und den der Waechter
  durchlassen muss.

  @note BuyEdit hat einen vierten Satz Feldschluessel, den ShareAdd nicht hat:
  die Live-Validierung im Presenter verdrahtet sie fest, und `onFeeEdited()`
  bekommt seinen sogar aus dem View-Konstruktor herein. Aufzaehlen laesst sich
  das nicht, pruefen also auch nicht. Der Waechter deckt es trotzdem ab, weil
  er in der View sitzt und nicht davon abhaengt, woher der Schluessel kam.

- **Runde 3 — SaleEdit.** Derselbe Waechter, dieselbe Beseitigung der dritten
  Tabelle, dieselben oeffentlichen Tabellen-Zugriffe. Sieben Tests in
  `tst_salesform` — der Ertrag ist hier am hoechsten, weil dieses Formular als
  einziges Feldschluessel fuehrt, die von den Namen im Beleg abweichen:
  `Price` wird zu `salePrice`, dazu drei Steuerfelder, die es sonst nirgends
  gibt.

  @note `test_saleEdit_priceMapsToSalePriceNotPrice` prueft beide Richtungen,
  auch die Abwesenheit: `"price"` MUSS von dieser Maske zurueckgewiesen
  werden. Kopierte jemand die Tabelle aus `PresenterBuyEdit` herueber, weil
  sie zu neun Zehnteln gleich aussieht, ginge ausgerechnet der Verkaufspreis
  still verloren.

- **Runde 4 — DividendEdit, mit dem ersten echten Treffer.** Der Feldschluessel
  `currency` war in `ViewDividendEdit` nirgends registriert.
  `setFieldOk("currency", "USD")` lief durch alle Zweige hindurch, meldete
  `true`, und die Optional-Zaehlung nahm den Wert mit — ein Statussymbol gab es
  nicht. Funktional ging nichts verloren, die Waehrung kommt ueber
  `setForeignCurrency()` doch noch an; der Aufruf in der Schleife bestaetigte
  aber etwas, das an dieser Stelle nicht stattfand. Behoben durch Eintrag in
  `m_inputWidgets`, ohne eigenes Statussymbol: Devisenkurs und Waehrung teilen
  sich eine Zeile und damit `fcStatus`.

  @note Derselbe Befund war am 21.08.2026 schon einmal behoben worden — damals
  fuer `exchangeRatio`, das im selben Zeilen-Widget sitzt. `currency` blieb
  uebrig. Zwei Felder, ein Fehler, eines davon behoben.

  Acht Tests in `tst_dividendform`, zwei mehr als bei den uebrigen Formularen:
  einer nagelt den `currency`-Fund fest, einer deckt `setFieldHint()` ab — den
  dritten Eingang mit einem Feldschluessel, den es nur in diesem Dialog gibt
  (Ersatzhinweis fuer den fehlenden Ex-Tag bei Cortal Consors). Er hat
  denselben Waechter bekommen.

- **Runde 5a — Auslagerung nach `app/config/DocumentFieldNames.h/.cpp`.** Die
  acht Namenslisten der vier Formulare liegen nicht mehr in den
  `populateFromResult()`-Implementierungen, sondern in einer neuen,
  abhaengigkeitsfreien Uebersetzungseinheit neben `DocumentsConfig`. Inhalt
  unveraendert — alle acht Listen sind namensgleich zum vorherigen Stand.

  Reine Verschiebung ohne Verhaltensaenderung: die vier Presenter behalten
  ihre `knownXmlNames()` / `requiredXmlNames()` als Weiterleitungen, damit
  Formularcode weiterhin sein eigenes Formular fragt und keine der 27
  Testmethoden aus den Runden 1–4 angefasst werden muss.

- **Kapitalertragssteuer kam bei Verkaeufen nie im Formular an.**
  `PresenterSaleEdit` suchte den Tag `CapitalGainsTax` MIT s;
  `Documents.xml` schreibt ihn an allen 15 Stellen OHNE s.
  `populateFromResult()` schlug den Wert damit unter einem Namen nach, den die
  Ergebnis-Map nie enthaelt, und uebersprang ihn. Fuer den Benutzer sah das
  aus wie ein Beleg ohne die Angabe: Feld auf 0,00 mit dem Hinweis "Wert fehlt
  noch", Optional-Zaehlung dauerhaft eins zu kurz. Der Parser hat den Wert die
  ganze Zeit gefunden — `tst_documentsxml` prueft das seit Laengerem.

  Behoben in `DocumentFieldNames::saleKnown()` und
  `PresenterSaleEdit::xmlNameToViewField()`. Die rechte Seite der Uebersetzung
  bleibt `capitalGainsTax` — das ist der Feldschluessel der Maske und heisst
  korrekt mit s. Genau diese Asymmetrie hat den Fehler getragen.

  @note Gefunden durch die Gegenrichtung der Feldschluessel-Pruefung, noch
  bevor sie als Test geschrieben war. Die erste Pruefung kann diesen Fall
  strukturell nicht sehen: sie vergleicht die Tabellen mit der Maske, nicht mit
  der Konfigurationsdatei.

### Build

- `config/DocumentFieldNames.cpp` in die Quellenliste des App-Ziels und der
  sieben Testziele aufgenommen, die einen der vier Presenter mitkompilieren:
  `tst_mainwindow`, `tst_buysform`, `tst_shareaddform`, `tst_shareeditform`,
  `tst_dividendform`, `tst_salesform` und `tst_backupform`. Die Auslieferung
  von Runde 5a war ohne diese Zeilen nicht linkbar.

- **Runde 5b — Gegenrichtung in `tst_documentsxml`.** Sechs Tests vergleichen
  die ausgelieferte `Documents.xml` mit den vier Formularlisten, in beide
  Richtungen: jeder Tag der Datei muss von einem Formular gelesen werden, und
  jeder Name einer Formularliste muss in der Datei vorkommen. Die zweite
  Richtung ist die, die den `CapitalGainTax`-Fehler gefunden hat — beide
  schlagen fehl, wenn man ihn zurueckbaut.

  Die Ausnahmeliste `readByOtherMeans()` benennt drei Tags, die absichtlich in
  keiner Formularliste stehen: `Wkn` und `Isin` zieht `DocumentClassifier`
  fuer die Direkte Dokumentenerfassung direkt aus der `regexList`,
  `RecordDate` liest `PresenterDividendEdit` als Ersatzhinweis fuer den
  fehlenden Ex-Tag. Damit sind die "wird-anders-gelesen"-Pfade benannt statt
  stillschweigend geduldet.

  @note Kostenbelege haben keinen Abnehmer: `PresenterBrokerageEdit` besitzt
  gar keine Parse-Strecke, die Kostenmaske wird von Hand gefuellt. Alle drei
  Depots fuehren trotzdem einen Brokerage-Block. Gelesen wird er nur, wenn
  `detectDocumentType()` einen Kostenbeleg erkennt, waehrend ein anderer
  Dialog offen ist. Der zugehoerige Test ist deshalb bewusst schwaecher, und
  die Frage steht als offener Punkt in ARCHITECTURE.md.

@note Fuenf Runden, ein Commit. Die vier Form-Runden haben je Waechter und
Tests gebracht, die fuenfte die Auslagerung nach `app/config/` und die
Gegenpruefung gegen die ausgelieferte `Documents.xml`. Zwei der drei Funde
haette keine der beiden Richtungen allein gefunden: `currency` nur die
Vorwaertspruefung gegen die Maske, `CapitalGainTax` nur die Gegenpruefung
gegen die Datei.

## [1.19.4] - 2026-08-27

### Fixed

- **Fehlendes pdftotext blieb ohne jede Meldung.** Ist der PDF-Wandler nicht
  installiert, meldet `QProcess` das ausschliesslich ueber
  `errorOccurred(FailedToStart)` — `finished()` kommt in diesem Fall nie.
  `PdfTextExtractor` hat nur auf `finished()` gehoert und deshalb selbst nie
  etwas gemeldet: kein Fehlerdialog, keine Statusmeldung, die Zeile blieb bei
  "Analysiere Dokument …" stehen. Fuer eine frische Installation ohne Poppler
  war das der Regelfall.

  @note Die angezeigte Meldung lautet weiterhin "PDF-Konvertierung
  fehlgeschlagen oder kein Text extrahierbar." und benennt die fehlende
  Installation nicht als Ursache. Siehe ARCHITECTURE.md, "Offene Punkte",
  "Fehlendes pdftotext wird nicht als solches benannt".

- **Dialog schliessen waehrend der PDF-Umwandlung blockierte die
  Oberflaeche.** `PdfTextExtractor` hatte keinen eigenen Destruktor; der noch
  laufende `QProcess` fiel damit an den `QObject`-Destruktor, der ihn toetet
  und anschliessend OHNE Zeitschranke auf sein Ende wartet — im GUI-Thread.
  Die Klasse bricht eine laufende Umwandlung jetzt selbst ab.

- **Zweites Dokument konnte den Text des ersten bekommen.** Ein
  `extract()`-Aufruf waehrend einer laufenden Umwandlung ueberschrieb den
  Prozesszeiger. Der alte Prozess lief weiter, meldete sich ueber `sender()`
  zurueck und loeste ein zweites `finished()` aus — mit dem Text des VORIGEN
  Belegs. Zweimal zuegig hintereinander ein Dokument auswaehlen genuegte
  dafuer. Der laufende Vorgang wird jetzt abgebrochen, bevor der neue
  startet; der Aufrufer hoert nur noch zum zuletzt uebergebenen Pfad etwas.

### Added

- `PdfTextExtractor::cancel()` bricht eine laufende Umwandlung ab, ohne ein
  Ergebnis zu melden. Bisher ohne Aufrufer: die vier Editier-Dialoge nehmen
  ihren Extractor beim Schliessen mit, `MainWindow` haelt seinen dagegen so
  lange wie das Fenster und haette sonst keinen Weg abzubrechen.

@note Reiner Fehlerbehebungs-Commit in `app/utils/PdfTextExtractor.h/.cpp`.
Die vier Presenter und `MainWindow` sind unveraendert — die Sequenzierung war
bis hierher eine im Header festgeschriebene Pflicht des Aufrufers, an die sich
keine der fuenf Aufrufstellen gehalten hat; sie ist jetzt Sache der Klasse.
Keine neuen Tests, siehe TESTING.md.

## [1.19.3] - 2026-08-27

### Changed

- **Analyse-Statuszeile zaehlt uebernommene Werte statt gefangener** — nach dem
  Einlesen eines Belegs konnte "Analyse OK - 5/5 Pflicht" dastehen, waehrend
  daneben ein Pflichtfeld ein rotes Fehlersymbol trug. Die Zeile zaehlte, was
  der Parser aus dem Beleg geholt hatte, das Symbol zeigte, was die Maske mit
  dem Rohwert anfangen konnte. `setFieldOk()` meldet das Ergebnis der
  Uebernahme jetzt zurueck, und die Statuszeile zaehlt nur noch, was
  tatsaechlich in der Maske gelandet ist - fuer Pflicht- wie Optionalfelder.

- **Rohwert im Tooltip des Fehlersymbols** — die Statuszeile unterscheidet
  dadurch nicht mehr zwischen "Regel hat nicht gegriffen" und "Regel hat etwas
  Unbrauchbares gefangen". Diese Auskunft steht jetzt dort, wo hingeschaut
  wird: `setFieldError()` nimmt den verworfenen Rohwert entgegen und zeigt ihn
  am Symbol an (`Nicht verwertbar: "Schlusstag 04/02"`).

- **Einheitliche Bauweise in allen vier Views** — `ViewShareAdd` setzte den
  Feldzustand bereits am Schluss ueber einen Merker; die drei Editier-Dialoge
  setzten das gruene Symbol zuerst und ueberschrieben es bei Bedarf. Alle vier
  folgen jetzt demselben Muster.

- `populateFromResult()` ist in allen vier Presentern `public` statt `private`,
  damit die geaenderte Zaehlung ueberhaupt testbar ist.

- **Angepasste Tests.** Drei bestehende Testfaelle hielten das alte Verhalten
  fest und wurden umgeschrieben:
  `test_viewDividendEdit_setFieldOk_depotNumber_selectsUnknownValue` prueft als
  `..._unknownIsRejected` jetzt das Gegenteil;
  `test_viewBuyEdit_setFieldOk_unparsableDate_marksFieldAsError` zaehlte den
  allgemeinen Tooltip-Text, den es bei einem verworfenen Rohwert nicht mehr
  gibt; die beiden `..._hasMissingRequiredFields_falseAfterAllSet` setzten eine
  Depotnummer, die in der leeren Auswahlliste ihres Dialogs nicht vorkam.
  Dazu drei neue Faelle fuer die neue Zusage (abgewiesene Depotnummer,
  blockiertes Speichern, Rohwert im Tooltip) und je zwei Zaehl-Tests pro
  Formular.

### Fixed

- **Unbekannte Depotnummer wird nicht mehr stillschweigend hingenommen.** Eine
  Depotnummer aus dem Beleg, die in `Documents.xml` nicht hinterlegt ist,
  wurde in keiner der vier Masken gemeldet: "Aktie hinzufuegen" und das
  Kauf-Formular liessen die Auswahl still auf dem Platzhalter stehen - mit
  gruenem Haken, und das Speichern scheiterte spaeter mit "Depotnummer fehlt".
  Verkaufs- und Dividenden-Formular fuegten den unbekannten Wert der Liste
  hinzu, womit eine nirgends konfigurierte Depotnummer in der Datenbank landen
  konnte.

  Alle vier melden jetzt einen Fehler und blockieren das Speichern. Die
  Zuordnung wird fuer die Bestandspruefung pro Depot gebraucht: die
  Stueckzahl-Pruefung bei der Dividendeneingabe rechnet gegen den Bestand des
  gewaehlten Depots am Ex-Tag.

  @note Fuer Verkaufs- und Dividenden-Formular ist das eine Verschaerfung.
  Bereits gespeicherte Datensaetze bleiben unberuehrt.

## [1.19.2] - 2026-08-26

### Changed

- **`tst_mainwindow.cpp` weiter aufgeteilt** — die Testklasse `TestMainWindow`
  war mit 255 Testmethoden die groesste des Projekts und pruefte neben
  `MainWindow` noch drei vollstaendige MVP-Trios, die dort nie hingehoert
  hatten. Sie liegen jetzt in eigenen Zielen: `tst_brokeragesform` (72 Tests),
  `tst_shareaddform` (32) und `tst_shareeditform` (dort 27 dazu, jetzt 66).
  Die zehn Faelle rund um `AppSettings` sind nach `tests/config/` gewandert
  (`tst_appsettings`) — sie beruehren weder Dialog noch MainWindow. In
  `tst_mainwindow` bleiben 114 Tests; die Datei schrumpft von 5.949 auf 3.634
  Zeilen, sechs Stub-Klassen und 13 Includes entfallen.

  Keine Aenderung am Verhalten der Anwendung: es wurde keine Testmethode
  hinzugefuegt, entfernt oder inhaltlich veraendert, nur verschoben. Die
  Testklasse in `tst_shareeditform.cpp` heisst dabei `TestShareEditForm`
  statt `TestViewShareEdit`, weil sie jetzt nicht mehr nur die View prueft.

  Chart- und ShareDetails-Faelle sind bewusst in `tst_mainwindow` geblieben,
  obwohl `tst_chartform` und `tst_sharedetailsform` thematisch besser passen
  wuerden: sie konstruieren ein echtes `MainWindow` bzw. echte
  `ViewShareDetails`-Dialoge und haetten diesen beiden bewusst schlanken
  Zielen `MainWindow.cpp`, Qt6::Charts und die Datenbank aufgehalst.

### Fixed

- `tst_shareeditform` setzte in seinem `main()` kein
  `QLocale::setDefault(QLocale::German)`. Aufgefallen ist das erst durch die
  Auslagerung — bisher enthielt die Datei keinen Vergleich gegen einen
  formatierten Betrag, mit den uebernommenen Faellen tut sie es. Auf einem
  Runner mit englischer System-Locale waeren sie fehlgeschlagen.

## [1.19.1] - 2026-08-26

### Changed

- `Documents.xml` beschreibt je Eintrag ein DEPOT, nicht eine Bank — das war
  immer schon so gemeint, stand aber nirgends, und die Bezeichner im Code
  legten das Gegenteil nahe. Der Bankname ist reiner Anzeigetext und nicht
  eindeutig: zwei Depots bei derselben Bank tragen ihn beide. Eineindeutig
  ist die Depotnummer.

  Entsprechend umbenannt: `BankEntry` heisst `DepotEntry`, seine Felder
  `name`/`identifier` heissen `bankName`/`depotNumber`,
  `DocumentsConfig::findByName()` ist durch `findByDepotNumber()` ersetzt
  und `DocumentClassifier::matchBankIndex()` durch `matchDepotIndex()`. Die
  XML-Datei selbst bleibt unverändert — sie ist ein Konfigurationsformat im
  Feld, ein Schemawechsel wäre ein Bruch ohne fachlichen Gewinn.

  Zwei Einträge mit derselben Depotnummer sind ein Konfigurationsfehler und
  werden beim Laden abgewiesen, statt stillschweigend übergangen zu werden:
  welcher der beiden Regelsätze für einen Beleg gilt, wäre sonst nicht mehr
  entscheidbar.

### Fixed

- **Ein Consors-Beleg wurde als DKB-Beleg ausgewertet** (Nessies Bugreport
  25.08.2026). Die Depoterkennung prüfte nur, DASS die Depotnummer-Regel
  einer Bank irgendwo im Text traf — welche Nummer sie dabei fing, sah sich
  niemand an. Das Attribut `BankIdentifierValue`, das genau diese Nummer je
  Depot enthält, wurde für die Erkennung überhaupt nicht herangezogen.

  DKB und Cortal Consors beschriften ihre Depotnummer gleich. Die DKB-Regel
  sucht bis zu neun Ziffern und trifft damit auch auf der zehnstelligen
  Consors-Nummer — sie fängt die ersten neun und lässt die letzte liegen,
  was für einen Treffer genügt. Da die DKB in `Documents.xml` zuerst steht,
  landete jeder Consors-Beleg bei ihr und wurde mit ihren Regeln
  ausgewertet: andere Beschriftungen für Datum, Stückzahl und Kurs, also
  leere oder falsche Felder — ohne jeden Hinweis.

  Erkannt wird ein Depot jetzt nur noch, wenn die Regel trifft UND die
  gefangene Nummer der hinterlegten entspricht. Der Vergleich ist bewusst
  hart: ein Eintrag in `Documents.xml` beschreibt genau ein Depot, und die
  dort hinterlegte Nummer steht zeichengetreu so auf dem Beleg. Ein Beleg
  aus einem noch nicht eingetragenen Depot gilt damit als nicht erkannt —
  auch dann, wenn die Bank längst eingetragen ist. Das ist die richtige
  Antwort: für ein neues Depot gehört ein neuer Eintrag in die Datei. Die
  Meldung beim Ablegen per Drag&Drop nennt die Depotnummer jetzt
  ausdrücklich als Ursache.

- Der Prüfbestand für Consors-Belege wich an der entscheidenden Stelle von
  der Wirklichkeit ab: der Testbeleg trug die Depotnummer ohne ihre führende
  Null. Folgenlos, solange nur die Beschriftung geprüft wird — mit einem
  Wertvergleich wäre der Beleg seinem eigenen Depot nicht mehr zugeordnet
  worden, und der Test hätte einen Fehler gemeldet, den es gar nicht gibt.

- Diese Datei war seit dem 1.15.0-Release nicht mehr auf Versionen
  aufgeteilt: alles ab 1.16.0 sammelte sich unter `[Unreleased]`, zuletzt
  ueber 300 Zeilen. Damit liess sich nicht mehr erkennen, welche Aenderung zu
  welcher Version gehoert, und beim naechsten Release waere das Nachziehen
  immer teurer geworden. Die Eintraege stehen jetzt unter 1.16.0 bis 1.19.1.
  Die Zuordnung stammt aus der Git-Historie, nicht aus einer Schaetzung —
  eine falsch zugeordnete Zeile sieht verlaesslich aus und ist es nicht.

  Ausserdem zusammengefuehrt: ein Doppeleintrag `### Changed` innerhalb
  desselben Versionsabschnitts, beim Anlegen des Bankerkennungs-Eintrags
  entstanden. Zwei gleichnamige Rubriken widersprechen dem Format, an das
  sich die Datei haelt.

## [1.19.0] - 2026-08-25

### Added

- Plausibilitätsprüfung des Split-Verhältnisses, fünfter und letzter
  Prüfzeitpunkt: das Ex-Tag-Feld im Split-Dialog startet nicht mehr mit dem
  heutigen Datum, und ein Ex-Tag in der Zukunft wird beim Speichern einmal
  hinterfragt.

  Der Ertrag liegt bei der Vorbelegung, nicht bei der Warnung. Das Feld war
  mit dem heutigen Tag belegt; im Feldfall wurde dieser Vorschlag unverändert
  übernommen und stand als Ex-Tag in der Datenbank. Eine Prüfung auf "Ex-Tag
  nicht angegeben" gab es zwar längst, sie konnte aber nie auslösen — ein
  vorbelegtes Feld ist nie leer. Jetzt startet es unbelegt, dieselbe
  Konvention wie beim Ex-Tag im Dividenden-Dialog, und ein Split ohne aktiv
  eingetragenes Datum lässt sich nicht mehr speichern.

  Zukünftige Ex-Tage bleiben ausdrücklich erlaubt — ein angekündigter Split
  darf sofort erfasst werden und bleibt bis zu seinem Ex-Tag ohne Wirkung auf
  Bestände und Kurse. Die Rückfrage sagt das auch so und bittet nur um einen
  Abgleich mit der Bankmitteilung. Beim Bearbeiten eines solchen Splits mit
  unverändertem Datum kommt sie nicht erneut.

  Für den heutigen Tag wird bewusst nicht gefragt: seit das Feld unbelegt
  startet, ist "heute" eine getippte Eingabe wie jede andere.

  Damit stehen alle fünf Prüfzeitpunkte.

- Plausibilitätsprüfung des Split-Verhältnisses, vierter von fünf
  Prüfzeitpunkten: die Nachprüfung im Hintergrund meldet beim Programmstart
  und nach jedem Tageswert-Abruf jetzt auch Splits, deren Verhältnis nicht
  zum gemessenen Kurssprung oder nicht zur Verkaufshistorie passt.

  Die drei bisherigen Stufen setzen alle eine Nutzeraktion voraus — einen
  Verkauf, ein Speichern, einen Knopfdruck. Was bereits fehlerhaft in der
  Datenbank steht und von sich aus nie wieder angefasst wird, fiel damit
  niemandem auf. Genau das war der Feldfall: der Split lag monatelang
  falsch da, ohne dass irgendetwas ihn noch einmal angesehen hätte.

  Gemeldet wird nur bei eindeutiger Zuordnung. Hier erscheint ein modaler
  Dialog bei jedem Programmstart, den niemand abstellen kann, solange der
  Befund besteht — eine unvollständig erfasste Kaufhistorie etwa nach einem
  Depotübertrag erzeugt denselben rechnerischen Widerspruch, ohne dass es
  etwas zu korrigieren gäbe. Solche Fälle bleiben hier still und werden
  weiterhin beim Speichern eines Splits oder eines Verkaufs sichtbar.

  Die Befunde stehen in einem Dialog, nach Art gruppiert. Titel jetzt
  "Splits prüfen" statt "Split-Bereinigung prüfen". Geschrieben wird
  weiterhin nichts, die Korrektur bleibt dem Split-Dialog überlassen.

### Changed

- `SplitAdjustmentAudit` heisst jetzt `SplitAudit`. Der alte Name kam von
  `prices_adjusted`; seit die Klasse auch Verhältnisse prüft, traf er nicht
  mehr zu. In `MainWindow` sind die zugehörigen Bezeichner
  (`SplitAuditWarning`, `buildSplitAuditWarningMessage()`,
  `populateSplitAuditWarnings()`, `refreshSplitAuditWarningsForShare()`,
  `warnAboutSplitAuditFindings()`) mit umbenannt.

## [1.18.0] - 2026-08-24

### Added

- Plausibilitätsprüfung des Split-Verhältnisses, dritter von fünf
  Prüfzeitpunkten: der "Prüfen"-Knopf im Split-Dialog vergleicht den
  gemessenen Kurssprung um den Ex-Tag jetzt auch mit dem eingetragenen
  Verhältnis und weist darauf hin, wenn er besser zu einem anderen passt.

  Das schliesst die Lücke der beiden Bestandsprüfungen: die hängen an einer
  Unterdeckung, und ein zu grosses Verhältnis erzeugt nie eine. Wer 21 statt
  20 einträgt, hat rechnerisch mehr Bestand als nötig, alles geht auf,
  niemand fragt nach. Der Kurssprung ist zudem die einzige Gegenprobe, die
  schon beim Erfassen vorliegt — lange bevor ein Verkauf existiert.

  Die bisherigen Toleranzbänder taugten dafür nicht: mit plus/minus 20
  Prozent geht bei eingetragenen 19 auch ein gemessener Sprung von 19,98
  glatt als Treffer durch. Verglichen wird deshalb gegen 3 Prozent, und nur
  gegen das nächstgelegene saubere Verhältnis. Bei unruhigen Kursen oder
  Verhältnissen nahe 1 bleibt die Prüfung still, statt zu raten.

  Der "Kurshistorie bereinigt"-Haken wird davon nicht berührt — das ist eine
  andere Frage als das Verhältnis. Nur die Einfärbung der Ergebniszeile
  wechselt auf "manuelle Entscheidung nötig".

## [1.17.0] - 2026-08-22

### Added

- Plausibilitätsprüfung des Split-Verhältnisses, zweiter von fünf
  Prüfzeitpunkten: der Dialog "Aktiensplits" prüft beim Speichern und beim
  Löschen, ob die Verkaufshistorie unter der resultierenden Split-Liste
  noch aufgeht — je Depot, mit einem Bestandsverlauf über alle Käufe und
  Verkäufe. Greift damit genau dort, wo Punkt 1 nichts sagen kann: bei
  nachträglich erfassten Splits, wo die Verkäufe längst in der Datenbank
  stehen.

  Das Ergebnis ist eine Rückfrage, keine Blockade. Eine unvollständig
  erfasste Kaufhistorie — etwa nach einem Depotübertrag von einer anderen
  Bank — erzeugt denselben rechnerischen Widerspruch, ohne dass am Split
  etwas falsch wäre, und dürfte niemanden dauerhaft daran hindern,
  überhaupt einen Split zu erfassen. Lässt sich der Widerspruch dem Split
  zuordnen, nennt der Text das Verhältnis, mit dem die Rechnung aufginge;
  sonst weist er auf die mögliche Datenlücke hin.

  Neue Model-Methoden `loadBuys()`/`loadSales()` im Split-Dialog —
  `openLots()` liefert nur Restbestände und trägt keine Depotnummer.

## [1.16.0] - 2026-08-22

### Added

- Plausibilitätsprüfung des Split-Verhältnisses, erster von fünf
  Prüfzeitpunkten (siehe `docs/architecture/ARCHITECTURE.md`,
  "Plausibilitätsprüfung des Split-Verhältnisses" sowie die Arbeitsliste
  unter "Offene Punkte"). Blockiert das Verkaufsformular eine zu hohe
  Menge und liegt zwischen Käufen und Verkauf ein Split, nennt die Meldung
  jetzt diesen Split als wahrscheinlichere Ursache — und, wo die
  Rückrechnung eindeutig ist, das Verhältnis, mit dem die Rechnung exakt
  aufginge. Ohne diese Deutung lag nahe, die Stückzahl auf dem Beleg zu
  "korrigieren" statt das Verhältnis zu berichtigen; genau das wäre im
  Feldfall Alphabet fast passiert (10 Stück mal Faktor 19 ergeben 190, der
  Verkaufsbeleg lautet auf 200, richtig gewesen wäre 20:1). Neue Klasse
  `SplitRatioChecker` mit eigenem Testziel `tst_splitratiochecker`; die
  Mengenprüfung selbst und ihre bisherige Meldung bleiben unverändert.

  Ein Verhältnis wird bewusst nur bei genau einem dazwischenliegenden
  Split, alter Seite 1, keinem Reverse-Split und einer Rückrechnung auf
  exakt eins mehr als eingetragen vorgeschlagen. Dieselbe Formel liefert
  sonst auch bei einem reinen Tippfehler ein formal sauberes, aber völlig
  irreführendes Ergebnis.

- Cortal Consors: Depotnummer und Währung werden aus der
  Dividendengutschrift gelesen (Beleg nachgereicht am 21.08.2026, siehe
  `docs/architecture/ARCHITECTURE.md`, "Nachtrag Cortal Consors").
  Stückzahl, Dividendensatz und die beiden Steuern wurden von den
  vorhandenen Regeln bereits korrekt getroffen und sind jetzt durch
  Testfälle abgesichert.

- Ersatzhinweis, wenn ein Beleg den Ex-Tag nicht nennt: Cortal Consors
  weist stattdessen den "Schlusstag" (Dividenden-Stichtag) aus. Er wird
  gelesen und als Hinweis an das Ex-Tag-Feld gehängt — angezeigt, nicht
  eingetragen. Das Feld bleibt eine fehlende Pflichtangabe; der Ex-Tag ist
  laut Consors "normalerweise" der nächste Handelstag nach dem Schlusstag,
  und ein um einen Tag falscher Ex-Tag ginge unmittelbar in die
  Stückzahl-Plausibilitätsprüfung ein. Neue View-Methode `setFieldHint()`.

- Fehlermeldung bei nicht zuzuordnenden Dokumenten unterscheidet jetzt die
  beiden Ursachen: unbekannte BANK (es fehlt ein Eintrag in
  `Documents.xml`) gegen unbekannten BELEGTYP (die Anwendung verarbeitet
  diese Belegart nicht). Im zweiten Fall nennt die Meldung die erkannte
  Bank und die vier unterstützten Belegarten. Neues Feld
  `DocumentClassifier::Result::bankMatched`.

### Changed

- Die DividendForm-Tests haben ein eigenes Testziel `tst_dividendform`
  (Datei `tests/forms/tst_dividendform.cpp`). `tst_mainwindow.cpp` war auf
  11.273 Zeilen mit fünf Testklassen gewachsen, obwohl die Konvention ein
  Testziel je Form vorsieht; mit dem Umzug sind es 9.273 Zeilen und vier
  Klassen. Reine Umstrukturierung ohne Verhaltensänderung: die 127
  Testmethoden, die beiden Stubs und die Helfer sind unverändert übernommen,
  es kam keine Prüfung dazu und es fiel keine weg. Die DividendForm-Quellen
  bleiben Compile-Abhängigkeit von `tst_mainwindow` und `tst_shareeditform`
  (über `MainWindow` bzw. `ViewShareEdit`), werden dort aber nicht mehr
  getestet — dasselbe Muster wie bei `tst_buysform`. Offen bleiben
  `TestOwnMessageBox` und `TestBackupForm`, siehe
  `docs/architecture/ARCHITECTURE.md`, "tst_mainwindow.cpp in eigene
  Testdateien aufteilen".

- Die SalesForm-Tests haben ein eigenes Testziel `tst_salesform` (Datei
  `tests/forms/tst_salesform.cpp`). Zweiter Schritt derselben Aufteilung wie
  beim DividendForm-Umzug am selben Tag: mit ihm sind es 6.464 Zeilen und
  drei Klassen in `tst_mainwindow.cpp`. Reine Umstrukturierung ohne
  Verhaltensänderung — die 123 Testmethoden, die beiden Stubs
  (`StubModelSaleEdit`, `StubViewSaleEdit`) und der Dateihelfer `makeSale()`
  sind unverändert übernommen, es kam keine Prüfung dazu und es fiel keine
  weg. Die SalesForm-Quellen bleiben Compile-Abhängigkeit von
  `tst_mainwindow` und `tst_shareeditform` (über `MainWindow` bzw.
  `ViewShareEdit`), werden dort aber nicht mehr getestet. Offen bleiben
  `TestOwnMessageBox` und `TestBackupForm`.

- Die OwnMessageBox- und BackupProgressForm-Tests haben eigene Testziele
  `tst_ownmessagebox` und `tst_backupform` (Dateien
  `tests/forms/tst_ownmessagebox.cpp` und `tests/forms/tst_backupform.cpp`).
  Letzter Schritt derselben Aufteilung: `tst_mainwindow.cpp` schrumpft damit
  von 6.464 auf 5.823 Zeilen und enthält nur noch eine Testklasse
  (`TestMainWindow`) statt ursprünglich fünf — die Konvention "ein Testziel
  je Form" gilt jetzt für die ganze Datei. Reine Umstrukturierung ohne
  Verhaltensänderung: die 26 (`TestOwnMessageBox`) bzw. 14
  (`TestBackupForm`) Testmethoden sind unverändert übernommen, es kam keine
  Prüfung dazu und es fiel keine weg. Anders als bei DividendForm/SalesForm
  gab es hier keine eigenen Stub-Klassen. `TestBackupForm` bleibt der
  Sonderfall unter den fünf Umzügen: drei seiner Tests konstruieren ein
  echtes `MainWindow` (`createBackup()` ist privat), weshalb die
  CMake-Quellenliste von `tst_backupform` praktisch die von `tst_mainwindow`
  spiegelt. Die OwnMessageBox-/BackupProgressForm-Quellen bleiben Compile-
  Abhängigkeit von `tst_mainwindow` (über `MainWindow`), werden dort aber
  nicht mehr getestet.

### Fixed

- **Die Ordernummer wurde verfälscht** (Nessies Bugreport 22.08.2026). Der
  Beleg zeigt "670835/66.00", im Formular stand "670835/66,00". Die
  Eingabemasken schrieben in JEDEM einzeiligen Feld den Punkt in ein Komma um
  — gedacht war das für Zahlenfelder, getroffen wurden auch Ordernummer, WKN,
  ISIN, Name und die drei URL-Felder im Dialog "Aktie hinzufügen". Unterschieden
  wird jetzt am `QDoubleValidator`, den nur die Zahlenfelder tragen. Betraf alle
  vier Formulare (Kauf, Verkauf, Dividende, Aktie anlegen).

- **Das Datum eines DKB-Verkaufsbelegs wurde nicht übernommen** (Nessies
  Bugreport 22.08.2026): im Formular stand das heutige statt des Belegdatums.
  Die DKB beschriftet Datum und Uhrzeit gemeinsam ("Schlusstag/-Zeit
  27.02.2020 19:16:37"); der ganze Fang ging an
  `QDate::fromString(…, "d.M.yyyy")`, schlug fehl — und das Feld behielt
  stillschweigend seinen Vorgabewert, also das heutige Datum. Ein Verkauf aus
  2020 wäre damit auf den Erfassungstag gebucht worden, mit Folgen für
  FIFO-Zuteilung und Steuerjahr. Datum und Uhrzeit werden jetzt aus einem
  gemeinsamen Rohwert herausgelesen; misslingt die Umwandlung, zeigt das Feld
  ein Fehlersymbol, statt einen falschen Wert stehen zu lassen. Neue
  header-only Einheit `app/utils/DocumentFieldValue.h` mit eigenem Testziel.

- Zahlenfelder: ein Wert mit Tausendertrenner ("1.234,56") wurde zu
  "1,234,56" und beim Auslesen zu 0,00 — ein Betrag über tausend Euro fiel
  lautlos auf null. Nicht gemeldet, beim Beheben der Ordernummer aufgefallen.

- `ViewShareAdd`: der Zweig für Zahlenfelder in `setFieldOk()` war toter Code
  (der Zweig davor fing bereits jedes `QLineEdit` ab). In diesem Dialog wurde
  deshalb noch nie ein Dezimalpunkt umgeschrieben.

- Die DKB-Verkaufsregel für Datum und Uhrzeit hängt nicht mehr an der
  Nachbarspalte (`…Auftraggeber`), sondern nur noch an ihrer eigenen
  Beschriftung. Keine Fehlerursache, aber eine Bindung, die beim nächsten
  Layoutwechsel ohne Grund gebrochen wäre.

### Testabdeckung

- Erster VERKAUFSbeleg im Fixture-Bestand von `tst_documentsxml` (bis dahin
  nur Dividendengutschriften). Dass die DKB die WKN auch auf Verkaufsbelegen
  in Klammern neben die ISIN setzt, ist damit festgehalten — die Direkte
  Dokumentenerfassung kann solche Belege einer Aktie zuordnen.

- **DKB-Belege liessen sich nicht per Drag&Drop erfassen** (Nessies Bugreport
  21.08.2026: "Keine passende Aktie im Portfolio gefunden für
  Dividenden-Dokument"). Derselbe Beleg wurde im Dividenden-Dialog
  einwandfrei gelesen — die beiden Wege lasen die WKN unterschiedlich. Die
  Direkte Dokumentenerfassung geht über
  `DocumentClassifier::extractFieldValue()`, und das nahm immer den ERSTEN
  Regex-Treffer und daraus starr die Fanggruppe 1; das Attribut `FoundIndex`
  der Regel wurde ignoriert. Die DKB wählt ihre WKN aber über die Position
  (`FoundIndex="1"`, "das zweite Klammerpaar"), weil das erste die
  Spaltenüberschrift `(WKN)` ist — gesucht wurde im Portfolio also
  buchstäblich nach einer Aktie mit der WKN "WKN". Betraf alle drei
  DKB-Belegarten (Kauf, Verkauf, Dividende), die sich diese Regel teilen; ING
  und Cortal Consors blieben unauffällig, weil ihre Regeln auf
  `FoundIndex="0"` stehen. `extractFieldValue()` verwendet jetzt dieselbe
  Auswahlregel wie `ParserLib::Parser` — der geforderte Treffer, daraus die
  erste nicht-leere Fanggruppe.

- **Consors-Belege wurden überhaupt nicht eingelesen** (Nessies Bugreport
  21.08.2026). Ein leeres Regex-Muster ist gültig und trifft jeden Text.
  Cortal Consors hat eine leere `SaleIdentifier`-Regel, weil für diese Bank
  keine Verkaufsbelege konfiguriert sind — und weil die Dokumenttyp-Erkennung
  die vier Kennungen der Reihe nach prüft (Buy, Sale, Dividend, Brokerage)
  und den ersten Treffer nimmt, wurde jede Consors-Dividendengutschrift als
  Verkaufsbeleg eingestuft. Da die Bank folgerichtig auch keinen
  Sale-Dokumentblock hat, brach die Erkennung danach ab, ohne ein einziges
  Feld zu lesen. `DocumentClassifier` wertet ein leeres Muster jetzt als "
  identifiziert nichts". Betraf neben Dividenden auch die Kostenbelege dieser
  Bank; Käufe blieben unauffällig, weil deren Kennung vorher geprüft wird.

- Cortal Consors: Als Auszahlungstag wurde der **Schlusstag** übernommen
  statt der Valuta. Die Regel nahm schlicht das erste Datum im Text; der
  Beleg nennt aber zuerst den Schlusstag (= Dividenden-Stichtag, laut
  Consors normalerweise einen Tag vor dem Ex-Tag) und erst danach die
  Valuta. Jetzt beschriftungsgebunden über `Valuta`.

### Bekannte Einschränkung

- Der Ex-Tag lässt sich aus Consors-Belegen nicht auslesen: sie nennen ihn
  nicht. Der genannte Schlusstag liegt laut Consors "normalerweise" einen
  Tag davor — für den nächsten HANDELStag bräuchte es einen Börsenkalender,
  den die Anwendung nicht führt. Ein um einen Tag falscher Ex-Tag ginge
  direkt in die Stückzahl-Plausibilitätsprüfung ein, deshalb bleibt er bei
  dieser Bank ein Handeintrag. Der Schlusstag wird immerhin als Hinweis am
  Feld angezeigt (siehe oben), damit er nicht anderswo nachgeschlagen
  werden muss.

- Vorabpauschale-Abrechnungen für thesaurierende Fonds werden bewusst nicht
  verarbeitet (Nessies Entscheidung 21.08.2026): dabei fliesst kein Geld zu,
  es wird nur Steuer abgeführt — als Dividende erfasst wiese die Anwendung
  eine Einnahme aus, die es nie gab. Über "Direkte Dokumentenerfassung"
  werden solche Belege abgewiesen, jetzt mit der genaueren Meldung.

## [1.15.0] - 2026-08-21

### Added

- Ex-Tag- und Depotnummer-Behandlung bei Dividenden, Phase 1 von fünf (siehe
  `docs/architecture/ARCHITECTURE.md`, "Plausibilitätsprüfung der
  Dividenden-Stückzahl"): `DividendObject` und `DividendRepository` um
  `exDate`/`depotNumber` erweitert, neue nullable Spalten `dividends.ex_date`
  und `dividends.depot_number` (Database-Bibliothek, siehe deren
  CHANGELOG.md, `[1.3.0]`). Ohne sichtbare Auswirkung auf die
  Anwendung — kein UI-Feld, keine Validierung, keine Prüfung; das folgt in
  den weiteren Phasen. `isValid()` bleibt bewusst unverändert an
  `guid`/`rate`/`volume` geknüpft, NICHT an die beiden neuen Felder, damit
  bestehende Dividenden ohne sie weiterhin korrekt laden.
- Ex-Tag und Depotnummer als Pflichtfelder im Dividenden-Dialog, Phase 2 von
  fünf (siehe `docs/architecture/ARCHITECTURE.md`, "Plausibilitätsprüfung der
  Dividenden-Stückzahl", Abschnitt "Phase 2 — Umsetzungsdetails"):
  `ViewDividendEdit` bekommt ein neues Ex-Tag-Feld (`QDateEdit`) und eine
  Depotnummer-Combobox (befüllt aus `DocumentsConfig::entries()`, identisches
  Muster wie `ViewBuyEdit`). Beide sind Pflichtfelder — `hasMissingRequiredFields()`
  markiert sie rot, wenn Depotnummer nicht ausgewählt oder Ex-Tag auf dem
  Sentinel-Wert "nicht gesetzt" steht. Alte Dividenden ohne diese Angaben
  zeigen beim Laden bewusst den Sentinel/leer statt eines beliebigen Werts,
  sodass die Pflicht beim nächsten Speichern zuschlägt (Nachpflege
  erforderlich, wie am 21.08.2026 festgelegt).
- Blockade Ex-Tag nach dem Zahltag ("weil es eben nicht sein darf!", Nessies
  Entscheidung 21.08.2026): sofortige Rückmeldung beim Editieren
  (`PresenterDividendEdit::onExDateEdited()`) und verbindliche Prüfung beim
  Speichern (`validateInput()`) — ein Ex-Tag nach dem Auszahlungstag verhindert
  das Speichern mit einer Fehlermeldung, unabhängig davon ob das Feld zuvor
  editiert wurde.
- Stückzahl-Plausibilitätsprüfung bei Dividenden, Phase 3 von fünf (siehe
  `docs/architecture/ARCHITECTURE.md`, Abschnitt "Phase 3 —
  Umsetzungsdetails"): Beim Speichern wird die eingetragene Stückzahl gegen
  den Bestand des gewählten Depots am Ex-Tag geprüft. Weicht sie ab, wird das
  Speichern abgelehnt und die Meldung nennt eingetragene Menge, errechneten
  Bestand, Ex-Tag und Depot; das Mengenfeld wird zusätzlich rot markiert.
  Neue, datenbankfreie Utility-Klasse `DividendVolumeChecker` (`app/utils/`)
  mit eigenem Testziel `tst_dividendvolumechecker`.
- Die Prüfung ist split-bewusst: Käufe und Verkäufe liegen jeweils in der
  Beleg-Skala ihres eigenen Datums vor, deshalb wird über
  `ShareSplitAdjuster` auf heutige Skala summiert und das Ergebnis auf die
  Beleg-Skala des Ex-Tags zurückgerechnet — genau die Skala, in der die
  Stückzahl auf der Dividendenabrechnung steht. Ein Kauf von 100 Stück mit
  anschliessendem 2:1-Split ergibt so korrekt 200 erwartete Stück und keine
  Falschmeldung.
- Stichtagsregel der Prüfung: gezählt werden Käufe und Verkäufe ECHT VOR dem
  Ex-Tag. Wer am Ex-Tag kauft, ist nicht mehr dividendenberechtigt; wer am
  Ex-Tag verkauft, erhält die Dividende noch.
- Übersprungen wird die Prüfung nur, wenn für die Aktie überhaupt kein Kauf
  erfasst ist — sonst wäre eine Dividende bei nicht erfasster Kaufhistorie
  gar nicht mehr speicherbar. Sobald der erste Kauf erfasst ist, greift sie.
- Automatisches Auslesen von Ex-Tag, Depotnummer und Währung aus der
  Dividendengutschrift, Phase 5 von fünf und damit letzter Schritt des Plans
  (siehe `docs/architecture/ARCHITECTURE.md`, Abschnitt "Phase 5 —
  Umsetzungsdetails"). Grundlage sind vier anonymisierte Belege (ING DiBa in
  EUR und USD, DKB in USD und EUR). Alle neuen Regeln in
  `app/config/Documents.xml` suchen über die Feldbeschriftung statt über die
  Position im Text und sind damit unempfindlich gegen Layout-Unterschiede.
- Fremdwährungs-Modus wird beim Einlesen automatisch gesetzt: nennt der Beleg
  eine andere Währung als Euro, werden Haken und Währungsauswahl gesetzt und
  der Devisenkurs übernommen — nennt er Euro, wird der Modus abgeschaltet.
  Neue View-Methode `setForeignCurrency()`; die Zuordnung Währungskürzel →
  Auswahlfeld übernimmt `QLocale`, damit es keine zweite, handgepflegte
  Tabelle gibt.
- Der DKB-Zahltag wird jetzt über die Beschriftung "Zahlbarkeitstag" gesucht
  statt als "zweites Datum im Text". Im Beleg stehen Zahlbarkeitstag,
  Bestandsstichtag und Ex-Tag direkt untereinander; welches davon das zweite
  ist, hing auch vom Briefkopf ab.
- Neues Testziel `tst_documentsxml`: prüft die AUSGELIEFERTE
  `app/config/Documents.xml` gegen Auszüge echter Belege. Bis hierher war die
  Konfigurationsdatei an keiner Stelle getestet — ein Tippfehler in einem
  regulären Ausdruck fiel erst auf, wenn ein Benutzer ein Dokument einlas.

### Fixed

- Split-Marker bei Dividenden richtete sich nach dem Zahltag statt nach dem
  Ex-Tag, Phase 4 von fünf (siehe `docs/architecture/ARCHITECTURE.md`,
  Abschnitt "Phase 4 — Umsetzungsdetails"): Ein Aktiensplit, der ZWISCHEN
  Ex-Tag und Zahltag lag, wurde in den Dividenden-Übersichten übersehen — die
  Anteile-Zelle trug dann weder Marker noch Tooltip, obwohl die Stückzahl auf
  der Abrechnung sehr wohl in der alten Stückelung stand. Die Bank schüttet
  auf den Bestand am Ex-Tag aus, deshalb ist er der richtige Massstab. Neu:
  `DividendObject::volumeReferenceDate()` (Ex-Tag, sonst Zahltag als
  Rückfall). Betrifft beide Ansichten, die Dividendenzeilen zeigen —
  `ViewDividendEdit` und `ViewShareDetails`; hätte nur eine davon umgestellt,
  würden beide dieselbe Dividende widersprüchlich markieren. Dividenden ohne
  Ex-Tag (erfasst vor dem 21.08.2026) verhalten sich unverändert wie bisher.
- Aus dem Beleg gelesener Devisenkurs kam nie an: `exchangeRatio` war als
  einziges beschreibbares Feld des Dividenden-Dialogs weder in
  `m_statusLabels` noch in `m_inputWidgets` eingetragen. Dadurch lief
  `setFieldOk("exchangeRatio", …)` ins Leere — der Kurs erreichte das
  Eingabefeld nicht —, und aus demselben Grund war auch die Live-Prüfung
  `PresenterDividendEdit::onExchangeRatioEdited()` seit jeher wirkungslos.
  Selbst mit gefülltem Feld hätte das Speichern den Kurs verworfen, weil es
  ihn nur bei aktivem Fremdwährungs-Modus übernimmt. Beides behoben; die
  Fremdwährungs-Umrechnung aus einem Beleg funktioniert damit erstmals.

## [1.14.8] - 2026-08-21

### Fixed

- Dokumentenpfad nach Drag&Drop nicht im Eingabe-Dialog übernommen
  (Nessies Bugreport, Dividenden-Dialog, per Screenshot belegt): Wird ein
  Dokument per Drag&Drop auf "Direkte Dokumentenerfassung" abgelegt, öffnet
  `MainWindow::openCaptureDialog()` den passenden Dialog und ruft direkt
  `dlg.presenter()->onDocumentSelected(pdfPath)` auf — der Code in
  `onBrowseDocument()`, der beim manuellen "…"-Klick sonst
  `m_documentPath->setText(path)` setzt, wird dabei nie durchlaufen. Die
  vier Presenter (`PresenterBuyEdit`, `PresenterSaleEdit`,
  `PresenterDividendEdit`, `PresenterShareAdd`) schrieben den Pfad bislang
  selbst nie in die View zurück, sodass das Feld trotz erfolgreich
  geparster Werte auf "Kein Dokument ausgewählt …" stehen blieb — betraf
  alle vier PDF-Erfassungsdialoge identisch, nicht nur Dividenden.
  `PresenterShareSplitEdit::onDocumentSelected()` hatte das Problem nicht,
  da es dort schon immer `m_view->setDocumentPath(path)` aufrief; die
  übrigen vier Presenter folgen jetzt demselben Muster. Neue Methode
  `setDocumentPath()` in `IViewBuyEdit`/`IViewSaleEdit`/
  `IViewDividendEdit`/`IViewShareAdd` (analog `IViewShareSplitEdit`);
  `onBrowseDocument()` aller vier Views ruft sie jetzt selbst auch nur noch
  über den Presenter auf, statt den Dokumentpfad doppelt zu setzen — ein
  einziger Codepfad für Browse-Klick und Drag&Drop. Vier neue
  Regressionstests, je einer pro Dialog —
  `test_presenterBuyEdit_onDocumentSelected_writesPathIntoView`
  (`tst_buysform.cpp`),
  `test_presenterSaleEdit_onDocumentSelected_writesPathIntoView`,
  `test_presenterDividendEdit_onDocumentSelected_writesPathIntoView`,
  `test_presenterShareAdd_onDocumentSelected_writesPathIntoView` (alle drei
  in `tst_mainwindow.cpp`); Stub-Views in
  `tst_buysform.cpp`/`tst_mainwindow.cpp` um `setDocumentPath()` ergänzt.
  Siehe `docs/architecture/ARCHITECTURE.md`, "Dokumentenpfad nach Drag&Drop
  nicht im Eingabe-Dialog übernommen", sowie `docs/testing/TESTING.md`.

## [1.14.7] - 2026-08-20

### Fixed

- Skalenbewusste Mengenprüfung im Verkaufsformular: `SaleFifoAllocator::
  allocate()` deckelte eine zu hohe Verkaufsmenge bislang still auf das
  verfügbare Volumen, statt einen Fehler zu melden — im Feldfall zeigte das
  Formular dadurch grüne Haken und eine vollständige Gewinnermittlung,
  obwohl 3.800 Stück angefordert, aber nur 190 verfügbar waren (beides auf
  heutiger Skala). Neue, skalenbewusste Prüfung (`SaleFifoAllocator::
  isSaleVolumeCovered()`/`totalAvailableVolumeToday()`) verhindert das
  Speichern jetzt mit einer Meldung, die angeforderte und verfügbare Menge
  konkret beziffert, plus Live-Fehler-Icon auf dem Mengenfeld. Ein älterer,
  nicht-jüngster Verkauf (nur das Dokument editierbar) bleibt bewusst
  ausgenommen. Neue Tests in `tst_salefifoallocator.cpp` und
  `tst_mainwindow.cpp` (`TestSalesForm`). Siehe
  `docs/architecture/ARCHITECTURE.md`, "Skalenbewusste Mengenprüfung im
  Verkaufsformular" (Erledigt / Archiv).

## [1.14.6] - 2026-08-20

### Fixed

- Footer-Lücke bei freistehenden Kosteneinträgen: `ShareCalculator::compute()`
  berücksichtigte Brokerage-/Kosteneinträge ohne Kauf- oder Verkaufsbezug
  (angelegt über die Kosten-Verwaltung) bisher nur in `totalBrokerage`, nicht
  in `completePurchase` — die Spalte "Komplette Entwicklung" war dadurch im
  Grid, im Footer und in `ShareDetailsForm` um deren Betrag zu hoch, sowohl im
  Marktwert- als auch im Depotwert-Tab. Der Depotwert-Chart rechnete an dieser
  Stelle bereits korrekt; Footer und Chart stimmen jetzt automatisch überein.
  `completePurchaseMarket` bleibt unverändert brokerage-frei. Neue Tests in
  `tst_sharecalculator.cpp`. Siehe `docs/architecture/ARCHITECTURE.md`,
  "Footer-Lücke bei freistehenden Kosteneinträgen" (Erledigt / Archiv).

## [1.14.5] - 2026-08-20

### Added

- Automatische Nachprüfung des "Kurshistorie bereits bereinigt"-Zustands
  (`prices_adjusted`) nach jedem Tageswert-Abruf, plus Startmeldung bei
  Widerspruch — Phase 4b der Aktiensplit-Behandlung, am 13.08.2026 zunächst
  zugunsten des "Prüfen"-Knopfs zurückgestellt, jetzt nachgezogen (neue
  zustandslose Klasse `SplitAdjustmentAudit` in `app/utils/`, baut auf
  `SplitPriceJumpDetector` auf). Schreibt nichts automatisch in die
  Datenbank — reine Lese-Prüfung, dieselbe Zurückhaltung wie beim
  "Prüfen"-Knopf: nur eine Statusmeldung nach dem betroffenen Tageswert-Abruf
  sowie ein modaler Startup-Hinweis, analog
  `warnAboutSharesWithoutDailyValues()`. Die eigentliche Korrektur bleibt dem
  "Prüfen"-Knopf im Split-Dialog überlassen. Neues Testziel
  `tst_splitadjustmentaudit` sowie ergänzende Tests in `tst_mainwindow.cpp`.
  Siehe `docs/architecture/ARCHITECTURE.md`, "Automatische Nachprüfung nach
  Tageswert-Abruf".

## [1.14.4] - 2026-08-14

### Added

- Knopf "Hinweis Reverse-Split" neben den Verhältnis-Feldern im Split-Dialog
  (`ShareSplitsForm`): öffnet einen Hinweis-Dialog, der erklärt, wie
  Bruchstücke aus einem Reverse-Split (von der Bank bar ausgezahlte
  Spitzen) ohne eigenes Feature abgebildet werden — als normaler Verkauf,
  datiert auf den Ex-Tag des Splits, mit der Menge im neuen
  (Nach-Split-)Maßstab statt der alten. Ist im Formular bereits ein echtes
  Reverse-Split-Verhältnis eingetragen, rechnet der Hinweistext mit genau
  diesem Verhältnis; sonst mit einem festen Beispiel. Kein neuer Fachcode
  nötig, siehe `docs/architecture/ARCHITECTURE.md`, "Bruchstücke bei
  Reverse-Splits nicht abgedeckt".

### Changed

- Ok-Knopf in `OwnMessageBox` (Fehler- und Hinweis-Dialoge, projektweit)
  ohne Icon: das bisherige Disketten-Icon suggerierte fälschlich ein
  Speichern, obwohl der Knopf nur den Dialog schließt.

## [1.14.3] - 2026-08-14

### Added

- "Prüfen"-Knopf im Split-Dialog (`ShareSplitsForm`): vergleicht auf
  Nutzeraktion hin die gespeicherte Kurshistorie um den Ex-Tag eines Splits
  mit dem eingetragenen Umrechnungsverhältnis (neue, zustandslose Klasse
  `SplitPriceJumpDetector` in `app/utils/`) und setzt bei eindeutigem
  Ergebnis automatisch den "Kurshistorie bereits bereinigt"-Haken — bewusst
  kein automatischer/stiller Hintergrundlauf, sondern nur auf explizite
  Nutzeraktion (Nessies Vorgabe). Das Ergebnis erscheint in einem read-only
  Zweizeilen-Feld neben dem Knopf, grün eingefärbt bei automatisch
  übernommenem, rot bei uneindeutigem Ergebnis (dann ist weiterhin eine
  manuelle Entscheidung nötig). Neues Testziel `tst_splitpricejumpdetector`
  (16 Testfälle) sowie ergänzende Presenter- und View-Tests in
  `tst_sharesplitsform.cpp`. Siehe `docs/architecture/ARCHITECTURE.md`,
  "Automatische Erkennung split-bereinigter Kurshistorie".

### Changed

- Tooltip auf dem "Kurshistorie"-Haken im Split-Dialog erweitert: benennt
  jetzt explizit, dass der Haken nur die Kurshistorie betrifft (nicht
  Käufe, Verkäufe oder Dividenden), und beschreibt beide Zustände in
  Klartext.

## [1.14.2] - 2026-08-13

### Changed

- Dokumentfeld im Split-Dialog (`ShareSplitsForm`) auf dieselbe Optik wie bei
  Kauf, Verkauf, Dividende, Kosten und Aktienanlage umgestellt: eigene
  `QGroupBox("  Dokument")` statt Zeile innerhalb der Splitdaten, Ordner-Icon
  statt `…`-Button, Feld read-only. Der Pfad kommt seither ausschließlich
  über den Dateidialog; die bisherige Möglichkeit, ihn manuell einzutippen,
  entfällt entsprechend. Neuer Regressionstest
  `test_view_documentPath_isReadOnly` in `tst_sharesplitsform.cpp`. Siehe
  `docs/architecture/ARCHITECTURE.md`, "ShareSplitsForm-Details", Abschnitt
  "Dokument und Vorschau".

## [1.14.1] - 2026-08-13

### Added

- Tooltip auf dem Umrechnungs-Feld im Split-Dialog (`ShareSplitsForm`),
  der die Bank-Notation des Zuteilungsverhältnisses ("1:19" = 19
  zusätzliche Stücke je gehaltenem Stück) von der von der Anwendung
  erwarteten Umrechnungs-Notation (neu:alt, im selben Beispiel 20:1)
  abgrenzt. Hintergrund: ein realer Feldfall (Alphabet-Aktie), bei dem
  genau diese Verwechslung zu einem Verhältnis führte, das systematisch um
  eins zu klein war. Siehe `docs/architecture/ARCHITECTURE.md`,
  "Split-Verhaeltnis: Notation der Bankmitteilungen".

## [1.14.0] - 2026-08-11

### Added

- Split-Marker in den Anteile-Spalten der Übersichtstabellen (Phase 3c der
  Aktiensplit-Behandlung). Eine Stückzahl, die wegen eines späteren Splits
  nicht mehr dem heutigen Stand entspricht, traegt ein angehaengtes "*" und
  einen Tooltip mit der heutigen Entsprechung. Betroffen sind `ViewBuyEdit`,
  `ViewSaleEdit`, `ViewDividendEdit` sowie die Tabs "Gewinne/Verluste" und
  "Dividenden" in `ViewShareDetails` (Gewinne/Verluste in beiden Modi).
- `loadSplits()` in `IModelDividendEdit` und `IModelShareDetails` — reine
  Weiterleitung an `ShareSplitRepository::findByShare()`, wortgleich zu
  `IModelBuyEdit`/`IModelSaleEdit`.

### Fixed

- Summen ueber Stueckzahlen mischten Belege unterschiedlicher Stueckelung.
  Fusszeilen und Jahreszeilen der Uebersicht rechnen jetzt je Beleg ueber
  `ShareSplitAdjuster::adjustedVolume()` auf heutige Skala um und summieren
  erst danach. Sichtbar wurde der Fehler, wenn ein Split mitten in ein Jahr
  fiel: aus 5 Stueck vor und 100 Stueck nach einem 20:1-Split ergab die rohe
  Summe 105 statt der korrekten 200.
- Die Anteile-Summe der Jahres-Fusszeile in `ViewDividendEdit` und im
  Dividenden-Tab von `ViewShareDetails` zeigt jetzt "-". "Anteile am
  Auszahlungstag" bezieht sich auf je einen Stichtag; die Summe ueber mehrere
  Ausschuettungen beschreibt keinen Bestand, den es je gab. Diese Summe war
  schon vor jedem Split falsch — der Split machte sie nur sichtbar.

### Changed

- Der aktive Split-Hinweis unter den Kauf-/Verkaufsdaten ist jetzt orange und
  fett statt blau. Der gedaempfte Zustand ("Kein Split nach diesem Datum")
  bleibt zurueckhaltend, wechselt aber auf `palette(placeholderText)` — im
  dunklen Theme war er zuvor kaum lesbar. Das Label sitzt ab Gitterspalte 1
  statt 0, der untere Rand der Gruppe ist auf 4 px reduziert.
- `populateOverview()` in `IViewBuyEdit`, `IViewSaleEdit` und
  `IViewDividendEdit` sowie `populateGewinneVerluste()`/`populateDividenden()`
  in `IViewShareDetails` nehmen die Splits als zusaetzlichen Parameter
  entgegen statt ueber einen eigenen Setter. Ein Setter erzeugt eine
  unsichtbare Reihenfolge-Abhaengigkeit zwischen zwei View-Aufrufen; als
  Parameter ist sie im Signatur-Typ sichtbar und vom Compiler geprueft.

## [1.13.1] - 2026-08-11

### Fixed

- Die anteiligen Kauf-Nebenkosten gingen beim Speichern eines Verkaufs
  verloren. `PresenterSaleEdit::onSave()` belegte beim Erzeugen der
  `SaleBuyDetail`-Objekte nur vier der sechs Konstruktor-Parameter;
  `reductionPart` und `brokeragePart` haben Defaultwerte 0.0, weshalb der
  Verlust ohne Compilerfehler blieb. In der Datenbank stand seither
  `brokerage_part = 0` fuer jeden neu erfassten oder bearbeiteten Verkauf,
  und die ausgewiesene Gewinnermittlung war um die Provision, Courtage und
  Handelsplatzgebuehr des Kaufs zu guenstig.
- Der Details-Dialog "Verwendete Kaeufe" zeigte die Spalte Kosten im
  Live-FIFO-Zweig immer mit 0,00 EUR — dort standen die Werte hart im Code.
  Der Grund war strukturell: die anteilige Brokerage kommt ueber
  `IModelSaleEdit::loadBrokerageForBuy()`, und die View hat per MVP keinen
  Modellzugriff.
- Die Live-Vorschau von Gewinn/Verlust im Verkaufsformular rechnete ohne die
  anteiligen Kaufkosten und sprang deshalb beim Speichern auf einen anderen
  Wert.
- Die Summenzeile des Details-Dialogs zog den anteiligen Kaufrabatt nicht ab,
  obwohl die Spalte Gesamt ihn je Zeile bereits beruecksichtigt. Solange
  `reduction_part` ueberall 0 war, fiel die Abweichung nicht auf.

### Changed

- Der Inhalt des Details-Dialogs wird jetzt vollstaendig im Presenter
  aufbereitet (`PresenterSaleEdit::buildBuyDetailSummary()`) und ueber die
  neue Interface-Methode `IViewSaleEdit::showBuyDetails()` an die View
  gereicht. `ViewSaleEdit` rendert nur noch. Neuer Header
  `app/forms/SalesForm/SaleBuyDetailRow.h` mit den Transportstrukturen
  `SaleBuyDetailRow` und `SaleBuyDetailSummary`.
- Die Verkaufsgebuehren und Steuern im Details-Dialog stammen beim Bearbeiten
  des juengsten Verkaufs aus dem Formular statt aus dem gespeicherten
  `SaleObject`. Die Felder sind dort editierbar, gespeicherte Werte waeren
  veraltet und wichen von dem ab, was `onSave()` anschliessend schreibt.
- `SaleFifoAllocator` bleibt unveraendert zustandslos und datenbankfrei. Die
  anteilige Verteilung braucht keine Split-Logik: Zuteilungsmenge und
  `buy.volume()` liegen in derselben Beleg-Skala, der Bruch ist damit
  skaleninvariant.

## [1.13.0] - 2026-08-09

### Added

- Aktiensplit-Behandlung, Phase 3b: Split-Hinweis unter den Kauf- und
  Verkaufsdaten in `ViewBuyEdit` und `ViewSaleEdit`. Die Editier-Dialoge
  zeigen weiterhin durchgehend den Beleg; der Hinweis nennt zusätzlich, wie
  viele Stücke daraus heute geworden sind — etwa "Split 20:1 am 18.07.2022 —
  entspricht heute 100,0000 stk. à 50,1500 €". Preis und Stückzahl werden
  gegenläufig umgerechnet, damit sichtbar bleibt, dass ein Split weder Gewinn
  noch Verlust schafft.
- Der Hinweis läuft live mit: er reagiert sowohl auf das Datumsfeld als auch
  auf Stückzahl und Preis. Er steht als Fusszeile der Datengruppe und ist
  IMMER sichtbar — ohne Split mit dem gedämpften Text "Kein Split nach diesem
  Datum". Beides zusammen verhindert, dass beim Tippen Formularzeilen
  springen.
- Bei mehreren Splits nennt der Text Anzahl und jüngsten Splittag und rechnet
  mit dem kumulierten Faktor; die vollständige Liste steht im Tooltip.
- Neuer Helfer `ShareSplitHint` (`app/utils/`) formatiert die Texte für beide
  Dialoge. Zustandslos und datenbankfrei, mit eigenem Testziel
  `tst_sharesplithint`. Die Umrechnung selbst delegiert er an
  `ShareSplitAdjuster` — die Regel, welche Splits zählen und wie Stückzahl
  und Preis skalieren, existiert damit weiterhin nur an einer Stelle.

### Changed

- `IModelBuyEdit`/`ModelBuyEdit` um `loadSplits()` erweitert (in
  `IModelSaleEdit` bereits seit Phase 2c vorhanden); `IViewBuyEdit` und
  `IViewSaleEdit` um `setSplitHint()`.
- `PresenterSaleEdit::refreshDerivedValues()` liest die Splits nicht mehr bei
  jedem Aufruf frisch aus der Datenbank, sondern nutzt den im Konstruktor
  gefüllten Zwischenspeicher. Die Methode läuft bei jeder Eingabe, die Splits
  einer Aktie ändern sich während einer Dialog-Sitzung aber nicht — der Abruf
  war eine Datenbankabfrage je Tastendruck.
- Dividenden bleiben bewusst ohne Split-Hinweis: die Ausschüttung ist über
  einen Split invariant, und die Dividenden-Übersicht summiert im Gegensatz
  zu Käufen und Verkäufen keine Stückzahlen. Stattdessen als offener Punkt
  aufgenommen, die eingegebene Stückzahl künftig gegen den Bestand zum
  Stichtag zu prüfen.

## [1.12.0] - 2026-08-08

### Added

- Aktiensplit-Behandlung, Phase 3a: neue Erfassungsmaske `ShareSplitsForm`
  (`app/forms/ShareSplitsForm/`) als vollständige MVP-Triade, erreichbar über
  einen fünften Stift-Button in `ViewShareEdit`. Der Button sitzt in der
  GroupBox "Allgemein" direkt unter "Anteile:" statt in "Einnahmen / Ausgabe",
  weil ein Split keinen Geldbetrag hat, sondern nur die Stückelung ändert.
  Daneben ein Hinweisfeld, das je nach Lage `keine`, `20:1 am 18.07.2022` oder
  `2 Splits, zuletzt 20:1 am 18.07.2022` anzeigt und alle Splits im Tooltip
  führt.
- Die Maske erfasst Ex-Tag, Verhältnis (neu : alt) mit abgeleiteter
  Umrechnungs-Vorschau, das Kennzeichen "Kurshistorie bereits split-bereinigt"
  sowie einen Kommentar. Zukünftige Ex-Tage sind ausdrücklich erlaubt, damit
  ein angekündigter Split sofort erfasst werden kann; ein Verhältnis mit
  Faktor 1,0 wird abgewiesen, ebenso ein zweiter Split derselben Aktie am
  selben Tag. Die Übersicht ist bewusst eine flache Tabelle ohne Jahres-Tabs —
  eine Aktie hat typischerweise null bis drei Splits.
- Das Löschen eines Splits fragt vorher nach und beziffert dabei die
  Bestandsänderung ("von 2.000,0000 auf 100,0000 Stück"). Die Transaktionen
  selbst bleiben unberührt: ein Split ist nur eine Rechenvorschrift, das
  Löschen ist vollständig umkehrbar.
- Splits tragen jetzt einen Beleg wie Käufe, Verkäufe, Dividenden und Kosten
  auch: Dokumentpfad in `ShareSplitObject`/`ShareSplitRepository`,
  Pfadfeld mit Dateidialog und `DocumentPreviewPanel` in der Maske,
  Dokument-Spalte in der Übersicht. Der Dateidialog lässt nur PDF zu und prüft
  den Pfad gegen das Dokument-Root-Verzeichnis. Ausgewertet wird der Beleg
  nicht — ob ein Parsing von Split-Mitteilungen lohnt, ist als offener Punkt
  festgehalten.
- `DocumentRootMigrator` deckt mit `share_splits` jetzt fünf Tabellen ab, damit
  Split-Dokumente beim Wechsel des Dokument-Roots mit umgeschrieben werden.
  Ergänzt sowohl in `collectAllDocuments()` als auch im Switch von
  `updateDocument()` — nur eins von beiden hätte dazu geführt, dass
  Split-Dokumente still übergangen werden.
- Die Doppelbelegungs-Prüfung `documentExists()` sitzt in
  `ModelShareSplitEdit`, nicht im Repository — dieselbe Platzierung wie bei
  `ModelBuyEdit`, `ModelSaleEdit`, `ModelDividendEdit` und
  `ModelBrokerageEdit`. Sie prüft nur innerhalb von `share_splits` und meldet
  einen Hinweis, blockiert das Speichern aber nicht: zwei Splits können
  legitim auf derselben Bankmitteilung stehen.

### Changed

- `IViewShareEdit` und `IModelShareEdit` um je eine Methode erweitert
  (`setSplitInfo()`, `loadSplits()`); `PresenterShareEdit::populateSummary()`
  aktualisiert die Split-Zeile im selben Durchlauf wie die Geldsummen.

## [1.11.0] - 2026-08-08

### Added

- Aktiensplit-Behandlung, Phase 2c: neue, gemeinsame Klasse
  `SaleFifoAllocator` (`app/utils/`) ersetzt die zuvor dreifach duplizierte
  FIFO-Verkaufszuteilung in `PresenterSaleEdit::onSave()`,
  `refreshDerivedValues()` (Live-Vorschau) und `ViewSaleEdit::onShowDetails()`
  (Details-Dialog). Rechnet Verkaufsmenge und Kauf-Restmengen intern auf die
  heutige Skala um und liefert das zugeteilte Stück je Kauf in dessen
  eigener Beleg-Skala zurück — `ModelSaleEdit::addSale()`/`updateSale()`/
  `removeSale()` bleiben dadurch unverändert. Zwei neue
  `IModelSaleEdit`-Methoden (`loadSplits()`,
  `loadAvailableBuysForDepotExcludingSale()`) versorgen die Zuteilung.
  `ViewSaleEdit::onShowDetails()` zeigt seither durchgängig auf heutiger
  (split-bereinigter) Skala.

### Fixed

- `PresenterSaleEdit::onSave()` übernahm beim Bearbeiten des jüngsten
  Verkaufs bisher unverändert die gespeicherten `SaleBuyDetails`, selbst
  wenn sich die Verkaufsmenge im Formular geändert hatte — ein von Splits
  unabhängiger, vorbestehender Bug. Die FIFO-Zuteilung wird jetzt in jedem
  Fall frisch berechnet, sobald der bearbeitete Verkauf der jüngste ist;
  Live-Vorschau und tatsächliches Speichern laufen dadurch nicht mehr
  auseinander.

## [1.10.0] - 2026-08-07

### Added

- Aktiensplit-Behandlung, Phase 2a: `ShareCalculator::compute()` wendet den
  in Phase 1 angelegten Rechenkern (`ShareSplitAdjuster`) jetzt tatsächlich
  an. Käufe und Verkäufe werden vor jeder Berechnung von ihrer jeweiligen
  Beleg-Skala auf die heutige, nach allen bekannten Splits gültige Skala
  umgerechnet — betrifft Bestand, Depotwert-Grid, Footer-Summen und
  `ShareDetailsForm` gleichermassen. Brokerage, Rabatt und Steuern sind
  Geldbeträge und bleiben unskaliert. Ohne gespeicherte Splits ist das
  Ergebnis bitgenau identisch zum bisherigen Verhalten — bestätigt durch die
  vollständig unveränderten Bestandstests. Vier neue Tests in
  `tst_sharecalculator.cpp`, angelehnt an den Alphabet-Feldfall aus
  ARCHITECTURE.md.
  Noch nicht angepasst: die Chart-Modelle (`ModelPortfolioChart`/
  `ModelChart`) und die FIFO-Verkaufszuteilung (`ModelSaleEdit`) — siehe
  `docs/architecture/ARCHITECTURE.md`, "Offene Punkte", "Aktiensplits werden
  nicht behandelt".

## [1.9.0] - 2026-08-07

### Added

- Datengrundlage für die Behandlung von Aktiensplits (Phase 1 von vier,
  siehe `docs/architecture/ARCHITECTURE.md`, "Offene Punkte", "Aktiensplits
  werden nicht behandelt"): neue Tabelle `share_splits` (Datum, Verhältnis
  `ratio_new`/`ratio_old`, je Split gesetztes Kennzeichen, ob die
  Kurshistorie vor diesem Datum bereits split-bereinigt vorliegt). Neues
  Repository `ShareSplitRepository` sowie der zustandslose, datenbankfreie
  Rechenkern `ShareSplitAdjuster` (`app/utils/`) zur Umrechnung zwischen der
  in `buys`/`sales`/`daily_values` gespeicherten Beleg-Skala und der
  heutigen, nach allen Splits gültigen Skala. Ohne sichtbare Auswirkung auf
  die Anwendung — die Anwendung in `ShareCalculator`, den Chart-Modellen und
  der FIFO-Verkaufszuteilung folgt in Phase 2. Neue Testziele
  `tst_sharesplitrepository` und `tst_sharesplitadjuster`.

## [1.8.0] - 2026-08-06

### Added

- Aktien mit Anteilen im Bestand müssen jetzt zwingend Tageswerte abrufen.
  Im Dialog "Aktie editieren" lassen sich die Update-Typen "Markt-Preis" und
  "Keine" nicht mehr wählen, solange Anteile gehalten werden; eine Hinweiszeile
  nennt den Grund, und das aktive Umstellen auf einen unzulässigen Typ wird
  abgewiesen. Ein bereits gespeicherter unzulässiger Typ blockiert dagegen
  nicht das Speichern anderer Änderungen an derselben Aktie — sonst liesse
  sich an einem delisteten Papier, für das es keine Tageswert-Quelle mehr
  gibt, nicht einmal der Name korrigieren.
  Hintergrund: Aktien ohne Tageswert-Historie lassen sich an keinem
  vergangenen Stichtag bewerten und fallen vollständig aus dem Depotwert-Chart
  heraus — die Kurve liess diese Positionen bisher stillschweigend weg. Die
  Regel liegt im neuen, datenbankfreien Modul `ShareUpdateRules`
  (`app/utils/`) mit eigenem Testziel `tst_shareupdaterules`. Siehe
  `docs/architecture/ARCHITECTURE.md`, "Tageswert-Historie bei Bestand > 0
  erzwingen".
- Beim Programmstart weist eine Meldung auf Aktien hin, die trotz Bestand
  keine Tageswerte abrufen — mit Name, WKN und aktuellem Update-Typ sowie der
  Begründung, warum die Umstellung dringlich ist: die Datenquellen liefern nur
  ein begrenztes Zeitfenster rückwirkend, die in der Zwischenzeit
  ausgelaufenen Tage sind dauerhaft verloren. Betrifft Aktien, die vor dieser
  Änderung angelegt wurden; die Meldung verschwindet von selbst, sobald die
  Einstellung stimmt.

### Changed

- `PresenterShareAdd::onSave()` setzt den Update-Typ neu angelegter Aktien
  explizit auf "Beide", statt sich auf den Vorgabewert von `ShareObject` zu
  verlassen. Der Anlage-Dialog bietet keine Update-Typ-Auswahl an und erzwingt
  ein Kaufvolumen grösser 0 — eine neue Aktie hat also immer Bestand und
  braucht zwingend Tageswerte. Ohne die explizite Zuweisung würde eine spätere
  Änderung des Vorgabewerts stillschweigend Aktien ohne Kurshistorie anlegen.

## [1.7.0] - 2026-08-06

### Added

- Neuer Tab "Depotwert-Chart" im Hauptfenster (zwischen "Kompletter
  Depotwert" und "Kompletter Marktwert"): stellt die tatsächliche
  Wertentwicklung des gesamten Portfolios über die Zeit dar. Die Linie
  bewegt sich ausschliesslich durch Kursänderungen, Dividenden, realisierte
  Verkaufsgewinne und Kosten — Ein- und Auszahlungen verschieben sie nicht,
  ein Kauf über 5.000 Euro lässt sie also unverändert. Zeitraumsteuerung
  (Start-Datum / Interval / Anzahl) und Mausrad-Zoom wie im Aktien-Chart,
  Kurve abschnittsweise grün/rot nach Vorzeichen mit waagerechter
  Null-Linie, Hover-Tooltip mit Datum sowie Entwicklung in Euro und Prozent.
  Aktien ohne Tageswert-Historie werden ausgeschlossen und in einer
  Warnzeile unter dem Chart benannt. Siehe
  `docs/architecture/ARCHITECTURE.md`, "PortfolioChartForm-Details".
- Neuer, datenbankfreier Rechenkern `PortfolioSeriesCalculator`
  (`app/utils/`) mit eigenem Testziel `tst_portfolioseriescalculator`.
- Diagnose-Export im Depotwert-Chart: der Knopf "Diagnose speichern…"
  schreibt je Aktie die Anzahl geladener Datensätze und je Stichtag alle
  Bestandteile der Berechnung als CSV.

### Fixed

- Depotwert-Chart: der Hover-Tooltip zeigte die Cursorposition statt des
  Datenpunkts, weil `QLineSeries::hovered()` Achsenkoordinaten liefert. Bei
  gleichem Datum erschienen dadurch je nach Zeigerhöhe unterschiedliche
  Eurobeträge, und der Prozentwert blieb konstant bei 0,00 %. Der Tooltip
  rastet jetzt auf den nächstgelegenen Datenpunkt ein.
- Depotwert-Chart: Einträge ohne gültiges Datum wurden am ersten Stichtag
  verbucht statt ignoriert, weil ein ungültiges `QDate` in Qt kleiner ist als
  jedes gültige. Die Kurve zeigte dadurch Kosten Jahre vor dem ersten Kauf.
  Solche Einträge fliessen jetzt nicht mehr ein und werden im Diagnose-Export
  gezählt.
- Depotwert-Chart: die Obergrenze für "Anzahl" richtet sich nach dem ersten
  Kauf statt nach dem ältesten Tageswert — vor dem ersten Kauf gibt es kein
  Portfolio, die Kurve läge dort zwangsläufig auf null.
- Das Testziel `tst_sharecalculator` war in keiner `CMakeLists.txt`
  eingetragen und wurde daher nie gebaut, obwohl `TESTING.md` es unter den
  ausführbaren Tests aufführt. Nachgetragen in `tests/utils/CMakeLists.txt`.

## [1.6.0] - 2026-08-03

### Added

- Neue Option "Beim Minimieren in den Infobereich (Tray) legen" (Einstellungen
  → &Tray..., `TraySettingsForm`, Standard: aus): ist sie aktiviert, wird das
  Hauptfenster beim Minimieren nicht mehr in die Taskleiste, sondern
  vollständig versteckt und über ein Symbol im Infobereich wieder erreichbar
  (einfacher Klick auf das Symbol oder "Anzeigen" im Kontextmenü stellt das
  Fenster wieder her). Steht auf dem System kein Infobereich zur Verfügung,
  bleibt das bisherige Minimieren-Verhalten unverändert. Siehe
  `docs/architecture/ARCHITECTURE.md`, "Minimieren wahlweise in Taskleiste
  oder Tray".
- Neues, mehrstufiges Anwendungs-Icon (`IconProvider::appIcon()`,
  16/32/48/256px) — verwendet für das Tray-Icon selbst sowie neu für
  Fenster-/Taskleisten-Titel (`QApplication::setWindowIcon()` in
  `main.cpp`), die zuvor nur das generische Qt-Standardsymbol zeigten.
- Die Anwendung lässt sich nur noch einmal gleichzeitig starten
  (`SingleInstanceGuard`, `app/core/`): ein zweiter Startversuch holt die
  bereits laufende Instanz in den Vordergrund (auch aus dem Tray) und zeigt
  in der zweiten, sich sofort wieder beendenden Instanz einen kurzen
  Hinweis. Siehe `docs/architecture/ARCHITECTURE.md`, "Die Anwendung darf
  nur einmal gestartet werden".

## [1.5.0] - 2026-08-02

### Added

- Tooltip beim Hovern über die "Vortag"-Spalte und die davorliegende
  Entwicklungs-Pfeil-Icon-Spalte zeigt die Gesamtänderung der Position
  (Anteile × Kurswert-Entw.) statt der reinen Pro-Aktie-Kursänderung, inkl.
  Rechenweg und unabhängig eingefärbtem Pro-Stück-/Gesamtwert. Der Footer
  zeigt zusätzlich die Gesamtänderung des kompletten Portfolios. Siehe
  `docs/architecture/ARCHITECTURE.md`, "Vortag-Spalte + Piktogramm-Spalte:
  Tooltip mit Gesamtänderung".

## [1.4.2] - 2026-08-02

### Fixed

- Im Aktien-Chart (ShareDetailsForm-Tab und Rechtsklick-`ChartPopup`) zeigte
  der Hover-Tooltip der Kauf-/Verkauf-Markerlinien sowie der beiden
  Stück-Serien ("Anteile"/"Gehandelte Anteile") die Stückzahl auf ganze
  Stück gerundet an, obwohl Käufe/Verkäufe bis zu 4 Nachkommastellen haben
  können. `ViewChart::onReferenceLineHovered()` und `ViewChart::
  onSeriesHovered()` formatieren die Stückzahl jetzt mit 4 statt 0
  Nachkommastellen, konsistent zur restlichen Anwendung. Siehe
  `docs/architecture/ARCHITECTURE.md`, "ChartForm-Details".

## [1.4.1] - 2026-08-01

### Fixed

- Fenstertitel zeigte bei geöffnetem Portfolio zusätzlich dessen Dateinamen
  an ("Share Portfolio Manager - portfolio.db") — redundant zur bereits
  vorhandenen, live aktualisierten Anzeige des vollen Pfads unten rechts in
  der Statusleiste. `MainWindow::updateWindowTitle()` wurde entfernt; ihre
  Aufrufer aktualisieren jetzt nur noch die Statusleiste. Siehe
  `docs/architecture/ARCHITECTURE.md`, "Fenstertitel — Version statt
  Dateiname".

### Added

- Fenstertitel zeigt stattdessen die aktuelle Applikationsversion an
  ("Share Portfolio Manager (Version X.Y.Z)"), dynamisch über
  `QCoreApplication::applicationVersion()` — dieselbe Quelle, die
  `AboutForm` bereits verwendet. Siehe `docs/architecture/ARCHITECTURE.md`,
  "Fenstertitel — Version statt Dateiname".

## [1.4.0] - 2026-07-31

### Added

- Rahmenloses Popup-Fenster (`ChartPopup`) mit nur Überschrift (Aktienname +
  Zeitraum/Entwicklung) + Graph + Legende, portiert vom C#-Referenz-Popup
  `FrmChart`. Öffnet sich per einfachem Rechtsklick auf eine Zeile in einer
  der beiden Portfolio-Tabellen im Hauptfenster (Depotwert-/Marktwert-Tab)
  und schließt sich automatisch, sobald die Maus den Fensterbereich
  verlässt. Mausrad über dem Chart ändert weiterhin den dargestellten
  Zeitraum, da die bestehende `ViewChart`-Steuerung wiederverwendet wird
  (neuer Compact-Modus blendet lediglich die Selektion-/Zeitraum-
  Steuerelemente aus dem Layout aus, ohne ihre Funktionalität abzuschalten).
  Popup-Breite ist die Hauptfensterbreite minus 50px, horizontal zum
  Hauptfenster zentriert. Siehe `docs/architecture/ARCHITECTURE.md`,
  "ChartPopup — Rechtsklick-Popup-Chart".

## [1.3.0] - 2026-07-31

### Added

- Neue form-weite Warnzeile im ShareDetailsForm-Dialog ("Aktie sollte
  aktualisiert werden! Daten sind evtl. nicht auf dem aktuellen Stand."),
  unterhalb des Tab-Widgets — portiert von `toolStripStatusLabelUpdate` in
  der C#-Referenz (`ShareDetailsForm_Shown()`). Wird einmalig beim Öffnen
  des Dialogs geprüft: kein Warnhinweis, wenn für die Aktie ohnehin keine
  Tageswerte abgerufen werden (Update-Typ "Nur Kurs"/"Kein Update" —
  bewusste Einstellung), sonst Warnhinweis, wenn entweder gar keine
  Tageswerte vorhanden sind oder der neueste vorhandene Tageswert älter als
  der letzte Werktag ist. Siehe `docs/architecture/ARCHITECTURE.md`,
  "ShareDetailsForm-Details".

## [1.2.0] - 2026-07-30

### Added

- Legende im Aktien-Chart-Tab (ShareDetailsForm) um zwei Einträge "Ältere
  Käufe" (Türkis) und "Ältere Verkäufe" (Orange) erweitert — erscheinen
  sobald mindestens ein Kauf bzw. Verkauf im aktuell angezeigten Zeitraum
  liegt, der nicht der jeweils global letzte ist, z. B. weil der Nutzer die
  Zeitspanne vergrößert hat und dadurch ältere Käufe/Verkäufe erstmals im
  Graphen auftauchen. Dieselbe Farbe wie die bereits vorhandenen türkisen/
  orangen Markerlinien im Chart, portiert vom C#-Referenz-Verhalten. Siehe
  `docs/architecture/ARCHITECTURE.md`, "ChartForm-Details".

## [1.1.0] - 2026-07-30

### Added

- Einheitliche Selektionsfarbe (blauer Hintergrund, gelbe Schrift) für die
  selektierte Zeile in allen Grids der Anwendung, analog zur
  C#-Referenzanwendung — bisher nutzten alle Tabellen stattdessen die
  Standard-Highlight-Farbe der Qt-Palette bzw. des Systemthemes,
  uneinheitlich je nach Plattform. Neuer zentraler Helper `GridStyle`
  (`app/widgets/GridStyle.h`), angewandt auf beide MainWindow-Haupttabellen
  (Depotwert, Marktwert) sowie über `OverviewTabWidget` automatisch auf alle
  fünf Edit-Dialoge und die drei Tabs in ShareDetailsForm. Siehe
  `docs/architecture/ARCHITECTURE.md`, "Grid-Selektionsfarbe (Blau/Gelb) in
  allen Grids".

### Fixed

- Die von `TwoLineDelegate` gerenderten (zweizeiligen) Spalten der beiden
  MainWindow-Haupttabellen (Kosten/Dividenden, Preis, Vortag, Aktuelle
  Entwicklung, Einzahlung/Marktwert, Komplette Entwicklung, Kpl.
  Einzahlung/Kpl. Marktwert) übernahmen die neue Grid-Selektionsfarbe
  zunächst nicht, da Qt eine per Stylesheet gesetzte `item:selected`-Regel
  nicht in eine über `QPalette` abfragbare Farbe zurückspiegelt. Siehe
  `docs/architecture/ARCHITECTURE.md`, "TwoLineDelegate".

## [1.0.2] - 2026-07-29

### Changed

- `OrganizationName` (fließt über `QStandardPaths::AppConfigLocation` in den
  Konfigurationspfad unter Linux ein, siehe `1.0.1`) von `"nessie1980"` auf
  den neutralen Bezeichner `"BT"` geändert.
- Die Programmversion wird jetzt aus einer zentralen, per CMake generierten
  `Version.h` bezogen (`app/Version.h.in` → `configure_file()`), statt aus
  einem separaten Hardcode in `main.cpp`. Verhindert künftig, dass ein
  Versionsbump an einer zweiten Stelle vergessen wird — genau das war beim
  Bump auf `1.0.1` passiert. Siehe `docs/architecture/ARCHITECTURE.md`,
  "Versionierung".

## [1.0.1] - 2026-07-29

### Fixed

- `settings.ini` wurde im Linux-AppImage nie dauerhaft gespeichert: nach
  jedem Neustart musste u. a. das Dokumente-Root-Verzeichnis erneut gewählt
  werden. Ursache war `AppStartup::settingsPath()`, das auf
  `QCoreApplication::applicationDirPath()` basierte — im AppImage der bei
  jedem Start neu und zufällig gemountete FUSE-Pfad. Betraf strukturell auch
  Windows-Standardinstallationen unter `Program Files`, wo dieses
  Verzeichnis für normale Benutzerkonten nicht ohne Weiteres beschreibbar
  ist. Umgestellt auf `QStandardPaths::AppConfigLocation`, stabil und
  nutzerseitig beschreibbar über alle Paketierungsformen hinweg (AppImage,
  Windows-Installer, portabler Build). Siehe
  `docs/architecture/ARCHITECTURE.md`, "settings.ini nicht persistent im
  AppImage".

[1.11.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.10.0...v1.11.0
[1.10.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.9.0...v1.10.0
[1.9.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.8.0...v1.9.0
[1.8.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.7.0...v1.8.0
[1.7.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.6.0...v1.7.0
[1.6.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.5.0...v1.6.0
[1.5.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.4.2...v1.5.0
[1.4.2]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.4.1...v1.4.2
[1.4.1]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.4.0...v1.4.1
[1.4.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.3.0...v1.4.0
[1.3.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.2.0...v1.3.0
[1.2.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.1.0...v1.2.0
[1.1.0]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.0.2...v1.1.0
[1.0.2]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.0.1...v1.0.2
[1.0.1]: https://github.com/nessie1980/SharePortfolioManager-QT/compare/v1.0.0...v1.0.1
