# Architektur {#architecture}

## Überblick

Der **Share Portfolio Manager** ist eine Desktop-Anwendung zur Verwaltung von Aktienportfolios. Sie
ermöglicht das Erfassen von Käufen, Verkäufen, Dividenden und Brokeragegebühren sowie das
automatische Abrufen und Parsen von Kursdaten aus dem Internet.

Entwickelt mit Qt/C++ für Windows und Linux.

---

## Technologie-Entscheidungen

| Bereich | Technologie | Begründung |
| ------ | ------ | ------ |
| UI-Framework | Qt Widgets | Plattformunabhängig, ausgereift |
| Charting | Qt Charts (Qt6::Charts) | Offizielles Qt-Modul, keine eigene QPainter-Chart-Implementierung nötig (Aktien-Chart-Tab in ShareDetailsForm) |
| Datenspeicherung | SQLite (QSqlDatabase) | Filterung per SQL, skalierbar, kein Server nötig |
| Mehrsprachigkeit | Qt i18n (.ts / .qm) | Eingebaut, kein Neubuild bei Sprachwechsel |
| HTTP / REST | QNetworkAccessManager | Eingebaut in Qt, async, plattformübergreifend |
| JSON-Parsing | QJsonDocument | Eingebaut in Qt |
| PDF-Parsing | pdftotext + QProcess | Bewährt, sauber gewrappt — wandelt PDF in Text für den Regex-Parser |
| PDF-Vorschau | Qt PDF (`QPdfView`) | Qt-Viewer seit 6.4, kein externer Prozess. Fallback: pdftoppm. |
| Logging | Logger-Lib | Wiederverwendbar, Bit-Flag-Levels |
| Einstellungen | QSettings (INI) | Einfach, menschenlesbar, kein XML-Overhead |
| Build-System | CMake 3.21+ | Standard für C++, IDE-unabhängig |

---

## Modulstruktur

@code{.unparsed}
spm-qt/
├── libs/
│   ├── logger/          # Wiederverwendbare Logger-Bibliothek (statisch)
│   │   └── src/         # LogEntry.h/.cpp, Logger.h/.cpp
│   └── parser/          # Wiederverwendbare Parser-Bibliothek (statisch)
│       └── src/         # DataTypes.h, ParsingValues.h/.cpp, Parser.h/.cpp
│           └── JsonObjects/  # OnVistaObjects.h, YahooObjects.h, EodhdObjects.h
├── app/                 # Hauptanwendung (Qt Widgets)
│   ├── core/            # Database-Singleton (eigene statische Library)
│   ├── models/          # Domänenobjekte (ShareObject, BuyObject, ...)
│   ├── repositories/    # Datenbankzugriff pro Entität
│   ├── config/          # Konfigurationsklassen (AppSettings, WebSitesConfig, ...)
│   ├── utils/           # Statische Hilfsklassen (ShareCalculator, ShareUpdateRules, ...)
│   ├── forms/           # UI-Schicht — je Fenster ein MVP-Triad
│   │   └── UiConstants.h   # Gemeinsame UI-Größenkonstanten (kFieldHeight, kButtonHeight)
│   ├── AppStartup.h/.cpp   # Startup-Helfer (testbar, verwendet in main())
│   ├── IconProvider.h/.cpp # Icon-Set-Verwaltung (wechselbare Icon-Sets)
│   └── resources/       # Icons (PNG), Sounds (WAV), resources.qrc
├── docs/
│   ├── architecture/    # Diese Dokumente
│   └── doxygen/         # Doxygen-Konfiguration + Theme
├── translations/        # .ts-Quelldateien (spm_de.ts, spm_en.ts)
├── tools/
│   └── xml-importer/        # Einmaliger Import der alten C#-Portfolio.xml (Konsole)
└── tests/              # Neun Verzeichnisse, alle direkt aus der Root-CMakeLists.txt
    ├── logger/          # Unit-Tests für Logger
    ├── parser/          # Unit-Tests für Parser + FakeNetworkAccessManager
    ├── repositories/    # Unit-Tests für alle sieben Repositories
    ├── database/        # Unit-Tests für Database
    ├── app/             # AppStartup, IconProvider, SingleInstanceGuard
    ├── config/          # WebSitesConfig, DocumentsConfig
    ├── utils/           # ShareCalculator, PortfolioSeriesCalculator, ShareUpdateRules, ShareSplitAdjuster, DocumentClassifier, CalculationReport, CalculationBreakdown
    ├── xml-importer/    # XmlPortfolioParser, PortfolioValidator, PortfolioImporter
    └── forms/           # Unit-Tests für Forms (MainWindow, ShareAddForm, ShareEditForm, BuysForm, SalesForm, DividendForm, BrokeragesForm, OwnMessageBox, BackupProgressForm, ShareDetailsForm, ChartForm, PortfolioChartForm, CalculationOverviewForm, OverviewTabWidget, BackupSettingsForm, TraySettingsForm, DocumentsSettingsForm)
@endcode

---

## Schichtenarchitektur

@code{.unparsed}

┌─────────────────────────────────────────────────────────┐
│                    Presentation Layer                   │
│            Qt Widgets  (QWidget / QDialog)              │
│              View — passiv, keine Logik                 │
├─────────────────────────────────────────────────────────┤
│                    Presenter Layer                      │
│         QObject-Subklassen mit Signals & Slots          │
│      Verbindet View (über IView-Interface) mit Model    │
├─────────────────────────────────────────────────────────┤
│                     Model Layer                         │
│         Validierung, Geschäftslogik, Zustand            │
├─────────────────────────────────────────────────────────┤
│                   Repository Layer                      │
│       Abstrakte Interfaces + SQLite-Implementierung     │
│                  (QSqlDatabase)                         │
├─────────────────────────────────────────────────────────┤
│                    Domain Models                        │
│    ShareObject, BuyObject, SaleObject, DividendObject   │
│              BrokerageObject (POCOs)                    │
├────────────────┬────────────────┬───────────────────────┤
│  Logger-Lib    │  Parser-Lib    │  Config-Schicht        │
│  (statisch)    │  (statisch)    │  AppSettings (INI)    │
│                │  REST + Regex  │  WebSitesConfig       │
│                │                │  DocumentsConfig      │
└────────────────┴────────────────┴───────────────────────┘
@endcode

---

## Build-Struktur (CMake)

Das Projekt ist in vier statische Libraries und eine ausführbare Datei aufgeteilt:

@code{.unparsed}
Logger    (libs/logger)          ← keine internen Abhängigkeiten
Parser    (libs/parser)          ← linkt Logger
Database  (app/core)             ← linkt Qt6::Sql
SharePortfolioManager (app)      ← linkt Logger, Parser, Database
@endcode

Tests linken direkt gegen die jeweiligen Libraries:

@code{.unparsed}
tst_logger              ← Logger
tst_parser              ← Parser, Logger
tst_buyrepository  \
tst_salerepository  |
tst_dividendrepository| ← Database, Qt6::Sql
tst_sharerepository |
tst_brokeragerepository|
tst_dailyvaluesrepository|
tst_sharesplitrepository/
tst_database            ← Database, Qt6::Sql
tst_mainwindow          ← alle ShareEditForm-, ShareAddForm-, BuysForm- (Compile-Dep.), SalesForm- (Compile-Dep. seit 22.08.2026), DividendForm- (Compile-Dep. seit 22.08.2026), BrokeragesForm-, OwnMessageBox-, BackupProgressForm-Quelldateien + alle Repositories + ShareCalculator
tst_buysform            ← BuysForm (ModelBuyEdit, PresenterBuyEdit, ViewBuyEdit) + BuyRepository, BrokerageRepository, ShareRepository
tst_dividendform        ← DividendForm (ModelDividendEdit, PresenterDividendEdit, ViewDividendEdit) + alle Repositories inkl. DailyValuesRepository + DividendVolumeChecker, ShareSplitAdjuster, ShareSplitHint (ohne Qt6::Charts/Multimedia)
tst_salesform           ← SalesForm (ModelSaleEdit, PresenterSaleEdit, ViewSaleEdit) + BuyRepository, BrokerageRepository, SaleRepository, ShareRepository
tst_ownmessagebox       ← OwnMessageBox + IconProvider (kein DB-/MainWindow-Bezug)
tst_backupform          ← BackupWorker, BackupProgressDialog UND eine echte MainWindow-Konstruktion (createBackup() ist privat) — Quellenliste spiegelt deshalb tst_mainwindow, minus FakeNetworkAccessManager
tst_shareeditform       ← ViewShareEdit + alle vier Sub-Form-Trios als Compile-Dep. (BuysForm, SalesForm, DividendForm, BrokeragesForm) + alle Repositories
tst_backupsettingsform  ← BackupSettingsForm + AppSettings, IconProvider (kein DB-/MainWindow-Bezug)
tst_sharedetailsform    ← PresenterShareDetails über Fake-View/Fake-Model (IViewShareDetails, IModelShareDetails) — keine DB, keine Qt-Widgets, kein ShareCalculator
tst_chartform           ← PresenterChart über Fake-View/Fake-Model (IViewChart, IModelChart) — keine DB, keine Qt-Widgets, keine Qt-Charts-Instanziierung
tst_shareupdaterules    ← nur Qt6::Test + ShareObject (Enums) — header-only Regelmodul, keine DB, keine Widgets, kein QApplication
tst_documentclassifier  ← DocumentsConfig + DocumentClassifier, linkt Parser
tst_documentfieldvalue  ← DocumentFieldValue, linkt Parser
tst_sharecalculator     \
tst_portfolioseriescalculator| ← alle Repositories + ShareCalculator, Database, Qt6::Sql
tst_sharesplitadjuster  ← nur Qt6::Test + ShareSplitObject — zustandslos, datenbankfrei, kein QApplication
tst_salefifoallocator   ← nur Qt6::Test + BuyObject, ShareSplitObject — zustandslos, datenbankfrei, kein QApplication
tst_dividendvolumechecker ← nur Qt6::Test + BuyObject, SaleObject, ShareSplitObject, ShareSplitAdjuster — zustandslos, datenbankfrei, kein QApplication
tst_overviewtabwidget   ← nur OverviewTabWidget, keine DB, kein ShareCalculator (korrigiert 07.08.2026)
tst_portfoliochartform  ← PortfolioChartForm-Trio + ModelPortfolioChart + PortfolioSeriesCalculator + alle Repositories (zwei Testklassen seit Phase 2b, 07.08.2026 — TestPortfolioChartForm + TestModelPortfolioChart, eigener main() statt QTEST_MAIN)
tst_calculationoverviewform ← PresenterCalculationOverview über Fake-View/Fake-Model + CalculationBreakdown, SaleFifoAllocator, ShareCalculator und dessen Repositories (27.10.2026, Tab "Depot- vs. Marktwert"; SaleFifoAllocator seit v1.30.1)
tst_calculationreport / tst_calculationbreakdown ← CalculationReport bzw. CalculationBreakdown + ModelPortfolioChart, PortfolioSeriesCalculator, SaleFifoAllocator, alle Repositories (23.10. bzw. 27.10.2026)
tst_documentssettingsform ← DocumentsSettingsForm + DocumentRootMigrator + AppSettings
tst_documentsxml        ← DocumentsConfig + echte Belege (Phase 5, 21.08.2026, Regression-Prüfung für Documents.xml)
tst_appsettings         ← AppSettings, linkt Database (26.08.2026, Auslagerung aus tst_mainwindow)
tst_brokeragesform      ← BrokeragesForm (ModelBrokerageEdit, PresenterBrokerageEdit, ViewBrokerageEdit) + OverviewTabWidget, DocumentPreviewPanel, OwnMessageBox, DocumentClassifier, PdfTextExtractor + alle Repositories außer DailyValues (26.08.2026, Auslagerung aus tst_mainwindow)
tst_shareaddform        ← ShareAddForm (ModelShareAdd, PresenterShareAdd, ViewShareAdd) + WebSitesConfig, DocumentFieldNames, OverviewTabWidget, DocumentPreviewPanel, OwnMessageBox, DocumentClassifier, PdfTextExtractor + alle Repositories außer DailyValues (26.08.2026, Auslagerung aus tst_mainwindow)
tst_splitratiochecker   ← nur Qt6::Test + SplitRatioChecker, ShareSplitAdjuster, BuyObject, SaleObject, ShareSplitObject — zustandslos, datenbankfrei (22.08.2026)
tst_valueformatter / tst_numberparser / tst_chartpointsearch / tst_shareapiurl ← nur Qt6::Test — header-only Hilfsklassen ohne app-Quellen (05.09., 06.09., 19.09. bzw. 12.12.2026)
tst_brokerageassignment ← nur Qt6::Test + BrokerageObject — zentrale Kostenzuordnung, zustandslos, datenbankfrei (30.12.2026, v1.42.3)
tst_traysettingsform    ← TraySettingsForm + AppSettings, IconProvider
tst_apisettingsform     ← ApiSettingsForm + AppSettings, IconProvider (12.12.2026, v1.35.0)
tst_appstartup / tst_iconprovider / tst_singleinstanceguard  ← AppStartup, IconProvider bzw. SingleInstanceGuard
tst_sharesplitsform     ← ShareSplitsForm MVP (ModelShareSplitEdit, PresenterShareSplitEdit, ViewShareSplitEdit) — Phase 3a, 08.08.2026
tst_sharesplithint      ← ShareSplitHint Hilfsklasse (Phase 3b, 09.08.2026)
tst_splitpricejumpdetector ← SplitPriceJumpDetector (Phase 4c, 13.08.2026)
tst_splitaudit ← SplitAudit (Phase 4b, 20.08.2026)
tst_websitesconfig / tst_documentsconfig  ← WebSitesConfig bzw. DocumentsConfig, linken Parser
tst_xmlportfolioparser / tst_portfoliovalidator / tst_portfolioimporter  ← tools/xml-importer + Repositories
@endcode

@note Diese Aufstellung wurde am 06.08.2026 vollständig gegen alle neun
`tests/`-Unterverzeichnisse abgeglichen und umfasste zu diesem Zeitpunkt alle
31 Testziele; seit `tst_sharesplitrepository`/`tst_sharesplitadjuster`
(07.08.2026, Phase 1 der Aktiensplit-Behandlung) waren es 33, seit
`tst_salefifoallocator` (07.08.2026, Phase 2c) waren es 34, seit
`tst_sharesplitsform` (08.08.2026, Phase 3a) waren es 35, seit
`tst_sharesplithint` (09.08.2026, Phase 3b) 36, seit
`tst_splitpricejumpdetector` (13.08.2026) 37, seit
`tst_splitaudit` (20.08.2026, Phase 4b) 38 und seit
`tst_dividendvolumechecker` (21.08.2026, Phase 3 der Ex-Tag-Behandlung) 39,
seit `tst_documentsxml` (21.08.2026, Phase 5) 40, seit `tst_dividendform` (22.08.2026, Auslagerung aus `tst_mainwindow`) und `tst_salesform` (22.08.2026, Auslagerung aus `tst_mainwindow`) waren es 43 und seit `tst_ownmessagebox` und `tst_backupform` (22.08.2026, beide Auslagerung aus `tst_mainwindow`) sind es 45. Die vollständige Startbefehl-Liste steht in TESTING.md,
"Einzelnen Test direkt starten".

@note Korrektur 22.08.2026: 
1. Die Kette oben zählte um eins zu niedrig — `tst_documentfieldvalue` wurde 
   nie mitgezählt. Nachgezählt sind es 42 Ziele. Mit `tst_salesform` waren es 43.
2. Die Aufstellung im Block oben ist jetzt vollständig aktualisiert — alle 
   fehlenden Tests (`tst_documentfieldvalue`, `tst_documentsxml`, 
   `tst_sharesplithint`, `tst_sharesplitsform`, `tst_splitaudit`, 
   `tst_splitpricejumpdetector`) wurden hinzugefügt. Die Startbefehl-Liste in 
   TESTING.md ist vollständig und in beide Richtungen abgeglichen.

@note Umzug `TestOwnMessageBox`/`TestBackupForm` (22.08.2026): letzte zwei
Klassen aus `tst_mainwindow.cpp` herausgelöst, `tst_mainwindow.cpp` ist damit
wieder auf eine einzige Testklasse (`TestMainWindow`) zurückgeschnitten — 43
Ziele + diese beiden neuen sind 45. Details siehe Abschnitt
"tst_mainwindow.cpp in eigene Testdateien aufteilen" weiter unten.

@note Zweite Stufe (26.08.2026): aus `TestMainWindow` selbst sind die drei
MVP-Trios ShareAddForm, ShareEditForm und BrokeragesForm sowie die
AppSettings-Faelle herausgeloest — drei neue Ziele (`tst_brokeragesform`,
`tst_shareaddform`, `tst_appsettings`), damit 48. `TestMainWindow` haelt
noch 114 der urspruenglich 255 Testmethoden. Details im selben Abschnitt
weiter unten.

@note Abgleich 16.11.2026: 55 `qt_add_executable(tst_…)`-Ziele in den neun
`tests/`-Unterverzeichnissen. Die Kette oben endete bei 48 und lag dabei um
eins zu niedrig, weil `tst_splitratiochecker` (22.08.2026) nie mitgezählt
wurde — am 26.08.2026 waren es also 49. Danach kamen `tst_valueformatter`
(05.09.2026), `tst_numberparser` (06.09.2026), `tst_chartpointsearch`
(19.09.2026), `tst_calculationreport` (23.10.2026) sowie
`tst_calculationbreakdown` und `tst_calculationoverviewform` (27.10.2026)
hinzu: 55. Im Block oben fehlten sieben Ziele, sie sind nachgetragen. Die
Startbefehl-Liste in TESTING.md ist in beide Richtungen abgeglichen; dort
fehlten drei Einträge.

@note Ergänzt 12.12.2026: `tst_shareapiurl` (Refactor v1.33.1) — 56 Ziele.

@note Ergänzt 12.12.2026: `tst_apisettingsform` (v1.35.0) — 57 Ziele.

---

## UI-Größenkonstanten (forms/UiConstants.h)

Alle Eingabe-Widgets und Buttons in allen Form-Dialogen verwenden gemeinsame Konstanten
aus `app/forms/UiConstants.h`:

```cpp
namespace UiConstants {
    constexpr int kFieldHeight  = 24;  // QLineEdit, QComboBox, QDateEdit, QTimeEdit
    constexpr int kButtonHeight = 24;  // QPushButton
}
```

Diese werden in den `addRow()`-Implementierungen aller Views automatisch per
`field->setFixedHeight(UiConstants::kFieldHeight)` gesetzt — ein einziger Wert
steuert damit alle ~80 Eingabe-Widgets über alle Dialoge.

---

## MVP-Pattern

Das **Model-View-Presenter**-Pattern wird konsequent für alle Fenster verwendet.

### Struktur pro Fenster

@code{.unparsed}
forms/BuysForm/
├── IViewBuyEdit.h          ← reines Interface (pure virtual)
├── IModelBuyEdit.h         ← reines Interface (pure virtual)
├── ModelBuyEdit.h/.cpp     ← Zustand + Validierung
├── PresenterBuyEdit.h/.cpp ← Logik, verbindet View + Model
└── ViewBuyEdit.h/.cpp      ← QWidget, implementiert IViewBuyEdit
@endcode

### Kommunikation

@code{.unparsed}
View  ──(Signal)──▶  Presenter  ──(Methode)──▶  Model
View  ◀─(Methode)──  Presenter  ◀─(Methode)──  Model
@endcode

Der Presenter kennt die View **nur über das Interface** — dadurch ist die View vollständig
austauschbar und isoliert testbar.

### Implementierte Forms

| Form | Verzeichnis | Status |
| ------ | ------ | ------ |
| MainWindow | `forms/MainForm/` | ✅ implementiert |
| ShareAddForm | `forms/ShareAddForm/` | ✅ implementiert |
| ShareEditForm | `forms/ShareEditForm/` | ✅ implementiert |
| BuysForm | `forms/BuysForm/` | ✅ implementiert |
| LoggerSettingsForm | `forms/LoggerSettingsForm/` | ✅ implementiert |
| SoundSettingsForm | `forms/SoundSettingsForm/` | ✅ implementiert |
| ApiSettingsForm | `forms/ApiSettingsForm/` | ✅ implementiert |
| AboutForm | `forms/AboutForm/` | ✅ implementiert |
| SalesForm | `forms/SalesForm/` | ✅ implementiert |
| DividendForm | `forms/DividendForm/` | ✅ implementiert |
| BrokeragesForm | `forms/BrokeragesForm/` | ✅ implementiert |
| ShareSplitsForm | `forms/ShareSplitsForm/` | ✅ implementiert (08.08.2026) — siehe "ShareSplitsForm-Details" |
| OwnMessageBox | `forms/OwnMessageBoxForm/` | ✅ implementiert |
| BackupProgressForm | `forms/BackupProgressForm/` | ✅ implementiert |
| BackupSettingsForm | `forms/BackupSettingsForm/` | ✅ implementiert (08.07.2026) |
| ShareDetailsForm | `forms/ShareDetailsForm/` | 🟨 MVP-Struktur steht, Depotwert-/Marktwert-Box und Aktien-Chart-Tab implementiert (12.07.2026) — siehe Detailabschnitt |
| ChartForm | `forms/ChartForm/` | ✅ implementiert (12.07.2026), eingebettet als Tab 1 von ShareDetailsForm — siehe "ChartForm-Details"; zusätzlich ChartPopup (31.07.2026), rahmenloses Rechtsklick-Popup — siehe "ChartPopup — Rechtsklick-Popup-Chart" |

@note **ShareDetailsForm — Umfang dieser Iteration (09.07.2026):** Nach
Abgleich mit der C#-Referenzimplementierung (`FrmShareDetails` +
`TabControl.cs`/`DividendDetails.cs`/`ProfitLossDetails.cs`/
`BrokerageDetails.cs`) stellte sich heraus, dass ein früherer MVP-Umbau auf
Basis von `ShareDetailsForm.h/.cpp` (Stammdaten/Käufe/Verkäufe/Dividenden/
Brokerages-Tabs) strukturell nicht der Referenz entsprach — diese Tabs
existieren im C# gar nicht. Details siehe Abschnitt "ShareDetailsForm-Details"
unten.

---

### BuysForm-Details

Vollstaendig nach MVP-Pattern implementiert, geoeffnet via Pencil-Button Kaeufe in ViewShareEdit.

`IViewBuyEdit` — Interface mit Lese-Accessoren für alle Eingabefelder:
`loadBuy()`, `clearForm()`, `setVolumeSold()`, `setKurswert()`, `setGesGebuehren()`,
`setEndbetrag()`, `setFieldOk()` / `setFieldError()`, Parse-Statuszeile,
`populateOverview()`, `showOverviewTab()`, `openPdfPreview()`, `clearPdfPreview()`,
`setButtonStates(canRemove, isLastBuy, isEdit)`, `showError()`, `acceptAndClose()`,
`markMissingFieldsAsFailed()`, `hasMissingRequiredFields()`.

`IModelBuyEdit` — Interface: `loadBuys()`, `loadBrokerage()`, `addBuy()`,
`updateBuy()`, `removeBuy()`, `orderNumberExists()`, `documentExists()`, `lastError()`.

`ModelBuyEdit` — Delegiert an `BuyRepository` und `BrokerageRepository`.
`addBuy` und `updateBuy` in SQLite-Transaktion.
`documentExists()` prüft aktienübergreifend per direkter SQL-Abfrage.

@note **Bugfix: fehlender Brokerage-Vorwärts-Link (20.07.2026).** Nachprüfung
des am 15.07.2026 in `ModelSaleEdit` gefundenen Bugs (siehe "SalesForm-
Details" oben, "Erledigt / Archiv", "Brokerage-Vorwärts-Link:
ModelBuyEdit/ModelBrokerageEdit ungeprüft") ergab: `ModelBuyEdit::addBuy()`
war nicht betroffen — die `brokerageGuid` wird dort bereits vor dem Insert
erzeugt und direkt ins `BuyObject` eingebaut, der Vorwärts-Link
(`buys.brokerage_guid`) steht also von Anfang an korrekt.

`ModelBuyEdit::updateBuy()` hatte jedoch denselben Bug wie
`ModelSaleEdit::updateSale()`: im Zweig "kein Brokerage vorhanden — neu
anlegen" bekam die neue Brokerage-Zeile korrekt den Rückwärts-Link
(`brokerage.buy_guid = buy.guid()`), aber `buys.brokerage_guid` wurde nie
auf die neue `brokerageGuid` aktualisiert — es blieb beim Wert, den
`m_buyRepo.update(buy)` bereits zu Beginn der Methode geschrieben hatte.
Betroffen ist `BuyRepository::totalBuyValueBrokerageReduction()`
(`LEFT JOIN brokerage br ON br.guid = b.brokerage_guid`), die für
Depotwert-Berechnungen genutzt wird: ohne den Vorwärts-Link lieferte der
JOIN für Provision/Courtage/Handelsplatzgebühr/Rabatt dieses Kaufs
weiterhin `NULL`/0, obwohl der Brokerage-Datensatz selbst korrekt in der DB
stand. Der bereits vorhandene Test
`test_modelBuyEdit_updateBuy_createsBrokerageIfMissing` deckte das nicht
auf, da er nur den Rückwärts-Link prüfte (`loadBrokerage()` →
`BrokerageRepository::findByBuyGuid()`), nicht den Vorwärts-Link.

Fix: neue `BuyRepository::updateBrokerageGuid(guid, brokerageGuid)`-Methode
(analog zu `SaleRepository::updateBrokerageGuid()`), aufgerufen von
`updateBuy()` in **beiden** Zweigen — auch im "Brokerage existiert
bereits"-Zweig, zur Absicherung gegen einen vom Aufrufer übergebenen
veralteten/leeren `buy.brokerageGuid()`-Wert (derselbe defensive Ansatz wie
bei `ModelSaleEdit::updateSale()`).

Seit v1.42.3 (30.12.2026) liest keine Rechnung mehr `buys.brokerage_guid`,
`totalBuyValueBrokerageReduction()` ist entfallen; der Verweis wird weiter
gesetzt. Siehe "Zuordnung der Kosteneinträge" bei den Rechenregeln.

`ModelBrokerageEdit` war von vornherein nicht betroffen — es verwaltet
ausschließlich standalone Brokerage-Einträge ohne `buy_guid`/`sale_guid` und
hat mit `buys.brokerage_guid`/`sales.brokerage_guid` nichts zu tun.

`PresenterBuyEdit` — Vollständige Kauf-Logik inkl. Letzter-Kauf-Erkennung,
Live-Validierung, Parse-Pipeline und Dokument-Duplikat-Check.

`ViewBuyEdit` — Linkes Formular (Kaufdaten + Dokument + Button-Bar +
Kauf-Übersicht) + rechte PDF-Vorschau. Feste Größe 1300 × 790 px.

#### Edit-Modi:

| Modus | Bedingung | Verhalten |
| ------ | ------ | ------ |
| Neu-Modus | Kein Kauf ausgewählt | Alle Felder editierbar, Button "Hinzufügen", Re-Parse erlaubt |
| Letzter Kauf | `isLastBuy = true` | Alle Felder editierbar, "Speichern", Re-Parse, Entfernen wenn `volumeSold == 0` |
| Älterer Kauf | `isLastBuy = false` | Nur Dokumentpfad editierbar, Button "Speichern", kein Re-Parse |

Letzter-Kauf-Erkennung:
Lexikographischer Vergleich der ISO-8601-`dateTime`-Strings in `isLatestBuy()` — korrekt da ISO 8601
lexikographisch sortierbar ist.

Entfernen-Bedingung:
`canRemove = isLastBuy && volumeSold == 0` — nur der jüngste Kauf ohne bereits verkaufte Anteile
darf gelöscht werden. Schutz auch in `onRemove()` als Guard implementiert.

#### Methode setButtonStates(canRemove, isLastBuy, isEdit)

- `canRemove`: Entfernen-Button aktiv/inaktiv
- `isLastBuy`: bestimmt `readOnlyMode = !isLastBuy && isEdit` → alle Eingabefelder außer
  Dokumentpfad werden per `setEnabled(false)` deaktiviert
- `isEdit`: Button-Label "Speichern" wenn ein Kauf geladen ist, sonst "Hinzufügen"

`IModelBuyEdit::documentExists(path, excludeGuid)`:
Aktienübergreifende SQL-Abfrage ob ein Dokumentpfad bereits bei einem anderen Kauf verwendet wird.
Verhindert versehentliches doppeltes Zuordnen desselben PDFs.

#### Live-Validierung (Presenter-Slots, alle via editingFinished / activated):

| Slot | Signal-Quelle | Prüft |
| ------ | ------ | ------ |
| `onDateEdited()` | `QDateEdit::editingFinished` | Datum nach Sentinel 2000-01-01 |
| `onDepotNumberEdited()` | `QComboBox::activated` | `currentData()` nicht leer |
| `onOrderNumberEdited()` | `QLineEdit::editingFinished` | Nicht leer + kein Duplikat in DB |
| `onVolumeOrPriceEdited()` | `QLineEdit::editingFinished` | > 0 |
| `onFeeEdited(key, value)` | `QLineEdit::editingFinished` | ≥ 0 (negative ungültig) |
| `onDocumentPathEdited()` | explizit aus `onBrowseDocument()` | Kein Duplikat aktienübergreifend |

`activated()` statt `currentIndexChanged()` für ComboBox — feuert nur bei echtem Benutzer-Klick,
nicht bei programmatischem `setCurrentIndex()`.
`editingFinished` statt `dateChanged` für QDateEdit — feuert nicht bei `setDate()`.

`setFieldOk(field, value)`-Konvention:
Setzt nur das Status-Icon (grüner Haken). Widget-Text wird **nur überschrieben wenn `value` nicht
leer ist** — Live-Validierungsaufrufe übergeben immer einen leeren Value und dürfen bestehende
Formularwerte nicht löschen.

#### Tab-Navigations-Logik (populateOverview, showOverviewTab, currentChanged)

- `m_suppressTabSignal` unterdrückt den `currentChanged`-Lambda während `populateOverview`
  (removeTab + addTab feuern sonst `onReset`)
- `populateOverview` setzt `currentIndex(0)` noch innerhalb des supprimierten Bereichs
- `showOverviewTab()` springt zu Tab 0 (supprimiert) und ruft `clearForm()` auf
- Jahres-Tab-Wechsel: `currentChanged`-Lambda → `tbl->selectRow(0)` → `onRowSelected(guid)`
- Übersicht-Tab-Wechsel: `currentChanged`-Lambda → `onReset()`
- Data-Table wird per `container->property("dataTable")` zuverlässig abgerufen (zwei QTableWidgets
  pro Container: data + footer)

#### Laden eines bestehenden Kaufs (onRowSelected)

`loadBuy(b, brokerage)` befüllt alle Felder (depotNumber-Signale blockiert),
`openPdfPreview(b.document())` zeigt die PDF-Vorschau ohne Re-Parse,
`setButtonStates(canRemove, isLastBuy, true)` setzt den Modus,
`refreshDerivedValues()` berechnet Kurswert/Gebühren/Endbetrag neu,
danach werden Validierungsslots direkt aufgerufen.

Nach Speichern (neu oder edit) und nach Entfernen wird `m_currentBuyGuid.clear()` +
`showOverviewTab()` aufgerufen — Formular zurückgesetzt, Button wieder "Hinzufügen".

#### Dialog-Layout

Der Dialog gliedert sich in zwei Hälften: links das Formular (Kaufdaten, Dokument,
Button-Bar), rechts die PDF-Vorschau. Das Formular enthält die Felder Datum, Uhrzeit,
Depotnummer (ComboBox), Ordernummer, Gekaufte Anteile, Ber. verk. Anteile (readonly),
Kurs, Kurswert (readonly), Provision, Courtage, Handelsplatz, Ges. Gebühren (readonly),
Rabatt, Endbetrag (readonly, grün), Dokumentpfad mit Browse-Button sowie die
Parse-Statuszeile. Darunter folgen die vier Buttons Hinzufügen/Speichern, Entfernen,
Reset und Schließen.

#### Kauf-Übersicht — Frozen-Footer-Layout

Jeder Tab enthält einen Container (`QVBoxLayout`) mit zwei `QTableWidget`s:
scrollbares `dataTable`, einem `QFrame::HLine`-Separator und einem `footerTable`
(1 Zeile, fixedHeight, kein Scrollbar) — die Gesamt-Zeile bleibt damit immer sichtbar.

Spaltenbreiten: Übersicht-Tab: Jahr, Anteile, Einzahlung (100px, stretch, stretch).
Jahres-Tab: Datum, Anteile, Kurswert, Gebühren, Einzahlung, Dok. (100px, je stretch).

Die Spaltenbreiten von `footerTable` werden ueber `QHeaderView::sectionResized` mit
`dataTable` synchronisiert. Alle Werte sind zentriert (`Qt::AlignCenter`). Icons in
der Dokument-Spalte werden per `setCellWidget` mit `QLabel` dargestellt.

#### Dokument-Icon-Auswahl (Jahres-Tab, Spalte "Dokument")

| Dateiendung | Icon |
| ------ | ------ |
| `.pdf` | `DocPdfImage16` |
| `.doc` / `.docx` | `DocWordImage16` |
| `.xls` / `.xlsx` | `DocExcelImage16` |
| unbekannt | `SearchFailed2` (Warnsymbol) |
| kein Dokument | Text "-" |

#### Tab-Klick-Logik (Kauf-Uebersicht):

| Signal | Slot | Verhalten |
| ------ | ------ | ------ |
| `cellClicked` Übersicht | `onUebersichtRowActivated` | Jahr aus `Qt::UserRole` Sp.0 → Jahres-Tab |
| `cellClicked` Jahres-Tab | `onOverviewRowActivated` | GUID aus `Qt::UserRole` Sp.0 → `onRowSelected()` |
| `currentChanged` | Lambda | Selektion leeren; Jahres-Tab: Zeile 0 + `onRowSelected()`; Übersicht: `onReset()` |

Tab-Reihenfolge: Übersicht-Tab zuerst (Index 0), dann Jahres-Tabs **absteigend nach Jahr** (neuestes Jahr = Tab 1).

Alle Tabs verwenden `SelectRows + SingleSelection` — keine Einzelzellen-Selektion moeglich.
Die Gesamt-Zeile (`footerTable`) ist von der Selektion ausgeschlossen, da sie ein eigenes
`QTableWidget` ohne Selektion ist.

Layout-Besonderheit Statuszeile:
Die Statuszeile (Progress + Icon + Label) hat immer `setFixedHeight(22)` auf dem
`statusRow`-Widget — der Platz ist dauerhaft reserviert. Vor dem Parsen sind die
Widgets nicht via `setVisible` versteckt, sondern der `QProgressBar` hat
`stylesheet: "background: transparent; border: none"` und Icon/Label haben keinen Inhalt.
Beim ersten `setParseProgress()`-Aufruf wird der StyleSheet zurückgesetzt → kein
Layout-Shift.

Parse-Pipeline (identisch zu PresenterShareAdd):

@code{.unparsed}
PDF-Datei
    │
    ▼  QProcess("pdftotext -enc UTF-8 -layout file.pdf -")
Klartext (stdout)
    │
    ▼  BankIdentifier-Regex  → Bank erkannt (z.B. ING diba, DKB)
    │  BuyIdentifier-Regex   → Dokumenttyp erkannt
    │
    ▼  ParserLib::Parser::startParsing()
    │  ParsingValues(text, encoding, docEntry->regexList)
    │
    ▼  onParserUpdated() → populateFromResult()
    │  └── setFieldOk("date"|"depotNumber"|"orderNumber"|"volume"|"price"|
    │                  "provision"|"brokerFee"|"traderFee"|"reduction", value)
    │
    ▼  QTimer::singleShot(0) → setUiBusy(false) + Statuszeile
@endcode

#### XML-Feld-Mapping (xmlNameToViewField):

| XML-Feldname | View-Widget-Key | Pflichtfeld |
| ------ | ------ | ------ |
| `Date` | `date` | ✅ |
| `Time` | `time` | — |
| `DepotNumber` | `depotNumber` | ✅ |
| `OrderNumber` | `orderNumber` | ✅ |
| `Volume` | `volume` | ✅ |
| `Price` | `price` | ✅ |
| `Provision` | `provision` | — |
| `BrokerFee` | `brokerFee` | — |
| `TraderPlaceFee` | `traderFee` | — |
| `Reduction` | `reduction` | — |

#### Depotnummer-ComboBox

- `setEditable(false)` — nur bekannte Werte aus `Documents.xml`
- Befüllung beim Konstruktor aus `DocumentsConfig::entries()`:
  Anzeige `"BankName (Identifier)"`, `itemData` = roher Identifier-String
- Beim Parsing: `setFieldOk("depotNumber", value)` sucht per `itemData`-Match
- Validierung: `currentData().toString().isEmpty()` → Pflichtfeld nicht erfüllt

#### Reset-Verhalten (clearForm)

- Alle Eingabefelder auf Standardwerte (0 / leer / heute)
- Alle `m_statusLabels`: `setPixmap(QPixmap())` + `setToolTip("")`
- `m_fieldStates.clear()` → alle Felder auf `Untouched`
- Statuszeile: `progress = 0`, StyleSheet transparent, Icon geleert, Label geleert

#### Integration in ViewShareEdit

- `ViewShareEdit` nimmt `DocumentsConfig*` als Konstruktorparameter und leitet ihn
  an `ViewBuyEdit` weiter
- `onEditBuys()` in `ViewShareEdit` öffnet `ViewBuyEdit` und verbindet
  `PresenterBuyEdit::dataChanged()` mit `ViewShareEdit::refreshSummary()`
- `MainWindow` übergibt `&m_documentsConfig` beim Öffnen von `ViewShareEdit`

---

### SalesForm-Details

Vollständig nach MVP-Pattern implementiert, geöffnet via Pencil-Button Verkäufe in ViewShareEdit.

`IViewSaleEdit` — Interface mit Lese-Accessoren für alle Eingabefelder:
`loadSale()`, `clearForm()`, `populateAvailableBuys()`, `setAllBuys()`,
`setSaleValue()`, `setKaufwert()`, `setGewinnVerlust()`, `setGesGebuehren()`,
`setTaxSum()`, `setAuszahlung()`, `setFieldOk()` / `setFieldError()`, Parse-Statuszeile,
`populateOverview()`, `showOverviewTab()`, `openPdfPreview()`, `clearPdfPreview()`,
`setButtonStates(canRemove, isLastSale, isEdit)`, `showError()`, `acceptAndClose()`,
`markMissingFieldsAsFailed()`, `hasMissingRequiredFields()`.

`setAllBuys(buys)` befüllt `m_allBuys` (alle Käufe inkl. vollständig verkaufter) —
wird vom Presenter im Konstruktor via `loadAllBuys()` gesetzt und im Details-Dialog
für den Dokumentpfad-Lookup im Edit-Modus verwendet.
`populateAvailableBuys(buys)` befüllt `m_availableBuys` (nur Käufe mit verbleibendem
Volumen) — wird für die FIFO-Vorschau im Neu-Modus und die Depot-Filterung verwendet.

`showBuyDetails(summary)` (11.08.2026) nimmt den fertig aufbereiteten Inhalt des
Details-Dialogs entgegen — siehe "Anteilige Kauf-Nebenkosten der FIFO-Zuteilung"
weiter unten. Seither wertet `ViewSaleEdit` weder `m_availableBuys` noch
`m_allBuys` oder `m_splits` selbst aus; die Listen werden aber weiterhin ueber
die Setter befuellt (Interface-Vertrag, Depot-Filterung).

`IModelSaleEdit` — Interface: `loadSales()`, `loadShare()`, `loadAvailableBuys()`,
`loadAllBuys()`, `loadAvailableBuysForDepot()`, `loadBrokerage()`,
`loadBrokerageForBuy()`, `addSale()`, `updateSale()`, `removeSale()`,
`orderNumberExists()`, `documentExists()`, `lastError()`.

`loadAllBuys(shareGuid)` gibt alle Käufe einer Aktie zurück (unabhängig vom
verbleibenden Volumen) — für den Dokumentpfad-Lookup im Details-Dialog.
`loadBrokerageForBuy(buyGuid)` gibt das mit einem Kauf verknüpfte `BrokerageObject`
zurück — delegiert an `BrokerageRepository::findByBuyGuid()`.

`ModelSaleEdit` — Delegiert an `SaleRepository`, `BuyRepository` und
`BrokerageRepository`. `addSale` / `updateSale` / `removeSale` in SQLite-Transaktion.
`addSale` aktualisiert `volumeSold` auf den beteiligten Käufen (FIFO).
`removeSale` macht `volumeSold`-Änderungen rückgängig.
`documentExists()` prüft aktienübergreifend per direkter SQL-Abfrage.

@note **Bugfix: fehlender Brokerage-Vorwärts-Link (15.07.2026).** `SaleRepository`
kennt zwei FK-Richtungen zwischen `sales` und `brokerage`: den Vorwärts-Link
`sales.brokerage_guid → brokerage.guid`, den `findByShare()`/`findByGuid()`/
`findByShareAndYear()` für ihren Brokerage-JOIN nutzen (`kSelectWithBrokerage`),
und den Rückwärts-Link `brokerage.sale_guid → sales.guid`, den
`BrokerageRepository::findBySaleGuid()` (und damit `ModelSaleEdit::
loadBrokerage()`) nutzt. `ModelSaleEdit::addSale()` legte den neuen
Brokerage-Eintrag bisher nur mit dem Rückwärts-Link an, ohne
`sales.brokerage_guid` zu setzen — beim erneuten Laden über `loadSales()`
kam die Provision/Brokerage eines frisch gespeicherten Verkaufs dadurch immer
als 0 zurück, obwohl der Brokerage-Datensatz selbst korrekt in der DB stand
(nur eben nicht über den vom SELECT-JOIN genutzten Weg auffindbar). Derselbe
Bug steckte im "Brokerage neu anlegen"-Zweig von `updateSale()`. Gefunden
über einen View-Ebene-Test für den brokeragefreien Gewinne/Verluste-Tab im
Marktwert-Modus (siehe "OverviewTabWidget-Details"), der echte DB-Daten statt
Fakes verwendet — mit Fakes/direkten `BrokerageRepository`-Zugriffen (wie im
zuvor einzigen Test für diesen Pfad) war der Bug unsichtbar. Fix: neue
`SaleRepository::updateBrokerageGuid(guid, brokerageGuid)`-Methode, von
`addSale()` sowie **beiden** Zweigen von `updateSale()` (auch dem
`existing.isValid()`-Zweig, zur Absicherung gegen einen vom Aufrufer
übergebenen veralteten/leeren `sale.brokerageGuid()`-Wert) aufgerufen.

@note Seit v1.42.3 (30.12.2026) lädt `SaleRepository` die Kosten über
`brokerage.sale_guid` statt über `sales.brokerage_guid`, siehe "Zuordnung der
Kosteneinträge" bei den Rechenregeln. `sales.brokerage_guid` wird weiter
gesetzt, aber nicht mehr ausgewertet.

@note **Bugfix: Fremdschlüssel-Verletzung in `tst_salerepository::init()`
(16.07.2026).** Der obige Regressionstest `test_updateBrokerageGuid` legt
einen `brokerage`-Datensatz an, der über den Rückwärts-Link
(`brokerage.sale_guid → sales.guid`) auf die `sales`-Zeile dieses Tests
zurückverweist. `init()` räumte bisher `sale_buy_details`, `sales` und `buys`
vor jedem Test auf, aber **nicht** `brokerage` — dadurch schlug `DELETE FROM
sales` in jedem nachfolgenden `init()`-Aufruf mit `FOREIGN KEY constraint
failed` fehl, und die betroffene Sale-Zeile (Volumen 5,0) blieb dauerhaft
stehen. `test_totalVolume` summierte dadurch über eine fremde, liegen
gebliebene Zeile mit und lieferte 13,0 statt der erwarteten 8,0. Fix: `init()`
löscht jetzt zusätzlich `brokerage` — vor `sales`, wegen der genannten
FK-Abhängigkeit.

`PresenterSaleEdit` — Vollständige Verkauf-Logik inkl. Letzter-Verkauf-Erkennung,
Live-Validierung, Parse-Pipeline und Dokument-Duplikat-Check.
Depot-gefiltertes FIFO für Kaufzuteilung.

G/V-Berechnung in `refreshDerivedValues()`:

- Edit-Modus: `s.profitLossBrokerageReduction()` direkt aus dem gecachten `SaleObject` —
  beinhaltet alle Gebühren (Kauf-Brokerage, Verkaufs-Gebühren, Steuern).
- Neu-Modus (Vorschau): `saleValue - gesGebuehren + reduction - kaufwert - taxSum` —
  Kauf-Brokerage in der Vorschau nicht verfügbar (kein DB-Join pro FIFO-Kauf).
- `setKaufwert()` zeigt immer `s.buyValue()` (reine Kaufsumme ohne Brokerage) —
  das Anzeigefeld ist unabhängig von der G/V-Berechnung.

`ViewSaleEdit` — Linkes Formular (Verkaufsdaten + Dokument + Button-Bar +
Verkaufs-Übersicht) + rechte PDF-Vorschau. Feste Größe 1300 × 820 px.

#### Pflichtfelder:

| Feld | Widget | Prüfung |
| ------ | ------ | ------ |
| Datum / Uhrzeit | `QDateEdit` + `QTimeEdit` | Datum nach Sentinel 2000-01-01 |
| Depotnummer | `QComboBox` (aus Documents.xml) | `currentData()` nicht leer; steuert FIFO-Filter |
| Ordernummer | `QLineEdit` | Nicht leer + kein Duplikat in DB |
| Verkaufte Anteile | `QLineEdit` (QDoubleValidator) | > 0 |
| Verkaufs-Preis je Aktie | `QLineEdit` (QDoubleValidator) | > 0 |

#### Optionale Felder (alle ≥ 0):

| Feld | Widget | Bemerkung |
| ------ | ------ | ------ |
| Verkaufter Kaufwert | `QLineEdit` read-only | vol × salePrice |
| Gekaufter Kaufwert | `QLineEdit` read-only + Details-Button | FIFO-Buchwert; Details-Dialog zeigt Kaufzuteilung |
| Gewinn / Verlust | `QLineEdit` read-only, farbig | Grün positiv, rot negativ |
| Quellsteuer | `QLineEdit` | ≥ 0 |
| Kapitalertragssteuer | `QLineEdit` | ≥ 0 |
| Solidaritätszuschlag | `QLineEdit` | ≥ 0 |
| Provision | `QLineEdit` | ≥ 0 |
| Courtage | `QLineEdit` | ≥ 0 |
| Handelsplatzgebühr | `QLineEdit` | ≥ 0 |
| Rabatt | `QLineEdit` | ≥ 0 |
| Ges. Gebühren | `QLineEdit` read-only | Provision + Courtage + Handelsplatz |
| Auszahlung | `QLineEdit` read-only, farbig | Grün positiv, rot negativ |
| Dokument | `QLineEdit` read-only + Browse-Button | Duplikat-Check aktienübergreifend |

#### FIFO-Logik (Kaufzuteilung)

- `loadAvailableBuysForDepot(shareGuid, depotNumber)` filtert auf das gewählte Depot und liefert
  verfügbare Käufe ältester → jüngster Kauf (ISO-8601-lexikographische Sortierung via
  `BuyRepository::findByShare` ORDER BY datetime ASC).
- Depotauswahl-Wechsel → `onDepotNumberEdited()` → `populateAvailableBuys()` neu laden.
- Beim Laden eines bestehenden Verkaufs: Depot des Verkaufs → `loadAvailableBuysForDepot` mit
  diesem Depot — bzw. `loadAvailableBuysForDepotExcludingSale` mit diesem Depot UND der GUID
  des geladenen Verkaufs (siehe unten).
- Neuer Verkauf ODER Bearbeitung des jüngsten Verkaufs: FIFO-Zuteilung über `SaleFifoAllocator`
  (Phase 2c der Aktiensplit-Behandlung, 07.08.2026) — wird bei jedem Speichern frisch berechnet,
  auch beim Bearbeiten (Bugfix 07.08.2026: vorher übernahm der Edit-Zweig unverändert die
  gespeicherten `SaleBuyDetails`, selbst bei geänderter Verkaufsmenge). Die Ausgangsliste kommt
  beim Bearbeiten über `loadAvailableBuysForDepotExcludingSale()`, die die eigenen, bereits
  gebuchten Anteile des Verkaufs zunächst virtuell zurückbucht (siehe "SaleFifoAllocator und die
  FIFO-Verkaufszuteilung" oben).
- Details-Button (neben "Gekaufter Kaufwert"): immer aktiv (Neu-Modus, Edit-Modus, älterer Verkauf).
  Öffnet `onShowDetails()` — einen modalen Read-only-Dialog mit zwei GroupBoxen.

GroupBox "Verwendete Käufe" — Frozen-Footer-Tabelle mit 13 Spalten:
Datum | Anteile | `×` | Kaufkurs | `=` | Kaufsumme | `+` | Kosten | `−` | Rabatt | `=` | Gesamt | Dok.
Operator-Spalten 24 px breit, grau. Datum 100 px fix (identisch zur Verkaufsübersicht).
Dok.-Spalte 36 px fix. Alle Wertspalten gestreckt. Footer-Zeile (fett) mit Summen für
Anteile, Kaufsumme (= totBuyVal), Kosten, Rabatt und Gesamt (= totBuyVal + totFees)
(Dok.-Zelle im Footer leer). Spaltenbreiten per `sectionResized` synchronisiert
(initiale Übertragung per `QTimer::singleShot(0)` nach erstem Layout-Durchlauf).

Spaltenwerte pro Zeile (seit Phase 2c, 07.08.2026, durchgängig auf heutiger/
split-bereinigter Skala — dieser Dialog ist eine berechnete Übersicht über
ggf. mehrere Lots, keine Beleg-Abschrift; nur so bleiben Summen über mehrere
Lots hinweg sinnvoll, auch wenn ein Split zwischen zwei Lots liegt):

| Spalte | Wert |
| ------ | ------ |
| Anteile | `ShareSplitAdjuster::adjustedVolume(...)` des zugeteilten Anteils |
| Kaufkurs | `ShareSplitAdjuster::adjustedTransactionPrice(...)` des Kaufkurses |
| Kaufsumme | Anteile × Kaufkurs (beide bereits heutige Skala) |
| Kosten | anteilige Brokerage des Kaufs (`brokeragePart`) — Geldbetrag, unskaliert |
| Gesamt | Kaufsumme + Kosten − Rabatt |

Anzeigegenauigkeit (05.09.2026): Anteile und Kaufkurs stehen mit vier
Nachkommastellen, alle Geldspalten mit zwei. Der Kurs laeuft dafuer ueber
`ValueFormatter::formatPrice()` — siehe "Erledigt / Archiv",
"Kurs-Anzeige durchgaengig mit vier Nachkommastellen".

Kopfzeile des Dialogs (05.09.2026), gesteuert ueber
`SaleBuyDetailSummary::origin`:

| Zustand | Beschriftung |
| ------ | ------ |
| `PreviewNewSale` | Vorschau der FIFO-Zuteilung (wird beim Speichern festgelegt) |
| `RecalculatedLatestSale` | Neuberechnung der FIFO-Zuteilung aus den aktuellen Eingaben (wird beim Speichern uebernommen) |
| `StoredAllocation` | Tatsaechliche FIFO-Zuteilung des gespeicherten Verkaufs |

Der kursive Fuss-Hinweis nennt den FIFO-Weg in beiden Live-Faellen, die
Farbgebung unterscheidet nur `StoredAllocation` von den beiden anderen.

Dok.-Spalte: zeigt das Icon des Kauf-Dokuments (PDF/Word/Excel, identische
Icon-Logik wie Jahres-Tab der Verkaufsübersicht). Kein Dokument → `"-"`.
Tooltip zeigt Dateipfad + "Doppelklick: Dokument anzeigen".
Doppelklick → modaler Vorschau-Dialog (Kind des Details-Dialogs, Titel = Dateiname,
700 × 900 px) mit `QPdfView` (wenn `SPM_HAVE_QTPDF`) oder `pdftoppm`-Fallback —
identische Rendering-Logik wie die rechte PDF-Vorschau im Hauptformular.

Dokument-Pfad-Lookup:

| Modus | Quelle |
| ------ | ------ |
| Älterer, nicht editierbarer Verkauf | `SaleBuyDetail::buyGuid()` → Suche in `m_allBuys` → `BuyObject::document()` |
| Neuer Verkauf / Bearbeitung des jüngsten Verkaufs | `FifoAllocationRow::buyGuid` → Suche in `m_availableBuys` → `BuyObject::document()` |

Im ersten Fall wird `m_allBuys` verwendet (nicht `m_availableBuys`), da ein
Kauf vollständig verbraucht sein kann (`volumeSold == volume`) und damit
nicht mehr in `m_availableBuys` erscheint.

GroupBox "Übersicht Gewinn/Verlust-Rechnung" — einzeilige Kästchen-Anzeige
mit je einem normalen Label (Bezeichner) und einem fetten Label (Zahlenwert):

Ges. Anteile · Ges. Verkauf − Ges. Kauf (inkl. Kosten) − Verkaufsgebühren / Steuern = Gewinn / Verlust

Berechnung:

| Kästchen | Wert |
| ------ | ------ |
| Ges. Kauf (inkl. Kosten) | `totBuyVal + totFees` |
| Verkaufsgebühren / Steuern | `saleBrokerage + saleTaxSum` |
| Gewinn / Verlust | `totSaleVal - totBuyValWithFees - saleFees` |

Das G/V-Kästchen erhält einen farbigen Hintergrund (grün = Gewinn, rot = Verlust);
Bezeichner-Label und Wert-Label sind beide in der entsprechenden Farbe eingefärbt.

Zwei Modi des Dialogs (seit Phase 2c, 07.08.2026, um den jüngsten Verkauf
erweitert — vorher war "Edit" gleichbedeutend mit "ein Verkauf ist geladen",
jetzt zusätzlich davon abhängig, ob dieser Verkauf noch editierbar ist):

| Modus | Bedingung | Datenquelle |
| ------ | ------ | ------ |
| Gespeichert | `m_loadedSale.isValid() && !m_isLastSale` (älterer, gesperrter Verkauf) | gespeicherte `SaleBuyDetails` aus gecachtem `SaleObject` — exakte DB-Daten |
| Live-FIFO | kein Verkauf geladen ODER `m_isLastSale` (neuer Verkauf bzw. jüngster, editierbarer Verkauf) | `SaleFifoAllocator::allocate()` über `m_availableBuys` |

`m_loadedSale` (privates `SaleObject`-Member in `ViewSaleEdit`) wird in `loadSale()` gesetzt
und in `clearForm()` auf einen leeren Standardwert zurückgesetzt. `m_isLastSale` wird in
`setButtonStates()` mitgeführt (Presenter übergibt es dort ohnehin für die Feld-Sperrung).

#### Edit-Modi:

| Modus | Bedingung | Verhalten |
| ------ | ------ | ------ |
| Neu-Modus | Kein Verkauf ausgewählt | Alle Felder editierbar, Button "Hinzufügen" |
| Letzter Verkauf | `isLastSale = true` | Alle Felder editierbar, "Speichern", Entfernen aktiv |
| Älterer Verkauf | `isLastSale = false` | Nur Dokumentpfad editierbar, Button "Speichern", kein Entfernen |

Letzter-Verkauf-Erkennung:
Lexikographischer Vergleich der ISO-8601-`dateTime`-Strings in `isLatestSale()` — identisch zu
`isLatestBuy()` in `PresenterBuyEdit`.

`canRemove`-Bedingung:
`canRemove = isLastSale` — kein zusätzlicher `volumeSold`-Guard nötig (Verkäufe haben keine
verkauften Anteile die noch schützen müssten).

Verkaufs-Übersicht — Frozen-Footer-Layout:

Identisches Muster wie BuysForm. Übersicht-Tab (Index 0) dann Jahres-Tabs absteigend nach Jahr.

| Tab | Spalten |
| ------ | ------ |
| Übersicht | Jahr \| Anteile \| Auszahlung \| Gewinn/Verlust |
| Jahres-Tab | Datum \| Anteile \| Auszahlung \| Gewinn/Verlust \| Dokument |

Layout des Dialogs:

@code{.unparsed}

┌── Verkaufsdaten ──────────────────────┬── Dokumenten-Vorschau ──────────────┐
│  Datum:          [date]  [time]       │  QPdfView (MultiPage + Zoom)        │
│  Depotnummer:    [combo, aus Docs.xml]│  oder pdftoppm-Fallback             │
│  Ordernummer:    [edit]               │                                     │
│  Verk. Anteile:  [edit]   stk.        │                                     │
│  Verk. Preis:    [edit]   €           │                                     │
│  Verk. Kaufwert: [readonly] €         │                                     │
│  Gek. Kaufwert:  [readonly] € [Details]                                     │
│  Gewinn/Verlust: [readonly, farbig] € │                                     │
│  Quellsteuer:    [edit]   €           │                                     │
│  KapErtrSteuer:  [edit]   €           │                                     │
│  Solidaritätsz.: [edit]   €           │                                     │
│  Provision:      [edit]   €           │                                     │
│  Courtage:       [edit]   €           │                                     │
│  Handelsplatz:   [edit]   €           │                                     │
│  Rabatt:         [edit]   €           │                                     │
│  Ges. Gebühren:  [readonly] €         │                                     │
│  Auszahlung:     [readonly, farbig] € │                                     │
├── Dokument ─────────────────────────  │                                     │
│  Dokument: [readonly path]  [📁]     │                                     │
│  [progress 200px] [icon] [status]     │  ← statusRow fixedHeight=22         │
├─────────────────────────────────────  │                                     │
│  [Hinzufügen] [Entfernen] [Reset] [Schließen]                              │
└──────────────────────────────────────┴─────────────────────────────────────┘
┌── Verkaufs-Übersicht ──────────────────────────────────────────────────────┐
│  [Tab: Übersicht (X.XXX,XX €)] [Tab: 2024 (X.XXX,XX €)] …                │
│  (Übersicht-Tab)  Jahr ❘ Anteile ❘ Auszahlung ❘ Gewinn/Verlust             │
│  (Jahres-Tab)     Datum ❘ Anteile ❘ Auszahlung ❘ G/V ❘ Dok.                │
│  ── Separator ─────────────────────────────────────────────────────────── │
│  Gesamt: XX,XXXX stk.   X.XXX,XX €  (fett, immer sichtbar)               │
└────────────────────────────────────────────────────────────────────────────┘
@endcode

#### Integration in ViewShareEdit (SalesForm)

- `ViewShareEdit::onEditSales()` öffnet `ViewSaleEdit` direkt (analog zu `onEditBuys()`).
- `PresenterSaleEdit::dataChanged()` → `ViewShareEdit::refreshSummary()`.

#### XML-Feld-Mapping (xmlNameToViewField):

| XML-Feldname | View-Widget-Key | Pflichtfeld |
| ------ | ------ | ------ |
| `Date` | `date` | ✅ |
| `Time` | `time` | — |
| `DepotNumber` | `depotNumber` | ✅ |
| `OrderNumber` | `orderNumber` | ✅ |
| `Volume` | `volume` | ✅ |
| `Price` | `salePrice` | ✅ |
| `TaxAtSource` | `taxAtSource` | — |
| `CapitalGainsTax` | `capitalGainsTax` | — |
| `SolidarityTax` | `solidarityTax` | — |
| `Provision` | `provision` | — |
| `BrokerFee` | `brokerFee` | — |
| `TraderPlaceFee` | `traderFee` | — |
| `Reduction` | `reduction` | — |

---

### DividendForm-Details

Vollständig nach MVP-Pattern implementiert, geöffnet via Pencil-Button Dividenden in ViewShareEdit.

`IViewDividendEdit` — Interface: `loadDividend()`, `clearForm()`, `setDividendPayout()`,
`setDividendPayoutFc()`, `setTaxSum()`, `setDividendPayoutWithTaxes()`, `setYield()`,
`setForeignCurrencyEnabled()`, `setFieldOk()` / `setFieldError()`, Parse-Statuszeile,
`populateOverview()`, `showOverviewTab()`, `openPdfPreview()`, `clearPdfPreview()`,
`setButtonStates(canRemove, isEdit)`, `showError()`, `acceptAndClose()`,
`markMissingFieldsAsFailed()`, `hasMissingRequiredFields()`.

`IModelDividendEdit` — Interface: `loadDividends()`, `loadShare()`, `addDividend()`,
`updateDividend()`, `removeDividend()`, `documentExists()`, `lastError()`.

`ModelDividendEdit` — Delegiert an `DividendRepository` und `ShareRepository`.
`loadShare()` wird für die WKN/ISIN-Prüfung beim Parsen verwendet.

`PresenterDividendEdit` — Vollständige Dividenden-Logik inkl. Live-Validierung,
Parse-Pipeline und Dokument-Duplikat-Check.

`ViewDividendEdit` — Linkes Formular (Dividendendaten + Dokument + Button-Bar +
Dividenden-Übersicht) + rechte PDF-Vorschau. Feste Größe 1200 × 760 px.

#### Besonderheit: Keine Letzter-Eintrag-Beschränkung

Im Gegensatz zu BuysForm und SalesForm gilt für DividendForm:

- Jede Dividende ist jederzeit vollständig editierbar — kein `readOnlyMode`.
- Jede Dividende darf jederzeit gelöscht werden — kein "nur letzter Eintrag"-Guard.
- `setButtonStates(canRemove, isEdit)` hat nur zwei Parameter (kein `isLastDividend`).
- `PresenterDividendEdit` enthält keine `isLatestDividend()`-Methode und kein `m_isLastDividend`-Member.
- GroupBox-Titel wechselt dynamisch: "Dividende hinzufügen" im Neu-Modus, "Dividende editieren" wenn ein bestehender Eintrag geladen ist — gesteuert über `m_dividenddatenGroup->setTitle()` in `setButtonStates()`.
- `clearForm()` setzt auch abgeleitete Felder zurück — `m_payout`, `m_payoutFc`, `m_taxSum`, `m_payoutWithTaxes`, `m_yield` werden explizit auf `0` gesetzt (kein Umweg über `refreshDerivedValues`).

Begründung: Dividendenzahlungen haben keinen direkten Zusammenhang zu Käufen und Verkäufen
und beeinflussen keine `volumeSold`-Felder oder FIFO-Berechnungen.

#### Fremdwährungs-Modus:

- Alle FC-Felder (Devisenkurs, Währungsauswahl, Auszahlung FC) sind **immer sichtbar** — das Layout verschiebt sich nie.
- `QCheckBox "Fremdwährungseingabe aktivieren"` steuert nur `setEnabled()` auf Devisenkurs und Währung.
- Deaktivierte Felder erhalten `background: palette(midlight)` als visuelles Feedback.
- `setForeignCurrencyEnabled(bool)` ist direkt mit `QCheckBox::toggled` verbunden (nicht über den Presenter) damit `setEnabled`/`setStyleSheet` sofort und synchron wirken.
- `QComboBox::activated` aktualisiert das Währungssymbol in `m_rateUnit` und `m_payoutFcUnit` bei jeder Benutzerauswahl.
- `QLineEdit::editingFinished` auf `m_exchangeRatio` → `onExchangeRatioEdited()` — validiert nur wenn FC aktiviert ist; 0 oder negativ → Fehler-Icon.
- Devisenkurs und Währungsauswahl befinden sich in einem `fcRowWidget`-Container; `setEnabled` muss **nach** `addWidget()` aufgerufen werden damit Qt die Parent-Child-Hierarchie für `enabled`-Vererbung korrekt auflöst.

#### Pflichtfelder (Validierung beim Speichern):

| Feld | Widget | Prüfung |
| ------ | ------ | ------ |
| Datum der Auszahlung | `QDateEdit` | Datum nach Sentinel 2000-01-01 |
| Dividendensatz | `QLineEdit` (QDoubleValidator) | > 0 |
| Anteile am Auszahlungstag | `QLineEdit` (QDoubleValidator) | > 0 |
| Preis der Aktie am Auszahlungstag | `QLineEdit` (QDoubleValidator) | > 0, **automatisch aus `daily_values` befüllt, sonst manuell** (siehe unten) |

#### Optionale Felder:

| Feld | Widget | Bemerkung |
| ------ | ------ | ------ |
| Uhrzeit | `QTimeEdit` | Default 00:00:00 |
| Fremdwährung aktivieren | `QCheckBox` | Aktiviert/deaktiviert Devisenkurs + Währung |
| Devisenkurs | `QLineEdit` | Immer sichtbar; editierbar nur wenn FC aktiviert |
| Währungsauswahl | `QComboBox` | Immer sichtbar; wählbar nur wenn FC aktiviert; en-US/$, en-GB/£, ja-JP/¥, de-CH/CHF, ... |
| Quellsteuer | `QLineEdit` | ≥ 0 |
| Kapitalertragssteuer | `QLineEdit` | ≥ 0 |
| Solidaritätszuschlag | `QLineEdit` | ≥ 0 |
| Dokument | `QLineEdit` read-only + Browse-Button | Duplikat-Check aktienübergreifend |

#### Auto-Fill: Preis der Aktie am Auszahlungstag (ergänzt 06.07.2026, erweitert 07.07.2026)

`priceAtPayday` wird automatisch aus den gespeicherten Tageswerten (`daily_values`)
befüllt, sofern für das jeweilige Datum ein Schlusskurs vorliegt. Die Lookup-Logik
sitzt in der privaten Hilfsmethode `PresenterDividendEdit::applyDailyValuePriceAtPayday(date)`
und wird von zwei Stellen aus aufgerufen:

```
①  QDateEdit::editingFinished                    ②  Nach erfolgreichem PDF-Parsen
       ↓                                                ↓ (Date-Feld aus Parser-Ergebnis geparst)
   onDateEdited()                                  populateFromResult()
       ↓ (Datum gültig, > Sentinel 2000-01-01)          ↓ (parsedDate gültig)
       └──────────────────┬───────────────────────────────┘
                           ↓
        applyDailyValuePriceAtPayday(date)
                           ↓
        IModelDividendEdit::findClosingPriceForDate(shareGuid, date, outPrice)
                           ↓ (ModelDividendEdit delegiert an DailyValuesRepository::findByShareAndDate())
        Treffer mit closing > 0?
            Ja  → setFieldOk("priceAtPayday", closingPrice, "Aus Tageswerten übernommen (Kurs vom TT.MM.JJJJ)")
                  + refreshDerivedValues() (Dividenden-Rendite aktualisiert sich mit)
            Nein → Feld bleibt unverändert — manuelle Eingabe weiterhin nötig/möglich
```

Wichtige Designentscheidungen:
- Überschreibt einen bereits vorhandenen Wert bei jeder Datumsänderung mit Treffer —
  auch einen zuvor manuell eingegebenen. Der Nutzer kann den Wert danach jederzeit
  wieder von Hand korrigieren (kein Sperren des Felds).
- Kein Treffer → keine Änderung.
- Pfad ② (Preis-Abgleich direkt nach dem Parsen) ist notwendig, nicht nur bequem.
  Ursprünglich war angenommen, für das Default-Datum "heute" (beim frischen Öffnen
  des Dialogs) läge ohnehin noch kein Schlusskurs vor, sodass Pfad ① allein reicht.
  In der Praxis bestätigt (07.07.2026): Wenn beim Öffnen des Datei-Auswahldialogs
  ("Dokument auswählen") das Datumsfeld kurz den Fokus verliert — noch mit dem
  Default-Datum "heute" befüllt — feuert `editingFinished` und Pfad ① schlägt ggf.
  **erfolgreich** zu, weil für den aktuellen Tag durchaus schon ein Tageswert
  vorliegen kann (z. B. durch einen zuvor gelaufenen Refresh). Das Ergebnis wäre ein
  falscher, an "heute" hängender Preis, der stehen bliebe, weil das anschließende
  Setzen des tatsächlichen Dokumentdatums per `setDate()` **kein** `editingFinished`
  auslöst. Pfad ② behebt das: Nach dem Parsen wird der Abgleich zwangsläufig
  nochmal mit dem tatsächlichen Dokumentdatum ausgeführt und überschreibt einen
  eventuellen "heute"-Fehltreffer.
- Tooltip als Unterscheidungsmerkmal: `IViewDividendEdit::setFieldOk()` erhält einen
  optionalen dritten Parameter `tooltip`, damit automatisch befüllte Werte
  ("Aus Tageswerten übernommen (Kurs vom ...)") sich vom Standard-Tooltip
  ("Eingabe gültig") bei manueller Eingabe unterscheiden lassen. Leerer String → Standard-Tooltip.
- Keine Währungsumrechnung nötig: `daily_values.closing` liegt ebenso wie `rate` immer
  in EUR vor, unabhängig vom Fremdwährungs-Modus der Dividende — kein Äpfel-mit-Birnen-Vergleich
  bei der Dividenden-Rendite.

#### Abgeleitete Werte (read-only, automatisch berechnet):

| Feld | Formel |
| ------ | ------ |
| Auszahlung (€) | `rate × volume` (oder `rate × volume / exchangeRatio` bei FC) |
| Auszahlung (FC) | `rate × volume` — beide Werte stehen in **einer Zeile** nebeneinander |
| Gezahlte Steuern | `taxAtSource + capitalGainsTax + solidarityTax` |
| Auszahlung nach Steuern | `dividendPayout − taxSum` (grün/rot eingefärbt) |
| Dividenden-Rendite | `rate / priceAtPayday × 100 %` |

#### WKN/ISIN-Prüfung beim Parsen:

Alle drei Presenter (BuyEdit, SaleEdit, DividendEdit) prüfen nach dem Parsen ob
das Dokument zur aktuell geöffneten Aktie gehört. Die Prüfung erfolgt in
`populateFromResult()`:

```
parsedWkn / parsedIsin aus Parse-Ergebnis
    ↓
loadShare(m_shareGuid) → ShareObject
    ↓
wknMatch || isinMatch?
    Nein → showError("Dokument gehört nicht zu dieser Aktie") + return
    Ja  → Felder befüllen
```

Wenn weder WKN noch ISIN im Dokument gefunden wurden (`anyParsed = false`),
wird die Prüfung übersprungen — kein False-Positive für Dokumente ohne Identifier.

#### XML-Feld-Mapping (xmlNameToViewField):

| XML-Feldname | View-Widget-Key | Pflichtfeld (Parser) |
| ------ | ------ | ------ |
| `Date` | `date` | ✅ |
| `Time` | `time` | — |
| `Volume` | `volume` | ✅ |
| `DividendRate` | `rate` | ✅ |
| `TaxAtSource` | `taxAtSource` | — |
| `CapitalGainTax` | `capitalGainsTax` | — |
| `SolidarityTax` | `solidarityTax` | — |
| `ExchangeRate` | `exchangeRatio` | — |
| `Currency` | `currency` | — |

@note **PriceAtPayday-Mapping entfernt (08.07.2026):** Das frühere
`PriceAtPayday`-Mapping wurde entfernt — kein `Document Type="Dividend"` in
`Documents.xml` definierte je ein `PriceAtPayday`-Feld, der Eintrag war
totes Gewicht. Details siehe "Totes Mapping: PriceAtPayday in
xmlNameToViewField()" unter "Erledigt / Archiv". `knownXmlNames` in
`populateFromResult()` enthält den Namen weiterhin (bewusst unangetastet,
siehe dort).

#### Dividenden-Übersicht — Frozen-Footer-Layout:

Identisches Muster wie BuysForm/SalesForm. Übersicht-Tab (Index 0), dann Jahres-Tabs
absteigend nach Jahr.

| Tab | Spalten |
| ------ | ------ |
| Übersicht | Jahr \| Dividende (netto) |
| Jahres-Tab | Datum \| Dividendensatz \| Anteile \| Dividende (netto) \| Dokument |

#### Integration in ViewShareEdit (DividendForm)

- `ViewShareEdit::onEditDividends()` öffnet `ViewDividendEdit` direkt.
- `DocumentsConfig*` wird von `ViewShareEdit` an `ViewDividendEdit` weitergereicht.
- `PresenterDividendEdit::dataChanged()` → `ViewShareEdit::refreshSummary()`.

---

### BrokeragesForm-Details

Vollständig nach MVP-Pattern implementiert, geöffnet via Pencil-Button Kosten in ViewShareEdit.

`IViewBrokerageEdit` — Interface mit Lese-Accessoren für alle Eingabefelder:
`loadBrokerage()`, `clearForm()`, `setGesamtGebuehren()`, `setBrokerageReduction()`,
`setDocumentPreview()`, `openPdfPreview()`, `clearPdfPreview()`,
`populateOverview()`, `showOverviewTab()`,
`setButtonStates(canRemove, isEdit, readOnly)`, `showError()`, `acceptAndClose()`,
`markMissingFieldsAsFailed()`, `hasMissingRequiredFields()`.

`IModelBrokerageEdit` — Interface: `loadBrokerages()`, `addBrokerage()`,
`updateBrokerage()`, `updateDocument()`, `removeBrokerage()`, `documentExists()`, `lastError()`.

`ModelBrokerageEdit` — Delegiert an `BrokerageRepository`.
`documentExists()` prüft aktienübergreifend per direkter SQL-Abfrage.
`updateDocument()` ist im Interface vorhanden, wird vom Presenter aber nicht aufgerufen —
Linked Records sind vollständig read-only.

`PresenterBrokerageEdit` — Vollständige Kosten-Logik inkl. Linked-Record-Erkennung,
Live-Validierung und Dokument-Duplikat-Check. Keine Parse-Pipeline — Daten werden
manuell eingegeben.

`ViewBrokerageEdit` — Linkes Formular (Kostendaten + Dokument + Button-Bar +
Kosten-Übersicht) + rechte PDF-Vorschau. Feste Größe 1100 × 680 px.
Identische Layout-Struktur wie BuysForm/SalesForm/DividendForm: Top-Level `QHBoxLayout`,
linkes Panel (Formular + Übersicht) stretch 3, rechtes Vorschau-Panel stretch 2.

#### Besonderheit: Keine Letzter-Eintrag-Beschränkung, aber Linked-Record-Schutz

Im Gegensatz zu BuysForm und SalesForm gilt für BrokeragesForm:

- Jeder standalone Kosteneintrag ist jederzeit vollständig editierbar und löschbar —
  kein `isLastBuy`-Guard, analog zu DividendForm.
- Linked Records (Einträge mit gesetztem `buyGuid` oder `saleGuid`) sind vollständig
  read-only: kein Feld darf geändert werden, da Datum, Gebühren und Dokument aus dem
  verknüpften Kauf oder Verkauf stammen. Speichern, Entfernen und Browse-Button sind
  alle deaktiviert. Ein versehentlicher `onSave()`-Aufruf wird im Presenter abgefangen
  und zeigt eine Fehlermeldung.
- `setButtonStates(canRemove, isEdit, readOnly)` hat drei Parameter:
  `readOnly = true` deaktiviert alle Gebührenfelder, Datum/Uhrzeit, Browse-Button
  und den Speichern-Button.
- GroupBox-Titel wechselt dynamisch: "Kosten hinzufügen" im Neu-Modus,
  "Kosten editieren" wenn ein Eintrag geladen ist.

Linked-Record-Erkennung (`isLinkedRecord()`):
Prüft ob `buyGuid` oder `saleGuid` des aktuell geladenen Eintrags nicht leer sind.
Linked Records stammen aus Käufen/Verkäufen und werden dort verwaltet — im BrokeragesForm
sind sie vollständig read-only und können weder bearbeitet noch gelöscht werden.
Sie sind in der Übersicht sichtbar, damit der Nutzer einen vollständigen Überblick
über alle Kosten einer Aktie hat.

#### Pflichtfelder:

| Feld | Widget | Prüfung |
| ------ | ------ | ------ |
| Datum / Uhrzeit | `QDateEdit` + `QTimeEdit` | Datum nach Sentinel 2000-01-01 |

#### Optionale Felder (alle ≥ 0):

| Feld | Widget | Bemerkung |
| ------ | ------ | ------ |
| Provision | `QLineEdit` (QDoubleValidator) | ≥ 0 |
| Courtage | `QLineEdit` (QDoubleValidator) | ≥ 0 |
| Handelsplatzgebühr | `QLineEdit` (QDoubleValidator) | ≥ 0 |
| Ges. Gebühren | `QLineEdit` read-only | Provision + Courtage + Handelsplatz |
| Rabatt | `QLineEdit` (QDoubleValidator) | ≥ 0 |
| Netto-Kosten | `QLineEdit` read-only, farbig | Ges. Gebühren − Rabatt; grün positiv, rot negativ |
| Dokument | `QLineEdit` read-only + Browse-Button | Duplikat-Check aktienübergreifend |

#### Edit-Modi:

| Modus | Bedingung | Verhalten |
| ------ | ------ | ------ |
| Neu-Modus | Kein Eintrag ausgewählt | Alle Felder editierbar, Button "Hinzufügen" |
| Standalone-Edit | `isLinkedRecord() = false` | Alle Felder editierbar, Button "Speichern", Entfernen aktiv |
| Linked-Edit | `isLinkedRecord() = true` | Alle Felder und Buttons deaktiviert (readOnly); nur Reset und Schließen bleiben aktiv |

#### Kosten-Übersicht — Frozen-Footer-Layout:

Identisches Muster wie BuysForm/SalesForm/DividendForm. Übersicht-Tab (Index 0),
dann Jahres-Tabs absteigend nach Jahr.

| Tab | Spalten |
| ------ | ------ |
| Übersicht | Jahr \| Netto-Kosten |
| Jahres-Tab | Datum \| Typ \| Ges. Gebühren \| Rabatt \| Netto-Kosten \| Dokument |

Die **Typ-Spalte** unterscheidet die Herkunft eines Eintrags:

| Wert | Bedeutung |
| ------ | ------ |
| `Kauf` | `buyGuid` gesetzt — stammt aus einer Kauftransaktion |
| `Verkauf` | `saleGuid` gesetzt — stammt aus einer Verkaufstransaktion |
| `Sonstig` | Standalone-Eintrag, direkt im BrokeragesForm angelegt |

#### Dialog-Layout:

@code{.unparsed}
┌── Kosten hinzufügen ──────────────────────────┬── Dokumenten-Vorschau ──────┐
│  Datum / Uhrzeit:    [date]  [time]           │  QPdfView (MultiPage + Zoom)│
│  Provision:          [edit]  €                │  oder pdftoppm-Fallback     │
│  Courtage:           [edit]  €                │                             │
│  Handelsplatzgebühr: [edit]  €                │                             │
│  Ges. Gebühren:      [readonly] €             │                             │
│  Rabatt:             [edit]  €                │                             │
│  Netto-Kosten:       [readonly, farbig] €     │                             │
├── Dokument ────────────────────────────────── │                             │
│  [path readonly]  [📁]                        │                             │
├───────────────────────────────────────────────│                             │
│         [Hinzufügen] [Entfernen] [Reset] [Schließen]                       │
└───────────────────────────────────────────────┴─────────────────────────────┘
┌── Kosten-Übersicht ────────────────────────────────────────────────────────┐
│  [Tab: Übersicht (X,XX €)] [Tab: 2024 (X,XX €)] ...                      │
│  (Übersicht-Tab)  Jahr ❘ Netto-Kosten                                      │
│  (Jahres-Tab)     Datum ❘ Typ ❘ Ges. Gebühren ❘ Rabatt ❘ Netto-Kosten ❘ Dok. │
│  ── Separator ─────────────────────────────────────────────────────────── │
│  Gesamt: X,XX €  (fett, immer sichtbar)                                   │
└────────────────────────────────────────────────────────────────────────────┘
@endcode

#### Integration in ViewShareEdit (BrokeragesForm)

- `ViewShareEdit::onEditBrokerages()` öffnet `ViewBrokerageEdit` direkt.
- `PresenterBrokerageEdit::dataChanged()` → `ViewShareEdit::refreshSummary()`.
- Kein `DocumentsConfig*` nötig — BrokeragesForm hat keine Parse-Pipeline.

---

### ShareDetailsForm-Details (Depotwert-Box implementiert 09.07.2026, Aktien-Chart-Tab implementiert 12.07.2026)

Reine Anzeige-Form (kein Speichern, keine Bearbeitung), Portierung von
`FrmShareDetails` aus der C#-Referenz. Geöffnet per Doppelklick auf eine Zeile
in `m_finalValueTable` oder `m_marketValueTable` (MainWindow).

Wichtiger Hinweis zum Umfang dieser Iteration: Ein früherer Anlauf hatte
diese Form ohne Abgleich mit der C#-Referenz gebaut (Tabs für Stammdaten,
Käufe, Verkäufe, Dividenden, Brokerages) — die Referenz sieht davon nichts vor.
Die tatsächliche Struktur von `FrmShareDetails` (`ShareDetailsForm.cs` +
`TabControl.cs`/`DividendDetails.cs`/`ProfitLossDetails.cs`/
`BrokerageDetails.cs`, C#) ist:

@code{.unparsed}
FrmShareDetails
├── Tab "Aktien-Chart"                — Chart der Tagesdaten, Zeitraum-/Intervall-Auswahl
├── Tab "Komplette Depotbewertung"    — 3 Bestandsberechnungs-Boxen (nur bei Depotwert-Aufruf)
│   ODER "Komplette Marktbewertung"   — (nur bei Marktwert-Aufruf)
├── Tab "Gewinne / Verluste (X€)"     — Übersicht + Jahres-Tabs (beide Modi, Marktwert brokeragefrei)
├── Tab "Dividenden (X€)"             — Übersicht + Jahres-Tabs (nur Depotwert-Modus)
└── Tab "Kosten (X€)"                 — Übersicht + Jahres-Tabs (nur Depotwert-Modus)
@endcode

`FrmShareDetails` hat zwei Modi (`marketValueOverviewTabSelected`-Flag im
Konstruktor, je nachdem ob der Aufruf vom Depotwert- oder Marktwert-Tab in
MainWindow kam): Marktwert-Modus zeigt nur Chart + Marktbewertung; Depotwert-
Modus zeigt Chart + Depotbewertung + die drei Jahres-Tab-Bereiche.

Umfang dieser Iteration (auf Nessies Vorgabe eingegrenzt):

| Teil | Status |
| ------ | ------ |
| Chart-Tab | ✅ implementiert (12.07.2026) — eigene MVP-Triad (ChartForm/), eingebettet als Tab 1; siehe "ChartForm-Details" unten |
| Komplette Depotbewertung | ✅ implementiert (09.07.2026) |
| Komplette Marktbewertung | ✅ implementiert (10.07.2026), gegen echten Screenshot der C#-Referenz abgeglichen |
| Formel-Validierung gegen echte DB | 🟨 begonnen (10.07.2026) mit einer Ein-Aktien-Datenbank (Allianz SE, 5 Käufe/1 Verkauf/10 Dividenden/reale Historie 2016–2026) — dabei den Rabatt-Bugfix (siehe unten) sowie eine irreführende Label-Benennung gefunden und korrigiert. Berechnungslogik selbst (`completePurchase`/`completePurchaseMarket`) gegen `ShareObjectFinalValue.cs` bestätigt. Validierung der tatsächlichen App-Anzeige (Screenshot-Vergleich) steht noch aus. |
| Gewinne/Verluste, Dividenden, Kosten | ✅ implementiert (13.07.2026, fixierter Übersicht-Tab 14.07.2026, Gewinne/Verluste auf Marktwert-Modus erweitert 14.07.2026) — je ein `OverviewTabWidget` + `DocumentPreviewPanel`, siehe "OverviewTabWidget-Details" unten |

#### "Komplette Depotbewertung" — drei Bestandsberechnungs-Boxen

Im C# als mehrspaltiges WinForms-Grid mit Operator-Symbolen zwischen den
Spalten dargestellt (`Anteile × Preis = Einzahlung`, dann `+ Dividenden`,
`+ Verkäufe`, `= Summe` usw., alle in einer Zeile über mehrere Spalten). Im
Qt-Port bewusst vereinfacht zu einer vertikalen Zeilenliste pro Box (Operator |
Label | Wert), inhaltlich aber 1:1 gleiche Werte/Zeilen — siehe Chat-Verlauf
09.07.2026. Revisionswürdig, aber als Zwischenlösung akzeptiert.

Alle drei Boxen (`Gesamt-`, `Vortag-`, `Aktuelle Bestandsberechnung`) mappen
fast vollständig auf bereits vorhandene `ShareValues`-Felder (siehe
`ShareCalculator.h`). Für die Depotwert-Box mussten zwei rein additive Felder
ergänzt werden:

- `ShareValues::salePayoutFinal` — rohe Verkaufserlöse MIT Brokerage (Zeile
  "+ Verkäufe"), bislang nur als lokale Variable in `compute()` vorhanden.
- `ShareValues::saleProfitLossFinal` — realisierter Gewinn/Verlust aus
  Verkäufen MIT Brokerage (Zeile "+ Gewinn / Verlust (Verkäufe)"), Depotwert-
  Pendant zum bereits vorhandenen `saleProfitLoss` (Marktwert-Variante).

Für die Marktwert-Box (10.07.2026, gegen echten Screenshot abgeglichen —
Bild "AGIF-Allianz Glo.Eq.Insights") kam ein drittes additives Feld hinzu:

- `ShareValues::salePayoutMarket` — rohe Verkaufserlöse OHNE Brokerage,
  Marktwert-Pendant zu `salePayoutFinal`. Seit 25.10.2026 brutto, also auch
  ohne Steuern (Verkaufswert Stück x Verkaufskurs).

Wichtig: Für die Marktwert-Box `Gesamt-Bestandsberechnung` werden
bewusst **nicht** `completeCurValueMarket`/`completeProfitLossMarket`/
`completeProfitPctMarket` verwendet — laut eigenem Doc-Kommentar in
`ShareCalculator.h` mischen diese den brokeragehaltigen realisierten
Gewinn/Verlust mit ein ("Komplette Entwicklung = ... + realized P/L WITH
brokerage"), weil sie für die Portfolio-Grid-Fußzeile gedacht sind. Die
Detaildialog-Box braucht die reine, brokeragefreie Variante und berechnet sie
deshalb frisch im Presenter: `curValue + salePayoutMarket −
completePurchaseMarket`. Die Aktuelle-Box im Marktwert-Modus verwendet dagegen
`marketValue` (= `curValue + saleProfitLoss`) direkt — dieses Feld war bereits
vor dieser Iteration vorhanden und mischt keine Brokerage-Anteile ein.

@note Überholt am 25.10.2026 (Bugfix "Rechenregeln Depotwert und Marktwert"):
`completeCurValueMarket`/`completeProfitLossMarket`/`completeProfitPctMarket`
rechnen seither selbst rein Kurs, die Gesamt-Box liest sie direkt. Die
Aktuelle-Box zeigt in beiden Modi nur noch den Bestand (Bestandswert −
Einzahlungen (Bestand) = Gewinn / Verlust (aktuell), Entwicklung), `marketValue`
ist entfallen. Das Feld-Mapping unten ist auf dem neuen Stand.

Zwei Zeilen sind reine Presenter-Arithmetik über bereits vorhandene Felder
(keine Repository-Zugriffe, daher bewusst NICHT in `ShareCalculator`):

- Vortag-Box "Gewinn / Verlust" = `volume × prevDayDiff` (beide Modi)
- bis 25.10.2026 zusätzlich Aktuelle-Box "Summe" (nur Depotwert-Modus) =
  `curValue + totalDividend + saleProfitLossFinal`; entfallen, siehe Note oben

Beide werden mit einer lokalen, in `PresenterShareDetails.cpp` duplizierten
`roundAway()`-Funktion gerundet (bewusst **nicht** `ShareCalculator::roundAway()`
aufgerufen) — sonst müsste `tst_sharedetailsform` `ShareCalculator.cpp` und
damit transitiv alle vier Repositories + `Qt6::Sql` mitkompilieren, was dem
Ziel eines DB-freien Test-Targets widerspräche. Bei Änderungen an
`ShareCalculator::roundAway()` muss die Kopie manuell synchron gehalten werden
(Kommentar im Code verweist darauf).

#### Marktwert- vs. Depotwert-Modus

`PresenterShareDetails`/`ViewShareDetails` nehmen einen `marketValueMode`-Parameter
(`bool`, Default `false`) entgegen — Pendant zum `marketValueOverviewTabSelected`-
Flag der C#-Referenz. `MainWindow::onPortfolioRowDoubleClicked()` setzt ihn
anhand der auslösenden Tabelle (`table == m_marketValueTable`).

Unterschiede zwischen den Modi:

| Zeile | Depotwert | Marktwert |
| ------ | ------ | ------ |
| Tab-Titel | "Komplette Depotbewertung" | "Komplette Marktbewertung" |
| Gesamt-Box "Dividenden" | echter Wert (`totalDividend`) | deaktiviert: Wert `"-"`, Farbe `Qt::gray` (Dividenden sind ein reines Depotwert-Konzept) |
| Vortag-Box | identisch in beiden Modi (keine Brokerage involviert) | identisch |
| Gewinne/Verluste-Tab | Werte inkl. Brokerage (`payoutBrokerageReduction()`/`profitLossBrokerageReduction()`) | seit 14.07.2026 vorhanden; seit 25.10.2026 rein Kurs: `saleValue()` und `saleValue() − buyValue()` (bis dahin `payout()`/`profitLoss()` mit Steuerabzug) |
| Dividenden-/Kosten-Tab | vorhanden | existiert nicht (reine Depotwert-Konzepte, siehe oben) |

Die deaktivierte Dividenden-Zeile wird über einen kleinen Presenter-Helfer
`disabledRow(operatorSymbol, label)` erzeugt (Wert `"-"`, `QColor(Qt::gray)`) —
matcht die ausgegraute Beschriftung im C#-Referenz-Screenshot.

@note **Gewinne/Verluste-Tab im Marktwert-Modus (14.07.2026, Nessies
Vorgabe):** Ursprünglich (13.07.2026) existierten alle drei neuen Tabs
(Gewinne/Verluste, Dividenden, Kosten) nur im Depotwert-Modus. Auf Nessies
Wunsch legt `ViewShareDetails::setupUi()` den Gewinne/Verluste-Tab jetzt in
beiden Modi an — Dividenden und Kosten bleiben bewusst Depotwert-only, da
beides laut C#-Referenz reine Depotwert-Konzepte sind (dieselbe Begründung,
aus der auch die Dividenden-Zeile oben deaktiviert ist). Im Marktwert-Modus
verwendet `ViewShareDetails::populateGewinneVerluste()` die brokeragefreien
`SaleObject`-Felder `payout()`/`profitLoss()` statt der Depotwert-Felder
`payoutBrokerageReduction()`/`profitLossBrokerageReduction()` — konsistent
zur "Marktwert-Tab (no brokerage, no reduction)"-Formel in
`ShareCalculator.h`. Die Spaltenüberschriften/-Labels bleiben unverändert
(kein "brokeragefrei"-Zusatz), analog dazu, dass auch der Rest der
Marktwert-Box keine solchen Zusätze verwendet. `PresenterShareDetails::
loadAndDisplay()` ruft `populateGewinneVerluste()` entsprechend in beiden
Modi auf, `populateDividenden()`/`populateKosten()` weiterhin nur im
Depotwert-Modus.

@note **Entdeckter Folgefehler (15.07.2026):** Der Regressionstest für obige
Erweiterung (`test_marketMode_gewinneVerlusteTab_usesBrokerageFreeValues` in
`tst_mainwindow.cpp`, echte DB-Daten statt Fakes) deckte einen unabhängigen,
vorbestehenden Bug in `ModelSaleEdit::addSale()` auf (fehlender
Brokerage-Vorwärts-Link) — siehe "SalesForm-Details"/`ModelSaleEdit` oben
für die Details des Fixes.

@note **Bugfix (10.07.2026, betrifft Grid UND ShareDetailsForm):** Beim
Durchgehen der Marktwert-Box fiel auf, dass `ShareCalculator` zwar Brokerage
(Provision/Broker-Gebühr/Händler-Gebühr) aus allen `...Market`-Feldern
ausschloss, `Rabatt` (`reduction`) aber weiterhin verrechnete — sowohl bei
Käufen (`purchaseValueMarket`, `completePurchaseMarket`) als auch bei
Verkäufen (`salePayoutMarket`). Da Rabatt fachlich nur eine Reduktion der
Brokerage-Kosten ist (siehe C#-Referenz: "Kosten"- und "Rabatt"-Spalte gehören
in derselben Tabelle zusammen und sind nur im Depotwert-Modus überhaupt
sichtbar), gehört er konsequent mit ausgeschlossen. Von Nessie bestätigt:
Rabatt fliegt jetzt überall aus den Marktwert-Feldern raus — das betrifft
**auch das Portfolio-Grid selbst** (`m_marketValueTable`), nicht nur diesen
Dialog, da beide dieselben `ShareValues`-Felder verwenden.

Auswirkung auf `ShareCalculator::compute()`:
- `purchaseValueMarket`: `heldBuyValue − heldReduction` → `heldBuyValue`
- `completePurchaseMarket`: `fullBuyValue − buyReduction` → `fullBuyValue`
- `salePayoutMarket`: `saleValue + sale.reduction() − taxSum()` → `saleValue − taxSum()`

`completeCurValueMarket` bleibt bei einem 100%-gehaltenen Buy algebraisch
unverändert (Rabatt kürzt sich in `completePurchaseMarket − purchaseValueMarket`
heraus), `completePurchaseMarket`/`completeProfitLossMarket` einzeln aber
schon — Details und neu durchgerechnete Werte siehe `tst_sharecalculator.cpp`.
Depotwert-Felder (`purchaseValueFinal`, `completePurchase`, `salePayoutFinal`
usw.) sind unverändert — dort gehört Rabatt weiterhin dazu.

Zusätzlich neu (beide Modi, in der C#-Referenz aber übersehen): eine graue
Statuszeile "Letzte Website- Aktualisierung: ..." **innerhalb** des Depotwert-/
Marktwert-Tabs (nicht der äußeren Dialog-Statuszeile). Gemappt auf
`ShareObject::lastPriceUpdate()` — das zweite der beiden Update-Zeitstempel-
Felder auf `ShareObject` (`lastInternetUpdate()` wird bereits für die äußere
Statuszeile verwendet). **Von Nessie bestätigt (10.07.2026):** "Letzte
Website-Aktualisierung" ist der Zeitpunkt der letzten Marktwert-/Kurs-
Aktualisierung — `lastPriceUpdate()` ist damit das richtige Feld, getrennt
von `lastInternetUpdate()` (allgemeines Internet-Update, äußere Statuszeile).

@note **Bugfix (11.07.2026):** `ShareObject::lastInternetUpdate()`/
`lastPriceUpdate()` liefern den in der DB gespeicherten ISO-8601-String roh
zurück (z. B. `"2026-07-11T00:45:00"`, bestätigt anhand der Allianz-SE-
Validierungs-DB) — anders als die Datumsfelder der Transaktionsobjekte
(`BuyObject::dateAsStr()` usw.), die bereits über `QLocale` formatieren.
Beide Zeilen in `ViewShareDetails` zeigten dadurch den rohen ISO-String statt
sich am eingestellten Länderschema zu orientieren. `PresenterShareDetails`
hat jetzt einen `formatDateTime()`-Helfer (parst via `QDateTime::fromString(...,
Qt::ISODate)`, formatiert via `QLocale().toString(dt, QLocale::ShortFormat)` —
dieselbe Konvention wie bei den Transaktionsobjekten), mit Fallback auf den
Rohwert bei nicht parsbaren Strings (Datenintegrität sichtbar statt versteckt).

Vollständiges Feld-Mapping:

| Box | Zeile | Depotwert-Feld | Marktwert-Feld |
| ------ | ------ | ------ | ------ |
| Gesamt | Anteile / Aktueller Kurswert / Aktueller Bestandswert | `volume` / `curPrice` / `curValue` | (identisch) |
| Gesamt | + Dividenden | `totalDividend` | deaktiviert ("-") |
| Gesamt | + Verkäufe | `salePayoutFinal` | `salePayoutMarket` |
| Gesamt | = Summe | `completeCurValue` | `completeCurValueMarket` (= `curValue + salePayoutMarket`) |
| Gesamt | − Alle Einzahlungen | `completePurchase` | `completePurchaseMarket` |
| Gesamt | = Gewinn / Verlust (gesamt) | `completeProfitLoss` (grün/rot) | `completeProfitLossMarket` (grün/rot) |
| Gesamt | Entwicklung | `completeProfitPct` (grün/rot) | `completeProfitPctMarket` (grün/rot) |
| Vortag | Aktueller Kurswert / Vortages-Kurswert / Kurswert-Entw. | `curPrice` / `prevDayPrice` / `prevDayDiff` (grün/rot) | (identisch) |
| Vortag | Entwicklung | `prevDayPct` (grün/rot) | (identisch) |
| Vortag | Anteile × Kurswert-Entw. = Gewinn/Verlust | `volume × prevDayDiff` (Presenter, grün/rot) | (identisch) |
| Aktuelle | Anteile / Aktueller Kurswert / Aktueller Bestandswert | `volume` / `curPrice` / `curValue` | (identisch) |
| Aktuelle | − Einzahlungen (Bestand) | `purchaseValueFinal` | `purchaseValue` |
| Aktuelle | = Gewinn / Verlust (aktuell) | `profitLossFinal` (grün/rot) | `profitLoss` (grün/rot) |
| Aktuelle | Entwicklung | `profitLossPctFinal` (grün/rot) | `profitLossPct` (grün/rot) |

@note **Label-Korrektur (10.07.2026, gegen echte Datenbank validiert):** Die
Zeile "− Alle Einzahlungen" (`completePurchase`/`completePurchaseMarket`) hieß im
C#-Original "Verkaufte Einzahlungen" — irreführend, denn der Wert ist die
Summe **aller** Käufe (verkauft + noch gehalten), nicht nur der verkauften.
Bestätigt gegen `ShareObjectFinalValue.cs`:
`BuyValueBrokerageReduction => AllBuyEntries.BuyValueBrokerageReductionTotal`,
wobei `AllBuyEntries.AddBuy(...)` bei **jedem** Kauf aufgerufen wird,
unabhängig vom Verkaufsstatus. Von Nessie bestätigt: Wert war schon korrekt,
nur das Label wurde auf "Alle Einzahlungen:" korrigiert (Qt-Port weicht hier bewusst
vom C#-Original-Wortlaut ab).

@note **Label-Korrektur (11.07.2026):** "Aktueller Preis"/"Vortages-Preis"/
"Preis-Entw." wurden fachlich präzisiert auf "Aktueller Kurswert"/
"Vortages-Kurswert"/"Kurswert-Entw." — auf Nessies Vorgabe, konsistent in
allen drei Boxen (Gesamt/Vortag/Aktuelle, beide Modi). Reine Label-Änderung,
`ShareValues`-Felder (`curPrice`, `prevDayPrice`, `prevDayDiff`) und Werte
unverändert.

Farblogik durchgängig `value >= 0.0 ? QColor("green") : QColor("red")` —
matcht `Color.Green`/`Color.Red` aus der C#-Referenz (`PerformanceValue >= 0`).

@note **Label-Korrektur (11.07.2026):** "Einzahlungen" (Zeile `= Einzahlungen:`,
`curValue` = Anteile × Aktueller Kurswert) wurde auf "Aktueller Bestandswert:"
korrigiert — "Einzahlungen" impliziert eingezahltes Geld, tatsächlich ist der
Wert aber der aktuelle Marktwert der gehaltenen Position. Nicht zu verwechseln
mit der bereits umbenannten Zeile "− Alle Einzahlungen"
(`completePurchase`/`completePurchaseMarket`, siehe oben) — die heißt
weiterhin so und ist unverändert.

`IViewShareDetails` — `setHeaderName()`, `setStatusLine()`,
`setWebsiteUpdateLine()`, `setBoxesTabTitle()`,
`populateGesamtBox()`/`populateVortagBox()`/`populateAktuelleBox()` (je
`CalculationRows`), `showError()`, `closeDialog()`. `CalculationRow` = reines
DTO (`operatorSymbol`, `label`, `value`, `color`, `emphasize`) — komplett
vorformatiert vom Presenter, View rendert nur generisch (`populateBox()`).

`IModelShareDetails` — bewusst minimal: nur `loadShare()` und
`computeShareValues()` (dünner Pass-Through zu
`ShareCalculator::compute()`). Keine `loadBuys()`/`loadSales()`/... mehr,
da die entsprechenden Tabs die bestehenden Sub-Dialog-Widgets wiederverwenden
sollen statt eigene Datenlisten zu laden. Ergänzt 30.07.2026 um
`latestDailyValueDate()` (analog `IModelChart::latestDailyValueDate()`,
dünner Pass-Through zu `DailyValuesRepository::latestDate()`) — Grundlage
für die "Aktie sollte aktualisiert werden!"-Warnzeile, siehe Note unten.

`PresenterShareDetails` — Wie bei den übrigen Presentern: bei unbekannter GUID
wird `view->showError()` + `view->closeDialog()` aufgerufen (`loadAndDisplay()`
liefert `false`) statt den Dialog leer offen zu lassen.

`ViewShareDetails` — `QDialog`, implementiert `IViewShareDetails`. Tab 1
("Aktien-Chart") bettet `ViewChart` (eigenes MVP-Triad, siehe
"ChartForm-Details" unten) direkt als Kind-Widget ein — `setupChartTab()`
konstruiert es mit der im Konstruktor gespeicherten `m_shareGuid` und
verbindet dessen `titleInfoChanged`-Signal mit `onChartTitleInfoChanged()`,
das den Fenstertitel aus Aktienname + Zeitraum/Entwicklung zusammensetzt (s.u.).
Tab 2 ("Komplette
Depotbewertung"/"Komplette Marktbewertung", Titel dynamisch per
`setBoxesTabTitle()`) enthält die graue "Letzte Website-Aktualisierung"-Zeile
sowie drei `QGroupBox`en mit je einem generischen Operator/Label/Wert-
`QGridLayout` (`createCalculationBox()`/`populateBox()`).
`hasValidShare()` gibt zurück, ob die im Konstruktor übergebene GUID
aufgelöst werden konnte — der Aufrufer darf `exec()` nur bei `true` aufrufen.

@note **Bugfix (09.07.2026):** Der Close-Button (`QDialogButtonBox::Close`)
zeigte "Close" statt "Schließen" — Qt übersetzt Standard-Button-Texte nur,
wenn Qt's eigene `qtbase_de.qm` per `QTranslator` geladen ist; das Projekt
lädt aber nur `spm_de.ts`/`spm_en.ts`. `setupUi()` setzt den Text seither
explizit (`buttonBox->button(QDialogButtonBox::Close)->setText(tr("Schließen"))`)
statt sich auf die automatische Qt-Übersetzung zu verlassen. Regressionstest:
`test_shareDetailsDialog_validShare_constructsAndShowsCloseButtonText`
(`tst_mainwindow.cpp`, siehe TESTING.md).

@note **"Aktie sollte aktualisiert werden!"-Warnzeile (ergänzt 30.07.2026,
portiert von `ShareDetailsForm_Shown()` in der C#-Referenz,
`ShareDetailsForm.cs`):** Form-weite Statusleiste unterhalb des
`QTabWidget` (nicht Teil von `ViewChart`/dem Aktien-Chart-Tab — die
C#-Referenz nutzt dafür `toolStripStatusLabelUpdate`, eine Statusleiste
auf Form-Ebene, unabhängig vom aktuell aktiven Tab). Roter Text auf
demselben grauen Balken-Look wie `m_websiteUpdateLine`
(`QPalette::Mid`-Hintergrund), standardmäßig versteckt.

Wird — wie in der C#-Referenz — nur **einmal** beim ersten Öffnen des
Dialogs ausgewertet (`PresenterShareDetails::loadAndDisplay()` →
`buildUpdateWarning()`), nicht bei jeder Chart-Zeitraum-Änderung: die
Meldung bewertet die tatsächliche Datenaktualität der Aktie, nicht den
gerade im Chart angezeigten Ausschnitt.

Die C#-Bedingung (`ShareDetailsForm_Shown()`, Zeilen 628–654) ist auf den
ersten Blick kryptisch, wurde aber vollständig durchgerechnet:

- Die verschachtelte `while`-Schleife (Wochentag-Prüfung Sonntag/Samstag/
  Montag, danach ggf. ein weiterer `AddDays(-1)`) berechnet — für alle
  sieben möglichen Wochentage einzeln durchgerechnet — in jedem Fall exakt
  **"den letzten Werktag (Mo–Fr) vor dem übergebenen Datum"**, keine
  Feiertagsprüfung. Portiert als deutlich einfachere, äquivalente Methode
  `PresenterShareDetails::previousBusinessDay(QDate)`.
- Die anschließende Bedingung enthält in der C#-Quelle einen Bug: `if
  (InternetUpdateOption == MarketPrice && InternetUpdateOption == None ||
  ...)` — ein einzelner Enum-Wert kann nie gleichzeitig `MarketPrice` UND
  `None` sein, dieser Teil ist toter Code. Von Nessie bestätigt (30.07.2026):
  gemeint war ein `||`. Fachliche Absicht: **keine Warnung, wenn für die
  Aktie ohnehin keine Tageswerte abgerufen werden** (`ShareUpdateType::
  MarketPrice` oder `::None`) — das ist eine bewusste Einstellung, kein
  Datenproblem, und wird deshalb bewusst NICHT als Fehler angezeigt.
  Andernfalls (`DailyValues`/`Both`): Warnung, wenn entweder gar keine
  Tageswerte vorhanden sind, oder der neueste vorhandene Tageswert älter
  als der letzte Werktag vor heute ist. Portiert als
  `PresenterShareDetails::needsUpdateWarning(ShareUpdateType,
  latestDataDate, today)`.

Beide Methoden sind bewusst `public static` (statt `private`, wie
`PresenterChart::computeRangeStart()`), damit `tst_sharedetailsform.cpp`
sie direkt mit festen Datums-/Enum-Kombinationen testen kann, ohne von der
echten Systemzeit (`QDate::currentDate()`) abzuhängen — dieselbe
Konvention wie bei `XmlPortfolioParser::normalizeWebSiteUrl()` (öffentliche,
pur-statische, direkt getestete Utility-Methode). `buildUpdateWarning()`
selbst ruft `needsUpdateWarning()` mit dem echten `QDate::currentDate()`
auf; die Warntext-Formatierung ("Aktie sollte aktualisiert werden! Daten
sind evtl. nicht auf dem aktuellen Stand.") liegt vollständig im Presenter,
`IViewShareDetails::setUpdateWarning(text)` (leerer String versteckt die
Zeile) layoutet nur — dieselbe Konvention wie `setStatusLine()`/
`setWebsiteUpdateLine()`.

#### Integration in MainWindow

- Doppelklick (`itemDoubleClicked`) auf eine Zeile in `m_finalValueTable`
  **oder** `m_marketValueTable` öffnet `ViewShareDetails` für die GUID aus
  Spalte 0 (`Qt::UserRole`).
- `MainWindow::onPortfolioRowDoubleClicked(QTableWidgetItem*)` liest die GUID,
  bestimmt `marketValueMode` anhand `table == m_marketValueTable`, konstruiert
  `ViewShareDetails`, prüft `hasValidShare()` und ruft nur bei Erfolg `exec()`
  auf.

---

### ChartForm-Details (implementiert 12.07.2026)

Eigene MVP-Triad unter `forms/ChartForm/` (`IViewChart`/`IModelChart`/
`ModelChart`/`PresenterChart`/`ViewChart`), portiert vom Chart-Tab der
C#-Referenz (`FrmShareDetails`, Tab "Aktien-Chart"). Anders als die übrigen
`*Edit`-Dialoge ist `ViewChart` ein `QWidget`, kein `QDialog` — es hat kein
eigenständiges Lebenszyklus-Konzept, sondern wird von `ViewShareDetails::
setupChartTab()` direkt als Tab 1 des dortigen `QTabWidget` eingebettet
(gleiche Beziehung wie in der C#-Referenz zwischen `FrmShareDetails` und
ihrem Chart-Tab).

@code{.unparsed}
┌── Aktien-Chart-Tab ────────────────────────────────────┬── Legende ─────┐
│                                                         │  ● Schluss-... │
│              QChartView (Qt Charts)                    │  ● Letzter...  │
│                                                         ├── Selektion: ──┤
│                                                         │  ☑ Schluss-Kurs│
│                                                         │  ☐ Eröffnungs-…│
│                                                         │  ☐ Höchstwert  │
│                                                         │  ☐ Tiefstwert  │
│                                                         │  ☐ Anteile     │
│                                                         │  Start-Datum:  │
│                                                         │  Interval:     │
│                                                         │  Anzahl:       │
└─────────────────────────────────────────────────────────┴────────────────┘
@endcode

"Start-Datum" ist das Ende des Zeitraums, nicht der Anfang — matcht die
C#-Referenz exakt (Screenshot 12.07.2026: Start-Datum=10.7.2026,
Interval=Month, Anzahl=1 → Zeitraum 10.06.2026–10.07.2026). Der Anfang wird
in `PresenterChart::computeRangeStart()` rückwärts aus
Start-Datum − (Anzahl × Interval-Einheit) berechnet (Tag/Woche/Monat/Jahr).
Anders als der Name vermuten lässt, steuern Interval/Anzahl also nur die
Größe des angezeigten Fensters, keine Aggregation der Datenpunkte — geplottet
werden immer die rohen Tageswerte aus `daily_values` im berechneten Fenster.

Sechs Selektions-Checkboxen (`SeriesKind`: `ClosingPrice`/`OpeningPrice`/
`High`/`Low`/`HeldVolume`/`TradedVolume`) — Default nur `ClosingPrice` aktiv,
wie im C#-Referenz-Screenshot. Jede Serie trägt ein `ChartAxis`-Feld
(`Price`/`Volume`), das bestimmt, an welcher der zwei unabhängigen Y-Achsen
sie hängt:

- `ClosingPrice`/`OpeningPrice`/`High`/`Low` → gemeinsame Preis-Achse links
  (`QValueAxis`, "Preis (€)").
- `HeldVolume` ("Anteile") → Volumen-Achse rechts, Titel "Anteile" — im
  Portfolio gehaltener Bestand, kumuliert aus Käufen/Verkäufen bis zum
  jeweiligen Datum, berechnet in `ModelChart::heldVolumeSeries()` per Sweep
  über sortierte Buy-/SaleRepository-Listen.
- `TradedVolume` ("Gehandelte Anteile", ergänzt 12.07.2026 auf Nessies
  Vorgabe — die C#-Referenz zeigt hier das an der Börse gehandelte
  Tagesvolumen, nicht den Depotbestand) → dieselbe Volumen-Achse rechts,
  Titel "Gehandelte Anteile". Liest direkt `DailyValuesObject::volume()`
  (Spalte `daily_values.volume`), kein eigener Model-Aufruf nötig, da dieser
  Wert schon in den ohnehin geladenen Tageswerten steckt.

@note **Geschichte der Achsen-Lösung (12.07.2026, drei Anläufe):** Erste
Version: `HeldVolume` und `TradedVolume` teilten sich eine gemeinsame
Stück-Achse. Nach Nessies visueller Prüfung ("das sieht nicht schön aus")
zunächst auf eine dritte, eigene Achse pro Serie umgestellt (Depotbestand
meist zweistellig, Börsenvolumen oft fünf-/sechsstellig — zu unterschiedliche
Größenordnungen für eine gemeinsame Achse). Auch das überzeugte optisch noch
nicht. **Finale Lösung:** Statt weiter an der Achsendarstellung zu feilen,
sind die beiden Checkboxen `HeldVolume` und `TradedVolume` seither in
`ViewChart::setupSelektionBox()` gegenseitig exklusiv — sobald eine der
beiden angehakt wird, deaktiviert (`QCheckBox::setDisabled()`) sie die
andere und setzt einen erklärenden Tooltip ("Anteile und Gehandelte Anteile
können nicht gleichzeitig angezeigt werden."), statt sie zu verstecken (die
Selektionsbox soll beim Umschalten nicht in der Höhe springen). Da es damit
nie beide Serien gleichzeitig geben kann, ist die dritte Achse überflüssig —
`ChartAxis` ist wieder auf `Price`/`Volume` reduziert, und beide
Volumen-Serien teilen sich `m_yAxisVolume`, dessen Titeltext
`ViewChart::rebuildAxes()` dynamisch aus der tatsächlich vorhandenen Serie
setzt ("Anteile" bzw. "Gehandelte Anteile"). Die Exklusivität ist bewusst
reine View-Ebene: `PresenterChart::axisForKind()` kennt nur noch
`ChartAxis::Volume` für beide `SeriesKind`-Werte, der Presenter selbst weiß
nichts von der Checkbox-Exklusivität — er fragt über `isSeriesSelected()`
ohnehin nur ab, was die View tatsächlich als angehakt meldet.

Alle Achsen werden bei jedem Refresh komplett neu aufgebaut
(`ViewChart::rebuildAxes()`) statt nur die Range anzupassen, da sich die
Menge der sichtbaren Serien jederzeit ändern kann.

"Legende"-Box statt Qt-Charts-eigener Legende: `m_chart->legend()->hide()`
— die rechte Box wird stattdessen manuell aus `PresenterChart`-formatierten
`LegendEntry`-Zeilen aufgebaut (Farbquadrat + fett Titel + Min/Max-Zeile),
da sie mehr zeigen muss als reine Serien-Namen: "Letzter Kauf:"/"Letzter
Verkauf:" (aus `ModelChart::latestBuy()`/`latestSale()` — jeweils der letzte
Eintrag der nach Datum aufsteigend sortierten `BuyRepository`/
`SaleRepository`-Listen) mit der Entwicklung relativ zum aktuellsten
Schluss-Kurs der Aktie (jüngster Tageswert). Diese beiden Referenzzeilen
erscheinen nur, wenn für die Aktie tatsächlich Käufe/Verkäufe existieren.

@note Bugfix Bezugskurs der Kauf-/Verkauf-Entwicklung (26.09.2026, Nessies
Rückmeldung anhand eines Screenshots, Allianz SE): Bis dahin rechnete die
zweite Zeile von "Letzter Kauf"/"Letzter Verkauf" mit dem höchsten
Schluss-Kurs im angezeigten Zeitraum (453,50€) statt mit dem aktuellen
(424,40€ am 25.09.2026). Das war aus der C#-Referenz übernommen, die dort
ihre "Max"-Zahl der Legende wiederverwendet — fachlich aber falsch, denn die
Entwicklung seit dem letzten Kauf/Verkauf bemisst sich am aktuellen Kurs.
Betroffen waren beide Zeilen, da sie durch dieselbe Lambda laufen.

Fix: `PresenterChart::currentClosingPrice()` liefert den Schluss-Kurs zum
jüngsten Tageswert der Aktie. Dessen Datum merkt sich `loadAndDisplay()` in
`m_latestDate` (dasselbe Datum, mit dem das Start-Datum vorbelegt wird). Im
Normalfall endet das Fenster genau dort, der Wert wird dann ohne zweite
Model-Abfrage aus den bereits geladenen Tageswerten genommen. Hat der Nutzer
das Start-Datum zurückgesetzt, lädt der Presenter den jüngsten Tag gezielt
über `IModelChart::loadDailyValues()` nach — der Bezugskurs hängt damit nie
vom angezeigten Ausschnitt ab. Die Min/Max-Zeile des Schluss-Kurses ist
unverändert. Regressionstests:
`test_refresh_legendEntries_referenceUsesLatestNotMaxClosingPrice`,
`test_refresh_legendEntries_rangeEndBeforeLatest_referenceStillLatestClosingPrice`
(beide `tst_chartform.cpp`, siehe TESTING.md).

Fenstertitel: `PresenterChart::refresh()` baut die Zeile "Zeitraum: ... -
... / Entwicklung: X€ (Y %)" (erster/letzter Schluss-Kurs im Fenster) und
gibt sie über `IViewChart::setRangeInfo()` an die View. `ViewChart` emittiert
das unverändert als eigenes Qt-Signal `titleInfoChanged`, das
`ViewShareDetails::onChartTitleInfoChanged()` mit dem gespeicherten
Aktiennamen zum vollständigen C#-Referenz-Fenstertitel kombiniert. Gibt es
für die Aktie gar keine Tageswerte, bleibt `infoText` leer und der Titel
fällt auf den reinen Aktiennamen zurück — hält
`test_shareDetailsDialog_validShare_constructsAndShowsCloseButtonText`
unverändert grün.

Qt6 QComboBox-Interaktionssignal: Die Interval-ComboBox verbindet
`activated(int)`, nicht `currentIndexChanged(int)` — nur echte
Nutzerauswahl soll `PresenterChart::onControlsChanged()` auslösen (gleiches
Prinzip wie an anderer Stelle im Projekt bereits etabliert, siehe
"Key learnings").

@note **Bugfix (12.07.2026):** `clearLegendLayout()` hat die alten
Zeilen-Widgets vor jedem `setLegendEntries()`-Aufruf bisher per
`deleteLater()` entfernt. Da `deleteLater()` erst beim nächsten
Event-Loop-Durchlauf löscht, blieb das alte (schon aus dem Layout entfernte)
Widget bis dahin an seiner eingefrorenen Position sichtbar, während die neuen
Zeilen direkt im selben Aufruf darüber gerendert wurden — sichtbar als
überlappende "Letzter Kauf"/"Letzter Verkauf"-Zeilen, verstärkt durch jede
zusätzlich aktivierte Selektions-Checkbox (Nessies Rückmeldung: "je mehr ich
einblende, umso mehr wird rechts die Ausgabe gestaucht"). Behoben durch
sofortiges `delete` statt `deleteLater()` — exakt dieselbe Konvention wie
`ViewShareDetails::populateBox()`.

@note **Bugfix (12.07.2026, zweiter Anlauf):** Der Fix oben behob die
überlappenden "Letzter Kauf"/"Letzter Verkauf"-Zeilen nicht vollständig —
Nessies nächster Screenshot zeigte weiterhin überlappenden Text zwischen
`line1` und `line2` innerhalb dieser beiden Einträge, unabhängig von
`deleteLater()` vs. `delete`. Statt weiter an der verschachtelten
Konstruktion (QHBoxLayout → eigenes QVBoxLayout → drei einzelne QLabels pro
Zeile) zu debuggen, wurde die Zeilendarstellung strukturell robuster gebaut:
**ein einziges** `QLabel` pro Legende-Eintrag mit Rich-Text
(`<b>Titel</b><br>Zeile1<br>Zeile2`, `setWordWrap(true)`) statt drei
verschachtelter Widgets in einem eigenen Sub-Layout — damit gibt es pro
Zeile nur noch eine einzige Widget-Geometrie zu berechnen.

@note **Bugfix (12.07.2026, dritter und finaler Anlauf):** Auch das
Rich-Text-Label löste das Problem nicht vollständig — Nessies dritter
Screenshot zeigte die zweite Zeile ("422,40€ - 198,36€ = 224,04€
(112,95 %)") bei "Letzter Kauf"/"Letzter Verkauf" komplett fehlend statt
überlappend. Die eigentliche Ursache lag eine Ebene höher: Der rechte
Bereich (Legende + Selektion) wurde bisher direkt als `QWidget` mit fester
`setMaximumWidth(280)` ins `mainLayout` gehängt. Reichte die Dialoghöhe bei
vielen aktiven Serien (bis zu 6 Checkboxen + 2 Referenzzeilen in der
Legende) nicht aus, hat Qt die Labels unter ihre benötigte Höhe gequetscht —
je nach Konstellation als überlappender Text (erster Screenshot) oder als
abgeschnittene letzte Zeile (dieser Screenshot), aber in beiden Fällen
dieselbe Ursache. Behoben durch eine `QScrollArea`
(`setWidgetResizable(true)`, Scrollbar horizontal aus) um den gesamten
rechten Bereich — der Inhalt bekommt jetzt immer seine volle benötigte Höhe
und scrollt bei Bedarf, statt gestaucht zu werden. Die ersten beiden Fixes
(sofortiges `delete`, Rich-Text-Label) bleiben trotzdem sinnvoll und wurden
nicht zurückgebaut.

@note **Dialog verbreitert (12.07.2026):** Auf Nessies Vorgabe zusätzlich der
naheliegendere Weg genommen, statt sich allein auf die `QScrollArea` zu
verlassen — `ViewShareDetails` ist jetzt von 900×600/1100×700 auf
1050×600 (Minimum) / 1400×750 (Startgröße) verbreitert, der rechte Bereich
in `ViewChart::setupUi()` von 280/300px auf 400/420px. Damit passen lange
Legende-Zeilen wie "422,40€ - 198,36€ = 224,04€ (112,95 %)" ohne
Zeilenumbruch, und Scrollen sollte im Normalfall gar nicht mehr nötig sein —
die `QScrollArea` bleibt trotzdem als Absicherung bestehen (z. B. für sehr
kleine Bildschirme oder falls künftig weitere Legende-Zeilen dazukommen).

@note **Nochmals verbreitert (12.07.2026, zweite Anpassung):** Auf Nessies
Vorgabe ("nach Möglichkeit alle Zeilen einzeilig") weiter erhöht —
`ViewShareDetails` jetzt 1150×600 (Minimum) / 1550×780 (Startgröße), rechter
Bereich in `ViewChart::setupUi()` von 400/420px auf 500/520px.

@note **Bugfix (12.07.2026):** Die Verbreiterung des rechten Bereichs kam
zunächst nicht an — `rightScroll` hatte nur `setMaximumWidth(520)`, aber
keine Mindestbreite. Ohne Stretch-Faktor im umgebenden `QHBoxLayout` nimmt
sich ein Widget nur so viel Platz, wie sein `sizeHint()` verlangt; die
zusätzliche Dialogbreite floss komplett an den Chart (`m_stack`, Stretch-
Faktor 1), der rechte Bereich blieb bei seiner alten, schmalen
sizeHint-Breite hängen (Nessies Rückmeldung: "Dialog ist breiter, aber nicht
die Legende"). Behoben durch `setFixedWidth(520)` statt
`setMaximumWidth(520)`.

@note **Zu breit, wieder reduziert (12.07.2026):** 520px war deutlich zu
breit — Nessies Screenshot zeigte viel ungenutzten Leerraum rechts neben den
Legende-Zeilen. Reduziert auf `setFixedWidth(380)` (360px Inhaltsbreite),
ein moderateres Maß, das die längste Zeile weiterhin einzeilig zeigt. Die
Dialoggröße selbst (1150×600 / 1550×780) blieb unverändert — der jetzt
größere Chart-Anteil war nicht Teil der Rückmeldung.

Bugfix (12.07.2026): Die Serienfarbe (`ChartSeriesData::color`, in
`PresenterChart` vergeben — Schluss-Kurs Schwarz, Kauf/Verkauf-Referenzlinien
Blau/Rot usw.) wurde bisher **vor** `m_chart->addSeries(line)` gesetzt.
`QChart` wendet sein Theme aber beim Hinzufügen einer Serie an und
überschreibt dabei eine vorher gesetzte Farbe wieder — Schluss-Kurs erschien
dadurch blau (erste Theme-Farbe) statt schwarz, obwohl die "Legende"-Box
(die unabhängig vom Chart-Theme aus `PresenterChart`-Daten gerendert wird)
korrekt Schwarz zeigte. Nessie ist das an der Diskrepanz Legende ↔ Graph
aufgefallen. Behoben durch `line->setColor(s.color)` **nach**
`m_chart->addSeries(line)` in `ViewChart::setChartData()`.

@note Seit 17.10.2026 (v1.25.0) ersetzt durch Cursorlinie und Tooltip in
der ganzen Zeichenfläche, siehe "Vertikale Cursorlinie im Aktien-Chart" weiter
unten. Der folgende Absatz beschreibt den bis dahin gültigen Stand.

Hover-Tooltip (ergänzt 12.07.2026): Portiert vom C#-Referenz-Verhalten
("Maus über den Graphen bewegen zeigt Datum + Wert als Tooltip"). Jede
`QLineSeries` wird in `ViewChart::setChartData()` einzeln mit
`onSeriesHovered()` verbunden (`QLineSeries::hovered(QPointF, bool)`) — Qt
Charts hat kein chart-weites Hover-Signal, das zusätzlich verrät, welche
Serie getroffen wurde, daher ein Connect pro Serie statt eines gemeinsamen.
`point.x()` ist `msecsSinceEpoch` (gleiche Kodierung wie beim Befüllen der
Serie). Qt Charts liefert dabei die Mausposition in Achsenkoordinaten, nicht
den Datenpunkt — die Verbindungs-Lambda rastet den Punkt deshalb seit dem
19.09.2026 per `ChartPointSearch::nearestIndex()` (gemeinsam mit
`ViewPortfolioChart`, siehe `app/utils/ChartPointSearch.h`) auf den
nächstgelegenen echten Datenpunkt ein, bevor `onSeriesHovered()` ihn formatiert (siehe Bugfix-Hinweis
unten; die ursprüngliche Annahme "Qt liefert immer den nächsten Datenpunkt"
war falsch). Preis-Serien werden mit "€" und 2 Nachkommastellen formatiert,
die beiden Stück-Serien (`HeldVolume`/`TradedVolume`) über
`ValueFormatter::formatVolume()` mit 5 Nachkommastellen (bis 02.08.2026 ohne
Nachkommastellen, siehe Bugfix-Hinweis unten; bis 21.12.2026 mit 4, siehe
"Erledigt / Archiv", "Stückzahl mit fünf Nachkommastellen") —
`QToolTip::showText(QCursor::pos(), ...)` bei `state == true`,
`QToolTip::hideText()` bei `state == false` (Maus verlässt die Linie).

Vertikale Kauf-/Verkauf-Markerlinien (ergänzt 12.07.2026): Portiert vom
C#-Referenz-Verhalten — jeder Kauf/Verkauf, dessen Datum in den aktuell
angezeigten Zeitraum fällt, bekommt eine gestrichelte vertikale Linie über
die volle Höhe der Preis-Achse. Farbcodierung identisch zu den
"Letzter Kauf"/"Letzter Verkauf"-Swatches in der Legende: der global letzte
Kauf ist Blau, ältere im Zeitraum liegende Käufe Türkis (`QColor(0, 170,
170)`); der global letzte Verkauf ist Rot, ältere Verkäufe Orange
(`QColor(255, 140, 0)`, bewusst dunkler/roter als das Tiefstwert-Orange, um
Verwechslungen zu vermeiden). "Global letzter Kauf/Verkauf" ist dieselbe
Definition wie bei den Legende-Referenzzeilen (`IModelChart::latestBuy()`/
`latestSale()`) — fällt der global letzte Kauf/Verkauf außerhalb des
angezeigten Zeitraums, erscheinen im Zeitraum liegende ältere Käufe/Verkäufe
trotzdem, nur eben ohne blaue/rote Linie.

- `IModelChart::buyDatesInRange()`/`saleDatesInRange()` liefern alle
  Kauf-/Verkaufsdaten im Bereich `[rangeStart, rangeEnd]`, `ModelChart`
  filtert dafür `BuyRepository::findByShare()`/`SaleRepository::findByShare()`
  clientseitig (keine neue Repository-Methode nötig).
- `PresenterChart::refresh()` baut daraus `QList<ChartReferenceLine>` und
  reicht sie über die neue `IViewChart::setReferenceLines()` an die View.
- `ViewChart::setReferenceLines()` zeichnet jede Linie als eigene
  `QLineSeries` mit zwei Punkten (`(x, yMin)`–`(x, yMax)` der aktuellen
  `m_yAxisPrice`-Range, `Qt::DashLine`, `setPointsVisible(false)`) — ohne
  Preis-Achse (nur "Anteile"/"Gehandelte Anteile" selektiert) werden keine
  Linien gezeichnet, da es keine sinnvolle Y-Referenz gäbe.
- Dieselbe Farb-nach-`addSeries()`-Reihenfolge wie beim Schluss-Kurs-Bugfix
  oben (`m_chart->addSeries(series)` **vor** `series->setPen(...)`).
- Eigene Widget-Verwaltung (`m_referenceLineSeries`) getrennt von den
  Daten-Serien, damit `setReferenceLines()` gezielt nur die Markerlinien
  austauschen kann. Da `setChartData()` aber `m_chart->removeAllSeries()`
  aufruft (löscht *alle* Serien inkl. der Markerlinien), leert
  `setChartData()` die Liste zusätzlich ohne erneutes `delete` — sonst würde
  `setReferenceLines()` beim nächsten Aufruf auf bereits freigegebenen
  Speicher zeigen. `setReferenceLines()` selbst prüft defensiv
  `m_chart->series().contains(s)`, bevor es entfernt/löscht, für den Fall
  eines Aufrufs ohne vorheriges `setChartData()`.

Hover-Tooltip für die Markerlinien (ergänzt 12.07.2026, zweiter Anlauf):
Auf Nessies Vorgabe nachgezogen — jede Kauf-/Verkauf-Markerlinie bekommt
denselben Hover-Mechanismus wie die Daten-Serien, über einen eigenen Handler
`ViewChart::onReferenceLineHovered()` statt `onSeriesHovered()`, da
Markerlinien kein `SeriesKind` haben und Datum/Preis/Stückzahl schon direkt
in der `ChartReferenceLine` stecken (keine Rückrechnung aus den
Achsen-Koordinaten wie bei den Daten-Serien nötig). Tooltip-Text:
"{Kauf/Verkauf}\n{Datum}: {Preis}€\n{Stückzahl} Stk.". Dafür musste
`ChartReferenceInfo` um ein `volume`-Feld erweitert werden (nur von
`buysInRange()`/`salesInRange()` befüllt, `latestBuy()`/`latestSale()` lassen
es bei 0.0 — für die Legende weiterhin nicht gebraucht), und
`IModelChart::buyDatesInRange()`/`saleDatesInRange()` (reine Datumslisten)
wurden durch `buysInRange()`/`salesInRange()` (liefern `ChartReferenceInfo`
mit Datum, Preis **und** Stückzahl) ersetzt.
`ChartReferenceLine` trägt entsprechend zusätzlich `kind`
(`ChartReferenceLineKind::Buy`/`Sale`, fürs Tooltip-Label), `price` und
`volume` — für das reine Zeichnen der Linie selbst weiterhin nur `date` und
`color` relevant, die Linie geht immer über die volle Preis-Achsen-Höhe.

@note **Bugfix Stückzahl-Rundung im Tooltip (ergänzt 02.08.2026, Nessies
Rückmeldung anhand eines Screenshots — "1 Stk." statt der tatsächlichen
Bruchstückzahl):** Sowohl `onReferenceLineHovered()` (Kauf-/Verkauf-
Markerlinien-Tooltip) als auch `onSeriesHovered()` für die Stück-Serien
(`HeldVolume`/`TradedVolume`) formatierten die Stückzahl mit
`QLocale().toString(value, 'f', 0)` — eine bewusste Vereinfachung der ersten
Iteration (siehe oben), die aber Käufe/Verkäufe mit Nachkommastellen (im
restlichen Projekt durchgängig auf 4 Nachkommastellen normiert, siehe
`QDoubleValidator`-Eingabefelder und `formatVolume()` in den Kauf-/Verkaufs-/
Dividenden-Formularen sowie `ViewShareEdit::setCurrentVolume()`) auf ganze
Stück rundete. Beide Stellen formatieren die Stückzahl jetzt konsistent mit
`'f', 4` statt `'f', 0`. Die Min/Max-Zahlenformatierung in der Legende-Box
(`PresenterChart`, weiterhin 0 Nachkommastellen für Anteile-Min/Max) ist
davon nicht betroffen — das bleibt eine separate, bewusst offene
Vereinfachung.

Da `tst_chartform.cpp` bewusst nur `PresenterChart` über ein Fake-View/
Fake-Model-Paar testet (kein echtes `ViewChart`/`QChartView`, siehe oben),
kann die Tooltip-Formatierung dort nicht abgedeckt werden. Stattdessen sind
`onSeriesHovered()` und `onReferenceLineHovered()` seit diesem Bugfix als
`private slots:` deklariert (`ViewChart.h`) — eine reine Testbarkeits-
Maßnahme ohne Verhaltensänderung (die Verbindung selbst läuft weiterhin über
eine Lambda in `setChartData()`/`setReferenceLines()`). Dadurch kann
`tst_mainwindow.cpp` beide Handler direkt per `QMetaObject::invokeMethod()`
aufrufen (gleiches Muster wie `selectShareRow`/`onRefreshShare`) und den
resultierenden `QToolTip::text()` prüfen, ohne ein reales Maus-Hover über
die im headless Testlauf nicht verlässlich vermessbare Chart-Zeichenfläche
zu simulieren. Regressionstests:
`test_onReferenceLineHovered_fractionalVolume_showsFourDecimals` (seit
21.12.2026 `..._showsFiveDecimals`),
`test_onSeriesHovered_heldVolumeSeries_fractionalValue_showsFourDecimals`
(beide `tst_mainwindow.cpp`, über eine direkt konstruierte `ChartPopup`-
Instanz).

@note **Bugfix Hover-Tooltip zeigte interpolierte Werte (ergänzt 19.09.2026,
Nessies Rückmeldung anhand eines Screenshots):** An einer Kursspitze zeigte
der Tooltip "191,0226€", die Legende aber "Max: 190,90" — der Tooltip-Wert
lag also über dem höchsten Schluss-Kurs im Zeitraum. Ursache:
`QXYSeries::hovered()` liefert die Mausposition in Achsenkoordinaten, nicht
den Datenpunkt unter dem Zeiger. Da das Signal mit einigen Pixeln Toleranz um
die Linie auslöst, erschienen leicht verschobene, interpolierte Werte mit
"krummen" Nachkommastellen; das Datum fiel nicht auf, weil es ohnehin auf den
Tag formatiert wird. Derselbe Effekt war am 06.08.2026 bereits im
Depotwert-Chart behoben worden (siehe "Tooltip rastet auf Datenpunkte ein"
unter "PortfolioChartForm-Details"), aber nicht auf `ViewChart` übertragen —
hier stand stattdessen die falsche Annahme in der Doku, Qt liefere immer den
nächsten Datenpunkt.

Fix: neue `public static` Hilfsfunktion `ViewChart::nearestDataPoint(points,
hover)` — binäre Suche (`std::lower_bound`) über die nach Datum aufsteigend
sortierten Serienpunkte, maßgeblich ist nur der X-Abstand, bei exakt gleichem
Abstand gewinnt der spätere Punkt, bei leerer Liste kommt die Hover-Position
unverändert zurück. Die `hovered()`-Lambda in `setChartData()` ruft sie mit
`line->points()` auf und reicht den eingerasteten Punkt an `onSeriesHovered()`
weiter; der Slot selbst ist unverändert. Die Legende war nie betroffen.
Regressionstests: `test_nearestDataPoint_boundaryCases` (Grenzfälle mit
festen Eingaben) und `test_seriesHovered_offsetAbovePeak_tooltipShowsActualClosingPrice`
(End-to-End über das echte `QLineSeries::hovered()`-Signal), beide
`tst_mainwindow.cpp`.

@note Noch am selben Tag (v1.22.2) wurde die Suche mit der eigenen Kopie aus
`ViewPortfolioChart` in `ChartPointSearch` zusammengeführt (siehe
"Nächster-Datenpunkt-Suche liegt in beiden Charts doppelt vor" unter
"Erledigt / Archiv"). `ViewChart::nearestDataPoint()` ist dabei entfallen,
die Lambda ruft jetzt `ChartPointSearch::nearestIndex()` auf;
`test_nearestDataPoint_boundaryCases` ist in `tests/utils/tst_chartpointsearch.cpp`
aufgegangen. Das Verhalten ist unverändert.

Bewusste Vereinfachungen dieser ersten Iteration (auf Wunsch bei
Bedarf später verfeinerbar):
- Zahlenformatierung in der Legende durchgängig mit 2 (Preis/Anteile) bzw.
  0 Nachkommastellen (Anteile-Min/Max), nicht exakt wie im C#-Screenshot
  (dort teils 1 Nachkommastelle).
- Legende-Titeltext für "Letzter Kauf"/"Letzter Verkauf" ist in der
  Swatch-Farbe (Blau/Rot) statt wie im Referenz-Screenshot grün.
- Keine eigenen Legende-Einträge für "ältere Käufe"/"ältere Verkäufe"
  (Türkis/Orange) — nur die Linien selbst im Chart, die Legende zeigt
  weiterhin nur den jeweils letzten Kauf/Verkauf.

Tests (`tst_chartform`): Fake-View/Fake-Model-Paar (analog
`tst_sharedetailsform`) — kein `QWidget`, keine Qt-Charts-Instanziierung,
keine Datenbank. Deckt ab: leerer/gefüllter Initialzustand, Default-Selektion
(nur Schluss-Kurs), Zeitraum-Berechnung für Tag-/Monat-Intervall,
Anteile-Serie inkl. eigener Achse, gehandelte Anteile (Börsenvolumen)
inkl. eigener dritter Achse (unterschiedlich von Anteile), "keine Serie ausgewählt"-Leerzustand,
Min/Max- sowie Letzter-Kauf/Verkauf-Legendenzeilen (inkl. Fehlen bei
fehlenden Käufen/Verkäufen), und dass `onControlsChanged()` vor dem ersten
`loadAndDisplay()` keinen Effekt hat.

Mausrad-Steuerung der "Anzahl" (ergänzt 12.07.2026 auf Nessies Vorgabe,
portiert vom C#-Referenz-Verhalten): In der C#-Referenz lässt sich der
Zeitraum sowohl über das "Anzahl"-Feld selbst als auch per Mausrad direkt im
Chart ändern. Beide Wege sind über `ViewChart::eventFilter()` auf dieselbe
Logik zurückgeführt:

- `m_countSpin`: `QAbstractSpinBox::wheelEvent()` ignoriert Mausrad-
  Events ohne Fokus — der Event-Filter fängt sie stattdessen direkt ab, damit
  Scrollen auch ohne vorherigen Klick funktioniert.
- `m_chartView->viewport()`, nicht `m_chartView` selbst: `QChartView`
  (als `QGraphicsView`-Ableitung) leitet Mausrad-Events intern an seinen
  Viewport weiter — ein Filter direkt auf dem `QChartView`-Objekt würde sie
  nie sehen. Der Viewport deckt exakt die Zeichenfläche ab (nicht Legende/
  Selektion daneben), erfüllt also von selbst Nessies Vorgabe "nur über der
  Zeichenfläche".

`ViewChart::applyWheelStep()` rechnet `QWheelEvent::angleDelta()` mit der
gleichen Formel wie Qt intern (`angleDelta().y() / 8 / 15`) in "Rasten" um
und ruft `m_countSpin->stepBy(numSteps)` — Rad nach oben = Anzahl erhöhen.
Das löst automatisch die bereits bestehende `valueChanged()`-Verbindung zu
`m_presenter.onControlsChanged()` aus, ein separater Refresh-Aufruf war nicht
nötig. Regressionstest: `test_chartWheel_overCountSpinAndChartView_
changesIntervalCountAndRefreshes` (`tst_mainwindow.cpp`, siehe TESTING.md).

Obergrenze für "Anzahl" (ergänzt 12.07.2026 auf Nessies Vorgabe): Ohne
Begrenzung ließ sich "Anzahl" beliebig weit über den Punkt hinaus erhöhen, an
dem der älteste vorhandene Tageswert bereits im Fenster lag — jede weitere
Vergrößerung zeigte exakt dieselben Daten, ohne dass das für den Nutzer
erkennbar war. Die Begrenzung sitzt komplett im `PresenterChart` (Business-
Logik), nicht im `ViewChart` — reine MVP-Trennung, die View bleibt dumm.

- `DailyValuesRepository::earliestDate()` (Gegenstück zu `latestDate()`,
  `MIN(date)`) → `IModelChart::earliestDailyValueDate()` →
  `ModelChart::earliestDailyValueDate()` reichen das durch.
- `PresenterChart::computeMaxIntervalCount(rangeEnd, unit, earliestDate)`
  berechnet bei jedem `refresh()` die kleinste "Anzahl", für die das Fenster
  den ältesten Wert erstmals vollständig einschließt (`rangeStart(count) <=
  earliestDate`). Kein geschlossener Ausdruck für Monat/Jahr möglich
  (unterschiedliche Monatslängen — `addMonths()` clamped den Tag, z. B. 31.01.
  minus 1 Monat = 28./29.02.), daher eine einfache Schleife über
  `computeRangeStart()` statt einer Formel — robust für alle vier
  `IntervalUnit`-Werte, ohne Sonderfälle. Die Schleife terminiert dabei immer
  von selbst (`computeRangeStart()` bewegt sich bei steigendem `count`
  monoton rückwärts), eine Obergrenze dient nur der Absicherung, nicht der
  Korrektheit.

  @note **Bugfix 12.07.2026 (Nessies Rückmeldung: "nicht alle Werte werden
  angezeigt, wenn ich den Zeitraum größer mache"):** Die Schleife prüfte
  ursprünglich `rangeStart(count + 1)` statt `rangeStart(count)` — ein
  Off-by-one. Bei Intervallen, deren Schrittweite den ältesten Wert nicht
  exakt trifft (v. a. Interval=Monat/Jahr, wo `addMonths()`/`addYears()`
  selten exakt auf das Datum des ältesten Tageswerts fällt), blieb "Anzahl"
  dadurch systematisch einen Schritt zu klein — genau das Fenster, das den
  ältesten Wert korrekt eingeschlossen hätte, war über die Spinbox nie
  erreichbar, die entsprechenden Datenpunkte blieben dauerhaft unsichtbar.
  Bei Interval=Tag fiel der Fehler nicht auf: dort verschiebt jede Stufe
  exakt einen Tag, sodass die Fenstergrenze fast immer exakt auf einen
  vorhandenen Tageswert trifft und der Off-by-one keine sichtbare Wirkung
  hatte (Zufall der bisherigen Testdaten, nicht Beweis der Korrektheit).

  @note **Zweiter Bugfix 12.07.2026 (Nessies Rückmeldung: "beim Intervall
  Tag ist maximal 999 möglich"):** Die Schleife war ursprünglich zusätzlich
  auf eine feste Konstante `kIntervalCountCeiling = 999` gedeckelt, gedacht
  als reine Sicherheitsbremse gegen eine theoretisch endlose Schleife (siehe
  oben: die Schleife terminiert an sich immer von selbst). Für
  Interval=Woche/Monat/Jahr war das großzügig genug (999 Jahre/Monate/Wochen
  sind absurd viel Historie), für Interval=Tag aber eine echte, spürbare
  Grenze: 999 Tage sind nur ~2,7 Jahre, deutlich weniger als real vorhandene
  Kurshistorien (das eigene Allianz-SE-Referenzportfolio allein umfasst
  bereits 2016–2026, ~3843 Tage). Ersetzt durch `std::min(earliestDate.
  daysTo(rangeEnd), kAbsoluteSafetyCeiling)`: die tatsächliche Tagesspanne
  zur ältesten Kurshistorie ist für Interval=Tag die exakt richtige Grenze,
  für Woche/Monat/Jahr automatisch großzügig genug (jede dortige Stufe ist
  mindestens so groß wie ein Tag) — skaliert von selbst mit der tatsächlich
  vorhandenen Historie, ohne erneute Magic Number. `kAbsoluteSafetyCeiling =
  1000000` bleibt zusätzlich als reine Notbremse gegen korrupte Datumsdaten
  (z. B. ein kaputtes Datum wie Jahr 1) bestehen — auf Nessies ausdrücklichen
  Wunsch, obwohl die Schleife dafür rechnerisch nicht nötig wäre (auch
  Millionen einfacher `QDate`-Berechnungen sind in Millisekunden erledigt).
- `IViewChart::setMaxIntervalCount(int)` reicht das Ergebnis an die View
  durch. `ViewChart::setMaxIntervalCount()` ruft `m_countSpin->setMaximum()`
  auf (Signal geblockt — verhindert einen rekursiven `onControlsChanged()`-
  Aufruf, falls der aktuelle Wert dabei automatisch heruntergeklemmt wird).
  Das wirkt automatisch auf **alle** Eingabewege — Pfeiltasten, Tippen und
  die oben beschriebene Mausrad-Steuerung —, da Qt `QSpinBox` intern immer
  an `maximum()` clamped.
- Zusätzlich presenter-seitig geklemmt: `refresh()` begrenzt die
  tatsächlich für die Datenabfrage verwendete Anzahl selbst per
  `std::min(maxCount, ...)`, unabhängig davon, ob die View den Wert schon
  korrekt heruntergeklemmt hat. Macht die Presenter-Logik durch Fakes
  eigenständig testbar (`FakeViewChart` in `tst_chartform.cpp` klemmt
  bewusst NICHT automatisch, siehe TESTING.md) und robust gegen künftige
  View-Implementierungen, die das UI-seitige Clamping anders lösen.

Regressionstests: `test_refresh_setsMaxIntervalCount_basedOnEarliestDailyValue`,
`test_refresh_intervalCountBeyondMax_clampsQueryToEarliestDate`,
`test_refresh_singleValueAtRangeEnd_maxIntervalCountStaysAtOne`,
`test_onControlsChanged_countAboveMax_clampsEffectiveQueryRange`,
`test_refresh_monthIntervalNotLandingOnEarliestDate_maxIntervalCountStillReachesIt`,
`test_refresh_weekIntervalNotLandingOnEarliestDate_maxIntervalCountStillReachesIt`,
`test_refresh_yearIntervalNotLandingOnEarliestDate_maxIntervalCountStillReachesIt`,
`test_refresh_monthIntervalLandingExactlyOnEarliestDate_maxIntervalCountDoesNotOvershoot`,
`test_refresh_dayIntervalWithLongHistory_maxIntervalCountExceedsOldFixedCeiling`,
`test_refresh_corruptEarliestDate_maxIntervalCountClampedByAbsoluteSafetyCeiling`
(alle `tst_chartform.cpp`), sowie `test_earliestDate`
(`tst_dailyvaluesrepository.cpp`) — siehe TESTING.md.


#### Bezugskurs bleibt der Schlusskurs (entschieden 30.10.2026)

Die Portfolio-Charts bewerten seit 30.10.2026 am rechten Rand mit dem
aktuellen Kurs (siehe "PortfolioChartForm-Details", "Aktueller Kurs am
rechten Rand"). Für den Aktien-Chart hat Nessie das am 30.10.2026 bewusst
abgelehnt — sowohl für den Bezugskurs von "Letzter Kauf" und "Letzter
Verkauf" in der Legende als auch für die Kurve selbst:

- Die Kurve zeigt wahlweise Eröffnung, Hoch, Tief und Schluss. Ein
  aktueller Kurs ist nur ein einzelner Wert und hätte für die übrigen Linien
  keinen Tageswert.
- Die Legende soll zur gezeichneten Kurve passen. Rechnete nur sie mit dem
  aktuellen Kurs, stimmten Legende und Kurve nicht mehr überein.

Bezugskurs bleibt deshalb `PresenterChart::currentClosingPrice()`, der
jüngste Schlusskurs. Dass die Legende damit leicht von der Spalte "Aktuelle
Entwicklung" der Tabellen abweichen kann, ist bekannt und akzeptiert.

#### Vertikale Cursorlinie im Aktien-Chart (ergänzt 17.10.2026, v1.25.0)

Nessies Wunsch: eine vertikale Linie an der Mausposition, die den zugehörigen
Datenpunkt markiert. Festgelegt am 17.10.2026:

- nur im Aktien-Chart (`ViewChart`, damit auch im Rechtsklick-Popup
  `ChartPopup`), nicht im Depotwert-Chart
- die Linie springt von Datenpunkt zu Datenpunkt, statt frei der Maus zu folgen
- keine zusätzliche Punktmarkierung, keine horizontale Linie
- der Tooltip erscheint, sobald die Maus irgendwo in der Zeichenfläche steht,
  nicht mehr nur knapp an einer Kurve
- Linie magenta, gestrichelt, 1 px. Türkis war zuerst gewünscht, wurde aber
  verworfen: die Markerlinien älterer Käufe sind bereits türkis gestrichelt
  (`kOlderBuyColor`), "Gehandelte Anteile" hat fast denselben Ton

Umsetzung: Die Linie ist ein `QGraphicsLineItem` als Kind von `m_chart`, kein
weiteres `QLineSeries`. Eine Serie bei jeder Mausbewegung umzubauen würde
flackern und könnte die Achsenskalierung beeinflussen; als Kind von `m_chart`
liegen die Koordinaten des Items im selben System wie `plotArea()` und
`mapToPosition()`. Der Stift ist kosmetisch (immer 1 Bildschirmpixel), der
Z-Wert liegt über allen Serien. `removeAllSeries()` lässt das Item unberührt.

Ablauf: Der bestehende `eventFilter()` auf `m_chartView->viewport()` (bisher
nur Mausrad) reagiert zusätzlich auf `MouseMove` und `Leave`. Bei `MouseMove`
wird die Mausposition über `mapToScene()`/`mapFromScene()` in Chart-
Koordinaten umgerechnet; außerhalb von `plotArea()` wird ausgeblendet,
innerhalb ruft der Filter `onCrosshairMoved(x)` mit der X-Koordinate in
Millisekunden auf. Das Ereignis wird nicht konsumiert, weil `QGraphicsView`
es weiterhin für die Hover-Erkennung der Kauf-/Verkauf-Markerlinien braucht.

`onCrosshairMoved()` rastet per `ChartPointSearch::nearestIndex()` auf den
nächsten Datenpunkt der ersten Daten-Serie ein (alle Serien teilen sich
dieselbe Datumsliste), setzt die Linie über die volle Höhe von `plotArea()`
an `mapToPosition(...).x()` und zeigt den Tooltip: Datum in der ersten Zeile,
darunter je sichtbarer Serie "{Serie}: {Wert}". Kurse und Stückzahlen
behalten ihre bisherige Formatierung (vier Nachkommastellen, Kurse mit "€").
Je Serie wird mit dem eingerasteten Datum erneut gesucht und nur ein exakter
Datumstreffer angezeigt, damit nie ein Wert eines anderen Tages erscheint.

Die Daten-Serien merkt sich `ViewChart` jetzt in `m_dataSeries` (Art plus
Serienzeiger); `setChartData()` leert die Liste zusammen mit
`removeAllSeries()`. Die bisherigen `QLineSeries::hovered()`-Verbindungen der
Daten-Serien und der Slot `onSeriesHovered()` sind entfallen.

Zusammenspiel mit den Markerlinien: Deren Tooltip (`onReferenceLineHovered()`)
bleibt stehen, solange die Maus auf einer Markerlinie ist. Der Slot merkt sich
das in `m_referenceLineHovered`, `onCrosshairMoved()` bewegt dann nur die
Linie. `setChartData()` und `setReferenceLines()` setzen das Merkmal zurück,
weil eine gelöschte Markerlinie kein `hovered(false)` mehr meldet.

Ausgeblendet werden Linie und Tooltip bei `Leave` des Viewports, außerhalb
der Zeichenfläche, bei neuen Chart-Daten (z. B. nach Mausrad-Änderung der
Anzahl), beim Leerhinweis und bei `QChart::plotAreaChanged` (Größenänderung).
Die nächste Mausbewegung setzt sie neu. Ist die Zeichenfläche noch nicht
vermessen (`plotArea()` leer), erscheint nur der Tooltip.

Regressionstests (alle `tst_mainwindow.cpp`, siehe TESTING.md):
`test_onCrosshairMoved_betweenPoints_tooltipShowsActualClosingPrice`,
`test_onCrosshairMoved_tradedVolumeSeries_fractionalValue_showsFiveDecimals`
(bis 21.12.2026 `..._showsFourDecimals`),
`test_onCrosshairMoved_cursorLineSnapsToDataPointAndSpansPlotArea`,
`test_onCrosshairMoved_referenceLineHovered_keepsMarkerTooltip`. Sie ersetzen
`test_onSeriesHovered_heldVolumeSeries_fractionalValue_showsFourDecimals` und
`test_seriesHovered_offsetAbovePeak_tooltipShowsActualClosingPrice`.

---

### ChartPopup — Rechtsklick-Popup-Chart (implementiert 31.07.2026)

Rahmenloses Popup-Fenster (`forms/ChartForm/ChartPopup.h/.cpp`), das nur
Überschrift + Graph + Legende zeigt — portiert vom C#-Referenz-Popup
`FrmChart`. Öffnet sich per einfachem Rechtsklick auf eine Portfolio-Zeile
in `MainWindow` (`m_finalValueTable`/`m_marketValueTable`), unabhängig von
einer eventuell bereits geöffneten `ShareDetailsForm`. Kein eigenes
MVP-Presenter/Model nötig: `ChartPopup` bettet lediglich eine eigenständige
`ViewChart`-Instanz ein — `ViewChart` bringt bereits ihre eigene
`ModelChart`-/`PresenterChart`-Instanz mit (siehe "ChartForm-Details" oben).

#### ViewChart: Compact-Modus

`ViewChart` bekommt einen neuen optionalen Konstruktor-Parameter
`bool compact = false`. Im Compact-Modus wird die "Selektion:"-Box
(Serien-Checkboxen + Start-Datum/Interval/Anzahl-Formular — technisch eine
einzige `QGroupBox`, siehe `ViewChart::setupSelektionBox()`) zwar wie gewohnt
angelegt, aber nicht ins sichtbare Layout gehängt (`hide()` + `setParent
(this)` statt `rightLayout->addWidget(...)`) — sichtbar bleibt nur die
"Legende"-Box. Dadurch bleiben alle `IViewChart`-Getter sowie die
bestehende Mausrad-Steuerung auf `m_countSpin` (`eventFilter()`/
`applyWheelStep()`, siehe "ChartForm-Details" oben) unverändert
funktionsfähig — Nessies Vorgabe "Mausrad ändert das Intervall" ist damit im
Popup ohne jede Zusatzlogik erfüllt, exakt wie im C#-Referenzverhalten
(`OnChartDailyValues_MouseWheel` in `FrmChart`). Da im Compact-Modus ohnehin
nur die Default-Checkbox (`ClosingPrice`) angehakt ist und nie umgeschaltet
werden kann, zeigt der Chart wie in der C#-Referenz immer nur die
Schluss-Kurs-Serie (+ Kauf-/Verkauf-Markerlinien) — die C#-Referenz baut die
Popup-Grafik ohnehin komplett unabhängig von etwaigen Checkbox-Zuständen.
Die rechte Panel-Breite ist im Compact-Modus schmaler (260px statt 380px),
da nur noch die Legende Platz braucht.

Zusätzlich bekommt `ViewChart` einen rein View-internen Getter
`rangeInfo() const` (kein Teil von `IViewChart`), der den zuletzt per
`setRangeInfo()` gesetzten Text zurückgibt. Grund: `PresenterChart::
loadAndDisplay()` läuft bereits synchron im `ViewChart`-Konstruktor und
feuert `titleInfoChanged()` dabei ein erstes Mal — bevor sich `ChartPopup`
(das `ViewChart` erst nach dessen vollständiger Konstruktion erzeugt und
verbindet) überhaupt verbinden kann. `rangeInfo()` erlaubt `ChartPopup`,
diesen initialen Wert direkt im Anschluss nachträglich abzugreifen, statt
ihn zu verpassen (siehe "ChartPopup" unten).

#### ChartPopup

- Konstruktor nimmt neben der `shareGuid` auch den Aktiennamen entgegen
  (`ChartPopup(shareGuid, shareName, parent)`) — `MainWindow` liest ihn
  direkt aus der Name-Spalte der Portfolio-Zeile (Index 2, bei
  `FinalValueColumn` UND `MarketValueColumn` identisch), statt ihn per
  Repository nachzuschlagen.
- **Überschrift** (ergänzt 31.07.2026, Nessies Rückmeldung "Was auch fehlt
  ist die Überschrift mit Informationen!"): zentriertes `QLabel`
  (`chartPopupHeader`) oberhalb des Charts zeigt `<b>Aktienname</b>` +
  "Zeitraum: ... / Entwicklung: ..." — Pendant zum C#-Referenz-Chart-Titel
  (`FrmChart.Title`, dort direkt auf das WinForms-Chart-Steuerelement
  gezeichnet, hier ein eigenes Qt-Label, da `QChart` keinen vergleichbar
  einfachen mehrzeiligen Titel unterstützt). Der Zeitraum-Teil kommt über
  `ViewChart::titleInfoChanged()`; der initiale Wert wird direkt nach dem
  Verbinden einmalig über `ViewChart::rangeInfo()` nachgeholt (siehe oben) —
  spätere Änderungen (z. B. durch Mausrad-Zoom) aktualisieren die
  Überschrift automatisch über dasselbe Signal.
- Fensterflags: `Qt::Tool | Qt::FramelessWindowHint` — kein Rahmen, keine
  Taskbar-Präsenz. `Qt::WA_DeleteOnClose` gesetzt: `MainWindow` erzeugt das
  Popup per `new ChartPopup(...)` ohne Owner und muss sich um dessen
  Zerstörung nicht weiter kümmern.
- `leaveEvent()` schließt das Fenster automatisch, sobald die Maus den
  Fensterbereich verlässt — Pendant zu
  `OnChartDailyValues_MouseLeave`/`OnLblNoDataMessage_MouseLeave` in der
  C#-Referenz (dort an zwei einzelne Kind-Widgets gebunden; hier genügt ein
  einziger Handler auf dem Popup-Fenster selbst, da es außer Überschrift und
  `ViewChart`-Instanz keine weiteren Geschwister-Widgets enthält).
  **Spurious-Leave-Fix (ergänzt 31.07.2026, Nessies Rückmeldung "Dialog geht
  zu, auch wenn die Maus noch auf dem Dialog ist"):** `QChartView`
  (`QGraphicsView`) hat einen eigenen Viewport, an dessen inneren
  Widget-Grenzen Qt gelegentlich ein Leave auf `ChartPopup` selbst auslöst,
  obwohl die Maus tatsächlich noch innerhalb des Popups steht — ein
  bekannter Qt-Effekt bei `QGraphicsView`-Kindwidgets. `leaveEvent()` prüft
  deshalb zusätzlich `QCursor::pos()` gegen die eigene Bildschirmgeometrie
  (`QRect(mapToGlobal(QPoint(0,0)), size())`) und schließt nur, wenn die
  Maus tatsächlich außerhalb liegt — ein falsches Leave wird ignoriert.
  Bewusst **nicht** automatisiert getestet (siehe TESTING.md): eine
  verlässliche Prüfung bräuchte eine echte, plattformabhängige
  Cursor-Bewegungssimulation, die in einer Offscreen-Testumgebung nicht
  robust nachstellbar ist.
- `showAt(globalPos)` positioniert das Popup so, dass sein oberer linker
  Rand an `globalPos` liegt, geklemmt an die verfügbare Geometrie des
  Bildschirms unter dem Cursor (`QGuiApplication::screenAt()`) — verhindert
  ein Abschneiden am rechten/unteren Bildschirmrand bei einem Rechtsklick
  nahe der Kante.
- Standardgröße ist ein kompaktes Fenstermaß (`kPopupWidth`/`kPopupHeight`
  in `ChartPopup.cpp`, letzteres seit der Überschrift um 40px erhöht).
  `MainWindow::onPortfolioRowRightClicked()` überschreibt Breite und
  horizontale Position jedoch vor `showAt()` (siehe "MainWindow-Verdrahtung"
  unten) — die Höhe bleibt beim kompakten Standardmaß.

#### MainWindow-Verdrahtung

`m_finalValueTable`/`m_marketValueTable` bekommen
`setContextMenuPolicy(Qt::CustomContextMenu)` — bewusst zweckentfremdet, um
Rechtsklicks direkt abzufangen, ohne ein natives Kontextmenü zu zeigen.
Beide Tabellen sind über `customContextMenuRequested()` mit dem neuen Slot
`MainWindow::onPortfolioRowRightClicked(const QPoint&)` verbunden — Pendant
zu `onPortfolioRowDoubleClicked()`, aber:

- GUID-Ermittlung über `table->itemAt(pos)` statt eines direkt gelieferten
  `QTableWidgetItem*` (die auslösende Tabelle liefert `sender()`, da
  `customContextMenuRequested()` anders als `itemDoubleClicked()` keine
  Tabellenreferenz mitliefert).
- Keine `hasValidShare()`-Prüfung: eine leere/unbekannte GUID führt in
  `ChartPopup`/`PresenterChart` lediglich zum bestehenden
  "keine Kursdaten"-Leerzustand (`showEmptyChart()`), keinen modalen
  Fehlerdialog wie bei `ViewShareDetails` — der frühe Return bei leerer GUID
  ist daher nur eine Abkürzung, kein Fehlerfall.
- **Breite/Position** (überarbeitet 31.07.2026, mehrere Rückmeldungen: erst
  "etwas kleiner als das Hauptfenster ... Links und rechts 5px", dann
  "nochmals um 50 px" schmäler, zuletzt "horizontal zentriert ... Du kannst
  hier 'Hauptfensterbreite − 50px' einsetzen, also auf jeder Seite 25px
  schmäler"): Popup-Breite = Hauptfensterbreite − 50px, mindestens 200px
  (`qMax(200, ...)` als Sicherheitsnetz gegen ein sehr schmales
  Hauptfenster). Horizontal **zentriert** zum Hauptfenster ausgerichtet
  (nicht mehr linksbündig) — bei dieser Breite gleichbedeutend mit 25px
  Rand auf jeder Seite, daher die vereinfachte Formel gegenüber der
  vorherigen 2×5px+50px-Rechnung. Nur die vertikale Position folgt weiterhin
  dem Rechtsklick-Punkt (`table->viewport()->mapToGlobal(pos)` liefert die
  Y-Koordinate); die X-Koordinate kommt aus der Mittelpunkt-Berechnung
  relativ zum Hauptfenster (`mapToGlobal(QPoint(width()/2, 0))`).

---


### MainWindow-Details

Das MainWindow ist die zentrale Anwendungsschicht. Es verwaltet Portfolio-Datei,
Toolbar-Aktionen und die zwei Aktienlisten (Depotwert- und Marktwert-Tabelle).

#### Portfolio-Grid (Aktienübersicht)

Zwei `QTabWidget`-Tabs, jeder mit einer Haupttabelle und einer Footer-Tabelle
(3 Summenzeilen). Die Spalten werden über `TwoLineDelegate` mit zwei Textzeilen
pro Zelle gerendert.

Depotwert-Tab (`m_finalValueTable`):

| Spalte | Inhalt oben | Inhalt unten |
| ------ | ----------- | ------------ |
| Icon | Update-Status-Icon | — |
| WKN | WKN-String | — |
| Name | Aktienname | — |
| Anteile | Netto-Volumen | — |
| Kosten / Dividenden | `totalBrokerage` € (oben, abzüglich Rabatt) | `totalDividend` € (unten) |
| Preis | `curPrice` | `prevDayPrice` |
| (Chart-Icon) | Entwicklungs-Pfeil | — |
| Vortag | Δ€ | Δ% |
| Aktuelle Entwicklung | `profitLossFinal` € | `profitLossPctFinal` % |
| Einzahlung / Marktwert | `purchaseValueFinal` € | `curValue` € |
| (Chart-Icon) | Kpl. Entwicklungs-Pfeil | — |
| Komplette Entwicklung | `completeProfitLoss` € | `completeProfitPct` % |
| Kpl. Einzahlung / Kpl. Marktwert | `completePurchase` € | `completeCurValue` € |

Marktwert-Tab (`m_marketValueTable`) — ohne Kosten/Dividenden; Werte durchgängig
brokeragefrei. Die Komplett-Spalten sind in sich konsistent
(`Kpl. Entwicklung = Kpl. Marktwert − Kpl. Einzahlung`):

| Spalte | Inhalt oben | Inhalt unten |
| ------ | ----------- | ------------ |
| Icon | Update-Status-Icon | — |
| WKN | WKN-String | — |
| Name | Aktienname | — |
| Anteile | Netto-Volumen | — |
| Preis | `curPrice` | `prevDayPrice` |
| (Chart-Icon) | Entwicklungs-Pfeil | — |
| Vortag | Δ€ | Δ% |
| Aktuelle Entwicklung | `profitLoss` € | `profitLossPct` % |
| Einzahlung / Marktwert | `purchaseValue` € | `curValue` € |
| (Chart-Icon) | Kpl. Entwicklungs-Pfeil | — |
| Komplette Entwicklung | `completeProfitLossMarket` € | `completeProfitPctMarket` % |
| Kpl. Einzahlung / Kpl. Marktwert | `completePurchaseMarket` € | `completeCurValueMarket` € |

#### Portfolio-Label — "Letzte Aktualisierung" (Feature 21.07.2026)

`m_portfolioLabel` ("Portfolio-Übersicht ( Einträge: X ) / Letzte
Aktualisierung: Y") zeigte den Zeitstempel-Teil dauerhaft als "-" —
`updatePortfolioLabel()` wurde nie mit einem echten Wert für `lastUpdate`
aufgerufen, obwohl der Parameter dafür bereits vorgesehen war.

Statt eines separaten Persistenz-Mechanismus (z.B. eigene Meta-Tabelle) wird
der bereits vorhandene `shares.last_internet_update`-Wert wiederverwendet:

- `ShareRepository::maxLastInternetUpdate()` liefert per SQL `MAX()` das
  Maximum über alle Aktien. ISO-8601-Strings (`yyyy-MM-ddTHH:mm:ss`) sortieren
  lexikographisch korrekt, eine Konvertierung nach `QDateTime` ist dafür nicht
  nötig. Aktien, deren `last_internet_update` `NULL` oder leer ist (noch nie
  aktualisiert), werden per `WHERE`-Klausel ausgeschlossen, damit eine einzelne
  nie aktualisierte Aktie das Ergebnis nicht auf einen leeren String zieht.
- `MainWindow::formatLastPortfolioUpdate()` ruft `maxLastInternetUpdate()` auf
  und formatiert das Ergebnis mit der App-Locale (`QLocale::ShortFormat`) —
  gleiche Konvention wie `formatDateTime()` in `PresenterShareDetails`. Liefert
  `maxLastInternetUpdate()` einen leeren String (Portfolio leer oder noch nie
  aktualisiert), wird `"-"` zurückgegeben.
- Aufrufstellen: `populatePortfolioTables()` (Laden/Neustart derselben
  Portfolio-Datei) sowie `onRefreshShareFinished()` (live während "Alle
  aktualisieren" — siehe "Methode onRefreshShareFinished()" unten), jeweils
  über `updatePortfolioLabel(entryCount, formatLastPortfolioUpdate())`.

Voraussetzung für ein korrektes `MAX()` über alle `ShareUpdateType`-Varianten:
`onDailyValuesUpdated()` musste um einen `updateLastInternetUpdate()`-Aufruf
ergänzt werden, da bis dahin nur `onMarketValuesUpdated()` diesen Wert
schrieb — siehe @note bei "Callback onDailyValuesUpdated()" oben.

#### Fenstertitel — Version statt Dateiname (Bugfix + Feature, 01.08.2026)

Zwei zusammenhängende Änderungen an `setWindowTitle()`, auf Nessies Vorgabe:

- **Bugfix:** `MainWindow::updateWindowTitle(portfolioPath)` hängte bislang
  zusätzlich den Dateinamen des geöffneten Portfolios an den Fenstertitel
  an ("Share Portfolio Manager - portfolio.db"). Das war redundant zur
  bereits vorhandenen, live aktualisierten Anzeige des vollen Pfads unten
  rechts in der Statusleiste (`updateStatusBarPortfolio()`, siehe
  `m_portfolioPathLabel`). Die Methode `updateWindowTitle()` wurde
  vollständig entfernt; ihre drei Aufrufer (`onNewPortfolio()`,
  `onOpenPortfolio()`, `onSaveAsPortfolio()`) rufen jetzt direkt
  `updateStatusBarPortfolio(filePath)` auf — der einzig verbliebene Teil
  ihrer bisherigen Aufgabe.
- **Feature:** Der Fenstertitel zeigt stattdessen die aktuelle
  Applikationsversion: "Share Portfolio Manager (Version X.Y.Z)". Neue
  private Hilfsmethode `MainWindow::baseWindowTitle()` liest die Version
  über `QCoreApplication::applicationVersion()` — dieselbe App-weite
  Quelle, die `AboutForm` bereits verwendet (siehe Abschnitt
  "Versionierung" oben), damit kein zweiter Ort für den Versionsbump
  entsteht und kein zusätzlicher `Version.h`-Include in `MainWindow.cpp`
  nötig ist.

`baseWindowTitle()` wird sowohl in `initialize()` (Titel beim Start) als
auch — vor der Entfernung — in `updateWindowTitle()` verwendet; da Letztere
komplett entfällt, ist `initialize()` inzwischen die einzige Aufrufstelle.
Der Titel ändert sich damit nach dem Start nicht mehr automatisch mit
geöffnetem/gewechseltem Portfolio — beabsichtigt, siehe Bugfix oben.

Testabdeckung: `test_construction_windowTitleContainsVersion` in
`tst_mainwindow.cpp` prüft per `QRegularExpression` auf ein `(Version
X.Y.Z)`-Muster im Titel, statt den literalen `SPM_VERSION_STRING` zu
vergleichen — bleibt damit bei künftigen Versionsbumps unverändert grün.
Damit die Prüfung eine echte Versionsnummer sieht (nicht nur einen leeren
String), setzt `tst_mainwindow.cpp`s eigene `main()` jetzt ebenfalls
`app.setApplicationVersion(QStringLiteral(SPM_VERSION_STRING))`, analog zu
`main.cpp` — dafür ergänzt `tests/forms/CMakeLists.txt` bei
`target_include_directories(tst_mainwindow)` den Pfad
`${CMAKE_BINARY_DIR}/app`, wo `Version.h` von CMake generiert wird. Der
zuvor vorhandene, aber bereits vor diesem Feature bedeutungslose Test
`test_updateWindowTitle_showsFileName` (konstruierte nur ein `MainWindow`
und prüfte `startsWith("Share Portfolio Manager")`, ohne
`updateWindowTitle()` je aufzurufen) wurde ersatzlos entfernt.

#### Footer-Tabelle (Summenzeilen)

Jeder Tab hat unter der Haupttabelle eine eigene 3-zeilige Footer-Tabelle. Der
Marktwert-Footer (`m_marketValueFooter`) zeigt:

| Zeile | Beschriftung | Werte |
| ----- | ------------ | ----- |
| 0 | Einzahlung (gesamt) | `mPurchase` (Einzahlung/Marktwert), `mcPurchase` (Kpl. Einzahlung) — einzeilig |
| 1 | Entwicklung (gesamt) | `mProfit`/`mProfitPct` (Aktuelle Entwicklung), Entwicklungs-Icon (CompleteChart), `mcProfit`/`mcProfitPct` (Komplette Entwicklung) |
| 2 | Aktueller Depotstand | `mMarketValue` (Einzahlung/Marktwert), `mcCurValue` (Kpl. Einzahlung/Kpl. Marktwert) — einzeilig |

Totale liefern `portfolioTotalsMarket` (laufende Spalten) und
`portfolioCompleteTotalsMarket` (Kpl.-Spalten).

Der Depotwert-Footer (`m_finalValueFooter`) ist analog aufgebaut, weicht aber
wegen der zusaetzlichen Spalte Kosten / Dividenden im Label-Layout ab:

| Zeile | Beschriftung | Werte |
| ----- | ------------ | ----- |
| 0 | Einzahlung (gesamt) | `tPurchase` (Einzahlung/Marktwert), `cPurchase` (Kpl. Einzahlung) — einzeilig |
| 1 | Entwicklung (gesamt) | Label "Kosten (ges.)" / "Dividenden (ges.)" und 2-zeiliger Wert `tBrokerage`/`tDividend` in der Spalte Kosten / Dividenden; `tProfit`/`tProfitPct` (Aktuelle Entwicklung), Entwicklungs-Icon (CompleteChart), `cProfit`/`cProfitPct` (Komplette Entwicklung) |
| 2 | Aktueller Depotstand | `tCurValue` (Einzahlung/Marktwert), `cCurValue` (Kpl. Einzahlung/Kpl. Marktwert) — einzeilig |

Totale liefert `portfolioTotalsFinal`; `tBrokerage` und `tDividend` werden als
Summe von `totalBrokerage` bzw. `totalDividend` ueber alle Aktien gebildet.

Abweichungen zum Marktwert-Footer (bedingt durch die Spalte Kosten / Dividenden):

- Die Zeilenbeschriftung spannt per `setSpan(row, Price, 1, 3)` nur Preis +
  (Chart-)Icon + Vortag (rechtsbuendig, endet an Vortag). Die Spalte Kosten /
  Dividenden links davon bleibt frei fuer ihren eigenen Wert.
- In der Entwicklungs-Zeile steht links der Kosten / Dividenden-Spalte das
  2-zeilige Label per `setSpan(row, Icon, 1, 4)`, rechtsbuendig neben dem Wert.
- Delegat-Sonderfall (nur Footer): die Anker-Spalte des Zeilen-Labels (Preis)
  nutzt den `CenterIconDelegate` (einzeiliger Text), die Anker-Spalte des
  Kosten / Dividenden-Labels (Icon) den `TwoLineDelegate` (zwei Zeilen), damit
  beide Label-Arten korrekt rendern.

Layout-Konventionen (an die C#-Anwendung angelehnt):

- Die Beschriftung jeder Zeile spannt im Marktwert-Footer per
  `setSpan(row, 0, 1, 7)` die Spalten Icon..Vortag und ist rechtsbuendig
  (endet an der Vortag-Spalte). Die Spalten **nach** Vortag werden NICHT
  verbunden — die Werte stehen einzeln unter ihren jeweiligen Ueberschriften.
  Der Depotwert-Footer spannt stattdessen nur Preis..Vortag (siehe oben).
- In der Entwicklungs-Zeile sitzt in der `CompleteChart`-Spalte das
  Entwicklungs-Icon (`devIcon(mcProfitPct)`) — wie im Grid.
- Einzelwert-Zellen (Zeile 0 und 2) werden vom `TwoLineDelegate` vertikal
  zentriert dargestellt (eine saubere Zeile statt obere Hälfte + Leerraum).
- Der Footer scrollt nie: feste Höhe = 3 × 34 px + Rahmen, beide Scrollbalken aus.
- Die Footer-Spaltenbreiten werden laufend über `QHeaderView::sectionResized`
  mit der Haupttabelle synchronisiert. Das ist nötig, weil die gestreckte
  Name-Spalte ihre echte Breite erst beim Layout erhält; eine einmalige
  Spiegelung beim Daten-Update würde die Werte nach links verschieben.

#### Darstellung (Farben, Icons, Zeilen)

Gilt für beide Tabs (Haupttabellen und Footer):

- Farben sind theme-abhängig aus der Palette: `neutral` =
  `palette().color(QPalette::Text)`, `muted` = `neutral` mit Alpha 140
  (nur für leere Platzhalterwerte in Footer-Einzelwertzeilen genutzt — alle
  sichtbaren Zweitzeilen in Haupttabellen und Footer nutzen `neutral` bzw.
  `perfColor(...)`, damit Ober- und Unterzeile optisch gleich dargestellt
  werden; Bugfix 03.07.2026 — zuvor nutzten "Kosten/Dividenden" und "Preis"
  fälschlich `muted` für die Unterzeile, wodurch sie optisch wie eine andere
  Schrift wirkte). Gewinn/Verlust nutzen dieselbe Quelle wie die
  Statusmeldungsbox — `AppSettings::logColorAt(5)` (Erfolg-Grün) bzw.
  `logColorAt(3)` (Fehler-Rot); ein Nullwert wird in Textfarbe gezeichnet.
- Icons: `setIconSize(24×24)`; die Entwicklungs-Pfeile liegen als 24-px-PNGs
  vor. Der `CenterIconDelegate` zentriert die Icon-Dekoration in den
  Icon-Spalten (Icon, PrevDayChart, CompleteChart) von Haupttabelle und Footer.
  Die Icon-Auswahl selbst läuft immer über dieselbe `devIcon(pct)`-Lambda
  (`pct > 2.0` → PositivStrong, `pct > 0.0` → PositivNormal, `pct < -2.0` →
  NegativStrong, `pct < 0.0` → NegativNormal, sonst Neutral) — einmal definiert
  in `populatePortfolioTables()`/`updatePortfolioFooters()`, und seit dem
  Bugfix vom 06.07.2026 zusätzlich lokal in `onMarketValuesUpdated()` (siehe
  dort), damit auch ein Einzel-Refresh die Icon-Zellen mit aktualisiert statt
  nur die Text-Zellen (`setTwoLine`). Zuvor blieb `PrevDayChart` nach einem
  Einzel-Refresh auf dem Icon-Stand des letzten vollständigen Tabellenaufbaus
  stehen — ein gestiegener Tageskurs konnte so trotz korrekt grün angezeigter
  Werte (`+1,20 €`, `+0,26 %`) weiterhin mit einem fallenden Icon dargestellt
  werden, da `it->setIcon(...)` für `PrevDayChart`/`CompleteChart` im
  Einzel-Refresh-Pfad schlicht nie aufgerufen wurde.
- Zeilen: Haupttabellen 38 px, Footer 34 px; alternierende Zeilenfarben und
  Gridlinien in Haupttabellen und Footer.

#### TwoLineDelegate (forms/MainForm/TwoLineDelegate.h)

Header-only `QStyledItemDelegate` der zwei Textzeilen in einer Qt-Zelle rendert.
Daten werden über `TwoLineRole`-Konstanten gesetzt (`Qt::UserRole + 10..13`):
`Top`, `Bottom`, `TopColor`, `BottomColor`. Kein `Q_OBJECT` — keine eigenen Signals.

Beide Zeilen werden in der Zellenschrift (`option.font`) gezeichnet, also **gleich
groß** (die untere Zeile war früher kleiner gerendert). Hat eine Zelle keine zweite
Zeile (`Bottom` leer), wird der Einzelwert **vertikal in der ganzen Zelle zentriert**
statt in der oberen Hälfte — sonst sähen einzeilige Werte wie eine zweizeilige Zelle
mit leerer Unterzeile aus. Standardausrichtung ist rechtsbündig/vertikal zentriert,
überschreibbar via `Qt::TextAlignmentRole`. Die tatsächliche Zeilenhöhe geben die
Tabellen explizit vor (`setFixedHeight`: Haupttabelle 38 px, Footer 34 px); der
`sizeHint` ist damit nicht die maßgebliche Größe.

@note **Bugfix Grid-Selektionsfarbe (29.07.2026, zweiter Anlauf):** Nach
Einführung von `GridStyle::applySelectionStyle()` (siehe "GridStyle" unten)
blieben genau die von `TwoLineDelegate` gerenderten Spalten (Kosten /
Dividenden, Preis, Vortag, Aktuelle Entwicklung, Einzahlung / Marktwert,
Komplette Entwicklung, Kpl. Einzahlung / Kpl. Marktwert) bei Zeilen-Selektion
uneingefärbt, während alle einzeiligen Spalten korrekt blau/gelb erschienen.

Erster Fixversuch (`opt.widget->style()` statt `QApplication::style()` für
`drawControl()`, analog zu Qt's eigenem `QStyledItemDelegate::paint()`) traf
zwar denselben Style-Objekt-Pfad wie die einzeiligen Spalten, löste das
Problem aber nicht: Qt spiegelt eine per Stylesheet gesetzte
`item:selected { color: ...; background-color: ...; }`-Regel nicht in eine
über `QPalette` abfragbare Farbe zurück — `pal.color(QPalette::
HighlightedText)` lieferte weiterhin die alte System-Highlight-Farbe (meist
Weiß) statt Gelb, nur der Hintergrund näherte sich zufällig dem
System-Standard-Blau an, wodurch der Unterschied optisch kaum auffiel
("nichts geändert").

Endgültiger Fix: `TwoLineDelegate::paint()` fragt bei Selektion nicht mehr
Style/Palette ab, sondern verwendet direkt `GridStyle::kSelectionBackground`/
`kSelectionForeground` (`painter->fillRect()` für den Hintergrund, direkte
Stiftfarbe für beide Textzeilen) — dieselben Konstanten, die auch
`table->setStyleSheet()` setzt. Damit ist die Farbe garantiert identisch zum
Rest der Zeile, unabhängig von Qt's QSS-zu-Palette-Übersetzung. Die bei
Selektion bisher Vorrang genießende explizite `TopColor`/`BottomColor`
(Grün/Rot bei Gewinn/Verlust) wird bei Selektion jetzt konsequent von der
Selektionsfarbe überschrieben, nicht umgekehrt.

Betrifft ausschließlich `MainWindow` (Depotwert-/Marktwert-Haupttabellen) —
die Editier-Dialoge/`ViewShareDetails` nutzen `TwoLineDelegate` nicht.

#### CenterIconDelegate (forms/MainForm/CenterIconDelegate.h)

Header-only `QStyledItemDelegate` ohne `Q_OBJECT`. Überschreibt nur
`initStyleOption` und setzt `option->decorationAlignment = Qt::AlignCenter`. Damit
werden die Icons in den reinen Icon-Spalten (Icon/Status, PrevDayChart, CompleteChart)
zentriert statt linksbündig dargestellt — angewandt auf beide Haupttabellen und beide
Footer.

#### GridStyle (widgets/GridStyle.h) — App-weite Grid-Selektionsfarbe (erledigt, 29.07.2026)

Auf Nessies Vorgabe: In der C#-Referenzanwendung wird die selektierte Zeile in
allen Grids mit blauem Hintergrund und gelber Schrift dargestellt (statt der
Standard-Highlight-Farbe der Qt-Palette/des Systemthemes) — bisher galt das
in der Qt-Portierung nirgends explizit, alle Tabellen nutzten die
Palette-Highlight-Farbe des jeweiligen Themes.

Header-only Helper `GridStyle::applySelectionStyle(QTableWidget*)`, analog zu
`CenterIconDelegate`/`TwoLineDelegate` (kein `Q_OBJECT`, keine eigene `.cpp`).
Setzt additiv (hängt an ein evtl. vorhandenes Stylesheet an, statt es zu
überschreiben) `QTableWidget::item:selected { background-color: ...; color: ...; }`.
Farbwerte theme-neutral gewählt, angelehnt an den Log-Farben-Fix vom
24.07.2026 (ausreichender Kontrast auf hellem und dunklem Hintergrund, da das
Linux-AppImage mangels Platform-Theme-Plugin immer auf die helle Palette
zurückfällt):

| Konstante | Wert | Verwendung |
| --- | --- | --- |
| `GridStyle::kSelectionBackground` | `#1c3f8f` | Hintergrund selektierte Zeile |
| `GridStyle::kSelectionForeground` | `#ffd400` | Schrift selektierte Zeile |

Angewandt auf alle selektierbaren Daten-Tabellen der App:
- `MainWindow::setupCentralWidget()` — `setupTable`-Lambda, deckt beide
  Haupttabellen (Depotwert `m_finalValueTable`, Marktwert `m_marketValueTable`) ab.
- `OverviewTabWidget::buildFrozenTable()` — deckt automatisch alle fünf
  Edit-Dialoge (`ViewBuyEdit`, `ViewSaleEdit`, `ViewDividendEdit`,
  `ViewBrokerageEdit`, `ViewShareAdd`) sowie die drei Tabs in
  `ViewShareDetails` (Gewinne/Verluste, Dividenden, Kosten) ab, da alle
  über dieses gemeinsame Widget laufen.

Bewusst NICHT angewandt auf Footer-Tabellen (Gesamt-Zeile in
`OverviewTabWidget` sowie `m_finalValueFooter`/`m_marketValueFooter` in
`MainWindow`) — diese haben durchgängig `QAbstractItemView::NoSelection`,
ein Selektionsstil wäre dort wirkungslos.

#### ShareCalculator (utils/ShareCalculator.h/.cpp)

Statische, zustandslose Hilfsklasse. `compute(guid, curPrice, prevDayPrice)` liest Kaeufe,
Verkaeufe, Brokerage und Dividenden frisch aus den Repositories und gibt ein `ShareValues`
zurueck. Keine laufenden Salden, keine Sentinel-Guards. Die anteilige Brokerage/Rabatt eines
teilverkauften Kaufs wird hier aus der verknuepften Brokerage des Kaufs rekonstruiert,
unabhaengig von den auf `SaleBuyDetail` gespeicherten Anteilen.

Protokoll (seit 30.12.2026, v1.42.4): der optionale vierte Parameter
`ShareCalculationTrace*` (`utils/ShareCalculationTrace.h`) nimmt je Kauf,
Verkauf, Dividende und Kosteneintrag die Betraege auf, die `compute()` in
derselben Schleife addiert. Die Summe der Zeilen ist damit immer der Wert in
`ShareValues`; welche Spalte welchen Wert ergibt, steht als Tabelle in der
Klassendoku. Ohne Protokoll ist das Ergebnis bitgenau dasselbe. Tabellen,
Charts, Footer und Bericht rufen ohne Protokoll auf. Die Struktur ist frei
von Datenbank-Abhaengigkeiten, damit Presenter und ihre Tests sie verwenden
koennen.

Beide Tabs teilen sich die "aktuellen" Spalten (Einzahlung/Marktwert, Aktuelle Entwicklung),
fuellen sie aber mit zwei verschiedenen Wertesaetzen. Beide Basen zaehlen nur die aktuell
GEHALTENEN Anteile (FIFO: jeder Kauf steuert sein Restvolumen bei) und sind damit konsistent
zu `curValue`.

Einheitlicher Rundungs-Vertrag (cent-genau): Jeder Geldbetrag wird per `roundAway(value, 2)`
kaufmaennisch (half-away-from-zero) auf 2 Stellen gerundet -- jeder Kaufwert, jeder
Verkaufswert, jeder anteilige Brokerage/Rabatt-Teil, der aktuelle Marktwert und jede
angezeigte Aggregatzelle. `roundAway` addiert vor dem Runden ein winziges Epsilon in
Betragsrichtung, damit Halb-Cent-Grenzfaelle (z. B. 1,005) identisch zur C#-Referenz
(`MidpointRounding.AwayFromZero`) gerundet werden.

Marktwert-Tab, rein Kurs (seit 25.10.2026, siehe "Rechenregeln Depotwert und
Marktwert" mit Rechenbeispielen):

- `purchaseValue` = gehaltene Basis: Summe(round(remVol x price)), ohne Kosten und Rabatt
- `curValue` = round(heldVolume x curPrice)
- `profitLoss` = curValue - purchaseValue
- `salePayoutMarket` = Summe(round(saleVol x salePrice)), brutto ohne Kosten und Steuern
- `saleProfitLoss` = salePayoutMarket - Kaufwert der verkauften Stuecke, nur informativ
- `completePurchaseMarket` = alle Kaeufe: Summe(round(vol x price))
- `completeCurValueMarket` = curValue + salePayoutMarket
- `completeProfitLossMarket` = completeCurValueMarket - completePurchaseMarket

Bis 25.10.2026 addierte "Komplette Entwicklung" im Marktwert zur unrealisierten
Entwicklung die realisierte G/V MIT Kosten und Steuern, "Kpl. Marktwert" war
Einzahlung plus diese Entwicklung, und das Feld `marketValue` (= curValue +
saleProfitLoss) speiste den Footer "Aktueller Depotstand". Das mischte beide
Sichten und ist mit dem Bugfix vom 25.10.2026 entfallen; `marketValue` und
`marketValuePct` gibt es nicht mehr.

Die realisierte G/V wird aus Aggregaten gerechnet (Netto-Verkaufserloes minus Kaufkosten der
verkauften Stuecke = alle Kaeufe minus noch gehaltene Kaeufe), nicht aus den `SaleBuyDetail`-
Records. Footer-Totale liefert `portfolioCompleteTotalsMarket`.

Depotwert-Tab (mit Brokerage + Dividenden):

- `purchaseValueFinal` = gehaltene Basis: Summe(round(remVol x price) + brokeragePart - reductionPart)
- `profitLossFinal` = curValue - purchaseValueFinal
- `totalBrokerage` = Summe der Kosteneinträge, je Gebühren minus Rabatt
  (`BrokerageObject::brokerageReduction()`)
- `totalDividend` = Summe der Dividenden netto nach Steuer
  (`DividendObject::dividendPayoutWithTaxes()`), bei Fremdwährung zweistufig gerundet: erst
  `rate x volume` auf 2 Nachkommastellen, dann das Ergebnis der Division durch
  `exchange_ratio` erneut auf 2 Nachkommastellen (Bugfix 02.07.2026).

  Beide Summen holte `compute()` bis v1.42.3 als fertige SQL-Summe. Seit v1.42.4 summiert es
  selbst, "Aktie editieren" ebenso; `totalBrokerage()`, `totalBrokerageReduction()`,
  `totalPayoutWithTaxes()` und `totalPayout()` der Repositories sind entfallen. Die Formeln
  stehen damit nur noch in den beiden Objekten.
- `completePurchase` = alle Kaeufe: Summe(round(vol x price) + brokerage - reduction)
- `completeCurValue` = curValue + Summe(Verkaufs-Auszahlung inkl. Brokerage/Rabatt) + totalDividend
- `completeProfitLoss` = completeCurValue - completePurchase

Die Semantik spiegelt das C#-Referenzprojekt (`ShareObjectMarketValue` / `ShareObjectFinalValue`):
gehaltene Kostenbasis, einziger Unterschied der "aktuellen" Spalten ist die Brokerage, und die
Komplett-Sicht des Depotwerts setzt Gesamteinsatz (alle Kaeufe inkl. Gebuehren) gegen
aktuellen Bestand + Netto-Verkaufsauszahlungen + Dividenden. Abweichend von C# wird die
Rundung einheitlich auf 2 Stellen vorgenommen (C# laesst Verkaufswerte und FIFO-Anteile
ungerundet); dadurch ist das Grid cent-genau konsistent zum Qt-Details-Fenster, kann aber in
seltenen Grenzfaellen um einen Cent von den alten C#-Ausgaben abweichen.

#### Toolbar-Aktionen

| Aktion | Signal | Slot | Status |
| ------ | ------ | ------ | ------ |
| Neu | `triggered` | `onNewPortfolio()` | ✅ |
| Öffnen | `triggered` | `onOpenPortfolio()` | ✅ |
| Speichern unter | `triggered` | `onSaveAsPortfolio()` | ✅ |
| Hinzufügen | `triggered` | `onAddShare()` | ✅ |
| Editieren | `triggered` | `onEditShare()` | ✅ |
| Entfernen | `triggered` | `onDeleteShare()` | ✅ |
| Aktualisieren | `triggered` | `onRefreshShare()` | ✅ |
| Alle aktualisieren | `triggered` | `onRefreshAll()` | ✅ |

#### Kursdaten-Abruf (Refresh-Flow)

`MainWindow` besitzt zwei `ParserLib::Parser`-Member-Instanzen:

- `m_parserMarketValues` — ruft den aktuellen Kurs ab (`OnVistaRealTime` oder `YahooRealTime`)
- `m_parserDailyValues` — ruft OHLCV-Tagesdaten ab (`OnVistaHistoryData`, `YahooHistoryData`
  oder seit v1.33.0 `EodhdHistoryData`)

Welcher Parser-Typ, welcher API-Schlüssel und wohin der Schlüssel gehört,
steht seit v1.33.0 an genau einer Stelle, siehe "Datenquellen und
API-Schlüssel" unten.

Beide Parser werden im Konstruktor über `connect()` mit ihren Callbacks verdrahtet.

Für jede Aktie gilt: `ShareObject::updateType()` steuert welche Parser gestartet werden:

| `ShareUpdateType` | MarketValues-Parser | DailyValues-Parser |
| ------ | ------ | ------ |
| `None` | nein (überspringen) | nein |
| `MarketPrice` | ja | nein |
| `DailyValues` | nein | ja |
| `Both` | ja | ja |

Beide Parser starten **parallel** für eine Aktie. Die Koordination erfolgt über
die Flags `m_marketDone` und `m_dailyDone` — erst wenn beide `true` sind, wird
`onRefreshShareFinished()` aufgerufen.

#### Datenquellen und API-Schlüssel (ShareApiSource, ergänzt 11.12.2026, v1.33.0)

Anlass: OnVista sperrt seit Dezember 2026 den Endpunkt `eod_history` für
Abrufe ohne Browser-Sitzung (HTTP 429 "Too many requests", auch beim ersten
Abruf und unabhängig von der Abrufmenge). Die Seite holt sich vor den
Datenabrufen eine Prüfaufgabe; nur ein Browser, der sie gelöst hat, bekommt
die Tageswerte. Diese Sperre wird bewusst nicht nachgebaut oder umgangen.
Der aktuelle Kurs (`snapshot`, `quote`) war am 06.12.2026 noch ohne Sperre
abrufbar. Als Ersatz für die Tageswerte hat Nessie nach einem Vergleich mit
marketstack (Fonds-Abdeckung unklar, max. 1.000 Tage je Abruf) EODHD gewählt
(11.12.2026): eine Quelle für Aktien, ETFs und Fonds (Fonds über die
Pseudo-Börse `EUFUND` mit der ISIN als Kürzel), bezahlter Tarif mit 30+
Jahren Historie.

`app/utils/ShareApiSource.h` (header-only) bildet jeden `ShareParsingType`
auf alles ab, was der Abruf braucht. Vorher stand diese Zuordnung als
Zwei-Wege-Weiche ("Yahoo, sonst OnVista") viermal im Code; eine dritte
Quelle wäre dort stillschweigend als OnVista abgerufen worden. Die
`switch`-Anweisung kommt ohne `default:` aus, damit der Compiler eine künftige
Quelle an dieser Stelle anmahnt.

Zuordnung (Stand v1.33.0):

| ShareParsingType | Wert in der DB | Key aus | Key-Platz | Kurs | Tageswerte |
| ------ | ------ | ------ | ------ | ------ | ------ |
| `Regex` | 0 | `API/KeyOnVista` | Header | als OnVista (bisheriges Verhalten) | nein (URL wird abgelehnt) |
| `ApiOnVista` | 1 | `API/KeyOnVista` | Header `X-API-KEY` | `OnVistaRealTime` | `OnVistaHistoryData` |
| `ApiYahoo` | 2 | `API/KeyYahoo` | Header `X-API-KEY` | `YahooRealTime` | `YahooHistoryData` |
| `ApiEodhd` | 3 | `API/KeyEodhd` | URL-Parameter `api_token` | noch nicht | `EodhdHistoryData` |

@note Der Aufzählungstyp wird als Zahl in `shares.market_price_parsing_type`
und `shares.daily_values_parsing_type` gespeichert. Neue Quellen werden
deshalb nur hinten angehängt; eine Datenbank-Migration ist dafür nicht nötig.

Der API-Schlüssel für EODHD gehört in die URL, nicht in einen Header. Damit
er trotzdem nirgends sichtbar wird, gilt:

- Die URL-Vorlage der Aktie enthält keinen Key. `ParserLib::Parser` hängt ihn
  erst beim Absenden an die Anfrage an (`ParsingValues::apiKeyQueryName()`);
  `ParserInfoState::webSite` bleibt ohne Key.
- Qts Fehlertexte enthalten die komplette Anfrage-URL. Der Parser ersetzt den
  Key in `exceptionMessage` und `providerMessage` durch `***`, auch in
  Prozent-Kodierung. Diese Texte landen in Statuszeile und Log.
- Fehlt der Key für eine Quelle, die ihn braucht (`requiresApiKey`), startet
  gar kein Abruf; die Statuszeile nennt die Quelle und das Menü
  "API-Einstellung".

EODHD liefert vorerst nur Tageswerte (Nessies Entscheidung 11.12.2026: erst
die Tageswerte, der aktuelle Kurs ist seit 29.12.2026 zurückgestellt). In den Dialogen
bietet deshalb nur die Tageswerte-Liste "ApiEodhd" an. Steht eine Aktie
trotzdem mit EODHD als Kurs-Quelle in der Datenbank, meldet
`startRefreshForShare()` das und bricht ab, statt sie als OnVista abzurufen.

Beispiel einer Tageswerte-URL-Vorlage (Nessie bleibt bei der vollen
URL-Vorlage je Aktie, damit eine Änderung beim Anbieter ohne neuen Build
nachgezogen werden kann):

@code{.unparsed}
https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from={0}
https://eodhd.com/api/eod/LU1508476725.EUFUND?fmt=json&from={0}
@endcode

Antwortformat (geprüft an echten Antworten für Aktie, ETF und Fonds,
11.12.2026): ein JSON-Array, älteste Tage zuerst, Datum als Text
`yyyy-MM-dd`. Fonds liefern einen Preis pro Tag (Eröffnung = Hoch = Tief =
Schluss, Volumen 0). Übernommen wird `close`, nicht `adjusted_close`, weil
spm-qt Splits selbst umrechnet (siehe "Beleg-Wahrheit" bei den
Aktiensplits). Ein leeres Array ist kein Fehler, sondern "keine Handelstage
im Zeitraum". Bei einem falschen Key antwortet EODHD mit HTTP 401 und dem
Text "Unauthenticated".

#### Fehlgeschlagene Abrufe und Abbruch von "Alle aktualisieren" (ergänzt 11.12.2026, v1.33.0)

Die beiden fast gleichen Fehler-Weichen in `onMarketValuesUpdated()` und
`onDailyValuesUpdated()` sind durch `MainWindow::describeFetchError()`
ersetzt (public static, direkt getestet). Bei Netzwerkfehlern entscheidet
seit Parser 1.1.0 der HTTP-Status (`ParserInfoState::httpStatusCode`) über
den Wortlaut, ergänzt um den Text des Anbieters
(`ParserInfoState::providerMessage`):

| HTTP-Status | Meldung (Beispiel Tageswerte) |
| ------ | ------ |
| 401 | Tageswerte: API-Schlüssel ungültig oder abgelaufen für "X" — Anbieter: Unauthenticated |
| 402, 403 | Tageswerte: Abruf für "X" nicht erlaubt — Wert im gebuchten Tarif nicht enthalten oder Zugriff verweigert (HTTP 402) |
| 404 | Tageswerte: "X" beim Anbieter nicht gefunden — Kürzel in der URL prüfen |
| 429 | Tageswerte: Abruf-Kontingent erschöpft oder zu viele Abrufe ("X") |
| 500 und höher | Tageswerte: Störung beim Anbieter für "X" (HTTP 503) |
| kein Status | wie bisher: Netzwerkfehler für "X" — Qt-Text (ohne Key) |

Der Parser wertet Fehler dafür seit 1.1.0 im `finished()`-Signal aus statt in
`errorOccurred()`: erst dann sind Status und Fehlertext des Anbieters
vollständig da. Den Anbieter-Text liest `Parser::extractProviderMessage()`
aus den üblichen Formen (`message`, `errorMessage`, `error.message`,
`error`) oder als reinen Text; HTML-Fehlerseiten werden nicht angezeigt, der
Text ist auf 200 Zeichen gekürzt.

"Alle aktualisieren" bricht seit jeher beim ersten fehlgeschlagenen Abruf ab
(`m_errorOccurred`). Seit v1.33.0 gilt das auch für Fehler vor dem Abruf:
ungültige Tageswerte-URL, fehlender API-Schlüssel und eine Kurs-Quelle, die
keinen Kurs liefert (Nessies Entscheidung 11.12.2026: "Wann immer eine
Anfrage fehlschlägt, soll abgebrochen werden"). Vorher lief die Queue bei
einer ungültigen Tageswerte-URL weiter. Wird für eine Aktie kein einziger
Abruf gestartet, schließt `startRefreshForShare()` den Durchlauf selbst ab
(es kommt kein Parser-Signal mehr); sonst übernimmt das wie bisher das
Signal des gestarteten Parsers, sonst würde der Durchlauf doppelt beendet.

#### Schutz beim aktuellen Kurs (ergänzt 29.12.2026, v1.42.1)

Der aktuelle Kurs (`shares.cur_price`) gilt überall als EUR. Yahoo und
OnVista nennen in jeder Antwort die Währung (`searchResult["Currency"]`),
bis v1.42.0 wurde sie aber nicht ausgewertet: Ein Kurs in USD wurde als EUR
gespeichert. Fehlte der Preis in der Antwort, wurde der Kurs 0 gespeichert.

`MainWindow::marketPriceRejection()` (public static, direkt getestet) prüft
jeden gelieferten Kurs vor dem Speichern, unabhängig von der Quelle, in
dieser Reihenfolge:

| Fall | Meldung im Status-Log (gekürzt) |
| ------ | ------ |
| Preis fehlt, ist 0, negativ oder keine Zahl | Kurswert: Kein gültiger Kurs für "X" geliefert |
| Währung fehlt | Kurswert: Die Quelle nennt keine Währung für "X" |
| Währung ist nicht EUR (auch Unterwährungen wie GBp) | Kurswert: Der Kurs für "X" kommt in USD statt in EUR |

In allen drei Fällen wird nichts gespeichert, der bisherige Kurs samt
Zeitstempel bleibt, und der Schritt endet wie ein fehlgeschlagener Abruf
(`failMarketPriceStep()`): "Alle aktualisieren" bricht ab.

Eine fehlende Währung ist hier bewusst ein Fehler, obwohl
`CurrencyConverter::isEuro()` einen leeren Code als EUR wertet. Dort steht
leer für "bei dieser Aktie ist keine Fremdwährung eingetragen", hier hieße
es, die Währung zu raten.

#### Methode selectShareRow() — Grid-Selektion folgt dem Refresh

Wird von `startRefreshForShare()` als erstes aufgerufen, noch bevor ein Parser
gestartet wird. Durchsucht Spalte 0 (`Qt::UserRole`, GUID) beider Tabellen
(`m_finalValueTable` und `m_marketValueTable`) nach der übergebenen GUID und
selektiert die gefundene Zeile per `setCurrentCell()` + `scrollToItem(...,
PositionAtCenter)`. Läuft für **beide** Tabs, unabhängig davon welcher gerade
sichtbar ist, damit ein Tab-Wechsel während des Refreshs stets die korrekte
Zeile zeigt. No-Op bei leerer oder nicht gefundener GUID.

Dadurch folgt die Grid-Selektion sowohl beim Einzel-Refresh (`onRefreshShare()`)
als auch bei jedem Schritt der "Alle aktualisieren"-Queue automatisch der
gerade angefragten Aktie.

@note Der bestehende `enableShareActions`-Lambda (verbunden mit
`selectionChanged` beider `QItemSelectionModel`s in `setupCentralWidget()`,
aktiviert normalerweise Edit/Delete/Refresh sobald eine Zeile selektiert ist)
wurde um einen Busy-Guard erweitert: Solange `m_parserMarketValues.isBusy()`
oder `m_parserDailyValues.isBusy()`, ist der Lambda ein No-Op. Ohne diesen
Guard hätte die programmatische Selektion aus `selectShareRow()` die drei
Aktionen mitten im laufenden Refresh versehentlich wieder freigeschaltet,
obwohl `onRefreshShare()`/`onRefreshAll()` sie explizit deaktiviert hatten.

Bugfix 07.07.2026 — Lücke im Busy-Guard: `startRefreshForShare()` ruft
`selectShareRow()` auf, **bevor** einer der beiden Parser `startParsing()`
aufruft. Wird eine Tabelle zum allerersten Mal selektiert (z. B.
`m_marketValueTable`, wenn zuvor nur im Depotwert-Tab selektiert wurde), löst
`selectShareRow()` dort ein echtes `selectionChanged()` aus — und zu diesem
Zeitpunkt sind `m_parserMarketValues.isBusy()`/`m_parserDailyValues.isBusy()`
noch beide `false`. Der Busy-Guard griff in dieser Lücke nicht, wodurch
`enableShareActions` die drei Aktionen genau in dem Moment wieder freischaltete,
in dem `onRefreshShare()` sie eben erst deaktiviert hatte. Aufgedeckt durch
`test_onRefreshShare_busyGuard_selectionDuringRefreshDoesNotReenableActions`
(siehe TESTING.md). Behoben durch ein zusätzliches Flag `m_refreshInProgress`,
das in `startRefreshForShare()` **vor** `selectShareRow()` gesetzt und in
`finaliseRefresh()` zurückgesetzt wird; der Busy-Guard prüft jetzt
`m_refreshInProgress || m_parserMarketValues.isBusy() || m_parserDailyValues.isBusy()`.

#### Methode selectFirstShareRow() — Grid-Reset nach "Alle aktualisieren"

Selektiert Zeile 0 und ruft `scrollToTop()` in beiden Tabellen auf (No-Op falls
eine Tabelle leer ist). Wird ausschließlich aus `onRefreshShareFinished()`
aufgerufen, und zwar nur dann, wenn der komplette "Alle aktualisieren"-Lauf
**ohne Fehler** abgeschlossen wurde (siehe unten) — nicht nach einem
abgeschlossenen Einzel-Refresh und nicht im Fehlerfall. Im Fehlerfall bleibt
die Selektion bewusst auf der zuletzt von `selectShareRow()` markierten
(fehlgeschlagenen) Aktie stehen, damit sofort ersichtlich ist, welche Aktie
das Problem verursacht hat.

#### URL-Bau für Kurs und Tageswerte (ShareApiUrl)

Seit dem Refactor v1.33.1 (12.12.2026) steht der URL-Bau in
`app/utils/ShareApiUrl.h` (header-only, freie Funktionen im Namespace
`ShareApiUrl`). Bis v1.33.0 war es die Methode
`MainWindow::buildDailyValuesUrl()` und für die Kurs-URL eine Zeile direkt in
`startRefreshForShare()`. Anlass ist der erste Schritt der zentralen
API-URL-Vorlagen (Nessies Freigabe 12.12.2026, siehe "Erledigt / Archiv"): Die
weiteren Schritte erweitern genau diese eine Stelle. Das Verhalten ist
unverändert.

Funktionen (Stand v1.33.1):

| Funktion | Aufgabe |
| ------ | ------ |
| `buildMarketPriceUrl()` | Kurs-URL: gespeicherte URL, nur `&amp;` wird zu `&` |
| `buildDailyValuesUrl()` | Tageswerte-URL mit Zeitfenster bzw. Startdatum, siehe unten |
| `normaliseTemplate()` | `{0}`/`{1}` zu `%1`/`%2`, `&amp;` zu `&` |
| `eodhdEarliestStartDate()` | Startdatum ohne vorhandene Tageswerte bei EODHD (01.01.1900) |

Einziger Unterschied zur alten Methode: `buildDailyValuesUrl()` bekommt
"heute" als Parameter, `startRefreshForShare()` übergibt
`QDate::currentDate()`. Die Tests (`tst_shareapiurl`, vorher in
`tst_mainwindow`) prüfen die Zeitfenster damit an festen Daten.

`buildDailyValuesUrl()` spiegelt `Helper.BuildDailyValuesUrl()` aus dem
C#-Referenzprojekt und berechnet die minimale Zeitfenster-URL auf Basis der
letzten vorhandenen `daily_values`-Einträge.

Die URL-Templates werden zunächst normalisiert: C#-Platzhalter `{0}` und `{1}`
werden in Qt-Platzhalter `%1` und `%2` konvertiert, und XML-kodierte `&amp;`
werden zu `&` aufgelöst (beide Formen können in der DB vorkommen, da die
Templates aus dem C#-Referenzprojekt übernommen wurden).

Kein Eintrag vorhanden → 5 Jahre History anfordern (Yahoo: `20y`).
Einträge vorhanden → minimales Fenster nach Monatsdifferenz zu heute:

| Monatsdifferenz | OnVista-Code | Yahoo-Code |
| ------ | ------ | ------ |
| < 1 | M1 | 1mo |
| < 3 | M3 | 3mo |
| < 6 | M6 | 6mo |
| < 12 | Y1 | 1y |
| < 36 | Y3 | 3y |
| ≥ 36 | Y5 | 5y |

OnVista-Templates erwarten zwei Platzhalter: `%1` = ISO-Datum (`yyyy-MM-dd`),
`%2` = Periodencode. Yahoo-Templates erwarten einen: `%1` = Periodencode.

EODHD-Templates (ergänzt v1.33.0) erwarten einen Platzhalter: `%1` bzw.
`{0}` = Startdatum (`yyyy-MM-dd`). Die Zeitraum-Tabelle oben gilt für EODHD
nicht:

- Tageswerte vorhanden: Start am letzten gespeicherten Tag. Die Überlappung
  von einem Tag schadet nicht (`INSERT OR REPLACE`), spart aber gegenüber
  einem Zeitfenster Abrufe vom Kontingent.
- Keine Tageswerte: Start bei `ShareApiUrl::eodhdEarliestStartDate()`
  (01.01.1900), also so weit zurück, wie der Tarif liefert (bezahlt 30+
  Jahre, kostenlos das letzte Jahr). Nessies Entscheidung 11.12.2026: bei neu
  angelegten Einträgen immer das Maximum.
- Fehlt `fmt=json` in der Vorlage, wird er ergänzt, weil EODHD sonst CSV
  liefert. Eine Vorlage ohne Platzhalter wird unverändert benutzt (dann holt
  jeder Abruf die ganze Historie).
- Der API-Schlüssel ist nicht Teil der Rückgabe, siehe "Datenquellen und
  API-Schlüssel".

Dieselbe `&amp;`-Normalisierung wendet `ShareApiUrl::buildMarketPriceUrl()`
auf `ShareObject::marketPriceUrl()` an, bevor die URL an den
MarketValues-Parser übergeben wird.

#### Zentrale URL-Vorlagen und Kürzel je Aktie (v1.34.0)

Zweiter Schritt der zentralen API-URL-Vorlagen (Nessies Freigabe
12.12.2026, siehe "Erledigt / Archiv"). Eine Aktie kann je Verwendung (Kurs,
Tageswerte) statt einer eigenen URL ein Kürzel tragen; die URL entsteht dann
beim Abruf aus der Vorlage der Quelle. In diesem Schritt sind die Vorlagen
die Standardwerte im Code; änderbar werden sie im dritten Schritt.

Regel ohne Flag-Spalte: Kürzel gesetzt = Vorlage, Kürzel leer = eigene URL
(Verhalten wie bis v1.33.1). Die eigene URL bleibt beim Umstellen auf das
Kürzel in `market_price_url`/`daily_values_url` stehen; ältere Versionen
können das Portfolio damit weiter abrufen, und das Zurückstellen verliert
nichts.

Datenbank (Database 1.5.0): vier neue Spalten in `shares`, per
`CREATE TABLE` für neue und per `migrateSchema()` für bestehende Portfolios:
`market_price_symbol`, `market_price_extra`, `daily_values_symbol`,
`daily_values_extra` (alle `TEXT`, NULL = leer). Keine Datenumstellung beim
Öffnen.

Abweichung vom Konzept: Die Vorlagen und Platzhalter-Regeln stehen in
`ShareApiUrl.h`, nicht in `ShareApiSource::Source`. So bleibt `ShareApiUrl.h`
ohne `AppSettings` und `tst_shareapiurl` ohne app-Quellen.
`ShareApiSource::apiKeyFor()` ist entfallen, weil die Dialoge den Schlüssel
nicht mehr anzeigen.

Quellen mit Vorlage (Stand v1.34.0):

| Quelle | Kurs | Tageswerte |
| ------ | ------ | ------ |
| Yahoo | `https://yfapi.net/v6/finance/quote?region=DE&lang=de&symbols={KUERZEL}` | `https://yfapi.net/v8/finance/chart/{KUERZEL}?range={ZEITRAUM}&region=DE&interval=1d&lang=de&events=div%2Csplit` |
| EODHD | keine (zurückgestellt, siehe offener Punkt "EODHD auch für den aktuellen Kurs") | `https://eodhd.com/api/eod/{KUERZEL}?fmt=json&from={VON}` |
| OnVista, Regex | keine | keine |

@note Die Yahoo-Tageswerte-Vorlage ist aus der Yahoo-Dokumentation
abgeleitet und nicht an echten Antworten geprüft (Yahoo-Tageswerte waren bei
Nessie nie im Einsatz). Vor dem ersten echten Einsatz mit einer Aktie
erproben; ab Schritt 3 lässt sie sich ohne Build anpassen.

Platzhalter (fester Satz):

| Platzhalter | Inhalt |
| ------ | ------ |
| `{KUERZEL}` | Kürzel der Aktie, Prozent-kodiert; in jeder Vorlage Pflicht |
| `{ZUSATZ}` | Zusatz der Aktie; verlangt die Vorlage ihn, muss die Aktie einen haben |
| `{ISIN}`, `{WKN}` | Stammdaten der Aktie |
| `{VON}` | letzter gespeicherter Tageswert, ohne Tageswerte `eodhdEarliestStartDate()`; nur Tageswerte |
| `{BIS}` | heutiges Datum |
| `{ZEITRAUM}` | Code aus `periodWindow()` (Yahoo `1mo` … `20y`); nur Tageswerte, nicht bei EODHD |

`validateTemplate()` prüft: `http(s)://`, nur bekannte Platzhalter (also auch
kein `{0}`/`{1}`), die Pflicht-Platzhalter der Quelle (Yahoo-Tageswerte
`{ZEITRAUM}`, EODHD-Tageswerte `{VON}`), `{VON}`/`{ZEITRAUM}` nicht beim
Kurs, kein `{ZEITRAUM}` bei EODHD und keine Schlüssel-Parameter
(`api_token`, `apikey`, `api_key`, `access_key`, `token`) — der Schlüssel
wird wie bisher erst vom Parser angehängt bzw. als Header gesendet.

Neue Funktionen in `ShareApiUrl.h`:

| Funktion | Aufgabe |
| ------ | ------ |
| `buildMarketPriceUrl(share, today)`, `buildDailyValuesUrl(share, latest, today)` | Abruf-URL aus Aktie: ohne Kürzel die eigene URL wie bisher, mit Kürzel die Vorlage; liefern `Result` (URL oder Fehlertext) |
| `fillTemplate()` | setzt die Platzhalter ein; EODHD bekommt weiter `fmt=json` (`withEodhdJsonFormat()`) |
| `defaultTemplate()`, `effectiveTemplate()`, `supportsTemplate()`, `requiredPlaceholders()`, `symbolHint()` | Vorlagen-Tabelle; `effectiveTemplate()` ist die Stelle für Schritt 3 |
| `checkTemplateInput()` | Eingabeprüfung der Dialoge im Vorlagen-Modus (Kürzel leer, Leerzeichen, sieht aus wie URL, Zusatz fehlt, Quelle ohne Vorlage) |
| `extractSymbol()` | Kürzel aus einer gespeicherten eigenen URL, wenn sie zur Vorlage passt |

`extractSymbol()` normalisiert beide Seiten (`&amp;`, alte Platzhalter je
Quelle in `{VON}`/`{ZEITRAUM}`; `%1`/`%2` nur ohne folgende Hex-Ziffer, damit
`%2C` ein Komma bleibt). Host und Pfad müssen bis auf `{KUERZEL}` gleich
sein, die Abfrage-Parameter als Menge (Reihenfolge egal, fehlendes `fmt`
zählt bei EODHD als `fmt=json`). Ein zusätzlicher oder fehlender Parameter
heisst "passt nicht", damit beim Umstellen nichts verloren geht. Vorlagen mit
`{ZUSATZ}` werden nie angeboten.

Abruf: `startRefreshForShare()` baut beide URLs über die `Result`-Varianten.
Ein Fehler im Vorlagen-Modus läuft wie die übrigen Konfigurationsfehler über
`failBeforeRequest()` ("Kurswert: <Grund> ("<Aktie>")" bzw. "Tageswerte:
…"); "Alle aktualisieren" bricht ab. Bei eigener URL bleibt der bisherige
Wortlaut ("Fehler: Ungültige Tageswerte-URL für …").

Dialoge: `app/widgets/DataSourceEditor.h/.cpp` kapselt eine Datenquelle
(Kurs oder Tageswerte) für beide Aktien-Dialoge — Quelle, Kürzel, Zusatz
(nur wenn die Vorlage ihn verlangt), Häkchen "eigene URL", URL-Feld
(editierbar bei eigener URL, sonst nur lesend mit der Vorschau, Beispiel
`{VON}` = heute − 1 Jahr), Schlüssel-Stand ("hinterlegt" / "fehlt – …" /
"nicht hinterlegt" / "nicht nötig"). Ein QObject statt QWidget: die Dialoge
setzen die Zeilen mit ihrem eigenen `addRow()` ins Raster.

- Quellen ohne Vorlage (Regex, OnVista): kein Kürzel, kein Häkchen, URL-Feld
  wie bisher.
- Vorbelegung: EODHD + Art "Fond" + ISIN + leeres Kürzel → `<ISIN>.EUFUND`,
  nur beim Wechsel von Quelle, Häkchen oder Stammdaten.
- Gleiche Quelle für Kurs und Tageswerte: ein eingetragenes Kürzel wird ins
  noch leere andere Feld übernommen.
- Nur "Aktie bearbeiten": passt eine eigene URL zur Vorlage, erscheint
  "Diese URL passt zur Vorlage." mit Knopf "Auf Kürzel … umstellen". Hinter
  dem Knopf steht seit 13.12.2026 ein Info-Icon (16 px; seit 14.12.2026
  `edit_info_24.png`, vorher `search_info_24.png`), wie
  die Status-Icons hinter den Feldern beim Beleg-Einlesen; es ersetzt das
  Unicode-Zeichen "ℹ" vor dem Text.
  Gespeichert wird erst mit "Speichern" (keine automatische Umstellung).
- `IViewShareAdd`/`IViewShareEdit`: neu `*UsesOwnUrl()`, `*Symbol()`,
  `*Extra()`; `*ApiKey()` entfallen.
- Prüfung: "Aktie hinzufügen" verlangt wie bisher eine eigene URL bzw. jetzt
  alternativ ein gültiges Kürzel; "Aktie bearbeiten" prüft nur den
  Vorlagen-Modus — eine Altbestands-Aktie ohne URL bleibt bearbeitbar.

#### Dialog API-Einstellungen und Vorlagen in der settings.ini (v1.35.0)

Dritter und letzter Schritt der zentralen API-URL-Vorlagen (Nessies
Freigabe 12.12.2026). Jede Vorlage lässt sich jetzt ohne neuen Build ändern;
die Änderung wirkt beim nächsten Abruf für alle Aktien mit Kürzel.

Speicherung: `AppSettings::apiUrlTemplate()`/`setApiUrlTemplate()` unter
`API/<Quelle>/<Verwendung>` (`API/Yahoo/MarketPriceUrl`,
`API/Yahoo/DailyValuesUrl`, `API/Eodhd/DailyValuesUrl`). `AppSettings` kennt
die Standardwerte nicht; `ShareApiUrl::storeTemplate()` übergibt nur eine
Abweichung vom Standard, sonst einen leeren Text, und leer entfernt den
Eintrag aus der INI. `save()` räumt zurückgesetzte Einträge weg, ohne die
Schlüssel derselben Gruppe (`API/KeyEodhd` usw.) anzufassen. Gelesen wird an
genau einer Stelle, `ShareApiUrl::effectiveTemplate()`: gespeicherte
Abweichung, sonst Standard. Eine von Hand kaputte Vorlage in der INI meldet
`fillTemplate()` vor dem Abruf.

Abhängigkeit: `ShareApiUrl.h` bindet seitdem `AppSettings.h` ein; das
Testziel `tst_shareapiurl` enthält dafür `AppSettings.cpp` und lenkt den
Singleton auf eine INI im `QTemporaryDir`.

Dialog `forms/ApiSettingsForm/ApiSettingsForm.h/.cpp` (bis v1.34.0 nur ein
Schlüssel-Feld je Aufruf): je Quelle mit Vorlagen ein Reiter (Yahoo, EODHD;
OnVista bewusst nicht). Je Reiter (Aufbau seit 14.12.2026):

- oben API-Schlüssel (Klartext, wie bisher) und Beispiel-Kürzel für beide
  Vorschauen (`AZHB.F` bzw. `EUNL.XETRA`, nicht gespeichert)
- je eine GroupBox "Markt-Werte" und "Tages-Werte" (`buildUsageGroup()`,
  objectName `groupMarket_<Quelle>` bzw. `groupDaily_<Quelle>`) mit:
  - URL-Vorlage mit Knopf "Standard"
  - Hinweis "Pflicht: … · Weitere: … · Standard/angepasst"
  - Vorschau mit dem Beispiel-Kürzel (vorher ganz unten unter beiden
    Vorlagen); ein Icon dahinter war kurz eingebaut und wurde verworfen
    (14.12.2026), weil die Statuszeile dasselbe sagt
  - Statuszeile unter der Vorschau (seit 14.12.2026, ersetzt die vorher
    meist leere Fehlerzeile): "Vorlage in Ordnung." im Grün der positiven
    Zahlen im Übersichts-Grid (`AppSettings::logColorAt(5)`) oder der Fehler
    im dunkleren Rot der negativen Zahlen (`logColorAt(3)`; ebenso der
    Rahmen des URL-Felds) aus `validateTemplate()`, die seit v1.35.0 auch den Schlüssel-Text selbst
    ablehnt; ein Fehler auf irgendeinem Reiter sperrt "Speichern"
- eine Verwendung ohne Vorlage (EODHD-Kurs) sieht seit 14.12.2026 genauso
  aus (Nessies Vorgabe: beide Reiter gleich), nur gesperrt und mit
  angepasster Ausgabe: Feld und "Standard" gesperrt, Hinweis "Keine Vorlage
  für diese Verwendung.", Vorschau "—", Statuszeile grau
  "Von EODHD noch nicht unterstützt."
- unten "Genutzt von"

Breite seit 14.12.2026: Mindestbreite 900 (vorher 720), Startbreite 1200,
damit lange Vorlagen und Vorschauen lesbar sind. Die Starthöhe kommt aus
`heightForWidth(1200)`: Vorschau und "Genutzt von" brechen um, und
`sizeHint()` rechnet sie für eine schmale Breite, was unten viel leeren
Platz ließ.

Vorschau mit maskiertem Schlüssel (Nessies Wunsch 13.12.2026): Beide
Vorschauen — Aktien-Dialoge (`DataSourceEditor`) und dieser Dialog — laufen
über `ShareApiSource::maskedPreviewUrl()`. Bei Quellen mit Schlüssel als
Abfrage-Parameter (EODHD `api_token`) wird `api_token=***` angehängt, an
derselben Stelle wie im Parser (`QUrlQuery::addQueryItem()`, also hinten),
z. B. `…/eod/LU1508476725.EUFUND?fmt=json&from=2025-12-13&api_token=***`.
Die URL lässt sich so kopieren und nach Einsetzen des Schlüssels mit curl
testen; der echte Schlüssel erscheint nie. Bei Quellen mit Header
`X-API-KEY` (Yahoo, OnVista) bleibt die URL ohne Schlüssel, der Tooltip
(`previewKeyHint()`) nennt den Header.
- "Genutzt von": Aktien des geöffneten Portfolios je Verwendung, davon mit
  eigener URL (`MainWindow::apiSourceUsage()`); ohne Portfolio "Kein
  Portfolio geöffnet – Nutzung unbekannt."

Menü (Variante 2, Nessies Entscheidung 12.12.2026): "API-Einstellung" behält
"Yahoo Finance..." und "EODHD..."; beide rufen
`MainWindow::openApiSettings()` und öffnen den Dialog auf dem passenden
Reiter. Gespeichert wird im Dialog (`applyToSettings()`): Schlüssel und je
Vorlage nur die Abweichung. Die Aktien-Dialoge zeigen Vorschau und
Umstell-Hinweis danach automatisch mit den neuen Vorlagen, weil sie
`effectiveTemplate()` lesen.

#### Callback onMarketValuesUpdated()

Bei `ParserErrorCode::Finished`:

1. Kurs aus `state.searchResult["Price"]` extrahieren und mit `QLocale::c().toDouble()`
   nach `double` konvertieren — der Parser liefert Punkt als Dezimaltrenner (`"274.5000"`),
   unabhängig von der System-Locale.
2. `prevDayPrice` aus `DailyValuesRepository::findByShareAndDateRange()` —
   letzter Eintrag mit Datum < heute → `closingPrice()`.
3. `ShareRepository::updatePrice(guid, curPrice, prevDayPrice, now)` und
   `ShareRepository::updateLastInternetUpdate(guid, now)` in DB speichern.
4. Beide Grid-Zeilen (FinalValueTable + MarketValueTable) aktualisieren —
   Kurs- und Prozent-Performance-Spalten **sowie** die Entwicklungs-Icons
   (`PrevDayChart`, `CompleteChart`) über dieselbe lokale `devIcon`-Lambda,
   die auch `populatePortfolioTables()`/`updatePortfolioFooters()` verwenden
   (Bugfix 06.07.2026 — siehe unten).
5. Statusmeldung: `"Kurswert aktualisiert: <Name> — <Kurs>"`.
6. `m_marketDone = true` → wenn auch `m_dailyDone`, `onRefreshShareFinished()` aufrufen.

Bei Fehler (`lastErrorCode < NoError`): Fehlermeldung, `m_errorOccurred = true`,
`m_marketDone = true` — den DailyValues-Parser **nicht** abbrechen, er läuft
unabhängig weiter. Erst wenn beide fertig sind, wertet `onRefreshShareFinished()`
den Fehler aus und stoppt die Queue.

#### Callback onDailyValuesUpdated()

Bei `ParserErrorCode::Finished`:

1. `ShareRepository::updateLastInternetUpdate(guid, now)` in DB speichern
   (Feature 21.07.2026 — siehe @note unten).
2. `state.dailyValuesList` nach `QList<DailyValuesObject>` konvertieren
   (GUID aus `m_refreshShare.guid()`).
3. `DailyValuesRepository::upsertList(objects, &stats)` — Transaktion; jeder
   Datensatz wird gegen den bestehenden DB-Eintrag verglichen
   (`findByShareAndDate()` + `valuesEqual()`, Toleranz `1e-9`). Neue/geänderte
   Zeilen werden per `INSERT OR REPLACE` geschrieben, unveränderte Zeilen
   übersprungen (kein DB-Write). Rückgabe der Zähler in
   `DailyValuesRepository::UpsertStats` (`fetched`/`inserted`/`updated`/`unchanged`).
4. Statusmeldung: `"Tageswerte aktualisiert: <Name> — <N> Einträge geholt
   (Eingefügt: X / Aktualisiert: Y / Unverändert: Z)"`.
5. `m_dailyDone = true` → wenn auch `m_marketDone`, `onRefreshShareFinished()` aufrufen.

Bei Fehler: analog zu `onMarketValuesUpdated()` — `m_errorOccurred = true`,
`m_dailyDone = true`, MarketValues-Parser läuft unabhängig weiter.

@note **Feature (21.07.2026):** `updateLastInternetUpdate()` wurde bisher nur
von `onMarketValuesUpdated()` aufgerufen — ein reiner
`ShareUpdateType::DailyValues`-Refresh hinterließ dadurch nie eine Spur in
`shares.last_internet_update`, obwohl der Internet-Zugriff erfolgreich war.
`onDailyValuesUpdated()` ruft den Aufruf jetzt ebenfalls unbedingt bei
`Finished` auf — auch wenn `dvList` leer ist oder der nachfolgende Upsert
fehlschlägt, da bereits der erfolgreiche Internet-Abruf selbst zählt (gleiche
Semantik wie bei `onMarketValuesUpdated()`, das `updateLastInternetUpdate()`
ebenfalls unabhängig vom Erfolg der nachfolgenden `updatePrice()`-Persistenz
aufruft). Grund: `ShareRepository::maxLastInternetUpdate()` (siehe Abschnitt
"Portfolio-Label" unten) soll jede Art erfolgreicher Aktualisierung
widerspiegeln, nicht nur Kurswert-Refreshs.

@note Die OnVista-API liefert JSON-Keys in camelCase (`datetimeLast`, `first`,
`last`, `high`, `low`, `volume`). `OnVistaObjects::HistoryData::fromJson()` und
`RealTimeData::fromJson()` verwenden entsprechend camelCase-Keys — nicht PascalCase.

#### Methode onRefreshShareFinished() — Footer-Aktualisierung

Wird aufgerufen sobald sowohl `m_marketDone` als auch `m_dailyDone` für die
aktuelle Aktie `true` sind (siehe oben) — d.h. sobald die Aktie **vollständig**
angefragt wurde (Kurswert- und/oder Tageswerte-Parser, je nach
`ShareUpdateType`, sind durchgelaufen).

Ablauf bei Erfolg (`m_errorOccurred == false`):

1. `refreshPortfolioFooters()` — rekonstruiert `QList<ShareValues>` für
   **alle** Aktien frisch aus der DB (`ShareRepository::findAll()` +
   `ShareCalculator::compute()` je Aktie) und ruft damit
   `updatePortfolioFooters()` auf. Dadurch werden beide Footer (Depotwert-
   und Marktwert-Tab) sofort nach jeder einzelnen Aktie neu berechnet — nicht
   erst am Ende von "Alle aktualisieren". Direkt im Anschluss wird auch
   `updatePortfolioLabel(m_finalValueTable->rowCount(),
   formatLastPortfolioUpdate())` aufgerufen (Feature 21.07.2026), sodass die
   "Letzte Aktualisierung" im Portfolio-Label während "Alle aktualisieren"
   live nach jeder Aktie mitzieht statt erst nach einem Neuladen — siehe
   Abschnitt "Portfolio-Label" unten.
2. Im "Alle aktualisieren"-Modus (`m_updateAllFlag == true`) und solange die
   Queue nicht leer ist: nächste Aktie via `startRefreshForShare()` starten
   (welches wiederum `selectShareRow()` für die neue Aktie aufruft).
3. Andernfalls (Queue leer oder Einzel-Refresh): `m_updateAllFlag` wird
   **vor** dem Aufruf von `finaliseRefresh()` zwischengespeichert, da
   `finaliseRefresh()` es zurücksetzt. War es `true` — d.h. der komplette
   "Alle aktualisieren"-Lauf ist soeben ohne Fehler zu Ende gegangen — wird
   im Anschluss an `finaliseRefresh()` `selectFirstShareRow()` aufgerufen,
   sodass das Grid wieder die erste Aktie zeigt statt der zuletzt
   aktualisierten. War es `false` (abgeschlossener Einzel-Refresh), bleibt
   die Selektion unverändert auf der gerade aktualisierten Aktie stehen.
   Direkt im Anschluss wird `playUpdateFinishedSound()` aufgerufen (Feature
   21.07.2026) — genau an dieser Stelle, also einmal pro abgeschlossenem
   Lauf (Einzel-Refresh oder Ende von "Alle aktualisieren"), nie pro
   einzelner Aktie innerhalb der Queue. Da dieser gesamte Zweig nur bei
   `m_errorOccurred == false` erreicht wird, spielt der Sound ausschließlich
   bei erfolgreichem Abschluss.

Bei Fehler (`m_errorOccurred == true`) wird die Queue geleert und direkt
`finaliseRefresh()` aufgerufen — der Footer wird in diesem Fall **nicht**
aktualisiert, da die Aktie nicht vollständig (beide Parser fehlerfrei)
angefragt wurde. `selectFirstShareRow()` wird in diesem Zweig **nicht**
aufgerufen — die Selektion bleibt auf der Aktie stehen, die zuletzt via
`selectShareRow()` markiert wurde, also der Aktie, bei der der Fehler
auftrat. So ist sofort ersichtlich, welche Aktie das Problem verursacht hat.

`refreshPortfolioFooters()` ist bewusst von `updatePortfolioFooters()`
getrennt: Letztere nimmt eine bereits vorliegende `QList<ShareValues>`
entgegen (z.B. aus `populatePortfolioTables()`), Erstere lädt die Liste
für den Refresh-Flow eigenständig neu, da zum Zeitpunkt von
`onRefreshShareFinished()` keine vollständige Werteliste vorliegt — nur
die einzelne soeben aktualisierte Aktie ist bekannt (`m_refreshShare`), die
Footer-Summen sind aber portfolioweite Aggregate.

#### Methode onRefreshAll() — Alle aktualisieren

Lädt alle Shares via `ShareRepository::findAll()`, filtert `updateType() == None`
heraus und befüllt `m_refreshQueue`. Startet dann die erste Aktie via
`startRefreshForShare()`. Nach jedem vollständigen Abschluss einer Aktie
(beide Parser fertig) ruft `onRefreshShareFinished()` automatisch die nächste
aus der Queue ab.

Fehlerverhalten: Wenn mindestens ein Parser fehlschlug (`m_errorOccurred`),
wird die Queue in `onRefreshShareFinished()` geleert und die Aktualisierung
gestoppt — alle nachfolgenden Aktien werden nicht mehr abgerufen. Der jeweils
andere Parser der aktuellen Aktie wird dabei **nicht** abgebrochen, er darf
noch regulär abschließen.

Grid-Selektion: Jede Aktie der Queue wird beim Start via `selectShareRow()`
im Grid selektiert (siehe oben) — das Grid zeigt also fortlaufend, welche
Aktie gerade angefragt wird. Endet der Lauf erfolgreich (Queue leer, kein
Fehler), springt die Selektion via `selectFirstShareRow()` zurück auf die
erste Zeile. Bricht der Lauf wegen eines Fehlers ab, bleibt die Selektion
auf der fehlgeschlagenen Aktie stehen.

#### Methode onDeleteShare() — Aktie entfernen

Liest GUID und Name aus der selektierten Zeile (GUID via `Qt::UserRole` in Spalte 0).
Zeigt einen `OwnMessageBox::question`-Dialog mit dem Hinweis dass alle zugehörigen
Käufe, Verkäufe, Dividenden und Kosten ebenfalls gelöscht werden.
Bei Bestätigung delegiert der Slot an `ShareRepository::remove(guid)` — der Cascade-Delete
über Foreign Keys löscht alle verknüpften Datensätze automatisch.
Bei Fehler: `OwnMessageBox::critical` mit DB-Fehlermeldung.
Bei Erfolg: Tabellen neu laden, Aktionen deaktivieren, Statusmeldung + `qInfo()`-Log.

#### Methode createBackup(portfolioPath) — Backup-Erstellung

Private Hilfsmethode, aufgerufen an zwei Stellen — beim App-Start direkt nach
erfolgreichem Laden des Portfolios aus `AppSettings`, sowie in `onOpenPortfolio()`
direkt nach erfolgreichem `Database::instance().open()`.

Namensschema: `Backup_<Dateiname>_YYYY_MM_DD_HH_mm_ss.db` —
Beispiel: `ShareList.db` → `Backup_ShareList_2026_06_16_21_59_30.db`

Backup-Rotation: Maximal 5 Backups werden behalten. Der ISO-8601-Timestamp im Dateinamen
garantiert korrekte lexikographische Sortierung — älteste Datei = erster Eintrag.
Überzählige Backups werden nach erfolgreichem Kopieren gelöscht.

Threading: Der Kopiervorgang läuft in einem `QThread` via `BackupWorker` —
der UI-Thread bleibt während des gesamten Kopiervorgangs reaktionsfähig.
Der Benutzer sieht einen `%BackupProgressDialog` mit Fortschrittsbalken und Abbrechen-Button.
Bei Abbruch wird die unfertige Backup-Datei gelöscht.

@note Die Kopie ist eine Dateikopie der `.db`. Das ist nur deshalb
konsistent, weil zum Zeitpunkt von `createBackup()` seit dem Öffnen noch
nichts geschrieben wurde: im WAL-Modus lägen frische Änderungen zunächst in
der `-wal`-Datei, die nicht mitkopiert wird. Wer künftig vor dem Backup
schreibt, muss das berücksichtigen. Die Depotnummer-Migration schreibt genau
dort und legt deshalb ihre eigene Sicherung per `VACUUM INTO` an (siehe
"Depotnummern im alten Format (Nummer - Bank)" unter "Datenbankschema").

---

### BackupProgressForm-Details

Besteht aus zwei Klassen: `BackupWorker` und `BackupProgressDialog`.

`%BackupWorker` ist eine `QObject`-Subklasse die via `moveToThread()` in einem `QThread`
läuft. Sie kopiert die Quelldatei chunkweise (512 KB pro Schritt) via `QFile::read/write`,
emittiert `progress(bytesWritten, totalBytes)` nach jedem Chunk sowie
`finished(success, message)` bei Abschluss, Fehler oder Abbruch.
Der `%cancel()`-Slot setzt `m_cancelled = true` — der nächste Chunk-Durchlauf bricht dann
ab und die unfertige Zieldatei wird gelöscht.

`%BackupProgressDialog` ist ein modaler `QDialog` der `%BackupWorker` im Konstruktor startet
und alle Signals/Slots verbindet. Der Fortschrittsbalken zeigt `X MB von Y MB kopiert...`.
Der Abbrechen-Button ruft `BackupWorker::cancel()` via `Qt::QueuedConnection` auf.
Der `×`-Button in der Titelleiste ist deaktiviert — Schließen nur über Abbrechen oder
Fertigstellen möglich. Der Dialog schließt sich automatisch 800 ms nach dem
`finished()`-Signal. `%wasSuccessful()` gibt das Ergebnis zurück an `%createBackup()`.

Thread-Lifecycle:

@code{.unparsed}
BackupProgressDialog::ctor
    → BackupWorker::moveToThread(m_thread)
    → m_thread->start()
    → BackupWorker::run()       (im Thread)
    → finished() Signal
    → QThread::quit()
    → QObject::deleteLater()    (Worker + Thread)
@endcode

Destruktor-Sicherheit (Race-Fix): `onFinished()` (setzt `m_success`) und
`QThread::quit()` hängen am selben `BackupWorker::finished()`-Signal, laufen
im GUI-Thread aber als getrennte, queued Events ab. `wasSuccessful() == true`
bedeutet daher **nicht**, dass der Worker-Thread bereits tatsächlich beendet
ist (`isRunning() == false`) — nur dass `quit()` angefordert wurde. Wird der
Dialog in genau diesem Zwischenfenster zerstört (z.B. unmittelbar nachdem ein
Aufrufer `wasSuccessful()` als `true` sieht), würde `~QObject()` versuchen,
das `m_thread`-Kindobjekt zu zerstören während es noch läuft —
`"QThread: Destroyed while thread is still running"`, im schlimmsten Fall ein
Absturz.

`%BackupProgressDialog::~BackupProgressDialog()` löst das defensiv: falls
`m_thread` noch lebt, wird `quit()` (idempotent) plus ein blockierendes
`wait()` ausgeführt, bevor die Basisklassen-Destruktoren laufen. `m_thread`
ist dafür bewusst als `QPointer<QThread>` statt als roher `QThread*`
deklariert — der Thread entsorgt sich nach `finished()` selbst per
`deleteLater()`, ein roher Zeiger wäre im (häufigen) regulären Fall, in dem
der Thread schon fertig ist, ein Dangling-Pointer. `QPointer` wird dabei
automatisch `nullptr`, sobald das Objekt zerstört wurde, wodurch
`if (m_thread)` im Destruktor immer sicher ist.

Diese Absicherung greift unabhängig vom Aufrufer — sowohl im echten
`createBackup()`-Flow als auch in Tests, die den Dialog vor dem
800-ms-Auto-Close zerstören.

---

### ShareEditForm-Details

Das ShareEditForm ist vollstaendig nach dem MVP-Pattern implementiert und wird ueber den Editieren-
Button in der Toolbar geoeffnet.

`IViewShareEdit` — Accessoren für alle editierbaren Felder, `loadShare()`,
`setFirstBuyDate()`, `setCurrentVolume()`, `setDailyValuesRequired()`,
`setTotalBuys/Sales/ProfitLoss/Dividends/Brokerages()`, `showError()`, `acceptAndClose()`.

`IModelShareEdit` — `loadShare()`, `saveShare()`, alle Aggregate, `currentVolume()`, `firstBuyDate()`.

`ModelShareEdit` — Delegiert an alle fünf Repositories.

`PresenterShareEdit` — Lädt Share + Aggregate im Konstruktor. Emittiert
`openBuysRequested`, `openSalesRequested`, `openDividendsRequested`, `openBrokeragesRequested`.
Slot `refreshSummary()` → `populateSummary()`. Entscheidet zusätzlich über die
Sperre der Update-Typ-Auswahl (`setDailyValuesRequired()`) und blockiert in
`validateInput()` das Speichern eines unzulässigen Update-Typs — siehe
"Erledigt / Archiv", "Tageswert-Historie bei Bestand > 0 erzwingen".

`ViewShareEdit` — Nimmt `DocumentsConfig*` (wird an `ViewBuyEdit` / `ViewSaleEdit`
weitergereicht). Vier GroupBox-Bereiche (seit 13.12.2026): Allgemein,
"Datenquelle Markt-Werte", "Datenquelle Tages-Werte", Einnahmen/Ausgabe.
Alle Boxen sind wie in "Aktie hinzufügen" 700 px breit (vorher nur
Mindestbreite 640), die Datenquellen nutzen dieselben kurzen Beschriftungen
("Quelle:", "Webseite:", "API-Schlüssel:" in Grau) und darunter den
Umstell-Hinweis. Speichern/Schließen stehen nicht mehr als letzte Zeile in
"Allgemein", sondern unter allen Boxen wie in "Aktie hinzufügen".
Verschwindet oder erscheint eine Zeile (z. B. der Umstell-Hinweis nach "Auf
Kürzel … umstellen"), passt `fitHeightToContent()` die Höhe des Dialogs an
(`DataSourceEditor::changed()` → `sizeHint().height()` nach einem
`QTimer::singleShot(0)`). Angepasst wird nur, wenn sich die Inhaltshöhe
geändert hat, damit eine von Hand vergrößerte Höhe beim Tippen bleibt.
Die Beschriftungs-Spalte richtet jede GroupBox nach ihren eigenen
Beschriftungen aus; zwischen den Boxen stehen sie deshalb unterschiedlich weit
rechts. Das ist gewollt (Nessies Entscheidung 13.12.2026, gilt auch für
"Aktie hinzufügen"): Boxen mit kurzen Beschriftungen behalten mehr Platz für
die Felder. Eine gemeinsame Spaltenbreite über alle Boxen wurde ausprobiert
und verworfen.

#### Pencil-Buttons (Einnahmen / Ausgabe):

| Button | Aktion |
| ------ | ------ |
| Käufe | `ViewShareEdit::onEditBuys()` → öffnet `ViewBuyEdit` direkt |
| Verkäufe | `ViewShareEdit::onEditSales()` direkt |
| Dividenden | `ViewShareEdit::onEditDividends()` → öffnet `ViewDividendEdit` direkt |
| Kosten | `ViewShareEdit::onEditBrokerages()` → öffnet `ViewBrokerageEdit` direkt |

---

### ShareAddForm-Details

Das ShareAddForm ist vollstaendig nach dem MVP-Pattern implementiert.

`IViewShareAdd` — Eingabefelder als const-Accessoren, `setFieldOk()` / `setFieldError()` /
`onParseFinished()`, `setParseProgress()` / `setParseStatusIcon()` / `setUiBusy()`,
`hasMissingRequiredFields()` / `markMissingFieldsAsFailed()`, `showError()`, `acceptAndClose()`.

`IModelShareAdd` — `saveShareWithBuy()` (6 Parameter: Share, Buy, provision,
brokerFee, traderFee, reduction), `wknExists()`, `isinExists()`, `lastError()`.

`ModelShareAdd` — Speichert Share + Buy + Brokerage in einer SQLite-Transaktion.

`PresenterShareAdd` — Parse-Pipeline identisch zu `PresenterBuyEdit` (Referenzimplementierung).
Setzt `ShareUpdateType::Both` in `onSave()` explizit; der Dialog hat keine
Update-Typ-Auswahl, und eine neu angelegte Aktie hat wegen `volume() > 0` in
`validateInput()` immer Bestand — siehe "Erledigt / Archiv",
"Tageswert-Historie bei Bestand > 0 erzwingen".

`ViewShareAdd` — Linkes Formular in `QScrollArea` (700px) + rechte PDF-Vorschau.
Starthöhe (13.12.2026): nicht mehr fest 946 px, sondern nach dem Inhalt des
Formulars (`sizeHint()` des Formulars + Knopfleiste + Ränder), begrenzt auf
`screen()->availableGeometry()` abzüglich 40 px für den Fensterrahmen. So
erscheint auf normalen Bildschirmen keine Scrollbar; die `QScrollArea` bleibt
als Absicherung für kleine Bildschirme. Die Statuszeile des Dokuments hält
dafür von Anfang an 20 px frei, sonst würde das Formular beim Einlesen
wachsen. Die Datenquellen stehen seit 13.12.2026 in zwei GroupBoxen
"Datenquelle Markt-Werte" und "Datenquelle Tages-Werte" mit kurzen
Beschriftungen ("Quelle:", "Webseite:", "API-Schlüssel:"); beide baut
`createDataSourceGroup()` aus dem jeweiligen `DataSourceEditor`. Die
Fehlertexte für fehlende Angaben nennen weiter "Markt-Werte-Webseite" bzw.
"Tages-Werte-Webseite", weil sie ohne die Box verständlich sein müssen.
Numerische Felder: `QLineEdit` mit `QDoubleValidator`.
Abgeleitete Werte via `textChanged` → `recalcDerivedValues()`.

Statuszeile in ViewShareAdd:
`setVisible(false/true)` — funktioniert ohne Layout-Shift weil das `formPanel` in einer
`QScrollArea` steckt die `setWidgetResizable(true)` hat.

---

### Gemeinsame Validierungskonvention (alle Forms mit Pflichtfeldern)

```
onSave() im Presenter:
    if (view->hasMissingRequiredFields(missing)) {
        view->markMissingFieldsAsFailed();  // SearchFailed-Icons auf leere Felder
        return tr("Es fehlen noch Pflichtangaben.\n"
                  "Die fehlenden Felder sind in der Maske rot markiert.");
    }
    // dann fachliche Duplikat-Checks …
```

`QMessageBox::critical()` für alle Fehlermeldungen (nicht `warning`).

---

## Datenbankschema (SQLite)

@code{.unparsed}
shares          ← Stammdaten je Aktie (GUID, WKN, ISIN, Name, ...)
  │
  ├── buys              ← Kauftransaktionen
  ├── sales             ← Verkaufstransaktionen
  │   └── sale_buy_details  ← Beteiligte Käufe je Verkauf
  ├── brokerage         ← Gebühren (verknüpft mit buy oder sale)
  ├── dividends         ← Dividendenzahlungen
  ├── daily_values      ← Historische Kursdaten (OHLCV)
  └── share_splits      ← Aktiensplits (Datum, Verhältnis, Beleg), siehe "ShareSplitObject /
                           ShareSplitRepository / ShareSplitAdjuster" unten

share_tickers          ← mögliche Ticker je ISIN und Anbieter (seit Database 1.6.0)
share_ticker_searches  ← Suchstand je ISIN und Anbieter (seit Database 1.6.0)
                         beide ohne Fremdschlüssel auf shares, siehe
                         "Ticker-Liste je ISIN (EODHD)"

fx_rates               ← Devisen-Schlusskurse je Anbieter, Währung und Tag
                         (seit Database 1.7.0), ohne Fremdschlüssel, siehe
                         "Tageswerte in Fremdwährung"
@endcode

Alle Tabellen unter `shares` verwenden `TEXT`-GUIDs als Primärschlüssel; die
beiden Ticker-Tabellen hängen an der ISIN statt an einer Aktie und haben
eigene Schlüssel (siehe "Ticker-Liste je ISIN (EODHD)"); `fx_rates` hat den
Schlüssel (provider, currency, date) (siehe "Tageswerte in Fremdwährung"). Foreign Keys aktiviert
(`PRAGMA foreign_keys = ON`), WAL-Modus aktiv (`PRAGMA journal_mode = WAL`).

### Schema-Migration bestehender Portfolios (08.08.2026)

`Database::open()` ruft nacheinander `createSchema()` und `migrateSchema()` auf.
Die Aufteilung hat einen konkreten Grund.

`createSchema()` arbeitet durchgehend mit `CREATE TABLE IF NOT EXISTS`. Eine
komplett NEUE Tabelle kommt dadurch von selbst in bestehende Portfolios — genau
so ist `share_splits` beim ersten Öffnen nach Phase 1 der Aktiensplit-Behandlung
entstanden, ohne dass jemand etwas dafür tun musste. Bis dahin fiel nie auf,
dass dieselbe Anweisung eine neue SPALTE in einer bereits vorhandenen Tabelle
NICHT nachzieht: SQLite sieht die Tabelle, vergleicht die Spaltenliste nicht
und tut nichts. Jede Tabelle hatte ihre Spalten bis dahin von Geburt an.

Mit `share_splits.document` trat dieser Fall zum ersten Mal auf. `migrateSchema()`
schliesst die Lücke:

```cpp
static const ColumnMigration migrations[] = {
    { "share_splits", "document", "TEXT" },
};
```

`ensureColumn(table, column, definition)` liest `PRAGMA table_info(<table>)` und
setzt bei fehlender Spalte ein `ALTER TABLE … ADD COLUMN` ab. Eine nachgerüstete
Spalte ist damit eine Zeile in dieser Tabelle.

Bewusst OHNE Versionszähler in der Datenbank (etwa `PRAGMA user_version`): die
Prüfung "existiert die Spalte?" ist idempotent, braucht keinen zusätzlichen
Zustand und kann auch dann nicht aus dem Tritt geraten, wenn ein Portfolio eine
oder mehrere Versionen übersprungen hat. Ein Zähler müsste dagegen bei jedem
Sprung korrekt fortgeschrieben werden und wäre bei einem von Hand bearbeiteten
oder aus einem Backup zurückgespielten Portfolio unzuverlässig.

@note Was `ensureColumn()` NICHT kann: Spalten umbenennen, Typen oder
Constraints ändern, Spalten entfernen. SQLite verlangt dafür den Umweg über
eine Ersatztabelle (neu anlegen, kopieren, alte löschen, umbenennen). Das ist
hier bewusst nicht vorgesehen, solange es keinen konkreten Anlass gibt — die
Ersatztabellen-Variante ist deutlich fehleranfälliger und will einzeln
durchdacht sein. Ebenfalls von SQLite vorgegeben: `ADD COLUMN` darf weder
`PRIMARY KEY` noch `UNIQUE` enthalten und bei `NOT NULL` keinen Default
vermissen lassen.

### Depotnummern im alten Format (Nummer - Bank) (Bugfix 18.09.2026)

Nessies Bugreport: der Dividenden-Dialog blockierte das Speichern mit
"Bestand am 10.08.26: 0,0000 Stk." und "Berücksichtigt wurden 0 Käufe und 0
Verkäufe", obwohl im Depot 25 Stück lagen. `DividendVolumeChecker` rechnete
richtig; die Daten passten nicht. Die alte C#-Anwendung hatte die
Depotnummer als "8006189848 - ING diba" abgelegt, `PortfolioImporter`
übernahm das 1:1 (in Nessies `ShareList.xml`: 491-mal ING, 15-mal DKB). Die
heutigen Formulare speichern dagegen nur die Nummer aus `Documents.xml` —
seit der Klarstellung vom 25.08.2026 der eindeutige Schlüssel eines Depots,
der Bankname ist reiner Anzeigetext. Jeder Vergleich über die Depotnummer
ging an den importierten Datensätzen vorbei: die Bestandsprüfung am Ex-Tag
genauso wie die FIFO-Zuteilung eines neuen Verkaufs
(`loadAvailableBuysForDepot()`), die dort nur nicht mit einer Meldung
auffällt, sondern mit fehlenden Lots.

Die Regel steht in `app/core/DepotNumberNormalizer.h` (header-only, bei der
Database-Bibliothek, weil der Importer sie ohnehin einbindet): aus
`<Ziffern> - <Text>` wird `<Ziffern>`. Alles andere bleibt unverändert — ein
Wert ohne " - ", ein Wert mit Buchstaben vor " - ", ein Bindestrich ohne
Leerzeichen. Führende Nullen bleiben erhalten, die Nummer ist Text. Zwei
Aufrufer, keine Kopie der Regel: die Migration hier und `PortfolioImporter`
(siehe "XML-Import-Tool", Fall 5 unter "Bekannte Datenqualitätsprobleme").

Die Migration ist eine Daten-, keine Spaltenmigration und hängt deshalb nicht
in der Tabelle `migrations[]`, sondern als eigener Schritt
`migrateDepotNumbers()` am Ende von `migrateSchema()`:

1. Kandidaten aus `buys`, `sales` und `dividends` sammeln. SQL filtert nur grob
   vor (`LIKE '% - %'`), entschieden wird in `normalize()`. Ohne Kandidaten
   endet der Schritt sofort — kein Bericht, keine Sicherung. Damit ist er
   idempotent, ohne einen Versionszähler zu brauchen (gleiche Begründung wie
   bei `ensureColumn()` oben).
2. Sicherung per `VACUUM INTO` neben die Portfolio-Datei. Schlägt sie fehl,
   wird nicht umgestellt.
3. Umstellung in einer Transaktion, bei jedem Fehler vollständiger Rollback.

Ein Fehlschlag lässt `open()` bewusst nicht scheitern: das Portfolio bleibt
benutzbar wie vor dem Bugfix, und beim nächsten Öffnen wird es erneut
versucht.

Warum eine eigene Sicherung statt des Start-Backups aus
`MainWindow::createBackup()`: jenes läuft erst nach `Database::open()` und
hätte damit schon den umgestellten Stand gesichert. Es ist ausserdem eine
Dateikopie der `.db`; im WAL-Modus liegen frisch geschriebene Änderungen aber
zunächst in der `-wal`-Datei daneben. `VACUUM INTO` schreibt dagegen über die
offene Verbindung einen konsistenten Schnappschuss, WAL-Inhalt eingeschlossen,
und zwar genau dort, wo er gebraucht wird: unmittelbar vor dem `UPDATE`. Die
Sicherung entsteht unabhängig von den Backup-Einstellungen, weil sie die
einzige Rückfallebene für eine nicht umkehrbare Änderung ist (Nessies
Entscheidung 18.09.2026).

Dateiname: `<Name>_vor_Depotnummer_Migration_<yyyy_MM_dd_HH_mm_ss>.<Endung>`,
z. B. `ShareList_vor_Depotnummer_Migration_2026_09_18_14_30_00.db`. Er beginnt
bewusst mit dem Portfolionamen und enthält damit kein `_ShareList_` — die
Rotation in `createBackup()` filtert nach `*_<Name>_*.<Endung>` und würde die
Sicherung sonst beim nächsten Start mit wegrotieren. Das Backup-Verzeichnis
aus den Einstellungen gilt hier nicht: die Database-Bibliothek kennt
`AppSettings` nicht und soll es auch nicht.

Die Bibliothek hat keine Oberfläche. Sie hält das Ergebnis als
`DepotNumberMigrationReport` fest (Anzahl je Tabelle, vorkommende
Ersetzungen, Sicherungspfad, Fehlertext), abrufbar über
`Database::depotNumberMigrationReport()` und bei jedem `open()`
zurückgesetzt. `MainWindow::reportDepotNumberMigration()` liest ihn nach dem
Programmstart und nach `onOpenPortfolio()`: immer eine Zeile im
Meldungsbereich, bei freigeschalteten Start-Dialogen zusätzlich ein Hinweis,
dessen Text `buildDepotNumberMigrationMessage()` baut. Der Text nennt was
(Anzahl), warum (Bankname im Schlüssel, Bestandsprüfung und FIFO finden die
Einträge nicht), wie (Nummer vor dem Bindestrich, mit den tatsächlichen
Ersetzungen) und wo die Sicherung liegt — Nessies Vorgabe, der Benutzer solle
"vor allem warum und wie" erfahren.

@note Belegwerte (Stückzahl, Kurs, Datum) bleiben unberührt; die
Depotnummer ist ein Zuordnungsschlüssel, kein Wert von der Abrechnung. Die
Beleg-Wahrheit ist davon nicht betroffen.

---

## Repository-Schicht

Alle 7 Repositories sind implementiert: `ShareRepository`, `BuyRepository`,
`SaleRepository`, `DividendRepository`, `BrokerageRepository`, `DailyValuesRepository`,
`ShareSplitRepository`.

Verbindungsregel: Immer `QSqlDatabase::database(Database::connectionName())` —
niemals `QSqlDatabase::database()` ohne Argument (gibt ungültige Default-Verbindung).

### ShareSplitObject / ShareSplitRepository / ShareSplitAdjuster (Aktiensplit-Behandlung, Phase 1: 07.08.2026, Phase 2a/2b/2c: 07.08.2026)

Grundlage für "Aktiensplits werden nicht behandelt" (seit 25.08.2026 unter
"Erledigt / Archiv"). Phase 1 legte reines Datenmodell und Rechenkern ohne
jede sichtbare Änderung an; Phase 2a wendet den Rechenkern in
`ShareCalculator` an (siehe eigenen Absatz unten), Phase 2b in den
Chart-Modellen `ModelPortfolioChart`/`ModelChart` (ebenfalls eigener Absatz
unten), Phase 2c in der FIFO-Verkaufszuteilung (`SaleFifoAllocator`,
ebenfalls eigener Absatz unten) — damit ist die Umrechnung an allen Stellen
angewendet, an denen Käufe, Verkäufe oder Tageswerte in Berechnungen
einfliessen. Phase 3a ergänzte die Erfassungsmaske (`ShareSplitsForm`, siehe
eigenen Abschnitt unten). Phase 3b (Split-Hinweis in den Editier-Dialogen),
Phase 3c (Marker und Summen in den Übersichtstabellen) und Phase 4
(Nachprüfung des `prices_adjusted`-Zustands) kamen bis zum 20.08.2026 dazu;
seit dem 25.08.2026 ist die Behandlung vollständig — siehe "Erledigt /
Archiv".

`share_splits` (Schema siehe oben): eigene GUID je Split, wie bei
`BuyObject`/`BrokerageObject` — nicht wie bei `DailyValuesObject` mit
zusammengesetztem Primärschlüssel — plus `UNIQUE(share_guid, date)`, da zwei
Splits derselben Aktie am selben Tag fachlich keinen Sinn ergeben.
`ratio_new`/`ratio_old` bilden das Verhältnis ab (20:1-Split →
`ratio_new=20, ratio_old=1`; Reverse-Split 1:10 → `ratio_new=1,
ratio_old=10`). `prices_adjusted` ist je Split gesetzt (Nessies Entscheidung
07.08.2026), nicht je Aktie — bei mehreren Splits derselben Aktie kann die
Kurshistorie unterschiedlich weit bereinigt vorliegen, je nachdem wann und
mit welchem Anbieter sie zuletzt abgerufen wurde.

`ShareSplitObject::factor()` = `ratioNew / ratioOld`. `ShareSplitRepository`
folgt exakt dem Muster von `BrokerageRepository`/`DailyValuesRepository`
(`findByShare()` sortiert nach Datum aufsteigend, `insert()`/`update()`/
`remove()`/`removeByShare()`, `lastError()`), ergänzt um `existsForDate()`
als Vorgriff auf die künftige Split-Erfassungsmaske (Phase 3).

`ShareSplitAdjuster` (`app/utils`, zustandslos, vollständig datenbankfrei —
gleicher Stil wie `PortfolioSeriesCalculator`) ist die zentrale
Umrechnungslogik:

- `volumeFactor(splits, date)` — Produkt aller `factor()` von Splits mit
  einem Datum ECHT NACH `date`. Gilt für Transaktionen (`buys`/`sales`), die
  immer in der Beleg-Skala vorliegen.
- `priceFactorForHistory(splits, date)` — dieselbe Kumulierung, aber nur über
  Splits mit `pricesAdjusted() == false`. Ein bereits bereinigter Split zeigt
  in der Kurshistorie keinen Sprung mehr und darf daher nicht zusätzlich
  herausgerechnet werden.
- `adjustedVolume()`, `adjustedTransactionPrice()`, `adjustedHistoryPrice()`
  als dünne Hüllen um die beiden Faktor-Funktionen.

@note **Grundinvariante:** `Stückzahl × Preis` bleibt über einen Split hinweg
exakt gleich — ein Split schafft weder Gewinn noch Verlust, er zerlegt oder
bündelt nur die Stückelung. Einzahlung, Kaufwert, Verkaufserlös, Gebühren,
Steuern und Dividendensummen bleiben deshalb von einem Split gänzlich
unberührt; nur Stückzahl und Kurs je Stück werden umgerechnet. Die
Datenbank speichert dabei durchgehend die Beleg-Wahrheit (Nessies
Entscheidung 07.08.2026) — `buys`/`sales`/`daily_values` werden bei einem
erfassten Split NICHT physisch umgeschrieben, die Umrechnung passiert
ausschliesslich zur Laufzeit. Editier-Dialoge zeigen deshalb künftig immer
den Beleg mit einem Hinweis auf den Splittag ("Split 20:1 am 18.07.2022 —
entspricht 100 Stück à 50,15 €"); Grid, Charts und Detailansicht zeigen
bereinigt.

#### Anwendung in ShareCalculator (Phase 2a, 07.08.2026)

`ShareCalculator::compute()` lädt die Splits der Aktie zusätzlich über ein
eigenes `ShareSplitRepository`-Member und rechnet `volume`, `volumeSold` und
`price` jedes Kaufs bzw. jedes Verkaufs vor jeder weiteren Berechnung über
`ShareSplitAdjuster` auf die heutige Skala um — `curPrice`/`prevDayPrice`
sind bereits heutige Skala (Live-Kurs), `curValue` braucht also einen ebenso
umgerechneten Bestand. `volume` und `volumeSold` eines Kaufs werden mit
demselben, vom Kaufdatum abhängigen Faktor skaliert, wodurch der Anteil
`remVol/volume` — und damit die bestehende Pro-Lot-Zuordnung von
Brokerage/Rabatt aus "SalesForm-Details"/"BuysForm-Details" — unverändert
bleibt. Brokerage, Rabatt und Steuern sind reine Geldbeträge und werden
nicht skaliert.

Ohne gespeicherte Splits liefert `ShareSplitAdjuster` überall den Faktor
1,0; Division/Multiplikation mit 1,0 ist in IEEE 754 bitgenau, das Verhalten
ist für alle bestehenden Portfolios also exakt identisch zum Stand vor
dieser Änderung — bestätigt durch die vollständig unveränderten
Bestandstests in `tst_sharecalculator.cpp`.

#### Anwendung in ModelPortfolioChart / ModelChart (Phase 2b, 07.08.2026)

Beide Modelle bekommen ein eigenes `ShareSplitRepository`-Member, exakt wie
`ShareCalculator` in Phase 2a. Die Umrechnung passiert ausschliesslich
innerhalb der Modelle — an `IModelChart`/`IModelPortfolioChart` ändert sich
nichts, der Presenter erwartet ohnehin fertige, korrekte Werte und weiss
nichts von Splits. `PortfolioSeriesCalculator` bleibt dadurch vollständig
unangetastet: er bekommt bereits split-bereinigte `PortfolioBuyEvent`/
`PortfolioSaleEvent`/`PortfolioPriceEvent`-Werte herein und bleibt so
zustandslos und split-unbewusst, wie er ohnehin schon dokumentiert ist
("Das Laden übernimmt ModelPortfolioChart").

`ModelPortfolioChart::loadPortfolioInput()`: pro Aktie werden die Splits
einmal geladen, dann `PortfolioBuyEvent`/`PortfolioSaleEvent` über
`ShareSplitAdjuster::adjustedVolume()`/`adjustedTransactionPrice()`
umgerechnet (Datum = jeweiliges Kauf-/Verkaufsdatum) und
`PortfolioPriceEvent` über `adjustedHistoryPrice()`. Dividenden
(`payoutWithTaxes`) und Kosten (`brokerageReduction`) sind Geldbeträge und
bleiben unangetastet.

`ModelChart`: `heldVolumeSeries()` rechnet jeden Kauf/Verkauf vor der
Summierung um — sonst genau der ursprüngliche Alphabet-Bug (Bestand springt
am Splittag). `latestBuy()`/`latestSale()` und `buysInRange()`/
`salesInRange()` rechnen den Kaufpreis (und bei den Range-Varianten auch die
im Hover-Tooltip gezeigte Stückzahl) um. `loadDailyValues()` gibt für jeden
Tageswert ein neu konstruiertes `DailyValuesObject` mit über
`adjustedHistoryPrice()` umgerechneten OHLC-Werten zurück.

@note **Randentscheidung zum Handelsvolumen:** `daily_values.volume`
("Gehandelte Anteile", eigene Chart-Serie) wird mit demselben
`priceFactorForHistory`-Faktor umgerechnet wie die Kurse — Annahme:
Handelsvolumen kommt vom selben Datenfeed wie die Kurse und hat denselben
Bereinigungszustand. Es gibt dafür kein eigenes `prices_adjusted`-Flag.
Ohne diese Umrechnung stünde am Splittag ein Sprung im Volumen-Chart, der
optisch genau das Symptom wäre, das diese Funktion beheben soll.

Ohne gespeicherte Splits ist das Verhalten beider Modelle bitgenau identisch
zum Stand vor dieser Änderung (Faktor 1,0 überall).

**Testabdeckung bewusst asymmetrisch:** `ModelPortfolioChart` hat eine neue
Testklasse `TestModelPortfolioChart` in `tst_portfoliochartform.cpp`
bekommen, die gegen eine echte In-Memory-SQLite-Datenbank läuft (die
Link-Abhängigkeiten für Qt6::Sql/Database waren dort ohnehin schon vorhanden,
siehe "Build-Struktur"). Für `ModelChart` wurde bewusst darauf verzichtet:
`tst_chartform` ist als DB-freies Ziel angelegt (nur Fakes, kein Qt6::Sql,
keine Database-Bibliothek), und eine echte DB-Testabdeckung hätte diese
Trennung für das gesamte Ziel aufgehoben. Die Split-Umrechnung in
`ModelChart` nutzt ausschliesslich dieselben, bereits unabhängig getesteten
`ShareSplitAdjuster`-Funktionen nach demselben, in `ModelPortfolioChart`
bereits DB-getesteten Muster — eine eigene DB-Testabdeckung für `ModelChart`
wäre ein sinnvoller eigener Testziel-Zuschnitt (analog `tst_sharecalculator`),
aber ein separater Schritt.

#### SaleFifoAllocator und die FIFO-Verkaufszuteilung (Phase 2c, 07.08.2026)

`app/utils/SaleFifoAllocator.h` — zustandslos, vollständig datenbankfrei,
gleicher Stil wie `ShareSplitAdjuster`/`PortfolioSeriesCalculator`. Ersetzt
die vormals dreifach duplizierte FIFO-Zuteilungsschleife in
`PresenterSaleEdit::onSave()`, `PresenterSaleEdit::refreshDerivedValues()`
(Live-Vorschau) und `ViewSaleEdit::onShowDetails()` (Details-Dialog).

`SaleFifoAllocator::allocate(saleVolume, saleDate, availableBuysOldestFirst,
splits)` rechnet Verkaufsmenge und jede Kauf-Restmenge intern über
`ShareSplitAdjuster::adjustedVolume()` auf die heutige Skala um (die
gemeinsame Vergleichsbasis, unabhängig davon, wie viele Splits zwischen
Kauf- und Verkaufsdatum liegen), und rechnet das je Kauf zugeteilte Stück
über die neue Umkehrfunktion `ShareSplitAdjuster::belegVolume()` wieder
zurück auf DESSEN EIGENE Beleg-Skala. `FifoAllocationRow.volume` liegt damit
konsequent in der Beleg-Skala des referenzierten Kaufs — passt direkt zu
`buyPrice` (`buy.price()`, unverändert) und `ModelSaleEdit::addSale()`/
`updateSale()`/`removeSale()` können dadurch **unverändert** bleiben
(`buy.volumeSold() += detail.volume()` bzw. `-=` rechnet weiterhin richtig,
egal ob ein Split zwischen Kauf und Verkauf liegt).

Zwei neue `IModelSaleEdit`-Methoden versorgen die Zuteilung mit ihren
Eingaben:

- `loadSplits(shareGuid)` — reiner Passthrough zu `ShareSplitRepository`.
- `loadAvailableBuysForDepotExcludingSale(shareGuid, depotNumber,
  excludeSaleGuid)` — wie `loadAvailableBuysForDepot()`, bucht aber die
  Anteile von `excludeSaleGuid` vorher virtuell zurück. Notwendig, weil
  `buy.volumeSold()` in der Datenbank bis zum tatsächlichen Speichern noch
  den ALTEN Verkauf widerspiegelt — ohne die Rückbuchung würde eine
  FIFO-Neuberechnung beim Bearbeiten gegen einen künstlich verkleinerten
  Bestand rechnen. Ein Kauf, den der bearbeitete Verkauf bereits
  vollständig aufgebraucht hat und der deshalb NICHT in der
  "verfügbar"-Liste steht, wird mit der zurückgebuchten Restmenge wieder
  aufgenommen — sonst würde er bei der Neuzuteilung fälschlich fehlen.

@note **Bugfix mit erledigt (Nessies Entscheidung 07.08.2026):**
`PresenterSaleEdit::onSave()` übernahm beim Bearbeiten des jüngsten
Verkaufs bisher unverändert die gespeicherten `SaleBuyDetails`, selbst wenn
sich die Verkaufsmenge im Formular geändert hatte — ein von Splits
unabhängiger, vorbestehender Bug. Die FIFO-Zuteilung wird jetzt in jedem
Fall frisch berechnet (`onSave()`, `refreshDerivedValues()` als Live-
Vorschau, `ViewSaleEdit::onShowDetails()`), sobald der bearbeitete Verkauf
der jüngste ist. Für ältere, nicht editierbare Verkäufe bleibt es bei der
gespeicherten Zuteilung, da deren Felder ohnehin gesperrt sind.

`ViewSaleEdit::onShowDetails()` zeigt seither durchgängig auf heutiger
(split-bereinigter) Skala an — dieser Dialog ist eine berechnete Übersicht
über ggf. mehrere Lots, keine Beleg-Abschrift, und nur so bleiben Summen
über mehrere Lots hinweg sinnvoll, auch wenn ein Split zwischen zwei Lots
liegt. `IViewSaleEdit::setSplits()` versorgt die View einmalig (im
Presenter-Konstruktor, analog `setAllBuys()`) mit den Splits der Aktie.

---

## Konfiguration

### AppSettings (app/config/AppSettings.h/.cpp)

INI-Datei neben der Executable. Singleton `AppSettings::instance()`.

### WebSitesConfig / DocumentsConfig

XML-Konfigurationsdateien (`WebSites.xml`, `Documents.xml`) neben der Executable.
`DocumentsConfig` wird beim Start in `MainWindow` geladen (`m_documentsConfig`) und
als Zeiger an `ViewShareEdit` → `ViewBuyEdit` → `PresenterBuyEdit` sowie
`ViewShareEdit` → `ViewSaleEdit` → `PresenterSaleEdit` weitergereicht.
`ViewDividendEdit` nimmt ebenfalls `DocumentsConfig*` entgegen und leitet ihn an
`PresenterDividendEdit` weiter.

---

## Mehrsprachigkeit (i18n)

@code{.unparsed}
tr("Text") im Code → lupdate → .ts-Dateien → Qt Linguist → lrelease → .qm
@endcode

Sprache ohne Neubuild änderbar durch Austausch der `.qm`-Datei.

---

### OverviewTabWidget-Details (Gewinne/Verluste-, Dividenden-, Kosten-Tabs, implementiert 13.07.2026, fixierter Übersicht-Tab 14.07.2026, Gewinne/Verluste auf Marktwert-Modus erweitert 14.07.2026)

Wiederverwendbares "Übersicht + Jahres-Tabs"-Anzeige-Widget (siehe
`app/widgets/OverviewTabWidget.h`), verwendet für die Gewinne/Verluste-,
Dividenden- und Kosten-Tabs in `ViewShareDetails` — je eine reine
Anzeige-Instanz ohne Verbindung zu einem Editier-Formular. Gewinne/Verluste
existiert in beiden Modi (Marktwert-Modus seit 14.07.2026, siehe
"Marktwert- vs. Depotwert-Modus" oben), Dividenden und Kosten bleiben
Depotwert-only. Die Jahres-Gruppierung/-Summierung liegt bewusst in der
View, identisch zum Muster in den Editier-Dialogen
(`ViewBuyEdit`/`ViewSaleEdit`/`ViewDividendEdit`, die weiterhin ihre eigene,
lokale Kopie des Musters haben — die vollständige Umstellung dieser Dialoge
auf `OverviewTabWidget` ist noch offen, siehe unten).

#### Gemeinsame Befüllung über OverviewTabFiller (Refactor 19.11.2026, v1.31.2)

Bis v1.31.1 stand die Befüllung (Spalten, Summen, Split-Marker,
Fußzeilen) zweimal im Code: in `ViewSaleEdit`, `ViewDividendEdit` und
`ViewBrokerageEdit` je in `populateOverview()` und nachgebaut im
Aktiendetails-Dialog in `populateGewinneVerluste()`, `populateDividenden()`
und `populateKosten()`. Seit v1.31.2 rufen beide Seiten
`OverviewTabFiller::fillSales()`, `fillDividends()` und `fillBrokerages()`
auf (`app/widgets/OverviewTabFiller.h/.cpp`, Nessies Vorgabe 18.11.2026:
gemeinsame Funktion statt Kopie). `fillSales()` hat den Parameter
`SaleAmounts`: `Depot` (Editier-Dialog, Aktiendetails im Depotwert-Modus)
oder `Market` (Aktiendetails im Marktwert-Modus, "rein Kurs"). Was ein Klick
auf eine Zeile auslöst, bleibt Sache des Dialogs. Die Hilfen
`ViewShareDetails::centeredItem()`/`documentIconWidget()` und
`ViewBrokerageEdit::makeDocIconWidget()` sind dafür entfallen.

Beim Zusammenführen angeglichen (Nessies Entscheidungen 18./19.11.2026):

- Leere Liste: Beide Dialoge zeigten bis dahin gar keine Tabs. Jetzt gibt es
  den Übersicht-Tab "Übersicht (0,00 €)" mit einer grauen, nicht
  anklickbaren Zeile "Keine Verkäufe vorhanden." (bzw. Dividenden, Kosten)
  über alle Spalten und die Gesamt-Zeile. Dafür hat
  `OverviewTabWidget::populateOverview()` den optionalen Parameter
  `emptyText`; ohne ihn bleibt es bei keinen Tabs (z. B. `ViewBuyEdit` bis
  zur Umstellung mit dem Tab "Käufe").
- Kosten, Jahres-Tabs: Beträge mit " €" wie überall sonst (im Editier-Dialog
  vorher ohne).
- Kosten, Fußzeile der Jahres-Tabs: "-" in der Dokument-Spalte (im
  Editier-Dialog vorher leer).
- Kosten, Übersicht: Spalte "Jahr" 100 px (im Aktiendetails-Dialog vorher
  80 px).
- Zellen durchgehend nicht bearbeitbar. Die Tabellen sind ohnehin über
  `NoEditTriggers` schreibgeschützt; Auswählen und Laden in die Maske laufen
  über `cellClicked` und `rowActivated()` und sind davon unberührt (geprüft
  19.11.2026, der Kosten-Editier-Dialog setzte das Flag schon vorher).
- Summen je Jahr gebildet und daraus die Gesamtsumme, statt teils direkt
  über alle Einträge.

Die Berechnungen selbst sind unverändert. Käufe folgen mit dem Tab "Käufe"
im Aktiendetails-Dialog (v1.32.0) über dieselbe Klasse.

#### Tab "Käufe" im Aktiendetails-Dialog (19.11.2026, v1.32.0)

Nessies Vorgaben vom 18./19.11.2026: Der Aktiendetails-Dialog bekommt einen
Tab "Käufe" direkt nach "Gewinne / Verluste", in beiden Modi, mit demselben
Inhalt wie die Übersicht im Käufe-Editier-Dialog. Reihenfolge der Tabs damit:
Aktien-Chart, Komplette Depot-/Marktbewertung, Gewinne / Verluste, Käufe,
Dividenden, Kosten (die letzten beiden nur im Depotwert-Modus).

Umsetzung über `OverviewTabFiller::fillBuys()`, ausgezogen aus
`ViewBuyEdit::populateOverview()` — der Editier-Dialog ruft sie ebenfalls auf.
Übersicht Jahr | Anteile | Einzahlung; Jahres-Tabs Datum | Anteile |
Kurswert | Gebühren | Einzahlung | Dokument. Parameter `BuyAmounts`:

| Wert | Wo | Einzahlung | Spalte "Gebühren" |
| --- | --- | --- | --- |
| `Depot` | Editier-Dialog, Aktiendetails im Depotwert-Modus | Kaufwert + Gebühren | Gebühren − Rabatt des Kosteneintrags |
| `Market` | Aktiendetails im Marktwert-Modus | Kaufwert (Stück x Kurs) | "-" |

Die Marktwert-Variante passt zur Marktwert-Rechnung ohne Kosten (Nessies
Entscheidung 19.11.2026, Variante b; Spalte behalten, aber "-"). Ohne Käufe
zeigt auch der Editier-Dialog jetzt "Keine Käufe vorhanden." wie die übrigen
drei Übersichten.

Daten: `IModelShareDetails::loadBuys()` und `loadBrokerages()`;
`PresenterShareDetails::populateKaeufe()` baut daraus über
`BrokerageAssignment` die parallele Liste "Kosten je Kauf" und reicht sie mit
den Splits an `IViewShareDetails::populateKaeufe()`. Bis v1.42.2 holte
`loadBrokerageForBuy()` je Kauf einen Eintrag über `findByBuyGuid()`.

@note Die am 19.11.2026 hier beschriebenen Unterschiede zwischen
Käufe-Ansicht und Bericht bei abweichend verknüpften Daten sind mit v1.42.3
behoben: beide nutzen dieselbe Regel, siehe "Zuordnung der Kosteneinträge"
bei den Rechenregeln. Nur der Editier-Dialog für Käufe holt weiterhin genau
einen Eintrag über `findByBuyGuid()`, weil er diesen bearbeitet.

@note **Fixierter Übersicht-Tab (14.07.2026, auf Nessies Vorgabe):** Bei
vielen Jahren an Historie zeigte ein einzelnes `QTabWidget` Scroll-Pfeile an,
sobald die Tab-Leiste zu breit wurde — dabei konnte der Übersicht-Tab
(bisher Index 0) mit aus dem Sichtbereich scrollen. `QTabWidget`/`QTabBar`
unterstützen "angepinnte" Tabs nicht nativ. `OverviewTabWidget` baut daher
intern kein `QTabWidget` mehr auf, sondern zwei nebeneinanderliegende
`QTabBar`s (`m_pinnedBar` mit dem einzelnen, nie scrollenden "Übersicht"-Tab;
`m_yearsBar` mit den Jahres-Tabs, scrollt bei Bedarf) über einem gemeinsamen
`QStackedWidget` (`m_stack`), getrennt durch einen schmalen
`QFrame::VLine`-Separator. Nach außen bildet `count()`/`widget(int)`/
`tabText(int)`/`currentIndex()`/`setCurrentIndex(int)` weiterhin einen
einzigen, durchgehenden Index ab (0 = Übersicht, 1..n = Jahre in
Aufbau-Reihenfolge) — diese Methoden ersetzen die bisherige `tabWidget()`-
Methode, da kein internes `QTabWidget` mehr existiert, auf das sie zeigen
könnte. `m_tabYears` und die Klick-Navigation
(`onUebersichtRowActivated()`/`onJahresRowActivated()`) sind unverändert.
Bewusst vereinfacht: Ist der Übersicht-Tab aktiv, zeigt `m_yearsBar`
weiterhin seinen zuletzt gewählten Jahres-Tab optisch als "selektiert" an
(native `QTabBar` kennt keinen "keiner ausgewählt"-Zustand) — der Separator
macht die beiden Gruppen aber klar erkennbar; bei Bedarf nach visuellem
Review noch verfeinerbar. `OverviewTabWidget` hat seit 14.07.2026 ein eigenes
Test-Target, `tst_overviewtabwidget` (siehe TESTING.md).

@note **Bugfixes nach erstem Build (14.07.2026, Nessies Feedback):**
- Übersicht-Tab nicht mehr anwählbar: `m_pinnedBar` hat nur genau einen
  Tab (Index 0) — dessen `currentIndex` ändert sich also nie, wodurch
  `QTabBar::currentChanged` bei einem Klick auf einen bereits (intern) als
  "aktuell" geltenden Tab nicht feuert. Nach einem Sprung in einen Jahres-Tab
  (z.B. per Klick auf eine Übersicht-Zeile) ließ sich der Übersicht-Tab
  dadurch nicht mehr zurück anwählen, derselbe Effekt drohte spiegelbildlich
  in `m_yearsBar`. Fix: beide `QTabBar`s auf `QTabBar::tabBarClicked(int)`
  statt `currentChanged(int)` umgestellt — feuert bei jedem tatsächlichen
  Klick, unabhängig vom internen Indexstand der jeweiligen Bar. Die Klick-
  Handler (`onPinnedBarClicked()`/`onYearsBarClicked()`) rufen direkt
  `setCurrentIndex()` auf, die Stack und beide Bars synchron hält;
  `setCurrentIndex()` selbst konnte dadurch vereinfacht werden (der
  ursprüngliche `m_suppressTabSignal`-Tanz um die Bar-`setCurrentIndex()`-
  Aufrufe war nur zur Rekursionsvermeidung bei `currentChanged` nötig,
  `tabBarClicked` feuert nicht bei programmatischen Änderungen).
- Spaltenköpfe erst bei Selektion fett: `buildFrozenTable()` setzte
  Fettschrift bisher nur auf die Footer-Zeile — die als "erst bei Selektion
  fett" wahrgenommene Kopfzeile kam von Qt's Style-Standardverhalten
  (`QHeaderView::highlightSections`, hebt die zur Selektion gehörige
  Kopfspalte hervor). Fix: `data->horizontalHeader()->setFont(...)` (fett)
  direkt beim Tabellenaufbau gesetzt sowie `setHighlightSections(false)`,
  sodass die Spaltenköpfe unabhängig von jeder Selektion immer fett
  erscheinen.

@note **Reset auf Jahresübersicht bei äußerem Tab-Wechsel (14.07.2026,
Nessies Vorgabe):** Verließ man z.B. den Gewinne/Verluste-Tab mit einem
gewählten Jahres-Tab und kehrte später zurück, blieb bislang der zuletzt
gewählte Jahres-Tab sichtbar statt der Übersicht. Der Reset gehört bewusst
**nicht** in `OverviewTabWidget` selbst (das kennt seinen Einbettungskontext
nicht), sondern in `ViewShareDetails`: `ViewShareDetails::onMainTabChanged()`
ist mit dem `currentChanged`-Signal des äußeren `m_tabs` (Aktien-Chart/
Depotwert/Gewinne-Verluste/Dividenden/Kosten) verbunden und ruft bei jedem
Wechsel `setCurrentIndex(0)` auf allen drei vorhandenen Instanzen
(`m_gewinneVerlusteTab`/`m_dividendenTab`/`m_kostenTab`) auf — bewusst immer
alle drei statt nur der neu aktiven, das ist einfacher als Index-Tracking pro
Tab und funktional gleichwertig (der Reset passiert je nachdem beim Verlassen
oder beim Betreten, in jedem Fall aber bevor der Tab wieder sichtbar wird).

@note **BuysForm auf OverviewTabWidget/DocumentPreviewPanel umgestellt
(16.07.2026):** `ViewBuyEdit` nutzt für die Kauf-Übersicht `OverviewTabWidget`
statt einer lokalen Kopie des `buildFrozenTable()`-Musters, und für die
PDF-Vorschau `DocumentPreviewPanel` statt eigenem QPdfView/pdftoppm-Code.
`createPreviewPanel()` instanziiert nur noch `DocumentPreviewPanel`,
`openPdfPreview()`/`clearPdfPreview()` sind reine Weiterleitungen an
`showDocument()`/`clearDocument()`. `createOverviewGroup()` verdrahtet drei
Signale: `rowActivated()` (Zeilenklick im Jahres-Tab → Kauf laden),
`currentTabChanged()` (Tab-Wechsel → Übersicht: Formular zurücksetzen,
Jahres-Tab: erste Zeile automatisch laden — ersetzt das bisherige
`QTabWidget::currentChanged`) und `documentActivated()` (Doppelklick
Dokument-Spalte → Vorschau aktualisieren, neu). Die Dokument-Spalte bleibt
bewusst Stretch statt fester Breite (ShareEdit-Dialoge haben ein schmaleres
Grid als ShareDetailsForm, ein fixer 110px-Wert passt hier nicht) — nur der
Spaltenindex wird als `jahresDocColumn` übergeben, damit der Doppelklick
funktioniert.

Dafür wurde `OverviewTabWidget` um das Signal `currentTabChanged(int index)`
erweitert, gefeuert am Ende von `setCurrentIndex()` (außer während
`populateOverview()`/`clear()`). Grund: anzeigende Kontexte
(`ViewShareDetails`) brauchen kein Feedback bei Tab-Wechsel, Editier-Dialoge
aber schon (Formular-Reset bzw. Auto-Laden der ersten Zeile). Das Signal
bleibt in `ViewShareDetails` unverbunden.

@note **Bugfix nach erstem Build (16.07.2026):** `ViewBuyEdit::setupUi()` rief
bisher `createOverviewGroup()` vor `createPreviewPanel()` auf — `m_previewPanel`
war zum Zeitpunkt des `documentActivated`-Connects in `createOverviewGroup()`
noch `nullptr` (`connect(..., Unknown): invalid nullptr parameter`). Fix:
`createPreviewPanel()` wird jetzt zuerst aufgerufen (Widget aber erst am Ende
ins Layout eingefügt, damit die sichtbare Reihenfolge Formular/Vorschau
unverändert bleibt).

@note **SalesForm auf OverviewTabWidget/DocumentPreviewPanel umgestellt
(16.07.2026):** `ViewSaleEdit` 1:1 nach demselben Muster wie `ViewBuyEdit`
umgebaut — inkl. des Bugfixes (`createPreviewPanel()` vor
`createOverviewGroup()`) gleich mit übernommen, da sonst derselbe
Nullptr-Connect-Fehler aufgetreten wäre. `populateOverview()` delegiert jetzt
an `OverviewTabWidget::populateOverview()` statt einer lokalen
`buildFrozenTable()`-Kopie; Spalten/Icon-Logik der Jahres-Tabs
(Datum/Anteile/Auszahlung/Gewinn-Verlust/Dokument) unverändert übernommen.
Die beiden alten Klick-Slots `onOverviewRowActivated()`/
`onUebersichtRowActivated()` entfallen ersatzlos — das Verhalten (Klick auf
Jahres-Zeile lädt Verkauf, Klick auf Übersicht-Zeile springt zum Jahres-Tab)
übernimmt `OverviewTabWidget` intern.

`onShowDetails()` (FIFO-Kaufzuteilungs-Dialog, siehe "SalesForm-Details" oben)
ist bewusst **nicht** Teil dieser Migration — die dort eingebettete,
eigenständige PDF-Vorschau ist lokal auf den Details-Dialog beschränkt und
unabhängig vom rechten Hauptvorschau-Panel. `ViewSaleEdit.h`/`.cpp` behalten
daher weiterhin das `#ifdef SPM_HAVE_QTPDF`-Include für `QPdfView`/
`QPdfDocument`.

@note **Bugfix Dokument-Spaltenbreite (16.07.2026, Nessies Feedback nach
erstem Build):** Die Verkaufs-Übersicht hat nur 4 Stretch-Spalten (Anteile/
Auszahlung/Gewinn-Verlust/Dokument) gegenüber 5 in der Kauf-Übersicht
(Anteile/Kurswert/Gebühren/Einzahlung/Dokument) — bei gleicher Stretch-
Behandlung der Dokument-Spalte (`-1`) verteilt sich dieselbe Restbreite auf
weniger Spalten, wodurch die Dokument-Spalte in `ViewSaleEdit` optisch
breiter ausfiel als in `ViewBuyEdit`. Fix: Dokument-Spalte in
`ViewSaleEdit::populateOverview()` fest auf `kDocColWidth = 120` (statt
`-1`/Stretch) gesetzt — angenähert an die Kauf-Übersicht-Breite bei
gleicher Dialoggröße (1300×820, 3:2-Aufteilung Formular/Vorschau). Der
Wert ist eine Annäherung ohne Live-Rendering geprüft; bei Bedarf einfach
`kDocColWidth` anpassen.

`DividendForm`/`BrokeragesForm` sowie `ViewShareAdd` (nur
`DocumentPreviewPanel`, kein Übersicht-Tab dort) folgen in den nächsten
Schritten mit demselben Muster.

@note **DividendForm auf OverviewTabWidget/DocumentPreviewPanel umgestellt
(16.07.2026):** `ViewDividendEdit` 1:1 nach demselben Muster wie
`ViewBuyEdit`/`ViewSaleEdit` umgebaut, inkl. des Bugfixes
(`createPreviewPanel()` vor `createOverviewGroup()`) von Anfang an.
`populateOverview()` delegiert jetzt an `OverviewTabWidget::populateOverview()`
statt einer lokalen `buildFrozenTable()`-Kopie; Spalten/Icon-Logik der
Jahres-Tabs (Datum/Dividendensatz/Anteile/Dividende/Dokument) unverändert
übernommen. Die beiden alten Klick-Slots `onOverviewRowActivated()`/
`onUebersichtRowActivated()` entfallen ersatzlos — übernimmt
`OverviewTabWidget` intern.

Einzige inhaltliche Änderung: die Dokument-Spalte der Jahres-Tabs war zuvor
fest auf `36`px (reine Icon-Spalte) — auf Nessies Entscheidung jetzt auf
Stretch (`-1`) umgestellt, konsistent zu `ViewBuyEdit`. Das ist ein bewusster
Zwischenstand, kein Zielzustand — siehe "Dokument-Spalten: Breite
verkleinern + Header" unten, dort auch die von Nessie vorgegebene
Reihenfolge (erst DividendForm und BrokeragesForm fertig umbauen, dann
global vereinheitlichen).

Da bisher kein Doppelklick auf die Dokument-Spalte existierte (keine
eingebettete Vorschau, nur das rechte Hauptpanel bei Zeilenauswahl), fehlte
bislang `iDoc->setData(Qt::UserRole, d.document())` auf dem Dokument-Item —
ohne das liest `OverviewTabWidget::documentActivated()` einen leeren Pfad.
Beim Umbau ergänzt, analog zu `ViewSaleEdit`.

@note **BrokeragesForm auf OverviewTabWidget/DocumentPreviewPanel umgestellt
(16.07.2026):** `ViewBrokerageEdit` 1:1 nach demselben Muster wie
`ViewBuyEdit`/`ViewSaleEdit`/`ViewDividendEdit` umgebaut, inkl. des Bugfixes
(`createPreviewPanel()` vor `createOverviewGroup()`) von Anfang an.
`populateOverview()` delegiert jetzt an `OverviewTabWidget::populateOverview()`
statt einer lokalen `QTabWidget`-/`buildFrozenTable()`-Kopie; Spalten-/Icon-
Logik der Jahres-Tabs (Datum/Typ/Ges. Gebühren/Rabatt/Netto-Kosten/Dokument,
inkl. der Typ-Spalte Kauf/Verkauf/Sonstig) unverändert übernommen. Die beiden
alten Klick-Slots `onOverviewRowActivated()`/`onUebersichtRowActivated()`
entfallen ersatzlos — übernimmt `OverviewTabWidget` intern.

Abweichend von `ViewDividendEdit` (dort Stretch als bewusster Zwischenstand)
ist die Dokument-Spalte hier von Anfang an fest auf `kDocColWidth = 120`
gesetzt — analog zum Bugfix in `ViewSaleEdit`, auf Nessies direkte Vorgabe.
Grund: die Kosten-Übersicht hat nur 4 Stretch-Spalten (Typ/Ges. Gebühren/
Rabatt/Netto-Kosten), bei Stretch-Behandlung der Dokument-Spalte würde sie
also automatisch breiter ausfallen als in Buy/Sale. `kColDoc` (Index 5) wird
weiterhin als `jahresDocColumn` übergeben, damit der Doppelklick
`documentActivated()` auslöst.

`onShowDetails()`/eigenständige Sub-Dialoge existieren in `ViewBrokerageEdit`
nicht — die Migration ist damit vollständig, keine Restausnahme wie bei
`ViewSaleEdit`.

@note **ViewShareAdd auf DocumentPreviewPanel umgestellt (19.07.2026):**
`ViewShareAdd` nutzt jetzt `DocumentPreviewPanel` statt einer eigenen Kopie
des QPdfView-/pdftoppm-Codes — der letzte der fünf Editier-Dialoge, der noch
nicht umgestellt war (siehe "Erledigt / Archiv",
"DocumentPreviewPanel: blockierender Dialog durch Inline-Anzeige ersetzt").
Anders als bei BuysForm/SalesForm/DividendForm/BrokeragesForm gibt es hier
kein `OverviewTabWidget` — `ViewShareAdd` ist ein reiner Anlage-Dialog ohne
Übersichts-Tabelle, die Migration betrifft daher ausschließlich die
PDF-Vorschau.

`createPreviewPanel()` instanziiert nur noch `DocumentPreviewPanel`
(vorher ~80 Zeilen eigener QPdfView-/Zoom-/pdftoppm-Aufbau). Die eigene
`openPdfPreview()`-Methode entfällt ersatzlos — `onBrowseDocument()` ruft
direkt `m_previewPanel->showDocument(path)`. Da `openPdfPreview()` bei
`ViewShareAdd` (anders als bei den anderen vier Dialogen) nie Teil von
`IViewShareAdd` war, sondern reines View-internes Detail, ist der Presenter
von der Änderung nicht betroffen — bestätigt durch Durchsicht von
`PresenterShareAdd.cpp`, das `openPdfPreview()` nirgends aufruft.

Damit bringt `ViewShareAdd` jetzt automatisch dieselbe
Existenzprüfung/Inline-"nicht gefunden"-Anzeige mit wie die anderen vier
Dialoge, ohne eigene Parallel-Implementierung.

---

## Versionierung

Die Versionsnummer der Anwendung selbst (`SharePortfolioManager`, Executable
in `app/`) hat genau **eine** Quelle: `project(SharePortfolioManager VERSION
...)` in der Root-`CMakeLists.txt`. Ein Bump erfolgt ausschließlich dort.

Feature (29.07.2026): Bis dahin gab es eine zweite, unabhängig gepflegte
Stelle — `app.setApplicationVersion(QStringLiteral("1.0.0"))` als
Hardcoded-Literal in `main.cpp`. Das führte prompt beim ersten PATCH-Bump
(auf `1.0.1`, siehe CHANGELOG.md) dazu, dass die Literal-Stelle in `main.cpp`
vergessen wurde und weiterhin `"1.0.0"` auslieferte. Behoben durch einen
generierten Versions-Header:

- **`app/Version.h.in`** — Vorlage im Quellbaum, definiert
  `SPM_VERSION_MAJOR`/`_MINOR`/`_PATCH`/`_STRING` als `@...@`-Platzhalter.
- **`app/CMakeLists.txt`** — `configure_file(Version.h.in ... @ONLY)`
  erzeugt daraus `Version.h` im Build-Verzeichnis (nicht im Quellbaum, daher
  kein zusätzlicher `.gitignore`-Eintrag nötig — `build/` ist dort bereits
  ausgeschlossen), mit `${CMAKE_CURRENT_BINARY_DIR}` im Include-Pfad des
  `SharePortfolioManager`-Targets.
- **`main.cpp`** — `#include "Version.h"`,
  `app.setApplicationVersion(QStringLiteral(SPM_VERSION_STRING))` statt des
  Literals.

`AboutForm` und dessen Zwischenablage-Export waren von Anfang an über
`QCoreApplication::applicationVersion()` implementiert und mussten daher
nicht angepasst werden — sie zeigen automatisch den korrekten, jetzt aus
CMake generierten Wert an.

Feature (01.08.2026): `MainWindow::baseWindowTitle()` verwendet denselben
Mechanismus für den Fenstertitel ("Share Portfolio Manager (Version
X.Y.Z)") — siehe "MainWindow-Details", Abschnitt "Fenstertitel", für die
Details und den zugehörigen Bugfix (redundante Dateiname-Anzeige entfernt).

Bewusst außerhalb dieses Mechanismus: `Logging::Logger::version()`,
`ParserLib::Parser::version()` und `Database::version()` — das sind
eigenständige, von der Applikationsversion unabhängige Bibliotheksversionen
(jeweils eigene, von Hand gepflegte Konstante in ihrer Quelldatei), die ein
eigenes Versionierungsschema mit eigenem Bump-Rhythmus haben. Kein
gemeinsamer Mechanismus mit `SPM_VERSION_STRING` vorgesehen, da eine
Kopplung an die Applikationsversion fachlich falsch wäre — die Bibliotheken
können sich unabhängig von der Applikation weiterentwickeln.

## PortfolioChartForm-Details

Der Depotwert-Chart (Feature 05.08.2026) stellt die tatsächliche
Wertentwicklung des gesamten Portfolios über die Zeit dar. Er sitzt als
eigener Tab im Hauptfenster, direkt hinter dem Depotwert-Grid.

### Was die Kurve zeigt

Es ist bewusst KEINE Vermögenskurve, sondern eine kumulierte Gewinn-/
Verlustkurve. Sie startet bei null und bewegt sich ausschliesslich durch
Dinge, die echten Wert schaffen oder vernichten: Kursänderungen, Dividenden,
realisierte Verkaufsgewinne und Kosten. Ein- und Auszahlungen verschieben sie
nicht — ein Nachkauf über 5.000 Euro lässt die Linie unverändert, weil
Einzahlen kein Gewinn ist.

Die Kurve, die bei Käufen steigt und bei Verkäufen fällt, zeigt seit
17.10.2026 der Marktwert-Chart (siehe Abschnitt "Marktwert-Chart" weiter
unten).

Die Formel je Stichtag t, jeweils über alle Aktien summiert:

Linie(t) = Bestandswert(t) + realisierter Gewinn(t) + Dividenden(t)
           - Kosten(t) - Kaufwert der gehaltenen Anteile(t)

| Term | Definition |
|------|------------|
| Bestandswert(t) | gehaltene Stück(t) x Schlusskurs(t) |
| realisierter Gewinn(t) | Summe über Verkäufe bis t: (Verkaufswert - Steuer) - Kaufwert der verkauften Anteile |
| Dividenden(t) | Summe der Netto-Dividenden bis t, also brutto abzüglich Steuern |
| Kosten(t) | Summe aller Gebühren bis t, abzüglich Rabatt |
| Kaufwert gehalten(t) | Summe über die noch gehaltenen Lots: Restmenge x Kaufkurs |

@note **Steuern und Gebühren wirken an unterschiedlichen Stellen (Nessies
Vorgabe 05.08.2026):** Steuern werden direkt am jeweiligen Zahlungsstrom
abgezogen (Dividende brutto minus Steuern, Verkaufswert minus Steuer),
Gebühren sammeln sich im Kosten-Term. Der Verkaufserlös darf deshalb die
Verkaufsgebühr NICHT zusätzlich abziehen, sonst wäre sie doppelt gerechnet —
`ModelPortfolioChart::loadPortfolioInput()` ignoriert die per JOIN
mitgeladene Brokerage der Sale bewusst. Dividenden haben fachlich keine
Gebühren, entsprechend kennt `DividendObject` auch kein Gebührenfeld.

### Durchgerechnetes Referenzbeispiel

Zwei Aktien, ein Teilverkauf, ein Rabatt. Aktie A: 10.01. Kauf 20 x 50 Euro,
Gebühr 12, Rabatt 2; 10.03. Dividende brutto 30, Steuern 8; 10.04. Verkauf
8 x 60 Euro, Gebühr 4, Steuer 15. Aktie B: 01.02. Kauf 5 x 200 Euro,
Gebühr 8. Kurse A: 50 / 55 / 58 / 60 / 62, Kurse B: - / 200 / 190 / 195 / 210.

| Stichtag | Bestandswert | + realis. Gewinn | + Div. | - Kosten | - Kaufwert gehalten | Linie |
|----------|--------------|------------------|--------|----------|---------------------|-------|
| 10.01. | 1.000,00 | 0,00 | 0,00 | 10,00 | 1.000,00 | -10,00 |
| 01.02. | 2.100,00 | 0,00 | 0,00 | 18,00 | 2.000,00 | +82,00 |
| 10.03. | 2.110,00 | 0,00 | 22,00 | 18,00 | 2.000,00 | +114,00 |
| 10.04. | 1.695,00 | 65,00 | 22,00 | 22,00 | 1.600,00 | +160,00 |
| 30.04. | 1.794,00 | 65,00 | 22,00 | 22,00 | 1.600,00 | +259,00 |

Diese Zahlen sind als Regressionstest hinterlegt
(`test_referenceScenario_twoSharesWithPartialSale` in
`tests/utils/tst_portfolioseriescalculator.cpp`). Schlägt er fehl, hat sich
die Formel geändert, nicht der Test.

### FIFO

Verkäufe werden intern FIFO abgespielt: was zuerst gekauft wurde, wird zuerst
verkauft. Die gespeicherten `SaleBuyDetail`-Zuordnungen werden bewusst NICHT
verwendet. Zwei Gründe: `buys.volume_sold` gibt nur den heutigen Stand her,
für historische Stichtage muss die Zuordnung ohnehin durch Nachspielen der
Verkäufe in Datumsreihenfolge rekonstruiert werden — und `ShareCalculator::
compute()` warnt in seinem Kommentar ausdrücklich davor, sich auf
`SaleBuyDetail` zu stützen, da diese Datensätze ohne ihre Brokerage-Anteile
oder ganz leer gespeichert sein können.

### Datumsraster, Kurs-Fortschreibung, Aktien ohne Historie

Das Datumsraster ist die Vereinigungsmenge aller Kursdaten UND aller
Transaktionsdaten im gewählten Fenster. Die Transaktionsdaten müssen mit
hinein, weil sich die Linie auch an Kauf-, Verkaufs-, Dividenden- und
Kostentagen ändert; fehlten sie, fehlten genau die Sprungstellen.

Hat eine Aktie an einem Stichtag keinen eigenen Kurseintrag (Feiertag, andere
Börse), gilt der letzte bekannte Schlusskurs davor. Ohne diese
Vorwärts-Fortschreibung bräche die Portfoliosumme an einem solchen Tag
künstlich ein.

Eine Aktie ohne einen einzigen Eintrag in `daily_values` (Update-Typ "Nur
Kurs" oder "Kein Update") kann zu keinem Stichtag bewertet werden. Sie wird
vollständig ausgeschlossen — mit allen Käufen, Verkäufen, Dividenden und
Kosten — und in einer Warnzeile unter dem Chart benannt (bis 31.10.2026,
siehe "Ersatzkurse für Aktien ohne Tageswerte" unten). Würde nur ihr
Bestandswert entfallen, ihr Kaufwert aber zählen, zeigte die Kurve einen
Verlust, den es nicht gibt. Aus demselben Grund trägt eine Aktie an
Stichtagen vor ihrem ersten Kursdatum nichts bei, auch wenn zu diesem
Zeitpunkt bereits Käufe verbucht sind.

### Aktueller Kurs am rechten Rand (ergänzt 30.10.2026, v1.29.0)

Bis 30.10.2026 rechneten beide Portfolio-Charts ausschliesslich mit den
Schlusskursen aus `daily_values`, die Tabellen und Footer dagegen mit dem
aktuellen Kurs der Aktie. Am rechten Rand lagen Chart und Footer deshalb um
Bestand × Kursunterschied auseinander; im Tab "Depot- vs. Marktwert"
erschienen dadurch je Aktie drei Hinweise ("durch Kurs erklärt"). Einen
fachlichen Grund dafür gab es nicht, der Rechenkern bekam den aktuellen
Kurs schlicht nicht übergeben.

Nessies Entscheidungen vom 30.10.2026:

- Depotwert- und Marktwert-Chart bewerten am rechten Rand mit dem aktuellen
  Kurs.
- Regel, verglichen mit dem jüngsten Tageswert der Aktie: ist der Kursabruf
  neuer, wird der aktuelle Kurs als zusätzlicher Kurspunkt angehängt; am
  selben Tag ersetzt er den Schlusskurs; ist er älter, gewinnt der
  Tageswert.
- Ein Punkt, an dem mindestens eine Aktie mit Bestand mit ihrem aktuellen
  Kurs bewertet ist, trägt im Tooltip "(aktueller Kurs)" hinter dem Datum.
- Der Aktien-Chart (`ViewChart`, auch im `ChartPopup`) bleibt beim
  Schlusskurs, siehe "ChartForm-Details".

Umsetzung: `ModelPortfolioChart::loadPortfolioInput()` ruft je Aktie
`PortfolioSeriesCalculator::applyCurrentPrice()` mit `curPrice` und dem
Datum aus `lastPriceUpdate` (ISO-Zeitstempel des Kursabrufs,
`ModelPortfolioChart::currentPriceDate()`). `curPrice` liegt bereits in
heutiger Skala, eine Split-Umrechnung entfällt. Der eingefügte oder
ersetzte Kurspunkt trägt `PortfolioPriceEvent::currentPrice`; der
Rechenkern behandelt ihn wie jeden anderen Kurs und meldet über
`PortfolioSeriesPoint::usesCurrentPrice` bzw.
`PortfolioSharePoint::currentPrice`, wo er eingeht. Der Presenter reicht das
als `PortfolioChartPoint::currentPrice` an die View, der Diagnose-Export
zeigt es im dritten Block in der neuen Spalte "Kursart".

Grenzen:

- Eine Aktie ganz ohne Tageswerte und ohne Transaktionen bleibt
  ausgeschlossen; ein einzelner aktueller Kurs macht noch keine Historie.
  Aktien ohne Tageswerte, aber mit Transaktionen, bekommen seit 31.10.2026
  Ersatzkurse, siehe "Ersatzkurse für Aktien ohne Tageswerte".
- Fehlt der Zeitstempel oder ist er kein ISO-Datum (z. B. aus einem alten
  Import), bleibt es beim Schlusskurs.
- Ein Kursabruf am Wochenende hängt einen Punkt mit dem Wochenend-Datum an,
  meist mit dem Schlusskurs vom Freitag. Das ist gewollt: der Chart endet
  damit auf dem Stand der Tabelle.
- Ist der letzte Tageswert neuer als der letzte Kursabruf, rechnen Tabelle
  und Chart weiter mit verschiedenen Kursen. Der Abgleich im Bericht und im
  Tab führt das wie bisher als "durch Kurs erklärt".

### Ersatzkurse für Aktien ohne Tageswerte (ergänzt 31.10.2026, v1.29.0)

Der Ausschluss oben war zu streng. Aufgefallen an einem Sparplan-Fonds in
Nessies Depot (39 Käufe 09/2016–10/2019, verkauft 12/2019, keine
Tageswerte): seine Komplette Entwicklung von 1.279,86 EUR fehlte dem
Depotwert-Chart nicht nur in der Historie, sondern auch am rechten Rand —
Footer 236.129,24 EUR, Chart 234.849,38 EUR. Im Marktwert-Chart fehlte der
Fonds während der Haltedauer. Nach dem Verkauf braucht es aber gar keinen
Kurs mehr, und während der Haltedauer gibt es die Kurse der eigenen
Transaktionen.

Nessies Entscheidungen vom 31.10.2026:

- Eine Aktie ohne Tageswerte wird mit den Kursen ihrer eigenen Käufe und
  Verkäufe bewertet statt ausgeschlossen.
- Gekennzeichnet wird das nur in Berechnungsbericht, Tab "Depot- vs.
  Marktwert" und Diagnose-Export, nicht im Tooltip der Charts.
- Die Warnzeile unter den Charts entfällt.
- Im Bericht und im Tab bleibt je solcher Aktie ein Hinweis "keine
  Tageswerte, in den Charts mit Kauf- und Verkaufskursen bewertet
  (Ersatzkurse)" — statt der bisherigen Abweichung.

Umsetzung: `PortfolioSeriesCalculator::substitutePrices()` bildet je
Transaktionstag einen Kurspunkt, bei mehreren Transaktionen am selben Tag
den nach Stückzahl gewichteten Mittelwert; Einträge ohne gültiges Datum oder
mit Stückzahl bzw. Kurs <= 0 entfallen. Die Punkte tragen
`PortfolioPriceEvent::substitute`. `ModelPortfolioChart::loadPortfolioInput()`
setzt sie ein, wenn die Kursliste leer ist; Käufe und Verkäufe liegen dort
bereits in heutiger Skala. Danach ergänzt `applyCurrentPrice()` wie bei
allen Aktien den aktuellen Kurs; ersetzt er einen Ersatzkurs am selben Tag,
ist der Punkt danach ein echter Kurs. Der Rechenkern ist unverändert.

Wirkung: zwischen zwei Transaktionen gilt der letzte Transaktionskurs, die
Linie verläuft für diese Aktie in Stufen (Näherung). Nach dem letzten Verkauf
ist ihr Beitrag exakt — Realisiertes plus Dividenden minus Kosten — und der
Depotwert-Chart endet auf dem Footer. Ausgeschlossen bleibt nur eine Aktie
ganz ohne Tageswerte und ohne Transaktionen; sie hat nichts beizutragen.

`IViewPortfolioChart::setWarning()`, die Warnzeile in `ViewPortfolioChart`
und `PresenterPortfolioChart::buildWarningText()` sind entfernt. Die
Startwarnung für Aktien im Bestand ohne Tageswerte
(`MainWindow::buildDailyValuesWarningMessage()`) bleibt, ihr Text sagt jetzt,
dass solche Positionen nur angenähert bewertet werden.

### Ungültige Datumsangaben (Bugfix 06.08.2026)

Einträge ohne gültiges Datum werden vollständig ignoriert und je Aktie
gezählt. Hintergrund: ein ungültiges `QDate` ist in Qt KLEINER als jedes
gültige — die Schleifen "solange Datum kleiner oder gleich Stichtag" hätten
solche Einträge sonst allesamt am allerersten Stichtag verbucht. Im Feldtest
an Nessies Portfolio zeigte die Kurve dadurch bereits 2004 einen Kostenblock
von rund 1.000 Euro, obwohl der erste Kauf erst 2014 erfolgte. Entstehen
können solche Einträge etwa durch ein leeres `datetime`-Feld oder ein nicht
ISO-8601-konformes Datumsformat, das
`QDateTime::fromString(..., Qt::ISODate)` nicht liest.

### Obergrenze der Anzahl (korrigiert 06.08.2026)

`IModelPortfolioChart::earliestRelevantDate()` liefert das Datum des ältesten
KAUFS, nicht des ältesten Tageswerts. Die ursprüngliche Fassung übernahm die
Logik aus `PresenterChart`, wo sie richtig ist: der Aktien-Chart zeigt den
Kursverlauf einer Aktie, der auch vor dem ersten Kauf interessant ist. Beim
Portfolio-Chart gibt es vor dem ersten Kauf dagegen schlicht kein Portfolio,
die Kurve läge dort zwangsläufig auf null. Im Feldtest erlaubte die alte
Grenze 23 Jahre, obwohl der erste Kauf erst nach gut elf Jahren erfolgte.
Ersatzweise gilt weiterhin der älteste Tageswert, falls es noch gar keinen
Kauf gibt.

### Negative Kosten sind zulässig

Im Diagnose-Export können einzelne Aktien einen negativen Kosten-Term
aufweisen. Das ist kein Fehler: übersteigt der gewährte Rabatt die
angefallenen Gebühren, ergibt `brokerageReduction()` einen negativen Betrag —
etwa bei Fonds mit rabattiertem Ausgabeaufschlag und ohne weitere Gebühren.
Der Betrag hebt die Kurve entsprechend leicht an. Von Nessie am 06.08.2026
als gewollt bestätigt.

### Diagnose-Export

Der Knopf "Diagnose speichern…" im Zeitraum-Block schreibt eine CSV mit zwei
Blöcken: je Aktie die Anzahl geladener Käufe, Verkäufe, Dividenden,
Kosteneinträge und Tageswerte samt der ungültigen Datumsangaben sowie erstem
Kauf und Kursspanne, und je Stichtag alle sechs Bestandteile der Formel plus
Entwicklung in Euro und Prozent.

Ein dritter Block schlüsselt jede Aktie an jedem Stichtag einzeln auf:
gehaltene Stückzahl, verwendeter Schlusskurs, Bestandswert, Kaufwert
gehalten, realisierter Gewinn, Dividenden und Kosten, seit 30.10.2026
zusätzlich die Spalte "Kursart": "Schluss" (Tageswert), "aktuell" (aktueller
Kurs, siehe "Aktueller Kurs am rechten Rand") oder "Ersatz" (Kurs aus Kauf
oder Verkauf, siehe "Ersatzkurse für Aktien ohne Tageswerte"). Er entsteht nur, wenn
`PortfolioSeriesCalculator::compute()` mit `withPerShareDetail` aufgerufen
wird, da er Stichtage mal Aktien Zeilen erzeugt.

Ergänzt 06.08.2026 bei der Fehlersuche an einem realen Portfolio: aus dem
gezeichneten Chart allein liess sich nicht ablesen, welcher Term eine
Auffälligkeit verursacht, und aus den Portfoliosummen nicht, welche Aktie.
Der Text entsteht in `PresenterPortfolioChart::buildDiagnosticsCsv()`, die
View fragt nur den Zielpfad ab und schreibt — Formatierung bleibt beim
Presenter.

@note Seit v1.23.0 (19.09.2026) ist der Knopf nur sichtbar, wenn in
`settings.ini` der Schlüssel `Debug/ShowDiagnostics=true` gesetzt ist
(Standard: aus, wirksam nach Neustart). Siehe "Diagnose-Knopf hinter einen
Debug-Modus legen" unter "Erledigt / Archiv".

@note Bei einer auffälligen Stelle im Kurvenverlauf lohnt es sich, den
Zeitraum vorher eng um das fragliche Datum zu legen (etwa Interval "Tag",
Anzahl 5) — dann bleibt der dritte Block überschaubar und die betroffene
Aktie steht direkt nebeneinander in wenigen Zeilen.

### Zwei Linien je Chart (ergänzt 01.11.2026, v1.30.0)

Nessies Vorgabe vom 19.10.2026, entschieden am 01.11.2026: beide Charts
zeigen dieselben zwei Sichten wie die Tabellen mit ihren Spaltengruppen
"Komplett" (alle Käufe und Verkäufe) und "Aktuell" (gehaltene Stücke). Bis
dahin zeigte jeder Chart nur eine davon, und zwar über Kreuz: der
Depotwert-Chart "Komplett", der Marktwert-Chart "Aktuell". Der Bericht zeigt
nur den heutigen Stand, die Charts machen dieselbe Gegenüberstellung im
Verlauf sichtbar.

| Chart | Linie | Rechnung je Stichtag | Endet auf |
|-------|-------|----------------------|-----------|
| Depotwert | Komplett (alle Aktien), bisherige Linie | Bestandswert + realisiert + Dividenden - Kosten - Kaufwert gehalten | Footer Depotwert "Komplette Entwicklung" |
| Depotwert | Aktuell (im Depot), neu | Bestandswert - Einzahlung gehalten inkl. anteiliger Kaufkosten, ohne Dividenden | Footer Depotwert "Entwicklung (gesamt)" |
| Marktwert | Aktuell (im Depot), bisherige Linie | Wert der gehaltenen Stücke, am Kauftag mit Kaufpreis | Footer Marktwert "Aktueller Depotstand" |
| Marktwert | Komplett (alle Aktien), neu | Marktwert + alle Verkäufe bis zum Stichtag brutto | Footer Marktwert "Kpl. Marktwert" |

Nessies Entscheidungen vom 01.11.2026:

- "Im Depot" heisst gehalten am jeweiligen Stichtag, nicht die heutigen
  Positionen rückwirkend. Jeder Punkt zeigt, was die Spalte "Aktuelle
  Entwicklung" an diesem Tag gezeigt hätte.
- Keine Legende im Chart; ein Block "Kurven" unter "Zeitraum" mit zwei
  Häkchen "Komplett (alle Aktien)" und "Aktuell (im Depot)", die bisherige
  Linie oben. Die Häkchen tragen ein Farbsymbol (bei vorzeichen-gefärbten
  Linien beide Farben) und ersetzen die Legende. Vorgabe beide sichtbar,
  mindestens eine bleibt immer an. Gespeichert je Chart in `settings.ini`
  (`Charts/DepotShowComplete`, `Charts/DepotShowHeld`,
  `Charts/MarketShowHeld`, `Charts/MarketShowComplete`), wie Interval und
  Anzahl beim Schliessen und nur bei einer Änderung.
- Farben: Depotwert "Komplett" weiter grün/rot nach Vorzeichen, "Aktuell"
  dunkelblau (>= 0) bzw. hellblau (< 0) — das Vorzeichen soll erkennbar
  bleiben. Marktwert "Aktuell" blau wie bisher, "Komplett" grau-grün,
  einfarbig, da ein Marktwert nie negativ ist.
- Prozent der Linie "Aktuell" im Depotwert-Chart: Entwicklung durch
  Einzahlung der gehaltenen Stücke, wie die Spalte.
- Tooltip: Datum, darunter je sichtbarer Linie "Komplett: …" bzw.
  "Aktuell: …" (Depotwert mit Prozent, Marktwert ohne). Der Tab-Tooltip
  nennt die Endwerte beider Linien ("im Depot: …" bzw. "Kpl. Marktwert: …"),
  unabhängig von den Häkchen.

Umsetzung: `PortfolioBuyEvent` trägt seit 01.11.2026 Gebühren (`brokerage`)
und Rabatt (`reduction`) des Kosteneintrags, der dem Kauf über `buy_guid`
zugeordnet ist — derselbe, den `ShareCalculator::compute()` über
`findByBuyGuid()` heranzieht. Der Rechenkern führt sie je Lot mit und rechnet
den gehaltenen Anteil wie die Tabelle: Gebühren und Rabatt je für sich
anteilig nach Reststück und gerundet. Beim Verkauf wird der Beitrag des Lots
ersetzt statt um einen ungerundeten Betrag vermindert, wie schon beim
Kaufwert gehalten. Neue Werte je Punkt: `purchaseValueHeldFinal`,
`developmentHeld`, `developmentHeldPct`, `marketValueComplete`; je Aktie
zusätzlich `salesGross`. Der Kosten-Term der Linie "Komplett" bleibt
unverändert.

Das Ein- und Ausblenden zeichnet nur in der View neu (`redraw()`), ohne den
Presenter zu fragen; die Punkte tragen immer beide Linien. Die Y-Achse
richtet sich nach den sichtbaren Linien. Der Diagnose-Export hat in Block 2
die Spalten "Einzahlung gehalten m. Kosten", "Entwicklung im Depot",
"Entwicklung im Depot %" und "Kpl. Marktwert", in Block 3 "Einzahlung
gehalten m. Kosten", "Verkaeufe brutto" und "Kpl. Marktwert".

Bericht und Tab "Depot- vs. Marktwert" gleichen die neuen Linien ab: je
Aktie "Akt. Entwicklung Depotwert / Depot-Chart im Depot" und "Kpl.
Marktwert / Marktwert-Chart komplett" (sieben statt fünf Zeilen), im Gesamt
"Depotwert: Footer Entwicklung (gesamt)" und "Marktwert: Footer Kpl.
Marktwert" (fünf statt drei Zeilen). "Fließt ein in" nennt die Linien jetzt
mit Namen ("Endwert Linie Aktuell" bzw. "Linie Komplett").

### Tooltip rastet auf Datenpunkte ein (Bugfix 06.08.2026)

`QLineSeries::hovered()` liefert die CURSORPOSITION in Achsenkoordinaten,
nicht den Datenpunkt unter dem Zeiger. Die erste Fassung zeigte `point.y()`
direkt als Entwicklung an — im Feldtest ergaben sich dadurch bei ein und
demselben Datum unterschiedliche Eurobeträge, je nachdem wie hoch der Zeiger
über der flach verlaufenden Kurve stand. Aus demselben Grund schlug die Suche
nach dem Prozentwert über die exakte X-Koordinate praktisch immer fehl und
lieferte konstant 0,00 Prozent.

`ViewPortfolioChart` hält deshalb die dargestellten Punkte samt ihrer
X-Koordinaten vor und rastet im Tooltip über eine binäre Suche auf den
nächstgelegenen echten Datenpunkt ein. Die interpolierten Nulldurchgänge
stehen bewusst nicht in dieser Liste — sie sind keine Datenpunkte und haben
keinen eigenen Prozentwert.

@note Die binäre Suche selbst liegt seit v1.22.2 (19.09.2026) zentral in
`ChartPointSearch::nearestIndex()` und wird mit `ViewChart` geteilt; vorher
stand hier eine eigene Kopie. Siehe "Nächster-Datenpunkt-Suche liegt in
beiden Charts doppelt vor" unter "Erledigt / Archiv".

### Prozentwert

Der Nenner ist der kumulierte Kaufwert ALLER Käufe bis zum Stichtag, nicht
nur der gehaltenen (Nessies Vorgabe 05.08.2026). Nach einem Komplettverkauf
fällt der gehaltene Kaufwert auf null; mit ihm als Nenner spränge der
Prozentwert auf 0 %, obwohl die Linie noch den realisierten Gewinn zeigt.
Guard `> 0.0` vor der Division, gleiches Muster wie in `ShareCalculator`.

Seit 25.10.2026 (Entscheidung 5) gehören auch die kaufgebundenen und die
freistehenden Kosten zum Nenner (`PortfolioSeriesPoint::investedTotal`), genau
wie bei "Kpl. Einzahlung" im Depotwert-Footer. Ob ein Kosteneintrag dazu
zählt, sagt `PortfolioCostEvent::investment`; `ModelPortfolioChart` setzt es
auf false, wenn der Eintrag an einem Verkauf hängt. Vorher endete die Kurve
zwar in Euro auf dem Footer, im Prozentwert aber nicht (Alphabet: 146,43 %
gegen 145,96 %), siehe "Rechenregeln Depotwert und Marktwert".

### Ehemalige Abweichung vom Depotwert-Footer (behoben 20.08.2026)

Der Kosten-Term umfasst alle Brokerage-Einträge einer Aktie, also auch
freistehende Kosteneinträge ohne Bezug zu einem Kauf oder Verkauf. Bis zum
20.08.2026 fielen genau die im Footer heraus: `ShareCalculator::compute()`
berücksichtigte sie nur in `totalBrokerage`, nicht aber in `completePurchase`
oder `salePayoutFinal` — die Spalte "Komplette Entwicklung" war dadurch um
diesen Betrag zu hoch, während der Chart hier bereits korrekt rechnete. Von
Nessie am 05.08.2026 bestätigt und als "Footer-Lücke bei freistehenden
Kosteneinträgen" in "Erledigt / Archiv" gefixt — seither summiert
`ShareCalculator::compute()` freistehende Einträge genauso wie
`ModelPortfolioChart::loadPortfolioInput()`, Footer und Chart stimmen jetzt
automatisch überein.

### Aufbau

Eigenes MVP-Tripel unter `app/forms/PortfolioChartForm/`, Aufbau analog
`ChartForm`. `IntervalUnit` wird aus `ChartTypes.h` wiederverwendet statt neu
definiert — die Zeitraumsteuerung ist in beiden Charts fachlich dieselbe.

Der Rechenkern liegt bewusst ausserhalb der Form, in
`app/utils/PortfolioSeriesCalculator`: `public static`, ohne Datenbank und
ohne Widgets, alle Eingangsdaten als einfache Structs. Dieselbe Rolle, die
`ShareCalculator` für das Grid hat. Gerundet wird über
`ShareCalculator::roundAway()`, damit die Cent-Semantik projektweit identisch
bleibt.

`PresenterPortfolioChart` liest die Portfoliodaten einmalig in
`loadAndDisplay()` und hält sie. Eine Änderung an Start-Datum, Interval oder
Anzahl rechnet nur neu, ohne die Datenbank erneut zu lesen — bei vielen
Aktien mit langer Historie ist das Laden der teure Teil. `reload()` verwirft
den Cache.

`ViewPortfolioChart` hat bewusst KEINE Legende: es wird genau eine Linie
dargestellt, eine Farbzuordnung wäre inhaltsleer (Nessies Vorgabe
05.08.2026). Rechts steht nur der Zeitraum-Block. Die Kurve wird an jedem
Vorzeichenwechsel geteilt, der Schnittpunkt mit der Null-Linie linear
interpoliert und in beide Abschnitte aufgenommen — sonst klaffte an der Achse
eine Lücke. Die Y-Achse enthält immer die Null, auch wenn die Kurve sie nie
kreuzt.

### Anbindung im MainWindow

`MainWindow` ist kein MVP-Tripel, sondern eine einzelne `QMainWindow`-Klasse;
der Tab wird dort direkt eingehängt. Der Tab-Index ist über die Konstanten
`kTabFinalValue` / `kTabPortfolioChart` / `kTabMarketValue` benannt (seit
17.10.2026 zusätzlich `kTabMarketValueChart`, siehe "Marktwert-Chart"), und die
beiden vorher vorhandenen `currentIndex() == 0`-Abfragen laufen jetzt über
`activePortfolioTable()`, das auf dem Chart-Tab `nullptr` liefert. Ohne diese
Umstellung hätte der eingeschobene Tab die Zuordnung Index-zu-Tabelle
verschoben.

Die `ViewPortfolioChart`-Instanz entsteht erst beim ersten Betreten ihres
Tabs (`ensurePortfolioChartUpToDate()`), da ihr Konstruktor das gesamte
Portfolio samt Tageswert-Historie liest und zum Zeitpunkt von
`setupCentralWidget()` noch gar kein Portfolio geöffnet ist. Bis dahin steht
im Tab ein leerer Container. `populatePortfolioTables()` markiert die Daten
über `invalidatePortfolioChart()` als veraltet; neu gerechnet wird beim
nächsten Betreten, oder sofort, falls der Tab gerade vorn liegt.

@note **Warum die Berechnung synchron läuft:** Während der Aggregation zeigt
der Chart "Berechnung läuft…" (`showCalculating()`, dritte Seite des
`QStackedWidget`). Die Rechnung selbst bleibt im GUI-Thread — sie ist schnell
genug, und ein Worker-Thread würde die MVP-Verdrahtung ohne echten Gewinn
verkomplizieren. Sollte sich das bei sehr grossen Portfolios ändern, ist der
Rechenkern durch seine Datenbankfreiheit bereits threadfähig.

### Marktwert-Chart (umgesetzt 17.10.2026, v1.26.0)

Ein vierter Portfolio-Tab "Marktwert-Chart" direkt hinter "Kompletter
Marktwert". Er zeigt zu jedem Stichtag den Wert der Aktien, die gerade im
Depot liegen. Nessies Definition vom 17.10.2026:

1. Ein Kauf wird mit Stückzahl x Kaufpreis eingebucht.
2. Ändert sich danach der Kurs, zählt Stückzahl x aktueller Schlusskurs.
3. Verkaufte Stücke verschwinden aus der Linie. Bei einem Teilverkauf nur
   die verkauften, die übrigen zählen weiter.

Kosten, Steuern, Dividenden und Verkaufserlöse fliessen nicht ein. Am Kauftag
zählen die an diesem Tag gekauften Stücke mit ihrem Kaufpreis, ab dem
nächsten Stichtag mit dem Schlusskurs; bei Interval Woche/Monat/Jahr fällt
ein Kauftag nur selten genau auf einen Stichtag. Aktien ohne Tageswerte
werden seit 31.10.2026 mit Ersatzkursen aus ihren Transaktionen bewertet
(vorher fielen sie heraus und standen in einer Warnzeile), vor ihrem ersten
Kurspunkt trägt eine Aktie nichts bei — beides wie im Depotwert-Chart.

Rechenkern: `PortfolioSeriesCalculator` liefert je Punkt zusätzlich
`marketValue` (siehe dortige Klassendoku "Marktwert-Linie"), ohne
Modus-Parameter an `compute()` — der Wert fällt beim Durchlauf ohnehin an.
Die heute gekauften Lots werden am Stichtag über ihren Index in der
Lot-Liste erkannt: das Datumsraster enthält jedes Kaufdatum, also kann kein
früherer Kauf mehr ausstehen. Verkauft FIFO am selben Tag, gehen zuerst die
älteren Stücke; was von den heutigen Käufen übrig bleibt, zählt mit
Kaufpreis.

Presenter und View: `PortfolioChartMode` (`Development` / `MarketValue`) in
`PortfolioChartTypes.h`, beim Anlegen festgelegt — gleiche Bauweise wie der
Depotwert-/Marktwert-Modus von `ViewShareDetails`. `PortfolioChartPoint`
trägt immer Entwicklung und Marktwert; der Modus entscheidet nur über die
Darstellung:

| | Depotwert-Chart | Marktwert-Chart |
| --- | --- | --- |
| Linie | Entwicklung, grün/rot nach Vorzeichen, Null-Linie | Marktwert, einfarbig blau (kPortfolioMarketValueColor), keine Null-Linie |
| Y-Achse | "Entwicklung (EUR)", Null immer sichtbar | "Marktwert (EUR)", Null nicht erzwungen, nie unter 0 |
| Tooltip | Datum / Entwicklung EUR / Entwicklung % | Datum / Wert EUR |
| Tab-Tooltip | Zeitraum / Entwicklung: X EUR (Y %) | Zeitraum / Marktwert: X EUR |
| Diagnose | "Depotwert-Chart Diagnose", spm-depotwert-chart-diagnose-*.csv | "Marktwert-Chart Diagnose", spm-marktwert-chart-diagnose-*.csv |
| objectName | ViewPortfolioChart | ViewMarketValueChart |

Die Y-Achse des Marktwert-Charts erzwingt die Null bewusst nicht: bei einem
Depot von z. B. 50.000 EUR läge die Kurve sonst als flache Linie am oberen
Rand. Der Diagnose-Export enthält in beiden Charts zusätzlich die Spalte
"Marktwert" je Stichtag und je Aktie.

Zeitraum-Einstellung: beide Charts lesen und schreiben dieselben Schlüssel
`Charts/PortfolioIntervalUnit` und `PortfolioIntervalCount` (Nessie
20.09.2026: "Weil es hier im Prinzip um das Gleiche geht"). Beide werden erst
beim Programmende zerstört; ohne Vorkehrung überschriebe der zuletzt
zerstörte, unveränderte Chart die Änderung des anderen. Der Destruktor
speichert deshalb nur noch, wenn sich Interval oder gewünschte Anzahl
gegenüber dem beim Öffnen gelesenen Wert geändert haben. Während einer
Sitzung laufen die beiden Tabs unabhängig; ändert der Benutzer in beiden,
gewinnt der zuletzt zerstörte.

MainWindow: `kTabMarketValueChart = 3`, eigener Platzhalter-Container und
verzögerte Erzeugung wie beim Depotwert-Chart. Beide `ensure…UpToDate()`
laufen über den gemeinsamen Helfer `ensureChartTabUpToDate()`;
`invalidatePortfolioChart()` markiert beide Charts als veraltet und rechnet
den gerade sichtbaren sofort neu. `activePortfolioTable()` liefert auch auf
dem neuen Tab `nullptr`. Die Startwarnung zu Aktien ohne Tageswerte nennt
jetzt beide Charts.

Damit erledigt: der frühere offene Punkt "Marktwert-Chart" samt der
"Vermögenskurve als zweite Darstellung", siehe "Erledigt / Archiv".

---

## Rechenregeln Depotwert und Marktwert (verbindlich seit 25.10.2026)

Dieser Abschnitt ist die Referenz für alle Rückfragen zu den Werten in den
Tabellen "Kompletter Depotwert" und "Kompletter Marktwert", ihren Footern,
der ShareDetailsForm und den beiden Charts. Die Regeln hat Nessie am
24./25.10.2026 anhand des Berechnungsberichts einer echten Aktie (Alphabet)
festgelegt; die Rechenbeispiele unten sind diese Aktie mit ihren echten
Zahlen. Jedes Beispiel ist als Test festgenagelt
(`tst_sharecalculator`, `test_beispielA_*`, `test_beispielB_*`,
`test_beispielC_*`). Wer eine Regel ändert, ändert Beispiel und Test
gemeinsam.

### Die zwei Sichten

Depotwert beantwortet die Frage "was ist auf dem Konto passiert": mit
Kosten, Steuern und Dividenden, also mit allem, was tatsächlich geflossen
ist.

Marktwert beantwortet die Frage "was hat der Kurs gemacht": rein Kurs, ohne
Kosten, ohne Steuern, ohne Dividenden (Nessies Option A vom 25.10.2026).

Beide Sichten haben zwei Spaltengruppen: "Aktuell" betrachtet nur die noch
gehaltenen Stücke, "Komplett" alle Käufe und Verkäufe der Aktie.

### Regeln Depotwert

| Wert | Rechnung |
|------|----------|
| Kpl. Einzahlung | alle Käufe Stück x Kaufkurs + Kaufkosten - Rabatt + freistehende Kosten |
| Einzahlung (gehalten) | je Kauf: Reststück x Kaufkurs + Kaufkosten x Reststück / Stück - Rabatt anteilig |
| Aktueller Depotstand | Bestand x aktueller Kurs |
| Aktuelle Entwicklung | Aktueller Depotstand - Einzahlung (gehalten) |
| Kpl. Wert (Rückflüsse) | Aktueller Depotstand + Verkäufe nach Kosten und Steuern + Dividenden netto |
| Komplette Entwicklung | Kpl. Wert - Kpl. Einzahlung |
| Prozentwerte | Entwicklung / zugehörige Einzahlung x 100 |

Kosten eines Verkaufs gehören immer zum Verkauf: sie mindern den
Verkaufserlös, nie die Einzahlung.

Die Einzahlung der gehaltenen Stücke folgt FIFO mit den Kosten JE KAUF:
jeder Kauf behält seine eigenen Kosten, und davon bleibt nur der Anteil
seiner Reststücke in der Einzahlung (Nessies Hinweis vom 25.10.2026, siehe
Beispiel c). Eine pauschale Verteilung aller Kaufkosten auf den Bestand wäre
falsch. `ShareCalculator::compute()` rechnet seit jeher so (über das
gespeicherte `BuyObject::volumeSold()`), siehe auch "Anteilige
Kauf-Nebenkosten der FIFO-Zuteilung".

Kpl. Wert ist die Summe der Rückflüsse, NICHT der Gewinn. Der Gewinn ist die
Komplette Entwicklung.

### Kosten einer Aktie

Kosten einer Aktie = Summe aller Kosteneinträge, Gebühren minus Rabatt
(`ShareValues::totalBrokerage`). Das ist der tatsächlich bezahlte Betrag. Er
gilt für die Spalte "Kosten / Dividenden", den Footer "Kosten (ges.)" sowie
für "Kosten gesamt" im Tab "Depot- vs. Marktwert" und im Bericht (Nessies
Entscheidung vom 30.12.2026, v1.42.2). Bis v1.42.1 zeigten diese Stellen die
Gebühren ohne Rabattabzug, obwohl der Erklärungstext daneben den Abzug
nannte und Einzahlung und Verkäufe längst mit Rabatt rechneten.

Gegenprobe: Komplette Entwicklung im Marktwert minus Komplette Entwicklung
im Depotwert = Kosten + Steuern der Verkäufe - Dividenden netto. Sie geht
nur mit den Kosten abzüglich Rabatt auf.

### Zuordnung der Kosteneinträge

Ein Kosteneintrag und sein Beleg verweisen in der Datenbank gegenseitig
aufeinander: `brokerage.buy_guid` bzw. `brokerage.sale_guid` in die eine,
`buys.brokerage_guid` bzw. `sales.brokerage_guid` in die andere Richtung.
Seit v1.42.3 (30.12.2026, Nessies Entscheidung) zählt nur noch, worauf der
Kosteneintrag selbst zeigt:

| Kosteneintrag | Art | Fließt ein in |
|---------------|-----|----------------|
| `buy_guid` gesetzt | Kauf | Einzahlung |
| nur `sale_guid` gesetzt | Verkauf | Verkäufe |
| keins von beiden | freistehend | Kpl. Einzahlung |

Damit hat jeder Eintrag genau eine Art und zählt genau einmal. Mehrere
Einträge zu einem Beleg werden addiert. Zeigt ein Eintrag auf Kauf und
Verkauf, zählt er zum Kauf. Beides legt die Anwendung selbst nicht an.

Umgesetzt an zwei Stellen, die bei einer Änderung zusammen anzupassen sind:

- `BrokerageAssignment` (`app/utils/BrokerageAssignment.h`, header-only):
  Kosten je Kauf (`forBuy()`), freistehende Einträge (`standalone()`), Art
  eines Eintrags (`kindOf()`). Genutzt von `ShareCalculator::compute()`,
  `CalculationBreakdown::buyTable()` und `brokerageTable()`,
  `ModelPortfolioChart::loadPortfolioInput()`,
  `PresenterShareDetails::populateKaeufe()` und
  `ModelShareEdit::totalBuyValue()`.
- `kSelectWithBrokerage` in `SaleRepository`: lädt die Kosten eines Verkaufs
  nach derselben Regel gleich in das `SaleObject`. Alle Ansichten mit
  Verkäufen lesen sie von dort.

"Aktie editieren" summiert Käufe, Verkäufe und Gewinn/Verlust seither aus
denselben Objekten wie die Übersichten. Die drei SQL-Summen
`totalBuyValueBrokerageReduction()`, `totalPayoutBrokerageReduction()` und
`totalProfitLossBrokerageReduction()` sind entfallen. Mit v1.42.4 gilt das auch
für Dividenden und Kosten, siehe "ShareCalculator".

Bis v1.42.2 las jede Stelle für sich: Rechner und Chart bei Käufen über
`buy_guid`, Verkäufe und "Aktie editieren" über `brokerage_guid`, der
Bericht über beides. Bei einseitig verknüpften Daten zählten Verkaufskosten
dadurch doppelt (nur `sales.brokerage_guid` gesetzt) oder gar nicht (nur
`brokerage.sale_guid` gesetzt).

Die Gegenrichtung wird weiter gespeichert. Die Editier-Dialoge für Käufe und
Verkäufe holen den einen Eintrag, den sie bearbeiten, unverändert über
`findByBuyGuid()` bzw. `findBySaleGuid()`; auch die anteiligen Kaufkosten
eines neuen Verkaufs kommen von dort.

### Regeln Marktwert

| Wert | Rechnung |
|------|----------|
| Kpl. Einzahlung | alle Käufe Stück x Kaufkurs |
| Einzahlung (gehalten) | je Kauf: Reststück x Kaufkurs |
| Aktueller Depotstand | Bestand x aktueller Kurs, identisch zum Depotwert |
| Aktuelle Entwicklung | Aktueller Depotstand - Einzahlung (gehalten) |
| Kpl. Marktwert (Rückflüsse) | Aktueller Depotstand + alle Verkäufe Stück x Verkaufskurs (brutto) |
| Komplette Entwicklung | Kpl. Marktwert - Kpl. Einzahlung |
| Prozentwerte | Entwicklung / zugehörige Einzahlung x 100 |

### Wo welche Regel wirkt

| Stelle | Depotwert | Marktwert |
|--------|-----------|-----------|
| Tabelle, Spalten Aktuell | purchaseValueFinal, curValue, profitLossFinal | purchaseValue, curValue, profitLoss |
| Tabelle, Spalten Komplett | completePurchase, completeCurValue, completeProfitLoss | completePurchaseMarket, completeCurValueMarket, completeProfitLossMarket |
| Footer Aktueller Depotstand | Summe curValue | Summe curValue |
| ShareDetails, Box Aktuell | Bestandswert - Einzahlung (gehalten) | Bestandswert - Einzahlung (gehalten) |
| ShareDetails, Box Gesamt | Kurswert + Dividenden + Verkäufe netto - Kpl. Einzahlung | Kurswert + Verkäufe brutto - Kpl. Einzahlung |
| ShareDetails, Gewinne/Verluste | Auszahlung und G/V mit Kosten und Steuern | Verkaufswert brutto, G/V = Verkaufswert - Kaufwert |
| Chart, Prozent-Nenner | Kaufwert aller Käufe + Kauf- und freistehende Kosten | (kein Prozentwert) |
| Chart, Linie Komplett (01.11.2026) | Komplette Entwicklung (alle Aktien) | Kpl. Marktwert (Marktwert + Verkäufe brutto) |
| Chart, Linie Aktuell (01.11.2026) | Aktuelle Entwicklung (gehaltene Stücke, ohne Dividenden) | Marktwert der gehaltenen Stücke |

Box Aktuell in der ShareDetailsForm (Entscheidung 3, 25.10.2026, in beiden
Modi): Anteile x Kurs = Bestandswert, minus Einzahlungen (Bestand), gleich
Gewinn / Verlust (aktuell) plus Entwicklung in Prozent. Keine Dividenden und
keine realisierten Gewinne; die stehen nur in der Box Gesamt. Damit zeigt
die Box exakt die Tabellenspalten "Einzahlung" und "Aktuelle Entwicklung".

Prozentwert des Depotwert-Charts (Entscheidung 5, 25.10.2026): Nenner ist
das eingesetzte Kapital bis zum Stichtag, also Kaufwert aller Käufe plus
kaufgebundene und freistehende Kosten (`PortfolioSeriesPoint::investedTotal`,
gesteuert über `PortfolioCostEvent::investment`). Das ist derselbe Nenner
wie "Kpl. Einzahlung" im Footer; am rechten Rand stimmen Euro und Prozent
damit beide überein. Verkaufsgebundene Kosten mindern die Linie, zählen aber
nicht zum Nenner.

### Beispiel a: vollständig verkauft

Ausgangsdaten (Alphabet, echte Zahlen):

```
Kauf      200 x 48,595 =  9.719,00   Kosten 30,95
Verkauf   200 x 145,00 = 29.000,00   Kosten 69,90   Steuern 5.058,76
Dividenden netto                109,80   (vier Zahlungen)
Bestand   0
```

Depotwert:

```
Kpl. Einzahlung       =  9.719,00 + 30,95                      =  9.749,95
Einzahlung (gehalten) =  0,00
Aktueller Depotstand  =  0 x 293,85                            =      0,00
Aktuelle Entwicklung  =  0,00 - 0,00                           =      0,00
Verkäufe netto        = 29.000,00 - 69,90 - 5.058,76           = 23.871,34
Kpl. Wert             =  0,00 + 23.871,34 + 109,80             = 23.981,14
Komplette Entwicklung = 23.981,14 - 9.749,95                   = 14.231,19
                      = 14.231,19 / 9.749,95 x 100             =   145,96 %
```

Marktwert:

```
Kpl. Einzahlung       = 200 x 48,595                           =  9.719,00
Einzahlung (gehalten) =  0,00
Aktueller Depotstand  =  0 x 293,85                            =      0,00
Aktuelle Entwicklung  =  0,00
Verkäufe brutto       = 200 x 145,00                           = 29.000,00
Kpl. Marktwert        =  0,00 + 29.000,00                      = 29.000,00
Komplette Entwicklung = 29.000,00 - 9.719,00                   = 19.281,00
                      = 19.281,00 / 9.719,00 x 100             =   198,38 %
```

Bis 25.10.2026 zeigte der Marktwert-Footer "Aktueller Depotstand" bei leerem
Depot 14.222,24 (Kurswert plus realisierter Gewinn), die Komplette
Entwicklung im Marktwert 14.121,39 mit Kpl. Marktwert 23.840,39 (realisierter
Gewinn MIT Kosten und Steuern auf die Einzahlung OHNE Kosten), und der
Depotwert-Chart 146,43 % statt 145,96 % (Nenner ohne Kosten). Die Box
Aktuell zeigte Dividenden und Verkaufsgewinn statt 0.

### Beispiel b: Teilverkauf, 80 Stück gehalten

Dieselbe Aktie, aber nur 120 der 200 Stück verkauft; Kurs 293,85, Steuern
des Verkaufs 3.027,88:

```
Kauf      200 x 48,595 =  9.719,00   Kosten 30,95
Verkauf   120 x 145,00 = 17.400,00   Kosten 69,90   Steuern 3.027,88
Dividenden netto                109,80
Bestand   80
```

Depotwert:

```
Kpl. Einzahlung       =  9.719,00 + 30,95                      =  9.749,95
Einzahlung (gehalten) = 80 x 48,595 + 30,95 x 80 / 200
                      =  3.887,60 + 12,38                      =  3.899,98
Aktueller Depotstand  = 80 x 293,85                            = 23.508,00
Aktuelle Entwicklung  = 23.508,00 - 3.899,98                   = 19.608,02
                      = 19.608,02 / 3.899,98 x 100             =   502,77 %
Verkäufe netto        = 17.400,00 - 69,90 - 3.027,88           = 14.302,22
Kpl. Wert             = 23.508,00 + 14.302,22 + 109,80         = 37.920,02
Komplette Entwicklung = 37.920,02 - 9.749,95                   = 28.170,07
                      = 28.170,07 / 9.749,95 x 100             =   288,93 %
```

Gegenprobe Depotwert, die Komplette Entwicklung zerfällt in ihre Teile:

```
realisiert   = 14.302,22 - (9.749,95 - 3.899,98)               =  8.452,25
Dividenden                                                     =    109,80
aktuell                                                        = 19.608,02
Summe        =  8.452,25 + 109,80 + 19.608,02                  = 28.170,07
```

Marktwert:

```
Kpl. Einzahlung       = 200 x 48,595                           =  9.719,00
Einzahlung (gehalten) =  80 x 48,595                           =  3.887,60
Aktueller Depotstand  =  80 x 293,85                           = 23.508,00
Aktuelle Entwicklung  = 23.508,00 - 3.887,60                   = 19.620,40
                      = 19.620,40 / 3.887,60 x 100             =   504,69 %
Verkäufe brutto       = 120 x 145,00                           = 17.400,00
Kpl. Marktwert        = 23.508,00 + 17.400,00                  = 40.908,00
Komplette Entwicklung = 40.908,00 - 9.719,00                   = 31.189,00
                      = 31.189,00 / 9.719,00 x 100             =   320,91 %
```

Gegenprobe Marktwert:

```
realisiert   = 17.400,00 - (9.719,00 - 3.887,60)               = 11.568,60
aktuell                                                        = 19.620,40
Summe        = 11.568,60 + 19.620,40                           = 31.189,00
```

Der Aktuelle Depotstand ist in beiden Sichten gleich (23.508,00). Der
Unterschied der Aktuellen Entwicklung (19.608,02 gegen 19.620,40) sind genau
die 12,38 anteiligen Kaufkosten der gehaltenen Stücke.

### Beispiel c: FIFO mit Kosten je Kauf

Zwei Käufe mit eigenen Kosten, 120 Stück verkauft:

```
Kauf 1    100 x 40,00  =  4.000,00   Kosten 20,00
Kauf 2    100 x 57,19  =  5.719,00   Kosten 10,95
Verkauf   120 Stück
```

FIFO verbraucht zuerst Kauf 1 vollständig (100 Stück), dann 20 Stück aus
Kauf 2. Gehalten werden 80 Stück aus Kauf 2:

```
Einzahlung (gehalten) Marktwert = 80 x 57,19                   =  4.575,20
Kosten gehalten                 = 10,95 x 80 / 100             =      8,76
Einzahlung (gehalten) Depotwert =  4.575,20 + 8,76             =  4.583,96
```

Falsch wäre die pauschale Verteilung aller Kaufkosten über den Bestand:

```
30,95 x 80 / 200                                               =     12,38
```

Die 20,00 Kosten von Kauf 1 sind mit dessen letztem Stück vollständig in den
verkauften Teil gewandert; im Bestand ist von ihnen nichts mehr übrig.

### Entscheidungen im Überblick

| Nr | Frage | Entscheidung (24./25.10.2026) |
|----|-------|-------------------------------|
| 1 | Berechnungsbericht mit Realwerten und anonymisiert | ein Menüeintrag, zwei Dateien (v1.27.0) |
| 2 | Ersetzungsliste der Anonymisierung | ausreichend (v1.27.0) |
| 3 | Box Aktuell und Footer Aktueller Depotstand | nur Bestand, in beiden Modi und an beiden Stellen |
| 4 | Rechenweg Marktwert | Option A, rein Kurs |
| 5 | Prozent-Nenner Depotwert-Chart | Kaufwert mit Kosten, wie Footer |

Offen blieb danach nur die zweite Kurve je Chart; erledigt am 01.11.2026, siehe
"PortfolioChartForm-Details", "Zwei Linien je Chart".

---

## Berechnungsbericht (ergänzt 23.10.2026, v1.27.0)

Diagnose-Werkzeug zum damals offenen Punkt "Depotwert/Marktwert: Tabellen und
Charts zeigen unterschiedliche Bezugsgrößen" (heute "Depotwert/Marktwert:
zweite Kurve je Chart", die Rechenfehler sind seit 25.10.2026 behoben). Die Summe im Tab "Kompletter
Marktwert" passte nicht zum Endwert des Marktwert-Charts; aus der Oberfläche
liess sich nicht nachvollziehen, welche Aktie und welcher Term das
verursacht. Der Bericht legt jede Rechnung offen.

Nessies Vorgaben vom 19./23.10.2026:

- Format zunächst nur Text (`.txt`); CSV kann bei Bedarf folgen.
- Ausführliche, vollständige Auflistung je Aktie.
- Alle Aktien, auch vollständig verkaufte — ob die Abweichung an ihnen
  liegt, ist ausdrücklich noch offen.
- Abgleich mit beiden Charts im Bericht, damit sicher ist, dass Übersicht
  und Chart zusammenpassen.
- Aufruf vorerst nur bei `Debug/ShowDiagnostics` über Hilfe →
  "Berechnungsbericht speichern…"; ein dauerhafter Menüeintrag ist später
  schnell gemacht. Seit v1.28.0 ist der Bericht zusätzlich immer über den
  Knopf "Bericht speichern…" im Tab "Depot- vs. Marktwert" erreichbar, ohne
  Debug-Schalter; der Menüeintrag bleibt hinter dem Schalter.
- Ein Menüeintrag schreibt zwei Dateien (24.10.2026): Realwerte unter dem
  gewählten Namen, daneben die anonymisierte Fassung mit dem Zusatz
  "-anonymisiert". Ersetzt werden Aktienname (Aktie 1, 2, …), WKN und ISIN
  (WKN-1, ISIN-1, …), Depotnummern (Depot 1, 2, …; gleiche Nummer gleiche
  Bezeichnung, auch über Aktien hinweg) und der Portfolio-Pfad. Beträge,
  Kurse, Stückzahlen und Daten bleiben, sie sind der Inhalt der Analyse; der
  Kopf weist darauf hin, dass eine bekannte Aktie über Kurs und Datum
  trotzdem erkennbar bleibt. Umgesetzt in `CalculationReport::anonymize()`
  und `anonymizedFilePath()`.

Aufbau:

- Teil 1, je Aktie: Kopf (WKN, ISIN, Kurs, Bestand, Hinweis "vollständig
  verkauft"), Splits, Käufe (Stück, Kurs, Kaufwert ohne Kosten, zugeordnete
  Kosten, Kaufwert mit Kosten, gespeichertes "verkauft" und
  FIFO-Nachrechnung, bei Splits zusätzlich heutige Skala; Summenzeile und
  Einheiten an allen Werten, Nessies Wunsch 23.10.2026), Verkäufe,
  Dividenden (Steuern aufgeschlüsselt in Quellensteuer, Kapitalertragsteuer
  und Soli) und Kosten (Provision, Makler, Börse, Brutto, Rabatt, Netto) —
  alle mit Summenzeile und Einheiten —, Bestand
  (gekauft, verkauft, rechnerisch, FIFO, Tabelle), alle Werte der Tabellen
  "Kompletter Marktwert" und "Kompletter Depotwert" nebeneinander mit
  Differenzspalte (Nessies Wunsch 23.10.2026, damit die Unterschiede beider
  Sichten sofort auffallen) und dem Rechenweg rechts neben jeder Zeile —
  "beide:" bei gleichem Rechenweg, sonst Marktwert in der Zeile und Depotwert
  in einer Fortsetzungszeile darunter, Trennlinie nach jedem Punkt
  (ebenfalls 23.10.2026), die
  Chart-Werte am letzten Stichtag der Aktie und der Abgleich Tabelle gegen
  Chart.
- Teil 2, Gesamtübersicht: je Aktie eine Zeile in Marktwert- und
  Depotwert-Sicht mit Summenzeile, beide Footer genau so berechnet wie in
  `MainWindow::updatePortfolioFooters()`, die portfolioweiten Chart-Endwerte
  und der Abgleich Footer gegen Chart.
- Teil 3: zuerst die echten Abweichungen, darunter getrennt die Hinweise.

Kursunterschied: Die Tabelle bewertet mit dem aktuellen Kurs der Aktie, der
Chart mit dem letzten Tageswert. Seit 30.10.2026 bewertet auch der Chart am
rechten Rand mit dem aktuellen Kurs (siehe "PortfolioChartForm-Details",
"Aktueller Kurs am rechten Rand"); ein Unterschied bleibt nur, wenn der
letzte Tageswert neuer ist als der letzte Kursabruf. Die Chart-Werte je
Aktie heissen im Bericht seither "Kurs (aktueller Kurs)" bzw. "Kurs
(Schlusskurs, letzter Tageswert)". Der Unterschied selbst ist erwartbar und
wird nur als Hinweis geführt. Er überträgt sich auf Marktwert und
Entwicklung; der Bericht rechnet deshalb je Aktie den Kurseffekt aus
(Chart-Bestand × (aktueller Kurs − letzter Tageswert)). Geht eine Differenz
vollständig darin auf, steht sie als "durch Kurs erklärt" bei den Hinweisen;
bleibt ein Rest, ist sie eine Abweichung, und der Bericht nennt Kursanteil
und Rest getrennt. Im Testportfolio während der Entwicklung blieb so genau
eine Abweichung übrig: der Footer "Aktueller Depotstand" im Marktwert-Tab mit
einem Rest in Höhe der Summe der realisierten Gewinne. Behoben am 25.10.2026
mit den "Rechenregeln Depotwert und Marktwert"; die Zeilen- und Rechenwegtexte
des Berichts folgen seither diesen Regeln (Zeile 7 Verkäufe brutto
beziehungsweise netto, Zeile 8 und 9 realisiert je Sicht, Zeile 14 in beiden
Sichten Kurswert), und Teil 2 nennt zusätzlich das eingesetzte Kapital als
Prozent-Nenner des Depotwert-Charts.

Aktien ohne Tageswerte (Nebenbefund aus Nessies Testdepot, 26.10.2026): Sie
zählen in Tabelle und Footer, fehlen aber in beiden Charts. Im Abgleich
Footer gegen Chart stand ihr Beitrag deshalb als Abweichung in Teil 3, im
Testdepot die Komplette Entwicklung einer verkauften Aktie mit 1.279,86 EUR.
Seither gilt ihr Footer-Beitrag (Kurswert beziehungsweise Komplette
Entwicklung) wie der Kursunterschied als Erklärung: geht die Differenz darin
auf, steht sie als "durch Aktien o. Tageswerte erklärt" bei den Hinweisen;
bleibt ein Rest, nennt die Abweichung beide Anteile und den Rest. Der Befund
"keine Tageswerte, fehlt in beiden Charts" je Aktie bleibt eine Abweichung,
weil er auf fehlende Daten hinweist.

Seit 31.10.2026 (v1.29.0) betrifft das nur noch Aktien ohne Tageswerte UND
ohne Transaktionen: alle übrigen bewerten die Charts mit Ersatzkursen (siehe
"PortfolioChartForm-Details", "Ersatzkurse für Aktien ohne Tageswerte"). Sie
stehen in Teil 3 als Hinweis "keine Tageswerte, in den Charts mit Kauf- und
Verkaufskursen bewertet (Ersatzkurse)", der Chartwert heisst "Kurs
(Ersatzkurs aus Kauf/Verkauf)". Für den Fonds aus dem Testdepot entfallen
damit die Abweichung und der Gesamt-Hinweis.

Bezeichnung angepasst in v1.29.1 (31.10.2026): Was der Abgleich Footer gegen
Chart als Erklärung heranzieht, sind seither nur noch Aktien ohne Tageswerte
UND ohne Transaktionen. Bericht und Tab nennen sie deshalb "Aktien ohne
Kursdaten" (Zeilen "Aktien ohne Kursdaten: Kurswert / Kompl. Entw." in
Teil 2, Begründung "durch Aktien o. Kursdaten erklärt"); bis v1.29.0 hiessen
sie "Aktien ohne Tageswerte". Die Werte sind unverändert.

Kurs-Abgleich ohne Bestand (31.10.2026, Nessies Entscheidung, Punkt A): Sind
Bestand in Tabelle und Chart 0, geht der Kurs in keinen Wert ein. Die Zeile
"Kurs (Tabelle / Chart)" steht dann mit Ergebnis "ohne Bestand" im Abgleich
und erscheint nicht in Teil 3. Anlass waren 13 vollständig verkaufte Aktien
in Nessies Depot, deren gespeicherter Kurs nicht mehr abgerufen wird,
während die Tageswerte weiterlaufen (z. B. 27,52 gegen Schlusskurs 167,70).
Die übrigen vier Abgleichzeilen prüfen unverändert.

Umsetzung: `CalculationReport` (`app/utils/CalculationReport.*`), zweiteilig
wie Presenter und Rechenkern der Charts. `collect()` liest alle Aktien, ruft
für die Tabellenwerte `ShareCalculator::compute()` mit Kurs und Vortageskurs
auf (wie MainWindow) und für die Chartwerte `ModelPortfolioChart` plus
`PortfolioSeriesCalculator` über die gesamte Historie (wie die Charts) — je
Aktie einzeln für ihren Beitrag und einmal über alle Aktien für die Summe.
`build()` formatiert datenbankfrei und ist dadurch direkt testbar.
`replayFifoSold()` spielt alle Verkäufe einer Aktie über
`SaleFifoAllocator` neu gegen ihre Käufe — je Depot und nur gegen Käufe bis
zum Verkaufsdatum, wie die Verkaufsmaske — und stellt das Ergebnis dem
gespeicherten `BuyObject::volumeSold()` gegenüber, aus dem
`ShareCalculator` den Bestand ableitet. Der Depotwert- und Marktwert-Chart
rechnen FIFO dagegen ohne Depot-Trennung; auch das macht der Bericht über den
Bestands- und Kaufwert-Abgleich sichtbar.

Lange Tabellen wiederholen nach je 40 Datenzeilen ihre Titelleiste
(Überschrift und Linie, `CalculationReport::kHeaderRepeatRows`), damit beim
Scrollen klar bleibt, welche Spalte was enthält (Nessies Wunsch 23.10.2026).
Nie am Tabellenende und nie vor einer Summenzeile.

Spaltenbreiten der Texttabellen sind Mindestbreiten: ein längerer Inhalt
oder eine längere Überschrift verbreitert die Spalte für alle Zeilen
(Bugfix 23.10.2026 — eine neunstellige Depotnummer verschob vorher die
Datenzeilen gegenüber Kopf- und Summenzeile um ein Zeichen).

Bewusst reine Diagnose: der Bericht korrigiert nichts. Die Texte laufen nicht
über `tr()`, weil der Bericht eine Diagnose-Datei ist und keine Oberfläche.
Geschrieben wird UTF-8 mit BOM, wie beim Diagnose-Export der Charts.
`MainWindow::onSaveCalculationReport()` enthält nur den Dateidialog und wird
wie alle exec()-Pfade nicht automatisiert; getestet sind
`tst_calculationreport` und die Sichtbarkeit der Aktion in `tst_mainwindow`.

Seit 27.10.2026 kommen die Gegenüberstellung Marktwert/Depotwert, die
Footer-Werte, der Abgleich gegen die Charts und die Auffälligkeiten (Teil 3)
aus `CalculationBreakdown`, demselben Zeilenmodell wie der Tab
"Depot- vs. Marktwert" (siehe dort). Der Berichtstext ist dabei unverändert
geblieben. Seit v1.30.1 (17.11.2026) gilt das auch für die Zahlen der
Tabellen Käufe, Verkäufe, Dividenden, Kosten und des Blocks "Bestand
(heutige Skala)" sowie für die FIFO-Nachrechnung; `buildShareSection()`
formatiert sie nur noch (siehe "Gemeinsames Zeilenmodell" unter "Tab
Depot- vs. Marktwert"). Der Tab hat einen eigenen Knopf "Bericht speichern…", der
`onSaveCalculationReport()` aufruft; damit ist der Bericht auch ohne
`Debug/ShowDiagnostics` erreichbar, der Menüeintrag bleibt hinter dem
Schalter.

---

## Tab Depot- vs. Marktwert (ergänzt 27.10.2026, v1.28.0)

Der Berechnungsbericht legt jede Rechnung offen, aber nur als Datei. Der Tab
"Depot- vs. Marktwert" zeigt dieselbe Gegenüberstellung in der Oberfläche und
nennt zu jedem Wert, an welcher Stelle der Tabs "Kompletter Depotwert" und
"Kompletter Marktwert", ihrer Footer und der beiden Charts er erscheint. So
lässt sich jeder Wert aus einer Übersicht bis zu seiner Rechnung
zurückverfolgen, genau wie im Bericht.

Nessies Entscheidungen vom 27.10.2026:

- Immer sichtbar, nicht nur mit `Debug/ShowDiagnostics`.
- Name "Depot- vs. Marktwert", an letzter Stelle (`kTabCalculationOverview
  = 4`); die Indizes der vier bestehenden Tabs bleiben unverändert.
- Stand heute, kein Stichtag — sonst passten die Werte nicht mehr zu den
  Tabellen.
- Je Aktie vorerst nur die Gegenüberstellung und der Abgleich gegen die
  Charts. Transaktionen und FIFO-Bestandsabgleich stehen weiter nur im
  Bericht (offener Punkt; seit v1.31.0 umgesetzt, siehe "Transaktionen und
  FIFO im Tab").
- "Fließt ein in" als reiner Text (Variante a). Anklickbar (Variante b)
  und ein Kontextmenü "Rechenweg anzeigen" in den Tabellen, das in den Tab
  springt, waren als offener Punkt vorgesehen; beides hat Nessie am
  17.11.2026 gestrichen.
- Der Bericht bekommt die Spalte "Fließt ein in" nicht (Variante b); sein
  Text bleibt unverändert.
- Refactoring und Tab in einem Commit.

### Aufbau

- Oben eine Kopfzeile: Stand (Zeitpunkt der Rechnung), Anzahl Aktien im
  Bestand und verkauft, Anzahl Abweichungen und Hinweise.
- Links die Auswahl: "Gesamt / Footer" ganz oben, darunter die Gruppen "Im
  Bestand" und "Vollständig verkauft" mit den Aktien in Berichtsreihenfolge.
  Jeder Eintrag trägt ein Symbol für Abweichung (`SearchFailed`, Farbe
  Fehler), Hinweis (`SearchInfo`, Farbe Warnung) oder ok (`SearchOk`); der
  Tooltip nennt die Anzahl. Vorauswahl ist "Gesamt / Footer"; nach einem
  Neuladen bleibt die Auswahl erhalten, solange es die Aktie noch gibt.
- Rechts bei einer Aktie: Kopf mit WKN, ISIN, Kurs, Vortag und Bestand, dann
  die 14 Zeilen der Gegenüberstellung aus dem Bericht (Nr, Wert, Marktwert,
  Depotwert, Depot − Markt, Rechenweg, Fließt ein in), darunter der Abgleich
  Tabelle gegen Chart (fünf Zeilen, Ergebnis eingefärbt) mit Chart-Stichtag
  und Kurseffekt, darunter die Auffälligkeiten dieser Aktie.
- Rechts bei "Gesamt / Footer": beide Footer nebeneinander (zehn Zeilen),
  der Abgleich Footer gegen Chart (drei Zeilen) mit Kurseffekt und Aktien
  ohne Tageswerte, darunter alle Auffälligkeiten — dieselbe Liste wie Teil 3
  des Berichts.
- Der Tooltip einer Zeile zeigt den Rechenweg je Sicht und, bei
  abgeleiteten Werten, die Rechnung mit den eingesetzten Zahlen, z. B.
  "744,00 − 600,00 = 144,00".
- Unten "Bericht speichern…" (siehe "Berechnungsbericht").

### Gemeinsames Zeilenmodell

`CalculationBreakdown` (`app/utils/CalculationBreakdown.*`, zustandslos,
datenbankfrei) ist aus `CalculationReport` herausgelöst, damit Bericht und
Tab ihre Zeilen nicht zweimal zusammenbauen — sonst liefen sie früher oder
später auseinander, wie damals die `parseDouble()`-Kopien.

- `shareRows()`: die 14 Zeilen je Aktie mit Werten, Rechenweg, Rechnung mit
  Zahlen und "Fließt ein in".
- `footerTotals()`: beide Footer mit genau den Aufrufen aus
  `MainWindow::updatePortfolioFooters()`; `footerRows()` stellt sie in zehn
  Zeilen gegenüber (nur im Tab).
- `check()`, `shareChecks()`, `totalChecks()`: der Abgleich gegen die Charts
  samt Erklärung durch Kursunterschied und Aktien ohne Tageswerte
  (vorher `compare()` im Bericht).
- `shareFindings()`, `findings()`: Abweichungen und Hinweise, erst je Aktie,
  dann Footer gegen Chart — Teil 3 des Berichts.
- Formatierung (`money()`, `euro()`, `volume()`, `price()`, `percent()`)
  mit der Null-Bereinigung vom 24.10.2026.
- Transaktionstabellen je Aktie (ergänzt 17.11.2026, v1.30.1):
  `buyTable()`, `saleTable()`, `dividendTable()`, `brokerageTable()` und
  `stockSummary()` liefern die Zeilen samt Summen als reine Zahlen;
  `replayFifoSold()` spielt die Verkäufe FIFO nach. Siehe "Transaktionen
  und Bestand" unten.

Der Bericht rendert diese Zeilen als Text, der Tab als Qt-Tabellen. Die
Zahlenrechnung (`marketFigures`/`depotFigures`) und "Fließt ein in"
(`usedIn`) nutzt nur der Tab.

### Fließt ein in

Spaltennamen wie die Ueberschriften der Tabellen; "oben" und "unten" meinen
die beiden Zeilen einer Zelle. Die Footer-Werte stehen immer in derselben
Spalte wie der Tabellenwert darueber, im Tab deshalb knapp als "-> Footer"
geschrieben:

| Nr | Wert | Erscheint in |
|----|------|--------------|
| 1 | Einzahlung (gehaltene Stücke) | beide Tabs, Spalte "Einzahlung / Marktwert" oben; Footer Zeile "Einzahlung (gesamt)" als Summand |
| 2 | Kurswert gehaltener Stücke | beide Tabs, Spalte "Einzahlung / Marktwert" unten; Footer Zeile "Aktueller Depotstand" als Summand; Endwert des Marktwert-Charts |
| 3 | Aktuelle Entwicklung | beide Tabs, Spalte "Aktuelle Entwicklung" oben; Footer Zeile "Entwicklung (gesamt)" (Depotwert über Depotstand − Einzahlung) |
| 4 | Aktuelle Entwicklung % | beide Tabs, Spalte "Aktuelle Entwicklung" unten |
| 5, 6 | Kosten, Dividenden | Depotwert-Tab, Spalte "Kosten / Dividenden" oben bzw. unten; Footer "Kosten (ges.)" bzw. "Dividenden (ges.)" |
| 7 bis 9 | Verkäufe, Realisiert | keine eigene Spalte — Verkäufe stecken im Kpl. Marktwert bzw. Kpl. Wert, realisiert ist informativ |
| 10 | Kpl. Einzahlung | beide Tabs, Spalte "Kpl. Einzahlung / Kpl. Marktwert" oben; Footer Zeile "Einzahlung (gesamt)" in dieser Spalte |
| 11 | Kpl. Marktwert / Kpl. Wert | dieselbe Spalte unten; Footer Zeile "Aktueller Depotstand" in dieser Spalte |
| 12 | Komplette Entwicklung | beide Tabs, Spalte "Komplette Entwicklung" oben; Footer Zeile "Entwicklung (gesamt)" in dieser Spalte; Endwert des Depotwert-Charts |
| 13 | Komplette Entwicklung % | dieselbe Spalte unten und der Entwicklungs-Pfeil davor |
| 14 | Beitrag Footer Aktueller Depotstand | beide Footer, Zeile "Aktueller Depotstand" |

@note Die Texte stehen in `CalculationBreakdown.cpp` an einer Stelle
(Konstanten `kCol…`, `kRow…` und die Helfer `cell()`, `footer()`,
`footerCell()`). Wer eine Spalte in
`MainWindow::setupCentralWidget()` umbenennt, ändert sie dort mit.

### Transaktionen und Bestand (Refactor 17.11.2026, v1.30.1)

Bis v1.30.0 rechnete `CalculationReport::buildShareSection()` die Zahlen
seiner Tabellen Käufe, Verkäufe, Dividenden und Kosten und des Blocks
"Bestand (heutige Skala)" direkt beim Erzeugen des Textes. Damit der Tab
"Depot- vs. Marktwert" diese Tabellen ebenfalls zeigen kann (siehe offener
Punkt "Tab Depot- vs. Marktwert: weitere Ausbaustufen", Teil 3), liegt die
Rechnung seit v1.30.1 in `CalculationBreakdown`. Der Bericht formatiert nur
noch; sein Text ist Zeichen für Zeichen gleich geblieben. Rechnungen und
Summierreihenfolge sind unverändert übernommen, damit auch Rundungen gleich
ausfallen.

| Funktion | Rechnung |
| --- | --- |
| `buyTable()` | Kaufwert = Stück x Kurs, kaufmännisch gerundet; Kosten je Kauf = `BrokerageAssignment::forBuy()`, Gebühren minus Rabatt (seit v1.42.3); verkauft gespeichert und nach FIFO; Rest nach FIFO; Stück und Kurs in heutiger Skala; Summen (verkaufte Mengen immer in heutiger Skala) |
| `saleTable()` | Verkaufswert gerundet; Auszahlung = Verkaufswert - Gebühren + Rabatt - Steuern; Stück-Summe in heutiger Skala |
| `dividendTable()` | Satz je Stück in der Belegwährung; Steuern aufgeschlüsselt; Summen ohne Stück und Satz |
| `brokerageTable()` | Zuordnung Kauf, Verkauf oder freistehend; Brutto und Netto; Summen |
| `stockSummary()` | gekauft, verkauft, rechnerisch, nach FIFO, Tabelle (heutige Skala) |
| `replayFifoSold()` | FIFO-Nachrechnung wie die Verkaufsmaske |

Zeilen in Beleg-Skala, Felder mit `Today` in heutiger Skala. Die Splits
selbst zeigt der Bericht direkt aus `ShareSplitObject`; dort wird nichts
gerechnet, deshalb gibt es keine eigene Funktion dafür.

`replayFifoSold()` ist mit umgezogen, damit `CalculationBreakdown.cpp` ohne
`CalculationReport.cpp` auskommt — sonst bräuchte `tst_calculationoverviewform`
die Repositories und `ModelPortfolioChart`, die `collect()` einbindet.
`CalculationReport::replayFifoSold()` bleibt als Weiterleitung bestehen.
Das Testziel `tst_calculationoverviewform` übersetzt dafür zusätzlich
`SaleFifoAllocator.cpp`.

Geprüft durch sieben neue Fälle in `tst_calculationbreakdown` und die
unveränderten Fälle in `tst_calculationreport`. Weil diese nur Ausschnitte
des Textes prüfen, gehört zur Abnahme zusätzlich je ein Bericht vor und nach
dem Umbau (Realwerte und anonymisiert); beide Paare müssen gleich sein.

### Transaktionen und FIFO im Tab (ergänzt 18.11.2026, v1.31.0)

Rest des offenen Punkts "Tab Depot- vs. Marktwert: weitere Ausbaustufen"
(Teil 3, siehe "Erledigt / Archiv"). Der Bericht zeigte je Aktie die
Transaktionen und den FIFO-Bestandsabgleich, der Tab bisher nicht.

Nessies Entscheidungen vom 17.11.2026 (nach drei Skizzen: Reiter, Gruppen
zum Aufklappen, Mischform):

1. Mischform: Die Gegenüberstellung bleibt oben, der Teiler bleibt. Unter
   dem Teiler steht ein eigener Bildlaufbereich mit Gruppen zum Aufklappen
   (`CollapsibleSection`), deren Kopfzeile auch zugeklappt eine Kurzinfo
   zeigt.
2. Der Auf-/Zu-Zustand wird nicht gespeichert; bei jeder Auswahl und jedem
   Neuladen gilt wieder der Ausgangszustand.
3. Ausgangszustand: "Abgleich Tabelle gegen Chart" offen; "Auffälligkeiten"
   offen, sobald es einen Eintrag gibt, auch nur einen Hinweis; jede Gruppe
   mit Abweichung offen; alle anderen zu.
4. Je Art eine Gruppe mit den Spalten und Summenzeilen des Berichts: Käufe,
   Verkäufe, Dividenden, Kosten, Splits; dazu "Bestand / FIFO". Leere Arten
   bleiben sichtbar ("Käufe (0)", Kurzinfo "keine").
5. "verk. gespeich." und "verk. FIFO" stehen wie im Bericht auch in den
   Käufen, nicht nur in "Bestand / FIFO".
6. Eine FIFO-Abweichung wird keine Auffälligkeit und ändert das Symbol der
   Aktie links nicht; sie zeigt sich nur in der Gruppe (rote Zelle,
   Kurzinfo, aufgeklappt). Bericht und Liste der Auffälligkeiten bleiben
   unverändert.
7. Die Teile 1 und 2 des offenen Punkts (Navigation aus den Tabellen und
   anklickbares "Fließt ein in") entfallen.

Kurzinfos der Kopfzeilen:

| Gruppe | Kurzinfo |
| --- | --- |
| Abgleich | "alles ok", sonst Anzahl Abweichungen und Hinweise; ohne Abgleich "kein Abgleich möglich" |
| Auffälligkeiten | "keine", sonst Anzahl Abweichungen und Hinweise |
| Käufe | Stück (heutige Skala) und Kaufwert mit Kosten |
| Verkäufe | Stück (heutige Skala) und Auszahlung |
| Dividenden, Kosten | Netto-Summe |
| Splits | Faktor und Ex-Tag je Split |
| Bestand / FIFO | "n Käufe abweichend" (falls ja) und "Bestand ok" bzw. "Bestand abweichend" |

"Bestand / FIFO" zeigt zwei Tabellen: je Kauf Stück, verkauft gespeichert,
verkauft nach FIFO, Differenz (gespeichert − FIFO) und Rest nach FIFO, mit
Summenzeile; darunter die fünf Zeilen des Berichtsblocks "Bestand (heutige
Skala)". Abweichend heißt: eine Differenz je Kauf, ein FIFO-Bestand
ungleich dem rechnerischen oder ein Tabellenbestand ungleich einem der
beiden (Toleranz `kVolumeTolerance`).

Alle Zahlen kommen aus `CalculationBreakdown` (`buyTable()` bis
`stockSummary()`, seit v1.30.1 gemeinsam mit dem Bericht, siehe
"Transaktionen und Bestand"). Der Presenter formatiert sie in
`CalculationOverviewGroup`/`CalculationOverviewTable` und legt den
Auf-/Zu-Zustand fest (`applyGroupStates()` für Abgleich und
Auffälligkeiten, je Gruppe in `buildShareDetail()`); "Gesamt / Footer" hat
keine Gruppen. Die View baut die Gruppen bei jedem `showDetail()` neu auf.
Die Tabellen darin sind so hoch wie ihr Inhalt, gescrollt wird nur der
Bildlaufbereich darum. Zur Breite siehe "Spaltenverteilung" unten.

`CollapsibleSection` (`app/widgets/CollapsibleSection.h`) ist header-only
ohne `Q_OBJECT` wie `GridStyle.h`: Kopfzeile mit Pfeil, Titel und Kurzinfo,
`setExpanded()`, `bodyLayout()`.

Rahmen (v1.31.1, Nessies Entscheidung 18.11.2026): In v1.31.0 umschloss
die Groupbox nur die Gegenüberstellung; Teiler und Gruppen standen frei
darunter. Seit v1.31.1 liegen Teiler und Bildlaufbereich mit in derselben
Groupbox (Variante A). Eine zweite Groupbox nur für die Gruppen (Variante B)
hat Nessie verworfen, weil sie Platz und eine zweite Überschrift kostet.

Spaltenverteilung (v1.31.1, Nessies Entscheidung 18.11.2026): In v1.31.0
waren die Tabellen der Gruppen fest so breit wie ihr Inhalt und standen
links, während die Abgleich-Tabelle die volle Breite füllt. Seit v1.31.1
füllen auch sie die Breite (Variante 2): Textspalten (linksbündig, z. B.
Datum, Depot, Zuordnung) bleiben so breit wie ihr Inhalt, die
Zahlenspalten (rechtsbündig) teilen sich den Rest zu gleichen Teilen.
Ausnahme ist die Tabelle "Bestand (heutige Skala)" mit nur einer
Zahlenspalte: dort nimmt wie beim Abgleich die Textspalte den Rest auf.
Mindestbreite ist der Text plus je Zahlenspalte die Breite der breitesten
Zahlenspalte, damit beim gleichmäßigen Verteilen nichts abgeschnitten wird;
ist der Bereich schmaler, scrollt er als Ganzes waagerecht. Die Variante mit
gleich breiten Spalten für alles (Variante 1) hat Nessie verworfen.

### Umsetzung

Eigenes MVP-Tripel unter `app/forms/CalculationOverviewForm/`:
`CalculationOverviewTypes.h` (fertig formatierte Anzeigedaten und die
Bewertung `CalculationOverviewTone`), `IViewCalculationOverview`,
`IModelCalculationOverview`, `ModelCalculationOverview` (header-only, ruft
`CalculationReport::collect()` mit der aktuellen Uhrzeit),
`PresenterCalculationOverview` (Aufbau als `public static` testbar) und
`ViewCalculationOverview` (einbettbares `QWidget` wie `ViewPortfolioChart`).
Die View setzt nur die Bewertung in Farbe (Logfarben 2, 3, 5 wie die
Status-Meldungen) und Symbol um.

MainWindow: Platzhalter-Container und verzögerte Erzeugung wie bei den
Charts (`ensureCalculationOverviewUpToDate()`), mit Warte-Mauszeiger, weil
`collect()` das ganze Portfolio samt Chart-Historie je Aktie liest.
`invalidateCalculationOverview()` markiert den Tab als veraltet — bei jedem
`populatePortfolioTables()` und anders als die Charts auch nach jeder
Kursaktualisierung in `refreshPortfolioFooters()`, weil der Tab die
Tabellenwerte zeigt. Liegt der Tab vorn, rechnet er sofort neu, während
eines laufenden Abrufs aber erst in `finaliseRefresh()`, damit "Alle
aktualisieren" nicht nach jeder Aktie das ganze Portfolio neu liest.
`activePortfolioTable()` liefert auf dem Tab `nullptr` wie auf den Charts.

Tests: `tst_calculationbreakdown` (Zeilenmodell, Footer, Abgleich, gleiche
Auffälligkeiten wie Teil 3 des Berichts), `tst_calculationoverviewform`
(Presenter über Fake-View/Fake-Model) und in `tst_mainwindow` Position,
verzögerte Erzeugung und Inhalt des Tabs. `tst_calculationreport` ist
unverändert und sichert den Berichtstext. Seit v1.31.0 prüft `tst_calculationoverviewform`
auch die Gruppen: Reihenfolge, Spalten, Kurzinfos und den Ausgangszustand.

---

## ShareSplitsForm-Details (Phase 3a der Aktiensplit-Behandlung, 08.08.2026)

Erfassungsmaske für Splits, erreichbar über den fünften Stift-Button in
`ViewShareEdit`. Vollständige MVP-Triade unter `app/forms/ShareSplitsForm/`
(`IViewShareSplitEdit`, `IModelShareSplitEdit`, `ModelShareSplitEdit`,
`PresenterShareSplitEdit`, `ViewShareSplitEdit`), also kein leichtgewichtiger
Einzeldialog — die Maske hat CRUD, Validierung und eine Übersicht und gehört
damit zur selben Kategorie wie DividendForm und BrokeragesForm.

**Warum der Button in "Allgemein" sitzt.** Die vier bestehenden Stift-Buttons
stehen in der GroupBox "Einnahmen / Ausgabe", wo jede Zeile geldwertig ist und
auf "€" endet. Ein Split hat keinen Betrag — er ändert nur die Stückelung.
Die Zeile "Splits:" sitzt deshalb in "Allgemein", direkt unter "Anteile:", auf
die sie sich fachlich bezieht (Nessies Entscheidung 08.08.2026).

**Warum der Hinweis neben dem Button steht.** Erwogen war eine Fusszeile in
`ShareDetailsForm` mit dem Hinweis, dass die dortigen Zahlen split-bereinigt
sind. Verworfen (Nessies Entscheidung 08.08.2026): eine Fusszeile steht zu
weit vom eigentlichen Geschehen entfernt. Die Information sitzt stattdessen im
read-only Feld unmittelbar neben dem Stift-Button — dort, wo auch gehandelt
wird. `ShareDetailsForm` bleibt unverändert.

Angezeigt wird je nach Lage `keine`, `20:1 am 18.07.2022` oder
`2 Splits, zuletzt 20:1 am 18.07.2022`; der Tooltip listet immer alle Splits.
`ViewShareEdit::setSplitInfo()` bekommt die Rohliste und formatiert selbst,
genau wie `loadShare()` — der Presenter reicht nur durch. Vorausgesetzt wird
dabei die Sortierung von `ShareSplitRepository::findByShare()` (aufsteigend
nach Datum), damit der letzte Eintrag der jüngste Split ist.

**Aufbau der Maske.** Bewusst OHNE `OverviewTabWidget`: eine Aktie hat
typischerweise null bis drei Splits, Jahres-Tabs wären reiner Ballast. Die
Übersicht ist deshalb eine flache `QTableWidget` (Datum, Verhältnis,
Umrechnung, Kurse bereinigt, Kommentar, Dokument).

@note Die erste Fassung dieser Maske hatte auch kein `DocumentPreviewPanel`,
mit der Begründung, zu einem Split gebe es ohnehin keinen Beleg. Das war
schlicht falsch — Banken verschicken sehr wohl Mitteilungen über anstehende
Kapitalmassnahmen (Nessies Einwand 08.08.2026). Dokumentfeld und Vorschau
kamen deshalb noch am selben Tag nach, siehe den folgenden Absatz.
Die Split-GUID hängt an jeder Zelle als `Qt::UserRole`, damit die Auswahl
unabhängig von der angeklickten Spalte auflösbar ist.

**Dokument und Vorschau (08.08.2026; Feld auf Kauf/Verkauf-Optik angeglichen
13.08.2026).** Ein Split trägt einen Beleg wie Kauf, Verkauf, Dividende und
Kosten auch: eigene `QGroupBox("  Dokument")` (`createDocumentGroup()`) links
zwischen Splitdaten und Buttonleiste, `DocumentPreviewPanel` rechts,
Dialogbreite entsprechend auf 1100 × 680 wie bei `ViewBrokerageEdit`. Der
Dateidialog lässt nur PDF zu und prüft den gewählten Pfad über
`DocumentRootMigrator::isPathWithinRoot()` — beides identisch zu den anderen
fünf Dialogen. Ein Zeilenklick in der Übersicht lädt den Beleg mit in die
Vorschau. Die Dokument-Spalte der Tabelle ist 36 px breit und ohne
Überschrift, nach der Vereinheitlichung vom 17.07.2026.

Ursprünglich (08.08.2026) war das Pfadfeld eine Zeile innerhalb der
Splitdaten-Groupbox, editierbar, mit `…`-Button und Doppelbelegungs-Prüfung
sowohl beim manuellen Eintippen (`editingFinished`) als auch bei der
Dateiauswahl. Am 13.08.2026 (Nessies Vorgabe, nach Rückmeldung zum
`…`-Button) auf dieselbe Optik wie bei den anderen fünf Dialogen umgestellt:
eigene Groupbox, Ordner-Icon (`IconProvider::MenuFolderOpen16`, 36 px breit)
statt Text-Button, Feld read-only. Der Pfad kommt seither ausschließlich über
den Dateidialog; die `editingFinished`-Verbindung für manuelles Eintippen
entfiel entsprechend. Die Doppelbelegungs-Prüfung selbst blieb unverändert —
sie läuft nur noch über `onDocumentSelected()`, nicht mehr zusätzlich über
Tastatureingabe. Regressionstest `test_view_documentPath_isReadOnly` in
`tst_sharesplitsform.cpp` sichert die Read-only-Eigenschaft ab.

Die Doppelbelegungs-Prüfung (`ModelShareSplitEdit::documentExists()`) läuft
bewusst nur gegen `share_splits`, nicht tabellenübergreifend (Nessies
Entscheidung 08.08.2026) — dieselbe Reichweite wie in BrokeragesForm. Sie
meldet einen Hinweis, blockiert das Speichern aber nicht: dass zwei Splits auf
derselben Bankmitteilung stehen, kann legitim sein.

Die Abfrage sitzt im Model und nicht im Repository, genau wie bei
`ModelBuyEdit`, `ModelSaleEdit`, `ModelDividendEdit` und
`ModelBrokerageEdit`. Die erste Fassung hatte sie im Repository untergebracht,
mit dem Argument, die SQL liege dann bei der übrigen `share_splits`-SQL. Auf
Nessies Entscheidung vom 08.08.2026 wurde sie ins Model verschoben — die
Prüfung ist eine Formular-Angelegenheit, kein allgemeiner Persistenzdienst.
`ShareSplitRepository` führt entsprechend nur `updateDocument()`, das
`DocumentRootMigrator` braucht.

@note Diese Umstellung hat einen Nebeneffekt, der über Ordnungsliebe
hinausgeht: das Abweichen vom bestehenden Muster hatte den NULL-Fehler unten
überhaupt erst ermöglicht. Wer die vorhandene Implementierung als Vorlage
nimmt, übernimmt ihre Lösungen für Fallstricke mit — auch die, deren Grund er
gerade nicht sieht. Eine Abweichung sollte deshalb einen Gewinn haben, der die
verlorene Vorlage aufwiegt; "die SQL liegt dann beisammen" war das nicht.

@note Die Prüfung verwendet ZWEI getrennte Abfragen — eine mit und eine ohne
`guid != :excl` —, genau wie die vier bestehenden Models. Die naheliegende
Zusammenfassung zu einer einzigen Abfrage ist eine Falle, in die ich am
08.08.2026 prompt getappt bin: beim Anlegen ist `excludeGuid` ein
default-konstruiertes `QString()`, also NULL und nicht bloss leer. Qt bindet
das als SQL-`NULL`, und `guid != NULL` ergibt in SQL nicht `true`, sondern
`NULL`. Eine `WHERE`-Bedingung, die zu `NULL` auswertet, filtert die Zeile
heraus — `COUNT(*)` war damit immer 0 und die Prüfung still wirkungslos.

Bemerkenswert am Fehlerbild: der Test, der die Ausnahme der eigenen GUID
prüft, lief grün durch. Ein Test, der belegt, dass etwas NICHT gefunden wird,
kann einen Fehler nicht entdecken, bei dem nie etwas gefunden wird. Aufgedeckt
haben es erst die beiden Positivtests. Wo eine Prüfung sowohl "gefunden" als
auch "nicht gefunden" liefern muss, braucht es beide Richtungen als Test —
sonst ist der Negativtest wertlos.

Ausgewertet wird der Beleg nicht — es gibt keine Parse-Pipeline für
Split-Mitteilungen. Ob sich eine lohnt, ist als offener Punkt festgehalten
(siehe "Parsing von Split-Mitteilungen der Banken prüfen"). Da der Pfad jetzt
gespeichert wird, liegen die Belege für eine spätere Untersuchung ohnehin
gesammelt vor.

**Validierung im Presenter.**

| Prüfung | Verhalten |
| --- | --- |
| Ex-Tag <= 01.01.2000 (Sentinel wie in allen anderen Formen) | abgewiesen |
| Ex-Tag in der Zukunft | ERLAUBT, einmalige Rückfrage |
| Verhältnis-Seite <= 0 | abgewiesen |
| Faktor = 1,0 (also 1:1, 2:2, …) | abgewiesen |
| Zweiter Split derselben Aktie am selben Tag | abgewiesen |

Zukünftige Ex-Tage sind erlaubt (Nessies Entscheidung 08.08.2026), damit ein
angekündigter Split sofort erfasst werden kann. Das ist technisch folgenlos:
`ShareSplitAdjuster::volumeFactor()` rechnet nur Datensätze mit einem Datum
ECHT VOR dem Splittag um, ein Split in der Zukunft trifft also schlicht noch
nichts. Seit dem 25.08.2026 fragt der Presenter dabei einmal nach (Punkt 5
der Split-Plausibilitätsprüfung, siehe dort) — erlaubt bleibt es, aber ein
zufällig stehengebliebenes Datum soll nicht unbemerkt gespeichert werden.

Das Datumsfeld startet seit dem 25.08.2026 auf dem Sentinel statt auf dem
heutigen Tag. Erst dadurch kann die Sentinel-Prüfung oben bei einer Neuanlage
überhaupt auslösen; vorher war sie wirkungslos, weil ein vorbelegtes Feld nie
leer ist. Die Begründung steht ausführlich unter "Punkt 5".

Der Faktor-1,0-Fall wird hart abgewiesen statt still gespeichert (Nessies
Entscheidung 08.08.2026): er wäre fachlich kein Split, würde nichts umrechnen
und trotzdem in jeder Berechnung mitlaufen. Geprüft wird der Quotient, nicht
die wörtliche Eingabe — 2:2 fällt damit genauso durch wie 1:1.

Die Duplikat-Prüfung nimmt `UNIQUE(share_guid, date)` vorweg, damit der
Benutzer eine verständliche Meldung bekommt statt eines SQL-Fehlers. Beim
Bearbeiten zählt das eigene, unveränderte Datum nicht als Duplikat — sonst
liesse sich an einem bestehenden Split das Verhältnis nicht mehr korrigieren.

Keine Letzter-Eintrag-Beschränkung: jeder Split ist jederzeit editier- und
löschbar, analog DividendForm und BrokeragesForm.

**Löschen eines Splits.** Weil die Datenbank durchgehend die Beleg-Wahrheit
speichert, ist ein Split-Datensatz nichts als eine Rechenvorschrift. Beim
Löschen wird ausschliesslich die Zeile in `share_splits` entfernt —
`buys`, `sales` und `daily_values` bleiben unangetastet. Die Wirkung ist
trotzdem sofort und überall sichtbar: alle Transaktionen vor dem Splittag
werden wieder in ihrer Beleg-Stückzahl gerechnet, die Tageswerte vor dem
Splittag nicht mehr heruntergerechnet, und Grid, Footer, Detailansicht sowie
beide Charts ziehen unmittelbar nach. Geldbeträge (Einzahlung, Kaufwert,
Verkaufserlös, Gebühren, Steuern, Dividenden) bleiben unberührt — sie werden
von der Grundinvariante gar nicht erfasst.

Der Vorgang ist vollständig umkehrbar: derselbe Split mit denselben Werten neu
erfasst stellt bitgenau denselben Zustand wieder her. Verloren geht kein
Datensatz, sondern nur Wissen — Datum, Verhältnis und `prices_adjusted`
müssen erneut bekannt sein. Genau deshalb gibt es eine Rückfrage (Nessies
Entscheidung 08.08.2026), und zwar eine konkrete statt einer generischen: sie
nennt den betroffenen Split und beziffert die Bestandsänderung
("von 2.000,0000 auf 100,0000 Stück"). Die beiden Zahlen rechnet der Presenter
über `ShareSplitAdjuster::adjustedVolume()` einmal mit und einmal ohne den zu
löschenden Split aus; `IModelShareSplitEdit::openLots()` liefert dafür die
offenen Kauf-Posten in Beleg-Skala.

@note `confirm()` sitzt bewusst im View-Interface, statt dass der Presenter
`OwnMessageBox::question()` direkt aufruft. Sonst wäre der Löschpfad nicht
testbar — ein modaler Dialog blockiert die Ereignisschleife, und
`QDialog::exec()` in Tests ist ohnehin ausgeschlossen (siehe TESTING.md).
Über das Interface gibt der Stub einfach einen vorgegebenen Wert zurück.

**Aktualisierung nach Änderungen.** `PresenterShareSplitEdit::dataChanged()`
hängt an `ViewShareEdit::refreshSummary()`, genau wie bei den vier bestehenden
Sub-Dialogen. `PresenterShareEdit::populateSummary()` aktualisiert die
Split-Zeile im selben Durchlauf wie die Geldsummen — fachlich gehört sie nicht
zu "Einnahmen / Ausgabe", ein eigener Refresh-Pfad wäre aber nur zusätzliche
Verdrahtung ohne Gewinn.

---

## Split-Hinweis in den Editier-Dialogen (Phase 3b, 09.08.2026)

Setzt die Grundentscheidung vom 07.08.2026 um: Editier-Dialoge zeigen
durchgehend den BELEG, Grid, Charts und Detailansicht zeigen bereinigt. Damit
die Beleg-Stückzahl neben dem heutigen Bestand nicht wie ein Fehler wirkt,
steht unter den Feldern in `ViewBuyEdit` und `ViewSaleEdit` ein Hinweis:

@code{.unparsed}
Split 20:1 am 18.07.2022 — entspricht heute 100,0000 stk. à 50,1500 €
@endcode

**Warum als Fusszeile der Gruppe.** Erwogen war eine Zeile direkt unter
"Preis", also am fachlichen Bezugspunkt. Verworfen (Nessies Entscheidung
08.08.2026), weil der Hinweis live mitläuft: beim Ändern des Datums erscheint
und verschwindet er, und mitten im Formular würden dabei jedes Mal alle
darunter liegenden Zeilen — Provision, Courtage, Rabatt, Endbetrag — nach
unten und wieder nach oben springen. An der Gruppenkante bewegt sich oberhalb
nichts.

**Warum die Zeile auch ohne Split steht.** Aus demselben Grund. Ohne Split
zeigt sie gedämpft "Kein Split nach diesem Datum — Stückzahl entspricht dem
heutigen Stand" (Nessies Entscheidung 08.08.2026). Eine Zeile, die kommt und
geht, verschiebt das Layout genauso wie eine eingefügte.

**Warum Preis und Stückzahl gemeinsam umgerechnet werden.** Aus 5 Stück à
1.003,00 € werden bei einem 20:1-Split 100 Stück à 50,15 € — das Produkt
bleibt 5.015,00 €. Stünde nur die veränderte Stückzahl da, sähe es aus, als
hätte sich der Wert vervielfacht. Beide Zahlen zusammen zeigen, dass ein Split
weder Gewinn noch Verlust schafft.

**Bei mehreren Splits** nennt der Text Anzahl und jüngsten Splittag
(`2 Splits, zuletzt 20:1 am 18.07.2022 — …`) und rechnet mit dem kumulierten
Faktor. Die vollständige Liste steht im Tooltip des Labels. Alle Splits in die
Zeile zu schreiben wäre ab dreien unlesbar.

### ShareSplitHint

Die Formatierung liegt in `app/utils/ShareSplitHint.h/.cpp`, weil `ViewBuyEdit`
und `ViewSaleEdit` denselben Text brauchen. Zustandslos und datenbankfrei wie
`ShareSplitAdjuster` und `SaleFifoAllocator` daneben — alle Eingangsdaten
kommen als Parameter herein, die Klasse ist damit ohne Widgets und ohne SQLite
prüfbar.

@note Die Auslagerung geschah vorbeugend, nicht als Aufräumarbeit: eine zweite
Kopie derselben Formatierung wäre der direkte Weg zurück zu dem Problem, das
Phase 2c mit der dreifach duplizierten FIFO-Schleife aufgeräumt hat. Zwei
Kopien driften genauso auseinander wie drei, nur langsamer.

Die eigentliche Umrechnung macht `ShareSplitHint` nicht selbst, sondern ruft
`ShareSplitAdjuster::adjustedVolume()` und `adjustedTransactionPrice()` auf.
Die Regel, welche Splits zählen und wie Stückzahl und Preis gegenläufig
skalieren, existiert damit weiterhin nur an einer Stelle.

### Verdrahtung in den Presentern

Beide Presenter laden die Splits einmalig im Konstruktor und rufen
`refreshSplitHint()` aus zwei Richtungen auf:

| Auslöser | Weg |
| --- | --- |
| Stückzahl oder Preis geändert | `onValuesChanged()` → `refreshDerivedValues()` |
| Datum geändert | `onDateEdited()` |

Beide sind nötig. `refreshDerivedValues()` wird beim Ändern des Datums nicht
aufgerufen, `onDateEdited()` nicht beim Ändern von Stückzahl oder Preis — der
Hinweis hängt aber an allen dreien.

@note Nebenbefund vom 09.08.2026: `PresenterSaleEdit::refreshDerivedValues()`
holte die Splits bislang bei JEDEM Aufruf frisch aus der Datenbank, also bei
jedem Tastendruck in einem der Eingabefelder. Da sie sich während einer
Dialog-Sitzung nicht ändern können — die Split-Maske ist von hier aus nicht
erreichbar —, nutzt die Methode jetzt denselben Zwischenspeicher, der ohnehin
für den Hinweis angelegt wird.

### Dividenden bewusst ausgenommen

`ViewDividendEdit` bekommt keinen Split-Hinweis (Nessies Entscheidung
09.08.2026). Der Grund ist nicht Sparsamkeit, sondern dass die beiden
Argumente dort nicht greifen:

Die Ausschüttung ist `rate × volume` und über einen Split invariant — es gibt
nichts umzurechnen. Und der Übersicht-Tab der Dividenden summiert im Gegensatz
zu Käufen und Verkäufen keine Stückzahlen (Spalten: Jahr, Dividende).

Bleibt das Risiko, dass ein Nutzer die Beleg-Stückzahl für veraltet hält und
"korrigiert" — womit die Ausschüttung nicht mehr zum Beleg passt. Dagegen
hilft aber keine Anzeige, sondern eine Prüfung, die tatsächlich rechnet; siehe
"Erledigt / Archiv", "Plausibilitätsprüfung der Dividenden-Stückzahl".

@note Teilweise überholt durch Phase 3c (11.08.2026). Die Aussage zum
Fusszeilen-Hinweis gilt weiterhin — `ViewDividendEdit` hat keinen. Die
Begründung "summiert keine Stückzahlen" traf aber nur auf den Übersicht-Tab
zu: die Fusszeile der JAHRES-Tabs summierte sehr wohl `volume()`, über
verschiedene Auszahlungstage hinweg. Diese Summe war schon vor jedem Split
bedeutungslos und zeigt seit Phase 3c "-". Die Belegzeilen tragen den
Split-Marker wie überall sonst — siehe "Split-Marker und Summen in den
Übersichtstabellen".

@note Weiter präzisiert durch Phase 4 der Ex-Tag-Behandlung (21.08.2026):
Der Marker der Dividenden-Belegzeilen richtet sich seither nach dem EX-TAG
(`DividendObject::volumeReferenceDate()`), nicht mehr nach dem Zahltag. Ein
Split zwischen beiden wurde vorher übersehen. Siehe "Plausibilitätsprüfung
der Dividenden-Stückzahl", Abschnitt "Phase 4 — Umsetzungsdetails".

---

## Split-Marker und Summen in den Übersichtstabellen (Phase 3c, 11.08.2026)

Phase 3b setzte einen Hinweis unter die Eingabefelder der Editier-Dialoge.
Phase 3c bringt dieselbe Aussage in die Tabellen: eine Stückzahl, die nicht
mehr dem heutigen Stand entspricht, wird als solche gekennzeichnet, und
Summen über mehrere Belege stehen auf einer einheitlichen Skala.

### Die Regel

Zwei Arten von Zellen, zwei Verhaltensweisen:

| Zellart | Skala | Marker |
| ------- | ----- | ------ |
| Belegzeile eines Jahres-Tabs | BELEG | ja, wenn nach dem Belegdatum ein Split liegt |
| Aggregat (Fusszeile, Jahreszeile der Übersicht) | HEUTE | ja, wenn vor dem ältesten summierten Beleg ein Split liegt |

Belegzeilen bleiben in Beleg-Skala, weil sie Abschriften des Dokuments sind,
das nach einem Zeilenklick rechts in der Vorschau erscheint — die Zahlen
müssen sich decken. Aggregate stehen auf heutiger Skala, weil eine Summe über
Belege verschiedener Stückelung sonst gar nichts bedeutet.

Aggregate rechnen dabei **je Beleg** über `ShareSplitAdjuster::adjustedVolume()`
um und summieren erst danach. Die Summe selbst zu skalieren wäre falsch,
sobald mehrere Belege betroffen sind.

@note Die Regel gilt für STÜCKZAHLEN, nicht für Geldbeträge. Auszahlung,
Gewinn/Verlust, Gebühren und Rabatte werden unverändert summiert — ein Split
schafft weder Gewinn noch Kosten. Der Brokerage-Bugfix vom selben Tag zeigt,
wohin die Verwechslung führt: aus 30,95 EUR Kauf-Nebenkosten wären bei einem
20:1-Split 619,00 EUR geworden (siehe "Anteilige Kauf-Nebenkosten der
FIFO-Zuteilung").

### Betroffene Views

| View | Belegzeilen | Aggregate |
| ---- | ----------- | --------- |
| `ViewBuyEdit` | Marker | heutige Skala + Marker |
| `ViewSaleEdit` | Marker | heutige Skala + Marker |
| `ViewDividendEdit` | Marker | Anteile-Summe → "-" |
| `ViewShareDetails`, Gewinne/Verluste | Marker | heutige Skala + Marker |
| `ViewShareDetails`, Dividenden | Marker | Anteile-Summe → "-" |
| `ViewShareDetails`, Kosten | — | keine Anteile-Spalte |
| `ViewBrokerageEdit` | — | keine Anteile-Spalte |

Im Marktwert-Modus von `ViewShareDetails` gilt für Gewinne/Verluste dasselbe
wie im Depotwert-Modus: die Stückzahlen sind in beiden Modi identisch, nur die
Geldbeträge unterscheiden sich (brokeragefrei).

### Sonderfall Dividenden

Bei Dividenden wird die Anteile-Summe der Jahres-Fusszeile NICHT umgerechnet,
sondern durch "-" ersetzt (Nessies Entscheidung 11.08.2026).

"Anteile am Auszahlungstag" bezieht sich auf je einen Stichtag. Zwei
Ausschüttungen auf 100 und 150 Stück ergeben addiert 250 — einen Bestand, den
es zu keinem Zeitpunkt gab. Anders als bei Käufen und Verkäufen hilft hier
auch die Umrechnung auf heutige Skala nicht: sie würde aus einer
bedeutungslosen Zahl nur eine andere machen. Der Dividendensatz in der Spalte
daneben steht aus demselben Grund seit jeher auf "-".

Die Summe war damit auch ohne jeden Split falsch; der Split machte sie nur
sichtbar. Damit erledigt sich der zuvor unter "Offene Punkte" geführte
Dividenden-Footer-Punkt.

### Marker und Tooltips

Das Markerzeichen ist ein angehängtes `*` (`ShareSplitHint::marker()`),
gesetzt über `ShareSplitHint::withMarker()`. Bewusst ein Textzeichen statt
eines Icons: die Anteile-Spalte ist eine Textspalte, und ein `setCellWidget()`
wie in der Dokument-Spalte würde den Zellentext verdrängen und die
Zentrierung zerstören (Nessies Entscheidung 10.08.2026).

Der Marker bleibt in normaler Textfarbe (Nessies Entscheidung 11.08.2026).
Ein `QTableWidgetItem` trägt einen einzigen String; `setForeground()` würde
immer die ganze Zelle einfärben, und nur das Sternchen zu färben bräuchte
einen eigenen Delegate. Die orange Hervorhebung bleibt deshalb den
Fusszeilen-Hinweisen der Editier-Dialoge vorbehalten.

Zwei Tooltip-Texte, beide in `ShareSplitHint`:

- `overviewRowTooltip()` an Belegzeilen — nennt die heutige Entsprechung,
  erste Zeile wortgleich zur Fusszeile der Editier-Dialoge.
- `overviewAggregateTooltip()` an Aggregatzellen — erklärt, dass über Belege
  unterschiedlicher Stückelung summiert und dafür umgerechnet wurde.

### Splits als Parameter, nicht als Setter

`populateOverview()` in `IViewBuyEdit`, `IViewSaleEdit`, `IViewDividendEdit`
sowie `populateGewinneVerluste()`/`populateDividenden()` in
`IViewShareDetails` nehmen die Splits als zusätzlichen Parameter entgegen.

Ein eigener `setSplits()`-Aufruf wäre die naheliegende Alternative gewesen —
`IViewSaleEdit` hatte einen aus Phase 2c. Er erzeugt aber eine unsichtbare
Reihenfolge-Abhängigkeit zwischen zwei View-Aufrufen, die erst auffällt, wenn
sie einmal falsch herum steht. Als Parameter ist die Abhängigkeit im
Signatur-Typ sichtbar und vom Compiler geprüft.

`IModelDividendEdit` und `IModelShareDetails` bekamen dafür `loadSplits()`,
wortgleich zu `IModelBuyEdit`/`IModelSaleEdit` — reine Weiterleitung an
`ShareSplitRepository::findByShare()`.

### Farbe des Split-Hinweises

Der aktive Hinweis in `ViewBuyEdit`/`ViewSaleEdit` ist seit 11.08.2026 orange
(`#C77400`, fett) statt blau. Der gedämpfte Zustand ("Kein Split nach diesem
Datum") bleibt zurückhaltend, wechselt aber von `palette(mid)` auf
`palette(placeholderText)` — im dunklen Theme war er zuvor kaum lesbar.

Nessies ursprüngliche Vorgabe war "durchgängig orange". Dagegen sprach, dass
der gedämpfte Zustand bei jeder Aktie ohne Split dauerhaft im Formular steht:
in Warnfarbe würde er abstumpfen und den echten Hinweis mit entwerten
(Entscheidung 11.08.2026).

Das Label sitzt seither ab Gitterspalte 1 statt 0 — es gehört inhaltlich zu
den Eingabewerten, nicht zu den Feldnamen. Der untere Rand der Kaufdaten-/
Verkaufsdaten-Gruppe ist auf 4 px reduziert (statt 10): die letzte Zeile ist
ein reines Textlabel ohne Feldrahmen und braucht weniger Luft.

---

## Anteilige Kauf-Nebenkosten der FIFO-Zuteilung (Bugfix, 11.08.2026)

Ein Verkauf verbraucht ueber `SaleFifoAllocator` einen oder mehrere Kaeufe.
Jede dabei entstehende `SaleBuyDetail`-Zeile traegt neben Menge und Kaufkurs
auch den anteiligen Betrag der Kauf-Brokerage und des Kauf-Rabatts —
`brokeragePart` und `reductionPart`. Diese Betraege gehen in
`SaleObject::buyValueBrokerageReduction()` und damit in die Gewinnermittlung
ein.

Beim Umbau auf `SaleFifoAllocator` (Phase 2c) fielen beide Werte aus der
Erzeugung heraus. `PresenterSaleEdit::onSave()` belegte nur vier der sechs
Konstruktor-Parameter von `SaleBuyDetail`; `reductionPart` und
`brokeragePart` haben Defaultwerte 0.0, weshalb der Verlust ohne
Compilerfehler blieb. Fuer jeden seither erfassten oder bearbeiteten Verkauf
stand in der Datenbank `brokerage_part = 0`.

### Wie der Fehler auffiel

Nicht durch einen Test, sondern durch einen Vergleich zweier Datenbanken. In
der gewachsenen Produktivdatenbank tragen 48 historisch erfasste Verkaeufe
ihre Kosten korrekt; nur ein frisch erfasster Verkauf wies 0,00 EUR aus,
obwohl der zugehoerige Kauf 30,95 EUR Gebuehren traegt.

Die Abfrage, die das trennt, vergleicht zwei Spalten nebeneinander — der
alleinige Blick auf "Kosten gleich 0" fuehrt in die Irre, weil gebuehrenfreie
Kaeufe voellig zu Recht 0 ergeben:

```sql
SELECT s.order_number,
       SUM(sbd.brokerage_part) AS zugeteilte_kosten,
       SUM(COALESCE(br.provision,0)
         + COALESCE(br.broker_fee,0)
         + COALESCE(br.trader_fee,0)) AS kosten_am_kauf
FROM sale_buy_details sbd
JOIN sales s ON s.guid = sbd.sale_guid
JOIN buys  b ON b.guid = sbd.buy_guid
LEFT JOIN brokerage br ON br.buy_guid = b.guid
GROUP BY s.guid;
```

### Verteilungsregel

Verteilt wird nach dem Bruchteil des verbrauchten Kaufs — dasselbe
Pro-Lot-FIFO-Modell, das `ShareCalculator` fuer gehaltene Anteile verwendet:

```
brokeragePart = brokerage.brokerage() * (detailVolume / buy.volume())
reductionPart = brokerage.reduction() * (detailVolume / buy.volume())
```

Belegt wird die Regel durch die Altdaten selbst: zwei Verkaeufe vom
25.09.2017 teilen sich einen Kauf mit 10,31 EUR Gebuehren und tragen
6,87333 EUR beziehungsweise 3,43667 EUR — zwei Drittel und ein Drittel,
Summe exakt 10,31 EUR.

@note Es wird bewusst nicht gerundet. Nur so trifft die Summe der Teile den
Gesamtbetrag des Kaufs exakt, wenn mehrere Verkaeufe denselben Kauf
verbrauchen. Die Rundung auf zwei Stellen geschieht erst bei der Anzeige.

@note Der Bruch darf NICHT ueber `ShareSplitAdjuster` laufen. `detailVolume`
und `buy.volume()` liegen in der Beleg-Skala DESSELBEN Kaufs, der Bruch ist
damit skaleninvariant — ein Split zwischen Kauf und Verkauf veraendert ihn
nicht. Eine Umrechnung wuerde einen Geldbetrag mit dem Split-Faktor
multiplizieren; im Feldfall Alphabet waeren aus 30,95 EUR die Summe
619,00 EUR geworden. Ein Split schafft weder Gewinn noch Kosten.

### Warum die Berechnung im Presenter liegt

`SaleFifoAllocator` ist zustandslos und datenbankfrei und soll das bleiben.
Die Brokerage liegt in einer eigenen Tabelle mit FK auf den Kauf und ist nur
ueber `IModelSaleEdit::loadBrokerageForBuy()` erreichbar. Die anteilige
Berechnung sitzt deshalb in `PresenterSaleEdit::proportionalBuyCosts()`,
aufgerufen aus `onSave()`, `refreshDerivedValues()` und
`buildBuyDetailSummary()`.

Daraus folgt auch die Verlagerung des Details-Dialogs: `ViewSaleEdit` hat als
View keinen Modellzugriff und setzte die Kosten im Live-FIFO-Zweig deshalb
hart auf 0.0. Der gesamte Rechenteil ist nach
`PresenterSaleEdit::buildBuyDetailSummary()` gewandert und wird ueber
`IViewSaleEdit::showBuyDetails()` als `SaleBuyDetailSummary` uebergeben. Der
neue Header `app/forms/SalesForm/SaleBuyDetailRow.h` enthaelt beide
Transportstrukturen. Die View rendert nur noch.

### Mitbehobene Nebenwirkungen

Die Live-Vorschau von Gewinn/Verlust in `refreshDerivedValues()` rechnete
ohne die Kaufkosten und sprang deshalb beim Speichern auf einen anderen Wert.
Sie folgt jetzt derselben Formel wie
`SaleObject::profitLossBrokerageReduction()`:

```
(saleValue - Verkaufsgebuehren + Rabatt)
- (Kaufwert + Kaufbrokerage - Kaufrabatt)
- Steuern
```

Das Anzeigefeld "Gekaufter Kaufwert" bleibt bewusst OHNE Brokerage — es
entspricht `SaleObject::buyValue()`.

Die Summenzeile des Details-Dialogs zog den anteiligen Kaufrabatt nicht ab,
obwohl die Spalte Gesamt ihn je Zeile bereits beruecksichtigt. Solange
`reduction_part` ueberall 0 war, fiel die Abweichung nicht auf. Die Summe
entspricht jetzt `SaleObject::buyValueBrokerageReduction()`.

Verkaufsgebuehren und Steuern im Details-Dialog stammen beim Bearbeiten des
juengsten Verkaufs aus dem Formular statt aus dem gespeicherten `SaleObject`.
Die Felder sind dort editierbar; gespeicherte Werte waeren veraltet und
wichen von dem ab, was `onSave()` anschliessend schreibt.

### Sackgasse waehrend der Analyse

Der Details-Dialog eignet sich nicht zur Diagnose von Datenfehlern. Fuer den
juengsten Verkauf rechnet er die Zuteilung neu, statt die gespeicherte
anzuzeigen (Phase 2c). Ein Kauf, der versehentlich in heutiger Skala erfasst
wurde, und ein Kauf in Beleg-Skala mit zugehoerigem Split ergeben dort exakt
dieselben Zahlen — die Anzeige kann beide Faelle nicht unterscheiden. Nur die
Rohtabelle `sale_buy_details` gibt darueber Auskunft.

Ebenfalls irrefuehrend: die Kopfzeile lautet auch im Neuberechnungs-Fall
"Tatsaechliche FIFO-Zuteilung des gespeicherten Verkaufs". Als offener Punkt
vermerkt, siehe unten.

---

## Plausibilitaetspruefung des Split-Verhaeltnisses (Punkt 1, 22.08.2026)

Ein falsch erfasstes Split-Verhaeltnis ist der gefaehrlichste Fehler dieser
Anwendung: er ist unsichtbar, er wirkt rueckwirkend auf jede Bestands-,
Chart- und FIFO-Rechnung der betroffenen Aktie, und er hat eine bekannte,
systematische Ursache. Bankmitteilungen nennen das Zuteilungsverhaeltnis als
"1:19" — je einem gehaltenen Stueck 19 ZUSAETZLICHE. Die Anwendung erwartet
das Umrechnungsverhaeltnis, hier 20:1. Der Fehler ist damit immer genau eins
zu klein (siehe "Split-Verhaeltnis: Notation der Bankmitteilungen" unter
"Erledigt / Archiv", sowie die dortige Arbeitsliste fuer die uebrigen
Pruefzeitpunkte).

### Warum die Pruefung am Verkauf haengt und nicht am Split

Naheliegend waere, beim Speichern des Splits zu pruefen. Im normalen Ablauf
geht das nicht: gekauft wird zuerst, dann kommt der Split, der Verkauf folgt
spaeter. Zum Zeitpunkt der Split-Erfassung existiert noch keine Zahl, gegen
die sich das Verhaeltnis halten liesse.

Die Gegenprobe trifft erst beim Verkauf ein — und dort passiert seit dem
20.08.2026 bereits etwas: die skalenbewusste Mengenpruefung
(`SaleFifoAllocator::isSaleVolumeCovered()`, siehe "Erledigt / Archiv")
blockiert den Verkauf ueber 200 Stueck, weil rechnerisch nur 190 verfuegbar
sind. Was fehlte, war nicht die Pruefung, sondern die DEUTUNG: die Meldung
zeigte auf den Verkauf, und der naheliegende Ausweg waere gewesen, die 200
auf 190 zu "korrigieren". Damit waere der Beleg verfaelscht und der
eigentliche Fehler zementiert worden.

### SplitRatioChecker (app/utils)

Zustandslos und datenbankfrei wie `ShareSplitAdjuster`, `SaleFifoAllocator`,
`SplitPriceJumpDetector` und `DividendVolumeChecker` daneben. Die Klasse
stellt die Unterdeckung NICHT selbst fest — das bleibt bei
`isSaleVolumeCovered()`. Sie beantwortet nur die Anschlussfrage: liegt ein
Split dazwischen, und welches Verhaeltnis wuerde die Rechnung aufgehen
lassen.

`diagnose(requiredVolumeToday, referenceDate, availableBuys, splits)` liefert
ein `SplitRatioSuspicion` mit drei Aussagen: ob ueberhaupt ein Split als
Ursache in Frage kommt, welche Splits das sind, und ob ein konkretes
Ersatz-Verhaeltnis genannt werden darf.

Welche Splits ueberhaupt zaehlen, ergibt sich aus
`ShareSplitAdjuster::volumeFactor()`: gezaehlt werden nur Splits ECHT NACH
dem aeltesten offenen Kauf und bis einschliesslich zum Stichtag. Ein Split
davor wirkt auf keinen der verfuegbaren Kaeufe; ein Split danach skaliert
Kaeufe und angeforderte Menge gleichermassen auf heutige Skala und kuerzt
sich im Vergleich heraus. Beides kann die Unterdeckung nicht erklaeren.

Die Rueckrechnung: die verfuegbare Menge auf heutiger Skala ist
`A_vor * f + A_nach`, mit `A_vor` als Beitrag der Kaeufe vor dem Split, `f`
als eingetragenem Faktor und `A_nach` als Beitrag der Kaeufe ab dem
Splittag. Gesucht ist das `f'`, fuer das die Summe genau der angeforderten
Menge entspricht: `f' = f * (requiredVolumeToday - A_nach) / A_vor`. Im
Feldfall `19 * 200 / 190 = 20`, exakt.

### Warum die Vorschlagsregel bewusst eng ist

Das ist der heikelste Teil und der Grund, warum die Regel so aussieht, wie
sie aussieht. Dieselbe Formel liefert naemlich auch dann ein formal sauberes
Ergebnis, wenn gar kein Split-Fehler vorliegt: tippt jemand 2.000 statt 200
Stueck, kommt `f' = 190` heraus — ein astreines Verhaeltnis 190:1, das den
Benutzer auf eine voellig falsche Faehrte fuehrte. Ein Vorschlag entsteht
deshalb nur, wenn alle vier Bedingungen zutreffen (Nessies Vorgabe,
22.08.2026):

1. Genau ein Split liegt zwischen Kaeufen und Stichtag. Bei mehreren ist
   nicht zuzuordnen, welcher gemeint waere.
2. Dessen alte Seite ist 1 — nur so entsteht die Delta-vs-Gesamt-
   Verwechslung der Bankmitteilung ueberhaupt.
3. Es ist kein Reverse-Split. Dort gibt es die Verwechslung nicht.
4. `f'` ist exakt die eingetragene neue Seite plus eins.

Trifft eine davon nicht zu, werden die dazwischenliegenden Splits nur
genannt, ohne eine Zahl zu behaupten. Lieber kein Vorschlag als ein
irrefuehrender. Die Regel liegt als eigener, zusammenhaengender Block in
`diagnose()` — sie spaeter weiter zu fassen ist eine Stelle.

### Anbindung

Kein Interface aendert sich. `PresenterSaleEdit` haelt `m_splits` und
`currentAvailableBuys()` bereits; die Diagnose haengt allein im bestehenden
Unterdeckungs-Zweig von `validateInput()`, ueber den neuen privaten Helfer
`splitRatioHint()`. Der Text wird an die bisherige Meldung ANGEHAENGT, nicht
ersetzt — beide Mengen stehen weiterhin konkret darin. Das Live-Icon in
`onVolumeOrPriceEdited()` bleibt unberuehrt: es zeigt ein Symbol, keinen
Text.

Formatiert wird ueber `ShareSplitHint::describeSplit()` und
`formatRatioPart()` statt ueber eine eigene Kopie. Die Schreibweise
"20:1 am 18.07.2022" steht bereits in den Fusszeilen der Editier-Dialoge und
in den Tooltips der Uebersichtstabellen; zwei Kopien derselben Formatierung
driften auseinander.

Meldung im Feldfall, an die Mengenzeile angehaengt:

@code{.unparsed}
Zwischen Kauf und Verkauf liegt der Split 19:1 am 18.07.2022. Mit dem
Verhaeltnis 20:1 ergaeben sich genau 200,0000 Stk., die Verkaufsmenge ginge
dann exakt auf.
Bankmitteilungen nennen das Zuteilungsverhaeltnis haeufig als "1:19" — das
sind die ZUSAETZLICHEN Stuecke je gehaltenem Stueck, nicht das von der
Anwendung erwartete Umrechnungsverhaeltnis. Bitte das Verhaeltnis im Dialog
"Aktiensplits" gegen die Bankmitteilung pruefen.
@endcode

### Punkt 2 — dieselbe Pruefung im Split-Dialog (22.08.2026)

Punkt 1 greift im chronologischen Ablauf (Kauf, Split, Verkauf). Wird der
Split dagegen NACHTRAEGLICH erfasst — so entstand der Feldfall Alphabet —,
liegt die Gegenprobe bereits beim Speichern des Splits vor. Genau dort setzt
Punkt 2 an.

**Warum eine zweite Einstiegsmethode, aber kein zweiter Rechenweg.** Der
Split-Dialog kennt keine einzelne Verkaufsmenge, sondern nur die gesamte
Historie. `checkAgainstHistory()` fuehrt deshalb je Depot einen
Bestandsverlauf und sucht den ersten Verkauf, der nicht mehr gedeckt ist —
und ruft an dieser Fundstelle `diagnose()`. Die Rueckrechnung und die
Vorschlagsregel bleiben also unveraendert die von Punkt 1.

**Warum der Rechenkern auf `SplitVolumeLot` umgestellt wurde.** Punkt 1
reicht Restbestaende herein (`volume() - volumeSold()`), Punkt 2 volle
Kaufmengen — dort fuehrt der Verlauf die Verkaeufe selbst, ueber
`volumeSold()` waeren sie doppelt abgezogen und jede korrekte Historie
meldete Widerspruch. Wuerde `diagnose()` weiterhin `BuyObject` verlangen,
muesste einer der beiden Aufrufer synthetische Objekte bauen. Die
`BuyObject`-Signatur bleibt als duenne Ueberladung erhalten, Punkt 1 und
seine Tests aendern sich nicht.

**Warum der Vergleich "mit und ohne Split" hier nicht taugt.** In
`onRemove()` bewaehrt sich das Muster, den Bestand mit und ohne den Split
gegenueberzustellen. Als Ausloeser fuer diese Pruefung funktioniert es
nicht: im Feldfall ist der Bestand ohne Split minus 190, mit dem falschen
19:1 immer noch minus 10 — der Split macht es besser, nicht schlechter. Dass
die Daten OHNE Split nicht aufgehen, ist ja der Normalfall, wenn ein Split
stattgefunden hat und noch nicht erfasst ist.

**Rueckfrage, keine Blockade** (Nessies Entscheidung 22.08.2026). Damit
entfaellt auch die Notbremse, die eine Blockade gebraucht haette: eine
unvollstaendig erfasste Kaufhistorie — etwa nach einem Depotuebertrag von
einer anderen Bank — erzeugt denselben rechnerischen Widerspruch, ohne dass
am Split etwas falsch waere. Sie duerfte niemanden dauerhaft daran hindern,
ueberhaupt einen Split zu erfassen. Der Text unterscheidet die beiden Faelle:
laesst sich der Widerspruch dem Split zuordnen (Vorschlagsregel greift),
nennt er das richtige Verhaeltnis; sonst weist er auf die moegliche
Datenluecke hin.

**Beim Loeschen ebenfalls** (Nessies Entscheidung 22.08.2026). Ohne den Split
fallen alle Belege vor seinem Ex-Tag auf ihre Beleg-Stueckzahl zurueck, was
die Verkaufshistorie unschluessig machen kann. Der Hinweis haengt an der
bestehenden Loeschabfrage, die die Bestandsaenderung ohnehin beziffert. Der
Verhaeltnis-Vorschlag bleibt dort bewusst ungenutzt: der fragliche Split ist
gar nicht mehr in der Liste, ein Vorschlag zu einem ANDEREN Split waere im
Loeschdialog nur verwirrend.

**Je Depot** (Nessies Entscheidung 22.08.2026). Depotnummern werden getrimmt
verglichen, wie in `DividendVolumeChecker`; Belege ohne Depotnummer bilden
eine eigene Gruppe. Gemeldet wird die frueheste Fundstelle ueber alle Depots,
bei gleichem Datum das alphabetisch erste — damit das Ergebnis reproduzierbar
ist und nicht von der Reihenfolge der Datenbankzeilen abhaengt.

`IModelShareSplitEdit` bekam dafuer `loadBuys()` und `loadSales()`.
`openLots()` reichte nicht: es liefert nur Restbestaende und traegt keine
Depotnummer.

### Punkt 3 — Gegenprobe aus der Kurshistorie (22.08.2026)

Punkt 1 und 2 haben eine gemeinsame blinde Stelle: beide haengen an einer
Unterdeckung, und ein ZU GROSSES Verhaeltnis erzeugt nie eine. Wer 21 statt
20 eintraegt, hat rechnerisch mehr Bestand als noetig, alles geht auf,
niemand fragt nach. Punkt 3 ist die einzige der fuenf Stufen, die das
bemerken kann — und die einzige, die schon beim Erfassen greift, bevor
ueberhaupt ein Verkauf existiert.

**Warum die vorhandenen Toleranzbaender dafuer nicht taugen.**
`SplitPriceJumpDetector` misst den Kurssprung um den Ex-Tag laengst
(`observedRatio`), verwendet ihn aber nur fuer die Ja/Nein-Einordnung des
"Kurshistorie bereinigt"-Hakens: passt er zu 1,0 oder passt er zum
eingetragenen Faktor? Diese Baender sind mit plus/minus 20 Prozent so weit,
dass bei eingetragenen 19 auch ein gemessener Sprung von 19,98 glatt als
Treffer durchgeht. Genau so rutscht der Feldfall Alphabet durch.

**Die feinere Frage.** `detect()` beantwortet seither zusaetzlich: passt der
gemessene Sprung womoeglich BESSER zu einem anderen Verhaeltnis? Ermittelt
wird das naechstgelegene saubere Verhaeltnis — die naechste ganze Zahl, bei
Reverse-Splits deren Kehrwert. Gemeldet wird nur, wenn dieses innerhalb von
`kRatioMatchTolerance` (3 %) liegt UND der eingetragene Faktor ausserhalb.

Beide Bedingungen sind noetig. Passt der eingetragene Faktor selbst gut, gibt
es nichts zu melden — das deckt zugleich den Fall ab, dass Kandidat und
Faktor dieselbe Zahl sind. Passt keiner von beiden, waere eine Zahl geraten.

Feldfall: gemessen 19,98; gegen 20 sind das 0,1 %, gegen die eingetragenen 19
sind es 5,2 % — Hinweis auf 20:1. Umgekehrt bei eingetragenen 20 passt der
eingetragene selbst, und es bleibt still.

**Warum 3 %.** Deutlich enger als die Baender der Ja/Nein-Einordnung, denn 19
und 20 liegen nur gut 5 % auseinander. Schlusskurse zweier aufeinander
folgender Tage schwanken fuer sich schon um ein bis zwei Prozent; 3 % trennt
den Feldfall sicher, ohne bei unruhigen Kursen zu raten. Ein 5:4-Split (1,25
gegen 1,5) liegt ausserhalb dessen, was sich so unterscheiden laesst — dort
schweigt die Gegenprobe, statt auf Verdacht zu raten. Der Wert steht als
benannte Konstante und laesst sich nachziehen, falls die Praxis etwas anderes
zeigt (Nessies Vorgabe 22.08.2026: erst einmal 3 %).

**Nur bei gemessenem Sprung.** Die Gegenprobe laeuft bei `NotAdjusted` und
`Ambiguous`. Bei `Adjusted` ist der Kurs praktisch gleich geblieben — es gibt
gar keinen Sprung, an dem sich ein Verhaeltnis ablesen liesse, auch bei grob
falschem Faktor nicht. Bei `Ambiguous` ist der Hinweis oft der eigentliche
Ertrag: misst der Detektor einen 5:1-Sprung bei eingetragenen 20:1, bleibt
die Haken-Frage uneindeutig, das Verhaeltnis laesst sich aber sehr wohl
benennen.

**Nur am "Pruefen"-Knopf** (Nessies Entscheidung 22.08.2026, in Fortsetzung
der Vorgabe vom 13.08.2026). Die Kursauswertung bleibt an eine ausdrueckliche
Nutzeraktion gebunden; die flaechendeckende Abdeckung bringt Punkt 4
(Nachpruefung im Hintergrund), sonst entstuende sie zweimal.

**Der Haken bleibt unberuehrt**, auch bei einem Verhaeltnis-Verdacht: ob die
Kurshistorie bereinigt ist, ist eine ANDERE Frage als das Verhaeltnis. Nur
die Einfaerbung wechselt im Zweig `NotAdjusted` von "uebernommen" auf
"manuelle Entscheidung noetig", damit die Zeile nicht Entwarnung signalisiert,
waehrend etwas zu pruefen ist.

### Punkt 4 — Nachpruefung im Hintergrund (22.08.2026)

Die Punkte 1 bis 3 setzen alle eine Nutzeraktion voraus: einen Verkauf, ein
Speichern, einen Knopfdruck. Was bereits fehlerhaft in der Datenbank steht
und von sich aus nie wieder angefasst wird, faellt damit niemandem auf. Genau
das war der Feldfall Alphabet — der Split lag monatelang falsch da, ohne dass
irgendetwas ihn noch einmal angesehen haette. Punkt 4 schliesst diese Luecke.

**Umbenennung: `SplitAudit` wird `SplitAudit`** (Nessies
Entscheidung 22.08.2026). Der alte Name kommt von `prices_adjusted`; prueft
die Klasse auch Verhaeltnisse, luegt er. Mit umbenannt sind in `MainWindow`
`SplitAuditWarning` und die zugehoerigen Methoden und das Member — die
Liste traegt jetzt Verhaeltnis-Befunde, und ein Name, der das verschweigt,
waere derselbe Fehler eine Ebene hoeher.

**Drei Befundarten** unter `SplitAudit::Kind`:

- `AdjustmentFlag` — die urspruengliche Pruefung aus Phase 4 der
  Aktiensplit-Behandlung, unveraendert.
- `RatioFromPrices` — der gemessene Kurssprung passt besser zu einem anderen
  Verhaeltnis. Kostet nichts: `detect()` rechnet die Gegenprobe aus Punkt 3
  ohnehin mit, das Ergebnis wurde bisher nur weggeworfen.
- `RatioFromHoldings` — die Verkaufshistorie geht mit den eingetragenen
  Verhaeltnissen nicht auf. Braucht Kaeufe und Verkaeufe je Aktie, also zwei
  zusaetzliche Repository-Abfragen. Sie stehen hinter der Splits-Abfrage,
  damit Aktien ohne Split gar nicht erst dafuer bezahlen — das ist die
  Mehrheit.

`Kind` steht in `Discrepancy` bewusst NACH `split` und `outcome`, damit
`Discrepancy{ split, outcome }` weiterhin gueltig bleibt und `AdjustmentFlag`
ergibt.

**Die Bestandspruefung laeuft einmal je Aktie, nicht je Split.**
`SplitRatioChecker::checkAgainstHistory()` liefert die frueheste Fundstelle
ueber alle Depots; ein Aufruf je Split wuerde fuer den frueheren Split
dieselbe Stelle ein zweites Mal melden. Als Stichtag dient deshalb der
frueheste Ex-Tag. Zugeordnet wird der Befund dem Split, den die Rueckrechnung
benennt — das ist nicht geraten, denn gemeldet wird ohnehin nur bei
eindeutiger Zuordnung, und die setzt voraus, dass genau ein Split in Frage
kommt.

**Beide Verhaeltnis-Pruefungen melden nur bei eindeutiger Zuordnung**
(Nessies Entscheidung 22.08.2026). Das ist hier wichtiger als in den
Dialogen: dort steht eine Rueckfrage mit Kontext, hier erscheint ein modaler
Dialog bei JEDEM Programmstart, den niemand abstellen kann, solange der
Befund besteht. Eine unvollstaendig erfasste Kaufhistorie — etwa nach einem
Depotuebertrag — erzeugt denselben rechnerischen Widerspruch, ohne dass es
etwas zu korrigieren gaebe. Solche Faelle bleiben hier still und werden
weiterhin beim Speichern eines Splits oder eines Verkaufs sichtbar.

**Ein Dialog, nach Art gruppiert** (Nessies Entscheidung 22.08.2026). Zwei
modale Fenster hintereinander beim Programmstart waeren laestig.
Bereinigungs-Zustand und Verhaeltnis sagen aber Verschiedenes und brauchen
unterschiedliche Erklaerungen, deshalb zwei Bloecke im selben Text. Der
Schlusssatz ("automatisch geaendert wird hier nichts") steht einmal am Ende
und nicht je Block — zweimal derselbe Hinweis liest sich wie ein Fehler in
der Meldung. Titel jetzt "Splits pruefen" statt "Split-Bereinigung pruefen".

**Geschrieben wird weiterhin nichts.** Die Zurueckhaltung von
`SplitPriceJumpDetector` (Nessies Vorgabe 13.08.2026) gilt unveraendert: die
Pruefung liest und meldet, die Korrektur bleibt dem Nutzer im
`ShareSplitsForm` ueberlassen.

### Punkt 5 — Ex-Tag in der Zukunft (25.08.2026)

Der letzte Punkt der Arbeitsliste, und der einzige, der nichts mit dem
Verhaeltnis zu tun hat: das DATUM kann ebenso falsch sein. Im Feldfall
Alphabet war es das auch — der Split stand mit dem 10.08.2026 in der
Datenbank, dem Tag der Erfassung, statt mit seinem tatsaechlichen Ex-Tag.

**Die eigentliche Ursache lag in der Vorbelegung.** `ViewShareSplitEdit` legte
das Datumsfeld mit `QDate::currentDate()` an, und `clearForm()` setzte es
ebenso zurueck. `PresenterShareSplitEdit::validateInput()` prueft zwar seit
jeher gegen den Sentinel 01.01.2000 ("nicht gesetzt") — dieser Zweig konnte
bei einer Neuanlage aber nie ausloesen: vorbelegt ist nie leer. Der Schutz
gegen "Ex-Tag nicht angegeben" existierte nur formal, und wer das Feld
uebersah, speicherte ein plausibel aussehendes, falsches Datum.

**Das Feld startet jetzt unbelegt**, auf demselben Sentinel und mit derselben
Begruendung wie der Ex-Tag in `ViewDividendEdit` (21.08.2026): ein `QDateEdit`
kann kein echtes "leer" darstellen, der Sentinel steht deshalb fuer "vom
Benutzer noch nicht gesetzt". Damit wird der vorhandene Sentinel-Zweig scharf,
und ein Split ohne aktiv eingetragenen Ex-Tag laesst sich nicht mehr
speichern. Preis ist ein zusaetzlicher Handgriff je Erfassung; dafuer ist der
Feldfall strukturell ausgeschlossen statt nur beantwortbar.

**Die Warnung selbst gilt nur der Zukunft.** Urspruenglich war sie auch fuer
den heutigen Tag vorgesehen — das zielte aber allein auf die Vorbelegung, die
es nicht mehr gibt (Nessies Entscheidung 25.08.2026). Seit das Feld unbelegt
startet, ist "heute" eine getippte Eingabe wie jede andere, und eine
Rueckfrage darauf waere Laerm. Ein Ex-Tag NACH dem heutigen Tag bleibt
ausdruecklich erlaubt (Nessies Entscheidung 08.08.2026, unveraendert); der
Text sagt das auch so und bittet lediglich um einen Abgleich mit der
Bankmitteilung.

**Vor der Historienpruefung.** `confirmSaveDespiteFutureExDate()` laeuft in
`onSave()` vor `confirmSaveDespiteConflict()`. Liegt der Ex-Tag in der
Zukunft, findet `checkAgainstHistory()` ohnehin praktisch nie einen
Widerspruch — Verkaeufe nach dem heutigen Tag gibt es nicht. In der Praxis
erscheint damit genau ein Dialog und nie zwei hintereinander. Verneint der
Benutzer, korrigiert er das Datum, und die Verhaeltnispruefung laeuft danach
gegen den richtigen Stichtag.

**Keine Wiederholung bei unveraendertem Datum** (Nessies Entscheidung
25.08.2026). Wer einen angekuendigten Split einmal bestaetigt hat, soll nicht
bei jeder Kommentar- oder Belegaenderung erneut gefragt werden. Die dafuer
noetige Feststellung — ist das Datum das des geladenen Splits? — brauchte die
Duplikat-Pruefung in `validateInput()` schon vorher; sie steht jetzt als
`dateIsUnchangedForLoadedSplit()` an einer Stelle statt an zweien.

### Damit ist die Split-Plausibilitaet abgedeckt

Alle fuenf Punkte der Arbeitsliste stehen. Jeder Erfassungsweg hat eine
Gegenprobe, was bereits in der Datenbank liegt wird beim Start geprueft, und
das Datum kommt nicht mehr aus einer Vorbelegung.

Was bewusst nicht abgedeckt bleibt: ein falsches Verhaeltnis, das WEDER eine
Unterdeckung erzeugt NOCH sich im Kurssprung zeigt — etwa wenn zur fraglichen
Zeit keine Kurshistorie vorliegt und nie verkauft wurde. Dafuer gibt es keine
Datengrundlage, und Raten waere schlechter als Schweigen.

Tests: `tst_splitratiochecker.cpp`, `tst_splitpricejumpdetector.cpp` und
`tst_splitaudit.cpp` fuer die Rechenkerne, dazu Presenter- und View-Tests in
`tst_salesform.cpp` und `tst_sharesplitsform.cpp` sowie die
Meldungstext-Tests in `tst_mainwindow.cpp`. Punkt 5 haengt als einziger auch
an der View: zwei Tests halten fest, dass das Datumsfeld beim Oeffnen UND
nach einem Reset unbelegt ist.

---

## Ticker-Liste je ISIN (EODHD) (v1.36.1 bis v1.39.0, 16./17.12.2026)

Konzept von Nessie am 16.12.2026 freigegeben. Ziel: Für jedes Papier die
möglichen EODHD-Ticker einmal per ISIN abfragen und in der
Portfolio-Datenbank speichern; in "Aktie hinzufügen" und "Aktie editieren"
wird der EODHD-Ticker dann aus dieser Liste gewählt, mit Warnung bei
Fremdwährung und einem Testabruf. Umsetzung in drei Schritten, siehe den
offenen Punkt "Ticker-Kürzel ermitteln und Datenquellen prüfen". Dieser
Abschnitt beschreibt den Stand nach allen drei Schritten (Datenschicht,
Reiter EODHD mit Starthinweis und Kontingent, Auswahl in den
Aktien-Dialogen).

### Festlegungen (Nessie, 14. bis 16.12.2026)

- Zunächst nur EODHD; das Datenmodell trägt einen Anbieter (`provider`),
  damit Yahoo später ohne Umbau dazukommen kann.
- Ein gespeichertes Kürzel wird nie automatisch geändert, weder durch eine
  neue Suche noch durch einen fehlgeschlagenen Abruf. Steht es nicht mehr in
  der Liste, gibt es nur einen Hinweis; gibt es am selben Börsenplatz genau
  einen anderen Ticker, nennt der Hinweis ihn als Vorschlag.
- Eine ISIN wird neu gesucht, wenn sie noch nie gesucht wurde, wenn der
  Anbieter das gespeicherte Kürzel nicht kennt, oder auf ausdrücklichen
  Wunsch. Ein Alter, ab dem eine Liste veraltet, gibt es nicht.
- Fremdwährung führte zunächst nur zu einer Warnung; seit v1.42.0 werden die
  Tageswerte umgerechnet (siehe "Tageswerte in Fremdwährung").
- Die ISIN wird in den Dialogen Pflicht, mit Prüfziffer; fehlende ISINs
  meldet der Starthinweis (Schritt 2 und 3). Seit v1.40.0 nur noch bei
  Papieren mit Bestand, siehe "Ohne Bestand keine ISIN-Pflicht".
- Das EODHD-Kontingent erscheint als Eintrag "EODHD-Status: ..." im
  Status-Log, grau, orange oder rot; die Warnschwelle für das
  Zusatz-Kontingent ist eine Einstellung der Installation (settings.ini),
  Standard 200 (Schritt 2).

### EODHD-Aufrufe (Parser 1.2.0 und 1.3.0)

| Zweck | Endpunkt | Parsing-Typ | Ergebnis in ParserInfoState |
| --- | --- | --- | --- |
| Ticker zu einer ISIN | /api/search/ISIN | EodhdSearch | tickerSearchHits |
| Kontingent | /api/user | EodhdUserStatus | apiUserStatus |
| Tageswerte (vorhanden) | /api/eod/TICKER | EodhdHistoryData | dailyValuesList, neu symbolNotFound |
| Börsenliste (seit 1.3.0) | /api/exchanges-list/ | EodhdExchangeList | exchanges |

- Die Suche liefert ein JSON-Array mit einem Eintrag je Handelslinie. Eine
  leere Liste `[]` heißt "nichts gefunden" und endet mit `Finished`, nicht
  mit einem Fehler. Einträge ohne Code oder Börse werden übersprungen.
- `/api/user` kostet laut Nessies Test (15.12.2026) keinen Abruf. Gelesen
  werden nur Tarif, heute verbrauchte Abrufe mit Datum, Tageslimit und
  Zusatz-Kontingent, nie Name oder E-Mail des Kontos.
- `symbolNotFound` wird nur bei `EodhdHistoryData` gesetzt: bei HTTP 404
  oder wenn die Antwort den Text "Ticker Not Found." enthält (auch mit
  HTTP 200). Die Anwendung merkt die ISIN damit für eine neue Suche vor
  (Schritt 2).
- EODHD setzt den Tageszähler erst mit dem ersten Abruf nach Mitternacht
  GMT zurück; bis dahin meldet `/api/user` den Wert des Vortags mit dessen
  Datum. `TickerCatalog::usedToday()` wertet einen Zähler mit älterem Datum
  deshalb als 0.

### Datenmodell (Database 1.6.0)

Schlüssel ist die ISIN, nicht die Aktie: Im Dialog "Aktie hinzufügen" wird
gesucht, bevor die Aktie existiert, und das Ergebnis soll beim Speichern
nicht verloren gehen. Deshalb keine Fremdschlüssel auf `shares`.

Tabelle share_tickers, eine Zeile je Handelslinie:

| Spalte | Typ | Inhalt |
| --- | --- | --- |
| id | INTEGER PK | fortlaufend, ergibt die Reihenfolge der Antwort |
| provider | TEXT | "EODHD" |
| isin | TEXT | ISIN, nach der gesucht wurde |
| exchange | TEXT | Börsencode, z. B. XETRA, F, LSE, EUFUND |
| code | TEXT | Kürzel ohne Börse, z. B. EUNL |
| name, type | TEXT | Name und Art laut Anbieter |
| currency | TEXT | Handelswährung, z. B. EUR, USD, GBX |
| is_primary | INTEGER | 1 = Hauptbörse laut Anbieter |
| previous_close, previous_close_date | REAL, TEXT | letzter Schlusskurs laut Suche |
| fetched_at | TEXT | Zeitpunkt der Suche (UTC) |

Eindeutig ist (provider, isin, exchange, code), nicht (isin, exchange): Für
IE00B4L5Y983 führt EODHD an der LSE zwei Handelslinien, IWDA in USD und
SWDA in GBX. Index `idx_tickers_isin` auf (provider, isin).

Tabelle share_ticker_searches, eine Zeile je ISIN und Anbieter:
`searched_at` (letzte Suche, leer = nie gesucht), `result` ("ok" oder
"none") und `needs_search` (1 = Kürzel beim Abruf unbekannt, neu suchen).
Damit unterscheidet die Anwendung "nie gesucht", "gesucht, nichts gefunden"
und "muss neu gesucht werden".

Die Aktie speichert ihren gewählten Ticker weiter in `daily_values_symbol`
als `CODE.BÖRSE` (z. B. `EUNL.XETRA`); `ShareApiUrl` bleibt unverändert,
ältere Versionen können das Portfolio weiter abrufen.

Beide Tabellen kommen per `CREATE TABLE IF NOT EXISTS` auch in bestehende
Portfolios. Eine Spaltenmigration ist nicht nötig.

### Bausteine nach Schritt 1

| Baustein | Ort | Aufgabe |
| --- | --- | --- |
| ShareTicker, TickerSearchState | app/models/ShareTicker.h | Zeile der Ticker-Liste und Suchstand |
| ShareTickerRepository | app/repositories | Liste je ISIN ersetzen und lesen, vormerken, aufräumen |
| TickerCatalog | app/utils | reine Logik: Reihenfolge, Abgleich, Vorschlag, Kontingentzeile |
| IsinValidator | app/utils (header-only) | Format und Prüfziffer einer ISIN |

ShareTickerRepository:

- `replaceForIsin()` ersetzt die Liste einer ISIN vollständig (löschen und
  neu schreiben) und setzt den Suchstand ("ok" bzw. "none", `needs_search`
  0), alles in einer Transaktion. Läuft schon eine Transaktion des
  Aufrufers, schreibt es in diese. Doppelte Handelslinien in der Antwort
  werden mit `INSERT OR IGNORE` übergangen, die erste gewinnt.
- `markNeedsSearch()` setzt nur den Merker; Liste und Zeitpunkt der letzten
  Suche bleiben, bis neu gesucht wird.
- `removeUnused()` löscht Listen und Suchstand von ISINs, die keine Aktie
  mehr nutzt, aber nur, wenn ihr jüngster Zeitpunkt vor der übergebenen
  Grenze liegt. So bleibt die Suche eines abgebrochenen
  Hinzufügen-Dialogs erhalten (der Aufrufer übergibt "vor einem Tag").

TickerCatalog:

- Reihenfolge der Auswahl: zuerst EUR, darin XETRA, dann F (Frankfurt),
  dann die übrigen Börsen alphabetisch; danach die Fremdwährungen nach
  Währung und Börse; innerhalb einer Börse nach Code.
- `splitSymbol()` trennt am letzten Punkt, weil Codes selbst Punkte
  enthalten können (`BRK.B.US`).
- `symbolState()`: kein Kürzel, nie gesucht, in der Liste, nicht in der
  Liste.
- `suggestionFor()`: der einzige andere Ticker am selben Börsenplatz, sonst
  nichts (an der LSE mit IWDA und SWDA wäre Raten falsch).
- `quotaLevel()` und `quotaMessage()`: Farbe und Text der Kontingentzeile.

| Tages-Kontingent | Zusatz-Kontingent | Stufe | Farbe |
| --- | --- | --- | --- |
| noch vorhanden | beliebig | Normal | grau (Info) |
| verbraucht | ab Schwelle | Warning | orange (Warnung) |
| verbraucht | unter Schwelle | Critical | rot (Fehler) |
| Abfrage fehlgeschlagen | ohne | Critical | rot (Fehler) |

Text: "EODHD-Status: Verfügbare 19 Abrufe von 20 Abrufen (+ 100.486
Zusatzkontingent)"; ohne Zusatzkontingent entfällt die Klammer, bei
Fehlschlag "EODHD-Status: Abfrage fehlgeschlagen.". Zahlen mit deutschem
Tausenderpunkt. Seit v1.39.0 derselbe Wortlaut wie in den Startdialogen
(`TickerCatalog::quotaAvailableText()`, Nessie 17.12.2026); bis v1.38.0
lautete er "1 von 20 Abrufen heute verbraucht, noch 19 (+ 100.486
Zusatz-Kontingent)".

IsinValidator: zwei Buchstaben Länderkennung, neun Zeichen aus Ziffern und
Großbuchstaben, eine Prüfziffer. Prüfziffer: Buchstaben in Zahlen umsetzen
(A=10 bis Z=35), dann Luhn-Verfahren von rechts, die rechte Ziffer der
Nutzdaten wird verdoppelt. Eingaben werden vorher getrimmt und in
Großbuchstaben gesetzt. Eine solche Prüfung gab es vorher im Code nicht.

### Schritt 2: Reiter EODHD, Starthinweis, Kontingent (v1.37.0)

Neue Bausteine:

| Baustein | Ort | Aufgabe |
| --- | --- | --- |
| EodhdUserStatusQuery | app/utils | eine Abfrage von /api/user, Ergebnis über ein Signal |
| TickerListUpdater | app/utils | Lauf der Ticker-Suche über mehrere ISINs |
| TickerListPanel | app/forms/ApiSettingsForm | Gruppe "Ticker-Liste" im Reiter EODHD |
| TickerCatalog (erweitert) | app/utils | Auswahl der ISINs je Lauf, Übersicht, Kontingent erschöpft |
| AppSettings (erweitert) | app/config | Warnschwelle für das Zusatz-Kontingent |

Beide Netz-Klassen bekommen den Schlüssel vom Aufrufer und haben wie der
Parser eine Test-Naht für einen fremden QNetworkAccessManager.

#### Lauf der Ticker-Suche

`TickerCatalog::isinsToSearch()` bestimmt die ISINs. "Offene aktualisieren"
nimmt zuerst die zum Neusuchen vorgemerkten, dann die nie gesuchten, jeweils
in der Reihenfolge der Aktien; "Alle neu abfragen" nimmt jede gültige ISIN.
Papiere ohne gültige ISIN werden übersprungen, doppelte ISINs nur einmal
gefragt.

`TickerListUpdater` fragt eine ISIN nach der anderen und speichert jedes
Ergebnis sofort (`replaceForIsin()`), ein Abbruch verliert also nichts. Die
nächste ISIN startet über die Ereignisschleife, nicht aus dem Signal des
Parsers heraus. Ende eines Laufs:

| Anlass | Ergebnis | Folge |
| --- | --- | --- |
| alle abgefragt | Completed | |
| Knopf "Lauf abbrechen" | Cancelled | laufende Anfrage wird noch gespeichert |
| HTTP 402 oder 429 | QuotaExhausted | Rest bleibt offen, nächster Lauf macht weiter |
| jeder andere Fehler | Error | wie "Alle aktualisieren": abbrechen |

Die Ergebniszeile nennt bei erschöpftem Kontingent die Ortszeit, ab der
EODHD wieder zählt (Mitternacht GMT). Ist das Kontingent schon vorher
bekannt und reicht es voraussichtlich nicht, sagt die Gruppe das unter dem
Fortschritt; der Lauf startet trotzdem.

#### Gruppe "Ticker-Liste" im Reiter EODHD

Unter "Tages-Werte" im Reiter EODHD: Kontingent (Text wie die Zeile im
Status-Log, Farbe nach der Warnschwelle), Zahlenfeld "Warnschwelle
Zusatz-Kontingent" (0 bis 1.000.000, Schritt 50), Zusammenfassung ("Stand:
34 Papiere, 29 vollständig, ..."), Übersicht mit den Spalten Aktie, ISIN,
Gewählt, Whg, Gesucht und Hinweis, die Knöpfe "Offene aktualisieren", "Alle
neu abfragen" und "Lauf abbrechen" sowie eine Zeile für Fortschritt und
Ergebnis.

- "Gewählt" zeigt das Kürzel nur, wenn die Tageswerte über EODHD kommen.
- Hinweise (`TickerCatalog::RowHint`), der erste zutreffende gilt: keine
  bzw. ungültige ISIN, nie abgefragt, neu suchen, Ticker existiert nicht mehr
  (mit Vorschlag, wenn eindeutig), ohne Treffer, Fremdwährung.
- Die Übersicht hat keinen Doppelklick (F4); gewählt wird in Schritt 3.
- Ohne geöffnetes Portfolio sind Übersicht und Läufe gesperrt; Kontingent
  und Warnschwelle bleiben nutzbar (H3).
- Während eines Laufs sind "Speichern" und "Abbrechen" gesperrt und der
  Dialog schließt nicht (`ApiSettingsForm::reject()`).
- Die Warnschwelle wird mit "Speichern" geschrieben, in der INI als
  `API/Eodhd/ExtraLimitWarning`, nur wenn sie vom Standard 200 abweicht.
  Fehlt der Eintrag, gilt wieder 200. AppSettings und TickerCatalog kennen
  den Standard beide; ein `static_assert` in TickerListPanel.cpp hält sie
  gleich.
- Die Gruppe fragt erst nach `startServices()` ab. Das ruft MainWindow beim
  Öffnen des Dialogs auf, Tests mit dem FakeNetworkAccessManager.
- Nach dem Schließen schreibt MainWindow die Ergebniszeilen der Läufe ins
  Status-Log und fragt das Kontingent neu ab.

#### Kontingent im Status-Log

MainWindow fragt `/api/user` beim Programmstart, nach dem Öffnen eines
Portfolios, am Ende jeder Einzel- und Gesamtaktualisierung (auch nach einem
Abbruch, in `finaliseRefresh()`) und nach dem Dialog "API-Einstellungen" ab,
wenn ein Schlüssel hinterlegt ist. Das Ergebnis ist eine Zeile "EODHD-Status:
...", Farbe über die Meldungsart (Info, Warnung, Fehler) nach
`TickerCatalog::quotaLevel()`. Läuft schon eine Abfrage, startet keine
zweite.

Die Abfrage ist wie die modalen Start-Dialoge prozessweit gesperrt, bis
`main.cpp` sie mit `MainWindow::setEodhdStatusQueryEnabled(true)`
freischaltet. Grund: Sie läuft über denselben QNetworkAccessManager wie die
Kursabrufe. Vorhandene Tests zählen ihre Anfragen (`requestCount()`), und
mit dem Produktivkonstruktor ginge sie ins echte Netz. Tests der
Kontingentzeile schalten sie gezielt ein; `init()` in tst_mainwindow schaltet
sie wieder aus.

#### Vormerken bei "nicht gefunden"

Meldet der Tageswerte-Abruf `symbolNotFound` (Parser 1.2.0), merkt
`onDailyValuesUpdated()` die ISIN der Aktie mit
`ShareTickerRepository::markNeedsSearch()` vor und ergänzt die
Fehlermeldung um den Hinweis darauf. Gesucht wird erst beim nächsten Lauf,
das Kürzel bleibt unverändert, "Alle aktualisieren" bricht wie bisher ab.

#### Starthinweis

Nach dem Laden eines Portfolios (Programmstart und "Portfolio öffnen") baut
`checkTickerListAtStartup()` die Übersicht (`TickerListPanel::loadOverview()`)
und schreibt je Befund einen Eintrag ins Status-Log: Papiere ohne gültige
ISIN, offene Suchen (nur mit Schlüssel), Ticker existiert nicht mehr.

Bei freigeschalteten Start-Dialogen folgt ein gemeinsamer Hinweis
"Datenquellen prüfen" (Text aus `buildTickerStartupMessage()`, Listen nach
zehn Einträgen gekürzt). Mit Schlüssel wartet er auf das Kontingent, damit
er es nennen kann (seit v1.39.0 in einer eigenen Gruppenbox, siehe unten).

Aufbau der Startdialoge "Datenquellen prüfen" und "EODHD-Börsenliste"
(Nessie 17.12.2026): eine Gruppenbox "Hinweis" mit dem eigentlichen Hinweis
und, sobald ein EODHD-Schlüssel hinterlegt ist, eine Gruppenbox
"EODHD-Status". Deren Inhalt ist der Text der Zeile "EODHD-Status: ..." im
Status-Log ohne den Vorsatz (`TickerCatalog::quotaStatusText()`), also auch
"Abfrage fehlgeschlagen.". Ist das Kontingent normal, hat er die Farbe des
übrigen Texts; nur die Warnfarben (orange, rot) kommen vom Status-Log
(`MainWindow::quotaColor()`). Die Boxen baut
`OwnMessageBox::createSectionBox()`; OwnMessageBox nimmt sie als Liste von
`OwnMessageBox::Section` (Titel, Text, Farbe) entgegen, die Frage steht
darunter. Jedes Textfeld bekommt eine feste Breite und die Höhe für diese
Breite, weil umbrechender Text in verschachtelten Layouts sonst zu wenig
Höhe bekam und abgeschnitten wurde; mit Gruppenboxen bekommt das Layout
der OwnMessageBox `QLayout::SetMinimumSize`, damit der Dialog nie schmaler
als die Boxen wird. Sind die Tages-Abrufe
verbraucht und kein Zusatz-Kontingent übrig, und betrifft der Hinweis nur
offene Suchen, kommt kein Dialog (F1). Gibt es offene Suchen und Kontingent,
öffnet "Ticker-Liste aktualisieren" den Dialog "API-Einstellungen" auf dem
Reiter EODHD und startet "Offene aktualisieren"; sonst hat der Hinweis nur
"OK". Er erscheint bei jedem Start, solange etwas offen ist.

#### Ohne Bestand keine ISIN-Pflicht (v1.40.0)

Ein Papier ohne Bestand (alle Stücke verkauft oder nie gekauft) braucht
keine gültige ISIN mehr (Nessies Vorgabe 20.12.2026). Anlass war ein
verkauftes Papier ohne ISIN, das bei jedem Start gemeldet wurde.

- `TickerCatalog::ShareRef` hat das Feld `held`. `TickerListPanel::loadOverview()`
  füllt es mit `ShareUpdateRules::requiresDailyValues()` auf
  `ShareCalculator::compute(guid, 0, 0).volume`, also derselben Regel wie
  beim Hinweis "Aktien ohne Tageswerte" (Bestand über `kVolumeEpsilon`).
  Die FIFO-Rechnung läuft dadurch beim Start ein zweites Mal; bewusst die
  einfache Variante (Nessie 20.12.2026), statt die schon berechneten
  Bestände aus `populatePortfolioTables()` durchzureichen.
- `TickerCatalog::overview()`: Ungültige oder fehlende ISIN ohne Bestand
  ergibt keinen Hinweis `NoValidIsin`, sondern `RowHint::None` mit dem
  neutralen Text "keine ISIN (kein Bestand)" bzw. "ISIN ungültig (kein
  Bestand)". Die Zeile bleibt im Reiter EODHD sichtbar, zählt aber nicht in
  `withoutIsin`, sondern in `withoutIsinNotHeld`; die Zusammenfassung nennt
  sie als "n ohne ISIN, kein Bestand". Damit entfallen für solche Papiere
  der Eintrag im Status-Log und der Block im Starthinweis.
- `held` ist standardmäßig `true`: Wer den Bestand nicht kennt, behält die
  strenge Prüfung.
- Kauft der Benutzer das Papier wieder, hat es Bestand, und der nächste
  Start meldet die fehlende ISIN erneut.
- Bewusst nur die ISIN-Prüfung: Papiere ohne Bestand mit gültiger ISIN
  zählen weiter als "nie abgefragt" bzw. "Ticker existiert nicht mehr" und
  werden bei "Offene aktualisieren" gesucht (Nessie 20.12.2026, vorerst).

### Schritt 3: Auswahl in den Aktien-Dialogen (v1.38.0)

#### ISIN als Pflicht

- "Aktie hinzufügen": Die ISIN muss Format und Prüfziffer bestehen
  (`IsinValidator`), sonst kein Speichern; beim Verlassen des Feldes zeigt
  das Feldsymbol das Ergebnis, der Tooltip nennt bei falscher Prüfziffer die
  erwartete Ziffer. Gespeichert und auf Doppelte geprüft wird die
  normalisierte Form (getrimmt, Großbuchstaben).
- "Aktie editieren": Das ISIN-Feld ist nur editierbar, solange die Aktie
  keine ISIN hat (Nessies Vorgabe G2). Eine nachgetragene ISIN wird wie
  beim Hinzufügen geprüft, dazu auf Doppelte bei anderen Aktien
  (`IModelShareEdit::isinUsedByOtherShare()`). Leer bleiben darf sie; eine
  vorhandene, auch ungültige ISIN aus dem Altbestand wird nicht neu geprüft
  und unverändert gespeichert.

#### Auswahlliste im DataSourceEditor

Bei den Tageswerten mit Quelle EODHD und ohne "eigene URL" (Ticker-Modus,
`DataSourceEditor::isTickerMode()`) ersetzt eine Auswahlliste das
Kürzel-Feld. Das verborgene Kürzel-Feld bleibt der Speicher des gewählten
Kürzels; `symbol()`, URL-Vorschau und Prüfung arbeiten dadurch unverändert.
Die Liste kommt aus share_tickers zur ISIN, sortiert nach
`TickerCatalog::sorted()`; Einträge lauten "EUNL.XETRA — XETRA · EUR · ETF",
die Hauptbörse mit Zusatz, Fremdwährungen mit Symbol.

- Ein gespeichertes Kürzel, das nicht in der Liste steht, steht oben und
  ist vorausgewählt: "(existiert nicht mehr)" nach einer Suche, sonst "(noch
  keine Ticker-Liste)". Es wird nie automatisch ersetzt.
- "Aktie hinzufügen" verlangt einen Ticker aus der Liste
  (`isComplete()`), "Aktie editieren" lässt ein gespeichertes Kürzel stehen.
- Die Zeile unter der Auswahl hat "Ticker suchen" (nie gesucht) bzw. "Liste
  neu laden" und "Testabruf", beide nur mit Schlüssel und gültiger ISIN bzw.
  gewähltem Ticker. Die Statuszeile nennt, was fehlt (gültige ISIN,
  Schlüssel, Liste), "Kürzel beim Anbieter unbekannt", "existiert nicht mehr"
  mit Vorschlag, und in Fehlerfarbe "Achtung: Ticker liefert USD, keine
  Umrechnung in EUR." (nur Warnung). Darunter das Ergebnis der letzten Suche
  bzw. des Testabrufs.
- Die Suche läuft über `TickerListUpdater` mit einer ISIN und speichert
  sofort. Ist danach noch nichts gewählt, wird der erste Eintrag vorgewählt
  (EUR, XETRA bevorzugt).
- Der Testabruf holt die Tageswerte der letzten 14 Tage über den Parser
  (`EodhdHistoryData`) und zeigt Anzahl, letztes Datum und Schlusskurs;
  gespeichert wird nichts. Kennt EODHD das Kürzel nicht, wird die ISIN wie
  beim Abruf im Hauptfenster zum Neusuchen vorgemerkt.
- "Ticker-Übernahme Kurs/Tageswerte" (`adoptSymbolFrom()`) greift im
  Ticker-Modus nicht.

Die Meldungen von Suche und Testabruf sammelt der Editor
(`activityLog()`, Fehler zusätzlich in `activityProblems()`). Nach dem
Schließen von "Aktie hinzufügen" bzw. "Aktie editieren" schreibt
`MainWindow::reportDataSourceActivity()` sie ins Status-Log (Fehler als
Warnung) und fragt, wenn EODHD gefragt wurde, das Kontingent neu ab.
MainWindow reicht seinen QNetworkAccessManager über
`setNetworkAccessManager()` an beide Dialoge weiter (Test-Naht wie bei den
Kursabrufen).

### Erweiterung: Börsennamen und Auswahl im Reiter EODHD (v1.39.0)

Wunsch und Festlegungen Nessie 16. und 17.12.2026.

#### Börsenliste und Tooltip

`ExchangeCatalog` (app/utils) hält die Antwort von `/api/exchanges-list`
(Code, voller Name, MIC, Land, Währung) als Datei `eodhd-exchanges.json`
neben der settings.ini. Sie gehört zur Installation, nicht zum Portfolio,
und ist deshalb auch ohne geöffnetes Portfolio da. Geschrieben wird mit
QSaveFile, so dass eine halb geschriebene Datei nie die alte ersetzt. Ein
Exemplar je Prozess; es liest die Datei beim ersten Zugriff und neu, wenn
sich der Pfad ändert (andere INI).

`EodhdExchangeListQuery` lädt die Liste (Parser 1.3.0, `EodhdExchangeList`)
und speichert sie. Der Aufruf kostet bei EODHD einen Abruf (Nessies Test,
17.12.2026); geladen wird deshalb nur auf Wunsch:

- Knopf "Börsenliste laden" im Reiter EODHD (auch ohne Portfolio, mit
  Schlüssel), daneben "Börsenliste: 72 Börsen, Stand ..." bzw. "nicht
  geladen".
- Fehlt die Datei und ist ein Schlüssel hinterlegt, schreibt MainWindow beim
  Start einen Eintrag ins Status-Log und fragt bei freigeschalteten
  Start-Dialogen, ob die Liste jetzt geladen werden soll. Bei "Nein" wird
  beim nächsten Start wieder gefragt, weil die Namen gebraucht werden.
- Die Frage wartet wie der Hinweis "Datenquellen prüfen" auf das
  Kontingent und kommt nach ihm. Ist das Kontingent erschöpft, kommt keine
  Frage, nur ein Eintrag im Status-Log.
- Aufbau (Nessie 17.12.2026): Gruppenbox "Hinweis" mit "Die Liste der Börsen
  von EODHD ist noch nicht geladen. / Sie liefert die ausgeschriebenen
  Börsenplatznamen.", Gruppenbox "EODHD-Status" mit dem Kontingent, darunter
  die Frage "Jetzt laden? Das Laden kostet einen Abruf Ihres Kontingents."

Tooltip je Ticker (`ExchangeCatalog::tickerTooltip()`), in der Auswahlliste
der Aktien-Dialoge und in der Dropdown-Liste des Grids:

@code
EUNL.XETRA
Börse: XETRA Stock Exchange
Währung: EUR · Art: ETF
Letzter Schlusskurs: 124,33 (15.12.2026)
@endcode

Ohne Liste steht bei der Börse der Code mit dem Hinweis "Börsenliste nicht
geladen", ein unbekannter Code mit "nicht in der Börsenliste". Das Land
speichert share_tickers nicht, deshalb gibt es ohne Liste nur den Code. Die
Namen sind englisch (offener Punkt "Börsennamen auf Deutsch").

#### Ticker im Grid wählen

Die Übersicht im Reiter EODHD hat die Spalte "Gefundene Ticker" mit einer
Dropdown-Liste je Papier, sortiert wie in den Dialogen, Fremdwährung mit
Währung im Text. Damit ist die Festlegung F4 (gewählt wird nur in den
Aktien-Dialogen) für diesen Fall aufgehoben.

- Wählbar nur bei Papieren, deren Tageswerte schon über EODHD mit Kürzel
  kommen (`OverviewRow::selectable`). Bei allen anderen, auch EODHD mit
  "eigene URL", ist die Liste nur zum Ansehen: geschlossen zeigt sie die
  Anzahl ("6 Ticker"), eine Auswahl springt zurück. Die eigene URL bleibt
  unverändert.
- Ein gespeichertes Kürzel, das nicht mehr in der Liste steht, steht oben
  "(existiert nicht mehr)", wie im Dialog.
- Gewählte Ticker sind offen, bis "Speichern" geklickt wird: "Gewählt" zeigt
  fett "alt → neu", darunter die Zahl der offenen Änderungen. Wählt man das
  gespeicherte Kürzel wieder, ist die Änderung weg.
- "Speichern" fragt immer erst nach, mit der Liste aller Änderungen ("SAP SE:
  SAP.F → SAP.XETRA"). "Nein" speichert gar nichts, auch keine anderen
  Einstellungen, und der Dialog bleibt offen. "Ja" stellt jede Aktie um,
  deren Tageswerte noch über EODHD mit dem alten Kürzel kommen
  (`TickerListPanel::applyPendingChanges()`); was inzwischen anders ist,
  bleibt. Die Abfrage läuft über `ApiSettingsForm::setConfirmHandler()`,
  Standard OwnMessageBox::question(); Tests setzen eine Funktion.
- Je umgestellter Aktie eine Zeile im Status-Log; MainWindow baut danach die
  Tabellen neu auf.

## Tageswerte in Fremdwährung (ab v1.41.3, 29.12.2026)

Anlass (Nessie, 18.12.2026): Ein Papier ist bei EODHD nur in USD zu
bekommen. Bis dahin galten alle Werte in `daily_values` als EUR; ein
USD-Ticker erzeugte nur die Warnung der Ticker-Liste. Konzept mit Nessie
vom 18. bis 29.12.2026 abgestimmt und freigegeben (Claude-Projekt,
`claude/Konzept-Fremdwaehrung.md`, Entscheidungen W1 bis W9). Umsetzung in
drei Schritten:

| Schritt | Inhalt | Versionen | Stand |
| --- | --- | --- | --- |
| 1 | Tabelle fx_rates, Spalten, FxRateRepository, CurrencyConverter, Tests; noch ohne Wirkung auf Abruf und Oberfläche | App 1.41.3, Database 1.7.0 | umgesetzt 29.12.2026 |
| 2 | Abruf der Devisenkurse und Umrechnung beim Tageswerte-Abruf, Nachrechnen vorläufiger Zeilen, Währung bestehender Papiere aus der Ticker-Liste, Währung in den Dialogen, "Tageswerte beim Speichern neu abrufen" | App 1.42.0 | umgesetzt 29.12.2026 |
| 3 | Aktueller Kurs (Yahoo) in Fremdwährung umrechnen | keine | entfallen 29.12.2026, siehe unten |

### Festlegungen (Nessie, 18. bis 29.12.2026)

- Wechselkurse kommen zunächst von EODHD (`EUR<WÄHRUNG>.FOREX`, gleicher
  Aufruf und gleiche Antwortform wie Aktien-Tageswerte). Die Richtung ist
  Einheiten der Fremdwährung je 1 EUR, also `EUR = Betrag / Kurs`. Belegt an
  Nessies Testabruf vom 18.12.2026: 362 Einträge über genau ein Jahr
  (Free-Tarif), kein fehlender Werktag, Wochenendtage mit dünnen Kursen,
  `volume` unbrauchbar, `adjusted_close` gleich `close`.
- Umgerechnet wird beim Abruf, gespeichert wird EUR. Alle Leser von
  `daily_values` (Charts, Tabellen, Bericht, Kurs am Auszahlungstag der
  Dividende) bleiben dadurch unverändert, ebenso ältere spm-qt-Versionen.
- Die Wechselkurse liegen in einer eigenen Tabelle `fx_rates`, getrennt von
  den Tageswerten (Variante T, Nessie 28.12.2026). Je Tageswert halten zwei
  Spalten fest, ob und mit dem Kurs welchen Tages umgerechnet wurde.
- Jeder Tageswert braucht den Kurs seines eigenen Tages. Fehlt er, gilt der
  letzte Kurs davor, höchstens 5 Kalendertage zurück; die Zeile ist dann
  vorläufig und wird beim nächsten Lauf mit dem genauen Kurs nachgerechnet.
  Ohne Kurs im Fenster wird für das Papier nichts gespeichert (Meldung).
  Ein nicht umgerechneter Wert landet nie in der Datenbank.
- Unterwährungen (GBX/GBp, ZAc, ILA) werden mit dem festen Faktor 1/100 in
  die Basiswährung gebracht, bevor der Wechselkurs gilt.
- Bestehende Papiere mit Fremdwährungs-Ticker bekommen die Währung in
  Schritt 2 einmalig aus `share_tickers.currency` (der Ticker selbst bleibt
  unberührt); ist sie dort unbekannt, nur ein Hinweis (W8).
- Erneutes Abrufen überschreibt nur die gelieferten Tage; ältere Zeilen, die
  EODHD nicht mehr liefert (Free-Tarif: ein Jahr), bleiben und werden
  gemeldet (W5).
- Der aktuelle Kurs wird hier nicht umgerechnet. Der dafür geplante Schritt
  3 (W6) entfiel am 29.12.2026, weil das USD-Papier bei Yahoo einen
  XETRA-Ticker in EUR hat (`1ANT.DE`). Kurse in Fremdwährung lehnt seit
  v1.42.1 der "Schutz beim aktuellen Kurs" ab; die Umrechnung ist Teil des
  offenen Punkts "EODHD auch für den aktuellen Kurs".

### Datenmodell (Database 1.7.0)

Neue Tabelle `fx_rates`, per `CREATE TABLE IF NOT EXISTS` auch in
bestehenden Portfolios:

| Spalte | Typ | Inhalt |
| --- | --- | --- |
| provider | TEXT | Anbieter, zunächst `EODHD` |
| currency | TEXT | Basiswährung (USD, GBP; nie die Unterwährung GBX) |
| date | TEXT | ISO-Datum |
| rate | REAL | Schlusskurs, Einheiten von currency je 1 EUR; CHECK(rate > 0) |

Schlüssel (provider, currency, date). Zeilen werden nie gelöscht, weil
umgerechnete Tageswerte auf sie verweisen.

Neue Spalten, per `migrateSchema()` auch in bestehenden Portfolios (immer
am Ende der Tabelle, `createSchema()` in derselben Reihenfolge):

| Spalte | Typ | Inhalt |
| --- | --- | --- |
| shares.daily_values_currency | TEXT | Währung der Tageswerte-Quelle; NULL = EUR |
| daily_values.fx_currency | TEXT | Währung, wie geliefert (USD, GBX); NULL = nicht umgerechnet |
| daily_values.fx_rate_date | TEXT | Tag des verwendeten Kurses; früher als `date` = vorläufig |

`shares.daily_values_currency` ist bewusst nicht die vorhandene Spalte
`shares.currency`: die ist die Anzeigewährung des Papiers und steht immer
auf EUR (der Editieren-Dialog setzt sie fest). Die neue Spalte ist nötig,
weil die EODHD-Antwort keine Währung enthält; vor dem Abruf muss feststehen,
ob und mit welchem Devisenpaar umgerechnet wird.

Der Originalwert einer Zeile lässt sich immer zurückrechnen:
EUR × Kurs aus `fx_rates` (fx_currency als Basiswährung, fx_rate_date) ÷
Faktor der Unterwährung.

### Bausteine (Schritt 1)

| Baustein | Ort | Aufgabe |
| --- | --- | --- |
| CurrencyConverter | app/utils, header-only | Basiswährung und Faktor eines Codes, Kurs je Tag mit Rückblick, Umrechnung einer Tageswerte-Liste (alles oder nichts), Nachrechnen vorläufiger Zeilen, Fehlertext |
| FxRateRepository | app/repositories | Kurse schreiben (Transaktion, unbrauchbare Kurse übersprungen), lesen je Zeitraum und Tag, neuester Kurs, ältester und neuester Tag |
| DailyValuesObject | app/models | fxCurrency(), fxRateDate(), isConverted(), isProvisional(), setFxConversion(), clearFxConversion() |
| DailyValuesRepository | app/repositories | neue Spalten lesen und schreiben (leer als NULL), findProvisional(); upsertList() erkennt eine geänderte Umrechnung als Änderung |
| ShareObject / ShareRepository | app/models, app/repositories | dailyValuesCurrency(), leer als NULL gespeichert |

In Schritt 1 nutzte noch kein Abruf diese Bausteine; das kam mit Schritt 2.

Weitere Einzelheiten im Kopf von `CurrencyConverter.h`. Zur Rechnung:
Eröffnung, Hoch, Tief und Schluss werden mit dem Schlusskurs des
Devisentages umgerechnet (Näherung für Eröffnung/Hoch/Tief, für ein Depot
ausreichend), das Volumen bleibt. Beim Nachrechnen gilt
`EUR neu = EUR alt × Kurs alt / Kurs neu`; der Faktor der Unterwährung
kürzt sich heraus.

### Abruf und Umrechnung (Schritt 2, v1.42.0)

Ablauf im Tageswerte-Schritt von `MainWindow`, wenn
`ShareObject::dailyValuesCurrency()` nicht EUR ist (EUR-Papiere laufen
unverändert, ohne Devisenabruf):

1. Tageswerte wie bisher abrufen, noch nicht speichern.
2. Gebrauchter Zeitraum: fünf Tage vor dem ersten bis zum letzten Tag der
   Antwort, dazu die Tage der noch vorläufig umgerechneten Zeilen
   (`findProvisional()`).
3. Deckt `fx_rates` den Zeitraum ab, ohne Abruf weiter. Sonst holt
   `FxRateQuery` die Kurse ab dem letzten gespeicherten Tag (oder ab dem
   Beginn des Zeitraums, wenn die gespeicherten Kurse später beginnen) und
   speichert sie. Je Währung höchstens ein Abruf je Lauf: der Lauf merkt
   sich, ab welchem Tag schon angefragt wurde, und fragt nur neu, wenn ein
   früherer Tag gebraucht wird (`m_fxFetchedInRun`).
4. `CurrencyConverter::convertDailyValues()`; bei einem Fehler wird für das
   Papier nichts gespeichert, "Alle aktualisieren" bricht ab.
5. Speichern, dann vorläufige Zeilen nachrechnen, deren genauer Kurs jetzt
   vorliegt (`recomputeProvisionalDailyValues()`).

Das Status-Log nennt die geholten Kurse, die Umrechnung ("... aus USD in
EUR umgerechnet (Devisenkurse EUR/USD bis ...)"), vorläufige und
nachgerechnete Werte.

`FxRateQuery` liest die Kurse ungerundet aus der Rohantwort
(`EodhdObjects::HistoryData`), nicht aus `ParserInfoState::dailyValuesList`:
der Parser rundet Tageswerte auf zwei Nachkommastellen (gewollt für
Aktienkurse), ein Devisenkurs wie 1,08576 würde zu 1,09 (bis zu 0,5 %
Fehler je Wert). Gefunden durch den Test der Umrechnung, 29.12.2026.

Die Devisen-URL baut `ShareApiUrl::buildFxRatesUrl()` aus der
EODHD-Tageswerte-Vorlage der API-Einstellungen mit dem Kürzel
`EUR<WÄHRUNG>.FOREX`; verlangt die Vorlage {ZUSATZ}, {ISIN} oder {WKN}, gilt
die eingebaute Vorlage.

Woher die Waehrung eines Papiers kommt (`DailyValuesCurrency`):

| Anlass | Währung |
| --- | --- |
| Speichern in "Aktie hinzufuegen" / "Aktie editieren" mit EODHD-Ticker der Liste | Handelswährung des Tickers laut Liste |
| Speichern mit eigener URL oder anderer Quelle | Auswahl "Währung" im Dialog (EUR = leer) |
| Ticker im Reiter EODHD umgestellt | Handelswährung des neuen Tickers, Zeile im Status-Log, wenn sie sich ändert |
| Öffnen eines Portfolios und nach "API-Einstellungen" (W8) | bei leerer Angabe und EODHD-Ticker die Währung laut Liste, nur Fremdwährung; unbekannt nur Warnung im Status-Log |

Abweichung vom Konzept: Für eine unbekannte Währung gibt es nur die Warnung
im Status-Log, keinen eigenen Start-Dialog — ist die Ticker-Liste nie
geladen, erscheint ohnehin der Start-Hinweis der Ticker-Liste.

Dialoge: In der Tageswerte-Box beider Aktien-Dialoge steht die Zeile
"Währung" (`DataSourceEditor::currencyRow()`). Im EODHD-Ticker-Modus ist sie
gesperrt und nennt die Währung aus der Liste; die bisherige Warnung "keine
Umrechnung in EUR" der Ticker-Auswahl ist zum Hinweis "wird beim Abruf in
EUR umgerechnet" geworden (Warnung nur noch bei unbekannter Währung). Sonst
wählt der Benutzer die Währung der Quelle.

Neuabruf (W5): Statt eines eigenen Knopfs hat "Aktie editieren" das Häkchen
"Tageswerte beim Speichern neu abrufen". Nach dem Speichern ruft
`MainWindow::refetchDailyValues()` die Tageswerte ab dem frühesten Datum der
Quelle ab; die gelieferten Tage werden überschrieben (bei Fremdwährung
umgerechnet). Ältere Zeilen, die die Quelle nicht mehr liefert (Free-Tarif:
ein Jahr), bleiben; sind sie nicht umgerechnet, meldet das Status-Log Anzahl
und Zeitraum, weil Berechnungen dieses Zeitraums dann falsch sein können.

## Offene Punkte

### Übersicht und Priorität (Stand 30.12.2026)

Diese Tabelle ist die einzige Liste der offenen Punkte des Projekts.
Notizen ausserhalb des Repositorys (Claude-Projekt, Claude Docs) verweisen
nur hierher und führen keine eigene Liste (Nessies Vorgabe, 16.11.2026).
Wer einen Punkt anlegt, schreibt einen Abschnitt darunter und eine Zeile in
die Tabelle; wer ihn erledigt, verschiebt den Abschnitt nach "Erledigt /
Archiv" und streicht die Zeile.

Stufen: Hoch = als Naechstes, Mittel = bei Gelegenheit oder spaetestens zum
genannten Anlass, Niedrig = spaeter, Ruht = erst wenn der genannte Anlass
eintritt. Die Einstufung hat Nessie am 16.11.2026 festgelegt.

| Punkt | Art | Priorität | Anlass bzw. nächster Schritt |
| --- | --- | --- | --- |
| Komplette Depotbewertung: Herleitung in aufklappbaren Gruppen | Feature | Hoch | In Arbeit, Schritt 1 bis 3 von 4 mit v1.42.2 bis v1.42.4 umgesetzt; als Nächstes die aufklappbaren Gruppen (Einstufung von Nessie bestätigt 30.12.2026) |
| Breite Belegkennungen gewinnen gegen den Dialog-Fallback | Robustheit | Mittel | Spätestens, wenn Consors-Verkäufe konfiguriert werden; nur an echten Belegen zu prüfen |
| Berechnungsbericht: CSV-Export und dauerhafter Menüeintrag | Feature | Niedrig | Bei Bedarf; der Bericht ist seit v1.28.0 über den Tab erreichbar |
| Kennzahl Gewinn seit Kauf auf Netto-Kapital | Feature | Niedrig | Vorher Kosten des Verkaufs vom 27.02.2020 am Beleg prüfen; dann entscheiden, ob die Kennzahl kommt |
| Gemeinsame Bibliothek für die app-Quellen der Testziele (Teil B) | Build | Niedrig | Zurückgestellt 15.11.2026; vorher die Abhängigkeit von CalculationReport auf ModelPortfolioChart klären |
| Parsing von Split-Mitteilungen der Banken prüfen | Feature | Ruht | Zwei, drei echte Split-Mitteilungen liegen vor |
| Consors-Themen | Robustheit | Ruht | Echte Consors-Belege; derzeit kein Handel über Consors |
| EODHD auch für den aktuellen Kurs, mit Umrechnung bei Fremdwährung | Feature | Ruht | Zurückgestellt 29.12.2026, weil EODHD für Fonds keinen aktuellen Kurs liefert; erst wenn Yahoo ausfällt oder einzelne Papiere nicht mehr liefert, oder wenn EODHD auch Fonds abdeckt |
| Kürzel je API statt je Verwendung | Feature | Ruht | Erst wenn öfter zwischen Anbietern gewechselt wird |
| OnVista ganz entfernen | Refactor | Ruht | Sobald keine Aktie mehr OnVista als Quelle nutzt |
| marketstack als weitere Tageswerte-Quelle | Feature | Ruht | Nur falls EODHD nicht trägt; vorher Fonds-Abdeckung prüfen |
| Aktien ohne verfügbare Tageswert-Quelle dauerhaft ausnehmen | Feature | Ruht | Der Fall tritt in einem realen Depot auf |
| Übersetzung ist vollständig offen | Feature | Ruht | Entscheidung, ob Englisch ein Ziel ist |
| Spin-offs und Kapitalmaßnahmen mit Barkomponente | Feature | Ruht | Bewusst nicht abgedeckt; erst bei einem realen Fall |
| Börsennamen auf Deutsch: Namen der EODHD-Börsenliste übersetzen | Feature | Niedrig | Angelegt 17.12.2026 mit v1.39.0; bis dahin zeigen die Tooltips die englischen Namen von EODHD (Nessie: vorerst kein Problem, später eine saubere Lösung) |
| Farben zentral und benannt: positive/negative Werte, Hinweise, Fehler | Refactor | Niedrig | Angelegt 14.12.2026; Einstufung von Nessie bestätigt; vorher die Grundsatzfrage "Log-Farben oder eigene Anzeigefarben" klären (siehe Abschnitt) |
| Manuelles Theme, GitHub-Release-Automatisierung, konfigurierbare Locale | Backlog-Idee | Ruht | Keine konkrete Anfrage |

@note Ohne eigenen Abschnitt, weil es eine Entscheidung und kein offener
Punkt ist: die `pdftotext`-Codepfade sind bewusst nicht automatisiert
getestet (siehe TESTING.md). Der Vermerk steht hier nur, damit die Lücke in
der Übersicht nicht fehlt.

### Börsennamen auf Deutsch (offen, 17.12.2026)

Anlass (Nessie, 17.12.2026): Die Tooltips der Ticker nennen die Börse mit
dem Namen aus `/api/exchanges-list` von EODHD, und der ist englisch ("XETRA
Stock Exchange", "USA Stocks"). Nessie wählte diese Quelle (statt einer
festen deutschen Tabelle) und will die Übersetzung später sauber lösen.

Offene Fragen vor dem Entwurf:

- Feste deutsche Namen je Code im Code oder als eigene Datei, mit dem
  EODHD-Namen als Rückfall für unbekannte Codes?
- Oder über das Übersetzungssystem von Qt, falls die Anwendung ohnehin
  übersetzt wird (offener Punkt "Übersetzung ist vollständig offen")?

### Farben zentral und benannt (offen, 14.12.2026)

Anlass (Nessie, 14.12.2026): Beim Umbau des Dialogs "API-Einstellungen"
kam die Frage auf, ob die Farben zentral einstellbar sind. Antwort: nur
teilweise. Ein Teil der Oberfläche holt seine Farben aus den
Log-Level-Farben, ein anderer Teil hat feste Farben im Code, teils
dieselben Werte, teils andere.

#### Ist-Zustand: Log-Level-Farben

`AppSettings::logColors()` hält sechs Farben, einstellbar im Dialog
"Logger-Einstellungen", Gruppe "Log-Level-Farben", gespeichert in der
settings.ini. Abgefragt werden sie über eine Nummer:
`AppSettings::logColorAt(int)`.

| Nummer | Name im Dialog | Standardwert |
| --- | --- | --- |
| 0 | Start | #808080 |
| 1 | Info | #808080 |
| 2 | Warnung | #b36b00 |
| 3 | Fehler | #d32f2f |
| 4 | Fataler Fehler | #b71c1c |
| 5 | Erfolg | #388e3c |

Verwendet werden sie heute nicht nur fürs Log:

| Stelle | Zweck | Nummern |
| --- | --- | --- |
| `MainWindow::addStatusMessage()` | Status-Log je `MessageType` | 1 bis 5 |
| `MainWindow` (3 Lambdas `perfColor`: Grid-Zeilen, Footer, zweite Tabelle) | positive/negative Werte im Übersichts-Grid | 5 / 3 |
| `ViewCalculationOverview` (`CalculationOverviewTone`) | Abweichung / Hinweis / in Ordnung | 3 / 2 / 5 |
| `ApiSettingsForm::revalidate()` (seit 14.12.2026) | Statuszeile und Fehler-Rahmen der Vorlage | 5 / 3 |

#### Ist-Zustand: feste Farben im Code

Stand 14.12.2026, aus den Quellen unter `app/forms` und `app/widgets`
gesucht (bei der Umsetzung noch einmal über das ganze Repository suchen):

| Stelle | Zweck | Farbe |
| --- | --- | --- |
| `ViewShareEdit` (Summe Gewinn/Verlust) | negativ / positiv | `red` / `green` |
| `ViewShareEdit` (`m_updateHint`), `ViewShareDetails` (Warnzeile) | Warnung | `Qt::red` über die Palette |
| `DataSourceEditor` (Schlüssel-Stand "fehlt") | Fehler | `Qt::red` über die Palette |
| `DocumentPreviewPanel` ("nicht gefunden") | Fehler | #ff4444 (alter Dark-Theme-Wert) |
| `ViewShareSplitEdit` (`kPriceJumpAdoptedColor`/`ManualColor`) | Ergebnis übernommen / von Hand | #388e3c / #d32f2f |
| Endbetrag-Felder in `ViewBuyEdit`, `ViewSaleEdit`, `ViewDividendEdit`, `ViewBrokerageEdit`, `ViewShareAdd` | Summe in Ordnung / nicht | Hintergrund #d4edda mit Text #155724 bzw. #f8d7da mit #721c24 |
| `ViewBuyEdit`, `ViewSaleEdit` | Hinweis (orange) | #C77400 |
| `ViewSaleEdit` | Hinweis (dunkelgelb) / ausgegraut | #856404 / #888888 |
| `ApiSettingsForm` (Hinweis, "noch nicht unterstützt"), `ViewShareAdd`/`ViewShareEdit` (Beschriftung "API-Schlüssel:") | gedämpfter Text | `gray` |
| `BackupSettingsForm`, `TraySettingsForm` | gedämpfter Hinweis (kursiv) | #a0a0a0 |
| `PortfolioChartTypes.h` | Chart-Kurven Gewinn/Verlust, Null-Linie, weitere Kurven | feste `QColor`-Konstanten |

Nicht betroffen, weil keine Bedeutungsfarben: `GridStyle` (Auswahlfarben
#1c3f8f/#ffd400) und die weißen Hintergründe der PDF-Vorschau.

#### Probleme

- Die Gruppe heißt "Log-Level-Farben". Dass sie auch das Übersichts-Grid,
  die Berechnungsübersicht und den Dialog "API-Einstellungen" färbt, sieht
  man im Einstellungsdialog nicht.
- Abfrage über Nummern (`logColorAt(3)`, `logColorAt(5)`): die Bedeutung
  steht nicht im Code, ein Zahlendreher fällt nicht auf.
- Widersprüchliche Grundsätze: `ViewShareSplitEdit` nimmt bewusst eigene
  Konstanten mit den Standardwerten, weil die Log-Farben frei änderbar sind
  und das Ergebnisfeld "mit dem Log-Fenster nichts zu tun hat". Grid,
  Berechnungsübersicht und jetzt der Dialog "API-Einstellungen" hängen
  dagegen an den Log-Farben.
- Dieselbe Bedeutung hat verschiedene Farben: "negativ" ist im Grid #d32f2f
  (änderbar), im Bearbeiten-Dialog `red`; "Fehler" ist mal #d32f2f, mal
  `Qt::red`, mal #ff4444.
- Die festen hellen Hintergründe der Endbetrag-Felder (#d4edda/#f8d7da)
  stammen aus einem hellen Farbschema und sind nicht auf das dunkle Theme
  abgestimmt.

#### Lösungsidee

Benannte Zugriffe statt Nummern, an einer Stelle definiert, zum Beispiel in
`AppSettings` oder als kleiner Header-Helfer `UiColors` (analog
`GridStyle`/`UiConstants`):

- `positiveColor()` / `negativeColor()`: Werte im Grid, Gewinn/Verlust,
  Chart-Kurven
- `okColor()` / `errorColor()` / `warningColor()`: Status- und
  Fehlermeldungen in Dialogen
- `mutedColor()`: gedämpfte Beschriftungen und Hinweise
- gegebenenfalls ein Paar für die Endbetrag-Felder (Hintergrund und Text)

Danach alle Stellen aus den beiden Tabellen schrittweise umstellen. Die
festen Werte verschwinden, `logColorAt()` bleibt nur noch fürs Status-Log.

#### Offene Fragen vor der Umsetzung

1. Grundsatz: Sollen die Anzeigefarben weiter an den Log-Level-Farben
   hängen (dann einstellbar, aber unter falschem Namen), eigene Einträge in
   den Einstellungen bekommen (eigene Gruppe, z. B. "Anzeigefarben") oder
   feste Werte im Code sein (nur zentral, nicht einstellbar)?
2. Falls einstellbar: in welchem Dialog, und mit welchen Standardwerten?
   Vorschlag: die heutigen Log-Standardwerte (#388e3c, #d32f2f, #b36b00),
   weil sie laut AppSettings.h auf hellem und dunklem Hintergrund lesbar sind.
3. Umfang: Gehören die Chart-Farben und die Endbetrag-Felder mit dazu, oder
   zunächst nur Text-Farben?
4. Was passiert mit `ViewShareSplitEdit`: auf die neuen benannten Farben
   umstellen (dann gibt es keinen Sonderweg mehr)?
5. Theme: Sollen die Endbetrag-Felder dunkle Varianten bekommen?

Umsetzung als `Refactor:`-Commit mit PATCH-Sprung; sichtbare Änderungen
gibt es nur dort, wo heute abweichende Farben stehen (`red`/`green`,
#ff4444, `Qt::red`). Tests: die Formular-Tests, die heute auf
`logColorAt(...)` bzw. feste Farben prüfen, auf die benannten Zugriffe
umstellen.

### Komplette Depotbewertung: Herleitung in aufklappbaren Gruppen (offen, 24.11.2026)

Nachgetragen am 13.12.2026 aus dem Chat vom 24.11.2026; das Thema stand bis
dahin nur dort und im Claude-Dokument "spm-qt: Eine Rechnung für alles
Angezeigte" (Projekt-Notizen), das die Entscheidungen ausführlich enthält.

Ziel (Nessie, 24.11.2026): Im Dialog der Aktiendetails soll der Tab
"Komplette Depotbewertung" unter den drei Kästen aufklappbare
Herleitungsgruppen bekommen, im Stil des Tabs "Depot- vs. Marktwert"
(`CollapsibleSection`), damit sich jeder angezeigte Wert nachvollziehen
lässt. Eine kompakte "Aufschlüsselung" hat Nessie als zu dünn verworfen.
Geplante Gruppen je Kastenwert: Anteile und Bestandswert, Alle Einzahlungen,
Verkäufe, Dividenden, Einzahlungen (Bestand), Gewinn/Verlust, Vortag. Im
Marktwert-Modus gelten dieselben Gruppen nach den Marktwert-Regeln; die
Gruppe "Dividenden" entfällt dort.

Grundsatz: eine Rechnung für Kasten und Herleitung. `ShareCalculator`
bekommt dafür ein optionales Protokoll; ist es gesetzt, schreibt der Rechner
in denselben Schleifen je Beleg die Zahlen mit, die er addiert. So ist die
Summe der Zeilen einer Gruppe immer der Wert im Kasten. Ohne Protokoll
(Tabellen, Charts, Footer) läuft alles wie bisher.

Schritte (Schnitt vom 30.12.2026, ersetzt den vom 24.11.2026), je ein
Commit:

1. `Bugfix:` "Kosten gesamt" abzüglich Rabatt (1.42.2, umgesetzt
   30.12.2026, siehe "Kosten einer Aktie" bei den Rechenregeln).
2. `Refactor:` ein zentraler Helfer liest die Zuordnung der Kosteneinträge
   (1.42.3, umgesetzt 30.12.2026, siehe "Zuordnung der Kosteneinträge" bei
   den Rechenregeln).
3. `Refactor:` `ShareCalculator::compute()` bekommt den optionalen
   Protokoll-Parameter (1.42.4, umgesetzt 30.12.2026, siehe
   "ShareCalculator").
4. `Feature:` die aufklappbaren Gruppen (1.43.0).

Database, Logger und Parser bleiben dabei unverändert.

Entscheidungen (24.11.2026):

- Je Kauf gibt es nur einen Kosteneintrag (Nessies Bestätigung).
- Variante a: Der Rechner lädt Dividenden und Kosteneinträge als Liste und
  summiert selbst, statt SQL-Summen zu verwenden. Prüfung per `diff` des
  Berechnungsberichts vorher/nachher, eine Abweichung wird im Commit
  benannt. Gehört zu Schritt 3.
- Ohne Widerspruch angenommen: Das Protokoll speichert die gerundeten
  Einzelwerte, so dass die Summe der Zeilen ohne Cent-Differenz den Wert
  der Kopfzeile ergibt.

Entscheidungen (Nessie, 30.12.2026):

- Der zentrale Helfer kommt, für Käufe, Verkäufe und den Depotwert-Chart.
  Die Zuordnung selbst entsteht wie bisher beim Speichern; der Helfer liest
  sie an einer Stelle aus, so dass eine Anpassung alle Lesestellen zugleich
  trifft. Jeder Eintrag gehört genau zu einem Kauf, zu einem Verkauf oder
  ist freistehend.
- Regel dafür: Der Kosteneintrag bestimmt, wozu er gehört. "Aktie
  editieren" ist mit umgestellt.
- Die Kosten einer Aktie sind Gebühren minus Rabatt (Schritt 1).
- Zusätzliche Gruppe "Kosten": je Eintrag Datum, Art (Kauf, Verkauf,
  freistehend), Gebühr, Rabatt, netto und "Fließt ein in" (Alle
  Einzahlungen bzw. Verkäufe); in der Kopfzeile netto. Freistehende Kosten
  erscheinen auch in der Gruppe "Alle Einzahlungen" als eigene Zeile, weil
  sie dort mitzählen.

Prüfung von Nessies Datenbank (30.12.2026): 444 Kosteneinträge, davon 404 zu
Käufen, 40 zu Verkäufen, keiner freistehend, keiner mit Kauf und Verkauf
zugleich. Kein Verkauf ist nur einseitig verknüpft, kein Kauf hat mehrere
Einträge, keine Dividende von 0 trägt Steuern. Schritt 2 ändert bei diesen
Daten also keinen Wert.

Beim Entwurf von Schritt 4 zu beachten:

- Das Protokoll liegt in `ShareCalculationTrace`;
  `IModelShareDetails::computeShareValues()` muss es noch durchreichen.
- Eine Dividende von 0 mit Steuern zählt seit v1.42.4 überall als 0 (Regel in
  `DividendObject`; die SQL-Summe zog vorher die Steuern ab). In Nessies
  Datenbank kommt der Fall nicht vor, Vorabpauschalen werden bewusst nicht
  erfasst.
- Die Gruppen zeigen Stückzahlen mit fünf Nachkommastellen (seit v1.41.0)
  und den Stand des Kurses, weil seit v1.42.1 ein älterer Kurs stehen
  bleiben kann.
- Vor Schritt 4 noch zu klären: ob alle Gruppen beim Öffnen zugeklappt sind.

### Kürzel je API statt je Verwendung (ruht, 12.12.2026)

Mögliche Erweiterung zu den API-URL-Vorlagen (Nessies Wunsch 12.12.2026):
statt je einem Kürzel für Kurs und Tageswerte eine eigene Tabelle mit einem
Kürzel je Aktie und Quelle. Beim Wechsel der Quelle erscheint dann sofort
das gespeicherte Kürzel dieser Quelle; schnelles Ausprobieren eines anderen
Anbieters kostet keine Neueingabe. Zurückgestellt, weil neue Tabelle,
Repository und Tests mehr Aufwand sind und beim Ziel "eine Quelle für
alles" kaum Nutzen bringen.

### OnVista ganz entfernen (ruht, 12.12.2026)

OnVista sperrt seit Dezember 2026 die Tageswerte; der Kurs lief am
06.12.2026 noch. Die API-URL-Vorlagen beziehen OnVista deshalb nicht ein
(Entscheidung 12.12.2026). Sobald keine Aktie mehr OnVista als Quelle
nutzt, fliegt OnVista als eigener `Refactor:` heraus: Quelle in
`ShareApiSource.h`, Parser-Typen und JSON-Objekte, `API/KeyOnVista` in
`AppSettings` (derzeit gelesen und geschrieben, aber in keinem Menü
erreichbar). Der Zahlenwert `ApiOnVista` = 1 in der Datenbank bleibt
reserviert. Mitzulösen: Regex-Aktien holen ihren Kurs heute über den
OnVista-Zweig (`ShareApiSource::sourceFor()`, bisheriges Verhalten).

### EODHD auch für den aktuellen Kurs (ruht, 11.12.2026, zurückgestellt 29.12.2026)

Seit v1.33.0 liefert EODHD die Tageswerte (siehe "Datenquellen und
API-Schlüssel" bei den MainWindow-Details), der aktuelle Kurs kommt weiter
von Yahoo. Geplant war, auch den Kurs auf EODHD umzustellen, damit es nur
noch eine Quelle gibt (Entscheidung 11.12.2026).

Zurückgestellt (Nessie, 29.12.2026): Eine Umstellung ist nur sinnvoll, wenn
alle Papiere darüber laufen können. EODHD liefert für Fonds keinen aktuellen
Kurs, Yahoo liefert bei Nessie den Kurs aller Papiere. Den letzten Tageswert
als Kurs eines Fonds zu nehmen, ist abgelehnt, weil er kein aktueller
Marktwert ist. Aktien und ETFs würden bei EODHD zudem zwei statt einen
Abruf je Lauf kosten.

Wieder aufgreifen, wenn Yahoo ausfällt oder einzelne Papiere nicht mehr
liefert, oder wenn EODHD auch für Fonds einen aktuellen Kurs liefert.

Aus der Analyse umgesetzt ist nur der Schutz bei Fremdwährung, fehlender
Währung und fehlendem Preis (v1.42.1, siehe "Schutz beim aktuellen Kurs").
Er gilt für alle Kurs-Quellen und bleibt unabhängig von EODHD nötig.

Befunde aus Nessies Testabrufen von `/api/real-time/` im Free-Tarif
(29.12.2026):

| Kürzel | Antwort | Folge |
| --- | --- | --- |
| `SAP.XETRA` (Aktie) | `close` 192.78 von 16:16 Uhr MEZ, dazu `previousClose` | verwendbar |
| `EUNL.XETRA` (ETF) | `close` 132.43 von 16:24 Uhr MEZ, dazu `previousClose` | verwendbar |
| `LU0114760746.EUFUND` (Fonds) | alle Kursfelder und `timestamp` als Text "NA", nur `previousClose` 26.55 (ohne Datum) | kein aktueller Kurs; "NA" darf nie als 0 gelesen werden |
| `EURUSD.FOREX` | `close` 1.0675777196884155, USD je 1 EUR | gleiche Richtung wie `fx_rates`; ungerundet lesen |

Keine der Antworten nennt eine Währung. Ein Abruf kostet laut
EODHD-Dokumentation einen API-Abruf je Kürzel, auch wenn mehrere Kürzel in
einer Anfrage stehen.

Für eine spätere Umsetzung schon festgelegt (Nessie, 29.12.2026):

- Kurse in Fremdwährung werden dann umgerechnet; abgelehnt wird nur noch,
  was sich nicht umrechnen lässt.
- Der Devisenkurs kommt aktuell von EODHD (`EUR<WÄHRUNG>.FOREX`, ein Abruf je
  Währung und Lauf). Rückfall ist der letzte Kurs aus `fx_rates`, höchstens
  fünf Kalendertage alt, mit Warnung. Ersetzt die frühere Planung mit dem
  Devisenkurs von Yahoo (`EUR<WÄHRUNG>=X`).
- Im Kurs-Feld der Aktien-Dialoge gibt es für EODHD dieselbe
  Ticker-Auswahlliste wie bei den Tageswerten. Die Währung kommt aus der
  Ticker-Liste (`share_tickers.currency`); unbekannt ist ein Fehler, nie EUR.

Umfang: Parser-Typ `EodhdRealTime`, `supportsMarketPrice` in
`ShareApiSource.h` auf `true`, Prüfung auf fehlenden API-Schlüssel auch im
Kurs-Schritt von `startRefreshForShare()` (heute nur bei den Tageswerten),
"ApiEodhd" in den Kurs-Listen der beiden Dialoge, Standard-Kurs-Vorlage
`https://eodhd.com/api/real-time/{KUERZEL}?fmt=json` in
`ShareApiUrl::defaultTemplate()` (damit im Dialog "API-Einstellungen"
bearbeitbar), Umrechnung, Tests.

### marketstack als weitere Tageswerte-Quelle (ruht, 11.12.2026)

Im Vergleich vom 07.12. bis 11.12.2026 zweiter Kandidat neben EODHD
(Basic-Tarif günstiger, 10.000 Abrufe im Monat, bis 10 Jahre Historie).
Zurückgestellt, weil die Fonds-Abdeckung nicht belegt ist und ein Abruf
höchstens 1.000 Tage liefert. Die echten Antworten (Aktie und ETF,
11.12.2026) sind bekannt: Objekt mit `pagination` und `data`, neueste Tage
zuerst, Datum mit Uhrzeit (`2026-12-10T00:00:00+0000`), Key als URL-Parameter
`access_key`. Kürzel unterscheiden sich von EODHD (`MSF.DE`, `EUNL.F`).

Wieder aufgreifen, wenn EODHD nicht trägt. Der Parser kann den Key seit 1.1.0
bereits als URL-Parameter senden; nötig wären ein eigener JSON-Typ mit
Umsortierung und eine Behandlung abgeschnittener Antworten.

### Gemeinsame Bibliothek für die app-Quellen der Testziele (Teil B, zurückgestellt 15.11.2026)

Rest aus "Laufzeit der Build-Pipeline verkürzen" (siehe "Erledigt /
Archiv"); in der Laufzeitanalyse vom 26.10.2026 als Maßnahme 6 geführt.
Jedes Testziel übersetzt die `app/`-Quellen, die es braucht,
selbst: unter Linux sind 693 der 837 Übersetzungen solche Quellen, z. B.
`BuyObject.cpp` 26-mal; `tst_mainwindow` und `tst_backupform` übersetzen
je über 80 Dateien. In der Pipeline fängt ccache das seit Teil A
weitgehend ab, im lokalen Build nicht. Eine gemeinsame (statische)
Bibliothek für diese Quellen würde sie nur einmal übersetzen und damit
vor allem den lokalen Build verkürzen.

Größerer Umbau der CMake-Struktur der Tests (siehe "Build-Struktur
(CMake)"), daher eigener Entwurf mit Entscheidungspunkten und eigener
Commit.

Zurückgestellt am 15.11.2026 (Nessies Entscheidung): Ein längerer lokaler
Build ist akzeptabel, und in der Pipeline fängt ccache die Wiederholungen
bei warmem Cache ab. Der Entwurf für eine spätere Umsetzung liegt als
Claude Doc "Entwurf: Gemeinsame Bibliothek für die Testziele (Teil B)" vor:
Ist-Zahlen vom 15.11.2026, Nachteile, Zuschnitt in zwei Stufen (AppCore aus
models, repositories, utils, config und core; optional AppForms) und fünf
Entscheidungspunkte. Die Zahlen sind vor einer Umsetzung neu zu erheben.

@note Beim Entwurf aufgefallen: `CalculationReport.cpp` in `app/utils`
bindet `forms/PortfolioChartForm/ModelPortfolioChart.h` ein, also eine
Abhängigkeit von utils auf forms. Sie stört heute nicht, muss aber vor
einer gemeinsamen Bibliothek aufgelöst oder bewusst hingenommen werden
(Entscheidungspunkt 2 im Entwurf).

Wieder aufgreifen, wenn der lokale Build stört, viele neue Testziele
hinzukommen oder die Pipeline oft mit leerem Cache läuft.

### Breite Belegkennungen gewinnen gegen den Dialog-Fallback (offen, 02.09.2026)

Aufgefallen beim Zuschnitt der Feldschlüssel-Gegenprüfung, beim Nachgehen
der Frage, wer Kostenbelege einliest (siehe "Feldschlüssel-Tabellen sind an
keiner Stelle geprüft" unter "Erledigt / Archiv"). `DocumentClassifier`
prüft die vier Kennungen in fester Reihenfolge — Kauf, Verkauf, Dividende,
Kosten — und die erste, die trifft, gewinnt. Die Ausweichregel "der Benutzer
hat den Verkaufsdialog geöffnet, also nimm `Sale` an" greift nur, wenn
ÜBERHAUPT KEINE Kennung trifft. Eine breite Kennung schlägt den Fallback also, statt von ihm
korrigiert zu werden.

Bei DKB und ING ist das unkritisch: ihr `BrokerageIdentifier` lautet
`(Ges. Kosten)` und wird zuletzt geprüft, ein Kauf- oder Verkaufsbeleg trifft
schon vorher. Bei Cortal Consors nicht:

| Kennung | Muster |
| --- | --- |
| `BuyIdentifier` | `(ORDERABRECHNUNG\s+KAUF)` |
| `SaleIdentifier` | leer — identifiziert seit dem 21.08.2026 nichts |
| `DividendIdentifier` | `(Dividendengutschrift)` |
| `BrokerageIdentifier` | `(Kosten)` |

Ein Consors-Verkaufsbeleg läuft an Kauf und Dividende vorbei und bleibt bei
`(Kosten)` hängen — einem einzelnen Wort, das auf praktisch jeder
Wertpapierabrechnung steht. Im Verkaufsdialog ausgewählt, würde er mit dem
Kostenregelsatz ausgewertet, der weder Depotnummer noch Ordernummer,
Stückzahl oder Preis kennt: "Analyse fehlgeschlagen — 0/5 Pflicht".

Heute schadet das nichts, weil Consors ohnehin keinen
`<Document Type="Sale">`-Block hat und der Beleg so oder so nicht lesbar wäre.
Sichtbar ist nur die irreführende Meldung der Direkten Dokumentenerfassung:
sie nennt "Kosten wird nicht unterstützt", obwohl es um einen Verkauf geht.

@note Bewusst nicht nachgeschärft (Nessie, 02.09.2026), sondern als TODO
notiert. Zu tun wäre, Consors' `BrokerageIdentifier` auf `(Ges. Kosten)` zu
ziehen wie bei den anderen beiden Banken, oder auf eine Formulierung, die nur
auf einer echten Kostenabrechnung steht. Das gehört an einem echten Beleg
geprüft, nicht am Muster geraten. Fällig spätestens, wenn Consors-Verkäufe
konfiguriert werden: dann kämen Verkaufsregelsatz und `SaleIdentifier` hinzu,
und die Falle wäre entschärft — aber nur, solange die Verkaufskennung
tatsächlich vor der Kostenkennung trifft. Die heute leere Verkaufskennung
verdeckt genau diesen Zusammenhang.

Seit dem 12.09.2026 ist der Zustand wenigstens gegen Verschlimmerung
gesichert: `test_documentType_everyIdentifierClassifiesAsItsOwnType` in
`tst_documentsxml` baut aus jeder Kennung der ausgelieferten Datei eine
wörtliche Textprobe und verlangt, dass die Einstufung genau ihre eigene
Belegart liefert. Das fängt Reihenfolge, Breite und Groß-/Kleinschreibung ab —
insbesondere ein späteres `IgnoreCase` auf INGs `BuyIdentifier`, das sonst
jeden Verkaufsbeleg zum Kauf machte. Die Frage, welche Wörter auf einem echten
Beleg tatsächlich stehen, bleibt davon unberührt; der Punkt bleibt offen.

@note Dasselbe Muster steckt in ING: `BuyIdentifier` ist schlicht `(Kauf)`.
Steht auf einem ING-Verkaufsbeleg irgendwo "Kauf" mit grossem K, gewinnt die
Kaufkennung gegen die Verkaufskennung. Ob das vorkommt, lässt sich nur an
echten Belegen feststellen.

### Consors-Themen (offen, aktuell ohne Priorität)

Nessie handelt derzeit nicht mehr über Cortal Consors. Die folgenden Punkte
bleiben festgehalten, damit sie nicht verlorengehen, sind aber **bewusst
zurückgestellt** — sie treten nur bei Consors-Belegen auf und haben deshalb
keine praktische Dringlichkeit. Wer sie später aufgreift, braucht dazu in
jedem Fall echte, ungeschwärzte Consors-Belege; ohne die ist keiner der
Punkte sinnvoll zu prüfen.

**1. Ex-Tag ist bei Consors nicht auslesbar.** Der Beleg nennt nur
"Schlusstag" und "Valuta". Warum daraus kein Ex-Tag abgeleitet wird und
warum stattdessen ein Hinweis am Feld erscheint, steht ausführlich unter
"Nachtrag Cortal Consors (21.08.2026)". Das ist kein Fehler, sondern eine
getroffene Entscheidung — der Punkt steht hier nur, damit die Einschränkung
auffindbar bleibt: bei Consors muss der Ex-Tag von Hand nachgetragen werden.
Erst ein Beleg, der den Ex-Tag ausdrücklich benennt, würde das ändern.

**2. Der `Wkn`-Ausdruck ist unspezifisch.** `  ((?:[A-Za-z0-9]{6,6}))  `
trifft im Testbeleg an 25 Stellen; die echte WKN lag auf dem vorliegenden
Screenshot im geschwärzten Bereich, ein Ersatz wäre ungeprüft geraten.
Symptom im Betrieb wäre der Abbruch mit "Das gewählte Dokument gehört nicht
zur aktuell geöffneten Aktie", weil `populateFromResult()` die geparste WKN
gegen die geöffnete Aktie prüft. Erschwerend: der Consors-Dividendenblock
führt keinen `Isin`-Ausdruck, der einen Fehlgriff auffangen könnte.

**3. Bereits erfasste Consors-Dividenden koennen den falschen Zahltag
tragen** — GEGENGEPRUEFT AM 26.08.2026, kein Befund. Bis zum 21.08.2026 stand
`Date` auf "das erste Datum im Text" und lieferte damit den Schlusstag statt
der Valuta; alles, was davor aus einem Consors-Beleg uebernommen wurde, haette
den Stichtag als Auszahlungsdatum tragen koennen. Meist sind das wenige Tage
Unterschied und folgenlos; liegt der Jahreswechsel dazwischen, landet die
Ausschuettung im falschen Steuerjahr. Nessie hat die erfassten
Consors-Dividenden gegen die Belege gehalten — die Daten stimmen. Der Punkt
bleibt als Begruendungsdokument stehen, ist aber erledigt.

**4. Consors-Kostenbelege sind ungeprueft** — der einzige Punkt dieser Liste,
der nach dem 26.08.2026 sachlich offen bleibt. Sie waren vom selben Fehler
betroffen wie die Dividenden (leere `SaleIdentifier`-Regel, siehe "Leere
Kennungen schlucken jedes Dokument") und wurden vor dem Bugfix gar nicht
gelesen. Dass sie es jetzt tun, ist plausibel, aber nicht nachgewiesen — es
lag und liegt kein Consors-Kostenbeleg vor. Nessies Feldtest vom 26.08.2026
umfasste nur die Belegarten, die ihm tatsaechlich vorliegen; die Kostenbelege
waren nicht darunter und konnten es nicht sein.

@note Die Depoterkennung war bei Consors ebenfalls bruechig — ohne
Doppelpunkt gewann die DKB. Am 25.08.2026 behoben; die Darstellung steht
unter "Erledigt / Archiv", "Bankerkennung: Mehrdeutigkeit ueber die
Depotnummer". Sie stand nie hier, weil die Ursache allgemein war und nicht an
Consors hing.

@note Punkt 4 hat sich durch den Bugfix vom 25.08.2026 nicht erledigt, und
auch der Feldtest vom 26.08.2026 hat ihn nicht beantwortet: die Erkennung
findet inzwischen nachweislich den Consors-Regelsatz, aber ob dessen
`Brokerage`-Regeln auf einem echten Kostenbeleg greifen, ist damit nicht
gezeigt. Das laesst sich ohne ein Exemplar auch nicht zeigen — die
Zuordnung ist die Vorbedingung der Feldpruefung, nicht ihr Ersatz.

### Berechnungsbericht: CSV-Export und dauerhafter Menüeintrag (zurückgestellt, 23.10.2026)

Aus Nessies Vorgaben zum Berechnungsbericht (siehe "Berechnungsbericht"),
dort nur als Randbemerkung festgehalten:

1. Der Bericht erscheint nur als Text (`.txt`); CSV kann bei Bedarf folgen.
2. Der Menüeintrag Hilfe → "Berechnungsbericht speichern…" liegt weiterhin
   hinter `Debug/ShowDiagnostics`. Seit v1.28.0 ist der Bericht ohne
   Debug-Schalter über den Knopf "Bericht speichern…" im Tab "Depot- vs.
   Marktwert" erreichbar; ein dauerhafter Menüeintrag wäre damit nur noch
   ein zweiter Weg zum selben Ziel.

Kein Anlass absehbar; erst aufgreifen, wenn eine Auswertung in einer
Tabellenkalkulation gebraucht wird.

### Kennzahl Gewinn seit Kauf auf Netto-Kapital (offen, 09.11.2026)

Anlass: Nessie hat die Werte einer Aktie (im Bericht v1.30.0 "Aktie 3")
mit einem anderen Depot-Programm verglichen. Dort stehen 11.590,35 € und
209,91 % "seit Kauf", bei uns beim selben Kurs je nach Sicht zwischen
10.926,54 € und 11.851,98 €, mit 188,41 % bis 189,85 % ("Aktuell") oder
27,70 % bis 30,17 % ("Komplett").

Ergebnis der Analyse: Unsere Berechnung ist richtig, jeder Wert des anderen
Programms lässt sich auf den Cent aus unseren Daten nachrechnen. Der Betrag
"seit Kauf" ist unser "Marktwert: Komplette Entwicklung" minus alle
Orderkosten, also eine Mischung aus Marktwert (keine Steuern) und Depotwert
(alle Kosten). Der große Unterschied beim Prozentwert kommt allein von der
Basis: Das andere Programm teilt durch das noch gebundene Netto-Kapital
(Käufe minus Verkäufe plus Kosten), wir teilen durch die Einzahlung der
gehaltenen Stücke ("Aktuell") oder aller Käufe ("Komplett").

Offen ist, ob wir diese Sicht zusätzlich anbieten:

1. Vorfrage, nur am Beleg zu klären: Beim Verkauf vom 27.02.2020 führen wir
   31,37 € Kosten (23,06 € Provision, 5,81 € Makler, 2,50 € Börse), das
   andere Programm nur die 23,06 € Provision. Welcher Betrag stimmt laut
   Abrechnung? Stimmen unsere 31,37 €, ist bei uns nichts zu tun.
2. Kommt eine Kennzahl "Gewinn seit Kauf (Netto-Kapital)"? Betrag wie
   "Marktwert: Komplette Entwicklung" minus alle Kosten, Prozent auf Käufe
   minus Verkäufe plus Kosten. Mögliche Orte: eine Spalte im Tab "Kompletter
   Depotwert", eine Zeile im Tab "Depot- vs. Marktwert" und im
   Berechnungsbericht.
3. Falls ja: Rechnet sie wie das andere Programm ohne Steuern und
   Dividenden oder wie unser Depotwert mit?
4. Falls ja: Was zeigt der Prozentwert, wenn das Netto-Kapital nahe null
   oder negativ ist (mehr verkauft als investiert)? Dann ist ein Prozentwert
   nicht sinnvoll.

@note Die vollständigen Rechenwege, die Überleitung auf den Cent und der
Vergleich der Charts stehen im Claude Doc "Analyse: Gewinnberechnung
anderes Tool vs. SharePortfolioManager" (09.11.2026). Er dient nur als
Nachschlagewerk; die offenen Fragen werden ausschließlich hier geführt.

### Parsing von Split-Mitteilungen der Banken prüfen (08.08.2026)

Seit Phase 3a kann einem Split ein Beleg zugeordnet werden, ausgewertet wird er
aber nicht. Beim Entwurf war ich davon ausgegangen, dass es zu einem Split gar
keinen Beleg gibt; Nessies Einwand am 08.08.2026: seine Banken verschicken sehr
wohl Mitteilungen über anstehende Kapitalmassnahmen.

Ob sich eine Parse-Pipeline lohnt, lässt sich ohne echte Beispieldokumente nicht
entscheiden. Offen sind mindestens:

- **Welche Felder?** Ex-Tag und Verhältnis sind das Minimum. Die eingebuchte
  Stückzahl wäre als Gegenprobe wertvoll — sie erlaubte, das erfasste Verhältnis
  gegen den tatsächlichen Depotbestand zu prüfen.
- **Wie stabil ist die Formulierung?** "20:1", "im Verhältnis 1:20", "je 1 alte
  Aktie 19 zusätzliche" meinen dasselbe und lesen sich völlig verschieden. Bei
  Kauf- und Verkaufsabrechnungen half die feste Tabellenstruktur; eine
  Kapitalmassnahmen-Mitteilung ist eher Fliesstext.
- **Eigener `DocumentType::Split` in `Documents.xml`?** Das hiesse je Bank eine
  weitere Konfigurationssektion pflegen — für ein Ereignis, das je Aktie alle
  paar Jahre einmal vorkommt.
- **Lohnt die Erkennung per Drag+Drop?** `MainWindow::handleDroppedDocument()`
  müsste den neuen Typ mitbehandeln und `ViewShareSplitEdit` öffnen.

Nächster Schritt: zwei, drei reale Split-Mitteilungen sammeln und daran prüfen,
ob die Felder überhaupt zuverlässig zu treffen sind. Da der Dokumentpfad seit
Phase 3a gespeichert wird, sammeln sich die Belege dafür ohnehin an.

---

### Spin-offs und Kapitalmaßnahmen mit Barkomponente nicht abgedeckt (07.08.2026)

Bewusst aus "Aktiensplits werden nicht behandelt" ausgeklammert (Nessies
Entscheidung 07.08.2026, Punkt 4 dort): Spin-offs (ein Teil der Position
wird zu einer neuen, eigenständigen Aktie) und Kapitalmaßnahmen mit
Barkomponente sind fachlich keine reine Stückelungsänderung — anders als
beim Split ist der Wert dabei NICHT invariant, `ShareSplitAdjuster`s
Grundannahme (Stückzahl × Preis bleibt gleich) trifft nicht zu. Eigenes
Feature, falls der Fall in einem realen Depot auftritt.

### Übersetzung ist vollständig offen (07.08.2026)

Die Oberfläche ist durchgängig deutsch. Alle Benutzertexte stehen zwar
korrekt in `tr()` und werden von `qt_add_translations()` erfasst, aber
übersetzt wurde bisher nichts: `translations/spm_de.ts` und
`translations/spm_en.ts` sind unbearbeitet, `spm_en.ts` enthält also keine
einzige englische Zeichenkette.

Praktische Folge: ein Start mit englischem Systemgebietsschema zeigt trotzdem
die deutschen Quelltexte, weil Qt bei fehlender Übersetzung auf den
`tr()`-Ausgangstext zurückfällt. Es sieht damit nicht kaputt aus, sondern
schlicht unübersetzt — der Zustand fällt beim Entwickeln deshalb nie auf.

Zu klären wäre zuerst, ob Englisch überhaupt ein Ziel ist. Falls ja, kommen
zwei Punkte hinzu, die heute nirgends geregelt sind: die Zahlen- und
Datumsformatierung hängt an `QLocale::setDefault(QLocale::German)` in
`main.cpp` und im Test-`main()` und müsste dann mitziehen (siehe auch
"Konfigurierbare Locale für Zahlenformat"), und die `.ts`-Dateien müssten in
den regulären Commit-Rhythmus aufgenommen werden, statt nur beim Bauen
erzeugt zu werden.

### Aktien ohne verfügbare Tageswert-Quelle dauerhaft ausnehmen (07.08.2026)

Seit "Tageswert-Historie bei Bestand > 0 erzwingen" (siehe "Erledigt /
Archiv") meldet `MainWindow::warnAboutSharesWithoutDailyValues()` bei jedem
Start alle Aktien mit Bestand, die keine Tageswerte abrufen.

Für ein Papier, zu dem es gar keine Tageswert-Quelle gibt — ein delistetes
etwa, oder eines, das die konfigurierte Quelle schlicht nicht führt — ist
diese Meldung nicht abstellbar, weil der Nutzer den beanstandeten Zustand
nicht beheben kann. Der einzige Ausweg wäre der Verkauf.

Wiederkehrende Meldungen, gegen die sich nichts tun lässt, werden
erfahrungsgemäß pauschal weggeklickt. Damit verliert die Meldung ihre Wirkung
auch für die Fälle, in denen sie berechtigt ist — das ist der eigentliche
Schaden, nicht die Unbequemlichkeit.

Lösungsrichtung: ein Kennzeichen an der Aktie ("keine Tageswert-Quelle
verfügbar"), das sie aus der Meldung herausnimmt und zugleich als bewusste
Entscheidung dokumentiert. Die Aktie bliebe weiterhin aus dem Depotwert-Chart
ausgeschlossen — daran ändert das Kennzeichen nichts, es macht die Lücke nur
gewollt statt versehentlich. Zu klären wäre, ob der Chart solche Positionen
dann sichtbar ausweisen sollte, damit die Kurve nicht unbemerkt zu niedrig
liegt.

@note Noch nicht belegt, dass der Fall in einem realen Depot überhaupt
auftritt (Nessie, 07.08.2026). Erst umsetzen, wenn er auftritt — vorher wäre
es Aufwand für ein hypothetisches Problem.

### Manuelles Theme (Hell/Dunkel) erzwingbar machen (Backlog-Idee, nicht priorisiert, 24.07.2026)

Im Zuge des Bugfixes "Log-Meldungsfarben theme-neutral" (siehe Erledigt/
Archiv weiter unten) kam die Frage auf, ob sich ein Dark Theme künftig
*manuell* in der App aktivieren lassen sollte — unabhängig von der
automatischen System-Theme-Erkennung, die im Linux-AppImage mangels
Platform-Theme-Plugin nicht funktioniert (siehe dort für die genaue
Ursache).

Der entscheidende Unterschied zur (fehlschlagenden) automatischen Erkennung:
ein manuell erzwungenes Theme über `QStyleFactory::create("Fusion")` +
eine fest definierte `QPalette` läuft komplett innerhalb von Qt selbst,
ohne jede Abfrage ans Betriebssystem oder ein externes Plugin — würde also
auch im AppImage zuverlässig funktionieren, wo die automatische Erkennung
versagt.

Mögliche Umsetzung, grob skizziert:
- Neue `AppSettings`-Einstellung, z. B. `theme()` mit Werten "System"
  (aktuelles Verhalten, unverändert) / "Hell" / "Dunkel".
- Bei "Hell"/"Dunkel" wird beim Start `QApplication::setStyle("Fusion")`
  + eine passende `QPalette` gesetzt.
- Ein Theme-Wechsel würde vermutlich einen Neustart der App erfordern —
  Qt-Stile lassen sich zwar zur Laufzeit umschalten, aber nicht alle
  Widgets aktualisieren sich dabei zuverlässig live.

Zu bedenken: `IconProvider` kennt aktuell nur ein einziges Icon-Set
(`default`), das nicht hell/dunkel-optimiert ist — ein erzwungenes Dark
Theme würde also nur Fenster-Hintergründe/Widgets betreffen, nicht die
Icons selbst (kein Blocker, nur ein kosmetischer Nebenaspekt, den man bei
der Umsetzung im Hinterkopf behalten sollte).

Bewusst zurückgestellt (24.07.2026): reine Idee aus der Diskussion um den
Log-Farben-Bugfix, keine konkrete Anfrage/aktive Aufgabe. Nur vermerkt,
falls später tatsächlich Bedarf für ein erzwingbares Theme entsteht.

### GitHub-Release-Automatisierung für Installer (Backlog-Idee, nicht priorisiert)

Seit 23.07.2026 existiert `.github/workflows/package.yml` (manuell auslösbar
via `workflow_dispatch`), der einen Windows-Installer (Inno Setup) sowie ein
Linux-AppImage baut. Die fertigen Dateien landen dabei aktuell nur als
GitHub-Actions-**Artefakte** am jeweiligen Workflow-Lauf — nicht öffentlich
zugänglich (nur für Personen mit Repo-Zugriff), mit Standard-Aufbewahrung von
90 Tagen, und ohne Verknüpfung zu einer offiziell markierten Version.

Für eine echte Veröffentlichung fehlt noch: ein GitHub-Release-Schritt (z. B.
via `softprops/action-gh-release`), der beide Installer an ein GitHub Release
anhängt — sinnvollerweise ausgelöst durch einen Git-Tag (z. B. `v1.0.0`)
statt weiterhin nur manuell. Damit könnte der Ablauf künftig lauten: Tag
pushen → Installer bauen → automatisch als Release veröffentlichen.

Bewusst zurückgestellt (23.07.2026): Es ist noch keine erste Version zur
Veröffentlichung vorgesehen. Nur als Idee für später vermerkt, sobald
tatsächlich veröffentlicht werden soll — keine aktive Aufgabe.

### Konfigurierbare Locale für Zahlenformat (Backlog-Idee, nicht priorisiert)

Im Zuge des Locale-Bugfixes vom 23.07.2026 (siehe Erledigt/Archiv weiter unten)
kam die Frage auf, ob das Zahlenformat (Dezimaltrennzeichen etc.) künftig pro
Benutzer einstellbar sein sollte, unabhängig von der (ohnehin fest deutschen)
UI-Sprache — z. B. für Schweizer/österreichische Formatierungskonventionen.

Bewusst zurückgestellt (23.07.2026): Die Anwendung ist komplett
deutschsprachig, es gibt aktuell keine konkrete Anfrage dafür, und der Aufwand
(neue `AppSettings`-Einstellung, UI-Dialog, `QLocale::setDefault()` beim Start
aus der gespeicherten Einstellung ableiten, zusätzliche Testfälle) steht in
keinem Verhältnis zum eigentlichen Bugfix. Nur als Idee für die Zukunft
vermerkt, falls tatsächlich mal Bedarf entsteht — keine aktive Aufgabe.

---

## Erledigt / Archiv

@note Die meisten der folgenden Abschnitte standen bis zum 25.08.2026 unter "Offene
Punkte" und sind dorthin verschoben worden, weil sie vollstaendig umgesetzt
sind. Sie bleiben als Begruendungsdokument stehen: die Entscheidungen darin
(Beleg-Wahrheit, Zurueckhaltung gegenueber stillen Korrekturen, enge
Vorschlagsregel) gelten fuer den Code weiter, auch wenn die Arbeit erledigt
ist. Was von der Aktiensplit-Behandlung bewusst NICHT abgedeckt ist, steht
weiterhin unter "Offene Punkte" — Spin-offs, Kapitalmassnahmen mit
Barkomponente und das Parsing der Split-Mitteilungen.

### Fremdwährung umrechnen: Tageswerte (16.12.2026, erledigt 29.12.2026)

Anlass (Nessie, 15.12.2026): Die EODHD-Suche liefert je Börsenplatz die
Handelswährung, oft nicht EUR (z. B. USD an US-Börsen, GBX an der LSE, also
britische Pence). Bis v1.41.x rechnete die Anwendung nicht um, alle
Tageswerte galten als EUR; die Dialoge warnten nur. Von Nessie am
18.12.2026 vorgezogen, weil ein Papier bei EODHD nur in USD zu bekommen ist.

Erledigt mit v1.41.3 (Datenmodell) und v1.42.0 (Abruf und Umrechnung).
Festlegungen, Datenmodell und Ablauf stehen in "Tageswerte in
Fremdwährung". Käufe, Verkäufe und Dividenden bleiben wie sie sind (Belege
in EUR bzw. mit eigenem Devisenkurs im Beleg).

Der geplante dritte Schritt, die Umrechnung des aktuellen Kurses von Yahoo,
entfiel am 29.12.2026: Das USD-Papier hat bei Yahoo den XETRA-Ticker
`1ANT.DE`, der in EUR liefert. Was vom Kurs offen bleibt, steht im offenen
Punkt "EODHD auch für den aktuellen Kurs"; gegen Kurse in Fremdwährung
schützt seit v1.42.1 der "Schutz beim aktuellen Kurs".

### Reparatur aus den Belegen (21.12.2026, erledigt 25.12.2026)

Anlass 1, Stückzahlen: Die Belege führen die Stückzahl mit bis zu fünf
Nachkommastellen, die Anwendung stand bis v1.40.0 auf vier. Neu eingelesene
Belege wurden vollständig gespeichert, aber jedes Öffnen und Speichern
eines Eintrags kürzte die Stückzahl auf vier Stellen (siehe "Erledigt /
Archiv", "Stückzahl mit fünf Nachkommastellen"). Stichproben zeigen die
meisten Werte bereits fünfstellig. In Frage kommen nur Bruchstückzahlen mit
höchstens vier Nachkommastellen; am 21.12.2026 waren das 41 Käufe, 4
Verkäufe und 2 Dividenden. Ob ein solcher Wert gekürzt ist, zeigt nur der
Beleg.

Anlass 2, Dividenden: Am 21.12.2026 hatten 310 der 321 Dividenden weder
Ex-Tag noch Depotnummer (`ex_date`/`depot_number` leer; der Dialog zeigt
dann 1.1.2000 bzw. "bitte wählen"). Das sind die vor dem 21.08.2026
erfassten Dividenden: Die beiden Spalten gibt es erst seitdem, und die
Migration lässt sie für Altbestände bewusst leer (siehe
`Database::migrateSchema()`). Die seither erfassten elf Dividenden haben
beide Felder; der Speicherweg ist in Ordnung. Ex-Tag und Depotnummer
stehen auf den Belegen, `Documents.xml` hat für Dividendenbelege Regeln für
`ExDate` und `DepotNumber`. Belege von Cortal Consors nennen keinen Ex-Tag,
nur den Schlusstag (`RecordDate`).

Für die Dividenden gilt zusätzlich (Nessie, 21.12.2026): Es werden nur
leere Felder gefüllt. Lässt sich die Depotnummer aus dem Beleg nicht
ermitteln oder passt sie zu keinem eingerichteten Depot, wird nichts
abgeleitet (etwa aus den Käufen); der Eintrag erscheint mit dem Hinweis,
dass er von Hand nachgetragen werden muss. Für den Ex-Tag gilt dasselbe;
aus dem Schlusstag wird er nicht errechnet (gleiche Regel wie im
Dividendendialog).

Festgelegt (Nessie, 21.12.2026), Konzept im Claude-Projekt
(`Konzept-Stueckzahl-5-Nachkommastellen.md`):

- Einmalige Reparatur als eigene kleine Anwendung unter `tools/` (wie der
  XML-Importer), Commit-Präfix `Tool:`, eigene Version 1.0.0 außerhalb der
  vier Versionsnummern. Sie bleibt im Repository, bis die Reparatur
  erledigt ist, und wird danach entfernt.
- Geprüft werden alle Einträge in `buys`, `sales` und `dividends`, auch
  solche mit ganzer Stückzahl. Die Stückzahl wird auf demselben Weg aus dem
  hinterlegten Beleg gelesen wie beim Einlesen im Dialog.
- Einstufung je Eintrag: A nur die fünfte Stelle fehlt (vorausgewählt),
  B stimmt bereits, C echte Abweichung (einzeln wählbar), D nicht prüfbar
  (mit Grund). Anzeige mit Alt, Neu und Differenz; eine zweite Tabelle
  zeigt die Folgeänderungen.
- Geändert werden nur Mengen: `volume` der drei Tabellen, dazu
  `buys.volume_sold` und `sale_buy_details.volume`. Die Zuordnung zwischen
  Verkäufen und Käufen bleibt; die Mengen werden entlang der bestehenden
  Paare neu durchgerechnet. Geht eine Summe danach nicht auf, bleibt die
  ganze Aktie unverändert.
- Vor dem Übernehmen eine Kopie der Datenbankdatei, Übernahme in einer
  Transaktion, CSV-Protokoll.

Umsetzung: eigene Qt-Widgets-Anwendung `tools/dividenden-reparatur`
(`spm-dividenden-reparatur`, Version 1.0.0, 21.12.2026) mit den Tests
`tst_repairclassifier`, `tst_volumerepairplanner` und `tst_repairdatabase`.
Sie las die Belege über dieselben Klassen wie die Dialoge
(`DocumentsConfig`, `DocumentClassifier`, `PdfTextExtractor`,
`ShareSplitAdjuster`, `DividendVolumeChecker`), sperrte sich gegen die
laufende Hauptanwendung über `SingleInstanceGuard` und schrieb nach einer
Sicherungskopie alles in einer Transaktion, mit CSV-Protokoll. Beim Lauf
fiel auf, dass die Stückzahlprüfung Käufe genau am Ex-Tag nicht
berücksichtigte; das behebt v1.41.1 (siehe "Käufe am Ex-Tag in der
Stückzahlprüfung der Dividenden").

Nessies Lauf (25.12.2026): Die Datenbank wurde mit dem Tool und von Hand
bereinigt, dabei fiel unter anderem ein fehlender Kauf von 2022 auf. Danach
stellte v1.41.2 die Toleranzen auf fünf Stellen um (siehe "Toleranzen der
Stückzahl auf fünf Stellen").

Die Anwendung samt `tests/dividenden-reparatur/` wurde am 25.12.2026 wieder
entfernt (Commit `Tool:`). Code und Doku stehen in der Git-Historie, im
Commit der Anwendung 1.0.0.

### Toleranzen der Stückzahl auf fünf Stellen (25.12.2026, umgesetzt 25.12.2026)

Letzter Schritt der Umstellung auf fünf Nachkommastellen (siehe "Stückzahl
mit fünf Nachkommastellen"). Die Toleranzen blieben bis zur Reparatur aus
den Belegen bewusst auf vier Stellen, sonst hätte die Dividendenprüfung
jeden noch gekürzten Altbestand als Abweichung gemeldet. Nach Nessies
Reparaturlauf (25.12.2026) stehen die Stückzahlen der Datenbank auf fünf
Stellen.

Umsetzung (v1.41.2):

- `DividendVolumeChecker::kVolumeTolerance`: 1e-4 → 1e-5.
- `CalculationReport::kVolumeTolerance`: 0.00005 → 0.000005. Damit auch das
  Nullsetzen kleiner Reste in `CalculationBreakdown::volume()`, die Grenze
  "vollständig verkauft" im Berechnungsbericht und in der Herleitung sowie
  der Bestandsvergleich Tabelle / Chart.
- Neu `CalculationReport::kPriceTolerance = 0.00005` für Kurse, die bei
  vier Nachkommastellen bleiben. Bisher teilten sich Kurse und Stückzahlen
  `kVolumeTolerance`; ohne die eigene Grenze hätten der Kursvergleich
  Tabelle / Chart (Hinweis im Bericht), die Kursnotiz in der Herleitung
  (`PresenterCalculationOverview`) und `CalculationBreakdown::price()`
  stillschweigend die Stückzahl-Toleranz übernommen. Ihr Verhalten bleibt
  damit unverändert.

### Käufe am Ex-Tag in der Stückzahlprüfung der Dividenden (23.12.2026, umgesetzt 23.12.2026)

Anlass (Nessie, 23.12.2026): Eine Ausschüttung zählte Anteile mit, die ein
Fonds-Sparplan genau am Ex-Tag gekauft hatte (Ausführungstag und Ex-Tag
15.12.2023, 0,84566 Stk., Valuta 19.12.2023). Die Stückzahlprüfung zählt
nach der Stichtagsregel nur Käufe ECHT VOR dem Ex-Tag und meldete deshalb
eine Abweichung, obwohl die Stückzahl der Abrechnung stimmte. Das Kaufdatum
in der Datenbank war richtig (Ausführungstag, nicht Valuta).

Nessies Recherche: Manche Fonds und ETFs lassen am Ex-Tag gekaufte Anteile
noch an der Ausschüttung teilnehmen; ebenso kann eine am Morgen des Ex-Tags
erteilte Order einfliessen. Festgelegt (Nessie, 23.12.2026):

- Erste Stufe unverändert: Bestand aus Käufen und Verkäufen vor dem Ex-Tag.
- Passt der nicht, zweite Stufe: Erklären die Käufe desselben Depots genau am
  Ex-Tag die Differenz (innerhalb `kVolumeTolerance`), gilt die Stückzahl als
  passend — die Käufe sind dann wohl in die Ausschüttung eingeflossen.
- Erklären auch sie die Differenz nicht, ist der Bestand fehlerhaft. Die
  Meldung im Dividendendialog nennt dann zusätzlich Anzahl und Stückzahl der
  Käufe am Ex-Tag.

Umsetzung (v1.41.1): `DividendVolumeCheckResult` hat die Felder
`exDateBuys`, `exDateBuysVolume` (Beleg-Skala des Ex-Tags) und
`matchesWithExDateBuys`. `holdingsAtExDate()` bleibt unverändert.

### Stückzahl mit fünf Nachkommastellen (21.12.2026, umgesetzt 21.12.2026)

Anlass (Nessie, 21.12.2026): Die Kaufbelege führen die Stückzahl mit fünf
Nachkommastellen, die Anwendung mit vier. Eine ausdrückliche Entscheidung
für vier Stellen gab es nie; die Zahl kam am 08.06.2026 mit dem ersten
Kaufformular aus dem C#-Vorgänger und wurde danach übernommen (bestätigt
02.08.2026 beim Chart-Tooltip, zentralisiert 09.09.2026 in
`ValueFormatter::formatVolume()`).

Gefunden dabei, ein stiller Datenverlust: Neu eingelesene Belege wurden
vollständig gespeichert (`NumberParser` liest alle Stellen, die Datenbank
speichert `REAL`). `loadBuy()`, `loadSale()` und `loadDividend()` füllten
das Stückzahlfeld aber mit `formatForInput(volume, 4)`. Öffnen und
Speichern eines Eintrags schrieb damit den auf vier Stellen gekürzten Wert
zurück.

Umsetzung (v1.41.0):

- `ValueFormatter::kVolumeDecimals = 5` ist die einzige Stelle, an der die
  Zahl steht. `formatVolume()` (Anzeige) und das neue
  `formatVolumeForInput()` (Eingabefelder, ohne Tausendertrennzeichen)
  laufen darüber.
- Die Stückzahl-Validatoren in Kauf, Verkauf, Dividende und "Aktie
  hinzufügen" lassen fünf Stellen zu. Befüllen, Vorbelegung und Reset der
  Stückzahlfelder laufen über `formatVolumeForInput()`; damit ist das
  Kürzen beim Bearbeiten behoben.
- Alle Anzeigen von Stückzahlen laufen über `formatVolume()`, auch die
  Stellen, die bisher selbst `toString(…, 'f', 4)` aufriefen:
  Chart-Tooltips und Kauf-/Verkauf-Markerlinien, Meldungen im Verkaufs-,
  Split- und Dividendendialog, `ShareSplitHint`, die Split-Warnung im
  Hauptfenster und der Diagnose-Export des Portfolio-Charts.
- Die Spalte "Anteile" im Hauptfenster zeigt fünf statt zwei Stellen. Der
  Vortag-Tooltip, der dafür eigene vier Stellen hatte (`tooltipVolumeStr`,
  02.08.2026), nutzt jetzt denselben Text wie die Spalte.
- Kurse bleiben bei vier Nachkommastellen (Nessie, 21.12.2026).
- Die Toleranzen (`DividendVolumeChecker`, `CalculationReport`,
  `CalculationBreakdown`) blieben vorerst auf vier Stellen; umgestellt in
  v1.41.2, siehe "Toleranzen der Stückzahl auf fünf Stellen".

Bereits gekürzte Einträge in der Datenbank behebt diese Version nicht;
das erledigte die Reparatur-Anwendung (siehe "Reparatur aus den Belegen").

### Ticker-Kürzel ermitteln und Datenquellen prüfen (14.12.2026, erledigt 16.12.2026)

Wunsch (Nessie, 14.12.2026): In den Dialogen "Aktie hinzufügen" und "Aktie
editieren" soll es eine Möglichkeit geben,

1. das Ticker-Kürzel einer Aktie für die gewählte Quelle zu ermitteln (statt
   es selbst herauszusuchen, z. B. `ALV.DE` für Yahoo oder `EUNL.XETRA` bzw.
   `<ISIN>.EUFUND` für EODHD), und
2. die eingegebenen Daten der Datenquellen zu prüfen, also ob Kürzel bzw.
   URL bei der Quelle tatsächlich Kurse bzw. Tageswerte liefern.

Reihenfolge (Nessie, 14.12.2026): wird als Nächstes nach dem Umbau des
Dialogs "API-Einstellungen" angegangen.

Stand 16.12.2026: Die Fragen unten sind beantwortet. Nessie hat das Ermitteln
und die Währungsprüfung zu einem Feature zusammengelegt; Entwurf und
Entscheidungen stehen im Abschnitt "Ticker-Liste je ISIN (EODHD)". Drei
Schritte:

| Schritt | Inhalt | Version | Stand |
| --- | --- | --- | --- |
| 1 | Datenschicht: Tabellen, Repository, Such- und Nutzer-Status-Parser, TickerCatalog, IsinValidator, Tests | App 1.36.1, Database 1.6.0, Parser 1.2.0 | umgesetzt 16.12.2026 |
| 2 | Reiter EODHD: Ticker-Liste, Etappen-Lauf, Starthinweis, Kontingent im Status-Log, Warnschwelle | App 1.37.0 | umgesetzt 16.12.2026 |
| 3 | Aktien-Dialoge: ISIN-Pflicht, Auswahlliste, Suche, Testabruf, Währungswarnung | App 1.38.0 | umgesetzt 16.12.2026 |

Mit Schritt 3 (v1.38.0) erledigt; Beschreibung im Abschnitt "Ticker-Liste je ISIN (EODHD)".

Ursprünglich offene Fragen (14.12.2026, inzwischen beantwortet):

- Ermitteln: Woraus wird gesucht (ISIN, WKN oder Name)? Welche Such-
  Schnittstellen der Anbieter kommen in Frage (Yahoo, EODHD) — ist vor dem
  Entwurf zu prüfen, auch, ob sie im gebuchten Tarif enthalten sind und wie
  viele Abrufe sie kosten.
- Ermitteln bei mehreren Treffern (z. B. mehrere Börsenplätze): Auswahlliste,
  oder automatisch einen bevorzugten Börsenplatz nehmen?
- Prüfen: nur auf Knopfdruck oder automatisch nach Eingabe? Was gilt als
  "in Ordnung" — Antwort ohne Fehler, oder zusätzlich ein plausibler Kurs bzw.
  mindestens ein Tageswert? Wird das Ergebnis mit den Status-Icons hinter dem
  Feld angezeigt (wie beim Beleg-Einlesen) und ins Status-Log geschrieben?
- Gilt das Prüfen auch für Regex-Quellen und eigene URLs oder nur für
  Vorlagen mit Kürzel?
- Verhalten ohne hinterlegten API-Schlüssel und bei fehlendem Netz.
- Darf ein fehlgeschlagener Test das Speichern verhindern, oder ist es nur
  ein Hinweis?

Umsetzung voraussichtlich gemeinsam in `DataSourceEditor` (beide Dialoge
nutzen ihn), Abrufe über die vorhandene Parser-Infrastruktur, damit die Tests
mit `FakeNetworkAccessManager` laufen.

### Kopier-Knöpfe für WKN, ISIN und URLs in "Aktie editieren" (13.12.2026, erledigt 13.12.2026)

Wunsch (Nessie, 13.12.2026): WKN, ISIN, die Details-Webseite und die URLs
der beiden Datenquellen lassen sich per Knopf in die Zwischenablage kopieren.
Am selben Tag als offener Punkt angelegt und auf Nessies Wunsch gleich
umgesetzt.

Entscheidungen (Nessie, 13.12.2026):

- Nur im Dialog "Aktie editieren", nicht in "Aktie hinzufügen".
- Kopiert wird der Text wie angezeigt, bei Vorlagen also die Vorschau mit
  maskiertem Schlüssel (`***`). Der Schlüssel landet so nie in der
  Zwischenablage.
- Auch die Details-Webseite bekommt einen Knopf.
- Symbol: `button_clipboard_24.png` (`IconProvider::ButtonClipboard`).
- Jedes Kopieren erscheint im Status-Log: "Wert in die Zwischenablage
  kopiert: <Wert>".

Umsetzung: `ViewShareEdit::createCopyButton()` baut den Knopf (28 × 24 wie
die Stift-Knöpfe, objectName `copyButton_<feld>`, ohne Fokus);
`withCopyButton()` setzt Feld und Knopf in eine Zeile. WKN und ISIN haben je
einen Knopf hinter dem Feld. Ein leeres Feld kopiert nichts. Der Dialog kennt
das Status-Log nicht: er sendet `valueCopied(QString)`, und
`MainWindow::onEditShare()` schreibt den Eintrag mit `addStatusMessage()`
(`MessageType::Info`).

### Zentrale API-URL-Vorlagen und Kürzel je Aktie (12.12.2026, erledigt 12.12.2026)

Ziel (Nessies Freigabe 12.12.2026): Eine Aktie speichert statt fertiger URLs
nur noch Quelle und Kürzel; die URL entsteht beim Abruf aus einer zentralen
Vorlage je Quelle und Verwendung (Kurs, Tageswerte). Eine geänderte Vorlage
wirkt dadurch sofort für alle Aktien mit Kürzel. Das ersetzt die Festlegung
vom 11.12.2026 ("volle URL-Vorlage je Aktie"); deren Ziel, Änderungen beim
Anbieter ohne neuen Build nachzuziehen, erfüllen die Vorlagen in der
settings.ini. Das ausführliche Konzept liegt in den Projekt-Notizen
(`claude/Konzept-API-URL-Vorlagen.md`).

Entscheidungen:

- Quellen mit Vorlagen: Yahoo und EODHD. OnVista und Regex nur mit eigener
  URL; der OnVista-Schlüssel wird nicht angefasst.
- Platzhalter: fester Satz `{KUERZEL}`, `{ZUSATZ}`, `{ISIN}`, `{WKN}`,
  `{VON}`, `{BIS}`, `{ZEITRAUM}`; Pflicht je Quelle nur die nötigen.
- Kürzel und Zusatz je Verwendung (je zwei neue Spalten in `shares`).
  Kürzel gesetzt = Vorlage, Kürzel leer = eigene URL; keine Flag-Spalte.
- Vorlagen in der settings.ini; gespeichert wird nur eine Abweichung vom
  Standard im Code.
- Keine automatische Umstellung bestehender Aktien. Im Dialog "Aktie
  bearbeiten" bietet ein Knopf das Kürzel an, wenn die gespeicherte URL zur
  Vorlage passt; gespeichert wird erst mit "Speichern".
- Aktien-Dialoge zeigen statt des Schlüssels nur "hinterlegt" / "fehlt".
- Menü: je Quelle ein Eintrag, der den Dialog "API-Einstellungen" auf dem
  passenden Reiter öffnet.
- Yahoo-Tageswerte-Vorlage aus der Yahoo-Dokumentation abgeleitet, nicht an
  echten Antworten geprüft; vor dem ersten Einsatz mit einer Aktie erproben.

Schritte:

1. `Refactor:` URL-Bau nach `ShareApiUrl.h`, Verhalten gleich — erledigt
   v1.33.1 (12.12.2026), siehe "URL-Bau für Kurs und Tageswerte
   (ShareApiUrl)".
2. `Feature:` Kürzel und Zusatz je Aktie, DB-Spalten, Aktien-Dialoge mit
   Umstell-Knopf; Vorlagen zunächst als Standardwerte aus dem Code —
   erledigt v1.34.0 (12.12.2026), siehe "Zentrale URL-Vorlagen und Kürzel je
   Aktie (v1.34.0)" bei den MainWindow-Details.
3. `Feature:` Vorlagen in der settings.ini, Dialog "API-Einstellungen" mit
   Reitern Yahoo und EODHD — erledigt v1.35.0 (12.12.2026), siehe "Dialog
   API-Einstellungen und Vorlagen in der settings.ini (v1.35.0)" bei den
   MainWindow-Details.

### Tab Depot- vs. Marktwert: weitere Ausbaustufen (27.10.2026, erledigt 18.11.2026)

Bei der Umsetzung des Tabs bewusst zurückgestellt (Nessies Entscheidungen
vom 27.10.2026, siehe "Tab Depot- vs. Marktwert"):

1. Navigation aus den Tabellen: ein Kontextmenüeintrag "Rechenweg anzeigen"
   in "Kompletter Depotwert" und "Kompletter Marktwert" springt in den Tab
   und wählt die Aktie vor. Der Rechtsklick öffnet dort heute das
   ChartPopup — vor der Umsetzung klären, wie beides zusammengeht.
2. "Fließt ein in" anklickbar (Variante b): ein Klick wechselt in den
   Ziel-Tab und markiert Zeile und Zelle der Aktie bzw. die Footer-Zelle.
   Braucht eine Zuordnung Aktie zu Tabellenzeile, die auch nach dem
   Umsortieren stimmt, und eine Zuordnung der Footer-Zellen; beim Chart den
   Cursor auf dem letzten Tag. Dieselbe Navigation wie Punkt 1, nur in
   Gegenrichtung — sinnvoll gemeinsam umzusetzen.
3. Detailansicht je Aktie um die Transaktionen (Käufe, Verkäufe,
   Dividenden, Kosten, Splits) und den FIFO-Bestandsabgleich erweitern,
   zugeklappt unter der Gegenüberstellung — heute nur im Bericht.

Erledigt mit v1.31.0 (18.11.2026). Nessies Entscheidung vom 17.11.2026:
Gebraucht wird nur Teil 3; die Teile 1 und 2 entfallen ersatzlos. Damit
stellt sich auch die Frage nicht mehr, wie "Rechenweg anzeigen" und der
Rechtsklick fürs ChartPopup zusammengehen. Teil 3 ist als Mischform
umgesetzt (siehe "Tab Depot- vs. Marktwert", "Transaktionen und FIFO im
Tab"); die Rechnung dafür ist vorab mit v1.30.1 nach `CalculationBreakdown`
gezogen worden (siehe dort, "Transaktionen und Bestand").

### ChartForm-Platzhalter wird nirgends verwendet (16.11.2026, erledigt 17.11.2026)

`app/forms/ChartForm/ChartForm.h` und `ChartForm.cpp` enthielten nur je einen
Kommentar ("Placeholder, not yet implemented") aus der Anfangszeit des
Projekts. Sie standen in keiner `CMakeLists.txt` und wurden nirgends
eingebunden; der Aktien-Chart ist längst als MVP-Trio `ModelChart`,
`PresenterChart`, `ViewChart` im selben Ordner umgesetzt. Am 17.11.2026
gelöscht. Da beide Dateien nie übersetzt wurden, ändert sich am Programm
nichts, daher kein Versionssprung.

@note Bis zum 16.11.2026 war in Notizen ausserhalb des Repositorys von einem
"toten ShareDetailsForm-Stub" die Rede. Einen solchen gibt es nicht —
`ShareDetailsForm` ist vollständig in Gebrauch. Gemeint war dieser
Platzhalter.

### Zählung der Testziele in "Build-Struktur" veraltet (30.10.2026, erledigt 16.11.2026)

Die Kette der @note-Absätze unter "Build-Struktur (CMake)" endete bei 48
Testzielen (26.08.2026); seitdem hinzugekommene Ziele, u. a.
`tst_calculationreport` (23.10.2026) sowie `tst_calculationbreakdown` und
`tst_calculationoverviewform` (27.10.2026), waren nicht nachgeführt.
Aufgefallen beim Abschluss von v1.28.0.

Ergebnis des Abgleichs am 16.11.2026: 55 Ziele. Die Kette lag zusätzlich um
eins zu niedrig (`tst_splitratiochecker` nie mitgezählt). Im
Abhängigkeitsblock fehlten sieben Ziele, in der Startbefehl-Liste von
TESTING.md drei (`tst_appsettings`, `tst_brokeragesform`,
`tst_shareaddform`). Alles nachgetragen, siehe die Note "Abgleich
16.11.2026" unter "Build-Struktur (CMake)".

### Laufzeit der Build-Pipeline verkürzen (26.10.2026, Teil A erledigt 01.11.2026)

Ausgangspunkt waren lange Läufe von `build.yml`. Ausgewertet wurden die
Zeitstempel je Schritt aus zwei grünen Läufen: 26.10.2026 (Qt 6.7.0,
`ubuntu-24.04`) und 01.11.2026 (Qt 6.8.3, `ubuntu-26.04` bzw.
`windows-2025-vs2026`). Zeiten in Minuten:Sekunden, Pakete per apt nur
unter Linux:

| Schritt | Linux 26.10. | Linux 01.11. | Windows 26.10. | Windows 01.11. |
|---|---|---|---|---|
| Pakete per apt | 7:05 | 0:08 | - | - |
| Install Qt | 5:00 | 0:41 | 1:08 | 1:15 |
| Build | 11:16 | 16:14 | 16:27 | 28:46 |
| Test | 0:39 | 0:39 | 1:03 | 1:00 |
| Gesamt | 24:07 | 17:50 | 19:04 | 31:35 |

Befund:

- Am 26.10. lieferte der Ubuntu-Paketserver nur etwa 40 kB/s; das traf den
  apt-Schritt und die Systembibliotheken, die `install-qt-action` nachlädt.
  Der eigentliche Qt-Download dauerte etwa 10 Sekunden. Mit dem
  Ubuntu-26-Image ist dieser Engpass verschwunden (20,5 MB in einer
  Sekunde).
- Seitdem bestimmt der Build die Laufzeit, und er ist langsamer geworden:
  unter Linux etwa 35 % mehr Zeit je Übersetzung (1,16 s statt 0,86 s,
  dazu 837 statt 787 Übersetzungen), unter Windows insgesamt 75 % mehr.
  Ob das an den neuen Compilern (GCC 15.2, MSVC 19.51), den Qt-6.8-Headern
  oder an Schwankungen der Runner liegt, lässt sich aus dem Log nicht
  trennen.
- Gebaut wurde mit `--parallel 2`, obwohl die Runner für öffentliche
  Repositories 4 Kerne haben.
- 693 der 837 Übersetzungen unter Linux sind `app/`-Quellen, die jedes
  Testziel für sich neu übersetzt, z. B. `BuyObject.cpp` 26-mal;
  `tst_mainwindow` und `tst_backupform` übersetzen je über 80 Dateien.

Teil A, umgesetzt 01.11.2026 (nur Workflows, kein Versionssprung):

- apt installiert nur noch `poppler-utils` (in `build.yml` und
  `package.yml`). `cmake` und `build-essential` sind auf den Images
  vorinstalliert.
- `--parallel 4` in allen vier Jobs. Die frühere 2 stammte aus der Zeit
  mit 2-Kern-Runnern und 7 GB, auf denen mehr parallele Übersetzungen mit
  Exit-Code 143 abbrachen.
- ccache in beiden Jobs von `build.yml` (`hendrikmuhs/ccache-action@v1.2`,
  ab v1.2.21 auf Node 24, je Job bis 1 GB, Schlüssel je Job mit
  Zeitstempel). Eingebunden über `CMAKE_CXX_COMPILER_LAUNCHER`; ein
  eigener Schritt gibt danach die Trefferquote aus. Unter Windows setzt das
  den Ninja-Generator und einen Build ohne `/Zi` voraus, beides ist im
  Release-Build erfüllt. `package.yml` bekommt bewusst keinen ccache, weil
  es zu selten läuft.
- Qt-Cache (`cache: true`) in allen vier Jobs. `package.yml` nutzt einen
  eigenen Schlüssel-Präfix, damit der Zustand nach dem Entfernen der
  SQL-Treiber in `package-linux` nicht in den Cache von `build.yml` gerät.
- Der apt-Cache aus der Empfehlung vom 26.10. entfällt, weil der
  Paketserver nicht mehr bremst.

Ergebnis (01.11.2026), Commit "Build: Laufzeit der Build-Pipeline
verkürzt", erst mit leerem Cache, dann als Wiederholung ohne Codeänderung
mit warmem Cache. Zeiten in Minuten:Sekunden, Gesamt je Job:

| Lauf | Linux Build | Linux gesamt | Windows Build | Windows gesamt |
|---|---|---|---|---|
| vorher (Qt 6.8.3, ohne Teil A) | 16:14 | 17:50 | 28:46 | 31:35 |
| Teil A, Cache leer | 9:13 | 11:26 | 15:58 | 19:22 |
| Teil A, Cache warm | 0:57 | 2:44 | 0:41 | 4:01 |

- Schon der Lauf mit leerem Cache war 43 % (Linux) bzw. 45 % (Windows)
  kürzer. Neben `--parallel 4` lag das daran, dass ccache innerhalb
  desselben Laufs trifft: übersetzt ein Testziel dieselbe `app/`-Quelle
  mit denselben Einstellungen wie ein anderes, kommt das Ergebnis aus dem
  Cache (Treffer 72 % Linux, 38 % Windows).
- Mit warmem Cache trafen 834 von 837 (Linux) bzw. 828 von 837 (Windows)
  Übersetzungen. Der Build dauert dann unter einer Minute; die Laufzeit
  bestimmen jetzt Test (0:42 bzw. 1:30) und die Einrichtungsschritte.
- Der Qt-Cache greift (Schlüssel-Treffer in beiden Jobs). Der Schritt
  "Install Qt" braucht trotzdem 0:38 bzw. 1:05, weil die Action die
  Systembibliotheken und aqtinstall weiterhin selbst einrichtet. Unter
  Linux enthält der Schlüssel die Kernel-Version des Runners; nach einem
  Image-Update wird Qt deshalb einmal neu geladen und neu abgelegt.
- Ein ccache-Stand ist etwa 35 MB (Linux) bzw. 56 MB (Windows) gross.
  Jeder Lauf legt einen neuen Stand mit Zeitstempel ab; ältere räumt
  GitHub selbst ab (nach 7 Tagen ohne Zugriff bzw. ab 10 GB je
  Repository).
- Unter Windows richtet die Action kein eigenes ccache ein, sondern nutzt
  das auf dem Image vorhandene ccache 4.9.1 (aus Strawberry Perl). Es
  unterstützt MSVC; fehlt es auf einem künftigen Image, installiert die
  Action selbst eines.

@note Ein Lauf nach einer Änderung an einem viel eingebundenen Header
(z. B. einem Objekt aus `app/core`) liegt zwischen den beiden Zeilen
"Cache leer" und "Cache warm", weil alle Dateien, die ihn einbinden, neu
übersetzt werden.

### Qt-Version für neuere GCC anheben (26.10.2026, erledigt 01.11.2026)

Seit GitHub `ubuntu-latest` am 19.10.2026 auf Ubuntu 26 umgestellt hat,
scheiterte `build-linux` in `build.yml` beim ersten Push danach (Commit
"Berechnungsbericht und einheitliche Rechenregeln, v1.27.0") am Linker:

```
multiple definition of `QtPrivate::IsFloatType_v<_Float16>'
```

Die Variable stammt aus dem Qt-Header `qcomparehelpers.h` von Qt 6.7.0.
Dort ist ihre Spezialisierung für den nativen 16-Bit-Gleitkommatyp nicht
`inline`, also definiert sie jede Quelldatei selbst; der GCC von Ubuntu 26
lässt das nicht mehr durch. Betroffen war jedes Testziel mit mehr als einer
Quelldatei, unser Code war nicht beteiligt. Windows (MSVC), der
AppImage-Build (`ubuntu-22.04`, GCC 11) und lokale Builds mit älterem GCC
liefen weiter.

Sofortmassnahme (Nessies Entscheidung 26.10.2026): `build-linux` lief fest
auf `ubuntu-24.04`. Damit fehlte die Frühwarnung durch den neuesten Compiler.

Befund (01.11.2026, Vergleich der qtbase-Tags): Die Spezialisierung ist in
6.7.0 und 6.7.2 nur `constexpr`, ab 6.7.3 und in allen 6.8-Versionen
`inline constexpr`. Der Fehler ist also ab Qt 6.7.3 behoben (Gentoo hatte
für 6.7.2 einen eigenen Patch gegen GCC 15, der danach in Qt einfloss).

Umgesetzt (01.11.2026, ohne Versionssprung, da die Anwendung selbst
unverändert ist):

- Qt in allen vier Jobs von `build.yml` und `package.yml` auf 6.8.3 (LTS).
  6.8.3 ist die letzte 6.8-Version, die als freies Binärpaket erscheint
  und damit über `install-qt-action` installierbar ist; 6.8.4 und neuer
  gibt es offen nur als Quelltext.
- Windows-Jobs auf `win64_msvc2022_64`, da es ab Qt 6.8 keine MSVC-2019-Pakete
  mehr gibt. Der Runner `windows-latest` bringt VS 2022 mit, `vs-shell`
  bleibt unverändert.
- `build-linux` wieder auf `ubuntu-latest` (Begründung als Kommentar im
  Workflow). `package-linux` bleibt fest auf `ubuntu-22.04`, siehe
  "AppImage-Build auf feste Ubuntu-Version gesetzt".
- README und Kommentar im Root-`CMakeLists.txt` nennen Qt 6.8.3 /
  `msvc2022_64`.

@note Lokal braucht der Build dieselbe Version: Qt 6.8.3 mit Charts,
Multimedia und Qt PDF über das Maintenance Tool installieren und das Kit in
Qt Creator umstellen.

Nachtrag 01.11.2026, erster Lauf nach dem Upgrade: beide Jobs grün, je 55
von 55 Tests. `build-linux` lief auf dem Image `ubuntu-26.04` mit GCC
15.2.0. `build-windows` lief bereits auf dem neuen Image
`windows-2025-vs2026` mit MSVC 19.51 (Compiler von VS 2026); die
Qt-Pakete für MSVC 2022 sind damit binärkompatibel und funktionieren
unverändert.

@note Freie Patch-Versionen für 6.8 kommen nicht mehr. Steht wieder ein
Compiler- oder Runner-Problem an, ist der nächste Schritt eine neuere
Qt-Version, nicht ein weiteres 6.8-Update.

### Depotwert/Marktwert: zweite Kurve je Chart (19.10.2026, Rechenregeln 25.10.2026, erledigt 01.11.2026)

Aufgefallen bei Nessies Abnahme des Marktwert-Charts (v1.26.0): der Endwert
des Marktwert-Charts stimmt nicht mit der Summe im Tab "Kompletter
Marktwert" überein. Nessies Einschätzung: der Chart stimmt, die Summe in der
Übersicht nicht.

Ursache der Abweichung (geprüft 19.10.2026): Die Footer-Zeile "Aktueller
Depotstand" im Marktwert-Tab summiert `ShareValues::marketValue`, und das ist
`curValue + saleProfitLoss` — also Kurswert der gehaltenen Stücke PLUS
realisierter Gewinn/Verlust (nach Steuer) aller Verkäufe. Die Zeilen darüber
zeigen dagegen nur `curValue`, und der Marktwert-Chart zeigt nur die
gehaltenen Stücke. Die Summe passt also weder zu den Zeilen noch zum Chart,
sobald es Verkäufe gibt. Daneben mischt "Kpl. Marktwert"
(`completeCurValueMarket`) gehaltene Stücke ohne Gebühren mit verkauften
Stücken MIT Gebühren und Steuer (siehe `ShareCalculator.cpp`,
`completeProfitLossMarket`).

Nessies Vorgabe (19.10.2026): Depotwert- und Marktwert-Tab sowie beide Charts
werden nachgebessert. Bisher zeigt der Depotwert-Chart die Entwicklung über
alle jemals gehandelten Aktien, der Marktwert-Chart nur die Aktien, die
gerade im Depot liegen. Künftig:

- Depotwert-Chart: zusätzlich eine zweite Kurve nur für die Aktien, die
  tatsächlich im Depot liegen.
- Marktwert-Chart: zusätzlich eine Kurve über alle jemals gehandelten Aktien.

Damit hätten beide Charts dieselben zwei Sichten wie die Tabellen mit ihren
Spaltengruppen "Aktuell" (gehaltene Stücke) und "Komplett" (alle Käufe und
Verkäufe), und jede Kurve könnte am rechten Rand auf genau einer
Footer-Summe enden — derselbe Prüfanker wie heute beim Depotwert-Chart und
"Komplette Entwicklung".

Zur Analyse gibt es seit 23.10.2026 (v1.27.0) den Berechnungsbericht, siehe
"Berechnungsbericht". Nessie wertet ihn aus, bevor die Fragen unten
entschieden werden.

Befund aus Nessies Bericht einer vollständig verkauften Aktie (24.10.2026;
Kauf 200 × 48,595 mit 30,95 Kosten, Verkauf 200 × 145,00 mit 69,90 Kosten
und 5.058,76 Steuern, vier Dividenden netto 109,80):

- Der Footer "Aktueller Depotstand" im Marktwert-Tab zeigt 14.222,24 EUR,
  obwohl das Depot leer ist — der realisierte Gewinn nach Steuer ohne
  Gebühren. Tabellenzeile und Marktwert-Chart zeigen richtig 0,00.
- "Kpl. Marktwert" (23.840,39) entspricht keinem tatsächlich geflossenen
  Betrag: Kpl. Einzahlung ohne Gebühren (9.719,00) plus eine Entwicklung,
  die Kauf- und Verkaufsgebühren sowie Steuern abzieht (14.121,39). Die
  Auszahlung war 23.871,34, der Verkaufswert 29.000,00.
- Depotwert-Tab und Depotwert-Chart stimmen in Euro überein (14.231,19),
  der Prozentwert aber nicht: Footer 145,96 % (Bezug Kaufwert mit Kosten
  9.749,95), Chart 146,43 % (Bezug Kaufwert ohne Kosten 9.719,00).
- Alle übrigen Werte rechnen sich nach, auch Steuern der Dividenden
  (Quellensteuer 15 %, Kapitalertragsteuer 10 % nach Anrechnung, Soli) und
  die Verkaufssteuer (25 % plus Soli auf 19.180,15 Gewinn nach Kosten).

Stand 25.10.2026: die Rechenfehler in Tabellen, Footern, ShareDetailsForm und
Depotwert-Chart-Prozent sind behoben, die verbindlichen Regeln samt
Rechenbeispielen stehen unter "Rechenregeln Depotwert und Marktwert". Frage 4
ist damit mit ja beantwortet (Footer = Summe der Kurswerte), Frage 5 ebenfalls
(Kpl. Marktwert rein Kurs: Kurswert plus Verkäufe brutto). Offen ist nur noch
die zweite Kurve je Chart (Fragen 1 bis 3): die Depotwert-Kurve "im Depot"
braucht dafür die Kosten je Lot, die PortfolioSeriesCalculator heute nur als
kumulierte Summe führt; die Marktwert-Kurve "gesamt" endet nach Option A auf
"Kpl. Marktwert".

Vor der Umsetzung zu klären (Fragen an Nessie, 19.10.2026):

1. Entsprechen die beiden Kurven je Chart den beiden Spaltengruppen der
   Tabelle ("Aktuell" und "Komplett"), und soll jede Kurve auf der
   zugehörigen Footer-Summe enden?
2. Depotwert-Chart, Kurve "im Depot": Entwicklung der gehaltenen Stücke wie
   die Spalte "Aktuelle Entwicklung" (Kurswert minus Kaufwert inkl.
   anteiliger Kaufgebühren)? Zählen Dividenden der noch gehaltenen Aktien
   mit?
3. Marktwert-Chart, Kurve "gesamt": Was passiert beim Verkauf — bleibt der
   Verkaufswert in der Kurve stehen (z. B. Stückzahl x Verkaufskurs, brutto),
   statt wie bei der heutigen Kurve herauszufallen?
4. Footer "Aktueller Depotstand": soll er künftig die Summe der Marktwerte
   der gehaltenen Stücke zeigen, also exakt den Endwert des Marktwert-Charts?
5. "Kpl. Marktwert": soll er durchgängig ohne Gebühren und Steuern rechnen,
   passend zur Marktwert-Sicht?

Erledigt am 01.11.2026 (v1.30.0), Beschreibung unter "PortfolioChartForm-
Details", "Zwei Linien je Chart". Nessies Antworten auf die Fragen 1 bis 3:
jede Linie entspricht einer Spaltengruppe und endet auf ihrer Footer-Summe;
die Depotwert-Linie "Aktuell (im Depot)" enthält keine Dividenden; die
Marktwert-Linie "Komplett (alle Aktien)" behält den Verkaufswert brutto.

@note Prüfung mit Nessies echtem Portfolio (Berechnungsbericht v1.30.0,
festgehalten 15.11.2026): 0 Abweichungen, alle 226 Abgleichzeilen in
Ordnung, die Footer-Summen stimmen mit den Endwerten beider Charts überein.
Einziger Hinweis im Bericht: eine Aktie ohne Tageswerte wird mit
Ersatzkursen aus ihren eigenen Käufen und Verkäufen bewertet — gewollt, siehe
v1.29.0. Damit ist die ganze Reihe ab dem Befund vom 19.10.2026 (Summe im
Tab "Kompletter Marktwert" passt nicht zum Marktwert-Chart) an echten Daten
abgeschlossen.

### Marktwert-Chart (05.08.2026, erledigt 17.10.2026)

Ein eigener Tab "Marktwert-Chart" direkt hinter "Kompletter Marktwert", als
Gegenstück zum Depotwert-Chart. Die Linie zeigt zu jedem Stichtag den Wert
der Aktien, die gerade im Depot liegen. Nessies Definition vom 17.10.2026:

1. Ein Kauf wird mit Stückzahl x Kaufpreis eingebucht.
2. Ändert sich danach der Kurs, zählt Stückzahl x aktueller Schlusskurs.
3. Verkaufte Stücke verschwinden aus der Linie. Bei einem Teilverkauf nur
   die verkauften, die übrigen zählen weiter.

Kosten, Steuern, Dividenden und Verkaufserlöse fliessen nicht ein. Damit
erledigen sich zwei frühere Fragen: die am 20.09.2026 offen gebliebene, ob die
Verkaufssteuer in die Linie gehört, und die am 06.08.2026 abgestimmte
Entwicklungsformel "Bestandswert + Erlöse brutto - Kaufwert", die durch diese
Definition ersetzt ist. Die frühere "Vermögenskurve als zweite Darstellung"
(05.08.2026, Sprung um den Kaufbetrag beim Kauf, Fall um den Auszahlungsbetrag
beim Verkauf) ist dieselbe Kurve und kein eigener Punkt mehr.

Weitere Festlegungen:

- Am Kauftag zählt der Kaufpreis, ab dem nächsten Stichtag der Schlusskurs.
  Bei Interval Woche/Monat/Jahr fällt ein Kauftag nur selten genau auf einen
  Stichtag.
- Aktien ohne Tageswerte werden weggelassen und in einer Warnzeile genannt,
  wie im Depotwert-Chart. Vor ihrem ersten Tageswert trägt eine Aktie nichts
  bei, auch nicht mit Kaufpreis.
- Tooltip: Datum und Wert in Euro, ohne Prozentangabe. Der Depotwert-Chart
  zeigt Datum, Entwicklung in Euro und Entwicklung in Prozent.
- Zeitraum-Einstellung geteilt mit dem Depotwert-Chart (Nessie 20.09.2026:
  "Weil es hier im Prinzip um das Gleiche geht").
- Diagnose-Export auch hier, hinter demselben Schalter `Debug/ShowDiagnostics`.
- Eine Klasse für beide Charts: `ViewPortfolioChart` und
  `PresenterPortfolioChart` bekommen einen Modus, analog zu `ViewShareDetails`.

Umgesetzt in v1.26.0, Beschreibung unter "PortfolioChartForm-Details",
Abschnitt "Marktwert-Chart".

### Zeitraum-Einstellungen des Charts persistieren (05.08.2026, erledigt 20.09.2026)

Start-Datum, Interval und Anzahl des Depotwert-Charts wurden bei jedem Start
auf die Vorgabe zurückgesetzt (heute / Jahr / 1). Sinnvoll wäre, sie je Chart
in `AppSettings` zu speichern.

Umsetzung (v1.24.0), nach Nessies Vorgaben vom 20.09.2026:

- Gilt für alle Charts, je Chart-Art getrennt: Aktien-Chart und
  Depotwert-Chart haben eigene Werte. Details-Dialog und Rechtsklick-Popup
  teilen sich den Wert des Aktien-Charts, weil beide `ViewChart` verwenden.
  Je Aktie wird bewusst nicht gespeichert.
- Gespeichert werden nur Interval und Anzahl. Das Start-Datum bleibt bei
  der bisherigen Vorgabe der Presenter (Aktien-Chart: letzter vorhandener
  Tageswert, Depotwert-Chart: heute) und wird nicht gespeichert.
- INI-Schlüssel im Abschnitt `Charts`: `ShareIntervalUnit`,
  `ShareIntervalCount`, `PortfolioIntervalUnit`, `PortfolioIntervalCount`.
  Die Einheit steht als Text (`Day`, `Week`, `Month`, `Year`), damit die INI
  lesbar bleibt und eine Umsortierung des Enums keine Werte verschiebt; die
  Umrechnung liegt in `intervalUnitToKey()`/`intervalUnitFromKey()` in
  `ChartTypes.h`. `AppSettings` kennt `IntervalUnit` bewusst nicht, damit
  `app/config` nicht von `app/forms` abhängt. Unbekannte Einheiten fallen
  auf die bisherige Vorgabe zurück, eine Anzahl unter 1 wird als 1 gelesen.
- Defaults entsprechen den bisherigen festen View-Vorgaben (Aktien-Chart
  Monat/1, Depotwert-Chart Jahr/1) — ohne Eintrag ändert sich nichts.
- Gespeichert wird einmal beim Schließen, nicht bei jeder Änderung: im
  Destruktor von `ViewChart` bzw. `ViewPortfolioChart`. Das deckt
  Details-Dialog, Popup und Hauptfenster-Tab ab, ohne dass die umgebenden
  Fenster davon wissen müssen. Beim Depotwert-Chart heißt "Schließen"
  Programmende. Sind mehrere Aktien-Charts gleichzeitig offen, gewinnt der
  zuletzt geschlossene.
- Kürzung nur wegen zu kurzer Historie behält den gewählten Wert: Beide
  Views führen eine gewünschte Anzahl (`m_desiredCount`), die sich nur bei
  echten Benutzeränderungen ändert. `setMaxIntervalCount()` setzt die
  Spinbox auf `min(gewünscht, Obergrenze)`, gespeichert wird der gewünschte
  Wert. Steigt die Obergrenze wieder (etwa beim Wechsel von "Jahr" zurück
  auf "Monat"), kehrt auch der gewünschte Wert zurück.

@note Beim Umsetzen aufgefallen und mitbehoben: `PresenterPortfolioChart::refresh()`
berechnete den Zeitraum mit der ungeklemmten Anzahl und setzte die
Obergrenze erst danach. Nach einem Wechsel von "Monat, 24" auf "Jahr" zeigte
die Spinbox zum Beispiel 3, gerechnet und in der Kopfzeile angezeigt wurden
aber 24 Jahre. Mit gespeicherten Einstellungen, die eine große Anzahl beim
Öffnen mitbringen, wäre das beim Start regelmäßig aufgetreten. Jetzt gleiche
Reihenfolge wie `PresenterChart::refresh()`: erst Obergrenze setzen, dann
Anzahl lesen und per `std::min()` klemmen.

### Diagnose-Knopf hinter einen Debug-Modus legen (06.08.2026, erledigt 19.09.2026)

Der Knopf "Diagnose speichern…" im Depotwert-Chart war seit dem 06.08.2026
dauerhaft sichtbar, weil sich der Export bei der Fehlersuche als nützlich
erwiesen hatte. Er sollte über eine Einstellung ein- und ausblendbar werden,
damit er im Normalbetrieb nicht im Weg steht.

Umsetzung (v1.23.0), nach Nessies Vorgaben vom 19.09.2026:

- Neuer Schalter `AppSettings::showDiagnostics()` / `setShowDiagnostics()`,
  INI-Schlüssel `Debug/ShowDiagnostics`. Bewusst allgemein benannt und in
  einem eigenen Abschnitt `Debug`, damit spätere Diagnose-Funktionen
  denselben Schalter nutzen können, statt je einen eigenen Schlüssel zu
  bekommen.
- Standard ist `false`: der Knopf ist nach dem Update ausgeblendet und muss
  aktiv eingeschaltet werden.
- Kein Schalter in der Oberfläche; der Wert wird direkt in `settings.ini`
  gesetzt. `ViewPortfolioChart` liest ihn einmalig beim Anlegen, eine
  Änderung greift also nach einem Neustart.
- Der Knopf wird weiterhin immer angelegt und nur per `setVisible()`
  ausgeblendet. `onExportDiagnostics()` und dessen Testbarkeit bleiben
  dadurch unverändert.

Tests: drei neue Fälle in `tst_appsettings.cpp` (Default, Schreiben in die
INI, Lesen aus der INI) und zwei in `tst_mainwindow.cpp` (Knopf standardmäßig
ausgeblendet, bei gesetztem Schalter sichtbar).

### Nächster-Datenpunkt-Suche liegt in beiden Charts doppelt vor (19.09.2026, erledigt 19.09.2026)

Aufgefallen beim Bugfix "Hover-Tooltip zeigte interpolierte Werte" (siehe
"ChartForm-Details"). Beide Charts müssen die Mausposition aus
`QLineSeries::hovered()` auf den nächstgelegenen echten Datenpunkt
einrasten, weil Qt die Cursorposition in Achsenkoordinaten liefert und nicht
den Datenpunkt. Das war zweimal unabhängig umgesetzt: in
`ViewPortfolioChart` seit 06.08.2026 (siehe "Tooltip rastet auf Datenpunkte
ein" unter "PortfolioChartForm-Details") und in `ViewChart` über
`ViewChart::nearestDataPoint()` seit 19.09.2026. Gerade diese Doppelung hat
den Fehler im Aktien-Chart erst ermöglicht: der Fix im Depotwert-Chart wurde
nicht übertragen, weil es keine gemeinsame Stelle gab — dasselbe Muster wie
bei den früheren `parseDouble()`-, `formatMoney()`/`formatVolume()`- und
Validator-Kopien.

Umsetzung (v1.22.2): neuer header-only Helfer `app/utils/ChartPointSearch.h`
(zustandslos, analog `ValueFormatter`/`NumberParser`) mit
`ChartPointSearch::nearestIndex()`.

- Liefert einen Index statt eines Punkts, weil `ViewPortfolioChart` den
  zugehörigen `PortfolioChartPoint` samt Prozentwert braucht, nicht nur die
  Koordinaten. -1 bei leerer Liste.
- Eine Vorlage mit X-Projektion (`nearestIndex(list, x, xOf)`) plus zwei
  Überladungen: `QList<QPointF>` für `ViewChart` (Serienpunkte aus
  `line->points()`) und `QList<qint64>` für `ViewPortfolioChart`
  (`m_pointsX`, Millisekunden).
- Semantik identisch zu beiden bisherigen Umsetzungen: binäre Suche,
  nur der X-Abstand zählt, bei exakt gleichem Abstand gewinnt der spätere
  Punkt. Die Portfolio-Variante verglich vorher in `qint64` mit
  abgeschnittener Mausposition, jetzt in `double` — bei Tagesabständen
  von 86.400.000 ms ohne praktischen Unterschied.

`ViewChart::nearestDataPoint()` ist entfallen; die Grenzfall-Tests liegen
jetzt in `tests/utils/tst_chartpointsearch.cpp`. Neu hinzugekommen ist
`test_portfolioChartHovered_offsetBetweenDays_tooltipShowsNearestPoint` in
`tst_mainwindow.cpp` — der Einrast-Fix im Depotwert-Chart war auf
View-Ebene bis dahin ungetestet, weil `tst_portfoliochartform.cpp` nur den
Presenter prüft.

### Node-20-Abkündigung betrifft msvc-dev-cmd (12.09.2026, erledigt 18.09.2026)

GitHub entfernt Node 20 am 16.09.2026 von den Runnern. Actions, die darauf
zielen, liefen zuletzt nur noch unter erzwungenem Node 24 und haben danach
keine Laufzeit mehr. `actions/checkout` ist am 12.09.2026 auf v5 gehoben
worden und damit erledigt; offen bleibt `ilammy/msvc-dev-cmd@v1`, das die
MSVC-Entwicklungsumgebung für den Ninja-Generator im Windows-Job setzt.

Ein Versionssprung hilft dort nicht: die neueste Fassung v1.13.0 setzt selbst
auf Node 20. Vorbereiteter Ersatz ist `egor-tensin/vs-shell@v2`, das ohne
Node auskommt und in der Node-20-Diskussion des Projekts genau dafür
vorgeschlagen wird -- hier aber nie erprobt wurde. Als größerer Umbau bliebe,
Ninja aufzugeben und CMake den Visual-Studio-Generator nehmen zu lassen,
womit die Entwicklungsumgebung ganz entfiele.

Entschieden ist: abwarten. Der erste Windows-Lauf nach dem 16.09.2026 zeigt,
ob die Action noch funktioniert. Fällt sie aus, ist der Fehlschlag sichtbar
und der Ersatz eine Zeile. Der Log-Schritt ist seit dem 12.09.2026
abgesichert und zeigt in diesem Fall die echte Ursache statt eines
Pfadfehlers.

@note Betrifft nur den Windows-Job. Der Linux-Job hatte mit
`actions/checkout` seine einzige Node-20-Action und ist seit dem Sprung auf
v5 warnungsfrei.

Stand 18.09.2026: die Befürchtung "keine Laufzeit mehr" ist nicht
eingetreten. Der erste Windows-Lauf nach dem 16.09.2026 war grün, Build,
Tests und Installer inklusive; `msvc-dev-cmd@v1` läuft weiter, meldet aber
unverändert die Node-20-Warnung. Das Abbruchkriterium der Entscheidung
("fällt sie aus") war damit nicht erfüllt.

Trotzdem jetzt gewechselt (Nessies Entscheidung 18.09.2026): eine
dauerhafte Warnung, die man sich zu übersehen angewöhnt, verdeckt echte neue
Warnungen — dasselbe Muster wie unter "Aktien ohne verfügbare
Tageswert-Quelle dauerhaft ausnehmen". Und ein Wechsel, solange beide
Pipelines grün sind, lässt sich sauber zuordnen; ein erzwungener, wenn
GitHub den Betrieb unter Node 24 beendet, nicht.

`build-windows` (`build.yml`) und `package-windows` (`package.yml`) nutzen
jetzt `egor-tensin/vs-shell@v2` mit `arch: x64`. Die Action ist eine
Composite-Action aus PowerShell, braucht also kein Node, und reicht die
Umgebungsvariablen von `vcvars*.bat` an die folgenden Schritte weiter — genau
das, was der Ninja-Generator braucht. Der grössere Umbau auf den
Visual-Studio-Generator war damit nicht nötig.

@note `package.yml` läuft nur über `workflow_dispatch`; der Wechsel dort ist
erst mit einem manuellen Lauf geprüft, nicht schon mit dem Push.

Nachtrag 18.09.2026, nach dem ersten Lauf mit `vs-shell`: die Warnung zu
`msvc-dev-cmd` ist in beiden Windows-Jobs verschwunden. Der manuelle Lauf von
`package.yml` zeigte aber in beiden Jobs eine weitere Node-20-Warnung, diesmal
für `actions/upload-artifact@v4`. Die Bestandsaufnahme vom 12.09.2026 hatte
nur `build.yml` im Blick; `upload-artifact` kommt ausschliesslich in
`package.yml` vor und war deshalb übersehen worden. Behoben durch den Sprung
auf `actions/upload-artifact@v6`, die erste Fassung, die von sich aus auf
Node 24 läuft. v5 hatte Node 24 nur vorbereitet und lief standardmässig noch
unter Node 20. Die genutzten Eingaben (`name`, `path`,
`if-no-files-found`) sind unverändert.

@note Der Hinweis "The ubuntu-latest label will migrate to Ubuntu 26" im
Job "Linux (Ubuntu, GCC)" von `build.yml` war gewollt und keine offene
Warnung: `build-linux` blieb absichtlich auf `ubuntu-latest` (siehe
"AppImage-Build auf feste Ubuntu-Version gesetzt"). Dass er im AppImage-Job
nicht mehr erscheint, bestätigt die feste Version dort. Vom 26.10. bis
01.11.2026 lief auch `build-linux` fest auf `ubuntu-24.04`, seither wieder
auf `ubuntu-latest`, siehe "Qt-Version für neuere GCC anheben" unter
"Erledigt / Archiv".

### AppImage-Build auf feste Ubuntu-Version gesetzt (18.09.2026, erledigt 18.09.2026)

GitHub stellt das Runner-Label `ubuntu-latest` ab 19.10.2026 von Ubuntu
24.04 auf Ubuntu 26 um (Hinweis im Job "Linux AppImage", 18.09.2026; siehe
github.com/actions/runner-images, Issue 14748). Für `package-linux` in
`.github/workflows/package.yml` ist das relevant: Qt kommt zwar fertig über
`install-qt-action`, die Anwendung selbst wird aber mit Compiler und glibc
des Runners gebaut. Ein AppImage läuft nur auf Systemen mit mindestens
dieser glibc-Version; nach der Umstellung hätte es auf Systemen mit
Ubuntu-24.04-Basis, darunter Linux Mint 22, voraussichtlich nicht mehr
gestartet ("GLIBC_2.xx not found").

Umgesetzt:

- `package-linux` läuft fest auf `ubuntu-22.04`. Das ist die Basis von
  Linux Mint 21, der ältesten unterstützten Version (Nessies Entscheidung
  18.09.2026). Ein damit gebautes AppImage läuft auf Mint 21 und allem
  Neueren. Die Begründung steht auch als Kommentar im Workflow, damit die
  feste Version nicht als Versehen auf `ubuntu-latest` zurückgedreht wird.
- `build-linux` in `build.yml` bleibt auf `ubuntu-latest`. Dort geht es nur
  um Bauen und Testen; ein neuerer Compiler ist eine willkommene
  Frühwarnung, ähnlich wie der englische CI-Runner schon mehrere
  Locale-Fehler gefunden hat. Nachtrag 26.10.2026: Die Frühwarnung hat
  angeschlagen, Qt 6.7.0 baut mit dem GCC von Ubuntu 26 nicht mehr.
  `build-linux` stand deshalb vom 26.10. bis 01.11.2026 fest auf
  `ubuntu-24.04`; mit Qt 6.8.3 läuft er wieder auf `ubuntu-latest`, siehe
  "Qt-Version für neuere GCC anheben" unter "Erledigt / Archiv".

@note Auf 22.04 bauen GCC 11 und CMake 3.22 statt der neueren Versionen von
24.04. CMake erfüllt das `cmake_minimum_required(VERSION 3.21)`. GCC 11
kennt den grössten Teil von C++20, aber nicht alles (z. B. `<format>` erst
ab GCC 13). Nutzt der Code künftig ein Sprachmittel, das GCC 11 fehlt,
scheitert zuerst dieser Job — `build-linux` auf einem neueren Ubuntu bemerkt
es nicht.

@note Auch `ubuntu-22.04` wird GitHub irgendwann als Runner einstellen;
ein Termin war am 18.09.2026 nicht bekannt. Dann ist neu zu entscheiden,
welche Mint-Version die Untergrenze bildet.

### Unbekannte Depotnummern fallen beim Laden nicht auf (18.09.2026, behoben 18.09.2026)

Nachbefund zum Bugfix "Depotnummern im alten Format (Nummer - Bank)" unter
"Datenbankschema". `loadBuy()`, `loadSale()` und `loadDividend()` hängten
einen Depotwert, der nicht in `Documents.xml` steht, still als zusätzlichen
Eintrag an die Auswahl — mit dem Wert als item data — und wählten ihn aus.
`depotNumber()` lieferte ihn zurück, die Pflichtfeldprüfung war zufrieden,
der Datensatz liess sich unverändert wieder speichern. Der wesentliche
Grund, warum "8006189848 - ING diba" monatelang niemandem auffiel. Beim
Einlesen eines Belegs (`setFieldOk()`) war ein unbekannter Wert dagegen schon
seit 27.08.2026 ein Fehler (siehe "Unbekannte Depotnummer ist ein Fehler").

Behoben über `app/utils/DepotComboSelection.h` (header-only), das den bis
dahin dreimal nahezu zeichengleichen Ladecode ersetzt:

- Eine unbekannte Nummer bleibt sichtbar, als Eintrag
  `<Wert> (nicht in Documents.xml)`, trägt aber keine item data.
  `depotNumber()` liefert damit einen leeren String, und die bestehende
  Prüfung übernimmt den Rest: `onDepotNumberEdited()` setzt im Anschluss an
  das Laden das rote Symbol, `hasMissingRequiredFields()` sperrt das
  Speichern. Eine neue Prüfregel war nicht nötig.
- Das Symbol bekommt in `setFieldError()` einen eigenen Tooltip ("ist in
  Documents.xml nicht hinterlegt"), weil "Ungültige oder fehlende Eingabe"
  bei einem gespeicherten Wert in die Irre führt.
- Der Eintrag ist deaktiviert und lässt sich nach Wahl eines gültigen Depots
  nicht wieder anwählen. Vor jedem Laden und in `clearForm()` wird er
  entfernt, damit sich beim Durchblättern nichts ansammelt.
- Eine leere Depotnummer wählt jetzt in allen drei Views den Platzhalter.
  Kauf und Verkauf liessen bis dahin die Auswahl des zuvor geladenen
  Datensatzes stehen — ein fremdes Depot sah dann aus wie das eigene.

Zweiter Teil: die Meldung der Dividenden-Mengenprüfung erklärt "0 Käufe".
`DividendVolumeCheckResult` trägt dafür `otherDepotNumbers` (Depots, unter
denen Käufe der Aktie liegen, ohne das gewählte) und `buysOnOrAfterExDate`
(Käufe des gewählten Depots, die nach der Stichtagsregel nicht zählen).
`PresenterDividendEdit::validateInput()` hängt beides an die Meldung an,
aber nur, wenn kein einziger Kauf berücksichtigt wurde — ist mindestens
einer mitgezählt, liegt die Ursache woanders, und ein Hinweis auf andere
Depots würde eher in die Irre führen.

@note Nach der Depotnummer-Migration kommt der ursprüngliche Fall nicht mehr
vor. Beides bleibt als Absicherung für andere Wege zum selben Zustand: ein
Depot, das aus `Documents.xml` entfernt oder dort umnummeriert wird, oder
ein Kauf, der im falschen Depot erfasst wurde (Nessies Entscheidung
18.09.2026: "mit umsetzen").

### QSqlDatabase-Warnung am Ende jedes Testlaufs (27.08.2026, behoben 12.09.2026)

Am Ende jedes Testlaufs steht:

@code{.unparsed}
qt.sql.qsqldatabase: QSqlDatabase requires a QCoreApplication
@endcode

Sie erscheint, nachdem `main()` zurückgekehrt ist: die `QApplication` ist
schon abgebaut, und `Database` räumt als prozessweiter Singleton erst danach
seine Verbindung ab. Auf das Testergebnis wirkt sich das nicht aus, der Lauf
ist zu diesem Zeitpunkt vorbei.

Behoben in der Datenbank-Bibliothek (1.3.1): `Database` hält keine
`QSqlDatabase` mehr als Member. Die Verbindung wird über den neuen privaten
Helfer `connection()` für die Dauer des jeweiligen Aufrufs geholt und per
Wert zurückgegeben; `open()` und `close()` kapseln ihre lokale Instanz in
einen eigenen Gültigkeitsbereich, damit vor `removeDatabase()` keine Referenz
mehr offen ist. Der Destruktor ruft kein `close()` mehr auf — zu diesem
Zeitpunkt gäbe es nichts freizugeben, und genau dieser Aufruf war die Quelle
der Meldung.

@note Das ausdrückliche `close()` bleibt nötig, solange die
`QCoreApplication` lebt: `main()` tut es vor dem Ende, die Testziele in
`cleanupTestCase()`. Unterbleibt es, räumt Qt seine Verbindungsliste beim
Herunterfahren selbst ab — ohne Warnung, weil niemand mehr eine Referenz
hält.

@note Rein kosmetisch, aber die Warnung steht in jedem CI-Protokoll und
gewöhnt einen daran, die letzten Zeilen zu überlesen. Genau dort stünde eine
echte Meldung.

### Tausendertrennzeichen in Eingabefeldern (07.09.2026, behoben 08.09.2026)

Der zweite Teil desselben Fehlers: nach 1.21.5 war die abwegige Anzeige
"2,00E+03" weg, aus "20.02" wurde aber weiterhin 2002. `QDoubleValidator`
las den Punkt als Tausendertrennzeichen, ohne die Gruppengroesse zu pruefen,
und `QLineEdit` rief seinen `fixup()` beim Verlassen des Feldes auf --
`NumberParser`, der dieselbe Eingabe als unlesbar meldet, bekam sie nie zu
sehen.

Eine Regel, die an einer Stelle durchgesetzt und an einer frueheren umgangen
wird, ist keine Regel. Der Validator setzte den Parser ausser Kraft.

#### Beide Richtungen, sonst wirkt es nicht

`QLocale::RejectGroupSeparator` an der Locale des Validators -- eine Zeile in
`NumericFieldValidator.h`, weil die Fabrik aus 1.21.5 alle 31 Stellen
buendelt. Ein Punkt ist in einem Zahlenfeld damit gar keine zulaessige
Eingabe mehr.

Das allein waere aber ein Eigentor gewesen: die Anwendung schreibt selbst in
diese Felder, ueber `formatMoney()`/`formatVolume()`/`formatPrice()`, also
MIT Trennzeichen. Ihr eigener Text waere fuer ihren eigenen Validator
ungueltig geworden, und `fixup()` haette ihn beim ersten Durchtabben
angefasst -- genau die Mechanik, die den Fehler ausgeloest hat.

Deshalb laufen alle editierbaren Zahlenfelder jetzt ueber
`ValueFormatter::formatForInput(value, decimals)`. Die Funktion
verallgemeinert `formatPriceForInput()`, das am 06.09.2026 als
Einzelfall-Umgehung fuer den Preis am Auszahlungstag entstanden war; aus dem
Einzelfall ist die Regel geworden, und `formatPriceForInput()` ist nur noch
die benannte Kurzschreibweise fuer vier Nachkommastellen.

#### Wo das Trennzeichen bleibt

In Tabellen, Uebersichten und den nur anzeigenden Feldern -- Kurswert,
Endbetrag, Auszahlung, Gesamtgebuehren, Rendite. Dort ist es eine Lesehilfe
und wird nie zurueckgelesen. Die Trennlinie verlaeuft nicht zwischen "Geld
und Nicht-Geld", sondern zwischen "wird wieder eingelesen" und "wird nur
angesehen".

@note Sichtbare Aenderung fuer den Benutzer: ein Kauf zu 2500 Stueck steht
im Formular jetzt als "2500,0000" statt "2.500,0000". Bewusst in Kauf
genommen -- ein Feld soll das enthalten, was man selbst hineinschreiben
wuerde.

@note Mitgezogen wurden zwei Stellen ausserhalb der Formulare:
`ValueFormatter::formatExchangeRate()` (einziger Aufrufer ist das
Eingabefeld "Devisenkurs"; vierstellige Kurse gibt es, etwa beim
indonesischen Rupiah) und `ViewShareSplitEdit::formatRatioPart()`. Ein
Split-Verhaeltnis jenseits von 1.000 gibt es praktisch nicht -- aber eine
Ausnahme, die "praktisch nie" greift, ist genau die Sorte, die beim einen
Mal dann doch zuschlaegt.

### Wissenschaftliche Notation in Zahlenfeldern (07.09.2026, behoben 07.09.2026)

Nessie tippte 20.02 in ein Gebuehrenfeld, verliess es, und im Feld stand
2,00E+03.

Zwei Voreinstellungen von `QDoubleValidator` wirkten zusammen, keine davon
war im Projekt je ueberschrieben worden -- an keiner der 31 Stellen gab es
ein `setNotation()` oder `setLocale()`:

Erstens steht der Validator ohne Zutun auf `ScientificNotation`. Er haelt
"2,00E+03" damit fuer eine gueltige Zahl und darf sie auch selbst erzeugen.

Zweitens ruft `QLineEdit` beim Verlassen des Feldes `fixup()` des Validators
auf, wenn der Text nicht vollstaendig gueltig ist. Qt liest ihn dann mit der
Locale des Validators -- deutsch, Tausendertrennzeichen erlaubt -- und
schreibt ihn neu.

Fuer "20.02" hiess das: der Punkt gilt als Tausendertrennzeichen, die
Gruppengroesse wird nicht geprueft, es kommt 2002 heraus, formatiert mit den
zwei Nachkommastellen des Feldes in wissenschaftlicher Notation ergibt das
2,00E+03. Aus 20,02 EUR wurden 2000 EUR, ohne Meldung.

#### Warum es keine Folge von 1.21.4 war

Das Verhalten gab es seit jeher. Neu ist nur, dass es der mit 1.21.3
eingefuehrten Regel offen widerspricht: `NumberParser` meldet "20.02" als
unlesbar, der Validator schreibt es vorher still um. Der Parser bekommt die
Eingabe gar nicht mehr zu Gesicht -- eine Regel, die an einer Stelle
durchgesetzt und an einer frueheren umgangen wird, ist keine Regel.

#### Zentrale Fabrik statt 31 Einzelzeilen

`app/utils/NumericFieldValidator.h` (header-only) erzeugt alle Validatoren
und setzt ausnahmslos `StandardNotation`. Kurse, Gebuehren und Stueckzahlen
sind keine physikalischen Messwerte.

Zentral, obwohl es nur eine Zeile je Stelle waere: 31 Stellen in sechs
Formularen, eine davon zu vergessen faellt niemandem auf, bis jemand eine
Zahl eintippt, die der Validator umdeutet. Dieselbe Erfahrung wie mit den
sieben `parseDouble()`-Kopien -- und der spaeter noetige Zusatz
`RejectGroupSeparator` ist damit ebenfalls eine Zeile an einer Stelle.

@note Der Test prueft stellvertretend das Kaufformular. Eine Kopie je Dialog
wuerde nur dieselbe eine Zeile der Fabrik ein weiteres Mal pruefen; die
Gegenprobe im Test stellt sicher, dass ueberhaupt Zahlenfelder gefunden
wurden -- sonst liefe er auch dann gruen, wenn es keine mehr gaebe.

### Verwaistes Verzeichnis tests/widgets (05.08.2026, aufgeloest 11.09.2026)

`tests/widgets/` enthielt eine zweite Kopie von `tst_overviewtabwidget.cpp`,
hatte aber keine eigene `CMakeLists.txt` und wurde von der
Root-`CMakeLists.txt` nicht eingebunden. Die Datei wurde also nie
kompiliert; gebaut wurde nur die Kopie in `tests/forms/`.

#### Die Dublette war nicht identisch

Das ist der eigentliche Fund. Ein Vergleich vor dem Loeschen zeigte, dass die
TOTE Kopie die neuere war: sie enthielt zwei Testfaelle, die der lebenden
fehlten --
`test_populateOverview_dataTablesHaveGridSelectionStyle` und
`test_populateOverview_footerTableHasNoGridSelectionStyle`. Sie gehoeren zum
Feature "einheitliche Grid-Selektionsfarbe" (29.07.2026, Nessies Vorgabe) und
pruefen, dass jede `dataTable` das Selektions-Stylesheet aus `GridStyle`
traegt, die `footerTable` dagegen nicht -- sie ist `NoSelection`.

Geschrieben, committet, nie ausgefuehrt. Sechs Wochen lang.

Der Diff bestand aus genau zwei Hunks, beide reine Loeschungen: die tote
Kopie war eine echte Obermenge. Zusammenfuehren war deshalb nicht noetig,
sie hat die lebende per `git mv -f` ersetzt.

#### Was daran lehrreich ist

Ein Verzeichnis ohne `CMakeLists.txt` sieht aus wie Code, verhaelt sich aber
wie eine Textdatei. Wer dort einen Test ergaenzt, bekommt kein Signal --
weder einen Fehlschlag noch einen Erfolg. Der Autor der beiden Testfaelle
hatte keinen Grund anzunehmen, dass sie nicht laufen.

Das Feature selbst war in Ordnung: `OverviewTabWidget::buildFrozenTable()`
ruft `GridStyle::applySelectionStyle()` genau einmal auf, auf der
Datentabelle. Die Tests bestaetigen also bestehendes Verhalten, statt eine
Regression aufzudecken -- diesmal.

@note Keine CMake-Anpassung noetig: `GridStyle` ist header-only, das
Testziel kompiliert `OverviewTabWidget.cpp` ohnehin und hat `app/` im
Include-Pfad.

@note `app/widgets/GridStyle.h` fehlte in `app/CMakeLists.txt` -- funktional
ohne Belang (header-only), aber abweichend von der sonstigen Handhabung:
`ValueFormatter.h`, `NumberParser.h` und `NumericFieldValidator.h` stehen
dort. Am 12.09.2026 nachgetragen, damit der Header in der IDE auftaucht.

### ShareDetailsForm.cpp war toter Code (05.09.2026, geloescht 11.09.2026)

`ShareDetailsForm.cpp` und `ShareDetailsForm.h` sind entfernt. Sie standen
weder in `app/CMakeLists.txt` noch in einem Testziel, wurden also nirgends
kompiliert, und kein `#include` verwies auf sie.

Es war der Rest des ersten, ohne Abgleich mit der C#-Referenz gebauten
Anlaufs an der Aktien-Detailansicht -- Tabs fuer Stammdaten, Kaeufe,
Verkaeufe, Dividenden, Brokerages. Ersetzt hat ihn das MVP-Trio
`IViewShareDetails`/`PresenterShareDetails`/`ViewShareDetails`;
`MainWindow::openShareDetails()` oeffnet seit jeher `ViewShareDetails`.

Aufgefallen bei der Bestandsaufnahme der Kurs-Anzeigen (1.21.1): die Datei
enthielt ein knappes Dutzend Kurs-Formatierungen, die alle ins Leere
zeigten. Zwei davon waren nach dem damaligen Muster falsch -- sie haetten in
einem Rollout mitgezogen werden muessen, waeren sie noch in Gebrauch
gewesen. Genau daran zeigt sich der Preis von totem Code: er kostet bei
jeder Bestandsaufnahme Aufmerksamkeit, die er nicht verdient.

@note In derselben Lage war das Verzeichnis `tests/widgets/` — seit dem
11.09.2026 ebenfalls aufgeloest, siehe den eigenen Abschnitt weiter oben.
Dort steckte allerdings mehr drin als hier: zwei nie ausgefuehrte
Testfaelle.

### formatMoney/formatVolume lagen je View doppelt vor (05.09.2026, behoben 09.09.2026)

Fuenf Formulare hatten je eine eigene statische `formatMoney()`, Zeichen fuer
Zeichen dieselbe Zeile; vier davon zusaetzlich ein eigenes `formatVolume()`,
`ViewDividendEdit` noch ein `formatPercent()`. `ViewShareDetails`
formatierte in Lambdas, `PresenterShareDetails` in freien Funktionen einer
anonymen Namensraum-Gruppe. `ViewShareAdd` und `ViewShareEdit` riefen
`QLocale::toString()` direkt auf.

Beim Kurs-Rollout (1.21.1) bewusst liegengelassen: der Umbau waere
mechanisch, aber quer durch alle Formulare gegangen und haette den
eigentlichen Bugfix im Diff begraben.

#### Warum es sich gelohnt hat

Der Fall, der die Sache entschieden hat, stand schon damals im Archiv:
`PresenterShareDetails::formatVolume()` zeigte ZWEI Nachkommastellen,
waehrend alle anderen Kopien vier zeigten. Jahrelang, unbemerkt, in einer
Box, die "Anteile mal Kurs ergibt Bestandswert" rechnet -- ein Fondsbestand
von 168,50796 Anteilen erschien dort als 168,51, und die Gleichung ging
nicht auf.

Eine Abweichung dieser Art kann nur entstehen, wo es mehr als eine Kopie
gibt. Sie faellt auch nur dort nicht auf: wer eine der anderen sechs las,
hatte keinen Anlass nachzusehen.

#### Zuschnitt

`ValueFormatter` hat `formatMoney()`, `formatVolume()` und `formatPercent()`
bekommen; die lokalen Kopien samt Header-Deklarationen sind entfernt, rund
130 Aufrufstellen gehen jetzt ueber die zentrale Klasse.

Die Einheiten-Anhaengsel bleiben lokal. `PresenterShareDetails` und
`ViewShareDetails` haengen " EUR", " stk." und " %" an, je nach Tabelle
unterschiedlich; das ist keine Formatierung, sondern Beschriftung. Deren
Helfer sind zu Einzeilern geschrumpft, die nur noch die Einheit ergaenzen.

Der `QLocale`-Parameter der drei Helfer in `PresenterShareDetails` bleibt in
der Signatur, obwohl er nicht mehr gebraucht wird -- `ValueFormatter`
formatiert ueber die Standard-Locale, dieselbe, die dort hereingereicht
wurde. Ihn zu entfernen haette rund dreissig Aufrufstellen ohne inhaltlichen
Gewinn angefasst.

`MainWindow` steht weiterhin nicht auf der Liste: es formatiert durchgaengig
direkt ueber `locale.toString()`, teils mit Vorzeichen und Faerbung
verwoben. Das waere ein eigenes Vorhaben, kein Anhaengsel an diesen Umbau.

@note Drei tote `const QLocale`-Variablen sind dabei weggefallen, in
`ViewShareDetails` und `ViewShareAdd`. Sie wurden nur noch von den
entfernten Lambdas beziehungsweise den umgestellten Zeilen benutzt.

### Unlesbare Zahleneingaben in Kosten und Aktiensplits (07.09.2026, behoben 09.09.2026)

Nachzuegler zu 1.21.4: `ViewBrokerageEdit` und `ViewShareSplitEdit` waren
dort ausgenommen, weil beide keine Feldanzeige haben.
`ViewBrokerageEdit` besitzt zwar ein `FieldState`-Enum samt
`m_fieldStates`, beides wird aber nirgends gelesen; `ViewShareSplitEdit`
hat gar nichts ausser `showError()`.

Nessies Entscheidung (06.09.2026): dort KEINE Statussymbole nachbauen, eine
Meldung mit Feldnamen beim Speicherversuch reicht.

#### Warum dieselbe Methode hier etwas anderes liefert

`hasUnreadableFields()` gibt in diesen beiden Dialogen ANZEIGENAMEN zurueck
("Provision", "Verhaeltnis (neu)"), in den vier uebrigen dagegen
Feldschluessel. Der Grund ist der fehlende Anzeigeweg: dort markiert der
Presenter die Felder ueber `setFieldError()` rot und verweist in der
Meldung darauf, hier muss die Meldung die Felder selbst benennen.

Die Alternative waere gewesen, ueberall Schluessel zu liefern und in den
beiden Presentern eine Uebersetzungstabelle Schluessel-Anzeigename zu
fuehren. Verworfen (Nessies Entscheidung 09.09.2026, Variante A): das waere
eine zweite Quelle fuer dieselben Bezeichner neben den Feldbeschriftungen
der View. Doppelt gepflegte Bezeichner haben in dieser Reihe schon zweimal
Fehler erzeugt, zuletzt `PresenterShareDetails::formatVolume()`, das
jahrelang auf zwei Nachkommastellen stand, waehrend alle anderen vier
zeigten.

Der Preis ist eine Methode, die je nach Dialog etwas anderes bedeutet. Das
steht deshalb ausdruecklich in den Doxygen-Kommentaren beider Interfaces --
und es folgt der Bauweise, die `hasMissingRequiredFields()` dort schon
hatte: auch das liefert in diesen Dialogen Anzeigenamen.

#### Warum die Reihenfolge in validateInput() zaehlt

Die Pruefung steht vor den bestehenden Wertpruefungen. Ein unlesbarer Text
ergibt ueber `NumberParser` 0,0 und liefe sonst in "mindestens ein Wert ...
groesser als 0,00 EUR" beziehungsweise "Beide Seiten des Verhaeltnisses
muessen groesser als 0 sein" -- eine Begruendung, die nicht zutrifft,
waehrend etwas im Feld steht. Je ein Test haelt genau das fest.

@note Wie realistisch der Fall nach 1.21.6 noch ist: kaum. Der Validator
weist Buchstaben und Tausenderpunkte schon bei der Eingabe ab. Was bleibt,
ist das Netz fuer den Fall, dass die Anwendung selbst etwas in ein Feld
schreibt, das sie nicht zurueckliest -- zweimal binnen dreier Wochen
passiert (22.08.2026 und 06.09.2026).

### Unlesbare Zahleneingaben wurden nicht gemeldet (06.09.2026, behoben 07.09.2026)

Ein Feldinhalt, der keine gueltige Zahl ist, ergab ueber `NumberParser`
stillschweigend 0,0. Bei den Pflichtfeldern fiel das auf, weil sie damit als
fehlend galten -- allerdings mit der falschen Begruendung. Bei den
optionalen Feldern fiel es gar nicht auf: Gebuehren, Steuern und Rabatt
duerfen 0,00 sein.

Schlimmer noch: `onFeeEdited()`/`onTaxEdited()` setzten fuer einen solchen
Wert den GRUENEN Haken. Der Eingabe wurde also ausdruecklich bescheinigt, in
Ordnung zu sein, waehrend ihr Inhalt verworfen wurde. Eine Anzeige, die
falsche Sicherheit gibt, ist schlechter als gar keine.

#### Aufteilung der Zustaendigkeit

`IView*::hasUnreadableFields(QStringList&)` beantwortet, WELCHE Felder sich
nicht lesen lassen -- die View besitzt den Text, das ist ihre Sache. Was
daraus folgt, entscheidet der Presenter: rote Markierung ueber
`setFieldError()`, beim Speichern zusaetzlich Abbruch mit eigener Meldung.
Nessies Vorgabe (06.09.2026) war ausdruecklich "zustaendig ist der
Presenter"; genau diese Grenze bildet das Paar ab.

Bewusst rein virtuell und ohne Vorgabe-Implementierung: eine, die `false`
liefert, wuerde in einer vergessenen View lautlos "alles in Ordnung" melden
-- dieselbe Sorte Fehler, die behoben werden soll.

Bewusst KEINE Aenderung der Presenter-Signaturen. Geplant war, `onFeeEdited(
key, double)` auf den Rohtext umzustellen, damit der Presenter selbst
umwandelt. Noetig ist das nicht: `hasUnreadableFields()` beantwortet die
Frage zu jedem Zeitpunkt, nicht nur beim Verlassen eines bestimmten Feldes.
Das spart den Umbau von vier Slots samt aller Testaufrufe.

#### Zwei Abfragen, nicht eine

`markUnreadableFields()` markiert ALLE unlesbaren Felder und laeuft in
`validateInput()` -- beim Speichern soll die ganze Maske ihren Zustand
zeigen. `isFieldUnreadable(key)` prueft EIN Feld und laeuft in den
Live-Slots: beim Verlassen eines Feldes soll nicht die halbe Maske rot
werden, sondern das Feld, das der Benutzer gerade bearbeitet hat.

#### Was sich als unnoetig herausstellte

Angenommen war, dass fuer Menge, Kurs und Dividendensatz die
`editingFinished`-Verbindungen fehlen. Sie sind alle vorhanden. Und ihre
Live-Slots markierten unlesbare Eingaben schon vorher rot, weil sie auf
"> 0,0" pruefen und 0,0 durchfaellt -- nur mit der Begruendung "fehlt"
statt "unlesbar". Die eigentliche Luecke waren allein die optionalen
Felder.

#### Reichweite der Meldung

Die Meldung nennt die Feldnamen NICHT, sie verweist auf die roten
Markierungen und zeigt die erwartete Schreibweise ("1.234,56"). Der Grund
ist Vermeidung von Doppelpflege: eine Tabelle Feldschluessel-Anzeigename im
Presenter waere eine zweite Quelle neben den Beschriftungen der View. Fuer
`ViewBrokerageEdit` und `ViewShareSplitEdit`, die keine Markierungen haben,
wird sie sich nicht vermeiden lassen -- siehe "Offene Punkte".

@note Wie oft der Fall real auftritt, ist offen. Jedes Zahlenfeld traegt
einen `QDoubleValidator`, der Buchstaben schon bei der Eingabe abweist, und
die haeufigste echte Quelle -- das Tausendertrennzeichen -- ist seit 1.21.3
weg. Was bleibt, ist ein Netz. Zweimal binnen dreier Wochen (22.08.2026 und
06.09.2026) hat die Anwendung etwas in ein Feld geschrieben, das sie nicht
zurueckliest; theoretisch ist das Netz also nicht.

### Zahlenfelder verlieren Werte ab 1.000 beim Zuruecklesen (06.09.2026, behoben 06.09.2026)

Die Formulare schreiben ihre Eingabefelder ueber
`formatMoney()`/`formatVolume()`/`formatPrice()`, also mit deutschem
Gruppierungszeichen: aus 1003,0 wird "1.003,00". Gelesen wurde ueber
`parseDouble()`, und das ersetzte lediglich das Komma durch einen Punkt und
rief `toDouble()`. Das Gruppierungszeichen blieb stehen, aus "1.003,00" wurde
"1.003.00", `toDouble()` scheiterte, die Funktion lieferte 0,0 -- ohne
Feldfehler, ohne Meldung.

Ein Kauf zu 1.003,50 EUR je Stueck wurde damit korrekt angezeigt und beim
naechsten Speichern auf null zurueckgeschrieben. Bei den Gebuehrenfeldern ist
das besonders unangenehm, weil 0,00 EUR dort ein voellig gueltiger Wert ist:
nichts deutete auf den Verlust hin.

#### Ein Wiedergaenger

Derselbe Fehler war am 22.08.2026 schon einmal behoben worden -- damals auf
dem Beleg-Pfad, wo aus "1.234,56" die Zeichenkette "1,234,56" wurde.
`DocumentFieldValue::forNumericField()` entstand genau dafuer. Dass dieselbe
Schwaeche auf dem Lade-Pfad steckte, wo die Anwendung ihre eigenen Werte
schreibt und zurueckliest, fiel damals nicht auf. Der Fix an der einen Stelle
hat den Blick auf die andere eher verstellt: das Problem galt als erledigt.

#### Sieben Kopien, sechs davon falsch

`parseDouble()` lag als private statische Methode in fuenf Views vor, dazu in
`ViewShareAdd` eine dateilokale `saParseDouble()` und -- in derselben Datei --
noch einmal dieselbe Logik als Lambda in `recalcDerivedValues()`. Sieben
Fundstellen, sechs davon zeichengleich falsch.

Die siebte, `ViewShareSplitEdit::parseDouble()`, war als einzige richtig: sie
ging ueber `QLocale::toDouble()`, das die Gruppierung selbst versteht. Ihr
Kommentar behauptete allerdings, sie folge derselben Konvention wie
`ViewBrokerageEdit::parseDouble()`. Das stimmte nicht, und diese falsche
Zusicherung hat mit verdeckt, dass die anderen kaputt waren -- wer sie las,
hatte keinen Anlass nachzusehen. Ein Kommentar, der eine Gleichheit behauptet,
die es nicht gibt, ist schlimmer als gar keiner.

#### Die Regel

`app/utils/NumberParser.h` (header-only, wie `ValueFormatter` und
`ShareUpdateRules`) verallgemeinert den funktionierenden Weg. Streng deutsch,
Nessies Entscheidung: der Punkt ist ausnahmslos Tausendertrennzeichen, das
Komma Dezimaltrenner, "1.003" sind eintausenddrei. `QLocale::toDouble()`
prueft die Gruppierung mit, "204.71" und "1.5" sind damit keine gueltigen
Eingaben mehr, sondern gemeldete Fehlschlaege.

Die C-Schreibweise muss der Parser nicht koennen: was aus einem Beleg kommt,
uebersetzt `forNumericField()` vorher. Die Arbeitsteilung ist der Kern der
Loesung -- eine Zeichenkette hat genau eine Bedeutung, abhaengig davon, wo sie
herkommt, nicht davon, wie sie aussieht. Beide Regeln gleichzeitig auf
dieselbe Zeichenkette anzuwenden gaebe zwei Antworten auf "1.003".

Ein leeres Feld gilt als Erfolg mit dem Wert 0,0. Bei den optionalen Feldern
bedeutet "nichts eingetragen" null und darf keine Meldung ausloesen; fehlende
Pflichtfelder faengt weiterhin `hasMissingRequiredFields()` ab.

@note Nachtrag zum Locale: die alte Umwandlung war zufaellig
locale-unabhaengig -- sie ersetzte das Komma durch einen Punkt und wandelte
nach C-Konvention um. Seit `NumberParser` ueber `QLocale()` liest, haengen
die Views beim LESEN an der Standard-Locale, so wie sie beim SCHREIBEN schon
immer daran hingen. In der Anwendung ist das unkritisch, `main.cpp` setzt
Deutsch. In den Tests fiel dabei auf, dass `tst_buysform.cpp` als einziges
der acht Formular-Ziele `QLocale::setDefault(QLocale::German)` nie gesetzt
hatte: auf dem englischen CI-Runner las es "39,998" als 39998 und "1234,56"
als gar nichts, waehrend lokal alles gruen war. Genau der Fall, fuer den der
Eintrag "System-Locale-abhaengiges Zahlenformat" vom 23.07.2026 existiert.

Bewusst NICHT gemacht: `QLocale(QLocale::German)` fest in `NumberParser`
verdrahten. Das haette die CI-Empfindlichkeit beseitigt, aber Lesen und
Schreiben wieder an unterschiedliche Locales gehaengt -- `ValueFormatter`
formatiert ueber `QLocale()`. Genau diese Sorte Auseinanderlaufen von
Schreib- und Leseweg ist die Fehlerklasse, um die es hier die ganze Zeit
geht.

@note `parseDouble()` hat einen optionalen `bool* ok`-Parameter bekommen, der
noch von keiner Aufrufstelle ausgewertet wird. Er ist die Vorbereitung fuer
die Rueckmeldung unlesbarer Eingaben, siehe "Offene Punkte". Bewusst getrennt:
der Datenverlust ist ein Bugfix von wenigen Zeilen, die Meldearchitektur ein
Umbau ueber sechs Views, sechs Presenter und sechs Interfaces -- das eine
sollte nicht auf das andere warten.

@note `ValueFormatter::formatPriceForInput()` aus 1.21.2 war eine Umgehung
genau dieses Fehlers und ist seitdem technisch entbehrlich. Sie bleibt aus
einem Darstellungsgrund: in einem Feld, in das der Benutzer hineintippt, ist
ein Gruppierungszeichen ein Fremdkoerper. Die Begruendung im Dateikopf wurde
entsprechend umgeschrieben.

### Kurs beim automatischen Uebernehmen aus den Tageswerten (05.09.2026, behoben 06.09.2026)

`PresenterDividendEdit::applyDailyValuePriceAtPayday()` schrieb den aus
`daily_values` uebernommenen Schlusskurs mit
`QString::number(closingPrice, 'f', 2)` ins Feld: zwei Nachkommastellen,
obwohl das Feld einen Kurs enthaelt, und C-Konvention statt deutscher
Formatierung. Beim Laden derselben Dividende stand dort danach ein deutsch
formatierter, vierstelliger Wert.

Beim Kurs-Rollout (1.21.1) uebersehen, weil die Bestandsaufnahme nach
`toString(..., 'f', N)` suchte und diese Stelle `QString::number()`
verwendet. Merkposten fuer kuenftige Bestandsaufnahmen: beide Schreibweisen
suchen.

Warum `formatPriceForInput()` und nicht `formatPrice()`: der Wert geht in
ein `QLineEdit` und wird von dort ueber `parseDouble()` zurueckgelesen, das
an einem Tausendertrennzeichen scheitert. Ein per `formatPrice()`
geschriebener vierstelliger Kurs waere beim Speichern verschwunden -- der
Fix haette den Fehler verschlimmert, den er beheben soll. Siehe "Offene
Punkte", "Zahlenfelder verlieren Werte ab 1.000 beim Zuruecklesen".

Mitgezogen: `StubViewDividendEdit::setFieldOk()` in `tst_dividendform.cpp`
las den Wert mit `value.toDouble()` ein, also ebenfalls C-Konvention. Stub
und Presenter waren gemeinsam falsch, weshalb die deutsche Formatierung des
Feldes im Test nie auffiel. Der Stub bildet jetzt
`ViewDividendEdit::parseDouble()` nach statt einen eigenen Weg zu gehen --
ein Fake, der sich anders verhaelt als das Echte, deckt genau die Fehler
nicht auf, fuer die er da ist.

### Kurs-Anzeige durchgaengig mit vier Nachkommastellen (11.08.2026, behoben 05.09.2026)

Die Spalte Kaufkurs im Details-Dialog des Verkaufsformulars zeigte
`formatMoney()`, also zwei Stellen. Weil die Zeile als Gleichung mit Mal- und
Gleichheitszeichen aufgebaut ist, laedt sie zum Nachrechnen ein und ging
dabei nicht auf: 200,0000 Stk. mal angezeigte 48,59 EUR ergibt 9.718,00 EUR,
in der Summenspalte stand korrekt 9.719,00 EUR — der tatsaechliche Kurs
betraegt 48,595 EUR.

#### Warum daraus ein Rundumschlag wurde

Nessies Vorgabe (05.09.2026): das Konstrukt soll in allen Dialogen greifen,
damit eine spaetere Aenderung ueberall wirkt. Die Bestandsaufnahme ergab 26
Kurs-Anzeigen in acht Dateien — und zwei weitere Stellen mit exakt demselben
Fehler, die auf keiner Liste standen:

- Der Jahres-Tab der Kauf-Uebersicht. Die Spalte heisst "Kurswert", enthaelt
  aber `BuyObject::price()`, also den Kurs je Aktie. Der Kommentar im
  zugehoerigen Test sagt es ausdruecklich, die Formatierung tat es nicht.
- Der Vortag-Tooltip im Hauptfenster. Er zeigt "Anteile mal Kurswert-Entw.
  ergibt Gesamtaenderung" — wieder eine Gleichung, wieder mit einem
  zweistelligen Kurswert in der Mitte.

Dazu die Bestandsbewertungs-Boxen in `PresenterShareDetails`, die nach
demselben Muster gebaut sind (Anteile mal Kurs ergibt Bestandswert) und den
Kurs ebenfalls zweistellig zeigten.

#### Die Regel

`ValueFormatter::formatPrice()` bekommt jede Zahl, die der Preis einer
einzelnen Aktie ist: Kurs, Kaufkurs, Verkaufskurs, Vortageskurs, Dividende je
Anteil, Preis am Zahltag, Kurs vor und nach einem Ex-Tag, Kurse in
Chart-Tooltips. Nicht: Summen, Kurswerte im Sinne von Anteile mal Kurs,
Gebuehren, Steuern, Prozentwerte, Depotwerte, Stueckzahlen.

Mitgenommen wurde die Differenz zweier Kurse (Vortagsentwicklung je Aktie),
obwohl sie selbst kein Kurs ist: sie liegt auf der Kurs-Skala und steht in
denselben Gleichungen. Haette man sie ausgelassen, waere in der Vortag-Box
der Aktien-Details eine Subtraktion stehen geblieben, die nicht aufgeht.

Der Devisenkurs im Dividendenformular hat eine eigene Funktion bekommen,
`formatExchangeRate()`. Sie liefert heute dasselbe wie `formatPrice()`, aber
ein Waehrungsumrechnungskurs ist fachlich etwas anderes als ein Aktienkurs
(Nessies Vorgabe); aendert sich spaeter eine der beiden Konventionen, zieht
die andere nicht ungewollt mit.

#### Warum header-only

`ValueFormatter` ist eine Klasse mit zwei zustandslosen Einzeilern und ohne
Abhaengigkeiten ausser QLocale und QString — gleiche Bauweise wie
`ShareUpdateRules.h`. Eine eigene Uebersetzungseinheit haette in jedes
Testziel aufgenommen werden muessen, das irgendeine Form anfasst; der
Aufwand stuende in keinem Verhaeltnis zum Inhalt.

#### Kopfzeile des Details-Dialogs im Neuberechnungs-Fall

Im selben Dialog, deshalb im selben Commit (die uebrigen Bugfixes dieser
Runde sind Anzeigefehler derselben Maske, siehe unten). `showBuyDetails()`
beschriftete den Dialog anhand von `SaleBuyDetailSummary::editMode`, also
danach, ob ueberhaupt ein gespeicherter Verkauf geladen ist. Das ist beim
juengsten und beim aelteren Verkauf gleichermassen wahr — der Dialog
behauptete deshalb auch beim juengsten Verkauf, gespeicherte Werte zu
zeigen, obwohl er die Zuteilung dort live aus den Formularwerten neu rechnet
(Phase 2c).

Praktische Folge: aenderte man die Verkaufsmenge von 200 auf 150 und
oeffnete die Details, zeigte die Tabelle die Zuteilung fuer 150 Stueck unter
einer Ueberschrift, die sie als festgeschrieben auswies. Ausgerechnet der
eine Fall, in dem die Zahlen noch wackeln, war als endgueltig beschriftet.

`editMode` ist durch `FifoAllocationOrigin` mit drei Werten ersetzt:
`PreviewNewSale`, `RecalculatedLatestSale`, `StoredAllocation`. Der Presenter
kannte die Unterscheidung laengst — sie steckte in `m_isLastSale` und wurde
nur nicht nach aussen gereicht.

Bewusst ein Enum statt eines zweiten Flags: zwei Bools haetten die
Kombination "kein Edit-Modus, aber neu berechnet" zugelassen, die es fachlich
nicht gibt. Ein Zustand, den niemand je setzt, muss trotzdem von jedem Leser
geprueft werden.

Mitbehoben: der kursive Fuss-Hinweis haengt jetzt ebenfalls an der Herkunft
statt am fruehreren `editMode`. Der Satz "Vorschau nach FIFO: aelteste
Kaeufe des gewaehlten Depots zuerst" fehlte beim juengsten Verkauf, obwohl
genau dieser Fall live nach FIFO rechnet. Farben bleiben unveraendert; die
beiden Live-Faelle teilen sich die gedaempfte Farbe, weil in beiden das
Gezeigte vorlaeufig ist.

#### Was dabei nicht angefasst wurde

Die Eingabefelder fuer Kurse standen bereits auf vier Stellen — sie liefen
nur ueber `formatVolume()`, hiessen also falsch. Dort hat sich die Anzeige
nicht geaendert, nur der Name der aufgerufenen Funktion.

Zwei Felder waren die Ausnahme: "Preis der Aktien am Auszahlungstag" im
Dividendenformular hatte Vorgabewert und Validator auf zwei Stellen. Ein aus
den Tageswerten uebernommener Schlusskurs wurde dadurch beim Anzeigen
gerundet. Beides steht jetzt auf vier.


### Fehlendes pdftotext wird nicht als solches benannt (behoben, 03.09.2026)

Seit der Behebung oben meldet sich die Anwendung überhaupt, wenn `pdftotext`
fehlt. Was sie meldet, stimmt aber nicht: alle fünf Aufrufstellen zeigen
"PDF-Konvertierung fehlgeschlagen oder kein Text extrahierbar." — dieselbe
Meldung wie bei einem Beleg, aus dem sich kein Text ziehen lässt. Der Benutzer
sucht den Fehler dann beim Dokument statt bei der fehlenden Installation.

Bewusst nicht miterledigt: `PdfTextExtractor::finished(bool, QString)` trägt
keinen Grund mit sich, und ihn nachzurüsten heißt, alle fünf Aufrufstellen
anzufassen. Das ist ein eigener Commit.

Denkbare Wege, absteigend nach Aufwand: ein drittes Argument oder ein kleines
Ergebnis-Enum am Signal; ein `errorText()`-Abfrager, den die Aufrufstellen bei
`!success` heranziehen können; oder — am günstigsten — die Prüfung nach vorn
ziehen und beim Programmstart einmal melden, dass kein PDF-Wandler gefunden
wurde. Der Über-Dialog ermittelt das mit `pdftotext -v` bereits, nur sucht es
dort niemand.

#### Bevorzugter Weg: Prüfung beim Programmstart (Nessies Entscheidung, 27.08.2026)

Der dritte Weg ist gewählt. Er fasst `PdfTextExtractor` und die fünf
Aufrufstellen gar nicht erst an und beantwortet die Frage dort, wo sie
entsteht: bevor der Benutzer den ersten Beleg fallen lässt.

`MainWindow::checkAndLoadConfigurations()` hat das Muster bereits — der
Abschnitt "Sound files (non-critical — warn but don't disable controls)"
prüft die beiden Sounddateien, setzt bei fehlender Datei eine
`MessageType::Warning` in die Statusliste und schaltet die betroffene
Funktion ab, ohne `allOk` anzufassen. Ein fehlender PDF-Wandler ist derselbe
Fall: die Anwendung bleibt voll bedienbar, nur das Einlesen von Belegen
funktioniert nicht.

Die Ermittlung ist schon da. `AboutForm::pdftotextInfo()` ruft `pdftotext -v`
auf und unterscheidet dabei sogar zwischen Poppler und XpdfReader. Zwei
Voraussetzungen, bevor sie sich von `MainWindow` aus nutzen lässt: die Methode
ist heute `private static` und die von ihr gelieferte Struktur
`PdfConverterInfo` ist ein privat verschachtelter Typ. Beides müsste
öffentlich werden — oder, sauberer, die Ermittlung wandert nach
`app/utils/PdfTextExtractor` als zweite statische Funktion neben `extract()`,
und der Über-Dialog wird ihr erster Aufrufer statt ihr Eigentümer. Die zweite
Variante ist vorzuziehen: der Über-Dialog ist ein Anzeigefenster und kein
Ort, an dem Systemprüfungen wohnen.

@note Der Aufruf kostet Startzeit — `AboutForm::pdftotextInfo()` wartet bis zu
drei Sekunden auf den Prozess. Beim Öffnen eines Dialogs fällt das nicht auf,
im Startlauf schon. Die Wartezeit gehört beim Umbau deutlich kürzer gesetzt,
oder die Prüfung läuft asynchron und trägt ihre Meldung nach.

@note Die bestehende Fehlermeldung an den fünf Aufrufstellen bleibt dabei
unverändert stehen. Sie ist dann nicht mehr die einzige Auskunft, sondern die
zweite — wer die Startmeldung übersehen hat, bekommt beim Einlesen immer noch
einen Hinweis, nur eben weiterhin einen unspezifischen. Wen das stört, greift
zusätzlich zu einem der beiden anderen Wege.

#### Umgesetzt (03.09.2026)

Anders als beim Entwurf gedacht bleibt es nicht bei der Startmeldung. Die
Prüfung sitzt jetzt an sechs Stellen, und die fünf Aufrufstellen fragen sie
vor dem Umwandeln ab, statt einen aussichtslosen Prozess zu starten
(Nessies Entscheidung). Der Benutzer weiß damit an jedem Punkt, woran er ist.

#### Anhängen und Auswerten sind zwei Dinge (korrigiert 04.09.2026)

Der Riegel stand in den vier Presentern zuerst ganz oben in
`onDocumentSelected()` — mit der Begründung, ein halb gefülltes Formular mit
einem Pfad, zu dem nie etwas kommt, sei schlechter als eines, das unangetastet
bleibt. Das war falsch.

`onDocumentSelected()` macht zwei Dinge: das Dokument **anhängen** (Pfad,
Vorschau, Dublettenprüfung) und es **auswerten**. Nur das zweite braucht
`pdftotext`. Der Pfad landet unabhängig davon in der Datenbank, und die Felder
lassen sich von Hand füllen — ohne Wandler einen Beleg anzuhängen ist ein
vollkommen sinnvoller Vorgang.

Der Riegel oben nahm genau den weg: ohne `pdftotext` liess sich kein Beleg
mehr zuordnen. Keine Absicherung, sondern eine weggenommene Funktion.

Die Prüfung sitzt jetzt unmittelbar vor `m_pdfExtractor.extract()`, direkt
neben dem bereits vorhandenen Ausstieg für den Fall "nicht der jüngste
Kauf/Verkauf" — der genau dieselbe Form hat: anhängen ja, auswerten nein.

@note Aufgefallen an sechs fehlgeschlagenen Testfällen in `tst_salesform` und
den Geschwisterzielen. Sie prüfen, dass `onDocumentSelected()` den Pfad in die
View schreibt, und liefen gegen einen Rechner, auf dem `pdftotext` für die
Handprobe umbenannt war. Die Tests hatten recht: das Verhalten, das sie
festhalten, ist das richtige.

@note `MainWindow::handleDroppedDocument()` behält die Prüfung ganz oben. Dort
gibt es nichts anzuhängen — der Zweck dieses Wegs IST die Auswertung, sie
entscheidet erst, welcher Dialog überhaupt geöffnet wird.

Die Ermittlung ist von `AboutForm` nach `PdfTextExtractor` gewandert — zwei
neue statische Funktionen neben `extract()`:

| Funktion | Zweck |
| --- | --- |
| `converterInfo()` | Ermittelt einmalig Name, Version und Verfügbarkeit |
| `converterMissingMessage()` | Der Text, den alle sechs Stellen zeigen |

Die Struktur `PdfConverterInfo` heisst jetzt `PdfTextExtractor::ConverterInfo`
und hat ein drittes Feld bekommen: `available`. Vorher liess sich der Fall
"kein Wandler" nur daran ablesen, dass `name` auf dem Text "nicht gefunden"
stand — ein übersetzter Anzeigetext als Zustandsmerkmal, der bei jeder
Sprachumstellung gebrochen wäre.

#### Die Startmeldung ist zusätzlich modal (04.09.2026)

Eine Zeile im Meldungsbereich war für diesen Fall zu leise (Nessie): ohne
Wandler lässt sich keine einzige Belegfunktion benutzen, und wer die Zeile
beim Start überliest, sucht später an der falschen Stelle. Der Startlauf
zeigt deshalb zusätzlich ein `OwnMessageBox::critical`.

Der Eintrag im Meldungsbereich bleibt trotzdem stehen — nach dem Schließen
des Dialogs soll der Hinweis nicht spurlos verschwinden. Dieselbe Bauweise
wie `warnAboutSharesWithoutDailyValues()`.

@note Verzögert per `QTimer::singleShot(0, …)`. `checkAndLoadConfigurations()`
läuft mitten im Konstruktor; ein modaler Dialog erschiene sonst vor einem
noch leeren Hauptfenster, und der Benutzer sähe seinen Kontext nicht.

@note Gegated über `m_showStartupWarnings`. Beim ersten Anlauf war das
wirkungslos: das Kennzeichen setzte nur der Test-Konstruktor mit dem
`QNetworkAccessManager` auf `false`, und `tst_mainwindow` benutzt 36-mal den
Produktivkonstruktor. Der Dialog erschien in jedem dieser Tests und musste
weggeklickt werden — aufgefallen bei einer Handprobe mit umbenanntem
`pdftotext`. Siehe den nächsten Abschnitt.

#### Der Schutz vor modalen Start-Dialogen war Zufall (04.09.2026)

Dass die beiden bestehenden Start-Hinweise — Tageswert-Historie und
Split-Prüfung — die Tests nie gestört haben, lag nicht am Kennzeichen. Es lag
daran, dass ihr Text in diesen Tests leer bleibt und beide Methoden vorher
aussteigen. Kein Schutz, sondern Glück. Der PDF-Wandler-Dialog hat das
sichtbar gemacht, weil er diese Ausstiegsbedingung nicht hat.

Seit dem 04.09.2026 gibt es einen prozessweiten Freischalter:

@code{.unparsed}
static void MainWindow::setStartupDialogsEnabled(bool enabled);
@endcode

Vorgabe ist AUS. `main.cpp` schaltet ihn für die Anwendung ein; jedes
Testziel bleibt still, ohne selbst etwas tun zu müssen — auch ein künftig neu
angelegtes.

@note Die Richtung ist bewusst so herum. Die beiden Fehlermodi sind
unsymmetrisch: vergisst jemand die Zeile in `main.cpp`, fehlt ein Dialog —
ärgerlich, aber sofort sichtbar. Vergäße ein Testziel den umgekehrten Aufruf,
hinge es an einem Klick, den niemand macht, und die CI liefe in den
Zeitablauf statt in einen Fehlschlag. Ein Aussetzer ohne erkennbare Ursache
ist die teurere Sorte Fehler.

@note Der Test-Konstruktor setzt `m_showStartupWarnings` weiterhin hart auf
`false`. Das ist seit der Umstellung ohnehin die Vorgabe, bleibt aber stehen:
sein Verhalten soll nicht davon abhängen, was ein Testziel sonst noch
schaltet.

@note `tst_mainwindow.cpp` musste dafür nicht angefasst werden — das war der
Punkt der gewählten Richtung.

@note Die vier Aufrufstellen in den Dialogen zeigen über
`IView::showError()` ohnehin einen modalen Kasten. Ohne Kasten bleibt allein
`MainWindow::handleDroppedDocument()`, wo eine Statusmeldung genügt: der
Meldungsbereich liegt dort direkt unter dem Ablegefeld und ist im Blick.

@note `available == false` deckt zwei Fälle ab: `pdftotext` ist nicht
installiert, oder es antwortet in einer Form, aus der sich nichts lesen lässt.
Für die Reaktion ist das gleich, für den Wortlaut nicht — deshalb heisst die
Meldung "Kein PDF-Wandler gefunden" und nicht "Poppler ist nicht installiert".
Der zweite Satz wäre im zweiten Fall schlicht falsch.

@note Das Ergebnis wird in BEIDEN Richtungen gemerkt (Nessies Entscheidung).
Ein funktionslokales `static` sorgt für genau einen Prozessstart je
Programmlauf. Der Preis: wird `pdftotext` während des Betriebs
nachinstalliert, bemerkt die Anwendung das bis zum Neustart nicht — auch der
Über-Dialog zeigt dann weiterhin "nicht gefunden". Deshalb nennt die Meldung
den Neustart ausdrücklich; ohne diesen Zusatz stünde der Benutzer vor einer
Sperre, die er gerade beseitigt hat.

@note Kein zweiter Riegel in `extract()` (Nessies Entscheidung gegen
Redundanz). Die Vorprüfung liegt allein bei den Aufrufstellen. Der Preis: ein
künftiger sechster Aufrufer muss sie selbst mitbringen. Die Klassennotiz in
`PdfTextExtractor.h` sagt das ausdrücklich.

@note Die Wartezeit steht auf einer Sekunde statt drei. Dass der Über-Dialog
bisher schnell aufging, zeigt nur den Erfolgsfall — ein fehlendes Programm
meldet `FailedToStart` und wartet gar nicht. Die Schranke greift allein bei
einem vorhandenen, aber hängenden `pdftotext`, und `pdftotext -v` antwortet in
Millisekunden oder nie.

@note Keine CMake-Änderung nötig. Jedes Testziel, das `AboutForm.cpp`
kompiliert (`tst_mainwindow`, `tst_backupform`), kompiliert
`PdfTextExtractor.cpp` bereits mit. Das war der Grund, die Ermittlung in die
bestehende Klasse zu legen statt in eine neue Datei — nach der
`DocumentFieldNames`-Erfahrung diesmal vorher geprüft.

@note Weiterhin ungetestet, konsistent mit der Projektkonvention für
`QProcess`-getriebene `pdftotext`-Codepfade. `converterInfo()` liesse sich nur
mit einem von aussen setzbaren Programmnamen prüfen — dieselbe Naht-Frage wie
beim Prozesslebenszyklus, und dieselbe Antwort.

### Feldschlüssel-Tabellen sind an keiner Stelle geprüft (27.08.2026, erledigt 02.09.2026)

Zwischen `Documents.xml` und den Eingabemasken liegen zwei Übersetzungen, die
beide nur aus handgepflegten Tabellen bestehen und die niemand prüft. Fällt
eine davon aus, geht ein Wert lautlos verloren: der Parser findet ihn, aber
er landet nirgends.

@note Korrektur vom 02.09.2026: hier stand, die Statuszeile zähle einen
solchen Wert seit dem 27.08.2026 korrekt NICHT mehr mit. Das stimmt nur für
einen VERWORFENEN Wert — unbrauchbares Datum, unbekannte Depotnummer. Bei
einem unbekannten FELDSCHLÜSSEL meldete `setFieldOk()` Erfolg, und die
Statuszeile zählte weiter mit. Siehe den Abschnitt "Erste Tabelle" unten.

Aufgefallen beim Umbau der Statuszeile; ausdrücklich NICHT dort miterledigt,
weil es zwei eigene Prüfungen an anderer Stelle sind.

#### Erste Tabelle: XML-Name → Feldschlüssel der Maske

`Presenter*::xmlNameToViewField()` ist eine statische `QMap` im C++-Code, je
Formular eine eigene. Links steht der Tag-Name aus `Documents.xml`, rechts der
Feldschlüssel, unter dem die View ihr Widget in `m_inputWidgets` und ihr
Symbol in `m_statusLabels` ablegt:

```cpp
static const QMap<QString, QString> map = {
    { QStringLiteral("Date"),        QStringLiteral("date")        },
    { QStringLiteral("DepotNumber"), QStringLiteral("depotNumber") },
    ...
```

Ein Tippfehler auf der RECHTEN Seite — `"depotnumber"` statt `"depotNumber"` —
lässt `m_inputWidgets.value(field)` ins Leere greifen. Der Wert landet
nirgends, es gibt kein Symbol, das sich einfärben ließe, und der Fehler fällt
erst auf, wenn jemand einen Beleg einliest und sich wundert.

Der Loader von `Documents.xml` kann das nicht abfangen: `DocumentsConfig`
kennt nach dem Laden die Tag-Namen, aber nicht die Feldschlüssel der Masken.
Die entstehen erst, wenn der jeweilige Dialog seine Widgets aufbaut, und sind
je Formular verschieden — beim Programmstart existiert keiner dieser Dialoge,
es gibt also nichts zu vergleichen. Eine Startmeldung scheidet damit aus.

#### Der Befund war schlimmer als angenommen (02.09.2026)

Beim Entwurf der Prüfung stellte sich heraus, dass ein unbekannter
Feldschlüssel nicht nur unbemerkt bleibt, sondern aktiv als Erfolg gemeldet
wird. `ViewShareAdd::setFieldOk()` durchläuft für `"depotnumber"` folgenden
Weg:

- keiner der drei `qobject_cast`-Zweige greift, `m_inputWidgets.value(field)`
  liefert `nullptr`
- der `depotNumber`-Zweig greift nicht, der Schlüssel stimmt ja nicht
- `converted` bleibt unangetastet auf `true`
- `m_fieldStates[field] = FieldState::Ok` legt einen Phantom-Eintrag an
- `m_statusLabels.value(field)` ist `nullptr`, es erscheint also kein Symbol
- `return true`

Der Presenter zählt das als Treffer. Bei einem Tippfehler in einem Pflichtfeld
meldet die Statuszeile weiterhin "Analyse OK — 8/8 Pflicht", während der Wert
nirgends steht und an der Maske überhaupt kein Symbol auftaucht. Der am
27.08.2026 eingeführte Rückgabewert deckt den verworfenen Wert ab, den
unbekannten Schlüssel nicht.

Damit ist der Punkt kein reiner Test mehr. Ein Wächter am Anfang von
`setFieldOk()` und `setFieldError()` — Schlüssel weder in `m_inputWidgets`
noch in `m_statusLabels` — behebt das zur Laufzeit:

| Methode | Verhalten bei unbekanntem Schlüssel |
| --- | --- |
| `setFieldOk()` | `qWarning`, dann `false` statt `true` |
| `setFieldError()` | `qWarning`, dann Rückkehr; die Methode ist `void` |

@note Bewusst nur `qWarning`, kein `Q_ASSERT` im Debug-Build (Nessie,
02.09.2026). Ein Assert nähme die Anwendung wegen eines Konfigurationsfehlers
herunter, den sie sonst überlebt.

@note Der Wächter unterscheidet "unbekannt" von "bekannt, aber ohne Symbol".
`time` steht nur in `m_inputWidgets` und teilt sich das Symbol mit `date` —
`setFieldError("time", …)` kehrt weiterhin still zurück, das ist kein Fehler,
sondern schlicht nichts zu färben.

#### Der Test braucht dadurch keinen Zugriff auf die privaten Maps

Mit dem Wächter beantwortet `setFieldOk()` die Frage selbst. Der Test ruft für
jeden Wert der rechten Seite `setFieldOk(key, "")` auf und prüft auf `true`.
Der leere Rohwert ist dabei kein Kunstgriff, sondern die in `IViewShareAdd.h`
dokumentierte Aufrufart der Live-Validierung, die nur das Symbol setzt und den
Feldinhalt nicht anfasst. Ein `fieldKeys()`-Abfrager an der View, wie zuerst
erwogen, entfällt damit.

Vorausgesetzt ist nur, dass die Testdatei die linke Seite aufzählen kann:
`knownXmlNames()` und `requiredXmlNames()` sind dafür aus
`populateFromResult()` heraus in öffentliche statische Funktionen gewandert,
`xmlNameToViewField()` von `private` nach `public`. Inhalt unverändert.

#### Eine dritte Tabelle, beim Umbau beseitigt

`PresenterShareAdd::startParserForText()` führte für den Fall "kein Depot
erkannt" eine eigene, von Hand gepflegte Liste derselben acht Feldschlüssel,
um sie alle rot zu markieren. Sie war die einzige der drei Tabellen, gegen die
niemand etwas abgeglichen hat. Sie entsteht jetzt aus `requiredXmlNames()`
über dieselbe Übersetzung, die auch `populateFromResult()` benutzt, und kann
damit nicht mehr auseinanderlaufen.

@note Der Feldschlüssel `document` ist die vorgesehene Ausnahme: er steht
absichtlich nur in `m_statusLabels` und hat kein Eingabefeld, weil der Pfad
nicht aus einer Regel kommt, sondern über `setDocumentPath()`. In
`ViewShareAdd` kommt er nicht vor, in `ViewBuyEdit` schon. Der Wächter lässt
ihn durch — er prüft auf "in KEINER der beiden Maps", nicht auf "hat ein
Eingabefeld". `test_buyEdit_documentFieldKeyIsRegistered` pinnt genau diese
Kombination fest, damit der Wächter beim nächsten Umbau nicht versehentlich
strenger wird.

#### Vierter Satz Feldschlüssel: die Live-Validierung (02.09.2026)

Bei BuyEdit kam ein Satz hinzu, den ShareAdd nicht hat: die
Live-Validierungs-Slots in `PresenterBuyEdit` (`onDateEdited()`,
`onDepotNumberEdited()`, `onOrderNumberEdited()`, `onVolumeOrPriceEdited()`,
`onDocumentPathEdited()`) rufen `setFieldOk()`/`setFieldError()` mit fest
verdrahteten Schlüsseln auf, und `onFeeEdited()` bekommt seinen Schlüssel
sogar von aussen — aus vier `connectFee()`-Aufrufen im Konstruktor der View.

Diese Schlüssel stehen in keiner Tabelle und lassen sich nicht aufzählen, sind
also nicht wie die übrigen prüfbar. Der Wächter deckt sie trotzdem ab: er
sitzt in der View und wirkt unabhängig davon, woher der Schlüssel kam. Ein
Tippfehler in einem `connectFee()`-Aufruf erzeugt jetzt eine Warnung im
Protokoll, statt still eine Rückmeldung zu unterschlagen. Genau dafür ist der
Wächter der bessere Ort als ein Test.

#### Zweite Tabelle: verwendete Tag-Namen in Documents.xml

Die Gegenrichtung: ein Tag in `Documents.xml`, den kein Formular verarbeitet,
weil er in keiner `knownXmlNames`-Liste steht. Die Regel läuft, der Wert wird
gefangen und dann verworfen. Auch das meldet heute niemand.

Hierfür gibt es bereits das passende Testziel: `tst_documentsxml` liest die
ausgelieferte `app/config/Documents.xml` und lässt ihre Regeln über
anonymisierte Auszüge echter Belege laufen. Dort ließe sich ergänzen, dass
jeder verwendete Tag-Name von mindestens einem der vier Formulare in
`knownXmlNames` geführt wird. Voraussetzung: die vier Listen müssten von außen
erreichbar sein, heute sind sie `static const` innerhalb von
`populateFromResult()`.

@note Beide Prüfungen sind Tests, keine Startlauf-Prüfungen, und beide sind
unabhängig voneinander umsetzbar. Die erste ist die wichtigere: sie deckt den
Fall ab, bei dem ein Wert trotz greifender Regel nicht in der Maske ankommt.

#### Der Fund: currency war nirgends registriert (02.09.2026)

Bei DividendEdit hat die Prüfung geliefert, wofür sie gebaut wurde.
`PresenterDividendEdit::xmlNameToViewField()` bildet `Currency` auf
`currency` ab — `ViewDividendEdit` kannte diesen Schlüssel nicht, weder in
`m_inputWidgets` noch in `m_statusLabels`. `setFieldOk("currency", "USD")`
lief damit durch alle Zweige hindurch, meldete `true`, und die
Optional-Zählung nahm den Wert mit. Ein Statussymbol gab es nicht.

Funktional ging nichts verloren: die Währung kommt weiter unten über
`setForeignCurrency(isForeign, parsedCurrency)` doch noch an. Der Aufruf in
der Schleife war reine Zählung ohne Wirkung — eine Zählung, die etwas
bestätigte, das an dieser Stelle nicht stattfand.

@note Es ist derselbe Befund, der am 21.08.2026 schon einmal behoben wurde.
Der Devisenkurs war damals "als einziges beschreibbares Feld weder in
`m_statusLabels` noch in `m_inputWidgets` eingetragen"; `exchangeRatio` wurde
nachgetragen, `currency` — im selben Zeilen-Widget, direkt daneben — blieb
übrig. Zwei Felder, ein Fehler, eines davon behoben. Genau die Sorte Rest, die
ohne eine aufzählende Prüfung liegen bleibt.

Behoben durch Registrierung in `m_inputWidgets`, ohne eigenes Statussymbol
(Nessies Entscheidung, 02.09.2026): Devisenkurs und Währung teilen sich eine
Zeile und damit `fcStatus`. Zwei Schlüssel, die dasselbe Label beschreiben,
würden einander überschreiben — dieselbe Aufteilung wie bei `time`, das sich
sein Symbol mit `date` teilt. Gesetzt wird die Währung weiterhin von
`setForeignCurrency()`, weil dort auch der Haken
"Fremdwährungseingabe aktivieren" hängt, ohne den `onSave()` den Devisenkurs
verwerfen würde.

Verworfen wurden zwei Alternativen: einen generischen ComboBox-Zweig in
`setFieldOk()` einzubauen (er fügt bei unbekanntem Wert einen Eintrag hinzu
und widerspräche damit `setForeignCurrency()`, das eine unbekannte Währung
ausdrücklich ignoriert), und `Currency` aus `knownXmlNames()` zu streichen
(die Optional-Zählung wäre um eins gesunken, ohne dass ein Feld weniger
gelesen würde).

@note `ViewDividendEdit` hat als einziger Dialog einen dritten Eingang mit
einem Feldschlüssel: `setFieldHint()`, der Ersatzhinweis für den fehlenden
Ex-Tag bei Cortal Consors. Er hat denselben Wächter bekommen.

#### Die Kapitalertragssteuer kam bei Verkäufen nie an (02.09.2026)

Der zweite echte Fund, und der teurere. `PresenterSaleEdit` suchte den Tag
`CapitalGainsTax` — MIT s. `Documents.xml` kennt diese Schreibweise an keiner
Stelle:

| Schreibweise | Vorkommen in Documents.xml |
| --- | --- |
| `CapitalGainTax` | 15 |
| `CapitalGainsTax` | 0 |

Alle drei Depots, alle Belegarten: durchgängig ohne s. `PresenterDividendEdit`
hatte es richtig, `PresenterSaleEdit` nicht.

Die Folge: `populateFromResult()` schlägt den Wert unter einem Namen nach, den
die Ergebnis-Map nicht enthält, bekommt eine leere Liste und überspringt ihn.
Die Kapitalertragssteuer eines Verkaufsbelegs wurde damit **nie** ins Formular
übernommen. Der Parser findet sie durchaus — `tst_documentsxml` prüft das seit
Längerem und vergleicht den gefangenen Wert mit dem Beleg. Sie kam nur nie
dort an, wo sie hingehört.

Sichtbar war das für den Benutzer nur indirekt: das Feld blieb auf 0,00 mit
dem Info-Symbol "Wert fehlt noch — bitte manuell eingeben", und die
Optional-Zählung war dauerhaft eins zu kurz. Beides sah aus wie ein Beleg, der
die Angabe nicht enthält.

Behoben durch die richtige Schreibweise an beiden Stellen — in
`DocumentFieldNames::saleKnown()` und in
`PresenterSaleEdit::xmlNameToViewField()`. Die RECHTE Seite der Übersetzung
bleibt `capitalGainsTax`: das ist der Feldschlüssel der Maske, und der heisst
korrekt mit s. Genau diese Asymmetrie hat den Fehler so lange getragen — beide
Schreibweisen sind an ihrem Platz richtig, nur nicht an beiden Plätzen
dieselbe.

@note Gefunden hat ihn die Gegenrichtung der Prüfung, noch bevor sie als Test
geschrieben war: die Namensliste enthielt einen Namen, den keine
`Documents.xml` je liefert. Das ist der Fall, den die erste Prüfung
strukturell NICHT sehen kann — sie vergleicht die Tabellen mit der Maske, nicht
mit der Konfigurationsdatei. Ein Beleg dafür, dass die zweite Prüfung ihren
eigenen Wert hat und nicht nur die Umkehrung der ersten ist.

#### Kostenbelege werden von keinem Formular eingelesen (geklärt, 02.09.2026)

Beim Zuschnitt der Gegenprüfung fiel auf, dass `Brokerage` unter den vier
Belegarten keinen Abnehmer hat. `PresenterBrokerageEdit` besitzt überhaupt
keine Parse-Strecke — kein `PdfTextExtractor`, kein
`setFieldOk()`/`setFieldError()`, keine Feldschlüssel-Tabelle, und
`ViewBrokerageEdit` führt weder `m_inputWidgets` noch `m_statusLabels`.

Das ist so gewollt (Nessie, 02.09.2026). Die fachliche Begründung:

- Kosten fallen im Normalfall nur bei Käufen und Verkäufen an, und dort stehen
  sie auf dem Kauf- bzw. Verkaufsbeleg. Ausgelesen werden sie deshalb aus
  jenem Beleg, über `buyKnown()` bzw. `saleKnown()` — beide führen alle vier
  Kostenfelder.
- Bei Dividenden fallen keine Kosten an. Dass der Dividendendialog die
  Gebührenfelder nicht kennt, ist folgerichtig und kein Versäumnis.
- Die Kostenmaske ist für den Fall gedacht, dass es zu den Kosten gar keinen
  eigenen Beleg gibt. Ohne Beleg gibt es nichts zu parsen; der Benutzer trägt
  die Werte von Hand ein.

Die Direkte Dokumentenerfassung behandelt den Typ folgerichtig als nicht
unterstützt: `MainWindow::openCaptureDialog()` gibt für `DocumentType::Brokerage`
eine Statusmeldung aus und öffnet keinen Dialog (Vorgabe vom 27.07.2026).

@note Deshalb ist `test_fieldNames_everyBrokerageTagIsReadBySomeForm` bewusst
schwächer als seine drei Geschwister: es prüft nur, dass ÜBERHAUPT jemand
jeden Tag lesen kann (`buyKnown()` ∪ `saleKnown()`), nicht dass ein
zuständiges Formular es tut. Ein zuständiges gibt es nicht und soll es nicht
geben.

@note Aus diesem Abschnitt herausgelöst (12.09.2026): der Unterpunkt "Breite
Belegkennungen gewinnen gegen den Dialog-Fallback" fiel beim Nachgehen der
Brokerage-Frage oben auf, ist aber ein eigenes Thema und weiterhin offen. Er
steht deshalb unter "Offene Punkte".

#### Stand der Umsetzung — abgeschlossen mit 1.20.0 (02.09.2026)

| Formular | Wächter | Tests |
| --- | --- | --- |
| ShareAdd | erledigt | erledigt |
| BuyEdit | erledigt | erledigt |
| SaleEdit | erledigt | erledigt |
| DividendEdit | erledigt | erledigt |
| BrokerageEdit | entfällt | entfällt |
| Auslagerung nach `DocumentFieldNames` | erledigt | entfällt |
| Zweite Tabelle (`tst_documentsxml`) | entfällt | erledigt |

Drei Funde in fünf Runden, und zwei davon hätte keine der beiden
Prüfrichtungen allein gefunden:

| Fund | Gefunden von |
| --- | --- |
| `setFieldOk()` meldet Erfolg für unbekannte Schlüssel | Der Wächter selbst, beim Entwurf |
| `currency` in `ViewDividendEdit` nicht registriert | Vorwärtsprüfung: Tabelle gegen Maske |
| `CapitalGainTax` im Verkaufsformular falsch geschrieben | Gegenprüfung: Liste gegen Documents.xml |

@note Der letzte ist das Argument dafür, dass die zweite Prüfung ihren eigenen
Wert hat und nicht die Umkehrung der ersten ist. Die Vorwärtsprüfung
vergleicht die Tabellen mit der Maske und hätte `CapitalGainsTax` durchgelassen
— der Feldschlüssel `capitalGainsTax` ist ja korrekt registriert. Falsch war
die Seite, die auf die Datei zeigt.

@note `BrokerageEdit` entfällt in beiden Spalten: das Formular hat keine
Parse-Strecke, und das ist so gewollt. Siehe "Kostenbelege werden von keinem
Formular eingelesen".

Der Wächter wandert je Formular mit, nicht in einem Zug in alle vier Views
(Nessie, 02.09.2026) — so bleibt jede Runde für sich baubar und prüfbar. Alle
vier Runden gehen in einen gemeinsamen Commit.

#### Der Fall, der den Aufwand rechtfertigt: SaleEdit (02.09.2026)

Bei ShareAdd und BuyEdit heißen die Feldschlüssel fast durchgängig wie die
Namen im Beleg, nur klein geschrieben. Bei SaleEdit nicht: `Price` wird zu
`salePrice`, weil das Zielfeld in dieser Maske anders heißt. Damit ist
`"price"` in `ViewSaleEdit` ein UNBEKANNTER Schlüssel — und genau der Wert,
der bei einem Verkauf am meisten zählt.

Kopiert jemand die Tabelle von `PresenterBuyEdit` herüber, weil sie zu neun
Zehnteln gleich aussieht, ginge der Verkaufspreis still verloren: keine
Meldung, kein Symbol, und vor dem Wächter hätte die Statuszeile "Analyse OK"
gemeldet. `test_saleEdit_priceMapsToSalePriceNotPrice` prüft beide Seiten —
dass `Price` auf `salePrice` zeigt, und dass `"price"` vom Dialog
zurückgewiesen wird.

@note Der zweite Teil des Tests ist die interessantere Hälfte: er hält fest,
dass ein Feldschlüssel hier ABWESEND sein muss. Solche Zusagen gehen sonst
beim nächsten Vereinheitlichungsversuch als Erstes verloren.

#### Die Listen wohnen jetzt in DocumentFieldNames (02.09.2026)

Entschieden zugunsten eines abhängigkeitsfreien
`app/config/DocumentFieldNames.h/.cpp` (Nessie, 02.09.2026). Zwei Gründe:

Erstens beschreiben diese Listen `Documents.xml` und nicht die Masken — sie
gehören neben `DocumentsConfig`. Zweitens braucht `tst_documentsxml` sie für
die Gegenrichtung; lägen sie an den Presentern, müsste das Testziel vier
Presenter-`.cpp` samt `IView`, `IModel`, Models, `ShareSplitAdjuster`,
`SaleFifoAllocator`, `PdfTextExtractor` und `Parser` mitkompilieren. Heute
linkt es `DocumentsConfig`, `DocumentClassifier` und ParserLib, sonst nichts.

@note `xmlNameToViewField()` bleibt bei den Presentern. Die linke Seite dieser
Übersetzung beschreibt die Datei, die rechte die jeweilige Maske — und die
fällt je Formular anders aus (`Price` → `salePrice`, `DividendRate` → `rate`).
Das ist Wissen der Maske, nicht der Konfiguration.

@note Die vier Presenter behalten ihre `knownXmlNames()` / `requiredXmlNames()`
als schlanke Weiterleitungen. Formularcode fragt damit weiterhin sein eigenes
Formular, und die 27 Tests der vier Form-Ziele bleiben unverändert — das war
der Punkt: eine reine Verschiebung soll keine Testdatei anfassen.

@note Vier Listen, keine Ableitung. `shareAddKnown()` ist exakt `buyKnown()`
plus `Wkn`, `Isin` und `Name`; die Liste wird trotzdem ausgeschrieben. Eine
Ableitung würde stillschweigend mitziehen, sobald jemand die Kaufliste
erweitert, und niemand käme dabei auf den Gedanken, an "Aktie hinzufügen" zu
denken.

@note Beim Zusammentragen fiel eine Ungleichheit auf, die vorher auf vier
Dateien verteilt nicht sichtbar war: die Verkaufsliste führte
`CapitalGainsTax` MIT s, die Dividendenliste `CapitalGainTax` OHNE. Ich habe
das zunächst für den Stand von `Documents.xml` gehalten und als "kein Fehler"
vermerkt. Es war einer — siehe "Die Kapitalertragssteuer kam bei Verkäufen
nie an" weiter oben.

### Zurückbleibender pdftotext-Prozess (behoben, 27.08.2026)

Aufgefallen im Testlauf zum Statuszeilen-Umbau: nach den Dokument-Tests stand
im Protokoll

@code{.unparsed}
QProcess: Destroyed while process is still running.
@endcode

Es war nicht nur Lärm. Die Aufräum-Ereignisse dieser Prozesse lagen quer in
der Ereignisschlange und haben
`test_presenterShareAdd_populateFromResult_allFieldsTaken_reportsOk` beim
ersten Lauf gekippt (siehe TESTING.md, "Sichtbarkeit zugunsten der
Testbarkeit"). Im Test ist das über `QTRY_COMPARE` aufgefangen — am Symptom.
Die Ursache lag in `PdfTextExtractor` und betraf die laufende Anwendung
genauso.

#### Drei Befunde in einer Klasse

Alle drei hängen am selben Prozesslebenszyklus und sind in einem Zug behoben:

| Befund | Wirkung in der Anwendung |
| --- | --- |
| Destruktor war `= default` | Dialog während der Umwandlung schließen blockierte den GUI-Thread |
| Zweiter `extract()`-Aufruf überschrieb `m_process` | Text des VORIGEN Dokuments konnte unter dem neuen Namen ankommen |
| `FailedToStart` wurde nicht behandelt | Fehlendes `pdftotext` meldete gar nichts, die Statuszeile blieb stehen |

Zum ersten Punkt: der vom Compiler erzeugte Destruktor überließ den noch
laufenden `QProcess` dem `QObject`-Destruktor. Der ruft `kill()` und wartet
anschließend mit `waitForFinished()` OHNE Zeitschranke — im GUI-Thread.

Zum zweiten: der Header schrieb "eine Umwandlung zur Zeit" als Pflicht des
Aufrufers fest. Die vier Presenter halten sich nicht daran, zweimal zügig
hintereinander ein Dokument auswählen genügt. Der überschriebene Prozess lief
weiter, meldete sich über `sender()` zurück und löste ein zweites
`finished()` aus.

Zum dritten: `QProcess` meldet ein Programm, das sich gar nicht starten lässt,
ausschließlich über `errorOccurred(FailedToStart)`. `finished()` kommt in
diesem Fall nie — und damit kam auch `PdfTextExtractor::finished()` nie. Kein
Fehlerdialog, keine Statusmeldung; die Zeile blieb bei "Analysiere Dokument …"
stehen. Für eine frische Windows-Installation ohne Poppler ist das der
Regelfall, nicht der Ausnahmefall.

#### Die Klasse besitzt den Prozess jetzt vollständig

Die Sequenzierung ist keine Pflicht des Aufrufers mehr — die vier Presenter
und `MainWindow` bleiben unverändert:

- `extract()` bricht eine laufende Umwandlung ab und startet die neue. Die
  abgebrochene meldet nichts.
- `cancel()` (neu, öffentlich) bricht ab, ohne etwas zu melden. Ein Abbruch
  ist keine fehlgeschlagene Umwandlung, und wer abbricht, will das Ergebnis
  nicht mehr.
- Der Destruktor bricht ab. Es bleibt nichts zurück.
- `finished()` kommt höchstens einmal je `extract()`-Aufruf und nie für eine
  Umwandlung, die der Aufrufer längst ersetzt hat.

Das gemeinsame `stopProcess()` trennt zuerst die Verbindungen und tötet erst
danach. Andersherum löste `kill()` ein `finished()` mit Absturz-Status aus,
und der Aufrufer bekäme "fehlgeschlagen" gemeldet, wo in Wahrheit
zurückgezogen wurde. Getötet wird mit `kill()`, nicht `terminate()`:
`pdftotext` schreibt nach stdout und hat keinen Zustand, den ein sauberes
Herunterfahren retten würde — und `terminate()` erreicht unter Windows eine
Konsolenanwendung ohnehin nicht.

@note `cancel()` hat heute keinen Aufrufer. Aufgenommen, weil
`MainWindow::m_documentCaptureExtractor` so lange lebt wie das Fenster: dort
gäbe es sonst gar keinen Weg abzubrechen, während die Presenter ihren
Extractor beim Schließen des Dialogs mitnehmen.

@note `start()` steht in `extract()` bewusst als letzte Anweisung. Unter
Windows lässt ein fehlgeschlagenes `CreateProcess` `errorOccurred()` synchron
feuern, `finished(false, …)` kann also noch aus `extract()` heraus kommen.
Nach dem Aufruf darf nichts mehr `m_process` anfassen. Alle fünf
Aufrufstellen rufen `extract()` bereits als letzte Anweisung ihrer Methode
auf, für sie ändert sich dadurch nichts.

@note Kein automatisierter Test — die Projektkonvention, `QProcess`-getriebene
`pdftotext`-Codepfade nicht zu automatisieren, gilt weiter (siehe TESTING.md).
Prüfbar ist die Behebung am Protokoll: die Zeile "QProcess: Destroyed while
process is still running" verschwindet aus dem Testlauf.

### Analyse-Statuszeile und Feldsymbole (behoben, 27.08.2026)

Nach dem Einlesen eines Belegs konnte die Statuszeile "Analyse OK — 5/5
Pflicht" melden, während daneben ein Pflichtfeld ein rotes Fehlersymbol trug.
Beides stimmte für sich, maß aber Verschiedenes:

| | zählte | Ort |
| --- | --- | --- |
| Statuszeile | was der PARSER aus dem Beleg herausgeholt hat | `Presenter*::populateFromResult()` |
| Feldsymbol | was die MASKE mit dem Rohwert anfangen konnte | `View*::setFieldOk()` |

Aufgelöst ist der Widerspruch, indem `setFieldOk()` das Ergebnis der Übernahme
zurückmeldet und die Statuszeile nur noch zählt, was tatsächlich in der Maske
gelandet ist:

```cpp
if (m_view->setFieldOk(viewField, values.first().trimmed())) {
    ++found;
    if (requiredXmlNames.contains(xmlName)) ++requiredFound;
}
```

`setFieldOk()` liefert `false`, wenn ein nicht-leerer Rohwert nicht ins
Zielfeld passte — unbrauchbares Datum, unbrauchbare Uhrzeit, oder eine
Depotnummer, die nicht in `Documents.xml` steht. Die View ruft in diesem Fall
selbst `setFieldError()` auf; der Presenter passt nur noch seine Zählung an.
Pflicht- und Optionalfelder werden gleich behandelt: zwei Zähler in einer
Zeile, die Verschiedenes messen, wären derselbe Widerspruch eine Ebene tiefer.

#### Was die Statuszeile dadurch nicht mehr sagt

Sie unterscheidet nicht mehr zwischen "die Regel hat nicht gegriffen" und "die
Regel hat etwas Unbrauchbares gefangen". Für den Benutzer ist das richtig — er
will wissen, ob die Maske gefüllt ist. Beim Schreiben von Regeln für
`Documents.xml` ist es eine Einbuße, und die wird an der Stelle ausgeglichen,
wo hingeschaut wird: `setFieldError()` nimmt seit demselben Umbau den Rohwert
entgegen und zeigt ihn im Tooltip des Fehlersymbols an
(`Nicht verwertbar: „Schlusstag 04/02"`). Ohne Rohwert — so rufen es die
Aufrufe aus der Live-Validierung — bleibt es beim bisherigen, allgemeinen
Text.

#### Einheitliche Bauweise in allen vier Views

`ViewShareAdd::setFieldOk()` führte bereits einen lokalen Merker `converted`
und setzte den Feldzustand erst am Schluss. Die drei Editier-Dialoge setzten
das grüne Symbol dagegen ZUERST und riefen bei misslungener Umwandlung
mittendrin `setFieldError()` — das funktionierte nur, weil dieses das Symbol
wieder überschrieb, und ließ sich nicht als Rückgabewert ausdrücken. Alle vier
folgen jetzt demselben Muster: Merker, Rohwert in `rejected`, Feldzustand am
Schluss, ein Rückgabepunkt.

#### Unbekannte Depotnummer ist ein Fehler

Der Umbau hat einen zweiten, bis dahin unbemerkten Fall aufgedeckt: eine
Depotnummer aus dem Beleg, die in `Documents.xml` nicht hinterlegt ist, wurde
in **keiner** der vier Views gemeldet. `ViewShareAdd` und `ViewBuyEdit` ließen
die Auswahl still auf dem Platzhalter stehen — mit grünem Haken, und das
Speichern scheiterte später mit "Depotnummer fehlt". `ViewSaleEdit` und
`ViewDividendEdit` fügten den unbekannten Wert der Liste hinzu, womit eine
Depotnummer in der Datenbank landen konnte, die nirgends konfiguriert war.

Alle vier melden jetzt einen Fehler. Nessies Begründung (27.08.2026): die
Zuordnung wird für die Bestandsprüfung pro Depot gebraucht — die
Stückzahl-Plausibilitätsprüfung bei der Dividendeneingabe rechnet gegen den
Bestand des gewählten Depots am Ex-Tag und braucht dafür eine eindeutige,
gepflegte Zuordnung. Eine unbekannte Depotnummer ist damit kein Sonderfall,
den die Maske glattbügeln darf, sondern ein Konfigurationsfehler, den der
Benutzer in `Documents.xml` beheben muss.

@note Für `ViewSaleEdit` und `ViewDividendEdit` ist das eine Verschärfung:
Belege mit unbekannter Depotnummer ließen sich bisher speichern. Bereits
gespeicherte Datensätze bleiben unberührt — `loadSale()`/`loadDividend()`
nehmen einen anderen Weg als `setFieldOk()`.
Seit 18.09.2026 zeigen auch sie eine unbekannte Nummer als Fehler an und
sperren das Speichern, siehe "Unbekannte Depotnummern fallen beim Laden
nicht auf" unter "Erledigt / Archiv".

@note Der Feldschlüssel `document` hat absichtlich kein Eingabefeld: der Pfad
kommt über `setDocumentPath()`, `setFieldOk("document", QString())` setzt nur
das Symbol. Deshalb liefert `setFieldOk()` bei einem Schlüssel ohne
Eingabefeld `true` und nicht `false` — ein `false` hätte hier ein erfolgreich
geladenes Dokument rot markiert.

@note `populateFromResult()` ist in allen vier Presentern von `private` auf
`public` gewechselt. Anders war die geänderte Zählung von keinem Test
erreichbar: die Methode ist kein Slot, `QMetaObject::invokeMethod` kommt also
nicht heran, und der Weg über `onDocumentSelected()` bräuchte ein echtes PDF
samt `pdftotext` auf dem Runner.

### Bankerkennung: Mehrdeutigkeit ueber die Depotnummer (21.08.2026, behoben 25.08.2026)

`matchBankIndex()` nahm die ERSTE Bank, deren `BankIdentifier`-Regel
irgendwo im Text traf — geprueft wurde nur, DASS eine Depotnummer dastand,
nicht ob es die dieser Bank war. Das Attribut `BankIdentifierValue`, das
genau diese Nummer je Eintrag enthaelt, wurde fuer die Erkennung ueberhaupt
nicht herangezogen; es fuellte nur die Depotnummer-Auswahlfelder.

**Der belegte Fehlgriff.** DKB und Cortal Consors beschriften beide mit
"Depotnummer". Die DKB-Regel lautet `Depotnummer\s+([0-9]{1,9})`, die
Consors-Regel `Depotnummer\s+([0-9]{1,10})|Depotnummer:\s+([0-9]{1,10})`,
und die DKB steht in `Documents.xml` zuerst. Auf einer zehnstelligen
Consors-Depotnummer trifft die DKB-Regel ebenfalls: sie faengt die ersten
NEUN Ziffern und laesst die zehnte liegen, was fuer einen Treffer genuegt.
Jeder Consors-Beleg wurde daher der DKB zugeschlagen und mit deren Regeln
ausgewertet — andere Beschriftungen fuer Datum, Stueckzahl und Kurs, also
leere oder falsche Felder, ohne jeden Hinweis.

@note Die Doppelpunkt-Schreibweise war der Gegenbeweis: `Depotnummer: 0878…`
laesst die DKB-Regel scheitern, weil `\s` keinen Doppelpunkt frisst — erst
dadurch kam Consors ueberhaupt an die Reihe. Das erklaert, warum diese
Alternative in der Consors-Regel steht.

**Was ein Eintrag in Documents.xml bedeutet** (Nessies Klarstellung
25.08.2026, vorher nirgends festgehalten). Ein `<Bank>`-Element beschreibt
genau EIN DEPOT bei einer Bank, nicht die Bank im Allgemeinen:

- Die Regeln sind auf das Layout der Dokumente zugeschnitten, die dieses
  Depot erzeugt.
- Ein zweites Depot — auch bei einer bereits eingetragenen Bank — verlangt
  einen eigenen Eintrag. Beide tragen dann denselben `Name`, unterscheiden
  sich aber in `BankIdentifierValue`.
- Aendert eine Bank ihr Layout oder verlaengert ihre Depotnummern, gehoert
  die Regel dieses Eintrags nachgezogen. Dass die DKB-Regel auf neun Stellen
  begrenzt ist, ist deshalb kein Mangel, sondern Absicht.

Damit ist die Depotnummer das eineindeutige Merkmal, und ein HARTER
Vergleich ist nicht bloss zulaessig, sondern die einzig richtige Auslegung.

**Behoben** in `matchDepotIndex()` (so heisst die Funktion jetzt): ein Depot
gilt als erkannt, wenn seine `BankIdentifier`-Regel trifft UND die gefangene
Nummer der hinterlegten entspricht. Kein Normalisieren, kein Angleichen der
Laenge — weicht die Nummer ab, gehoert der Beleg zu einem Depot, das die
Konfiguration nicht kennt, und "nicht erkannt" ist die richtige Antwort.

Die Nummer wird ueber `extractFieldValue()` entnommen, also mit derselben
Auswahlregel wie im `ParserLib::Parser`. Das ist kein Schoenheitsgrund: die
Consors-Regel besteht aus zwei Alternativen, und je nach Schreibweise ist
Fanggruppe 1 oder Fanggruppe 2 gefuellt. Ein dritter, eigener Auswerter
waere genau die Bauform, die am 21.08.2026 schon einmal zu zwei uneinigen
Lesarten derselben Regel gefuehrt hat.

**Umbenennungen im selben Zug.** Die alten Bezeichner legten nahe, ein
Eintrag beschreibe eine Bank — was ein Teil des Grundes war, warum die
Erkennung die Depotnummer nie verglich:

| alt | neu |
| --- | --- |
| `BankEntry` | `DepotEntry` |
| `BankEntry::name` | `DepotEntry::bankName` |
| `BankEntry::identifier` | `DepotEntry::depotNumber` |
| `DocumentsConfig::findByName()` | `DocumentsConfig::findByDepotNumber()` |
| `DocumentClassifier::matchBankIndex()` | `matchDepotIndex()` |
| `Result::bank` / `bankMatched` | `Result::depot` / `depotMatched` |

`findByName()` ist dabei ersatzlos entfallen statt umbenannt: eine Suche
ueber den Banknamen liefert beim zweiten Depot derselben Bank
stillschweigend den erstbesten Eintrag. Im Anwendungscode gab es keinen
Aufrufer; gefaehrlich war sie trotzdem, weil sie einladend aussah.

Die XML-Datei bleibt unveraendert (`<Bank Name=… BankIdentifierValue=…>`).
Sie ist ein Konfigurationsformat im Feld; ein Schemawechsel waere ein Bruch
ohne fachlichen Gewinn. Die Zuordnung XML-Attribut zu Feldname steht in
`DocumentsConfig.h`. Aus demselben Grund heissen die `LoadResult`-Werte
weiterhin `BankAttributeError`/`BankElementError` — sie benennen das
XML-Element, nicht den C++-Typ.

**Neue Zusage beim Laden.** Zwei Eintraege mit derselben Depotnummer sind
ein Konfigurationsfehler und werden mit `LoadResult::DuplicateDepotNumber`
abgewiesen. Nicht stillschweigend uebergangen: welcher der beiden
Regelsaetze fuer einen Beleg gilt, waere sonst nicht mehr entscheidbar, und
eine halbierte Konfiguration liefert falsche Werte statt eines sichtbaren
Fehlers. `MainWindow` behandelt das wie jeden anderen Ladefehler und sperrt
die Bedienelemente.

**Nebenbefund: das Fixture war falsch.** `kCortalEur` in `tst_documentsxml`
trug die Consors-Depotnummer ohne ihre fuehrende Null. Solange nur die
Beschriftung geprueft wurde, war das folgenlos; mit dem Wertvergleich haette
der Beleg seinem eigenen Depot nicht mehr zugeordnet werden koennen, und der
Test haette einen Fehler gemeldet, den es nicht gibt. Korrigiert nach
Nessies Abgleich mit dem Original. Die Zeile "Netto zugunsten Konto …" traegt
eine Konto-, keine Depotnummer und bleibt wie sie ist.

@note Lehre: ein Fixture, das an der entscheidenden Stelle von der
Wirklichkeit abweicht, prueft nicht die Wirklichkeit. Der Unterschied fiel
erst auf, als eine Aenderung genau diese Stelle zur Entscheidungsgrundlage
machte — vorher haette ihn niemand bemerken koennen.

**Verhaltensaenderung, die man kennen muss.** Ein Beleg aus einem noch nicht
eingetragenen Depot wird nicht mehr erkannt, auch wenn die BANK in
`Documents.xml` steht. Der Dialog markiert dann alle Pflichtfelder rot, wie
bei einer unbekannten Bank. Das ist ehrlicher als die frueher moegliche
falsche Zuordnung, aber es ist eine Aenderung: wer ein Depot eroeffnet, muss
die Datei erweitern. Die Meldung beim Ablegen per Drag&Drop nennt die
Depotnummer deshalb ausdruecklich als Ursache — ohne den Zusatz suchte der
Benutzer den Fehler an der falschen Stelle.

**Geprueft** in drei Testzielen. `tst_documentclassifier` deckt die Regel
selbst gegen ein synthetisches Fixture ab, das DKB und Consors mit ihren
echten Regeln nachbaut; `tst_documentsconfig` die Duplikatspruefung und
`findByDepotNumber()` an zwei Depots derselben Bank; `tst_documentsxml` die
Zuordnung gegen die AUSGELIEFERTE `Documents.xml` und die nachgebauten
Belegtexte. Nur das dritte kann belegen, dass die Regel auf Nessies Belegen
greift — ein synthetisches Fixture beweist, dass die Regel stimmt, nicht dass
sie passt.

**Im Feld bestaetigt am 26.08.2026.** Alle drei Testziele liefen auf beiden
CI-Plattformen durch, und Nessie hat anschliessend echte Belege durch die
Direkte Dokumentenerfassung geschickt: sie werden ihrem jeweiligen Depot
zugeordnet, soweit die Belegart vorliegt. Zugleich hat er die bereits
erfassten Consors-Dividenden gegen die Belege gehalten — kein falscher
Zahltag, also keine Altdaten aus der Zeit der Fehlzuordnung (siehe
"Consors-Themen", Punkt 3).

@note Dieser Schritt war nicht verzichtbar, obwohl die Testziele gruen waren.
Sie arbeiten auf NACHGEBAUTEN Belegtexten — abgetippt aus anonymisierten
Screenshots, formatiert wie `pdftotext -layout` sie liefern sollte. Der Weg
davor bleibt darin unabgedeckt: echtes PDF, echter `pdftotext`-Aufruf, echte
Zeichenkodierung. Was ein Testlauf zusichern kann, ist die Richtigkeit der
Regel, nicht die Richtigkeit der Annahme ueber ihre Eingabe.

@note Eine Pruefung dort verdient Erwaehnung, weil sie leicht als ueberfluessig
erscheint: `test_bankDetection_dkbRuleStillMatchesConsorsDocument` haelt fest,
dass die DKB-Regel auf dem Consors-Beleg SEHR WOHL trifft — nur eben mit der
falschen Nummer. Ohne sie waere die Gegenprobe mehrdeutig: sie waere auch dann
gruen, wenn die DKB-Regel gar nicht mehr anschluege, und die Umstellung haette
ihre Rechtfertigung verloren.

### Aktiensplits werden nicht behandelt (wichtig, 06.08.2026, vollstaendig umgesetzt 25.08.2026)

Die Anwendung kennt keine Aktiensplits. Solange nur der heutige Kurs
betrachtet wird, fällt das nicht auf — sobald aber historische Kurse gegen
historische Käufe gerechnet werden, bricht es auf.

Im Feldtest zeigte der Depotwert-Chart zwei scheinbar unerklärliche Sprünge.
Ursache war Alphabet Inc. Cl. A: Der Kauf vom 18.03.2020 ist mit einem Kurs
NACH dem Split eingetragen (48,60 Euro), die Tageswerte jener Zeit sind aber
nicht split-bereinigt und stehen bei rund 1.003 Euro. Zwischen dem Kauf und
dem tatsächlichen Split am 18.07.2022 wurde die Position dadurch mit dem
Zwanzigfachen bewertet; am Splittag endete das schlagartig, ohne dass eine
Transaktion stattgefunden hätte.

Eine Lösung bräuchte eine Split-Tabelle je Aktie (Datum und Verhältnis) und
eine Umrechnung überall dort, wo historische Kurse gegen Transaktionen
gerechnet werden. Betrifft Datenmodell, Parser, Grid und Chart gleichermassen
und ist als eigenes Feature zu behandeln. Nessies Einschätzung 06.08.2026:
schnellstmöglich umsetzen.

@note Als Sofortmassnahme wurde der konkrete Fall behoben, indem die
Tageswerte der betroffenen Aktie gelöscht und neu abgerufen wurden — die
Quelle lieferte sie split-bereinigt. Als tragende Lösung taugt dieser Weg
aber NICHT, und zwar aus einem Grund, der über die naheliegenden hinausgeht:
er funktionierte nur, weil der Kauf bereits in Stück NACH dem Split erfasst
war. Bei einem echten Split einer gehaltenen Position bucht die Bank ein
Vielfaches an Stücken ein, während `buys.volume` die ursprüngliche Zahl
behält; bereinigte Kurse allein liessen den Bestand dann auf einem
Zwanzigstel stehen und den heutigen Depotwert entsprechend zu niedrig
erscheinen. Kurshistorie UND Kaufdatensätze müssen gemeinsam angepasst
werden. Hinzu kommen: die Quelle liefert nur begrenzte Historie (was sie
nicht mehr hergibt, ist nach dem Löschen verloren), ein Split wird nirgends
gemeldet und muss selbst bemerkt werden, Aktien mit Update-Typ "Nur Kurs"
oder "Kein Update" haben gar keinen Abrufweg, und ob eine Quelle überhaupt
bereinigt liefert, ist je Anbieter unterschiedlich.

**Entscheidungen 07.08.2026 (Nessie):**

1. Die Datenbank behält durchgehend die Beleg-Wahrheit — keine physische
   Umschreibung von `buys`/`sales`/`daily_values` bei einem erfassten
   Split. Die Umrechnung auf heutige Stücke passiert ausschliesslich zur
   Laufzeit über `ShareSplitAdjuster`, siehe "ShareSplitObject /
   ShareSplitRepository / ShareSplitAdjuster" unter "Repository-Schicht".
2. Editier-Dialoge zeigen immer den Beleg, mit einem Hinweis auf den
   Splittag ("Split 20:1 am 18.07.2022 — entspricht 100 Stück à 50,15 €").
   Grid, Charts und Detailansicht zeigen bereinigt.
3. `prices_adjusted` wird je Split gespeichert, nicht je Aktie.
4. Umfang: nur echte Splits und Reverse-Splits. Spin-offs und
   Kapitalmaßnahmen mit Barkomponente sind fachlich etwas anderes (der Wert
   ist dabei NICHT invariant) und ausdrücklich nicht Teil dieses Features —
   siehe "Spin-offs und Kapitalmaßnahmen mit Barkomponente nicht
   abgedeckt" unten.
5. Bruchstücke aus Reverse-Splits (Barauszahlung von Spitzen durch die
   Bank) werden nicht als eigenes Feature abgebildet — lassen sich aber
   ohne neuen Code über einen normalen Verkauf erfassen, siehe
   "Bruchstücke bei Reverse-Splits nicht abgedeckt" unten.

**Phasenplan:**

| Phase | Inhalt | Stand |
| --- | --- | --- |
| 1 | Schema (`share_splits`), `ShareSplitObject`, `ShareSplitRepository`, `ShareSplitAdjuster` + Tests. Keine sichtbare Änderung. | ✅ umgesetzt 07.08.2026 |
| 2a | Anwendung in `ShareCalculator` — Grid, Footer und `ShareDetailsForm` rechnen jetzt split-bereinigt. | ✅ umgesetzt 07.08.2026 |
| 2b | Anwendung in `ModelPortfolioChart`/`ModelChart` — Depotwert- und Aktien-Chart rechnen jetzt beide split-bereinigt. | ✅ umgesetzt 07.08.2026 |
| 2c | FIFO-Verkaufszuteilung (`PresenterSaleEdit`/`ModelSaleEdit`). Neue gemeinsame Klasse `SaleFifoAllocator` ersetzt die vormals dreifach duplizierte Zuteilungslogik; Edit-Zweig berechnet FIFO beim Bearbeiten des jüngsten Verkaufs jetzt neu, statt gespeicherte `SaleBuyDetails` unverändert zu übernehmen. | ✅ umgesetzt 07.08.2026 |
| 3a | `ShareSplitsForm` — eigene MVP-Triade, fünfter Stift-Button in `ViewShareEdit` (GroupBox "Allgemein"), Split-Hinweis neben dem Button | ✅ umgesetzt 08.08.2026 |
| 3b | Split-Hinweis in den Editier-Dialogen `ViewBuyEdit`/`ViewSaleEdit` | ✅ umgesetzt 09.08.2026 |
| 3c | Übersichtstabellen: Split-Marker je Zeile, Korrektur der Stückzahl-Summenzeile in `ViewBuyEdit`, `ViewSaleEdit`, `ViewDividendEdit` und `ViewShareDetails` (Gewinne/Verluste + Dividenden); Anteile-Summe der Dividenden-Fusszeile als "-"; Split-Hinweis der Editier-Dialoge in Orange | ✅ umgesetzt 11.08.2026 |
| 4a | "Prüfen"-Knopf im Split-Dialog (`SplitPriceJumpDetector`): vergleicht auf Nutzeraktion hin die Kurshistorie um den Ex-Tag, setzt bei eindeutigem Ergebnis automatisch den `prices_adjusted`-Haken. Siehe "Automatische Erkennung split-bereinigter Kurshistorie" unten. | ✅ umgesetzt 14.08.2026 |
| 4b | Automatische Nachprüfung des `prices_adjusted`-Zustands nach jedem Tageswert-Abruf (Kurssprung um den Splittag vergleichen) + Startmeldung bei Widerspruch, analog `warnAboutSharesWithoutDailyValues()`. Ursprünglich zugunsten von 4a zurückgestellt (13.08.2026) — auf Nessies Wunsch 20.08.2026 doch umgesetzt, siehe "Automatische Nachprüfung nach Tageswert-Abruf" unten für die Begründung, warum das der ursprünglichen Zurückhaltung nicht widerspricht. | ✅ umgesetzt 20.08.2026 |

---

### Split-Verhaeltnis: Notation der Bankmitteilungen (11.08.2026, Hinweistext umgesetzt 13.08.2026, restliche Punkte 25.08.2026)

Bankmitteilungen zu Splits nennen ueblicherweise das Zuteilungsverhaeltnis in
der Form "1:19" — je einem gehaltenen Stueck werden 19 ZUSAETZLICHE
eingebucht. Die Anwendung erwartet das Umrechnungsverhaeltnis, hier also 20.
Im Feldfall Alphabet wurde 19 eingetragen; der Fehler ist systematisch immer
genau eins zu klein.

Drei Massnahmen waren denkbar, alle im Split-Dialog:

- **Umgesetzt (13.08.2026):** Ein Hinweistext, der beide Notationen benennt.
  Erste Fassung war ein dauerhaft sichtbares Label unter der Umrechnungszeile
  (`QLabel`, eigene Grid-Zeile in `createSplitDataGroup()`); wirkte im Dialog
  zu aufdringlich (Nessies Einwand 13.08.2026) und wurde durch einen Tooltip
  auf dem Umrechnungs-Feld ersetzt (`m_factorPreview->setToolTip()`), analog
  zum bestehenden Tooltip auf "Kurshistorie" direkt darunter. Text mit
  explizitem Zeilenumbruch nach dem ersten Satz (`\n` im `tr()`-String — Qt
  rendert das im nativen Tooltip als Umbruch, kein Rich-Text noetig). Reine
  Textaenderung, kein Interface- oder Modellzugriff noetig, deshalb ohne
  eigenen Test (der Text ist statisch und immer sichtbar).
- **Teilweise umgesetzt (22.08.2026):** Eine Plausibilitaetspruefung gegen die
  eigenen Daten: Bestand vor dem Ex-Tag mal Faktor gegen die Stueckzahl auf
  spaeteren Verkaufsbelegen. Im Feldfall haette das den Fehler sofort
  gemeldet — Bestand 10 mal 19 ergibt 190, der Verkaufsbeleg lautet auf 200.
  Kein Parsen noetig. Verwandt, aber NICHT dasselbe wie der "Prüfen"-Knopf
  (`SplitPriceJumpDetector`, siehe "Automatische Erkennung split-bereinigter
  Kurshistorie" unten): dieser prueft die Kurshistorie gegen den
  eingetragenen Faktor, nicht den Bestand gegen spaetere Verkaufsbelege.
  Umgesetzt sind seit dem 25.08.2026 alle fuenf Pruefzeitpunkte
  (`SplitRatioChecker` und `SplitAudit`, siehe "Plausibilitaetspruefung des
  Split-Verhaeltnisses" weiter oben); die Reihenfolge und die Begruendung
  dazu stehen in der Arbeitsliste weiter unten in diesem Archiv.
- **Umgesetzt (25.08.2026):** Warnung, wenn der Ex-Tag in der Zukunft liegt,
  und — wirksamer — das Ende der Vorbelegung mit dem heutigen Datum. Der
  Dialog schlug das aktuelle Datum vor; im Feldfall wurde es unveraendert
  uebernommen und stand als 10.08.2026 in der Datenbank. Siehe
  "Plausibilitaetspruefung des Split-Verhaeltnisses" weiter oben, Abschnitt
  "Punkt 5".

Ebenfalls erwogen (13.08.2026) und bewusst zurueckgestellt: die Eingabe von
"neu:alt" auf "alt:neu" zu drehen, um sich an die Bank-Schreibweise "1:19"
anzunaehern. Loest das eigentliche Problem nicht — "19" in der Bankmitteilung
ist die ZUSAETZLICHE Stueckzahl, nicht die neue Gesamtzahl; das Delta-vs-
Gesamt-Missverstaendnis besteht unabhaengig von der Feldreihenfolge weiter.
Ein Modell, das stattdessen "alt" + "zusaetzlich" abfragt und "neu" daraus
berechnet, wuerde den Fehler strukturell verhindern, aendert aber
`IViewShareSplitEdit::ratioNew()`/`ratioOld()` und damit mehr als nur den
Hinweistext — eigenes Feature, falls gewuenscht.

@note Ein Parser fuer die Split-Mitteilung haette hier nicht geholfen — im
Dokument steht woertlich "1:19". Siehe "Parsing von Split-Mitteilungen der
Banken pruefen".

---

### Automatische Erkennung split-bereinigter Kurshistorie ("Prüfen"-Knopf, 13.08.2026, Layout korrigiert 14.08.2026)

Der Haken "Kurshistorie vor dem Ex-Tag liegt bereits split-bereinigt vor"
(`prices_adjusted`, siehe "ShareSplitObject / ShareSplitRepository /
ShareSplitAdjuster" oben) musste bislang von Hand eingeschätzt werden.
Nessies Vorschlag 13.08.2026: die App soll selbst in den gespeicherten
Tageswerten nachsehen, ob rund um den Ex-Tag ein Kurssprung erkennbar ist.

**Bewusst kein automatischer/stiller SCHREIBender Lauf.** Erwogen war
13.08.2026, die Prüfung automatisch nach jedem Tageswert-Abruf laufen zu
lassen und bei Widerspruch eine Startmeldung zu zeigen (Phase 4b im
Phasenplan oben) — zunächst zugunsten dieses expliziten "Prüfen"-Knopfs
zurückgestellt, den der Nutzer selbst betätigt. Grund war dieselbe
Zurückhaltung gegenüber stillen Korrekturen gespeicherter Daten wie bei
`ShareUpdateRules` (siehe dort). Nessies eigene Spezifikation vom 13.08.2026:
"Wenn alle Daten für eine Ermittlung vorhanden sind und die Ermittlung
eindeutig ist, wird der Hinweis angezeigt und der Haken gesetzt. Sollte es
nicht eindeutig sein, kommt der Hinweis, dass der Haken nicht automatisch
gesetzt werden konnte und ein manuelles Setzen nötig ist."

Phase 4b wurde am 20.08.2026 doch noch nachgezogen — als reine LESE-Prüfung,
die diese Zurückhaltung fortsetzt statt ihr zu widersprechen: siehe
"Automatische Nachprüfung nach Tageswert-Abruf" unten.

**Algorithmus (`SplitPriceJumpDetector`, `app/utils/`).** Zustandslos und
datenbankfrei wie `ShareSplitAdjuster`/`ShareSplitHint` — die Kurshistorie
kommt als Parameter herein (`IModelShareSplitEdit::dailyValuesInRange()`,
reine Weiterleitung an `DailyValuesRepository::findByShareAndDateRange()`).
Verglichen wird der letzte verfügbare Schlusskurs vor mit dem ersten
verfügbaren Schlusskurs nach dem Ex-Tag, in einem Suchfenster von
standardmässig 15 Kalendertagen (`kDefaultMaxLookbackDays`), begrenzt durch
benachbarte Splits derselben Aktie (der Ex-Tag selbst zählt als "davor",
dieselbe Konvention wie `ShareSplitAdjuster::volumeFactor()`). Vier
Ergebnisse:

| Ergebnis | Bedeutung | Wirkung |
| --- | --- | --- |
| `Adjusted` | Kein Sprung — Verhältnis nah bei 1,0 (±15 %) | Haken automatisch GESETZT |
| `NotAdjusted` | Sprung nah beim erwarteten Faktor (±20 %) | Haken automatisch ENTFERNT |
| `Ambiguous` | Kurse vorhanden, aber weder eindeutig Sprung noch eindeutig kein Sprung | Haken unverändert, Hinweistext |
| `InsufficientData` | Keine (ausreichenden) Kursdaten im Suchfenster | Haken unverändert, Hinweistext |

@note Bei Split-Verhältnissen nah bei 1 (z. B. 5:4, Faktor 1,25) überlappen
sich die beiden Toleranzbänder (um 1,0 und um den Faktor) — das Ergebnis
fällt dann bewusst häufiger auf `Ambiguous`, statt auf Verdacht zu raten.
Bekannte, akzeptierte Einschränkung.

**Bedienung und Layout (mehrfach korrigiert 14.08.2026).** Der
"Prüfen"-Knopf sitzt in einer eigenen "Prüfung:"-Zeile unterhalb von
"Kurshistorie:", zusammen mit einem read-only, zweizeiligen Ergebnisfeld
(`QPlainTextEdit`, Objektname `priceJumpResult`). Erste Fassung zeigte das
Ergebnis in einem `QLabel` direkt neben der Checkbox — wirkte unruhig, weil
sich seine Höhe je nach Textlänge änderte und dadurch alles darunter
(Kommentar, Dokument, Buttons) beim Prüfen bzw. Zurücksetzen im Dialog nach
unten bzw. wieder nach oben sprang. Das Ergebnisfeld hat seither eine feste,
aus der Zeilenhöhe der Schrift abgeleitete Zweizeilen-Höhe (`QFontMetrics`
statt fester Pixelwert, bleibt so auch bei grösseren Systemschriften
zweizeilig). Label und Knopf sind an der Oberkante des Feldes ausgerichtet
(`Qt::AlignTop`) statt vertikal zentriert — bei einer zweizeiligen Box wirkte
Zentrierung "abgesackt". Die Checkbox-Zeile bekam aus demselben Grund eine
explizite `UiConstants::kFieldHeight`-Höhe zurück: solange sie sich die Zeile
mit dem Knopf teilte, sorgte dessen Höhe automatisch für ein einheitliches
Zeilenmass; seit der Knopf in die eigene "Prüfung:"-Zeile umgezogen ist,
musste die Checkbox das selbst bekommen — sonst wirkte der Zeilenabstand zu
ihren Nachbarn kleiner als überall sonst im Dialog.

**Einfärbung.** Trotz vier Ergebnistypen gibt es fürs Auge nur zwei Zustände
(`IViewShareSplitEdit::PriceJumpTone`): `Adopted` (Haken automatisch
gesetzt/entfernt, grüner Text) oder `ManualDecisionNeeded` (Ergebnis
uneindeutig oder Daten fehlen, roter Text). Dieselben Hex-Werte wie
`AppSettings`' Erfolg-/Fehler-Logfarben (`#388e3c`/`#d32f2f`) — laut deren
Kommentar bewusst kontrastreich auf hellem wie dunklem Hintergrund, nicht an
ein bestimmtes Theme angepasst. Bewusst eine eigene Konstante in
`ViewShareSplitEdit.cpp` statt über `AppSettings::logColorAt()` bezogen: die
Logfarben sind über `LoggerSettingsForm` frei änderbar, das Ergebnisfeld hat
mit dem Log-Fenster nichts zu tun. Beim Zurücksetzen der Maske bzw. beim
Laden eines anderen Splits wird die Farbe mit auf den ungefärbten
Ausgangszustand zurückgesetzt (`resetPriceJumpResult()`), sonst bliebe der
Platzhaltertext "Noch nicht geprüft …" fälschlich rot oder grün gefärbt.

---

### Automatische Nachprüfung nach Tageswert-Abruf (Phase 4b, 20.08.2026)

Phase 4b des Phasenplans oben — am 13.08.2026 zugunsten des "Prüfen"-Knopfs
zurückgestellt (siehe "Automatische Erkennung split-bereinigter
Kurshistorie" oben) — auf Nessies Wunsch am 20.08.2026 doch nachgezogen.

**Warum das der Zurückhaltung vom 13.08.2026 nicht widerspricht.** Die
damalige Entscheidung richtete sich gegen ein stilles SCHREIBEN von
`prices_adjusted` ohne Nutzeraktion — dieselbe Linie wie `ShareUpdateRules`.
Phase 4b schreibt nichts: sie LIEST nach jedem Tageswert-Abruf nach, ob der
gespeicherte Haken noch zur (jetzt ggf. aktualisierten) Kurshistorie passt,
und macht bei einem Widerspruch lediglich sichtbar darauf aufmerksam — exakt
die gleiche Holschuld-Umkehr wie bei `warnAboutSharesWithoutDailyValues()`
(siehe dort): der Nutzer wird informiert, die eigentliche Korrektur bleibt
ihm im Split-Dialog (dem "Prüfen"-Knopf von Phase 4a) überlassen. Der
"Prüfen"-Knopf bleibt damit der einzige Weg, wie `prices_adjusted`
tatsächlich verändert wird — Phase 4b ist ein zusätzliches Sicherheitsnetz
für Fälle, die der Nutzer nicht von sich aus erneut prüft (typischerweise:
die Kursquelle liefert die Historie zu einem späteren Abrufzeitpunkt anders
bereinigt als beim Erfassen des Splits).

**`SplitAudit` (`app/utils/`).** Zustandslos und datenbankfrei wie
`SplitPriceJumpDetector`, auf dem es direkt aufbaut: `check(splits,
dailyValues)` prüft für jeden übergebenen Split, ob dessen
`SplitPriceJumpDetector::detect()`-Ergebnis dem gespeicherten
`pricesAdjusted()` widerspricht — Nachbar-Splits derselben Aktie begrenzen je
geprüftem Split das Suchfenster, exakt dieselbe Logik wie
`PresenterShareSplitEdit::onCheckPriceJump()` (der geprüfte Split zählt nicht
als eigener Nachbar). `Ambiguous`- und `InsufficientData`-Ergebnisse zählen
NIE als Widerspruch — dieselbe Vorsicht wie beim "Prüfen"-Knopf: ein
Verdachtsfall, den der Nutzer ohnehin nicht auflösen könnte, soll nicht als
Meldung erscheinen.

**Verdrahtung in `MainWindow`.**

| Zeitpunkt | Methode | Wirkung |
| --- | --- | --- |
| Jeder abgeschlossene Tageswert-Abruf (`onDailyValuesUpdated()`, Zweig `Finished`) | `refreshSplitAuditWarningsForShare()` | Prüft NUR die gerade aktualisierte Aktie neu (ersetzt ihre vorherigen Einträge in `m_splitAuditWarnings`); bei ≥ 1 Widerspruch sofort eine Statusmeldung, kein modaler Dialog — ein "Alle aktualisieren"-Lauf über N Aktien soll nicht N Dialoge auslösen. Läuft unabhängig davon, ob der Abruf neue Tageswert-Zeilen brachte: ein Split kann auch ohne neuen Abruf zwischenzeitlich angelegt/geändert worden sein. |
| Programmstart, nach `populatePortfolioTables()` | `populateSplitAuditWarnings()` | Baut `m_splitAuditWarnings` komplett neu auf, über alle Aktien mit mindestens einem Split — deckt auch Widersprüche ab, die während der letzten Sitzung entstanden sind, ohne dass die betroffene Aktie danach erneut aktualisiert wurde. |
| Programmstart, verzögert per `QTimer::singleShot(0, …)` | `warnAboutSplitAuditFindings()` | Modaler Hinweis, analog `warnAboutSharesWithoutDailyValues()` — nur wenn `m_showStartupWarnings` (Produktivkonstruktor), aus demselben Grund untestbar (siehe dort). |

`buildSplitAuditWarningMessage()` ist `public static`, gleiche
Begründung wie `buildDailyValuesWarningMessage()`: der Meldungstext bleibt
ohne `MainWindow` und ohne modalen Dialog prüfbar. `populateSplitAuditWarnings()`
ist bewusst NICHT Teil von `populatePortfolioTables()`
— anders als `m_sharesMissingDailyValues` (das ohne zusätzlichen
Datenbankzugriff aus der ohnehin laufenden Schleife mitfällt) bräuchte das
hier je Aktie mit Splits einen eigenen Zugriff auf Splits UND komplette
Kurshistorie; `populatePortfolioTables()` läuft aber bei jeder
Tabellen-Neuaufbau, auch nach Beleg-Änderungen ganz ohne Split-Bezug.

---

### Split-Plausibilitaet: Arbeitsliste (22.08.2026, alle fuenf Punkte umgesetzt 25.08.2026)

Ein falsches Split-Verhaeltnis laesst sich nur dort bemerken, wo eine
Gegenprobe vorliegt — und die trifft je nach Erfassungsreihenfolge zu
unterschiedlichen Zeitpunkten ein. Beim Speichern des Splits selbst gibt es
im normalen Ablauf (Kauf, dann Split, dann Verkauf) noch gar nichts zu
vergleichen; erst der spaetere Verkaufsbeleg liefert die Zahl, an der sich
der Fehler zeigt. Nachtraeglich erfasst — so entstand der Feldfall Alphabet —
liegt die Gegenprobe dagegen schon beim Speichern des Splits vor.

Daraus die Reihenfolge der Umsetzung, festgehalten fuer nachfolgende
Sessions.

| Nr. | Punkt | Pruefzeitpunkt | Stand |
| --- | --- | --- | --- |
| 1 | Rechenkern `SplitRatioChecker` + Diagnose in der Verkaufs-Mengenpruefung | beim Speichern eines Verkaufs | umgesetzt 22.08.2026 |
| 2 | Derselbe Kern beim Speichern und Loeschen eines Splits | im Split-Dialog | umgesetzt 22.08.2026 |
| 3 | Verhaeltnis-Gegenprobe aus der Kurshistorie | "Pruefen"-Knopf im Split-Dialog | umgesetzt 22.08.2026 |
| 4 | Nachpruefung im Hintergrund | Programmstart / nach Tageswert-Abruf | umgesetzt 22.08.2026 |
| 5 | Warnung bei Ex-Tag in der Zukunft, Datumsfeld startet unbelegt | beim Speichern eines Splits | umgesetzt 25.08.2026 |

Zu den einzelnen Punkten:

**2** greift, wenn nach dem Ex-Tag bereits Verkaeufe erfasst sind — also bei
nachtraeglicher Erfassung. Im chronologischen Ablauf meldet er nichts.
Umgesetzt am 22.08.2026, siehe "Plausibilitaetspruefung des
Split-Verhaeltnisses" weiter oben, Abschnitt "Punkt 2".

**3** nutzt `SplitPriceJumpDetector::detect()`, das den Kurssprung um den
Ex-Tag ohnehin misst. Umgesetzt am 22.08.2026, siehe
"Plausibilitaetspruefung des Split-Verhaeltnisses" weiter oben, Abschnitt
"Punkt 3".

**4** ist eine reine Lese-Pruefung ueber alle Aktien mit Splits. Umgesetzt am
22.08.2026, siehe "Plausibilitaetspruefung des Split-Verhaeltnisses" weiter
oben, Abschnitt "Punkt 4".

**5** hat mit dem Verhaeltnis nichts zu tun und stand deshalb am Ende.
Zukuenftige Ex-Tage bleiben ausdruecklich erlaubt (Nessies Entscheidung
08.08.2026), es ist also nur ein Hinweis. Umgesetzt am 25.08.2026, siehe
"Plausibilitaetspruefung des Split-Verhaeltnisses" weiter oben, Abschnitt
"Punkt 5" — der Ertrag lag dabei nicht bei der Warnung selbst, sondern beim
Datumsfeld, das nicht mehr mit dem heutigen Tag vorbelegt ist.

---

### Bruchstücke bei Reverse-Splits nicht abgedeckt (07.08.2026, Lösung ohne neuen Code gefunden 14.08.2026)

Bewusst aus "Aktiensplits werden nicht behandelt" ausgeklammert (Nessies
Entscheidung 07.08.2026, Punkt 5 dort): bei einem Reverse-Split zahlt die
Bank Bruchstücke (Spitzen, die sich nicht glatt zusammenlegen lassen) bar
aus. `ShareSplitAdjuster` bildet nur die glatte Umrechnung ab; eine solche
Barkomponente lässt sich mit dem aktuellen Modell nicht abbilden.

**Nessies Gegenfrage (14.08.2026):** Braucht es dafür wirklich ein eigenes
Feature (eine vollständige, FIFO-basierte Abbildung der Bruchstücks-
Teilveräußerung), oder reicht es, die Bruchstücke als ganz normalen Verkauf
zu erfassen und den Split separat einzutragen?

**Antwort: Ja, das reicht — kein neuer Code nötig.** Ausschlaggebend ist die
Randregel in `ShareSplitAdjuster::volumeFactor()`: ein Beleg, der EXAKT AUF
dem Split-Stichtag datiert ist, wird von genau diesem Split nicht mehr
mitgerechnet (`split.date() > date`, echt größer) — er gilt bereits als im
NEUEN (Nach-Split-)Maßstab erfasst. Ein auf den Stichtag datierter Verkauf
für die Bruchstücke ist damit automatisch korrekt vom Split entkoppelt,
sofern seine Menge im neuen statt im alten Maßstab eingetragen wird.

**Vorgehen:**

1. Verkauf erfassen: Datum = Ex-Tag des Splits, Menge = Bruchstücke im
   NEUEN Maßstab (alte Bruchstücks-Stückzahl × Split-Faktor), Kurs =
   Auszahlungsbetrag der Bank ÷ diese Menge.
2. Den Split wie gewohnt erfassen (Verhältnis, Ex-Tag). Die Reihenfolge der
   Erfassung (Verkauf zuerst oder Split zuerst) spielt keine Rolle, da
   `ShareSplitAdjuster`/`SaleFifoAllocator` beide Datensätze bei jeder
   Anzeige aus der Datenbank neu berechnen, nicht inkrementell fortschreiben.

**Beispielrechnung** (105 alte Stücke, Reverse-Split 1:10, Faktor 0,1):
100 alte Stücke legen sich glatt zu 10 neuen zusammen; 5 alte Stücke sind
das Bruchstück. Verkauf: Datum = Stichtag, Menge = 5 × 0,1 = 0,5, Kurs =
Auszahlungsbetrag ÷ 0,5. Nachgerechnet über `SaleFifoAllocator::allocate()`:
die Kauf-Reste (105 alt) werden auf 10,5 heutige Stücke skaliert, der
Verkauf (0,5, wegen Stichtag-Datum nicht nochmal skaliert) wird abgezogen →
10,0 verbleiben, zurückgerechnet auf die Beleg-Skala der Käufe = 100 alte
Stücke. Stimmt mit der erwarteten Aufteilung überein.

**Umsetzung (14.08.2026):** Da kein neuer Fachcode nötig ist, bleibt es bei
dieser Dokumentation plus einem eigenen Hinweis-Knopf im Split-Dialog.
Ein erster Anlauf mit einem Tooltip auf den Verhältnis-Feldern wurde
verworfen (Nessies Feedback): der Tooltip verschwand beim Wegbewegen der
Maus wieder und verwies auf diese Datei, auf die der Benutzer keinen
Zugriff hat. Stattdessen jetzt der Knopf "Hinweis Reverse-Split" direkt in
der Verhältnis-Zeile (`ViewShareSplitEdit::createSplitDataGroup()`,
`m_btnReverseSplitHint`), dauerhaft sichtbar. Er öffnet einen
`OwnMessageBox::information()`-Dialog mit dem obigen Vorgehen in
Klartext — bewusst ohne Verweis auf diese Datei oder auf interne
Klassennamen (`reverseSplitHintMessage()`). Ist im Formular ein echtes
Reverse-Split-Verhältnis eingetragen (neu < alt, beide > 0), rechnet der
Text mit genau diesem Verhältnis statt mit dem festen 1:10-Beispiel oben.

---

### Plausibilitätsprüfung der Dividenden-Stückzahl (09.08.2026, alle fuenf Phasen umgesetzt 21.08.2026)

Die Stückzahl in `ViewDividendEdit` ist ein Eingabefeld, und aus ihr wird die
Ausschüttung gerechnet (`rate × volume`). Wer eine Dividende von 2021 öffnet,
sieht dort die damalige Stückzahl, weiss aber, dass er heute ein Vielfaches
hält — und die naheliegende Reaktion ist, das für einen Fehler zu halten und
zu "korrigieren". Danach passt die Ausschüttung nicht mehr zum Beleg, und weil
Dividenden in die Gewinnrechnung eingehen, fällt das nicht sofort auf.

Erwogen war ein blosser Hinweis wie in Käufen und Verkäufen. Nessies Einwand
vom 09.08.2026 ist der bessere Ansatz: der Benutzer hat ein Bankdokument
vorliegen und soll sich daran halten; sinnvoller als eine Erklärung ist eine
Prüfung, die tatsächlich rechnet.

Bezugsgrösse ist die **damals gehaltene Stückzahl zum Ex-Tag**, also die
Beleg-Skala des Ex-Tags und nicht die heutige — nach ersterer hat die Bank
ausgeschüttet, und genau sie steht auf der Abrechnung. Sie ergibt sich aus
allen Käufen und Verkäufen desselben Depots vor dem Ex-Tag.

@note Ergänzt 23.12.2026 (v1.41.1): Passt die Stückzahl so nicht, prüft
`DividendVolumeChecker::check()` als zweite Stufe, ob Käufe desselben Depots
GENAU am Ex-Tag die Differenz erklären. Dann gilt die Stückzahl als passend
(`matchesWithExDateBuys`). Siehe "Erledigt / Archiv", "Käufe am Ex-Tag in der
Stückzahlprüfung der Dividenden".

@note Präzisiert bei der Umsetzung (Phase 3, 21.08.2026): Die Zwischensumme
lässt sich NICHT direkt in Beleg-Skala bilden, wie hier ursprünglich
angenommen. Jeder Kauf und Verkauf liegt in der Beleg-Skala seines EIGENEN
Datums vor; liegt dazwischen ein Split, sind das verschiedene Skalen. Summiert
wird deshalb auf heutiger Skala und erst das Ergebnis auf die Beleg-Skala des
Ex-Tags zurückgerechnet — Einzelheiten unter "Phase 3 — Umsetzungsdetails".

Die drei ursprünglich offenen Fragen sind entschieden (Nessie, 21.08.2026):

- **Warnung oder Blockade?** Blockade — eine Abweichung darf fachlich nicht
  vorkommen, wenn Ex-Tag und Depotnummer korrekt gepflegt sind.
- **Welcher Stichtag?** Der Ex-Tag wird ein eigenes, vom Zahltag
  unterschiedenes Pflichtfeld in `DividendObject`/`dividends.ex_date`. Ein
  Ex-Tag nach dem Zahltag ist fachlich unmöglich und wird ebenfalls hart
  abgewiesen.
- **Depotbezug.** Ebenfalls ein neues Pflichtfeld,
  `dividends.depot_number` — gleiches Muster wie `buys`/`sales`
  (`ViewBuyEdit`/`ViewSaleEdit`, Combobox aus `DocumentsConfig::entries()`).
  Die Prüfung filtert Käufe/Verkäufe damit korrekt auf das Depot, statt
  ersatzweise über alle Depots zu summieren.

Beide Felder sind auf DB-Ebene nullable (Migrationsgrund, siehe
`app/core/CHANGELOG.md`, `[1.3.0]`) — die "Muss"-Eigenschaft sitzt in der
Formularvalidierung, nicht im Schema. Eine bestehende Dividende ohne Ex-Tag/
Depotnummer bleibt ladbar und ansehbar; erst ein erneutes Speichern verlangt
die Nachpflege (`DividendObject::isValid()` prüft die beiden Felder bewusst
nicht mit).

Automatisches Parsing aus der Dividendengutschrift ist vorgesehen — aktuell
definiert `app/config/Documents.xml` für `Document Type="Dividend"` bei
keiner der vier hinterlegten Banken ein `DepotNumber`- oder Ex-Tag-Feld (das
vorhandene `Date`-Feld ist nachweislich der Zahltag, ein Block matcht sogar
wörtlich auf "Zahltag" im Dokumenttext). Nessie stellt anonymisierte
Beispieldokumente zur Verfügung, sobald diese Erweiterung ansteht.

Vorgehen in vier Phasen, analog der Aktiensplit-Behandlung:

| Phase | Inhalt | Stand |
| --- | --- | --- |
| 1 | `dividends.ex_date`/`dividends.depot_number` (nullable), `DividendObject`, `DividendRepository` + Tests. Keine sichtbare Änderung. | ✅ umgesetzt 21.08.2026 |
| 2 | Pflichtfelder in `ViewDividendEdit` (Ex-Tag als `QDateEdit`, Depotnummer als Combobox), Validierung Ex-Tag ≤ Zahltag (Blockade) | ✅ umgesetzt 21.08.2026 |
| 3 | Neue Utility-Klasse für die Stückzahl-Plausibilitätsprüfung (Bestand zum Ex-Tag je Depot aus `buys`/`sales`), Anbindung an `PresenterDividendEdit`, Blockade bei Abweichung | ✅ umgesetzt 21.08.2026 |
| 4 | `ShareSplitHint`-Aufrufe in der Dividenden-Übersicht von `date()` auf `exDate()` umstellen (fachlich richtige Bezugsgrösse für die Split-Markierung) | ✅ umgesetzt 21.08.2026 |
| 5 | Automatisches Parsing von Ex-Tag/Depotnummer in `Documents.xml` je Bank, sobald Beispieldokumente vorliegen | ✅ umgesetzt 21.08.2026 |

#### Phase 2 — Umsetzungsdetails (21.08.2026)

`ViewDividendEdit`/`IViewDividendEdit` bekommen zwei neue Pflichtfelder,
1:1 nach dem Muster von `ViewBuyEdit`:

- **Depotnummer** — `QComboBox`, befüllt aus `DocumentsConfig::entries()`
  (Bankname + Identifier als Anzeigetext, Identifier als item data), genau
  wie in `ViewBuyEdit::createKaufdatenGroup()`. `depotNumber()` liest den
  item-data-Wert der aktuellen Auswahl zurück, leerer String bei
  "— bitte wählen —".
- **Ex-Tag** — `QDateEdit`, Startwert bewusst der Sentinel `2000-01-01`
  (nicht "heute" wie beim Zahltag-Feld `m_date`): ein `QDateEdit` kann kein
  echtes "leer" darstellen, darum steht der Sentinel für "vom Benutzer noch
  nicht gesetzt". `hasMissingRequiredFields()` behandelt jedes Datum
  `<= 2000-01-01` als fehlende Pflichtangabe — dieselbe Konvention wie das
  bestehende Zahltag-Feld in `onDateEdited()`. Beim Laden einer alten
  Dividende ohne `exDate` (leerer String im Modell) setzt `loadDividend()`
  bewusst wieder den Sentinel statt eines beliebigen Datums, damit die
  Pflicht beim nächsten Speichern tatsächlich zuschlägt (Nessies
  Entscheidung: "der Benutzer muss den Ex-Tag nachtragen").

**Blockade Ex-Tag > Zahltag.** Zwei Ebenen, wie an anderer Stelle im Projekt
üblich (z.B. Auftragsnummer-Duplikate bei Käufen): `onExDateEdited()` gibt
sofortige visuelle Rückmeldung (rotes Icon) bei jeder Eingabe, und
`PresenterDividendEdit::validateInput()` prüft dieselbe Bedingung
verbindlich beim Speichern — unabhängig davon, ob `editingFinished` je
ausgelöst wurde (z.B. ein aus `loadDividend()` unverändert übernommener
Wert). Ändert sich der Zahltag selbst, ruft `onDateEdited()` zusätzlich
`onExDateEdited()` erneut auf, damit ein zuvor gültiger Ex-Tag nicht
fälschlich grün stehen bleibt, wenn er jetzt nach dem (neuen) Zahltag läge.

**Bewusst nicht Teil dieser Phase:** keine neue Spalte für Ex-Tag/Depotnummer
in der Dividenden-Übersichtstabelle (`populateOverview()`/
`populateJahresData()` unverändert) — Phase 2 ist auf die Pflichtfelder und
die Ex-Tag-Blockade begrenzt, um den Änderungsumfang klein zu halten. Auch
`startParserForText()`s `knownXmlNames`/`requiredXmlNames` bleiben
unverändert, da `Documents.xml` für Dividenden-Dokumente noch keine
DepotNumber-/Ex-Tag-Regex definiert (Phase 5). `onParseFinished()` listet
`exDate`/`depotNumber` trotzdem in `requiredFieldKeys`, damit nach jeder
Analyse korrekt "Wert fehlt noch — bitte manuell eingeben" erscheint, statt
dass beide Felder stumm auf Untouched stehen bleiben.

#### Phase 3 — Umsetzungsdetails (21.08.2026)

Neue Utility-Klasse `DividendVolumeChecker` (`app/utils/`), zustandslos und
datenbankfrei wie `ShareSplitAdjuster`/`SaleFifoAllocator`/
`SplitPriceJumpDetector` — Käufe, Verkäufe und Splits kommen als Parameter
herein. Eigenes Testziel `tst_dividendvolumechecker` ohne `Qt6::Sql` und ohne
die Database-Bibliothek.

**Stichtagsregel: ECHT VOR dem Ex-Tag.** Der Ex-Tag ist der erste Handelstag
OHNE Dividendenanspruch. Wer am Ex-Tag kauft, bekommt die Dividende nicht
mehr; wer am Ex-Tag verkauft, bekommt sie noch. Gezählt werden deshalb Käufe
UND Verkäufe mit einem Datum `< exDate`, nicht `<= exDate`.

@note Das weicht bewusst von `ShareSplitAdjuster::volumeFactor()` ab, wo der
Stichtag selbst noch zur alten Skala zählt. Beides ist an seiner Stelle
richtig: dort geht es um die Stückelung eines Belegs, hier um die
Dividendenberechtigung.

@note Unabhängig bestätigt am 21.08.2026 durch Cortal Consors' eigene
Erläuterung zum "Schlusstag" (= Dividenden-Stichtag, in Deutschland der Tag
der Hauptversammlung): "An diesem Tag müssen Sie die Aktie vor Börsenschluss
im Depot haben, damit Sie Anspruch auf die Dividende haben. Normalerweise ist
der Schlusstag einen Tag vor dem Ex-Tag." Anspruchsberechtigt ist demnach der
Bestand am Ende des Schlusstags — und das ist genau der Bestand ECHT VOR dem
Ex-Tag. Ein Kauf am Schlusstag zählt also mit (`< exDate` ist erfüllt), ein
Kauf am Ex-Tag nicht mehr. Die Regel stand bis dahin als offene Rückfrage im
Raum; sie ist damit erledigt.

**Skalen — der eigentliche Fallstrick.** Käufe und Verkäufe liegen jeweils in
der Beleg-Skala IHRES EIGENEN Datums vor. Liegt zwischen einem Kauf und dem
Ex-Tag ein Split, sind das zwei verschiedene Skalen, und ein direktes
Aufsummieren wäre genau um den Split-Faktor falsch — derselbe Fehler, den
Phase 2c mit `SaleFifoAllocator` in der FIFO-Zuteilung beseitigt hat. Die
ursprüngliche Vorschlagsfassung ging noch davon aus, hier sei keine
Umrechnung nötig; das trifft nur zu, solange zwischen Kauf und Ex-Tag kein
Split liegt. `holdingsAtExDate()` summiert deshalb über
`ShareSplitAdjuster::adjustedVolume()` auf heutiger Skala und rechnet das
Ergebnis über `ShareSplitAdjuster::belegVolume()` auf die Beleg-Skala DES
EX-TAGS zurück — denn genau in dieser Skala steht die Stückzahl auf der
Dividendenabrechnung, und genau die trägt der Benutzer ein. Ohne Splits ist
das eine schlichte Summe (Faktor 1,0 überall).

**Toleranz.** `kVolumeTolerance = 1e-5` Stück, absolut (bis v1.41.1
1e-4). Die Eingabefelder führen fünf Nachkommastellen; eine aus einem
Reverse-Split stammende Drittel-Stückzahl ist daher gerundet erfasst
(33,33333 statt 33,333333…). Die Toleranz fängt genau diese Rundung ab und
liegt weit unterhalb jeder fachlich bedeutsamen Abweichung.

**Wann NICHT geprüft wird.** `DividendVolumeCheckResult::checkable` ist
`false` — und der Aufruf darf dann nicht als Abweichung gewertet werden — in
drei Fällen: kein gültiger Ex-Tag, keine Depotnummer, oder für die Aktie ist
ÜBERHAUPT KEIN Kauf erfasst. Der dritte Fall ist die bewusste Notbremse: eine
Aktie, deren Kaufhistorie (noch) nicht erfasst ist, bliebe sonst dauerhaft
unspeicherbar. Sobald der erste Kauf erfasst ist, greift die Prüfung.

@note Bekannte Folge der Blockade-Entscheidung: Wer eine unvollständige
Kaufhistorie führt (z. B. Einstieg in die Erfassung mitten in der Haltedauer,
Übertrag aus einem anderen Depot ohne Kaufbuchung), kann Dividenden dieser
Aktie nicht mehr speichern, solange der Bestand nicht rechnerisch aufgeht.
Das ist die gewollte Konsequenz aus "Blockade statt Warnung" (Nessie,
21.08.2026) und kein Fehler — es ist aber der Punkt, an dem die Entscheidung
im Alltag weh tun kann. Ein Ausweg wäre ein bewusst gesetzter Haken
"Bestandsprüfung für diese Dividende übergehen"; bislang bewusst NICHT
eingebaut, weil er die Blockade wieder zur Warnung machen würde.

@note Bis 18.09.2026 traf genau diese Blockade jede Aktie, deren Käufe aus
der alten C#-Anwendung importiert waren: sie trugen die Depotnummer als
`<Nummer> - <Bank>` und zählten für kein Depot mit. Behoben durch eine
Datenmigration beim Öffnen, siehe "Depotnummern im alten Format (Nummer -
Bank)" unter "Datenbankschema".

**Anbindung.** `PresenterDividendEdit` lädt Käufe und Verkäufe einmalig im
Konstruktor (`m_buys`/`m_sales`), aus demselben Grund wie `m_splits`: beide
sind aus dem Dividenden-Dialog heraus nicht erreichbar und ändern sich
während einer Dialog-Sitzung nicht. `validateInput()` prüft NACH der
Ex-Tag-Prüfung — mit falschem Ex-Tag wäre auch der errechnete Bestand falsch,
und die Mengenmeldung würde in die Irre führen. Bei einer Abweichung wird
zusätzlich das Mengenfeld rot markiert, damit die Meldung eine Entsprechung
in der Maske hat.

**Bewusst keine Live-Prüfung.** Die Mengenprüfung läuft nur beim Speichern,
nicht bei jedem `editingFinished` des Mengenfelds. Ein rotes Icon ohne
Zahlen liesse offen, ob die Menge fehlt oder nicht zum Bestand passt — die
Meldung beim Speichern nennt dagegen eingetragene Menge, errechneten Bestand,
Ex-Tag und Depot. Anders als beim Ex-Tag, wo die Regel ("nicht nach dem
Zahltag") ohne Zahlen verständlich ist.

#### Phase 4 — Umsetzungsdetails (21.08.2026)

Der Split-Marker in den Dividenden-Übersichten hing bis hierher am Zahltag
(`d.date()`), weil es zum Zeitpunkt von Phase 3c der Aktiensplit-Behandlung
kein anderes Datum gab. Fachlich richtig ist der Ex-Tag: auf den Bestand am
Ex-Tag hat die Bank ausgeschüttet, also entscheidet er, ob die Stückzahl auf
der Abrechnung schon in heutiger Stückelung gezählt ist. Ein Split ZWISCHEN
Ex-Tag und Zahltag — der Fall, der die beiden Datumsangaben überhaupt
unterscheidbar macht — wurde vorher übersehen.

Neu ist `DividendObject::volumeReferenceDate()`: der Ex-Tag, wenn gesetzt,
sonst `date()` als Rückfall. Der Rückfall bildet für Dividenden, die vor dem
21.08.2026 erfasst wurden, exakt das bisherige Verhalten ab — eine solche
Zeile sieht aus wie vorher, statt mangels Ex-Tag gar keinen Marker mehr zu
bekommen.

@note `DividendVolumeChecker` (Phase 3) benutzt diesen Rückfall bewusst
NICHT. Dort ist der Ex-Tag Pflichtfeld und garantiert vorhanden; ein
stillschweigender Rückfall auf den Zahltag würde die Stückzahl gegen den
falschen Stichtag prüfen und wäre schlimmer als gar keine Prüfung. Der
Rückfall ist eine reine Anzeige-Regel für Altbestand.

**Zwei Aufrufstellen, nicht eine.** Neben
`ViewDividendEdit::populateOverview()` zeigt auch
`ViewShareDetails::populateDividenden()` dieselben Dividendenzeilen mit
Marker und Tooltip. Beide wurden umgestellt — hätte nur eine davon den
Ex-Tag benutzt, würden die zwei Ansichten derselben Dividende
widersprechende Marker zeigen. Die Aufrufe in `ViewBuyEdit`/`ViewSaleEdit`/
`PresenterBuyEdit`/`PresenterSaleEdit` bleiben unverändert: Käufe und
Verkäufe haben keinen Ex-Tag, dort ist das Belegdatum der richtige Massstab.

#### Phase 5 — Umsetzungsdetails (21.08.2026)

Grundlage sind DREI anonymisierte Dividendengutschriften von Nessie
(21.08.2026): ING DiBa in EUR und in USD sowie DKB in USD. Beide Banken
beschriften den Ex-Tag wörtlich "Ex-Tag", beide nennen bei
Fremdwährungs-Ausschüttungen einen Devisenkurs. Ein Consors-Beleg kam später
nach (siehe "Nachtrag Cortal Consors").

@note Ein DKB-Beleg über eine EUR-Ausschüttung existiert nicht — Nessie hat
schlicht keinen (Stand 21.08.2026). Der entsprechende Testfall in
`tst_documentsxml` beruht deshalb auf einer KONSTRUKTION: dem USD-Beleg ohne
die Devisen-Zeilen. Er prüft damit keine belegte Wirklichkeit, sondern nur,
dass die Regeln auf einem euro-förmigen DKB-Layout plausibel greifen — vor
allem, dass ein Euro-Beleg KEINEN Devisenkurs liefert und deshalb den
Fremdwährungs-Modus nicht fälschlich einschaltet. Diese Aussage ist auch ohne
Originalbeleg wertvoll; die übrigen Erwartungen dort sind Annahme, nicht
Befund.

**Alle neuen Regeln suchen über die BESCHRIFTUNG, nicht über die Position.**
Die vorhandenen Dividenden-Regeln der DKB arbeiten teils positionsbasiert
(`FoundIndex="2"` auf `([0-9., ]{1,})-` = "der dritte Betrag mit
nachgestelltem Minus im gesamten Text"). Das ist gegenüber jeder
Layout-Änderung und sogar gegenüber einem längeren Briefkopf anfällig. Neu
ergänzt wurden deshalb ausschliesslich beschriftungsgebundene Regeln:

| Feld | DKB | ING DiBa |
| --- | --- | --- |
| `ExDate` | `Ex[- ]?Tag\s+(Datum)` | dieselbe Regel |
| `DepotNumber` | `Depotnummer\s+([0-9]{1,9})` | `Direkt-Depot Nr.:\s+([0-9]{1,10})` |
| `Currency` | `Dividende pro Stück\s+Betrag\s+([A-Z]{3})` | `Dividendensatz\s+Betrag\s+([A-Z]{3})` |

`ExchangeRate` war bei allen Banken bereits konfiguriert und musste nicht
angefasst werden.

**Der Devisenkurs wurde bis hierher zwar gelesen, aber zweifach verworfen.**
Beim Umsetzen kamen zwei Fehler zum Vorschein, die zusammen dafür sorgten,
dass die Fremdwährungs-Umrechnung aus einem Beleg nie ankam:

1. `exchangeRatio` war als einziges beschreibbares Feld weder in
   `m_statusLabels` noch in `m_inputWidgets` von `ViewDividendEdit`
   eingetragen. `setFieldOk("exchangeRatio", …)` fand deshalb kein Widget und
   kehrte wirkungslos zurück — der gelesene Kurs erreichte das Feld nie.
   Aus demselben Grund war auch
   `PresenterDividendEdit::onExchangeRatioEdited()` seit jeher ein
   Leerlauf: `setFieldError()` fand ebenfalls nichts.
2. Selbst mit gefülltem Feld hätte `onSave()` den Kurs verworfen: es
   übernimmt `exchangeRatio()` nur bei aktivem Fremdwährungs-Modus, und den
   schaltete niemand ein.

Behoben durch die Registrierung des Felds (die Statuszelle in Spalte 3 gab es
schon, sie war nur ein namenloser Platzhalter) und durch die neue
View-Methode `setForeignCurrency(bool, isoCode)`, die Haken UND Währungswahl
setzt. `populateFromResult()` ruft sie anhand des geparsten `Currency`-Felds
auf — bewusst in beide Richtungen: nennt der Beleg EUR, wird der Modus auch
wieder abgeschaltet, damit ein aus einem vorherigen Import stehengebliebener
Haken keine Euro-Ausschüttung durch einen fremden Kurs teilt.

Die Zuordnung ISO-Kürzel → Combobox-Eintrag läuft über
`QLocale::currencySymbol(QLocale::CurrencyIsoCode)`, nicht über eine eigene
Tabelle: die Combobox führt IETF-Locale-Namen ("en-US"), der Beleg das
ISO-4217-Kürzel ("USD"), und eine handgepflegte Zuordnung wäre eine zweite
Wahrheit, die bei jeder neuen Währung nachgezogen werden müsste.

**Richtung des Kurses.** Beide Banken nennen den Kurs so, dass
Fremdwährungsbetrag GETEILT durch den Kurs den Euro-Betrag ergibt — genau die
Rechnung in `refreshDerivedValues()` (`payout = payoutFc / exchangeRatio`).
Gegengerechnet am ING-USD-Beleg: 0,53 USD × 150 Stück = 79,50 USD; geteilt
durch 1,148693 sind 69,21 EUR; abzüglich 10,39 + 6,91 + 0,38 EUR Steuern
bleiben 51,53 EUR — exakt der auf dem Beleg ausgewiesene "Gesamtbetrag zu
Ihren Gunsten". `tst_documentsxml` prüft diese Kette mit.

**DKB-Zahltag von Position auf Beschriftung umgestellt.** `Date` stand auf
`FoundIndex="1"` einer allgemeinen Datumssuche, also "das zweite Datum im
Text". Im DKB-Beleg stehen Zahlbarkeitstag, Bestandsstichtag und Ex-Tag
unmittelbar untereinander; welches davon das zweite ist, hängt auch vom
Briefkopf ab. Jetzt: `(?:Zahlbarkeitstag|Zahltag)\s+(Datum)`. Die Alternative
deckt beide Beschriftungsvarianten ab.

@note Am 21.08.2026 gegen einen echten DKB-Beleg bestätigt (Nessie): Zahltag
UND Ex-Tag werden korrekt gelesen. Der offene Punkt "DKB-Zahltag
gegenprüfen", der nur gegen ein aus dem Screenshot nachgebautes Fixture
abgesichert war, ist damit geschlossen.

@note Die STEUER-Regeln der DKB blieben bewusst unverändert, obwohl sie
demselben Positionsprinzip folgen. Die Indizes 2/4/5 gehen offenbar davon
aus, dass im (auf den Screenshots geschwärzten) Briefkopf zwei weitere
Treffer liegen; ein Fehlgriff dort verfälscht still Steuerbeträge.

@note **Am Beleg bestätigt (Nessie, 22.08.2026):** ein echter
DKB-Dividendenbeleg wird korrekt gelesen, die Werte kommen richtig in der
Maske an — die Steuerfelder eingeschlossen. Der Punkt ist damit geschlossen.
Was bleibt, ist die fehlende TESTABDECKUNG: `tst_documentsxml` prüft die
DKB-Steuerfelder weiterhin nicht mit, weil das Fixture aus geschwärzten
Screenshots gebaut ist und die beiden Briefkopf-Treffer, auf denen die
Indizes beruhen, nicht enthält. Ein Fixture, das sie erfände, würde eine
Übereinstimmung vortäuschen, die nichts über echte Belege aussagt. Die
ING-Steuerfelder (beschriftungsgebunden) sind geprüft.

**Neues Testziel `tst_documentsxml`.** Prüft die AUSGELIEFERTE
`app/config/Documents.xml` gegen Auszüge echter Belege — bis hierher war die
Konfigurationsdatei an keiner Stelle getestet, ein Tippfehler in einem Regex
fiel erst beim Einlesen eines Dokuments durch den Benutzer auf. Läuft mit dem
echten `ParserLib::Parser` (im Textmodus synchron), damit auch dessen
Auswahlregel — `FoundIndex` wählt den Treffer, daraus die erste nicht-leere
Fanggruppe — mitgeprüft ist. Abgrenzung zu `tst_documentsconfig`: dort geht
es um den XML-Parser mit synthetischen Fixtures, hier um den Inhalt der
echten Datei.

#### Nachtrag Cortal Consors (21.08.2026)

@note Was von dieser Bank offen blieb, ist gesammelt unter "Consors-Themen"
weiter unten. Nessie handelt derzeit nicht über Consors; die Punkte sind
zurückgestellt.

Ein Beleg dieser Bank kam nach; damit sind `DepotNumber` und `Currency`
ergänzt und der Zahltag korrigiert. **Ein Ex-Tag lässt sich bei Consors
weiterhin nicht auslesen** — und das ist eine bewusste Entscheidung, keine
Lücke:

Der Beleg nennt zwei Daten, "Schlusstag" und "Valuta". Laut Consors' eigener
Erläuterung ist der Schlusstag der Dividenden-Stichtag (in Deutschland der
Tag der Hauptversammlung) und liegt "normalerweise einen Tag vor dem Ex-Tag".
Genau dieses "normalerweise" verhindert eine Ableitung: Schlusstag + 1
Kalendertag trifft den Ex-Tag nur, solange kein Wochenende oder Feiertag
dazwischenliegt — für den nächsten HANDELStag bräuchte es einen
Börsenkalender, den die Anwendung nicht führt. Ein um einen Tag falscher
Ex-Tag ginge unmittelbar in die Stückzahl-Plausibilitätsprüfung (Phase 3) ein
und würde dort entweder fälschlich blockieren oder eine echte Abweichung
durchwinken. Es bleibt daher bei der Regel aus dem ursprünglichen Entwurf:
ein falsch geratener Ex-Tag ist schlechter als ein fehlender. Der Benutzer
trägt ihn bei Consors von Hand nach; die Analyse-Statuszeile weist ihn
korrekt als fehlende Pflichtangabe aus.

**Ersatzhinweis statt Ableitung.** Damit der Benutzer den Ex-Tag nicht
anderswo nachschlagen muss, wird der Schlusstag als eigenes Feld
`RecordDate` gelesen und über die neue View-Methode `setFieldHint()` als
Hinweis an das Ex-Tag-Feld gehängt: Info-Symbol plus Tooltip mit dem
gefundenen Datum und der Erläuterung, dass der Ex-Tag üblicherweise der
nächste Handelstag ist. Der Wert wird ausdrücklich NICHT eingetragen — das
Feld bleibt leer und zählt weiter als fehlende Pflichtangabe, damit kein
geratenes Datum in die Stückzahl-Plausibilitätsprüfung gerät.

`setFieldHint()` setzt den Feldzustand auf `Info` statt ihn auf `Untouched`
zu lassen. Das ist kein Detail: `onParseFinished()` überschreibt sonst
unmittelbar danach jeden noch unberührten Pflichtfeld-Status mit seinem
allgemeinen Text ("Wert fehlt noch — bitte manuell eingeben") und der
genauere Hinweis wäre verloren. Ein Testfall hält genau das fest.

`RecordDate` steht bewusst NICHT in `knownXmlNames`: es ist kein
Formularfeld, und in der Analyse-Statuszeile mitgezählt zu werden würde die
Quote verfälschen.

**Zahltag über "Valuta" statt über die Position.** `Date` stand auf "das
erste Datum im Text" und lieferte damit den Schlusstag — also gerade nicht
den Auszahlungstag. Jetzt `(?:Valuta|Zahltag)\s+(Datum)`.

@note Consors merkt zum Zahltag an, dass er nicht zwingend das Datum der
Kontogutschrift ist ("zwischen der Auszahlung und der Buchung auf Ihr Konto
können ein paar Tage vergehen"). Der Beleg weist nur die Valuta aus, also die
Gutschrift. Für die Anwendung ist das die brauchbarere Grösse: das Jahr der
Gutschrift bestimmt die steuerliche Zuordnung, und `priceAtPayday` wird
ohnehin gegen dieses Datum aus den Tageswerten gesucht. Die Alternative
`Zahltag` steht mit in der Regel, falls eine andere Consors-Belegvariante sie
beschriftet.

@note Der `Wkn`-Ausdruck dieser Bank (`  ((?:[A-Za-z0-9]{6,6}))  ` — "sechs
alphanumerische Zeichen zwischen zwei Leerzeichen") ist auffällig
unspezifisch und trifft im Testbeleg an 25 Stellen. Er wurde NICHT angefasst:
die WKN liegt auf dem vorliegenden Screenshot im geschwärzten Bereich, ein
Ersatz wäre ungeprüft. Falls der Consors-Dividendenimport in der Praxis mit
"Das gewählte Dokument gehört nicht zur aktuell geöffneten Aktie" abbricht,
ist dieser Ausdruck der erste Verdächtige — `populateFromResult()` vergleicht
die geparste WKN mit der geöffneten Aktie, und Consors hat im
Dividenden-Block keinen `Isin`-Ausdruck, der einen Fehlgriff auffangen
könnte.

#### Leere Kennungen schlucken jedes Dokument (Bugfix 21.08.2026)

Nessies Bugreport: "Consors-Dividenden werden überhaupt nicht gelesen." Nicht
falsch gelesen — gar nicht.

Ursache: `QRegularExpression("")` ist gültig und trifft jeden Text (leerer
Treffer an Position 0). Cortal Consors hat eine LEERE `SaleIdentifier`-Regel,
weil für diese Bank keine Verkaufsbelege konfiguriert sind. Da
`DocumentClassifier`s `findMatchingType()` die vier Kennungen in fester
Reihenfolge prüft — Buy, Sale, Dividend, Brokerage — und den ersten Treffer
nimmt, gewann die leere Sale-Kennung gegen die danach geprüfte, tatsächlich
passende Dividend-Kennung. Die Gutschrift wurde als `DocumentType::Sale`
eingestuft; folgerichtig hat die Bank auch keinen `<Document Type="Sale">`-
Block, `DocumentsConfig::findDocument()` lieferte einen Nullzeiger, und
`PresenterDividendEdit::startParserForText()` brach ab, ohne ein einziges
Feld zu lesen.

Behoben in `regexMatches()` (dem gemeinsamen Helfer beider Aufrufwege): ein
leeres Muster identifiziert nichts und liefert `false`. Die Prüfung sitzt
bewusst dort und nicht im Lader — `DocumentsConfig` gibt die Konfiguration
unverfälscht wieder, die Bedeutung "leer = identifiziert nichts" gehört zur
Auswertung. Sie schützte zugleich die damalige `matchBankIndex()`, wo eine
leere `BankIdentifier`-Regel sonst jedes beliebige Dokument dieser Bank
zugeschlagen hätte.

@note Fuer die Depoterkennung greift `regexMatches()` seit dem 25.08.2026
nicht mehr: die Nachfolgerin `matchDepotIndex()` geht ueber
`extractFieldValue()`, die eine leere Regel aus demselben Grund als "kein
Wert" behandelt. Der Schutz ist derselbe, nur an anderer Stelle — geprueft
in `test_matchDepotIndex_emptyBankIdentifierRule_notFound`.

@note Der Fehler war seit Einführung der Consors-Konfiguration latent und
betraf neben Dividenden auch die Kostenbelege dieser Bank (auch sie landen
über die leere Sale-Kennung im Nichts). Käufe blieben unauffällig, weil
`BuyIdentifier` VOR `SaleIdentifier` geprüft wird.

#### Vorabpauschale-Belege werden bewusst nicht verarbeitet (21.08.2026)

Nessie reichte einen DKB-Beleg "Vorabpauschale Investmentfonds" ein — die
Vorabpauschale für thesaurierende Fonds. Entscheidung: **nicht unterstützen.**
Bei einer Vorabpauschale fliesst dem Anleger kein Geld zu, es wird lediglich
Steuer abgeführt; als Dividende erfasst, wiese die Anwendung eine Einnahme
aus, die es nie gab.

Verhalten heute: Die Bank wird erkannt, aber keine der vier
Dokumenttyp-Kennungen trifft ("Vorabpauschale Investmentfonds" ist weder
Kauf, Verkauf, Dividendengutschrift noch Kostenabrechnung). Über
"Direkte Dokumentenerfassung" wird der Beleg deshalb abgewiesen. Wird er im
Dividenden-Dialog von Hand ausgewählt, greift dagegen der dortige
Vorgabewert `DocumentType::Dividend`, und die Dividendenregeln laufen —
Ex-Tag, Zahltag, Depotnummer und Stückzahl kommen durch, Dividendensatz und
Steuern bleiben leer, weil der Beleg "Vorabpauschale pro St." statt
"Dividende pro Stück" schreibt. Das ist hingenommen: der Benutzer sieht am
leeren Pflichtfeld, dass hier etwas nicht passt.

Zur besseren Unterscheidbarkeit meldet `MainWindow` seither getrennt, ob die
BANK oder der BELEGTYP unbekannt war — dafür führt
`DocumentClassifier::Result` das neue Feld `bankMatched`, das gesetzt wird,
sobald die Bank erkannt ist, auch wenn die Typzuordnung anschliessend
scheitert. Vorher lautete die Meldung in beiden Fällen gleich und liess
offen, ob ein Konfigurationseintrag fehlt oder die Belegart schlicht nicht
verarbeitet wird.

#### Zwei Lesewege, zwei Auswahlregeln (Bugfix 21.08.2026)

Nessies Bugreport, unmittelbar nachdem der DKB-Beleg im Dialog erstmals
fehlerfrei lief:

    Keine passende Aktie im Portfolio gefunden für Dividenden-Dokument:
    WKN_850663_-_Ertragsabrechnung_Dividenden_vom_02.10.2018_…pdf

Derselbe Beleg, dieselbe `Documents.xml`, dieselbe Aktie im Portfolio — im
Dividenden-Dialog einwandfrei, per Drag&Drop nicht. Das ist der interessante
Teil der Meldung: sie schliesst die Konfiguration als Ursache aus und zeigt
auf den Unterschied zwischen den beiden Wegen.

Und den gibt es. Der Dialog parst über `ParserLib::Parser::doRegexParsing()`.
Die Direkte Dokumentenerfassung braucht die WKN aber, BEVOR ein Dialog
existiert — `MainWindow::resolveShareGuidForDocument()` muss erst die Aktie
finden, um überhaupt zu wissen, welchen Dialog sie öffnen soll. Sie geht
deshalb über `DocumentClassifier::extractWkn()`/`extractIsin()`, einen
zweiten, viel einfacheren Auswerter derselben Regeln.

**Die beiden Auswerter waren sich nicht einig.** `Parser` liest die Regel
vollständig: `FoundIndex` bestimmt, DER WIEVIELTE Treffer gilt, und aus ihm
zählt die erste NICHT-LEERE Fanggruppe. `extractFieldValue()` nahm dagegen
immer den ersten Treffer und daraus starr die Gruppe 1; `FoundIndex` stand
zwar in der Konfiguration, wurde hier aber nie gelesen.

Für die DKB ist das fatal, weil ihre WKN-Regel genau auf dieser Position
beruht:

    <Wkn FoundIndex="1">[(]((?:[A-Za-z0-9]{1,}))[)]</Wkn>

"Irgendetwas in runden Klammern" — und das erste solche Vorkommen ist die
Spaltenüberschrift des Belegs:

    Nominale   Wertpapierbezeichnung   ISIN           (WKN)
    Stück 40   MUSTER INC              US0001234567   (654321)

Der alte Weg lieferte also die Zeichenkette `WKN` an
`ShareRepository::findByWkn()`. Dass dabei keine Aktie herauskommt, ist der
freundlichste denkbare Ausgang — der Beleg hat schlicht keinen Dialog
geöffnet. Ein `Isin`-Ausdruck, der den Fehlgriff hätte auffangen können,
existiert im DKB-Dividendenblock nicht.

Betroffen waren **alle drei DKB-Belegarten** — Kauf, Verkauf und Dividende
teilen sich diese Regel —, nicht nur Dividenden. ING und Cortal Consors
blieben unauffällig, weil ihre Regeln auf `FoundIndex="0"` stehen und die
falsche Auswahl dort zufällig mit der richtigen zusammenfiel. Genau deshalb
fiel der Fehler jahrelang nicht auf: die einzige Bank, die ihn auslöst, ist
auch die einzige, deren Regeln positionsabhängig sind.

**Behoben** in `extractFieldValue()`, das jetzt die Auswahlregel des
`Parser` nachbildet: gewünschter Trefferindex, daraus die erste nicht-leere
Fanggruppe. Der frühere Rückfall "keine Fanggruppe → ganzer Treffer" ist
dabei entfallen, ebenfalls zugunsten der Gleichheit — `Parser` sammelt
ausschliesslich die Gruppen 1..n, eine Regel ohne Fanggruppe lieferte im
Dialog also ohnehin nichts.

@note Die eigentliche Lehre ist nicht der Tippfehler, sondern die Bauform:
zwei Auswerter für ein Format sind eine Fehlerquelle, die sich nicht durch
Sorgfalt beseitigen lässt. Sie zusammenzulegen wäre der saubere Weg,
scheitert aber daran, dass `Parser` ein `QObject` mit Signalen und Zustand
ist, während die Dokumentenerfassung eine reine Funktion braucht, die
zwischen "PDF liegt vor" und "Dialog wird geöffnet" laufen kann. Gewählt ist
deshalb die zweitbeste Absicherung: `tst_documentsxml` prüft für JEDE in
`Documents.xml` hinterlegte Bank, dass beide Wege aus derselben Regel
denselben Wert holen
(`test_capture_extractWknMatchesParserResult_allBanks`). Kommt eine vierte
Bank hinzu, ist sie ohne Zutun mitgeprüft; fehlt zu ihr ein Belegtext, sagt
der Testlauf das ausdrücklich.

#### Rohwerte aus Belegen: eine Regel je Zieltyp (Bugfix 22.08.2026)

Zwei Meldungen an einem Tag, beide an demselben Punkt: was ein Regex aus
einem Beleg herausschneidet, ist noch nicht das, was in ein Eingabefeld
gehört.

**1. Die Ordernummer wurde zur Zahl gemacht.** Der DKB-Kaufbeleg zeigt
"670835/66.00", im Formular stand "670835/66,00". Die Views schrieben jedem
einzeiligen Feld den Punkt in ein Komma um:

    if (auto* le = qobject_cast<QLineEdit*>(widget)) {
        QString norm = value; norm.replace('.', ',');
        le->setText(norm.trimmed());
    }

Gedacht war das für ZAHLENfelder — ein Beleg, der "39.998" schreibt, meint
39,998, und die Formulare rechnen deutsch. Nur trifft `qobject_cast<QLineEdit*>`
eben auch die Ordernummer, und in `ViewShareAdd` zusätzlich WKN, ISIN, Name
und die drei URL-Felder. Bei einer URL wäre die Umschreibung besonders
zerstörerisch ("www.example.com" → "www,example,com"); dass es dort nie
auffiel, lag allein daran, dass diese Felder nicht aus Belegen befüllt werden.

Unterschieden wird jetzt am **`QDoubleValidator`**: Zahlenfelder tragen einen,
Textfelder nicht. Das ist kein Kniff, sondern die einzige Eigenschaft, die
ohnehin schon genau diese Grenze zieht — und sie wächst mit: ein neues
Zahlenfeld bekommt seinen Validator sowieso, ein neues Textfeld nicht.

**2. Das Verkaufsdatum kam nicht an.** Bei einem DKB-Verkaufsbeleg stand im
Datumsfeld das heutige Datum statt des Belegdatums 27.02.2020. Die Analyse
meldete trotzdem "5/5 Pflicht" — und genau das ist der Hinweis: der Parser
HATTE einen Wert, die View konnte ihn nur nicht verwenden.

Die DKB beschriftet Datum und Uhrzeit gemeinsam:

    Schlusstag/-Zeit  27.02.2020 19:16:37

Die Regeln `Date` und `Time` fangen deshalb beide dieselbe Zeichenkette; jedes
Feld muss sich seinen Teil daraus holen. Die View reichte statt dessen den
ganzen Fang an `QDate::fromString(…, "d.M.yyyy")` weiter, bekam ein ungültiges
`QDate` — und tat dann nichts:

    if (d.isValid()) de->setDate(d);

Ohne `else`. Das Feld behielt seinen Vorgabewert, und der ist bei einem
`QDateEdit` das heutige Datum. Ein Verkauf aus 2020 wäre damit auf den Tag der
Erfassung gebucht worden, mitsamt allen Folgen für FIFO-Zuteilung und
Steuerjahr. Ein leeres Feld hätte man gesehen; ein plausibel aussehendes
falsches Datum sieht man nicht.

**Beides zusammengefasst in `app/utils/DocumentFieldValue.h`** — header-only
wie `ShareUpdateRules.h`, reine Funktionen: `toDate()`, `toTime()`,
`forTextField()`, `forNumericField()`. Eine Umwandlung je ZIELTYP, an einer
Stelle, für alle vier Formulare (Kauf, Verkauf, Dividende, Aktie anlegen).
`toDate()`/`toTime()` suchen sich ihren Teil aus dem Rohwert, egal was drum
herum steht; zweistellige Jahreszahlen bleiben bewusst aussen vor, weil
"27.02.20" 1920 oder 2020 sein kann und ein geratenes Jahrhundert schlimmer
ist als ein gemeldeter Fehlschlag.

**Misslingt die Umwandlung, wird das jetzt ANGEZEIGT** (`setFieldError()`)
statt still beim Vorgabewert zu bleiben. Das kann dazu führen, dass die
Zusammenfassung "Analyse OK — 5/5 Pflicht" meldet und daneben ein Feld ein
Fehlersymbol trägt: die Zusammenfassung zählt, was der PARSER geliefert hat,
das Symbol zeigt, was die View damit anfangen konnte. Die Doppelung ist
gewollt — die stille Variante war der Fehler.

@note Nebenbei repariert: In `ViewShareAdd` war der Zweig "Numeric QLineEdit"
**toter Code**. Der Zweig davor fing bereits jedes `QLineEdit` ab, die
Zahlenfelder kamen dort nie an. Folge: in diesem Dialog wurde noch nie ein
Dezimalpunkt umgeschrieben — die Ordernummer war dort also zufällig richtig,
ein "39.998" aus einem Beleg dagegen zufällig falsch. Beide Zweige sind jetzt
einer.

@note Zweite Nebenwirkung, die niemand gemeldet hat: bei einem Wert mit
Tausendertrenner ("1.234,56") wurde aus dem Punkt ebenfalls ein Komma
("1,234,56"), und `parseDouble()` machte daraus 0,00 — ein Preis über tausend
Euro fiel lautlos auf null. `forNumericField()` unterscheidet jetzt am Komma:
ist eines da, ist es der Dezimaltrenner und der Punkt kann nur
Tausendertrenner sein. Ein Beleg mit einem solchen Betrag lag nicht vor; die
Änderung stützt sich auf die Schreibweise, nicht auf einen Fund.

**Die DKB-Verkaufsregel hängt nicht mehr an der Nachbarspalte.** Sie lautete
`Schlusstag/-Zeit([0-9:. ]{1,})Auftraggeber` — sie verlangte also, dass rechts
neben der Uhrzeit ausgerechnet das Wort "Auftraggeber" steht, das zu einer
ganz anderen Spalte des Belegs gehört. Jetzt hängt sie nur noch an ihrer
eigenen Beschriftung, und `Time` holt sich die Uhrzeit hinter dem Datum. Das
war nicht die Fehlerursache — die Regel traf durchaus —, aber eine Bindung,
die beim nächsten Layoutwechsel der Bank ohne Grund gebrochen wäre.

@note Beim Nachbauen des Fixtures kam kurzzeitig die Frage auf, ob ein
DKB-VERKAUFSbeleg überhaupt einer Aktie zugeordnet werden kann: der Block hat
KEINE `Isin`-Regel als Fangnetz, seine `Wkn`-Regel sucht ein Klammerpaar, und
auf dem Screenshot stand die ISIN scheinbar ohne WKN daneben. Nessies Auskunft
vom 22.08.2026 hat das geklärt — die WKN steht dort sehr wohl, in Klammern wie
auf den übrigen DKB-Belegen; die Dokumentenvorschau hatte nur den rechten
Seitenrand abgeschnitten. Die positionsabhängige Regel greift also auch hier,
ein Zusatz erübrigt sich. Festgehalten in `test_dkb_sale_wkn` und
`test_capture_dkb_sale_extractWkn` — und das Fixture trägt die Spalte jetzt
mit, statt stillschweigend leichter zu sein als die Wirklichkeit.

@note Lehre fürs nächste Mal: ein Screenshot aus der Dokumentenvorschau zeigt
nicht zwingend die ganze Seitenbreite. Ein daraus abgeleitetes Fixture kann
deshalb Spalten verlieren, ohne dass es auffällt — hier hätte es beinahe zu
einer überflüssigen `Isin`-Regel geführt, deren Fehlgriff den Import mit "Das
gewählte Dokument gehört nicht zur aktuell geöffneten Aktie" abgebrochen
hätte.

---

### tst_mainwindow.cpp in eigene Testdateien aufteilen (09.08.2026, Klassen abgeschlossen 22.08.2026, Formulare 26.08.2026)

`tests/forms/tst_mainwindow.cpp` war auf **11.273 Zeilen** mit fünf
Testklassen gewachsen, obwohl TESTING.md ein Testziel je Form vorsieht. Nach
der Auslagerung aller vier Klassen sind es **5.823 Zeilen** und wieder eine
einzige Klasse — die Konvention "ein Testziel je Form" gilt jetzt für die
ganze Datei:

| Klasse | gehört nach | Stand |
| --- | --- | --- |
| `TestMainWindow` | bleibt in `tst_mainwindow.cpp` | — |
| `TestDividendForm` | `tst_dividendform.cpp` | **erledigt 22.08.2026** — 127 Testmethoden, eigenes CMake-Ziel `tst_dividendform` |
| `TestSalesForm` | `tst_salesform.cpp` | **erledigt 22.08.2026** — 123 Testmethoden, eigenes CMake-Ziel `tst_salesform` |
| `TestOwnMessageBox` | `tst_ownmessagebox.cpp` | **erledigt 22.08.2026** — 26 Testmethoden, eigenes CMake-Ziel `tst_ownmessagebox` |
| `TestBackupForm` | `tst_backupform.cpp` | **erledigt 22.08.2026** — 14 Testmethoden, eigenes CMake-Ziel `tst_backupform` |

Testmethoden-Bilanz der Auslagerung insgesamt: 250 (`TestMainWindow`,
verbleibend) + 127 (`TestDividendForm`) + 123 (`TestSalesForm`) + 26
(`TestOwnMessageBox`) + 14 (`TestBackupForm`) = 540 Testmethoden, die zu
irgendeinem Zeitpunkt in `tst_mainwindow.cpp` standen. Für den letzten
Schritt dieser Session allein galt: 290 (Stand vor der Auslagerung von
`TestOwnMessageBox`/`TestBackupForm`) = 250 + 26 + 14 — keine verloren, keine
doppelt.

@note Das Muster steht: `tst_buysform.cpp` ist genau so aus dieser
Datei herausgelöst worden und war die Vorlage für `tst_dividendform.cpp` —
eigenes CMake-Ziel, eigene Kopie von `openMemoryDb()`, eigene
Klassen-Helfer (`tst_dividendform.cpp`: `makeShareGuid()`, `makeDividend()`,
`makeDepotBuy()`), eigene Stubs. `insertTestShare()` gibt es nur in
`tst_shareeditform.cpp`, nicht in den beiden anderen.

@note Nessies Vorgabe 22.08.2026: als eigenes Vorhaben in einem separaten
Chat.

@note Umzug `TestSalesForm` (22.08.2026): 123 Testmethoden, mitgenommen
wurden `StubModelSaleEdit`, `StubViewSaleEdit` und der Dateihelfer
`makeSale()` — alle drei standen in `tst_mainwindow.cpp` und wurden
ausschliesslich von dieser Klasse benutzt. Gegenüber `tst_dividendform`
kommt `SaleFifoAllocator` in die Quellenliste (PresenterSaleEdit rechnet die
FIFO-Zuteilung des jüngsten Verkaufs live nach); `DailyValuesRepository` und
`DividendVolumeChecker` entfallen.

@note Umzug `TestOwnMessageBox`/`TestBackupForm` (22.08.2026), letzte zwei
Klassen: anders als bei `TestSalesForm`/`TestDividendForm` gab es hier keine
eigenen Stub-Klassen und keine Klassen-Helfer außerhalb der jeweiligen Klasse
— beide Blöcke waren bereits vollständig in sich geschlossen, reine
Kopie ohne Extraktion zusätzlicher Symbole.
`TestBackupForm` ist der Sonderfall: drei seiner 14 Tests
(`test_createBackup_*`) konstruieren ein echtes `MainWindow`, weil
`createBackup()` eine private Methode von `MainWindow` ist (siehe
Begründung in `tst_backupsettingsform.cpp`, die dort bewusst nur die
BackupSettingsForm-UI testet, nicht die Backup-Erstellung selbst). Die
Quellenliste von `tst_backupform` in `tests/forms/CMakeLists.txt` ist deshalb
praktisch identisch mit der von `tst_mainwindow` — einzige Ausnahme:
`FakeNetworkAccessManager`, das nur `TestMainWindow` selbst braucht, nicht
`MainWindow.cpp` und nicht `TestBackupForm`. `TestOwnMessageBox` ist dagegen
der leichteste aller fünf Umzüge — weder Datenbank noch `MainWindow`, nur
`OwnMessageBox` + `IconProvider` (fürs Icon-Label), `QTEST_MAIN` statt
eigenem `main()`, da keine formatierten Beträge verglichen werden.

@note Lehre aus dem DividendForm-Umzug (22.08.2026): Der gemeinsame `main()`
von `tst_mainwindow.cpp` setzt `QLocale::setDefault(QLocale::German)`, bevor
die `QApplication` entsteht. Jede herausgelöste Datei braucht diese Zeile in
ihrem eigenen `main()`, sonst schlagen alle Vergleiche gegen formatierte
Beträge (`"1,50"`, `"0,0000 %"`) auf einem Runner mit englischer System-Locale
fehl — `tst_buysform` kommt ohne sie aus, weil es keine solchen Vergleiche
enthält. `Version.h`/`SPM_VERSION_STRING` und `${CMAKE_BINARY_DIR}/app` gehören
dagegen NICHT mit übernommen; die braucht nur der Fenstertitel-Versionstest in
`TestMainWindow`.

#### Zweite Stufe: die Formulare (26.08.2026)

Nach dem Klassen-Umzug blieb `TestMainWindow` mit 255 Testmethoden die
groesste Testklasse des Projekts — sie testete neben `MainWindow` selbst noch
drei komplette MVP-Trios, die nie hierher gehoert hatten. Diese sind jetzt
ebenfalls heraus:

| Ziel | Tests | Art |
| --- | --- | --- |
| `tst_mainwindow` | 114 | verbleibend, 3.634 Zeilen |
| `tst_brokeragesform` | 72 | neu |
| `tst_shareeditform` | 39 + 27 = 66 | erweitert, Klasse `TestViewShareEdit` → `TestShareEditForm` |
| `tst_shareaddform` | 32 | neu |
| `tst_appsettings` | 10 | neu, in `tests/config/` |

Bilanz: 114 + 72 + 27 + 32 + 10 = 255 — keine Testmethode verloren, keine
doppelt.

@note Der urspruenglich verabredete Zuschnitt sah 85 verbleibende Tests vor
und wollte 45 statt 27 nach `tst_shareeditform` schieben. Die Zahl 45 war aus
einem zusammenhaengenden Zeilenbereich abgeleitet und hatte 18 Faelle
mitgenommen, die MainWindow-Member pruefen (`updateTypeLabel()`,
`buildDailyValuesWarningMessage()`, `buildSplitAuditWarningMessage()`,
`describeFactorAsRatio()`, `deleteShare()`). Sie waeren in
`tst_shareeditform` nicht uebersetzbar gewesen, ohne `MainWindow.cpp` in
dessen Quellenliste zu ziehen — genau die Abhaengigkeit, die eine Auslagerung
vermeiden soll. Lehre: bei einer Auslagerung entscheidet die
Compile-Abhaengigkeit des Blocks, nicht seine Lage in der Datei.

@note Aus demselben Grund sind die sechs Chart- und fuenf
ShareDetails-Faelle in `tst_mainwindow` geblieben, obwohl `tst_chartform`
und `tst_sharedetailsform` thematisch besser passen wuerden: die
Chart-Faelle konstruieren ein echtes `MainWindow` und brauchen dessen
Fixture (`seedDepotwertPortfolio()`, `findFinalTable()`), die
ShareDetails-Faelle echte `ViewShareDetails`-Dialoge samt Datenbank. Beide
Ziele laufen heute ohne Widgets und ohne Datenbank — `tst_sharedetailsform`
ist das schlankste Ziel im Projekt — und sollen es bleiben.

@note Anders als bei den vier Klassen-Umzuegen ging es hier nicht um ganze
Testklassen, sondern um Bloecke INNERHALB einer Klasse. Mitgenommen wurden
jeweils die zugehoerigen Stub-Klassen (`StubModelShareAdd`/
`StubViewShareAdd`, `StubViewShareEdit`/`StubModelShareEdit`,
`StubModelBrokerageEdit`/`StubViewBrokerageEdit`) und Kopien der benoetigten
Fixture-Helfer. In `tst_mainwindow` sind damit sechs Stub-Klassen und 13
Includes entfallen. Die Kollision in `tst_shareeditform` — dort gab es
`insertTestShare(wkn, name)` mit anderer Semantik bereits — ist durch
Umbenennung der Zuwanderer geloest (`insertFixedTestShare()`,
`insertTestBuyForShare()`), nicht durch Zusammenlegen: die beiden Helfer tun
Verschiedenes, ein gemeinsamer Name haette das verdeckt.

@note `test_shareAddDialog_canBeConstructed` ist bewusst in `tst_mainwindow`
geblieben. Der Test oeffnet `ViewShareAdd` aus dem MainWindow heraus und
prueft dessen Verdrahtung — er gehoert zum MainWindow, nicht zum Dialog.

@note Bewusst NICHT zusammen mit einem Feature erledigen. Eine reine
Umstrukturierung ohne sichtbaren Nutzen sollte für sich stehen, damit bei
einem Fehlschlag nicht gleichzeitig ein neues Feature im Verdacht steht.

---

### Skalenbewusste Mengenprüfung im Verkaufsformular (Bug, 11.08.2026, gefixt 20.08.2026)

Während der Analyse eines Feldfalls zeigte das Verkaufsformular grüne Haken
und eine vollständige Gewinnermittlung, obwohl die angeforderte Menge
(3.800) die verfügbare (190) deutlich überstieg, beides auf heutiger Skala.
`SaleFifoAllocator::allocate()` deckelte die Zuteilung still nach unten,
statt einen Fehler zu melden. Dass das damalige Ergebnis trotzdem stimmte,
war Zufall — weil die gesamte Position verkauft wurde; bei einem
Teilverkauf wäre es stillschweigend falsch gewesen. Der Punkt stand deshalb
zunächst offen: der Feldfall selbst entstand aus fehlerhaften Split-Daten,
nicht zwingend aus einem Programmfehler, und ob die Lücke im Code
tatsächlich noch bestand, war nicht abschließend geprüft.

**Prüfergebnis (20.08.2026):** Ja, die Lücke bestand weiterhin —
`PresenterSaleEdit` fragte vor dem Speichern an keiner Stelle ab, ob die
verfügbaren Käufe die eingegebene Verkaufsmenge überhaupt decken. Weder das
Live-Feld (`onVolumeOrPriceEdited()`, prüft nur `volume() > 0.0`) noch
`validateInput()` (Pflichtfelder, doppelte Auftragsnummer, doppeltes
Dokument) sahen einen entsprechenden Vergleich vor.

**Fix (20.08.2026):** Zwei neue statische Methoden in `SaleFifoAllocator`
— `totalAvailableVolumeToday()` (Summe der verfügbaren Käufe, skalenbewusst
auf heutige Skala umgerechnet, wie schon intern in `allocate()`) und darauf
aufbauend `isSaleVolumeCovered()` — machen die bislang implizite Deckelung
explizit prüfbar, ohne das bestehende (weiterhin genutzte) Verhalten von
`allocate()` selbst zu ändern. `PresenterSaleEdit` nutzt beide neu an zwei
Stellen: im Live-Icon (`onVolumeOrPriceEdited()`, läuft bei
`editingFinished`) und zusätzlich blockierend in `validateInput()`
unmittelbar vor dem eigentlichen Speichern — mit einer Meldung, die
angeforderte und verfügbare Menge konkret in Stück beziffert, statt nur
allgemein auf einen Fehler hinzuweisen. Für einen älteren, nicht-jüngsten
Verkauf greift die Prüfung bewusst nicht (neuer private Helfer
`isRequestedVolumeCovered()` gibt dort unbedingt `true` zurück): die
Mengenfelder sind für diesen Fall gesperrt (nur das Dokument ist editierbar,
siehe `ViewSaleEdit::setButtonStates()`, `readOnlyMode`), und
`loadAvailableBuysForDepotExcludingSale()` bucht ohnehin nur den einen
bearbeiteten Verkauf zurück, nicht die vollständige FIFO-Historie zwischen
ihm und heute — eine Prüfung wäre dort weder nötig noch belastbar.

Tests: `tst_salefifoallocator.cpp` (u. a. der Feldfall selbst — 3.800 gegen
190 — sowie ein skalenbewusster Split-Fall zwischen Kauf- und
Verkaufsdatum) und `tst_salesform.cpp` (`TestSalesForm`: Live-Icon bei zu
hoher Menge, blockiertes `onSave()` samt Fehlertext, Grenzfall exakte
Deckung bleibt erlaubt, Dokument-only-Edit eines älteren Verkaufs bleibt
unberührt; bis zum 22.08.2026 in `tst_mainwindow.cpp`).

### Footer-Lücke bei freistehenden Kosteneinträgen (Bug, 05.08.2026, gefixt 20.08.2026)

`ShareCalculator::compute()` berücksichtigte freistehende Brokerage-Einträge
(weder `buy_guid` noch `sale_guid` gesetzt, angelegt über die
Kosten-Verwaltung) nur in `totalBrokerage`, nicht in `completePurchase` oder
`salePayoutFinal`. Die Spalte "Komplette Entwicklung" war dadurch um deren
Betrag zu hoch — im Grid, im Footer und in `ShareDetailsForm`, sowohl im
Marktwert- als auch im Depotwert-Tab (beide hängen über
`realizedProfitLossWithFees` von `completePurchase` ab). Der Depotwert-Chart
rechnete an dieser Stelle bereits korrekt (`ModelPortfolioChart::
loadPortfolioInput()`, summiert `findByShare()` vollständig inklusive der
freistehenden Einträge) und wich deshalb bis zum Fix vom Footer ab (siehe
"PortfolioChartForm-Details").

**Fix (20.08.2026):** In `ShareCalculator::compute()` wird nach der
Käufe-Schleife zusätzlich über `brokerageRepo.findByShare(guid)` iteriert;
Einträge mit leerem `buyGuid()` UND leerem `saleGuid()` addieren ihre
`brokerageReduction()` zu `completePurchase`. `completePurchaseMarket` bleibt
bewusst unverändert — der Marktwert-Zweig schließt grundsätzlich jede
Brokerage aus, unabhängig davon, ob sie kauf-, verkaufs- oder freistehend
gebunden ist. Damit ist der Fix exakt symmetrisch zur bereits bestehenden
Behandlung kauf-/verkaufsgebundener Brokerage-Einträge weiter oben in
derselben Funktion, und Grid/Footer stimmen jetzt automatisch mit dem
Depotwert-Chart überein. Tests: `tst_sharecalculator.cpp`,
`test_freestandingCost_addedToCompletePurchaseOnly`,
`test_freestandingCost_reducesCompleteEntwicklungBothTabs`,
`test_freestandingCost_doesNotDoubleCountLinkedBrokerage`.

### Tageswert-Historie bei Bestand > 0 erzwingen (Feature, 06.08.2026)

Aktien mit Update-Typ "Markt-Preis" oder "Keine" bauen keine
Tageswert-Historie auf. Ohne diese Historie lassen sie sich an keinem
vergangenen Stichtag bewerten und werden deshalb vollständig aus dem
Depotwert-Chart ausgeschlossen (siehe "PortfolioChartForm-Details",
"Datumsraster, Kurs-Fortschreibung, Aktien ohne Historie"). Solange Anteile
im Bestand sind, ist diese Kombination kein Wunsch des Nutzers, sondern ein
Datenproblem — der Chart zeigt dann eine Kurve, die diese Positionen
stillschweigend weglässt.

#### Die Regel liegt in einem eigenen Modul

`app/utils/ShareUpdateRules.h` hält die Regel als einzige Quelle:

| Funktion | Bedeutung |
| -------- | --------- |
| `requiresDailyValues(volume)` | Bestand vorhanden, Tageswerte also Pflicht |
| `updateTypeIncludesDailyValues(type)` | `Both` oder `DailyValues` |
| `isUpdateTypeAllowed(type, volume)` | Kombination aus beidem |
| `sharesNeedingDailyValues(list)` | Filtert eine Aktienliste auf die Verstöße |

Die Schwelle `kVolumeEpsilon = 1e-9` ist dieselbe wie in
`ModelSaleEdit::loadAvailableBuys()`. Grund: der Bestand entsteht als Summe
über `volume - volumeSold` aller Käufe und kann bei einer vollständig
verkauften Position ein paar ULP neben 0 landen; ein `> 0.0` würde diese
Aktien fälschlich als Bestand werten und eine Meldung auslösen, die sich
nicht abstellen lässt.

`ShareUpdateRules::ShareState` ist bewusst kein `ShareObject`: die Regel muss
ohne Datenbank prüfbar bleiben, und der Bestand ist ohnehin bereits berechnet,
wenn die Aufrufer sie brauchen.

@note Das Modul ist header-only und damit eine bewusste Abweichung von den
übrigen `utils/`-Modulen, die alle ihre `.h`/`.cpp`-Teilung haben. Es enthält
nur eine Handvoll Vergleiche ohne Zustand. Ausschlaggebend war die Testseite:
drei Testziele kompilieren `ViewShareEdit.cpp` und eines `MainWindow.cpp` —
eine eigene Übersetzungseinheit müsste in jedes davon eingetragen werden, und
ein vergessener Eintrag schlägt als Linkerfehler auf, nicht als etwas
Aussagekräftiges. Die anderen `utils/`-Module behalten ihre Teilung, weil sie
echtes Implementierungsgewicht tragen.

#### ViewShareEdit: Auswahl gesperrt, Bestehendes nicht angetastet

`IViewShareEdit::setDailyValuesRequired(bool)` (neu) deaktiviert die Radios
"Markt-Preis" und "Keine" und blendet eine rote Hinweiszeile darunter ein.
`PresenterShareEdit::loadAndPopulate()` ruft die Methode direkt nach
`setCurrentVolume()` auf — die Entscheidung trifft also der Presenter, die
View spiegelt sie nur. Der Aufruf muss NACH `loadShare()` liegen, weil
`loadShare()` den gespeicherten Update-Typ anhakt.

Bei Aktien, die vor dieser Umstellung angelegt wurden, kann eine jetzt
unzulässige Auswahl gespeichert sein. Diese bleibt sichtbar angehakt (Qt
stellt einen deaktivierten `QRadioButton` weiterhin gesetzt dar) — der Dialog
schreibt nichts von selbst um. Bewusste Entscheidung: eine stille Korrektur
gespeicherter Daten beim bloßen Öffnen eines Dialogs wäre für den Nutzer nicht
nachvollziehbar. Die eigentliche Blockade sitzt stattdessen in
`PresenterShareEdit::validateInput()`, das per `isUpdateTypeAllowed()` prüft
und das Speichern mit einer erklärenden Meldung abbricht. Ohne diese zweite
Prüfung käme der unzulässige Wert unverändert wieder in die Datenbank zurück.

Geprüft wird dabei ausschliesslich die AKTIVE Änderung: der Presenter merkt
sich in `m_loadedUpdateType`, was beim Öffnen aus der Datenbank kam, und
lässt einen unveränderten Altbestandswert passieren.

Diese Lockerung kam nachträglich hinzu (06.08.2026), nachdem beim Durchsehen
ein Fall auffiel, den die strenge Variante in eine Sackgasse geführt hätte:
eine Aktie, für die es gar keine Tageswert-Quelle gibt — ein delistetes
Papier etwa, oder eines, das die Quelle schlicht nicht führt. An einer
solchen Aktie liesse sich mit der strengen Prüfung überhaupt nichts mehr
ändern, nicht einmal eine Namenskorrektur, und der einzige Ausweg wäre der
Verkauf gewesen.

Der Weg bleibt trotzdem eine Einbahnstrasse: "Beide" und "Tages-Werte" sind
jederzeit wählbar, zurück auf "Markt-Preis" oder "Keine" kommt man bei
Bestand nicht mehr — auch nicht von einem unzulässigen Altwert auf einen
anderen unzulässigen Wert. Die Startmeldung nennt solche Aktien weiterhin,
denn die Datenlücke besteht ja tatsächlich fort.

#### ViewShareAdd hatte nie eine Auswahl

Die ursprüngliche Notiz nannte `ViewShareAdd` als betroffen. Das war eine
Fehlannahme: der Anlage-Dialog bietet gar keine Update-Typ-Auswahl an, weder
in `IViewShareAdd` noch als Widget. `PresenterShareAdd::onSave()` rief
`setUpdateType()` nie auf, die neue Aktie erhielt also den Vorgabewert
`ShareUpdateType::Both` aus `ShareObject`. Faktisch war der Dialog damit schon
korrekt — allerdings nur beiläufig.

`onSave()` setzt den Wert jetzt explizit. `validateInput()` erzwingt dort
bereits `volume() > 0`, eine neu angelegte Aktie hat also immer Bestand und
braucht zwingend Tageswerte. Ohne die explizite Zeile würde eine spätere
Änderung des Vorgabewerts in `ShareObject` stillschweigend Aktien ohne
Kurshistorie anlegen.

#### Startmeldung für den Altbestand

Aktien, die vor dieser Umstellung angelegt wurden, erreicht die Sperre im
Editier-Dialog nicht von selbst — ohne aktiven Hinweis bliebe der Fehlstand
unbemerkt. `MainWindow::warnAboutSharesWithoutDailyValues()` zeigt deshalb
einmal je Programmstart eine Meldung mit Name, WKN und aktuellem Update-Typ
der betroffenen Aktien, dazu die Begründung und die Handlungsanweisung.

Die Meldung nennt ausdrücklich, dass Wartezeit echter Datenverlust ist: die
Quellen liefern nur ein begrenztes Zeitfenster rückwirkend, die in der
Zwischenzeit ausgelaufenen Tage sind dauerhaft weg (dieselbe Einschränkung wie
unter "Aktiensplits werden nicht behandelt" beschrieben). Kein "nicht mehr
anzeigen"-Haken — die Meldung verschwindet von selbst, sobald die Einstellung
stimmt. Zusätzlich geht eine Zeile in den Meldungsbereich, damit der Hinweis
nach dem Schließen des Dialogs nicht spurlos verschwindet.

Zwei Umsetzungsdetails:

- Die Liste entsteht ohne zusätzliche Datenbankzugriffe in
  `populatePortfolioTables()`. Diese Methode berechnet je Aktie ohnehin
  `ShareValues`, und `ShareValues::volume` IST der gehaltene Bestand — es
  bleibt eine Zuweisung je Aktie.
- Der Aufruf läuft per `QTimer::singleShot(0, ...)` am Ende des
  "Portfolio geladen"-Zweigs von `initialize()`. Ohne die Verzögerung
  erschiene der modale Dialog vor dem fertig gezeichneten Hauptfenster, der
  Nutzer sähe seinen Kontext also nicht (gleiche Begründung wie beim
  Tray-Start).

Die Beschriftungen in der Meldung sind wortgleich zu den Radiobuttons in
`ViewShareEdit`, damit der Nutzer die genannte Einstellung dort direkt
wiederfindet.

Die Meldung erscheint nur im Produktivkonstruktor. Der bereits vorhandene
Test-Konstruktor `MainWindow(QNetworkAccessManager*, QWidget*)` setzt
`m_showStartupWarnings` auf `false` — das ist seit 06.08.2026 der zweite
Unterschied zwischen den beiden Konstruktoren neben der Parser-Verdrahtung.

Notwendig wurde das, weil zahlreiche Tests in `tst_mainwindow.cpp` Aktien mit
Update-Typ `MarketPrice` samt Käufen anlegen — also genau den Fall, den die
Meldung anprangert — und anschliessend `QApplication::processEvents()` rufen.
Der verzögerte Aufruf würde dort feuern und den Test in `exec()` dauerhaft
blockieren, im CI-Runner ebenso. Die Alternative, alle betroffenen Tests
umzuschreiben, hätte deren Prüfgegenstand verwässert; die Alternative, den
Dialog nicht-modal zu zeigen, hätte ein Fremdwidget als Kind des Hauptfensters
hinterlassen, das die widgetsuchenden Testhelfer stört.

Untestbar bleibt dadurch allerdings nur noch das Öffnen des Dialogs selbst.
Der Textaufbau steckt in zwei `public static`-Helfern —
`MainWindow::updateTypeLabel()` und
`MainWindow::buildDailyValuesWarningMessage()` — nach derselben Konvention
wie `buildDailyValuesUrl()` und `shouldMinimizeToTray()`.

Ausschlaggebend war die Fehlerform: liefe der Textaufbau falsch, bliebe die
Meldung leer oder nennte falsche Beschriftungen. Das Ausbleiben eines Dialogs
sieht für den Nutzer aber genauso aus wie "alles in Ordnung" — ein solcher
Fehler würde nie auffallen. Genau diese Klasse von Fehlern soll nicht hinter
einem untestbaren `exec()` verschwinden.

@note Der verbleibende Rest — Liste leer prüfen, Dialog öffnen — ist
konsistent mit der bestehenden Projektkonvention, `exec()`-getriebene
Dialogpfade nicht zu automatisieren (siehe `openCaptureDialog()` und die
`onBrowseDocument()`-Methoden der fünf Editier-Dialoge).

### Die Anwendung darf nur einmal gestartet werden (Feature, 03.08.2026)

Ergänzung zum Tray-Feature (siehe direkt darunter) — ein zweiter Start soll
nicht dieselbe Portfolio-SQLite-Datei parallel öffnen (Datenintegrität),
sondern stattdessen die bereits laufende Instanz in den Vordergrund holen.

Neue Klasse `SingleInstanceGuard` (`app/core/`, analog `Database`/
`DocumentRootMigrator` dort):

- **Sperrmechanismus:** `QLockFile` statt des klassischen
  `QSharedMemory`-Tricks — erkennt einen verwaisten Lock nach einem Absturz
  der vorherigen Instanz automatisch selbst (prüft, ob die im Lock
  gespeicherte PID noch existiert) und verwirft ihn, ohne dass manuelles
  Aufräumen nötig wäre. Die Lock-Datei liegt im selben
  `QStandardPaths::AppConfigLocation`-Verzeichnis wie `settings.ini`
  (`AppStartup::settingsPath()`) — aus demselben Grund stabil über
  AppImage/Windows-Installer/portable Builds hinweg (siehe "settings.ini
  nicht persistent im AppImage").
- **Benachrichtigung der laufenden Instanz:** `QLocalServer`/
  `QLocalSocket` — eine zweite gestartete Instanz, die den Lock bereits
  belegt vorfindet, verbindet sich kurz zum lokalen Server der ersten
  Instanz und schickt ein "Aktivieren"-Signal (`activationRequested()`),
  bevor sie sich selbst beendet.
- `SingleInstanceGuard::buildServerName(organizationName, applicationName)`
  — `public static`, reine String-Logik (Org-/App-Name → Bezeichner für
  Lock-Datei und `QLocalServer`-Name), bewusst von `tryAcquire()` getrennt
  und direkt testbar, gleiches Testbarkeits-Prinzip wie
  `buildDailyValuesUrl()`. `tryAcquire()`/`activationRequested()` selbst
  (echtes `QLockFile` + `QLocalServer`/`QLocalSocket` über mehrere echte
  Prozesse) bleiben bewusst ungetestet — kein sauberer Weg, das
  deterministisch in einem einzelnen QTest-Lauf zu simulieren, analog zu
  anderen bereits akzeptierten Testlücken bei echten
  System-Interaktionen (`QDialog::exec()`, echte `QSoundEffect`-Wiedergabe).

**Ablauf in `main.cpp`:** direkt nach `app.setWindowIcon(...)`, noch VOR
`AppStartup::loadSettings()`/`openDatabase()`, damit eine zweite Instanz die
Datenbank gar nicht erst berührt. Bei belegtem Lock zeigt `main()` einen
kurzen `QMessageBox::information()`-Hinweis ("läuft bereits") und beendet
sich sofort mit `return 0` (Nessies Vorgabe 03.08.2026: Kombination aus
"laufende Instanz nach vorne holen" **und** "kurzer Hinweis in der zweiten
Instanz", nicht nur eines von beidem).

**Wiederverwendung von `MainWindow::restoreFromTray()`:** statt neuen Code
fürs "nach-vorne-Holen" zu schreiben, wurde die bestehende
`restoreFromTray()`-Methode (bisher nur für den Tray-Wiederherstellen-Pfad
gedacht) von `private` auf `public` gestellt und `SingleInstanceGuard::
activationRequested()` direkt in `main.cpp` daran verbunden — sie
funktioniert unverändert korrekt, egal ob das Fenster gerade im Tray
versteckt, nur minimiert oder einfach von anderen Fenstern verdeckt ist
(`m_trayIcon->hide()` darin ist ein No-op, wenn kein Tray-Icon sichtbar
war).

### Minimieren wahlweise in Taskleiste oder Tray (Feature, 03.08.2026)

Neue Option `AppSettings::trayOnMinimizeEnabled()` (Standard: **aus**, opt-in
— bestehende Installationen verhalten sich nach dem Update unverändert),
konfigurierbar über einen neuen Dialog `TraySettingsForm` (Einstellungen →
"&Tray...", gleiches leichtgewichtige Einzel-`QDialog`-Muster wie
`BackupSettingsForm`/`SoundSettingsForm` — keine eigene
IView/IModel/Presenter-Trias nötig, da reine Einstellungsmaske ohne
eigenständige Fachlogik).

Ist die Option aktiv **und** ein Infobereich auf dem System verfügbar
(`QSystemTrayIcon::isSystemTrayAvailable()`), versteckt `MainWindow` sich
beim Minimieren vollständig statt in der Taskleiste zu erscheinen, und zeigt
stattdessen ein Symbol im Infobereich (`m_trayIcon`, siehe
`IconProvider::appIcon()` weiter unten für das verwendete Icon). Ein
einfacher Klick auf das Symbol (`QSystemTrayIcon::Trigger`) oder "Anzeigen"
im Kontextmenü (`m_actionTrayShow`, Icon: `IconProvider::ShowWindow`) stellt
das Fenster wieder her; das Kontextmenü enthält zusätzlich die bereits
vorhandene `m_actionQuit`. Bewusst **nicht** umgesetzt: Schließen per
X-Button bleibt unverändert "Beenden" — das war nicht Teil dieses Features
(Nessies Entscheidung 03.08.2026).

**Umsetzung:**

- `MainWindow::setupTrayIcon()` — erstellt `m_trayIcon` inkl. Kontextmenü nur
  einmal beim Start, no-op falls kein Tray verfügbar ist (u. a. manche
  Linux-Desktopumgebungen sowie headless/offscreen CI — dort bleibt
  `m_trayIcon == nullptr`, das Feature ist dann automatisch komplett
  inaktiv). Das Icon selbst ist nur sichtbar, während das Fenster tatsächlich
  ins Tray versteckt ist — nicht dauerhaft ab dem Programmstart.
- `MainWindow::changeEvent()` (neu überschrieben) reagiert auf
  `QEvent::WindowStateChange` in Kombination mit `isMinimized()`. Das
  eigentliche `hide()`/Tray-Icon-`show()` läuft verzögert über
  `QTimer::singleShot(0, ...)` statt direkt im Event-Handler — gleiches
  Muster wie an anderer Stelle in dieser Klasse für Operationen, die erst
  nach dem laufenden Event-Durchlauf sicher ausgeführt werden können, da ein
  direktes `hide()` sich auf manchen Plattformen mit dem noch nicht
  abgeschlossenen Fensterzustandswechsel des Fenstermanagers überschneiden
  kann.
- Die reine Entscheidungslogik ist als **`public static`**
  `MainWindow::shouldMinimizeToTray(bool settingEnabled, bool
  trayIconAvailable)` ausgelagert (gleiches Testbarkeits-Prinzip wie
  `buildDailyValuesUrl()`/`resolveShareGuidForDocument()`) — direkt testbar
  ohne echtes `QSystemTrayIcon` und unabhängig davon, ob in der
  Test-/CI-Umgebung tatsächlich ein Infobereich verfügbar ist.
- `MainWindow::restoreFromTray()` — versteckt `m_trayIcon` wieder und holt
  das Fenster per `showNormal()` + `raise()` + `activateWindow()` zurück;
  verbunden sowohl mit dem Einfachklick auf das Tray-Icon als auch mit
  `m_actionTrayShow`.

**Bugfix (03.08.2026, noch am selben Tag, Nessies Rückmeldung):** Die erste
Fassung verwendete für `m_trayIcon` selbst ebenfalls
`IconProvider::ShowWindow` (`show_window_24.png`, ein einzelnes 24px-
Pixmap) — das passte als Kontextmenü-Icon (normale `QIcon`-Menü-Größe), sah
als eigentliches, von `QSystemTrayIcon` gerendertes Tray-Icon aber "komisch"
aus: das System skaliert ein einzelnes festes Pixmap auf seine eigene,
meist andere Tray-Zielgröße (z. B. 16px unter Windows), was verzerrt/
unscharf wirkt. Zudem war das Motiv (ein "Fenster anzeigen"-Symbol)
ohnehin nicht als Anwendungslogo gedacht.

Es existierten bereits vier PNG-Auflösungen eines eigenen App-Icons
(`app_icon_16/32/48/256.png`) auf der Festplatte, aber ohne
`resources.qrc`-Eintrag. Behoben durch:

- `resources.qrc`: neuer `<qresource prefix="/icons/app">`-Block mit den
  vier PNGs (`app_icon.ico` bewusst ausgenommen — reines
  Windows-Installer-Material für Inno Setup, kein Qt-Ressourcen-Icon).
- `IconProvider::appIcon()` (neu, `public static`): kombiniert alle vier
  Auflösungen per `QIcon::addFile()` zu einem mehrstufigen `QIcon`, aus dem
  Qt automatisch die zur jeweiligen Zielgröße passende Auflösung wählt.
  Bewusst getrennt vom `IconName`-Enum/Icon-Set-Mechanismus (der schaltet
  zwischen *Stilen* desselben Icons um, hier geht es um *Auflösungsstufen*
  derselben, festen App-Identität, unabhängig vom aktiven Icon-Set).
- `MainWindow::setupTrayIcon()` verwendet jetzt `IconProvider::appIcon()`
  für `m_trayIcon` selbst; das Kontextmenü-Icon bei "Anzeigen"
  (`m_actionTrayShow`) bleibt unverändert bei `IconProvider::ShowWindow`,
  passte dort laut Nessie bereits.
- `main.cpp`: `QApplication::setWindowIcon(IconProvider::appIcon())`
  ergänzt (statt nur auf `MainWindow`, damit auch Dialoge dasselbe Icon
  erben) — Titelleiste/Taskleiste zeigten zuvor nur das generische
  Qt-Standardsymbol, fiel im selben Zuge auf.

### Vortag-Spalte + Piktogramm-Spalte: Tooltip mit Gesamtänderung (Feature, 02.08.2026)

Beim Hovern über die "Vortag"-Spalte **und** die Entwicklungs-Pfeil-Icon-
Spalte direkt davor (`PrevDayChart`) im Portfolio-Grid (Depotwert- **und**
Marktwert-Tab) zeigt ein Tooltip die Gesamtänderung der Position statt der
reinen Pro-Aktie-Kursänderung — also `aktuell gehaltene Anteile ×
Kurswert-Entw. (prevDayDiff)`, gerundet mit `ShareCalculator::roundAway()`.
Dieselbe Formel verwendet bereits `PresenterShareDetails::buildVortagBox()`
für die "Vortag"-Box in `ShareDetailsForm` — hier direkt über
`ShareCalculator::roundAway()` aufgerufen (kein Grund für die dortige
DB-freie Kopie, da `MainWindow` `ShareCalculator.cpp` ohnehin bereits linkt).

**Finales Layout (Grid):**

```
Gesamtänderung Aktie:
40,0000 Stk. × +12,30 € = +492,00 €
```

- Zeile 1 ist reine Beschriftung ohne Wert.
- Zeile 2 ist der Rechenweg. Anteile-Anzahl mit **vier** statt zwei
  Nachkommastellen (`tooltipVolumeStr`, nur im Tooltip — die "Anteile"-Spalte
  selbst zeigt weiterhin zwei Nachkommastellen über `volumeStr`), damit die
  von Auge nachvollzogene Multiplikation exakt zum Ergebnis passt.
  Seit 21.12.2026 überholt: Spalte und Tooltip zeigen die Anteile beide über
  `ValueFormatter::formatVolume()` mit fünf Nachkommastellen, die
  Sonderbehandlung im Tooltip ist entfallen (siehe "Erledigt / Archiv",
  "Stückzahl mit fünf Nachkommastellen").
- Pro-Stück-Wert (`+12,30 €`) **und** Gesamtergebnis (`+492,00 €`) sind
  jeweils nach ihrem **eigenen** Vorzeichen eingefärbt (grün/rot), unabhängig
  voneinander — z. B. kann der Kurs gefallen sein (Pro-Stück-Wert rot),
  während 0 Anteile gehalten werden (Gesamtergebnis schwarz/neutral).
- Bei exakt 0 (weder Kursbewegung noch Positionswert) wird **kein**
  Vorzeichen und **keine** Farbe angezeigt — reiner schwarzer Text
  (`"0,00 €"`, nicht `"+0,00 €"`).
- Zeile 2 steckt in einem `<div style="white-space:nowrap;">…</div>`, damit
  sie bei keiner Tooltip-Breite umbricht.

**Finales Layout (Footer, einzeilig):**

```
Gesamtänderung Portfolio: +492,00 €
```

Nur Beschriftung + farbig eingefärbter Wert in einer Zeile, ohne Rechenweg —
der Footer summiert über mehrere Aktien mit unterschiedlichem
Anteile/Kurswert-Entw., ein einzelner "Anteile × Entw."-Ausdruck wäre hier
irreführend. Wert ist die Summe aller Einzel-Gesamtänderungen des Portfolios
(Summe der bereits pro Aktie gerundeten Werte, nicht: Summe der Rohwerte und
einmal am Ende gerundet, damit die Portfolio-Summe exakt der Summe der
einzelnen Grid-Tooltips entspricht). Da der Wert brokerageunabhängig ist, ist
er für Depotwert- und Marktwert-Footer identisch — nur einmal in
`updatePortfolioFooters()` berechnet, für beide wiederverwendet.

**Drei neue private `MainWindow`-Hilfsmethoden:**

- `formatSignedMoney(value)` — Vorzeichen + `QLocale`-Format; "+" nur bei
  `value > 0.0`, nie bei 0 (negative Werte tragen ihr "-" bereits über
  `QLocale::toString()`).
- `colorizeToolTip(text, color)` — kapselt ein `<span
  style="color:...">`-Tag. `QToolTip` unterstützt einen Rich-Text-Teilsatz
  (Qt erkennt das über `Qt::mightBeRichText()` automatisch an HTML-Tags).
- `formatSignedMoneyMaybeColored(value, color)` — kombiniert beide: bei
  `qFuzzyIsNull(value)` bewusst **reiner Text ohne Farb-Span**, sonst
  `colorizeToolTip(formatSignedMoney(value), color)`. Der reine Text bei 0
  ist kein kosmetisches Detail, sondern ein Bugfix: ein Farb-Span mit
  `palette().color(QPalette::Text)` (der `MainWindow`-Palette, die
  `perfColor()` für den Neutral-Fall liefert) rendert in `QToolTip`
  sichtbar gräulich statt sattem Schwarz, da `QToolTip` intern eine eigene,
  unabhängige Palette (`QPalette::ToolTipText`) verwendet — reiner Text ohne
  Span übernimmt automatisch die korrekte Tooltip-Standardfarbe, identisch
  zum ungefärbten Rest der Zeile (Label, "Stk. ×", "=").

**Farb-Eingaben:** Gesamtergebnis → `perfColor(prevDayTotal)` (nicht
`perfColor(v.prevDayDiff)`) — bei 0 gehaltenen Anteilen ODER unverändertem
Kurs ist `prevDayTotal` 0 und damit neutral, auch wenn der jeweils andere
Faktor ungleich 0 ist. Pro-Stück-Wert → `perfColor(v.prevDayDiff)`, unabhängig
vom Gesamtergebnis. Betrifft ausschließlich die Tooltip-Farben; die
Grid-Zelle "Vortag" selbst (`prevDiffStr`/`prevPctStr`, `makeTwoLine(...)`)
bleibt unverändert nach der reinen Kursbewegung eingefärbt, da sie die
Kursentwicklung an sich zeigt, nicht den Positionswert.

**Gesetzt an folgenden Stellen** (die Vortag- und PrevDayChart-Spalten werden
an mehreren Stellen befüllt):

- `populatePortfolioTables()` — beim initialen Tabellenaufbau, auf
  `prevDayItemF`/`prevChartItemF` (Depotwert) und `prevDayItemM`/
  `prevChartItemM` (Marktwert). Da `v.volume`/`v.prevDayDiff` unabhängig vom
  Brokerage und damit für beide Tabs identisch sind, wird der Tooltip-Text
  nur einmal pro Aktie berechnet und für beide Tabs wiederverwendet.
- `onMarketValuesUpdated()` — beim Einzel-Refresh einer Aktie. `setTwoLine()`
  aktualisiert nur Text-/Farb-Rollen, nicht den Tooltip; dieser wird daher
  zusätzlich per `item->setToolTip()` auf `FC::PrevDay`/`MC::PrevDay` **und**
  `FC::PrevDayChart`/`MC::PrevDayChart` gesetzt — sonst zeigt der Tooltip nach
  einem Refresh weiterhin den alten Wert.
- `updatePortfolioFooters()` — Footer hat keine eigene Vortag-Zelle (Preis +
  Chart-Icon + Vortag sind im Depotwert-Footer per `setSpan()` zu einem
  rechtsbündigen Zeilen-Label verschmolzen, im Marktwert-Footer sogar
  Icon..Vortag als ganzer Zeilen-Label-Span, siehe "Footer-Tabelle
  (Summenzeilen)" oben). Tooltip wird daher auf den jeweiligen Span-Anker
  gesetzt (`FC::Price` bei allen drei Zeilen im Depotwert-Footer, `MC::Icon`
  bei allen drei Zeilen im Marktwert-Footer) — Hovern über eine beliebige
  Stelle des gemergten Labels (inkl. der visuellen Vortag- und
  PrevDayChart-Spalte) zeigt so denselben Tooltip. `refreshPortfolioFooters()`
  (nach jedem Einzel-Refresh aufgerufen, siehe `onRefreshShareFinished()`)
  berechnet die komplette `ShareValues`-Liste neu und ruft
  `updatePortfolioFooters()` — der Footer-Tooltip bleibt dadurch ohne
  weitere Änderung auch nach einem Einzel-Refresh korrekt.

@note **Multiplikationszeichen "×" statt "*":** In einer Zwischen-Vorgabe
wurde ein ASCII-"*" genannt, die App verwendet aber durchgängig "×" (u. a. in
`ShareDetailsForm`s Vortag-Box, dieselbe Formel) — als "×" beibehalten für
Konsistenz mit dem Rest der App.

@note **Iterationshistorie:** Das Feature durchlief mehrere Rückmeldungsrunden
(Rechenzeile ergänzt, dann Layout korrigiert, dann Farblogik zweimal
angepasst — zuerst nur Gesamtergebnis farbig, dann doch wieder beide Werte
unabhängig voneinander farbig, dazu der Grau-statt-Schwarz-Bugfix bei 0). Der
obige Abschnitt beschreibt ausschließlich den finalen, bestätigten Stand
("So lassen wir es", 02.08.2026) — Zwischenstände sind nicht mehr separat
dokumentiert.

### test_onPortfolioRowRightClicked_validGuid_popupCenteredAndNarrowerThanMainWindow — CI-only-Fehlschlag behoben (Bugfix, 02.08.2026)

Reproduzierbar und deterministisch nur im CI-Lauf fehlgeschlagen
(`popupCenterX=425` vs. `mainWindowCenterX=462`, identisch über mehrere
Läufe), in QtCreator lokal immer grün. Ursachenklärung per temporärem
Diagnose-Commit (Geometrie-/Screen-Ausgabe im Test): Der CI-Runner nutzt die
`offscreen`-QPA-Plattform mit einer virtuellen Bildschirmgröße von nur
800×800px. Der Test passt die Fenstergröße zwar bewusst an die verfügbare
Bildschirmgeometrie an (`screenGeom.width() − 100`, hier also 700px), kann
`MainWindow` damit aber nicht unter dessen harte
`setMinimumSize(900, 600)` (siehe `initialize()`) schrumpfen — das Fenster
bleibt bei 900px Breite, obwohl der Bildschirm nur 800px breit ist. Die
Popup-Breite (`window.width() − 50` = 850px, siehe
`onPortfolioRowRightClicked()`) übersteigt dadurch die gesamte verfügbare
Bildschirmbreite — eine exakte Zentrierung ist in diesem Fall mathematisch
unmöglich. `ChartPopup::showAt()`s Bildschirmrand-Klemmung (siehe dort)
verhält sich dabei korrekt und deterministisch: sie resolved auf den linken
Bildschirmrand (`x = avail.left()`) — genau das beobachtete, reproduzierbare
Verhalten. Kein Bug in `ChartPopup::showAt()` oder
`onPortfolioRowRightClicked()`, sondern eine Testannahme
("Fenster/Bildschirm sind immer breit genug für eine unklemmbare
Zentrierung"), die auf jedem realen Desktop (> 950px Breite) zutrifft, aber
nicht auf dem 800px schmalen CI-Runner.

Der Test berechnet jetzt dieselbe `avail`-Geometrie wie
`ChartPopup::showAt()` und unterscheidet explizit zwei Bildschirmgrößen-
Regime: Passt das Popup auf den verfügbaren Bildschirm, bleibt die
ursprüngliche, exakte Zentrierungs-Prüfung unverändert aktiv (deckt jeden
realen Desktop ab). Passt es nicht (Popup breiter als `avail`), wird
stattdessen die dafür einzig korrekte, deterministische Konsequenz geprüft:
Linksklemmung an `avail.left()`. Bewusst **nicht** die komplette
Klemm-Formel aus `showAt()` im Test dupliziert (das würde nur gegen sich
selbst prüfen und Klemm-Logik-Bugs nicht mehr erkennen) — nur der
Fallunterscheidung (`popup->width() <= avail.width()`) bedient sich der
Test, die eigentliche erwartete Position bleibt in beiden Fällen unabhängig
hergeleitet.

### Fenstertitel: Versionsnummer statt redundantem Dateinamen (Bugfix + Feature, 01.08.2026)

Auf Nessies Vorgabe: Der Fenstertitel zeigte bei geöffnetem Portfolio
zusätzlich dessen Dateinamen an — redundant zur bereits vorhandenen
Statusleisten-Anzeige unten rechts (Bugfix, `updateWindowTitle()` entfernt).
Stattdessen zeigt der Titel jetzt die App-Version über
`MainWindow::baseWindowTitle()` / `QCoreApplication::applicationVersion()`
(Feature). Volle Details, betroffene Methoden und Testabdeckung siehe
"MainWindow-Details", Abschnitt "Fenstertitel — Version statt Dateiname",
sowie "Versionierung" oben.

### Grid-Selektionsfarbe (Blau/Gelb) in allen Grids (erledigt, 30.07.2026)

Auf Nessies Vorgabe: In der C#-Referenzanwendung wird die selektierte Zeile
in allen Grids mit blauem Hintergrund und gelber Schrift dargestellt (siehe
Screenshot der C#-Anwendung) — bislang nutzten alle Qt-Tabellen stattdessen
die Standard-Highlight-Farbe der Palette/des Systemthemes, und zwar
uneinheitlich je nach Theme/Betriebssystem.

Umsetzung als zentraler, wiederverwendbarer Helper statt Duplikation an
jeder Tabellen-Erzeugungsstelle: neuer Header-only-Helper `GridStyle`
(`widgets/GridStyle.h`, siehe "GridStyle" unter "Darstellung (Farben, Icons,
Zeilen)" oben) mit den theme-neutralen Konstanten
`kSelectionBackground = #1c3f8f` / `kSelectionForeground = #ffd400`, analog
zu `CenterIconDelegate`/`TwoLineDelegate` (kein `Q_OBJECT`, keine eigene
`.cpp`). Angewandt auf:

- Beide MainWindow-Haupttabellen (Depotwert `m_finalValueTable`, Marktwert
  `m_marketValueTable`) in `setupCentralWidget()`.
- `OverviewTabWidget::buildFrozenTable()` — deckt dadurch automatisch alle
  fünf Edit-Dialoge (`ViewBuyEdit`, `ViewSaleEdit`, `ViewDividendEdit`,
  `ViewBrokerageEdit`, `ViewShareAdd`) sowie die drei Tabs in
  `ViewShareDetails` ab.

Bewusst NICHT angewandt auf Footer-Tabellen (Gesamt-Zeile in
`OverviewTabWidget` sowie `m_finalValueFooter`/`m_marketValueFooter`) — diese
haben durchgängig `QAbstractItemView::NoSelection`.

**Nachgezogener Bugfix (siehe "TwoLineDelegate" oben für die volle
Analyse):** Die sieben von `TwoLineDelegate` gerenderten Spalten (Kosten /
Dividenden, Preis, Vortag, Aktuelle Entwicklung, Einzahlung / Marktwert,
Komplette Entwicklung, Kpl. Einzahlung / Kpl. Marktwert) blieben zunächst bei
Selektion uneingefärbt, da Qt eine per Stylesheet gesetzte
`item:selected`-Regel nicht in eine über `QPalette` abfragbare Farbe
zurückspiegelt. Behoben, indem `TwoLineDelegate::paint()` bei Selektion
direkt dieselben `GridStyle`-Konstanten referenziert statt sie indirekt über
Style/Palette zu ermitteln. Von Nessie visuell bestätigt (30.07.2026): alle
Grids inkl. der zuvor betroffenen Spalten färben sich jetzt korrekt ein.

Testabdeckung: `tst_overviewtabwidget.cpp` prüft für Übersicht- und
Jahres-Tabs, dass `dataTable->styleSheet()` die `GridStyle`-Konstanten
enthält und `footerTable` sie bewusst nicht enthält (siehe TESTING.md).
`tst_mainwindow.cpp` prüft analog beide Haupttabellen. `TwoLineDelegate`
selbst bleibt wie zuvor ohne dedizierten Test (reine `QPainter`-Zeichenlogik
ohne Zustands-API) — Verifikation visuell durch Nessie.

### settings.ini nicht persistent im AppImage — Bugfix (29.07.2026)

Gemeldet von Nessie: Im Linux-AppImage muss nach jedem Neustart erneut das
Dokumente-Root-Verzeichnis ausgewählt werden — `settings.ini` scheint nie
gespeichert zu werden, obwohl das Log jedes Mal
"No settings.ini found — created one with defaults" meldet.

Root Cause: `AppStartup::settingsPath()` lieferte bislang
`QCoreApplication::applicationDirPath() + "/settings.ini"`. Unter einem
AppImage ist `applicationDirPath()` aber kein stabiler Ort, sondern der
FUSE-Mountpunkt, unter dem das AppImage für die Dauer des Prozesses
bereitgestellt wird (z. B. `/tmp/.mount_Share_jAlPnD/usr/bin`) — bei jedem
Start ein neues, zufälliges Verzeichnis, das beim Beenden wieder
verschwindet. `settings.ini` wurde also bei jedem Start korrekt geschrieben,
aber unter einem Pfad, den der *nächste* Start gar nicht mehr kennt — daher
der Eindruck, es würde nie gespeichert.

Das war bereits im Bugfix vom 24.07.2026 ("Erstlauf ohne settings.ini", siehe
oben) als offenes Risiko benannt, dort aber bewusst zurückgestellt, weil der
damalige akute Fall (App durch `FatalError` komplett blockiert) auch ohne
diese Änderung gelöst war und sich das AppImage-Mount-Szenario noch nicht
bestätigt hatte. Mit Nessies Meldung ist es jetzt reproduziert bestätigt.

Fix: `AppStartup::settingsPath()` verwendet jetzt
`QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)`
(inkl. `QDir().mkpath(...)`, falls das Verzeichnis noch nicht existiert)
statt `applicationDirPath()`. Das liefert unter Linux z. B.
`~/.config/<OrganizationName>/SharePortfolioManager/settings.ini`,
unabhängig vom AppImage-Mount, und bleibt über alle Paketierungsformen
(AppImage, Windows-Installer, portabler Build) hinweg stabil.
`AppSettings::load()`s eigener Default-Pfad (nur relevant, wenn `load()`
direkt ohne Pfad aufgerufen wird — der Produktivpfad über `main()` →
`AppStartup::loadSettings()` übergibt immer schon einen konkreten Pfad)
wurde aus Konsistenzgründen auf denselben Mechanismus umgestellt.

Bewusst NICHT umgesetzt: eine Migration bereits existierender
`settings.ini`-Dateien vom alten Pfad (neben der Executable) zum neuen
Config-Verzeichnis. Auf Nessies Wunsch entfällt das, da die Anwendung noch
nicht produktiv im Einsatz ist — es gibt keine schützenswerten Bestandsdaten.

`WebSites.xml`/`Documents.xml` bleiben bewusst neben der Executable/im
AppImage, da sie reine, vom User nicht editierbare Konfigurationsvorlagen
sind und von diesem Problem nicht betroffen sind (siehe Bugfix vom
24.07.2026 weiter unten, Abschnitt "Bewusst NICHT als Lösung gewählt").

@note `AppStartup::settingsPath()` erzeugt das Zielverzeichnis jetzt aktiv
per `QDir().mkpath(...)`, bevor der Pfad zurückgegeben wird — bei einem
brandneuen Config-Verzeichnis (erster Start auf einem System überhaupt)
existiert es sonst noch nicht, und `QSettings` legt zwar die Datei an, aber
nur, wenn das übergeordnete Verzeichnis bereits vorhanden ist.

@note **OrganizationName "BT" statt "nessie1980" (29.07.2026):** Der
Config-Pfad unter Linux setzt sich über `QStandardPaths::AppConfigLocation`
aus `~/.config/<OrganizationName>/<ApplicationName>/` zusammen —
`OrganizationName` wird in `main()` per `app.setOrganizationName(...)`
gesetzt und stand zuvor auf Nessies GitHub-Handle `"nessie1980"`. Auf
Nessies Wunsch durch den neutralen, nicht-personenbezogenen Bezeichner
`"BT"` ersetzt, da der Pfad-Bestandteil keinen Mehrwert aus einem
persönlichen Handle zieht. Rein kosmetisch, betrifft nur den Dateisystempfad
der `settings.ini`/zukünftiger Konfigurationsdaten — keine Auswirkung auf
Verhalten, Datenbankschema oder gespeicherte Werte selbst. Konsequenz: eine
bereits unter `~/.config/nessie1980/SharePortfolioManager/settings.ini`
existierende Datei (z. B. aus Nessies lokalem Test des vorherigen Fixes)
wird beim nächsten Start nicht mehr gefunden — es wird, wie bei jeder
fehlenden `settings.ini`, einfach eine neue mit Defaults unter dem neuen
Pfad angelegt (siehe Bugfix "Erstlauf ohne settings.ini", 24.07.2026). Keine
Migration, aus denselben Gründen wie beim AppImage-Pfadwechsel oben.

### Direkte Dokumentenerfassung per Drag+Drop (erledigt, 27.07.2026)

Neues Feature, analog zur bereits in der C#-Referenzanwendung vorhandenen
Logik: PDF-Dokumente werden per Drag+Drop auf die (bislang leere) Box
"Direkte Dokumentenerfassung" im `MainWindow` abgelegt, automatisch als
Kauf-/Verkaufs-/Dividenden-Dokument erkannt, und das passende
Editier-Formular (`ViewShareAdd`/`ViewBuyEdit`/`ViewSaleEdit`/
`ViewDividendEdit`) öffnet sich direkt mit vorbelegtem Dokumentpfad.

Mit Nessie abgestimmtes Verhalten (27.07.2026):
- **Einzeldatei-Drop only.** Bei Mehrfachauswahl im Drop-Event: Ablehnung
  mit Statusmeldung, kein Verarbeitungsschritt.
- **Kauf-Dokument, WKN/ISIN unbekannt** (keine passende Aktie im Portfolio)
  → `ViewShareAdd` öffnen (legt Aktie + Kauf gemeinsam an), Dokumentpfad
  vorbelegt.
- **Kauf-Dokument, WKN/ISIN bekannt** → `ViewBuyEdit(shareGuid, ...)`
  öffnen, Dokumentpfad vorbelegt.
- **Verkauf/Dividende, WKN/ISIN unbekannt** → Fehlermeldung im
  Status-Log, kein Dialog (ein Verkauf/eine Dividende ohne zugehörige,
  bereits vorhandene Aktie ist fachlich nicht möglich).
- **Kein Bank-/Typ-Match** → Statusmeldung "nicht zugeordnet", kein Dialog.
- **Brokerage vorerst außen vor** — auch bei erkanntem
  `DocumentType::Brokerage` kein Auto-Öffnen von `ViewBrokerageEdit` (auf
  Nessies Vorgabe bewusst abgegrenzt, s.u. "Erledigt/Archiv" sobald
  umgesetzt).

**Schritt 1 (umgesetzt, 27.07.2026): Grundlage — DocumentClassifier /
PdfTextExtractor**

Die eigentliche Bank-/Dokumenttyp-Erkennung existierte bereits — nur
vierfach dupliziert in `PresenterBuyEdit::startParserForText()`,
`PresenterSaleEdit::startParserForText()`,
`PresenterDividendEdit::startParserForText()` und
`PresenterShareAdd::startParserForText()` (BankIdentifier-Regex →
Buy-/Sale-/Dividend-/BrokerageIdentifier-Regex → passender `DocumentEntry`).
Für die neue Direkterfassung wird genau diese Erkennung gebraucht, aber
*bevor* überhaupt feststeht, welches Formular geöffnet werden soll — die
Logik musste also so oder so aus den Presentern herausgelöst werden.

Neue Klasse `app/utils/DocumentClassifier.h/.cpp` (statisch, kein
QObject, keine GUI-Abhängigkeit):
- `DocumentClassifier::classify(pdfText, config)` → `Result { matched,
  depot, docEntry, type }`. Anders als die vier Presenter (die beim
  Ausbleiben eines Identifier-Treffers auf ihren eigenen Dialogtyp
  zurückfallen, weil der Benutzer den Dialog ja bereits bewusst gewählt
  hat) liefert `classify()` bei fehlendem Bank- **oder** Typ-Treffer
  `matched = false` zurück — ohne Vorwissen darf hier nicht geraten
  werden.
- `Result` speichert `DepotEntry`/`DocumentEntry` **als Kopie**, nicht als
  Zeiger: `DocumentsConfig::entries()` liefert `QList<DepotEntry>` *by
  value* zurück; ein `const DepotEntry*` in den (bisherigen) Presentern
  wird nur innerhalb derselben Funktion verwendet und übersteht das nie.
  Für `DocumentClassifier` muss das Ergebnis aber auch nach Rückkehr aus
  `classify()` noch gültig sein (der Aufrufer in `MainWindow` prüft erst
  Schritt für Schritt WKN/ISIN, Aktien-Lookup, dann erst welches Formular
  zu öffnen ist) — Kopie statt Zeiger vermeidet ein Dangling-Pointer-Bug,
  der beim naiven Kopieren der Presenter-Logik sonst direkt entstanden
  wäre.
- `DocumentClassifier::extractFieldValue(pdfText, regexList, fieldName)`
  + Convenience-Wrapper `extractWkn()`/`extractIsin()`: wendet eine
  einzelne benannte Regel aus einer `RegExList` an (erste Capture-Gruppe,
  sonst gesamter Treffer), unabhängig vom vollen `ParserLib::Parser`-Ablauf
  — wird für den WKN-/ISIN-Abgleich mit `ShareRepository::findByWkn()`/
  `findByIsin()` in Schritt 3 benötigt.
- Die vier bestehenden Presenter wurden **noch nicht** umgestellt (folgt
  in Schritt 2) — sie laufen unverändert weiter, ihre Bestandstests bleiben
  unberührt.

Neue Klasse `app/utils/PdfTextExtractor.h/.cpp` (QObject, asynchron):
kapselt den `pdftotext -enc UTF-8 -layout <pfad> -`-Aufruf byte-für-byte
identisch zum bisherigen, vierfach duplizierten `QProcess`-Code in den
vier `onDocumentSelected()`-Implementierungen. Emittiert
`finished(bool success, QString text)`. Bewusst **kein** automatisierter
Test dafür (siehe TESTING.md) — konsistent mit der bestehenden Konvention
im Projekt, `QProcess`-getriebene `pdftotext`-Codepfade nicht direkt zu
testen (s. `onBrowseDocument()`-Methoden).

@note Nachtrag 27.08.2026: der Prozesslebenszyklus dieser Klasse war an
drei Stellen unvollständig — kein eigener Destruktor, ein zweiter
`extract()`-Aufruf überschrieb den laufenden Prozess, und ein gar nicht
startbares `pdftotext` meldete sich nie zurück. Siehe "Offene Punkte",
"Zurückbleibender pdftotext-Prozess". Die Klasse besitzt ihren Prozess
seitdem vollständig; die hier beschriebene Aufruferpflicht "eine Umwandlung
zur Zeit" gilt nicht mehr.

**Offene Frage aus Schritt 1 — geklärt in Schritt 3 (siehe dort):** Ob die
`Sale`- und `Dividend`-`Document`-Einträge in `Documents.xml` `Wkn`/`Isin`-
Regeln enthalten, war zunächst unklar, da bislang niemand sie gebraucht
hatte (`ViewSaleEdit`/`ViewDividendEdit` werden immer für eine bereits
ausgewählte Aktie geöffnet, der Aktienbezug kommt über `shareGuid`, nicht
aus dem Dokument). Nessies Praxistest bestätigte: die Regeln sind
vorhanden, die Direkterfassung findet die passende Aktie auch für diese
beiden Typen zuverlässig.

**Schritt 2 (umgesetzt, 27.07.2026): Refactoring der vier Presenter**

`PresenterBuyEdit`, `PresenterSaleEdit`, `PresenterDividendEdit` und
`PresenterShareAdd` nutzen jetzt `PdfTextExtractor` + `DocumentClassifier`
statt der eigenen, vierfach duplizierten `QProcess`-/Regex-Erkennungslogik.
Reines Refactoring, bewusst ohne Verhaltensänderung:

- `onDocumentSelected()` ruft jetzt `m_pdfExtractor.extract(path)` statt
  selbst einen `QProcess` aufzusetzen.
- Der bisherige private Slot `onPdfConversionFinished(int exitCode, int
  exitStatus)` (an `QProcess::finished` gebunden) entfällt; neuer privater
  Slot `onPdfTextExtracted(bool success, const QString& text)`, verbunden
  mit `PdfTextExtractor::finished()`. Gleiche Fehlermeldung bei
  `!success` ("PDF-Konvertierung fehlgeschlagen oder kein Text
  extrahierbar."), gleiches Verhalten bei Erfolg
  (`m_pdfText = text; startParserForText(m_pdfText);`).
- `startParserForText()` bleibt als private Methode je Presenter bestehen
  (unterschiedliche Required-Felder-Listen bei Bank-Fehltreffer,
  unterschiedlicher `ParsingValues`-Aufbau), aber die Bank-/Typ-Erkennung
  selbst ist durch zwei Aufrufe ersetzt:
  `DocumentClassifier::matchDepotIndex(pdfText, *m_config, depotIndex)` und
  `DocumentClassifier::detectDocumentType(pdfText, matchedDepot,
  fallbackType)`. Der jeweilige `fallbackType` entspricht exakt der
  bisherigen lokalen Default-Initialisierung (`PresenterBuyEdit`/
  `PresenterShareAdd` → `DocumentType::Buy`, `PresenterSaleEdit` →
  `DocumentType::Sale`, `PresenterDividendEdit` → `DocumentType::Dividend`)
  — Verhalten bei "Depot erkannt, aber kein Dokumenttyp-Identifier trifft"
  bleibt damit identisch.
- `DocumentClassifier` wurde dafür um zwei neue Bausteine ergänzt:
  `matchDepotIndex()` (liefert nur den Index statt eines potenziell
  wackligen Zeigers) und `detectDocumentType()` (mit Fallback-Parameter,
  im Unterschied zu `classify()`, das bewusst nie rät). `classify()` selbst
  wurde intern auf dieselben beiden Bausteine umgestellt, um Code-Doppelung
  innerhalb von `DocumentClassifier` zu vermeiden.
- `#include <QProcess>`/`#include <QRegularExpression>` sind aus allen vier
  `.cpp`-Dateien entfallen — beides steckt jetzt ausschließlich in
  `PdfTextExtractor`/`DocumentClassifier`.
- Alles andere (WKN/ISIN-Gegenprüfung in `populateFromResult()`,
  `xmlNameToViewField()`, Validierung, Speichern) ist unverändert
  übernommen.

@note Die Bezeichner in diesem Abschnitt sind auf den Stand vom 25.08.2026
gebracht: `matchBankIndex()` hiess damals noch so und heisst seither
`matchDepotIndex()`, `BankEntry` heisst `DepotEntry`. Die Beschreibung des
Umbaus selbst ist unveraendert — siehe "Bankerkennung: Mehrdeutigkeit ueber
die Depotnummer".

@note **Noch nicht automatisiert nachgetestet:** Die bestehenden
Presenter-Tests (`tst_buysform`, `tst_mainwindow` u. a.) wurden nicht
angefasst, da `startParserForText()` weiterhin `private` ist und die
Tests wie bisher nur über die öffentlichen Slots (`onDocumentSelected()`
etc.) erreichbar sind — die Umbenennung von `onPdfConversionFinished`
zu `onPdfTextExtracted` betrifft nur privates Slot-Wiring, keine
öffentliche Schnittstelle. Nessie sollte nach dem Einspielen dennoch die
volle Testsuite lokal laufen lassen, bevor Schritt 3 aufsetzt — falls
irgendwo (z. B. in `tst_mainwindow.cpp`) doch direkt auf den alten
Slotnamen oder die alte `QProcess`-Signatur Bezug genommen wird, muss das
dort nachgezogen werden.

**Schritt 3 (umgesetzt, 27.07.2026): MainWindow-Integration**

`MainWindow` reagiert jetzt auf einen einzelnen per Drag+Drop abgelegten
PDF-Anhang auf `m_documentCaptureGroup`:

- **Event-Scoping statt globalem Drag-Handling:** Statt
  `dragEnterEvent()`/`dropEvent()` auf dem gesamten `MainWindow` zu
  überschreiben (was bei jedem PDF-Drop irgendwo im Fenster ausgelöst
  hätte, z. B. versehentlich über der Portfolio-Tabelle), akzeptiert nur
  `m_documentCaptureGroup` selbst Drops (`setAcceptDrops(true)`) und
  `MainWindow` installiert sich per `installEventFilter(this)` als Filter
  dafür — reagiert also ausschließlich auf `QEvent::DragEnter`/
  `QEvent::Drop`, deren `watched`-Objekt `m_documentCaptureGroup` ist.
  `m_documentCaptureEdit` (das `QLineEdit` in der Box) bekommt explizit
  `setAcceptDrops(false)`, damit ein Drop nicht dort hängen bleibt,
  sondern per Qt-Standardverhalten zum nächsten Vorfahren mit
  `acceptDrops == true` durchgereicht wird.
- **Einzeldatei-Drop only:** Mehr als eine Datei im Drop → Statusmeldung
  "Bitte nur ein Dokument gleichzeitig ablegen." (Warning), keine
  Verarbeitung. Nicht-PDF oder Nicht-lokale-Datei → stiller `ignore()`.
- **`handleDroppedDocument(path)`:** neue private Methode (kein Slot —
  nimmt nur einen `QString`, daher ohne `QMetaObject::invokeMethod`/
  `Q_ARG` direkt aus Tests aufrufbar, analog zur Begründung bei
  `selectShareRow()`). Setzt Statustext, startet
  `m_documentCaptureExtractor.extract(path)`.
- **`onDocumentCaptureTextExtracted(bool, QString)`:** neuer privater
  Slot, verbunden mit `PdfTextExtractor::finished()`. Bei Fehlschlag:
  Statusmeldung (Error), Abbruch. Bei Erfolg: `DocumentClassifier::
  classify()` — bei `!matched`: Statusmeldung (Error, auf Nessies Vorgabe
  vom 27.07.2026 — ursprünglich fälschlich Warning), Abbruch. Bei
  Erfolg: `openCaptureDialog()`.
- **`resolveShareGuidForDocument()`:** WKN zuerst, dann ISIN, via
  `DocumentClassifier::extractWkn()`/`extractIsin()` +
  `ShareRepository::findByWkn()`/`findByIsin()`. Leerer String (kein
  Fehler), wenn der `DocumentEntry` gar keine Wkn-/Isin-Regel enthält.
- **`openCaptureDialog()`:** öffnet je nach `DocumentType` und WKN/ISIN-
  Treffer `ViewShareAdd` (Buy, unbekannte Aktie), `ViewBuyEdit` (Buy,
  bekannte Aktie), `ViewSaleEdit`/`ViewDividendEdit` (Sale/Dividend,
  bekannte Aktie — bei unbekannter Aktie nur Fehlermeldung, kein Dialog,
  da fachlich nicht möglich) oder zeigt bei `Brokerage` nur eine
  Info-Meldung (bewusst nicht unterstützt, siehe oben). Jeder geöffnete
  Dialog bekommt das Dokument über `dlg.presenter()->onDocumentSelected
  (pdfPath)` vorbelegt — exakt derselbe Aufruf, den auch der manuelle
  "…"-Browse-Klick auslöst. Der Dialog parst das Dokument dadurch ein
  zweites Mal über seine eigene, unveränderte Pipeline (zweiter
  `pdftotext`-Aufruf) — eine bewusst in Kauf genommene kleine Redundanz,
  um die vier Presenter nicht zusätzlich um eine "Text bereits vorhanden"-
  Variante erweitern zu müssen.

  @note **Bugfix (21.08.2026, Nessies Bugreport):** "exakt derselbe Aufruf,
  den auch der manuelle '…'-Browse-Klick auslöst" stimmte nur für den
  `onDocumentSelected(pdfPath)`-Aufruf selbst — nicht für sein Ergebnis.
  `onBrowseDocument()` schrieb den gewählten Pfad zusätzlich direkt per
  `m_documentPath->setText(path)` in die View, *bevor* es den Presenter
  rief; `dlg.presenter()->onDocumentSelected(pdfPath)` von hier aus tat das
  nicht. Ein per Drag+Drop erfasstes Dokument wurde dadurch zwar korrekt
  geparst (alle Formularfelder befüllt), das Feld "Dokument:" selbst blieb
  aber auf "Kein Dokument ausgewählt …" stehen — in allen vier Dialogen
  gleichermaßen (`ViewShareAdd`, `ViewBuyEdit`, `ViewSaleEdit`,
  `ViewDividendEdit`). `IViewBuyEdit`/`IViewSaleEdit`/`IViewDividendEdit`/
  `IViewShareAdd` bekamen deshalb eine neue `setDocumentPath(path)`-Methode
  (analog zu `IViewShareSplitEdit`, das den Pfad schon immer korrekt über
  den Presenter setzte); die vier `onDocumentSelected()`-Implementierungen
  rufen sie jetzt selbst auf, `onBrowseDocument()` verlässt sich seinerseits
  nur noch auf `onDocumentSelected()` statt den Pfad doppelt zu setzen — ein
  einziger Codepfad für Browse-Klick und Drag&Drop. Siehe CHANGELOG.md
  [1.14.8].
- **`ViewShareAdd::presenter()` ergänzt:** war der einzige der vier
  Editier-Dialoge ohne den sonst überall vorhandenen `presenter()`-
  Accessor (`ViewBuyEdit`/`ViewSaleEdit`/`ViewDividendEdit` hatten ihn
  bereits) — rein additiv in `ViewShareAdd.h`, keine `.cpp`-Änderung
  nötig (inline definiert, wie bei den drei Geschwistern).

@note **Offene Frage aus der Entwicklungsphase — geklärt (27.07.2026):**
Ob die `Sale`-/`Dividend`-`Document`-Einträge in der echten `Documents.xml`
`Wkn`/`Isin`-Regeln enthalten, war zunächst unklar. Nessies Praxistest
(alle vier Dokumenttypen per Drag+Drop, jeweils korrekt erkannt und der
richtige Dialog geöffnet und befüllt) bestätigt: die Regeln sind vorhanden,
`resolveShareGuidForDocument()` findet die passende Aktie auch für
Verkaufs- und Dividenden-Dokumente zuverlässig.

@note **Testbarkeit korrigiert (27.07.2026):** `resolveShareGuidForDocument()`
war ursprünglich eine private, nicht-statische Methode mit dem (falschen)
Kommentar, sie sei "direkt aus Tests aufrufbar" — eine private Methode ist
von außen aber schlicht nicht erreichbar, weder direkt noch per
`QMetaObject::invokeMethod` (das funktioniert nur bei Slots/
`Q_INVOKABLE`). Behoben:
- `resolveShareGuidForDocument()` ist jetzt `public static` (touched keine
  Instanzdaten, nur `DocumentClassifier` + eine lokal konstruierte
  `ShareRepository`) — analog zu `buildDailyValuesUrl()`. Direkt testbar
  als `MainWindow::resolveShareGuidForDocument(...)`, siehe TESTING.md.
- `handleDroppedDocument()` ist jetzt `private slot` (statt einer einfachen
  privaten Methode) — analog `selectShareRow()`/`selectFirstShareRow()`,
  testbar per `QMetaObject::invokeMethod`, auch wenn ein tatsächlicher
  Test weiterhin einen echten `pdftotext`-Aufruf bräuchte (siehe unten).
- `openCaptureDialog()` bleibt eine einfache private Methode — sie öffnet
  echte, modale Dialoge und wird (wie der Rest der Codebase) nicht direkt
  unit-getestet.

@note **Testabdeckung:** `DocumentClassifier` vollständig in
`tst_documentclassifier` abgedeckt. `resolveShareGuidForDocument()` neu in
`tst_mainwindow` abgedeckt (5 Testfälle, siehe TESTING.md) — braucht nur
eine echte Test-DB, kein `pdftotext`. Bewusst weiterhin ungetestet:
`handleDroppedDocument()` (echter `pdftotext`-Aufruf nötig, konsistent mit
der bestehenden Projektkonvention für `pdftotext`-`QProcess`-Codepfade),
`eventFilter()` (echter Qt-Drag&Drop-Vorgang, kein einfaches `QTest`-Mittel
dafür) und `openCaptureDialog()` (echte modale `QDialog::exec()`-Abläufe).

**Feature-Status: Fertig.** Alle drei Umsetzungsschritte sind implementiert,
bauen und linken sauber (inkl. der drei betroffenen CMake-Targets
`SharePortfolioManager`, `tst_mainwindow`, `tst_buysform`,
`tst_shareeditform` und des neuen `tst_documentclassifier`), die volle
Testsuite läuft grün, und Nessie hat das Feature manuell mit echten
Kauf-/Verkaufs-/Dividenden-PDFs verifiziert (27.07.2026): alle Dokumenttypen
werden korrekt erkannt, der passende Dialog öffnet sich und wird befüllt.

### Log-Meldungsfarben theme-neutral — Bugfix (24.07.2026)

Gemeldet von Nessie (Screenshot): nach dem vorherigen Fix ("Erstlauf ohne
settings.ini") ließ sich auf Linux zwar ein Portfolio anlegen, aber die
Status-Meldungen im Hauptfenster waren auf hellem Theme kaum lesbar — vor
allem "Start"/"Info" (fast unsichtbar, blasses Grau auf weißem Hintergrund).

Root Cause: `AppSettings::m_logColors` (Default-Werte in `AppSettings.h`)
waren laut Code-Kommentar explizit "optimiert für Dark Theme"
(`#e0e0e0` — praktisch weiß — für Start/Info, dazu helle Varianten für
Warning/Error/Success). Die App selbst setzt an keiner Stelle aktiv ein
Theme oder eine Palette (geprüft — kein `QApplication::setStyle()`, keine
`QPalette`-Umstellung); sie übernimmt komplett, was die jeweilige
Laufzeitumgebung an Qt-Theme liefert.

Auf Nessies Windows-Entwicklungsrechner (dunkles System-/Qt-Theme) fiel das
nie auf. Auf Linux ist das Verhalten aber nicht mal vom tatsächlichen
Desktop-Theme abhängig, sondern vom **Packaging**: Die Linux-AppImage-
Pipeline (`.github/workflows/package.yml`) verwendet die offizielle,
vorkompilierte Qt-Distribution (`jurplel/install-qt-action`,
`arch: linux_gcc_64`, via aqtinstall) — diese ist nicht gegen GTK3 gelinkt
und bringt daher kein funktionierendes Platform-Theme-Plugin
(`platformthemes/libqgtk3.so` o. ä.) mit. `linuxdeploy-plugin-qt` bündelt
zwar korrekt alles, was in der Qt-Installation *vorhanden* ist — ist aber
selbst nichts vorhanden, gibt es nichts zu bündeln. Die im AppImage
laufende Qt-Instanz hat dadurch grundsätzlich keine Möglichkeit, das
System-Theme abzufragen, und fällt auf Qts helle Standardpalette zurück —
unabhängig vom tatsächlichen Desktop-Theme des Nutzers. Aus Qt Creator
gestartet läuft die App dagegen mit der (distro-eigenen, meist
theme-fähigen) System-Qt-Installation, daher dort korrekt dunkel.

Bewusst NICHT als Lösung gewählt: die App selbst auf ein festes Dark Theme
zwingen (z. B. `QApplication::setStyle("Fusion")` + dunkle `QPalette` in
`main()`). Das hätte zwar zu den bisherigen Farben gepasst, wäre aber ein
großer, ungewollter optischer Eingriff (komplette App inkl. aller Dialoge
wird immer dunkel dargestellt, unabhängig vom System) und hätte das
eigentliche Problem nur kaschiert — ein selbst gegen GTK3 gebautes Qt im CI
wäre der einzige Weg, das AppImage zuverlässig ans System-Theme
heranzuführen, und selbst dann bliebe es abhängig vom jeweiligen
Ziel-Desktop des Nutzers (GNOME/GTK vs. KDE/Plasma vs. andere).

Fix: `AppSettings::m_logColors`-Defaults durch theme-neutrale Farben
ersetzt, die auf hellem UND dunklem Hintergrund mit ausreichendem Kontrast
lesbar sind (grobe Prüfung nach WCAG-Relativluminanz-Formel, jeweils
Kontrastverhältnis ca. 4:1 sowohl zu Schwarz als auch zu Weiß, statt nahe
1:1 auf einer Seite wie zuvor bei `#e0e0e0` auf weißem Hintergrund):

| Index | Zustand    | Alt (Dark-Theme-optimiert) | Neu (theme-neutral) |
|-------|------------|----------------------------|----------------------|
| 0     | Start      | `#e0e0e0`                  | `#808080`            |
| 1     | Info       | `#e0e0e0`                  | `#808080`            |
| 2     | Warning    | `#ffa500`                  | `#b36b00`             |
| 3     | Error      | `#ff4444`                  | `#d32f2f`             |
| 4     | FatalError | `#ff0000`                  | `#b71c1c`             |
| 5     | Success    | `#44ff44`                  | `#388e3c`             |

`LoggerSettingsForm::k_colorNames` (feste Dropdown-Liste im
Logger-Einstellungsdialog) wurde um die fünf neuen Hex-Werte ergänzt. Die
alten fünf Hex-Werte bleiben bewusst in der Liste erhalten — sonst würde
der Dialog bei bereits vorhandenen `settings.ini`-Dateien mit den alten
Farben fälschlich "Black" als Auswahl anzeigen (die tatsächlich aktive
Farbe wäre davon unabhängig weiterhin korrekt, nur die Dropdown-Anzeige
wäre irreführend).

@note Farben bleiben über `Einstellungen → Logger...` weiterhin frei
änderbar — dieser Fix ändert nur die *Defaults* für neue bzw. noch nicht
konfigurierte Installationen. Bereits vorhandene `settings.ini`-Dateien
(inkl. Nessies eigener) behalten ihre bisher gespeicherten Farbwerte; ein
Umstieg auf die neuen Defaults erfordert dort ein manuelles Zurücksetzen
über den Dialog oder das Löschen der `settings.ini`.

@note Kein automatisierter Test für die konkreten Default-Hex-Werte ergänzt
— Farben sind bewusst frei konfigurierbar, ein hartes `QCOMPARE` auf exakte
Hex-Strings wäre bei der nächsten Farbanpassung nur Reibung ohne echten
Regressionsschutz. Verifikation erfolgte visuell durch Nessie (Screenshot
vor/nach dem Fix).

### Erstlauf ohne settings.ini — Bugfix (24.07.2026)

Gemeldet von Nessie: Nach Installation über den Linux-AppImage-Build aus
`.github/workflows/package.yml` war die App komplett unbedienbar — nur
"Beenden" verfügbar.

Root Cause: `MainWindow::checkAndLoadConfigurations()` wertete eine fehlende
`settings.ini` als `FatalError`, was über `allOk = false` `disableAllControls()`
auslöste. `settings.ini` entsteht aber ausschließlich durch einen tatsächlichen
`AppSettings::save()`-Aufruf — bei einer frischen Installation (egal ob
Windows-Installer oder AppImage) existiert sie naturgemäß noch nicht, und im
bisherigen Ablauf lief `MainWindow::checkAndLoadConfigurations()` beim Start
schon vor jedem ersten Setter-Aufruf. Jede Neuinstallation traf also
zwangsläufig diesen `FatalError` — unabhängig vom gewählten Installer/Paket
und unabhängig von Dateisystem-Rechten. `AppSettings::load()` selbst kommt mit
einer fehlenden Datei dagegen längst klar (verwendet dann einfach die in
`AppSettings.h` einprogrammierten Member-Defaults) — die App wäre mit diesen
Defaults voll funktionsfähig gewesen, nur eben nie bis dahin gekommen.

Bewusst NICHT als Lösung gewählt: `settings.ini` analog zu `WebSites.xml`/
`Documents.xml` einfach als Vorlage mitliefern. Anders als diese beiden reinen
Lese-Ressourcen ist `settings.ini` Laufzeit-Nutzerdaten — jeder
`AppSettings`-Setter persistiert sofort per `save()`. Eine mitgelieferte
Vorlage hätte das eigentliche Problem (Schreibfehlschlag bei nicht
beschreibbarem Installationsverzeichnis, z. B. ein später mal read-only
gemountetes AppImage) nicht gelöst, sondern nur verschleiert: die Datei wäre
zwar initial vorhanden, aber jeder weitere `save()`-Aufruf (Fenstergröße,
Portfolio-Pfad, Dokumente-Root, ...) wäre bei fehlender Schreibberechtigung
weiterhin still fehlgeschlagen, ohne dass der Benutzer das noch bemerkt hätte.

Fix, zweiteilig:

1. **`AppStartup::loadSettings(path)`** (neu, ersetzt den direkten
   `AppSettings::instance().load(...)`-Aufruf in `main()`): lädt die
   Einstellungen wie bisher, persistiert aber sofort die In-Memory-Defaults
   per `AppSettings::save()`, falls die Datei vor dem Laden noch nicht
   existierte. Damit liegt nach dem allerersten Start eine echte
   `settings.ini` vor — vorausgesetzt, das Zielverzeichnis ist beschreibbar.
   Ist es das nicht, schlägt `save()` weiterhin still fehl; das ist kein
   Rückschritt gegenüber vorher, siehe Punkt 2.
2. **`MainWindow::checkAndLoadConfigurations()`**: die Existenzprüfung der
   `settings.ini` löst nur noch eine `Warning`-Statusmeldung aus
   ("Einstellungsdatei nicht gefunden — Standardwerte werden verwendet."),
   setzt `allOk` nicht mehr auf `false` und blockiert die UI damit nicht
   mehr. `WebSites.xml`/`Documents.xml` bleiben unverändert `FatalError` —
   ohne sie ist die App tatsächlich nicht sinnvoll nutzbar (keine
   Kursquellen-/Dokumenttyp-Konfiguration), das ist kein vergleichbarer Fall.

Damit ist eine fehlende `settings.ini` in keinem Fall mehr blockierend — weder
wenn sie erst gar nicht existiert (Erstlauf, jetzt durch Punkt 1 ohnehin meist
vermieden) noch wenn `save()` mangels Schreibrechten dauerhaft fehlschlägt
(Punkt 2 als Netz).

@note Ein AppImage mountet sein Dateisystem grundsätzlich read-only, was auch
`portfolio.db`, Backups und Logs betreffen könnte, falls diese ebenfalls
"neben der Executable" abgelegt werden. Das ist mit diesem Fix noch nicht
untersucht — bewusst zurückgestellt, da beim akuten Fall (frische Installation,
Verzeichnis vermutlich beschreibbar) `settings.ini` allein schon reproduzierbar
zur kompletten Blockade führte. Ein grundsätzlicher Wechsel auf
`QStandardPaths::AppConfigLocation`/`AppDataLocation` für alle
Laufzeit-Nutzerdaten (nicht nur `settings.ini`) wäre der robustere,
aber deutlich größere nächste Schritt, falls sich das read-only-Szenario
tatsächlich bestätigt.

### System-Locale-abhängiges Zahlenformat — Bugfix (23.07.2026)

Beim Einrichten der CI (siehe TESTING.md, GitHub-Actions-Abschnitt) fielen
unter Linux (System-Locale `C`/`en_US`, nicht Deutsch wie auf Nessies
Windows-Entwicklungsrechner) vier Tests fehl: `test_viewBrokerageEdit_
setGesamtGebuehren_updatesField`, `test_viewBrokerageEdit_
setBrokerageReduction_positiveGreen`/`_negativeRed` sowie
`test_viewDividendEdit_clearForm_resetsDerivedFields`.

Root Cause: `formatMoney()` (u. a. in `ViewBrokerageEdit`, `ViewShareEdit`,
`ViewBuyEdit`, `ViewDividendEdit`, `ViewShareAdd`) formatiert über
`QLocale().toString(value, 'f', 2)` — der No-Argument-Konstruktor `QLocale()`
verwendet die **System-Locale des ausführenden Rechners**, nicht fest
Deutsch. Auf einem System mit anderer Standard-Locale erscheint z. B. `12,50`
als `12.50` (Punkt statt Komma) — die betroffenen Tests suchen aber fest nach
deutsch formatierten Strings (`"12,50"` etc.).

@note Das **Einlesen** von Zahlen (`parseDouble()` in allen Views sowie
`PortfolioImporter::toDouble()` im XML-Importer) ist von diesem Bug NICHT
betroffen — dort wird das Komma manuell durch einen Punkt ersetzt und
anschließend `QString::toDouble()` verwendet, welches laut Qt-Dokumentation
IMMER locale-unabhängig (C-Konvention) arbeitet. Betroffen war ausschließlich
die **Anzeige** abgeleiteter/geladener Werte, keine Dateneingabe oder
-interpretation.

Fix: `QLocale::setDefault(QLocale::German)` wird jetzt zentral in `main()`
(vor der `QApplication`-Konstruktion) sowie im gemeinsamen `main()` von
`tst_mainwindow.cpp` gesetzt. Da alle betroffenen `formatMoney()`-Implementie-
rungen den No-Argument-Konstruktor `QLocale()` verwenden, greift dieser eine
zentrale Aufruf für die gesamte Anwendung und alle Formulare, ohne dass jede
View einzeln angepasst werden musste. `tst_buysform` und `tst_shareeditform`
waren von den Testfehlern nicht betroffen (ihre Tests prüfen keine deutsch
formatierten Anzeige-Strings) und wurden daher nicht angefasst — bei Bedarf
kann derselbe eine Zeile später ergänzt werden.

Bewusst nicht umgesetzt (siehe Offene Punkte oben): eine benutzerseitig
einstellbare Locale — das wäre ein eigenständiges Feature, kein Teil dieses
Bugfixes.

### test_deleteShare_actionDeleteEnabledAfterSelection — Timing-Bug behoben (21./22.07.2026)

Der Test nutzte `window.findChildren<QTableWidget*>().first()`, um sich die
Depotwert-Datentabelle zu holen. Je nach Timing konnte `.first()` stattdessen
eine der (noch) leeren Footer-Tabellen treffen, sodass der Test auf
`QSKIP("Table is empty — share not loaded yet")` zurückfiel, statt die Aktie
zuverlässig zu finden.

Erster Fix-Versuch (`findFinalTable(window, 1)` statt `.first()`) deckte einen
tieferliegenden Root Cause auf: Das Testsetup fügte nur eine Aktie per
`ShareRepository::insert()` ein — ohne Buy-Transaktion und ohne
`AppSettings::instance().setPortfolioPath()`. Dadurch erschien die Aktie nicht
zuverlässig mit genau einer Zeile in der Depotwert-Tabelle. Finaler Fix: das
bereits etablierte Helper-Muster `seedDepotwertPortfolio()` verwenden (Buy +
Brokerage + `AppSettings::portfolioPath` gesetzt), das auch
`test_finalValueTable_showsFinalFields()` u.a. zuverlässig nutzen. `QSKIP`
entfällt dadurch komplett.

### Sound bei erfolgreicher Aktualisierung (implementiert 21.07.2026)

Neue Methode `MainWindow::playUpdateFinishedSound()`, aufgerufen aus
`onRefreshShareFinished()` (siehe "Methode onRefreshShareFinished() —
Footer-Aktualisierung" oben). Spielt die in `AppSettings::soundUpdateFile()`
konfigurierte WAV-Datei aus `sounds/` neben der Executable ab, sofern
`AppSettings::soundUpdateEnabled()` true ist und die Datei existiert (die
Infrastruktur dafür — `SoundSettingsForm`, `AppSettings`, Existenzprüfung +
automatisches Deaktivieren beim Start — existierte bereits vorher; es fehlte
lediglich die eigentliche Wiedergabe).

Gilt sowohl für einen einzelnen Refresh als auch für "Alle aktualisieren" —
bei Letzterem aber bewusst nur **einmal am Ende** der Queue, nicht nach
jeder einzelnen Aktie (Nessies ausdrückliche Vorgabe). Der Sound wird nur
bei Erfolg abgespielt: der Aufruf sitzt im `else`-Zweig von
`onRefreshShareFinished()`, der durch den vorangehenden
`if (m_errorOccurred) { …; return; }`-Block nur bei fehlerfreiem Abschluss
erreicht wird.

`playUpdateFinishedSound()` ist `private virtual` deklariert (kein anderer
Zweck als Testbarkeit) — eine Testklasse (`SoundCountingMainWindow` in
tst_mainwindow.cpp) überschreibt sie, um Aufrufzeitpunkt/-anzahl zu prüfen,
ohne von echter `QSoundEffect`-Wiedergabe (benötigt ein Audio-Gerät, das in
CI/Testumgebungen ggf. fehlt) abhängig zu sein.

### ViewBrokerageEdit: Word-/Excel-Unterstützung nicht wieder eingebaut — bewusste Entscheidung (hinfällig, 19.07.2026, entschieden 20.07.2026)

`ViewBrokerageEdit::onBrowseDocument()` erlaubte bislang zusätzlich zu PDF
auch Word- (`.doc`/`.docx`) und Excel-Dateien (sowie "Alle Dateien") — als
einziger der fünf Dokument-Auswahl-Dialoge. Im Zuge der Root-Verzeichnis-
Durchsetzung (siehe "Durchsetzung 'nur Dokumente aus dem Root auswählbar'"
oben) auf Nutzer-Entscheidung hin vorerst auf denselben PDF-only-Filter wie
die anderen vier Dialoge reduziert, um Root-Prüfung und Dateifilter über
alle fünf Dialoge konsistent zu halten.

Nessies Entscheidung (20.07.2026): **nicht wieder einbauen.** Grund: eine
formatierungstreue Vorschau für Word/Excel wäre entweder kostenpflichtig
(Aspose, Spire, Syncfusion), an eine lokale Office-Installation gebunden
(Interop, nur Windows) oder erforderte eine schwergewichtige externe
Abhängigkeit (LibreOffice headless, ~300–600 MB, kein schlanker
Kommandozeilen-Helfer wie `pdftoppm`) — in allen Fällen unverhältnismäßiger
Aufwand gegenüber dem Nutzen. Wer ein Word-Dokument oder Excel-Sheet
hinterlegen möchte, wandelt es vorher eigenständig in ein PDF.

Konsequenz (umgesetzt 20.07.2026): In allen fünf `onBrowseDocument()`-
Methoden (`ViewBuyEdit`, `ViewSaleEdit`, `ViewDividendEdit`,
`ViewBrokerageEdit`, `ViewShareAdd`) wurde der zusätzliche Filter-Eintrag
`;;Alle Dateien (*)` entfernt — vorher hätte man im `QFileDialog` trotz
PDF-only-Vorauswahl auf "Alle Dateien" umschalten und doch eine Nicht-PDF-
Datei auswählen können, was der eigentlichen Entscheidung widersprochen
hätte. Der veraltete TODO-Kommentar (19.07.2026) in
`ViewBrokerageEdit::onBrowseDocument()` wurde entsprechend entfernt.

Die bereits vorhandene, rein defensive Icon-Auswahl-Logik (PDF-/Word-/
Excel-Icon je nach Dateiendung, in `ViewBuyEdit`, `ViewSaleEdit`,
`ViewDividendEdit`, `ViewBrokerageEdit` sowie neu ergänzt in `ViewShareAdd`)
bleibt bewusst erhalten — sie ist kein aktiver Auswahlweg, sondern nur eine
Absicherung für den Fall, dass doch einmal ein Nicht-PDF-Pfad in der DB
landet (Altbestand, manuelle DB-Änderung o. Ä.), und hält die Tür für eine
mögliche spätere Erweiterung offen.

### Dokument-Spalten: Breite auf 36px vereinheitlicht, keine Spaltenüberschrift (erledigt, ursprünglich 16.07.2026, umgesetzt 17.07.2026)

Nach dem Breiten-Fix in `ViewSaleEdit` (siehe "SalesForm auf
OverviewTabWidget/DocumentPreviewPanel umgestellt" oben, `kDocColWidth = 120`)
kam Nessies Feedback: die Dokument-Spalte verbraucht — trotz des Fixes — über
alle betroffenen Formulare hinweg weiterhin zu viel Platz für eine reine
Icon-Spalte. Betroffen waren:

- `ViewBuyEdit` (Kauf-Übersicht, vorher Stretch/`-1`)
- `ViewSaleEdit` (Verkaufs-Übersicht, vorher fix `kDocColWidth = 120`)
- `ViewDividendEdit` (vorher bewusster Zwischenstand auf Stretch/`-1`)
- `ViewBrokerageEdit` (vorher fix `kDocColWidth = 120`)
- `OverviewTabWidget`-Details-Tabs in `ViewShareDetails` (Gewinne/Verluste,
  Dividenden, Kosten; vorher fix `110`px)
- Die "Verwendete Käufe"-Tabelle im SalesForm-Details-Dialog
  (`onShowDetails()`, `kColDoc` dort separat; Breite war bereits `36`px,
  nur der Spaltenkopf-Text "Dok." fehlte noch)

`ViewShareEdit` (Übersichts-/Summenanzeige der Pencil-Button-Dialoge) wurde
gegengecheckt: dort existiert **keine** eigene Dokument-Spalte (nur
schreibgeschützte Summenfelder), kein Änderungsbedarf.

Reihenfolge (Nessies Vorgabe, 16.07.2026): Erst `DividendForm` und
`BrokeragesForm` vollständig auf `OverviewTabWidget`/`DocumentPreviewPanel`
umbauen (seit 16.07.2026 abgeschlossen, siehe Migrationsnotizen oben), dann
in einem eigenen Schritt global vereinheitlichen. Am 17.07.2026 umgesetzt,
für alle sieben Stellen in einem gemeinsamen Commit:

1. Dokument-Spalte überall fest auf `36`px (kein Stretch, keine 110/120px
   mehr) — reine Icon-Spalte ohne Textinhalt.
2. Keine Spaltenüberschrift für die Dokument-Spalte mehr (leerer `QString()`
   statt `tr("Dokument")`/`tr("Dok.")` im jeweiligen
   `jahresHeaders`/`uebersichtHeaders`-Array).

`kColDoc`/`jahresDocColumn` blieb überall unverändert stehen, der
Doppelklick auf die Icon-Spalte löst weiterhin `documentActivated()` aus —
das ist von der Breiten-/Header-Änderung unabhängig. Von Nessie gebaut und
getestet (alle Testfälle bestehen), Layouts der betroffenen Dialoge geprüft
und für gut befunden. Damit ist das Arbeitspaket "Tabs und Grids" vorerst
vollständig abgeschlossen.

### Brokerage-Vorwärts-Link: ModelBuyEdit/ModelBrokerageEdit geprüft und gefixt (erledigt, 15.07.2026, geprüft und gefixt 20.07.2026)

Der am 15.07.2026 in `ModelSaleEdit::addSale()`/`updateSale()` gefundene und
behobene Bug (fehlender Vorwärts-Link `sales.brokerage_guid` beim Anlegen
eines neuen Brokerage-Eintrags) wurde zunächst nur für den Verkaufs-Pfad
untersucht. Nachprüfung am 20.07.2026 ergab: **derselbe Bug steckte auch in
`ModelBuyEdit::updateBuy()`**, im Zweig "kein Brokerage vorhanden — neu
anlegen" — siehe "BuysForm-Details"/`ModelBuyEdit` oben für die volle
Analyse und den Fix (`BuyRepository::updateBrokerageGuid()`).
`ModelBuyEdit::addBuy()` und `ModelBrokerageEdit` waren beide nicht
betroffen. Damit ist dieser Punkt für alle drei genannten Stellen
vollständig abgeschlossen.

### OverviewTabWidget / onMainTabChanged(): Test-Lücken geschlossen (erledigt, 14.07.2026)

`OverviewTabWidget` hat seit 14.07.2026 ein eigenes Test-Target,
`tst_overviewtabwidget` (siehe TESTING.md) — deckt die Zwei-`QTabBar`-
Struktur (`count()`/`widget()`/`tabText()`/`currentIndex()`/
`setCurrentIndex()`), den fixierten Übersicht-Tab und beide Bugfixes
(Klick-Navigation über `tabBarClicked`, dauerhaft fette Spaltenköpfe) ab.
`ViewShareDetails::onMainTabChanged()` (Reset auf Jahresübersicht bei
äußerem Tab-Wechsel, siehe "OverviewTabWidget-Details" oben) ist durch
`test_mainTabChanged_resetsOverviewTabsToUebersicht` in `tst_mainwindow.cpp`
abgedeckt (direkt neben `test_shareDetailsDialog_validShare_
constructsAndShowsCloseButtonText`, siehe TESTING.md). `DocumentPreviewPanel`
und `ViewShareDetails` als Ganzes bleiben weiterhin durch kein eigenes
Test-Target abgesichert (siehe TESTING.md, Abschnitt `tst_sharedetailsform`,
und "DocumentPreviewPanel / ViewShareDetails: Testabdeckung bewusst nicht
erweitert" unten) — eine bereits entschiedene, unveränderte Einschränkung
aus früheren Sessions, keine neue.

### DocumentPreviewPanel / ViewShareDetails: Testabdeckung bewusst nicht erweitert (entschieden, 21.07.2026)

`DocumentPreviewPanel::showDocument()`/`clearDocument()` besitzen kein
öffentliches Zustands-API (kein Getter für den aktuell angezeigten
Dokumentpfad o. ä.). Eine direkte Prüfung "wird das richtige Dokument
angezeigt" ist daher nicht möglich, ohne ein rein testgetriebenes API
(z. B. `currentDocumentPath()`) einzuführen, das keinen Produktionsnutzen
hätte.

**Entscheidung:** Kein eigenes Test-Target für `DocumentPreviewPanel` bzw.
`ViewShareDetails` als Ganzes. Stattdessen wird die umliegende Logik
getestet (Zeilenauswahl, Signal-Payload `rowActivatedWithDocument()`,
Reset-Verhalten bei Tab-Wechsel — siehe `tst_overviewtabwidget` und
`tst_mainwindow.cpp`). Die tatsächliche Panel-Anzeige bleibt ungetestet.
Dieser Punkt gilt damit als abgeschlossen, nicht als offene Aufgabe.

### ShareDetailsForm: Gewinne/Dividenden/Kosten (erledigt, ursprünglich 12.07.2026, umgesetzt 13.07.2026)

Nach Abgleich mit der C#-Referenz (`FrmShareDetails`) wurden die "Komplette
Depotbewertung"- und "Komplette Marktbewertung"-Boxen sowie der Chart-Tab
neu gebaut (siehe "ShareDetailsForm-Details" und "ChartForm-Details" oben).
Der zunächst offene Teil — Gewinne/Verluste-, Dividenden- und Kosten-Tabs,
im C# je ein verschachteltes TabControl (Übersicht + Jahres-Tabs), nur im
Depotwert-Modus sichtbar — ist seit 13.07.2026 umgesetzt: eine neue,
schlanke Read-Only-Variante (`OverviewTabWidget`, siehe
"OverviewTabWidget-Details" oben) statt Wiederverwendung der
Editier-Dialog-Widgets, da eine Wiederverwendung eine Entkopplung vom
jeweiligen Editier-Formular vorausgesetzt hätte, die die bestehenden
Widgets nicht mitbrachten.

("Letzte Website-Aktualisierung" → `lastPriceUpdate()` wurde von Nessie am
10.07.2026 bestätigt, siehe "Marktwert- vs. Depotwert-Modus" oben — kein
offener Punkt mehr.)

### DocumentPreviewPanel: blockierender Dialog durch Inline-Anzeige ersetzt (erledigt, 19.07.2026)

`DocumentPreviewPanel::showDocument()` prüfte seit 13.07.2026 per
`QFileInfo::exists()`, ob die Datei noch existiert, zeigte bei einer
fehlenden Datei aber `OwnMessageBox::critical()` — ein blockierender
modaler Dialog. Für ein reines, passives Anzeige-Widget ist das unpassend:
es unterbricht insbesondere automatisierte Tests, die genau diesen Pfad
gezielt auslösen (`test_viewBrokerageEdit_openPdfPreview_nonExistentFile_
doesNotCrash` in `tst_mainwindow.cpp`, gemeldet 19.07.2026 — der Test lief
zwar durch, blieb aber an dem Dialog hängen, bis er manuell bestätigt wurde).

Ersetzt durch ein neues Inline-Label (`m_notFoundLabel`) direkt im Panel,
analog zu den bereits vorhandenen Inline-Fehlermeldungen im
pdftoppm-Fallback-Zweig ("PDF-Vorschau konnte nicht gerendert werden.",
"Vorschaubild nicht gefunden."). Unabhängig vom Render-Pfad
(`SPM_HAVE_QTPDF` oder pdftoppm-Fallback) vorhanden, standardmäßig
ausgeblendet. Kein Dialog mehr, kein Blockieren der Ereignisschleife.

Für Dialoge, die bereits an `DocumentPreviewPanel::showDocument()`
delegieren — `ViewBuyEdit`, `ViewSaleEdit`, `ViewDividendEdit`,
`ViewBrokerageEdit` (jeweils `openPdfPreview()` ruft
`m_previewPanel->showDocument()`) —, gilt der Fix automatisch mit. Bei
Nachprüfung (19.07.2026) bestätigt: `ViewSaleEdit` und `ViewDividendEdit`
delegierten bereits vollständig, nur `ViewShareAdd` hatte noch eine eigene,
nicht-delegierte `openPdfPreview()`-Implementierung ohne jede
Existenzprüfung. Seit der Migration auf `DocumentPreviewPanel` (siehe
"ViewShareAdd auf DocumentPreviewPanel umgestellt" oben) delegieren jetzt
alle fünf Editier-Dialoge — dieser Punkt ist damit vollständig
abgeschlossen.

### Spalten-Breiten-Schema für Dokument-Spalten auch in ShareEdit-Grids nachziehen (hinfällig, 14.07.2026, aufgelöst 17.07.2026)

Für die Jahres-Tabs von `OverviewTabWidget` (Gewinne/Verluste-, Dividenden-,
Kosten-Tab in `ShareDetailsForm`) hatte sich nach mehreren Anläufen folgendes
Spaltenbreiten-Schema bewährt: erste Spalte (Datum) fest, letzte Spalte
(Dokument) ebenfalls fest und ausreichend breit (110px — reichte für
Spaltenkopf-Text "Dokument" plus Icon, ohne abgeschnitten zu werden), alle
Spalten dazwischen als Stretch (`-1`). Vorherige Versuche mit einer zu
schmalen festen Dokument-Spalte (36px, aus den Editier-Dialogen übernommen)
oder mit durchgehend gestreckten Spalten führten je nach verfügbarer Breite
zu abgeschnittenem oder überlappendem Spaltenkopf-Text.

Dieser Punkt ist mit der globalen Vereinheitlichung vom 17.07.2026 (siehe
"Dokument-Spalten: Breite auf 36px vereinheitlicht, keine Spaltenüberschrift"
oben) hinfällig geworden: das ursprüngliche Problem war ausschließlich der
abgeschnittene Spaltenkopf-Text "Dokument" bei 36px — mit dem vollständigen
Wegfall jeglichen Header-Texts für die Dokument-Spalte tritt dieses Problem
nicht mehr auf, ein fixer 36px-Wert funktioniert jetzt überall unabhängig
von der Dialogbreite. `ViewShareEdit` wurde dabei gegengecheckt und hat
ohnehin keine eigene Dokument-Spalte (siehe oben) — auch die ursprünglich
offene Übertragungsfrage entfällt damit.

### Totes Mapping: PriceAtPayday in xmlNameToViewField() (entfernt 08.07.2026)

`PresenterDividendEdit::xmlNameToViewField()` enthielt ein Mapping
`"PriceAtPayday" → "priceAtPayday"`. Geprüft und geklärt (07.07.2026): **Keine**
Bank-Konfiguration in `app/config/Documents.xml` definiert für
`Document Type="Dividend"` ein `PriceAtPayday`-Feld — das Mapping war totes Gewicht
ohne Laufzeitauswirkung, kein Widerspruch zur Doku ("automatisch aus `daily_values`
befüllt, sonst manuell", siehe DividendForm-Details → Auto-Fill). Die Zeile wurde
entfernt, um Verwirrung bei künftiger Fehlersuche zu vermeiden.

Bewusst zunächst unangetastet gelassen (08.07.2026), inzwischen ebenfalls erledigt
(siehe unten): `knownXmlNames` in `populateFromResult()` enthielt `"PriceAtPayday"`
weiterhin — der Eintrag wurde dort seit jeher per `viewField.isEmpty() -> continue`
übersprungen (unabhängig vom Mapping, da kein Bank-Konfig das Feld ohnehin liefert).

### Folgepunkt: PriceAtPayday auch aus knownXmlNames entfernt (erledigt 08.07.2026)

Da `"PriceAtPayday"` in `knownXmlNames` mitgezählt wurde (`optionalTotal =
knownXmlNames.size() - reqTotal`), aber wegen des fehlenden Mappings nie als
gefunden zählen konnte (`optionalFound`), lief die Statusanzeige
("Analyse OK — X/Y Pflicht, N/M Optional") beim DividendForm strukturell nie auf
das volle `M` — selbst wenn alle real vorhandenen optionalen Felder erkannt
wurden. Der Eintrag wurde jetzt auch aus `knownXmlNames` entfernt, `optionalTotal`
sinkt dadurch korrekt um 1 und der Zähler kann wieder sein volles Maximum
erreichen. Keine bestehenden Tests hängen an einer festen `optionalTotal`-Zahl für
das DividendForm.

### Numerische Felder im XML-Importer (erledigt 08.07.2026)

`PortfolioValidator` prüfte bislang nur Datumsfelder auf Parsbarkeit — nicht
numerische Felder wie `SharePrice`, `Volume` oder `Provision`. Ein
nicht-parsbarer, aber nicht-leerer Wert fiel dadurch beim Import weiterhin
lautlos auf `0.0` zurück (`PortfolioImporter::toDouble()`), statt den Import
wie bei allen anderen Datenfehlern komplett zu blockieren.

Neue private Hilfsmethode `PortfolioValidator::isParsableGermanNumber()`
spiegelt die Parsing-Logik von `PortfolioImporter::toDouble()` exakt (Komma
als Dezimaltrennzeichen, optionaler Punkt als Tausendertrennzeichen), damit
"hier parsbar" und "ergibt beim Import einen echten Wert statt eines
0.0-Fallbacks" deckungsgleich bleiben. Ein **leerer** String gilt bewusst als
gültig — viele dieser Felder sind laut `Documents.xml` (`ResultEmpty="true"`)
legitim optional; nur ein nicht-leerer, aber unparsbarer Wert ist ein
Datenfehler.

Die Prüfung wurde in alle bestehenden `validateXxx()`-Methoden eingebaut:
`SharePrice`/`SharePriceBefore` (Share), `Volume`/`VolumeSold`/`Price` (Buy),
`Volume`/`SalePrice`/`TaxAtSource`/`CapitalGainsTax`/`SolidarityTax`/
`Reduction` (Sale) sowie je `UsedBuy`: `BuyVolume`/`BuyPrice`/`Reduction`/
`Brokerage`, `Provision`/`BrokerFee`/`TraderFee`/`Reduction` (Brokerage),
`Rate`/`Volume`/`TaxAtSource`/`CapitalGainTax`/`SolidarityTax`/
`PriceAtPayday` (Dividend) sowie `ExchangeRatio` bei Fremdwährungs-Dividenden
(nur geprüft, wenn ein `<ForeignCurrency>`-Element im Quell-XML überhaupt
vorhanden war), und `C`/`O`/`T`/`B`/`V` (DailyValue). Siehe Abschnitt
"Validierung vor dem Import" oben für die aktualisierte Prüftabelle, sowie
TESTING.md für die neuen Testfälle in `tst_portfoliovalidator`.

### BackupSettingsForm (erledigt 08.07.2026)

Dedizierter Konfigurationsdialog für Backup-Einstellungen, analog zu
`LoggerSettingsForm`/`SoundSettingsForm` als einzelner `QDialog` umgesetzt
(kein eigenes IView/IModel/Presenter-Triple — für einen reinen
Einstellungsdialog ohne eigene Geschäftslogik ist das leichtgewichtige Muster
dieser beiden Vorbilder ausreichend und konsistent zum Rest der
Settings-Dialoge). Aufrufbar über `Einstellungen → Backup...` in der
Menüleiste, neben `Logger...` und `Sound...`.

| Einstellung | Beschreibung | Standardwert |
| ------ | ------ | ------ |
| Backup aktivieren | Backup beim Öffnen ein-/ausschalten | ✅ aktiv |
| Max. Anzahl Backups | Wie viele Backups vorgehalten werden (editierbare Combobox: 1/3/5/10/20/50 oder freier Wert) | 5 |
| Namensschema | Präfix (Textfeld) + Qt-Datumsformat (Textfeld) für den Zeitstempel im Dateinamen, mit Live-Vorschau des resultierenden Dateinamens | Präfix `Backup`, Format `yyyy_MM_dd_HH_mm_ss` |
| Backup-Verzeichnis | Zielverzeichnis, wählbar über Browse-Button; leer = gleicher Ordner wie die Portfolio-Datei | leer (Portfolio-Verzeichnis) |

Die Einstellungen liegen in `AppSettings` unter dem INI-Abschnitt `Backup`
(`backupEnabled()`/`backupMaxCount()`/`backupNamePrefix()`/
`backupDateFormat()`/`backupDirectory()` mit den zugehörigen Settern, alle
speichern sofort per `save()` — gleiches Muster wie bei den bestehenden
Logger-/Sound-Einstellungen). Mit den Standardwerten erzeugt
`MainWindow::createBackup()` exakt dieselben Dateinamen wie vor dieser
Änderung (`Backup_<Dateiname>_YYYY_MM_DD_HH_mm_ss.db`) — reines Umstellen auf
konfigurierbare Werte, keine Verhaltensänderung im Default-Fall.

`createBackup()` liest jetzt vor jedem Lauf:

- `backupEnabled()`: ist Backup deaktiviert, kehrt die Methode sofort
  zurück (kein Log-Eintrag als Statusmeldung, nur `qInfo()` — analog dazu,
  wie bisher schon eine fehlende Portfolio-Datei still übersprungen wurde).
- `backupDirectory()`: leer → wie bisher `fi.absolutePath()` der
  Portfolio-Datei. Ist ein eigenes Verzeichnis konfiguriert und existiert es
  noch nicht, wird es per `QDir::mkpath()` angelegt; schlägt das fehl, wird
  eine Warn-Statusmeldung ausgegeben und kein Backup erstellt.
- `backupNamePrefix()` / **`backupDateFormat()`**: ersetzen die bisher
  fest codierten Literale `"Backup"` bzw. `"yyyy_MM_dd_HH_mm_ss"` beim
  Erzeugen des neuen Dateinamens.
- `backupMaxCount()`: ersetzt das bisherige `constexpr int kMaxBackups = 5`;
  über `qMax(1, ...)` gegen einen Wert ≤ 0 abgesichert (z. B. falls die INI
  von Hand manipuliert wurde).

Rotation: Namensfilter präfix-unabhängig, Sortierung nach Änderungsdatum
(Nachtrag 08.07.2026): Auf Nutzer-Rückfrage geprüft — "funktioniert die
Rotation noch, wenn Präfix oder Datumsformat geändert werden?" — und dabei
zwei Robustheitslücken behoben:

- Namensfilter ohne Präfix: Die Rotation filtert nach
  `*_<Portfolioname>_*.<Endung>`, nicht nach
  `<Präfix>_<Portfolioname>_*.<Endung>`. Mit einem präfixgebundenen Filter
  würde eine Präfix-Änderung in `BackupSettingsForm` alle bisherigen Backups
  aus der Zählung herausfallen lassen — "Max. Anzahl Backups" gälte dann
  faktisch nur noch pro Präfix statt insgesamt, und alte Backups blieben nach
  einer Präfix-Änderung für immer liegen, weil sie den neuen Filter nicht
  mehr treffen. Der Portfolioname (Basisdateiname) plus Endung reicht als
  Anker aus, um Backups dieses Portfolios von fremden Dateien im selben
  Verzeichnis zu unterscheiden.
- Sortierung nach `QFileInfo::lastModified()`, nicht nach Dateiname: Eine
  rein alphabetische Sortierung wäre nur zufällig korrekt gewesen, solange
  `backupDateFormat()` nullgepolstert und groß-nach-klein aufgebaut ist (wie
  der Standard `yyyy_MM_dd_HH_mm_ss`). Ändert der Benutzer das Format
  nachträglich — z. B. auf `dd_MM_yyyy_HH_mm_ss` (Tag zuerst) — wäre die
  chronologische Reihenfolge per Namens-Sortierung nicht mehr gegeben,
  insbesondere wenn ältere Backups noch mit dem alten Format benannt sind und
  über denselben (präfix-unabhängigen) Namensfilter erfasst werden. Das
  tatsächliche Änderungsdatum der Datei ist von der gewählten
  Textdarstellung unabhängig und bleibt daher auch nach einer
  Formatänderung korrekt.
- Leerer/fehlerhafter Präfix bzw. leeres Datumsformat:
  `BackupSettingsForm::saveSettings()` ersetzt leere Eingaben bereits vor dem
  Speichern durch die Standardwerte. `createBackup()` verlässt sich darauf
  zusätzlich nicht blind, sondern wendet denselben Fallback nochmal auf
  `settings.backupNamePrefix()`/`settings.backupDateFormat()` an — falls die
  `settings.ini` einmal von Hand bearbeitet wird und dort ein leerer Wert
  steht, entsteht kein Dateiname mit führendem `_` oder ein `toString()` mit
  leerem Formatstring.

### Parser-Mocking-Infrastruktur (erledigt 07.07.2026)

`ParserLib::Parser` besaß bisher keinen Test-Seam — der `QNetworkAccessManager`
wurde intern erzeugt (`new QNetworkAccessManager(this)`), sodass Tests, die den
Web-Modus durchlaufen wollten, echte Netzwerkzugriffe gebraucht hätten. Das war
der Hauptgrund, warum die Refresh-Flow-Tests (siehe TESTING.md, Abschnitt
"Refresh-Flow") bislang zurückgestellt waren.

Gelöst über einen zweiten `Parser`-Konstruktor:

```cpp
explicit Parser(QObject* parent = nullptr);                                    // bestehend, unveraendert
explicit Parser(QNetworkAccessManager* networkManager, QObject* parent = nullptr); // neu
```

Der injizierte `QNetworkAccessManager` bleibt im Besitz des Aufrufers — `Parser`
löscht und reparentet ihn nicht. Für Tests existiert dazu
`ParserTestUtils::FakeNetworkAccessManager` (`tests/parser/FakeNetworkAccessManager.h/.cpp`):
eine `QNetworkAccessManager`-Subklasse, die `createRequest()` überschreibt und statt
eines echten HTTP-Requests eine vorab per `setResponse()`/`setError()` hinterlegte
Antwort über einen internen `FakeNetworkReply` (`QNetworkReply`-Subklasse) liefert.
Die Auslieferung erfolgt über `QTimer::singleShot(0, ...)`, damit Tests weiterhin
einen Event-Loop-Durchlauf abwarten müssen (`QSignalSpy::wait()`) — der reale
Timing-Charakter des asynchronen Downloads bleibt damit erhalten, nur eben ohne
Netzwerk.

Bewusst **kein** `IParser`-Interface: `Parser` ist eine `QObject`-Klasse mit einem
echten Qt-Signal (`parserUpdated`); ein Interface hätte entweder Mehrfachvererbung
von `QObject` oder einen Bruch mit dem Signal/Slot-Muster erzwungen, nur um
Mockbarkeit zu erkaufen. Die gewählte Lösung ändert an der Produktions-API von
`Parser` und `MainWindow` nichts (zweiter Konstruktor ist rein additiv) und lässt
den echten Parser-Code (Regex-Matching, OnVista-/Yahoo-JSON-Mapping, Busy-/
Reentrancy-Handling) unverändert durch die Tests laufen, statt ihn in einem
Fake nachzubilden.

`tests/parser/tst_parser.cpp` nutzt die neue Infrastruktur für mehrere
Web-Modus-Tests (Regex, OnVista-Realtime, Yahoo-History, Netzwerkfehler,
Busy-Guard, Reentrancy-Regression) — siehe TESTING.md für die vollständige
Testliste. Dabei wurde auch eine bestehende Inkonsistenz bereinigt: die frühere
Testmethode `test_start_fails_when_busy` prüfte tatsächlich nur den
`NoRegexListGiven`-Guard, nie echtes Busy-Verhalten (der Kommentar "Can't easily
test without a real network" war der Grund dafür) — sie wurde zu
`test_start_fails_when_noRegexListGiven` umbenannt, und ein echter
Busy-Guard-Test (`test_start_fails_when_busy_viaFakeNetwork`) kam neu hinzu.

`MainWindow` erhielt darauf aufbauend (ebenfalls 07.07.2026) einen zweiten,
test-only Konstruktor `MainWindow(QNetworkAccessManager* networkManagerForTesting,
QWidget* parent = nullptr)`, der den injizierten (Fake-)`QNetworkAccessManager`
an `m_parserMarketValues` und `m_parserDailyValues` durchreicht. Umgesetzt als
verhaltensneutraler Refaktor: der komplette bisherige Konstruktor-Body wurde in
eine private `initialize()`-Methode ausgelagert, die von beiden Konstruktoren
aufgerufen wird — nur die Parser-Member-Initialisierung unterscheidet sich
zwischen den beiden Konstruktoren. `tests/forms/CMakeLists.txt` bindet
`FakeNetworkAccessManager.h/.cpp` aus `tests/parser/` sowie `Qt6::Network` ein.

Erste `tst_mainwindow`-Tests, die den kompletten Pfad `startRefreshForShare()`
→ `onMarketValuesUpdated()` → Grid-Update darüber abdecken: der
Icon-Update-Regressionstest (Bugfix 06.07.2026) und der `enableShareActions`-
Busy-Guard-Test (siehe TESTING.md, Abschnitt "Refresh-Flow", für Details).
Letzterer deckte dabei einen echten, bis dahin unbekannten Bug auf (siehe
"Bugfix 07.07.2026 — Lücke im Busy-Guard" oben).

`buildDailyValuesUrl()` wurde ebenfalls 07.07.2026 abgeschlossen — von
`private const` auf `public static` umgestellt (die Methode griff nie auf
Instanzzustand zu) und direkt getestet, ohne `QMetaObject::invokeMethod`
(siehe TESTING.md, Abschnitt "`buildDailyValuesUrl()` — erledigt").

### onDailyValuesUpdated()-Pfad (erledigt 08.07.2026)

Analog zu `onMarketValuesUpdated()` (siehe oben) ist jetzt auch der
`DailyValues`-Zweig über `FakeNetworkAccessManager` end-to-end abgedeckt:
Einzel-Refresh mit `ShareUpdateType::DailyValues` (Upsert in
`DailyValuesRepository` + Statusmeldung), reentrante Verkettung über eine
Zwei-Aktien-Queue (analog zu den `MarketPrice`-Queue-Tests — `m_marketDone`
ist bei `DailyValues`-only von vornherein `true`, sodass
`onDailyValuesUpdated()` allein `onRefreshShareFinished()` auslöst), sowie
`ShareUpdateType::Both`, wo `onRefreshShareFinished()` nachweislich erst
feuert, wenn beide Parser (Markt- und Tageswerte) unabhängig voneinander
fertig sind. Details siehe TESTING.md, Abschnitt
"`onDailyValuesUpdated()`-Pfad".

Grid-Selektion während der "Alle aktualisieren"-Queue (Fortschritt über
mehrere Aktien sowie der Fehlerfall) ist ebenfalls seit 07.07.2026 getestet
— über eine Mehr-Aktien-Queue plus `fakeNam.requestCount()` als
deterministischer Checkpoint für Zwischenzustände, die wegen der
Reentrancy (Bugfix 05.07.2026) sonst racy wären (siehe TESTING.md, Abschnitt
"Grid-Selektion während 'Alle aktualisieren'").

Footer-Update bei Refresh (`refreshPortfolioFooters()`, aufgerufen aus
`onRefreshShareFinished()` nur im Erfolgsfall, vor dem Verketten zur nächsten
Aktie in der Queue) ist ebenfalls seit 07.07.2026 getestet: Update nach
Einzel-Refresh, inkrementelles Update zwischen den Aktien einer
"Alle aktualisieren"-Queue (nicht erst am Ende), sowie dass der Footer im
Fehlerfall unverändert bleibt (siehe TESTING.md, Abschnitt "Footer-Update bei
Refresh"). Damit sind alle drei ursprünglich offenen Refresh-Flow-Testpunkte
(Grid-Selektion, `buildDailyValuesUrl()`, Footer-Update) abgeschlossen.

---

## Plattform-Unterstützung

| Plattform | Status | Besonderheiten |
| ------ | ------ | ------ |
| Linux (x86_64) | ✅ | GCC / Clang |
| Windows (x64) | ✅ | MSVC 2022 oder MinGW, windeployqt |
| macOS | ⚠️ möglich | Nicht explizit getestet |

---

## Externe Abhängigkeiten

| Abhängigkeit | Version | Zweck | Bezug |
| ------ | ------ | ------ | ------ |
| Qt | 6.6+ | UI, SQL, Network, i18n | qt.io / apt |
| Qt PDF | 6.4+ | Natives PDF-Rendering (`QPdfView`), Fallback auf pdftoppm | Qt Maintenance Tool → Qt 6.x → Qt PDF |
| CMake | 3.21+ | Build-System | cmake.org / apt |
| pdftotext | aktuell | PDF → Text für Parser — XpdfReader oder Poppler | apt: `poppler-utils` oder xpdfreader.com |
| Graphviz | aktuell | Doxygen-Diagramme | apt: `graphviz` |
| Doxygen | 1.10+ | Code-Dokumentation | doxygen.nl |

---

## XML-Import-Tool (tools/xml-importer)

Eigenständiges Console-Tool zum einmaligen Import einer Portfolio.xml der alten
C#-SharePortfolioManager-Anwendung in eine spm-qt SQLite-Datenbank. **Kein**
Bestandteil des `SharePortfolioManager`-Targets — eigenes ausführbares Programm
`spm-xml-importer`, das die bestehenden Models/Repositories (ShareObject,
BuyObject, ... / ShareRepository, BuyRepository, ...) wiederverwendet, damit
importierte Daten von UI-erfassten Daten ununterscheidbar sind.

@code{.unparsed}
tools/xml-importer/
├── CMakeLists.txt
├── main.cpp                  # CLI (QCommandLineParser)
├── XmlPortfolioParser.h/.cpp # reiner XML → Struct-Parser (RawShare, RawBuy, ...)
├── PortfolioImporter.h/.cpp  # Struct → DB (Repositories), Konvertierung, Dedupe
└── ImportLogger.h/.cpp       # Datei- + Konsolen-Logging inkl. Zusammenfassung
@endcode

### Aufruf

```
spm-xml-importer <input.xml> <portfolio.db> [--dry-run] [--log <path>]
```

`portfolio.db` wird über `Database::instance().open()` geöffnet — bei einer neuen
Datei legt das dieselbe Schema-DDL an wie die Hauptanwendung. `--dry-run` führt
den kompletten Mapping-/Prüflauf aus, schreibt aber nichts in die Datenbank.

### Mapping XML → Schema

| XML | Ziel | Anmerkung |
| ------ | ------ | ------ |
| `<Share WKN/ISIN/Name/Update>` | `shares` | `Update` → `ShareUpdateType` (None/MarketPrice/DailyValues/Both, Default "Both") |
| `<StockMarketLaunchDate>` | `shares.add_datetime` | entspricht der "Börsennotierung" (`listingDate`), siehe C#-Kompatibilitätshinweis in `PresenterShareEdit` |
| `<DetailsWebSite>` / `<MarketValue WebSite>` / `<DailyValues WebSite>` | `shares.details_website` / `market_value_url` / `daily_values_url` | Doppelt-XML-escapte Ampersands (`&amp;amp;` in der Quelle → literales `&amp;` nach dem Parsen) werden von `XmlPortfolioParser::normalizeWebSiteUrl()` zu `&` korrigiert und als `INFO` protokolliert. Ein Element `<MarketValues>` (Plural) statt `<MarketValue>` wird dagegen NICHT akzeptiert, sondern als struktureller Datenfehler erkannt und blockiert seit 05.07.2026 über `PortfolioValidator` den kompletten Import — siehe Abschnitte "URL-Normalisierung" und "Validierung vor dem Import" unten |
| `<MarketValue Parsing>` / `<DailyValues Parsing>` | `*_parsing_type` | "ApiYahoo"/"ApiOnVista"/"ApiOnvista" (case-insensitive) → `ShareParsingType`, sonst `Regex` |
| `<Culture>` | — | keine Entsprechung im aktuellen Schema, wird geloggt und ignoriert |
| `<Buy>` | `buys` | GUID aus XML wird direkt übernommen. `DepotNumber` im alten Format `<Nummer> - <Bank>` wird auf die Nummer gekürzt (seit 18.09.2026, siehe Fall 5 unten) |
| `<Sale><UsedBuys><UsedBuy>` | `sales` + `sale_buy_details` | `UsedBuy` → `SaleBuyDetail` (FIFO-Zuteilung). `DepotNumber` wie bei `<Buy>` |
| `<Brokerage BuyPart/SalePart/GuidBuySale>` | `brokerage` | `GuidBuySale` wird gegen `buys`/`sales` verifiziert (nicht `BuyPart`/`SalePart` blind übernommen) — siehe Abschnitt "Brokerage-Zuordnung" unten |
| `<Dividend><ForeignCurrency>` | `dividends` | `Flag="Checked"` → `enable_fc=true`, sonst FX-Felder auf Default (1.0 / "EUR") |
| `<DailyValues><Entry D/C/O/T/B/V>` | `daily_values` | `INSERT OR REPLACE` über `(share_guid, date)` — Re-Import aktualisiert vorhandene Tage |

Alle numerischen/Datums-Felder liegen im Quell-XML im deutschen Format
(Komma-Dezimaltrennzeichen, `dd.MM.yyyy[ HH:mm]`) und werden von
`PortfolioImporter` in ISO-8601-Strings bzw. `double` konvertiert
(`toDouble()`, `toIsoDate()`, `toIsoDateTime()`).

### Insert-Reihenfolge (Foreign-Key-bedingt)

```
shares → buys → sales (+ sale_buy_details) → brokerage → dividends → daily_values
```

`brokerage.buy_guid`/`brokerage.sale_guid` haben echte `REFERENCES`-Constraints
auf `buys`/`sales`, deshalb wird die Brokerage-Tabelle zuletzt befüllt.
`buys.brokerage_guid`/`sales.brokerage_guid` sind dagegen einfache TEXT-Spalten
ohne FK — der Wert kann also gesetzt werden, bevor die Brokerage-Zeile existiert.

### Tageswerte: Change-Tracking im Log (ergänzt 05.07.2026)

`DailyValuesRepository::upsertList()` vergleicht seit dem 05.07.2026 jeden
eingehenden Datensatz gegen den bestehenden DB-Eintrag (`findByShareAndDate()`)
und liefert optional `UpsertStats` (`fetched`/`inserted`/`updated`/`unchanged`)
zurück; unveränderte Zeilen werden dabei nicht neu geschrieben. Der
Refresh-Flow (`MainWindow::onDailyValuesUpdated()`) nutzt das bereits für eine
detaillierte Statusmeldung. `PortfolioImporter::importDailyValues()` übergibt
den `stats`-Parameter jetzt ebenfalls und loggt analog dazu
`"<n> Tageswert(e) geholt (Eingefügt: X / Aktualisiert: Y / Unverändert: Z)"`
statt wie zuvor nur die pauschale Gesamtanzahl. Wurde dabei tatsächlich nichts
geschrieben (alle Zeilen unverändert), wird als Action `SKIPPED` statt
`INSERTED` protokolliert, damit die Log-Zusammenfassung nicht suggeriert, es
sei etwas passiert.

Im Dry-Run-Zweig (`m_dryRun`) bleibt es bei der reinen Gesamtanzahl ohne
Eingefügt/Aktualisiert/Unverändert-Aufschlüsselung: eine solche Vorschau würde
die DB-Vergleichslogik aus `upsertList()` duplizieren, ohne dass am Ende
tatsächlich etwas geschrieben wird — der Aufwand steht in keinem Verhältnis
zum Nutzen einer reinen Trockenlauf-Vorschau.

### Brokerage-Zuordnung: Verifikation statt Vertrauen (seit 02.07.2026)

Die Zuordnung einer `<Brokerage GuidBuySale="...">` zu Buy oder Sale wird
**nicht** aus den Attributen `BuyPart`/`SalePart` der Quelle übernommen,
sondern anhand der zu diesem Zeitpunkt bereits importierten `buys`/`sales`-
Tabellen verifiziert (`BuyRepository::findByGuid()` / `SaleRepository::findByGuid()`):

- `GuidBuySale` existiert nur als Buy → `buy_guid` gesetzt.
- `GuidBuySale` existiert nur als Sale → `sale_guid` gesetzt.
- `GuidBuySale` existiert in **keiner** der beiden Tabellen (z. B. weil der
  referenzierte Datensatz selbst an einem Fehler wie einer OrderNumber-
  Kollision gescheitert ist) → `ERROR`, Brokerage wird übersprungen.
- `GuidBuySale` existiert in **beiden** Tabellen (GUID-Kollision zwischen
  Buy und Sale, bei echten UUIDs praktisch ausgeschlossen) → `ERROR`,
  nicht automatisch aufgelöst.

Widerspricht das Ergebnis den `BuyPart`/`SalePart`-Flags der Quelle, wird das
per `INFO`-Zeile protokolliert, aber die anhand der Datenbank ermittelte
Zuordnung verwendet — die Flags sind reine Zusatzinformation und werden nicht
als Wahrheitsquelle behandelt.

Hintergrund: Beim Import vom 01.07.2026 trugen zwei Verkaufs-Brokerages
(`BuyPart="True"` statt `"False"`) fälschlich `BuyPart="True"`, obwohl
`GuidBuySale` auf eine Sale zeigte — ein Datenfehler in der alten C#-Quelle.
Mit der ursprünglichen (flag-basierten) Logik führte das zu
`FOREIGN KEY constraint failed`, da `buy_guid` auf eine nicht existierende
Buy-GUID gesetzt wurde. Mit verifikationsbasierter Zuordnung wird die Sale
korrekt erkannt und verknüpft, unabhängig davon, was die Flags behaupten.

### URL-Normalisierung: doppelt-XML-escapte Ampersands & Tag-Varianten (gemeldet und behoben 05.07.2026)

Beim Ausführen von "Alle aktualisieren" auf einem über `tools/xml-importer`
importierten Portfolio wurde zunächst vermutet, dass bei **Nvidia** und
**Wacker (Wacker Chemie)** die Tageswerte-URL (`shares.daily_values_url`)
fehlte. Tatsächlich handelt es sich um zwei unabhängige Datenqualitätsprobleme
in der alten C#-Quelle, die zufällig dieselben zwei Aktien betreffen:

Fall 1 — Doppelt-XML-escapte Ampersands: Die Quell-XML enthielt in den
`WebSite`-Attributen `&amp;amp;` statt `&amp;` (bestätigt per
`grep -n "&amp;amp;"` auf der realen Quell-XML, 3 Fundstellen: Wacker
`MarketValue`, Nvidia `MarketValue` und `DailyValues`). Ein konformer
XML-Parser (auch `QXmlStreamReader`) löst Entities nur **einmal** auf:
`&amp;amp;` wird dabei zu literalem `&amp;` (nicht zu `&`), da die erste
`&amp;`-Entity zu `&` aufgelöst wird und das direkt folgende `amp;` danach nur
noch literaler Text ist, kein weiterer Entity-Match — das Ergebnis ist eine
kaputte, aber nicht leere URL.

`MainWindow::buildDailyValuesUrl()`/`startRefreshForShare()` (seit v1.33.1 `ShareApiUrl.h`) normalisieren zur
Laufzeit bereits einen einzelnen Escape-Level (`.replace("&amp;", "&")`,
"carried over from C# XML storage") — das reicht für einfach escapte URLs im
selben Bestand (z. B. BMW.DE, unauffällig) und tatsächlich auch für den
doppelt-escapten Fall, weil nach dem einmaligen XML-Unescape dort literal
`&amp;` (einfach) steht, was die Laufzeit-Normalisierung korrekt zu `&`
auflöst. Der Refresh dürfte also praktisch funktioniert haben. Trotzdem blieb
der DB-Rohwert (`shares.daily_values_url`/`market_value_url`) "verschmutzt"
und das zugrunde liegende Datenproblem in der Quelle unbemerkt.

Fall 2 — Element `<MarketValues>` (Plural) statt `<MarketValue>` (Singular):
Bei genau denselben zwei Aktien heißt das Element in der Quell-XML
`<MarketValues>` statt `<MarketValue>` wie beim Rest des Bestands
(`grep -c "<MarketValue "` → 32 Treffer, `grep -c "<MarketValues "` → 2
Treffer). Anders als der Ampersand-Fall (eindeutig sicher zu normalisieren)
ist ein falscher Elementname ein struktureller Fehler in der Quelle — der
Importer darf hier nicht raten/interpretieren, sondern muss den Fehler
melden.

Fix: `XmlPortfolioParser::parseShare()` erkennt `<MarketValues>`
explizit als Datenfehler und protokolliert ihn über `RawShare::parseErrors`,
statt das Element zu interpretieren. `normalizeWebSiteUrl()` erkennt
weiterhin unabhängig davon ein literales `&amp;` im bereits einmal
entschärften Attribut-/Element-Wert (`DetailsWebSite`, `MarketValue@WebSite`,
`DailyValues@WebSite`) und korrigiert es sicher zu `&` — diese beiden Fälle
können für dieselbe Aktie gleichzeitig, aber unabhängig voneinander auftreten
(bei Nvidia: falscher Elementname bei `MarketValue` **und** doppelt-escaptes
Ampersand bei `DailyValues`).

Seit Einführung von `PortfolioValidator` (05.07.2026, siehe Abschnitt
"Validierung vor dem Import" unten) fließt jeder Eintrag in
`RawShare::parseErrors` direkt in die Vorab-Validierung ein: Ein solcher
Fehler verhindert nicht mehr nur das eine Feld dieser einen Aktie, sondern
den kompletten Import — auch aller anderen, für sich genommen fehlerfreien
Aktien in derselben Datei. `PortfolioImporter` loggt `parseWarnings`
(sicher auto-korrigiert) weiterhin als `INFO`, `parseErrors` dagegen als Teil
des strukturierten Validierungsberichts.

### Validierung vor dem Import (PortfolioValidator, seit 05.07.2026)

Bis 05.07.2026 galt für Fehler auf Datensatz-Ebene durchgängig "loggen und
überspringen, Import läuft weiter" (siehe Git-Historie). Das konnte die DB in
einem inkonsistenten Zustand hinterlassen — z. B. eine Aktie mit dem ersten
von zwei Buys importiert, der zweite (an einer `OrderNumber`-Kollision
gescheitert) fehlte einfach, ohne dass das auf den ersten Blick auffiel.

Seitdem läuft vor jedem Import eine vollständige Vorab-Prüfung der gesamten
Datei (`PortfolioValidator::validate()`, aufgerufen von
`PortfolioImporter::importPortfolio()`, bevor auch nur eine Zeile geschrieben
wird). Findet sie irgendwo in der Datei — in irgendeiner Aktie, irgendeinem
Datensatz — ein Problem, wird **gar nichts** importiert, auch nicht die
Aktien, die für sich genommen fehlerfrei wären. `importPortfolio()` gibt in
diesem Fall `false` zurück (`spm-xml-importer` beendet sich mit Exit-Code `4`,
unterscheidbar von `0`/Erfolg für Skripte).

Geprüft wird pro Aktie:

| Bereich | Prüfung |
| ------ | ------ |
| Share | WKN vorhanden; `Update`/`ShareType`/`Parsing` sind bekannte Werte (`Parsing` darf auch leer oder `Regex` sein — beides legitim, kein Datenfehler); `StockMarketLaunchDate`/`LastUpdateInternet`/`LastUpdateShareDate` parsbar; vom Parser bereits erkannte strukturelle Fehler (`RawShare::parseErrors`, z. B. `<MarketValues>`-Tag) |
| Buy/Sale/Brokerage/Dividend | GUID vorhanden; `Date` parsbar; `OrderNumber` (Buy/Sale) weder innerhalb derselben Aktie in der aktuellen Datei noch in der DB unter einer **anderen** GUID doppelt — ein Re-Import derselben GUID/OrderNumber ist ausdrücklich kein Fehler (Idempotenz) |
| Brokerage | `GuidBuySale` muss genau einen Buy oder eine Sale dieser Aktie treffen (aktuelle Datei oder bereits in der DB), nicht keinen und nicht beide |
| DailyValue | `D` (Datum) parsbar |
| Aktienübergreifend (pro Aktie) | GUIDs von Buy/Sale/Brokerage/Dividend derselben Aktie müssen untereinander eindeutig sein |
| Numerische Felder (ergänzt 08.07.2026) | Jedes numerische Attribut über alle Kategorien hinweg (`SharePrice`/`SharePriceBefore`; Buy `Volume`/`VolumeSold`/`Price`; Sale `Volume`/`SalePrice`/`TaxAtSource`/`CapitalGainsTax`/`SolidarityTax`/`Reduction` sowie je `UsedBuy`: `BuyVolume`/`BuyPrice`/`Reduction`/`Brokerage`; Brokerage `Provision`/`BrokerFee`/`TraderFee`/`Reduction`; Dividend `Rate`/`Volume`/`TaxAtSource`/`CapitalGainTax`/`SolidarityTax`/`PriceAtPayday` sowie bei Fremdwährung `ExchangeRatio`; DailyValue `C`/`O`/`T`/`B`/`V`) muss entweder leer sein (legitimer "nicht gesetzt"-Zustand, siehe unten) oder im deutschen Zahlenformat parsbar |

Bei den numerischen Feldern gilt dieselbe Kulanz wie beim Datumsformat: ein
**leerer** Wert ist kein Fehler — viele dieser Felder sind laut
`Documents.xml` (`ResultEmpty="true"`) legitim optional, und
`PortfolioImporter::toDouble("")` liefert bewusst `0.0`. Ein Problem liegt nur
vor, wenn ein Feld **nicht-leer, aber nicht als Zahl parsbar** ist — genau der
Fall, der vor dieser Erweiterung lautlos auf `0.0` zurückfiel.

Bei einem Fehlschlag wird ein strukturierter Bericht geloggt, gruppiert nach
Aktie (WKN + Name), darunter alle gefundenen Probleme dieser Aktie, damit auf
einen Blick sichtbar ist, wo nachgebessert werden muss:

```
════════════════════════════════════════════════════════
VALIDIERUNG FEHLGESCHLAGEN — keine Daten wurden geschrieben.
════════════════════════════════════════════════════════
Aktie: NVDA ("Nvidia")
  - [MarketValue.Parsing] Unbekannter Parsing-Wert "ApiYaho" ...
  - [Buy ORD-123] Datum "32.13.2024" nicht parsbar (erwartet: dd.MM.yyyy).
════════════════════════════════════════════════════════
Gesamt: 1 Aktie(n) betroffen, 2 Problem(e) insgesamt.
════════════════════════════════════════════════════════
```

Die bisherigen Datensatz-Ebene-Prüfungen in `importBuys()`/`importSales()`/
`importBrokerages()`/... (fehlende GUID, nicht auflösbare `GuidBuySale`, ...)
bleiben unverändert im Code — nach einer erfolgreichen Validierung sollten sie
nicht mehr greifen, dienen aber als defensives Sicherheitsnetz, falls die
Vorab-Prüfung eine Lücke hat.

### Idempotenz / Wiederholbarkeit

- Shares werden über die WKN abgeglichen (`ShareRepository::findByWkn`).
  Existiert die Aktie bereits, wird ihre GUID wiederverwendet und die
  Stammdaten bleiben unangetastet — es werden nur fehlende Kindobjekte importiert.
- Buys/Sales/Dividends/Brokerages übernehmen die GUID direkt aus dem
  Quell-XML. Vor dem Insert prüft der Importer per `findByGuid()`, ob der
  Datensatz schon existiert, und überspringt ihn dann (`SKIPPED`). Ein erneuter
  Lauf über dieselbe (oder eine aktualisierte) Export-Datei ist damit sicher —
  `PortfolioValidator` behandelt einen solchen Re-Import derselben GUID
  ausdrücklich nicht als `OrderNumber`-Kollision (siehe oben).
- Daily values verwenden `INSERT OR REPLACE` über den Composite-Key
  `(share_guid, date)` und sind dadurch immer gefahrlos erneut importierbar.

### Fehlerverhalten

Seit der Einführung von `PortfolioValidator` (siehe oben) ist das
Fehlerverhalten zweigeteilt:

- Vor dem Import: Jedes gefundene Problem — egal in welcher Aktie —
  verhindert den kompletten Lauf. Es gibt keine Teilimporte mehr.
- Während des Imports: Die bereits bestehenden Datensatz-Ebene-Prüfungen
  (fehlende GUID, SQL-Fehler, nicht auflösbare Brokerage-Zuordnung, ...)
  bleiben als defensiver Fallback erhalten, sollten nach einer erfolgreichen
  Validierung aber nicht mehr auslösen. Ein unerwarteter DB-Fehler an dieser
  Stelle (z. B. ein Festplattenproblem) wird weiterhin pro Datensatz geloggt,
  ohne den gesamten Lauf abzubrechen — das ist ein anderes Problem als eine
  Datenqualitätsfrage in der Quelle und rechtfertigt keinen Komplettabbruch.

### Protokollierung (ImportLogger)

Jede Zeile: Zeitstempel, Aktion (`INSERTED`/`SKIPPED`/`REUSED`/`ERROR`/`INFO`),
Entitätstyp, Quell-ID (WKN/GUID/OrderNumber) und optionales Detail — sowohl auf
der Konsole als auch in der Log-Datei (`--log`, Default
`import_<Zeitstempel>.log`, Append-Modus). Am Ende des Laufs gibt
`writeSummary()` eine Zusammenfassung je Entität/Aktion aus. Schlägt die
Vorab-Validierung fehl, wird stattdessen der strukturierte Validierungsbericht
ausgegeben (siehe oben) — `writeSummary()` läuft in diesem Fall trotzdem noch
(zeigt dann i. d. R. nur Nullen, da nichts geschrieben wurde).

### Bekannte Datenqualitätsprobleme in der Quell-XML

Beim Import realer Depotdaten wurden fünf Klassen von Fehlern in der alten
C#-Quelle gefunden. Fall 2, 3 und 5 werden automatisch korrigiert, weil dort
eine eindeutig sichere Korrektur möglich ist. Fall 1 und 4 kann der Importer nicht
selbst reparieren — seit 05.07.2026 verhindern sie zusätzlich den kompletten
Import (siehe "Validierung vor dem Import" oben), statt nur den betroffenen
Datensatz zu überspringen:

1. Falsche `OrderNumber` — ein einzelner Buy trug eine `OrderNumber`, die
   nicht zum zugehörigen PDF-Beleg passte und stattdessen mit einer völlig
   anderen Aktie kollidierte (`UNIQUE constraint failed: buys.order_number`).
   Nur durch Korrektur der `OrderNumber` in der Quelle behebbar (Beleg-Dateiname
   als Referenz).
2. Vertauschte `BuyPart`/`SalePart`-Flags — siehe Abschnitt
   "Brokerage-Zuordnung" oben. Seit dem Fix vom 02.07.2026 fängt der Importer
   das automatisch ab und protokolliert es als `INFO`.
3. Doppelt-XML-escapte Ampersands in WebSite-URLs (`&amp;amp;` statt
   `&amp;`, gefunden bei Nvidia/Wacker Chemie) — siehe Abschnitt
   "URL-Normalisierung" oben. Seit dem Fix vom 05.07.2026 erkennt und
   korrigiert `XmlPortfolioParser` das automatisch und protokolliert es als
   `INFO` (`RawShare::parseWarnings`).
4. Element `<MarketValues>` (Plural) statt `<MarketValue>` (Singular) —
   dieselben zwei Aktien (Nvidia/Wacker Chemie), 2 von 34 Vorkommen laut
   `grep -c`. Anders als Fall 3 ist das ein struktureller Fehler im
   Elementnamen, kein sicher normalisierbares Formatdetail — der Importer
   rät hier nicht, sondern meldet den Fehler als `ERROR`
   (`RawShare::parseErrors`). Nur durch Korrektur des Elementnamens in der
   Quelle + Re-Import behebbar, oder manuelles Nachtragen über
   `ShareEditForm` (nach einem ansonsten erfolgreichen Import der übrigen
   Aktien, sobald diese eine WKN-Kollision nicht mehr betrifft).
5. Depotnummer mit Bankname — `DepotNumber="8006189848 - ING diba"` statt
   `"8006189848"` (in Nessies `ShareList.xml` alle 506 Vorkommen, zwei
   Depots). Genau genommen kein Fehler der Quelle, sondern ihr damaliges
   Format; heute ist die reine Nummer der Schlüssel des Depots. Seit
   18.09.2026 kürzen `importBuys()`/`importSales()` den Wert über
   `DepotNumberNormalizer` und protokollieren das als eine `INFO`-Zeile je
   Aktie und Datensatzart ("Depotnummer bei n Kauf/Käufe auf die reine Nummer
   umgestellt"), nicht je Datensatz — betroffen ist praktisch jeder.
   Bereits importierte Portfolios stellt `Database::open()` beim nächsten
   Öffnen um, siehe "Depotnummern im alten Format (Nummer - Bank)" unter
   "Datenbankschema".

Bei jedem neuen Import lohnt sich ein Blick in die Log-Zusammenfassung auf
`ERROR`-Zeilen (Fall 1 und 4, führen zum Komplettabbruch — nur an der Quelle
bzw. manuell behebbar) sowie auf `INFO`-Zeilen mit "widerspricht dem
tatsächlichen Befund" (Fall 2) bzw. "doppelt-XML-escapte Ampersands" (Fall 3)
— Letztere werden automatisch korrigiert, sind aber ein Hinweis auf die
Häufigkeit dieser Datenfehler in der Quelle.

### Tests (tests/xml-importer/)

| Executable | Prüft |
| ------ | ------ |
| `tst_xmlportfolioparser` | Reiner XML → Struct-Parser, ohne DB. Attribut-Mapping für Share/Buy/Sale/Brokerage/Dividend/DailyValues, Fremdwährungs-Dividenden, mehrere Aktien, Fehlerfälle (fehlendes Wurzelelement, Datei nicht gefunden, kaputtes XML). |
| `tst_portfolioimporter` | Integrationstests gegen In-Memory-SQLite (`:memory:`), analog zu `tests/repositories/`. Deckt ab: Share-Neuanlage/-Wiederverwendung per WKN, GUID-basierte Idempotenz bei erneutem Lauf, OrderNumber-Kollision (Fehler geloggt, Import läuft weiter), Dry-Run (keine Schreibzugriffe), Tageswerte-Upsert. **Regressionstests für den Brokerage-Zuordnungs-Fix vom 02.07.2026:** falsches `BuyPart`, falsches `SalePart`, korrekte Flags (Kontrollfall), `GuidBuySale` in keiner Tabelle gefunden. Seit 18.09.2026 zusätzlich: Depotnummer im alten Format wird auf die Nummer gekürzt, protokolliert als eine INFO-Zeile je Aktie und Datensatzart. |

Beide folgen dem etablierten Muster: Models/Repositories werden als Quelldateien
direkt mitkompiliert (kein separates Backend-Interface nötig), `initTestCase()`
öffnet `:memory:`, `init()` räumt die relevanten Tabellen vor jedem Test auf.

---

### DocumentsSettingsForm & DocumentRootMigrator (Root-Verzeichnis für Dokumente)

Dialog zum Umstellen aller Dokumentpfade (Kauf, Verkauf, Kosten, Dividende)
von einem alten auf einen neuen Root-Pfad in einem Rutsch — z. B. beim
Wechsel von Windows auf Linux, oder beim Umsortieren des Beleg-Ordners.
Aufrufbar über `Einstellungen → Dokumente...`, analog zu
`BackupSettingsForm`/`LoggerSettingsForm` als einzelner `QDialog` ohne eigenes
IView/IModel/Presenter-Triple.

Entstehung (18.07.2026): Ursprünglich als deutlich komplexerer
Erstlauf-Zwangsdialog mit Auto-Erkennung, Existenzprüfung und mehreren
Sonderfall-Zweigen umgesetzt — auf Nutzer-Feedback ("dieser Schritt ist
einfach zu komplex") bewusst zurückgebaut auf ein einfaches Zwei-Felder-Muster.

Zwei Felder, keine Zwangslogik:
- Alter Root-Pfad (`m_editOldRoot`, frei editierbar, kein Browse-Button):
  vorbefüllt mit `AppSettings::documentsRootPath()`, falls bereits ein Root
  bekannt ist; sonst mit einer automatischen Vorschlag aus
  `DocumentRootMigrator::detectCommonRoot()`. Muss auf diesem Rechner NICHT
  existieren — er dient nur als literaler String-Präfix zum Abgleich gegen
  die gespeicherten Dokumentpfade (genau das ist der Kernanwendungsfall: ein
  alter Windows-Pfad wie `B:\Depot\...` existiert unter Linux naturgemäß
  nicht, soll aber trotzdem als Such-Präfix funktionieren).
- Neuer Root-Pfad (`m_editNewRoot`, nur per "Durchsuchen..."): muss ein
  echtes, existierendes oder anlegbares Verzeichnis auf diesem Rechner sein.

OK ruft `DocumentRootMigrator::changeRoot(alt, neu)` auf (reine
Präfix-Ersetzung über alle `document`-Spalten in `buys`/`sales`/`brokerage`/
`dividends`, via `updateDocument(guid, path)` der jeweiligen Repositories —
keine Datei-Operationen, die Dateien müssen bereits am neuen Ort liegen) und
speichert den neuen Pfad in `AppSettings`. **Abbrechen** macht nichts — kein
DB-Write, keine Settings-Änderung.

Kein Zwang mehr: `MainWindow::ensureDocumentsRootConfigured()` öffnet den
Dialog beim Start, wenn `AppSettings::documentsRootPath()` leer ist — aber
nicht mehr blockierend. Bricht der Benutzer ab, bleibt der Root-Pfad leer und
der Dialog wird beim nächsten Start erneut angeboten. Muss nach dem Öffnen
der Portfolio-DB laufen, damit `detectCommonRoot()` etwas zum Auswerten hat.

Cross-Plattform-Pfaderkennung: `DocumentRootMigrator` normalisiert
Backslashes zu Forward-Slashes und erkennt einen Windows-Laufwerksbuchstaben
(`B:`) als absoluten Pfad-Anfang, unabhängig davon, für welches Betriebssystem
Qt selbst gebaut wurde (`QDir::isAbsolutePath()` würde einen Windows-Pfad
unter Linux fälschlich als relativ einstufen — mit
`QFileInfo(...).absolutePath()` als früherer, verworfener Zwischenstand
wurde ein solcher Pfad sogar stillschweigend gegen das aktuelle
Arbeitsverzeichnis des Prozesses aufgelöst und lieferte einen komplett
falschen "gemeinsamen Ordner", z. B. den `bin/`-Ordner neben `settings.ini`
bei einem aus Qt Creator gestarteten Debug-Build — gemeldet und behoben
18.07.2026). `changeRoot()` selbst prüft nicht, ob der alte Root auf diesem
Rechner existiert — reiner String-Vergleich.

`detectCommonRoot()` liefert ein `DetectionResult` (`suggestedRoot`,
`ambiguous`, `absoluteCount`, `relativeCount`) für die Vorbefüllung des
"Alter Root-Pfad"-Felds; `changeRoot()` liefert ein `Result`
(`rewritten`/`alreadyInRoot`/`outsideRoot`/`updateFailed` plus
`outsidePaths`) für die Zusammenfassung nach dem Umstellen.

### Durchsetzung "nur Dokumente aus dem Root auswählbar" (19.07.2026)

Sobald ein Root-Verzeichnis konfiguriert ist (`AppSettings::documentsRootPath()`
nicht leer), lassen die fünf Dokument-Auswahl-Dialoge — `ViewBuyEdit`,
`ViewSaleEdit`, `ViewDividendEdit`, `ViewBrokerageEdit`, `ViewShareAdd`
(jeweils `onBrowseDocument()`) — nur noch Dateien innerhalb dieses
Verzeichnisses (oder eines Unterordners) zu. Grund: Ohne diese Durchsetzung
könnten Dokumente über die Zeit wieder außerhalb des Root landen, wodurch
ein späterer Root-Wechsel (`DocumentRootMigrator::changeRoot()`) sie nicht
mehr finden und korrekt umschreiben könnte.

Neuer öffentlicher Helfer **`DocumentRootMigrator::isPathWithinRoot(path,
root)`** — rein lesend, reiner String-Vergleich, dieselbe
Backslash-Normalisierung wie der Rest der Klasse (siehe oben,
"Cross-Plattform-Pfaderkennung"). Liefert `true`, solange `root` leer ist
(noch keine Einschränkung konfiguriert).

In jedem der fünf `onBrowseDocument()`:
1. `QFileDialog::getOpenFileName()` startet im Root-Verzeichnis, falls
   gesetzt (vorher: aktueller Dokumentpfad bzw. Home-Verzeichnis).
2. Nach der Auswahl wird `isPathWithinRoot()` geprüft — liegt die Datei
   außerhalb, erscheint `OwnMessageBox::critical()` mit Hinweis auf das
   Root-Verzeichnis, und die Auswahl wird verworfen (Feld bleibt
   unverändert, kein `onDocumentSelected()`-Aufruf an den Presenter).

@note Seit 08.08.2026 gilt dieselbe Root-Prüfung auch in
`ViewShareSplitEdit` — es sind damit sechs Dialoge. `DocumentRootMigrator`
selbst deckt entsprechend fünf Tabellen ab (`buys`, `sales`, `brokerage`,
`dividends`, `share_splits`); die Split-Tabelle wurde sowohl in
`collectAllDocuments()` als auch im Switch von `updateDocument()` ergänzt.
Beides ist nötig — nur den Switch zu erweitern, hätte dazu geführt, dass
Split-Dokumente beim Root-Wechsel gar nicht erst eingesammelt und damit still
übergangen werden. Genau dafür gibt es jetzt einen eigenen Anschlusstest, siehe
TESTING.md.

`ViewBrokerageEdit` erlaubte bislang zusätzlich zu PDF auch Word-/
Excel-Dateien und "Alle Dateien" — auf Nutzer-Entscheidung (19.07.2026)
vorerst auf denselben PDF-only-Filter wie die anderen vier Dialoge
reduziert. Eine Wiedereinführung wurde am 20.07.2026 bewusst verworfen (siehe
"Erledigt / Archiv", "ViewBrokerageEdit: Word-/Excel-Unterstützung nicht
wieder eingebaut — bewusste Entscheidung") — inzwischen wurde zusätzlich in
allen fünf Dialogen der Zusatzfilter `;;Alle Dateien (*)` entfernt, sodass
im `QFileDialog` wirklich nur noch PDF auswählbar ist. Die Root-Einschränkung
selbst gilt unabhängig vom Dateityp, nur der Ordner zählt.

`ViewShareAdd` delegiert seit der Migration auf `DocumentPreviewPanel`
(19.07.2026, siehe "ViewShareAdd auf DocumentPreviewPanel umgestellt" oben)
ebenfalls vollständig an das gemeinsame Vorschau-Panel — die Root-Prüfung
selbst war davon unabhängig und griff schon vorher genauso.

Nicht Teil dieser Änderung: Unit-Tests für die `onBrowseDocument()`-
Methoden selbst (der Fehlerfall ruft `OwnMessageBox::critical()` auf, s.
bekannte Testkonvention) — nur die zugrundeliegende `isPathWithinRoot()`-
Logik ist in `tst_documentssettingsform.cpp` unit-getestet.

### ShareDetailsForm: Dokument-Vorschau per Zeilenauswahl statt Doppelklick (19.07.2026, Nessies Vorgabe)

Der bisherige Doppelklick auf die Dokument-Spalte in den Jahres-Tabs von
"Gewinne/Verluste", "Dividenden" und "Kosten" (`ViewShareDetails`) ist
entfallen. Ein Klick auf eine beliebige Stelle einer Jahres-Tab-Zeile lädt
jetzt sofort das zugehörige Dokument in die eingebettete
`DocumentPreviewPanel`-Instanz — analog zum bereits etablierten
Zeilenauswahl-Verhalten in `ViewBuyEdit`/`ViewSaleEdit`/`ViewDividendEdit`/
`ViewBrokerageEdit` (dort lädt ein Zeilenklick über den Presenter den
kompletten Datensatz inkl. Dokument).

`OverviewTabWidget`: Neues Signal `rowActivatedWithDocument(userData,
documentPath)` — gefeuert bei jedem Klick auf eine Jahres-Tab-Zeile (im
selben `cellClicked`-Handler wie das bestehende `rowActivated()`),
zusätzlich mit dem Dokumentpfad aus der (falls über `jahresDocColumn`
konfigurierten) Dokument-Spalte derselben Zeile — leerer Pfad, wenn keine
Dokument-Spalte existiert oder die Zeile kein Dokument hat. Rein additiv:
das bestehende `documentActivated(path)` (Doppelklick auf die Dokument-
Spalte) bleibt unverändert bestehen, da `ViewBuyEdit`/`ViewSaleEdit`/
`ViewDividendEdit`/`ViewBrokerageEdit` es weiterhin verbinden — das war
beim ersten Anlauf dieser Änderung übersehen worden und hatte kurzzeitig
den Build gebrochen (`documentActivated` versehentlich entfernt), daher
jetzt bewusst als Ergänzung statt als Ersatz umgesetzt.

`ViewShareDetails`: Neue private Hilfsmethode `wireOverviewTab(tabs,
preview, docColumn)`, aufgerufen aus `setupGewinneVerlusteTab()`/
`setupDividendenTab()`/`setupKostenTab()` (docColumn: 4/4/5, siehe die
jeweiligen `populate*()`-Methoden), ersetzt die bisherige einzeilige
`connect(..., documentActivated, ..., showDocument)`-Verdrahtung und
verdrahtet zwei Dinge:
1. `rowActivatedWithDocument` → `preview->showDocument(path)` bei jedem
   Zeilenklick.
2. `currentTabChanged` → beim Wechsel Übersicht → Jahres-Tab wird die erste
   Zeile automatisch selektiert (`tbl->selectRow(0)`) und deren Dokument
   geladen (identisches Verhalten zum automatischen Erst-Zeilen-Laden beim
   Tab-Wechsel in den Editier-Dialogen, dort über den Presenter); beim
   Wechsel zurück zur Übersicht (Index 0) wird die Vorschau geleert
   (`preview->clearDocument()`). Das bereits bestehende
   `onMainTabChanged()` (Reset aller drei Instanzen auf Übersicht bei
   Wechsel des äußeren `m_tabs`) ruft dafür weiterhin nur
   `setCurrentIndex(0)` auf den drei `OverviewTabWidget`-Instanzen auf — der
   neue `currentTabChanged`-Handler in `wireOverviewTab()` übernimmt davon
   ausgehend automatisch das Leeren der Vorschau, ohne dass `onMainTabChanged()`
   selbst etwas von den drei `DocumentPreviewPanel`-Instanzen wissen muss.

Testabdeckung nachgezogen (19.07.2026): `tst_overviewtabwidget.cpp` deckt
`rowActivatedWithDocument()` sowie eine Regression für das weiterhin
bestehende `documentActivated()` mit sieben neuen Tests ab;
`tst_mainwindow.cpp` deckt `wireOverviewTab()` (Erst-Zeilen-Auswahl bei
Tab-Wechsel, Dokumentpfad-Signal bei Zeilenklick, Selektion-Leeren bei
Rückkehr zur Übersicht) mit drei neuen, direkt an
`test_mainTabChanged_resetsOverviewTabsToUebersicht` angehängten Tests ab —
Details siehe TESTING.md, "ShareDetailsForm: Dokument-Vorschau per
Zeilenauswahl (19.07.2026) — Testabdeckung nachgezogen". Bewusst weiterhin
nicht abgedeckt: ob `DocumentPreviewPanel` das Dokument tatsächlich korrekt
anzeigt (kein öffentliches Zustands-API, bekannte Lücke).

### Grid-Selektions-Testplan (Refresh-Flow) vollständig abgeschlossen (erledigt, 20.07.2026)

Der bei der Parser-Mocking-Infrastruktur (07.07.2026) zunächst
zurückgestellte Testplan zur Grid-Selektion während des Refresh-Flows
("Grid-Selektion folgt dem Refresh", Feature vom 05.07.2026) bestand aus
vier Teilaspekten. Bei Durchsicht von `tst_mainwindow.cpp` (20.07.2026)
bestätigt: drei der vier waren bereits über bestehende Tests abgedeckt
(`test_onRefreshAll_gridSelectionFollowsQueueProgress_viaFakeNetwork` für
Selektion während der Queue und Rücksprung auf Zeile 0 nach Abschluss,
`test_onRefreshAll_errorMidQueue_selectionStaysOnFailedShare_viaFakeNetwork`
für den Fehlerfall). Der vierte — Selektion bleibt nach abgeschlossenem
Einzel-Refresh (`onRefreshShare()`, kein "Alle aktualisieren") auf der
aktualisierten Aktie stehen, `selectFirstShareRow()` wird nicht aufgerufen —
fehlte tatsächlich noch und wurde ergänzt:
`test_onRefreshShare_completed_selectionStaysOnUpdatedShare_viaFakeNetwork`
(siehe TESTING.md, Refresh-Flow-Abschnitt). Damit ist dieser Testplan
vollständig abgeschlossen, keine offenen Punkte mehr zur Grid-Selektion.
