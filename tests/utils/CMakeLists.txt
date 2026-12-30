find_package(Qt6 REQUIRED COMPONENTS Test Sql Network)

# ── DocumentClassifier tests ───────────────────────────────────────────────────
qt_add_executable(tst_documentclassifier tst_documentclassifier.cpp
    ../../app/config/DocumentsConfig.cpp
    ../../app/utils/DocumentClassifier.cpp
)

target_include_directories(tst_documentclassifier
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
            ${CMAKE_CURRENT_SOURCE_DIR}/../../libs/parser/src
)

target_link_libraries(tst_documentclassifier
    PRIVATE Qt6::Test Parser
)

set_target_properties(tst_documentclassifier PROPERTIES AUTOMOC ON)

add_test(NAME tst_documentclassifier COMMAND tst_documentclassifier)

# ── ShareCalculator tests ──────────────────────────────────────────────────────
# Nachgetragen 05.08.2026: tst_sharecalculator.cpp lag seit seiner Entstehung
# im Repository, war aber in keiner CMakeLists.txt eingetragen — der Test wurde
# nie gebaut und lief nie mit, obwohl TESTING.md ihn unter den ausführbaren
# Tests auffuehrt. Aufgefallen beim Anlegen von tst_portfolioseriescalculator.
#
# ShareCalculator::compute() liest Käufe, Verkäufe, Brokerage, Dividenden und
# (seit Phase 2 der Aktiensplit-Behandlung, 07.08.2026) Splits frisch aus den
# Repositories, daher braucht das Ziel die Repository- und Model-Quellen
# sowie die Database-Bibliothek. Der Test selbst arbeitet gegen eine
# In-Memory-SQLite-Datenbank.
qt_add_executable(tst_sharecalculator tst_sharecalculator.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/SaleObject.cpp
    ../../app/models/BrokerageObject.cpp
    ../../app/models/DividendObject.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/repositories/BuyRepository.cpp
    ../../app/repositories/SaleRepository.cpp
    ../../app/repositories/BrokerageRepository.cpp
    ../../app/repositories/DividendRepository.cpp
    ../../app/repositories/ShareSplitRepository.cpp
    ../../app/utils/ShareCalculator.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
)

target_include_directories(tst_sharecalculator
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
            ${CMAKE_CURRENT_SOURCE_DIR}/../../app/core
)

set_target_properties(tst_sharecalculator PROPERTIES AUTOMOC ON)

target_link_libraries(tst_sharecalculator
    PRIVATE Qt6::Test Qt6::Sql Database
)

add_test(NAME tst_sharecalculator COMMAND tst_sharecalculator)

# ── PortfolioSeriesCalculator tests ────────────────────────────────────────────
# Rechenkern des Depotwert-Charts (Feature 05.08.2026). Der Kern selbst ist
# datenbankfrei — alle Eingangsdaten kommen als einfache Structs herein. Die
# Repository- und Model-Quellen hängen nur deshalb mit dran, weil
# PortfolioSeriesCalculator für die Rundung ShareCalculator::roundAway()
# verwendet und ShareCalculator.cpp die Repositories einbindet — seit Phase 2
# der Aktiensplit-Behandlung (07.08.2026) zusätzlich ShareSplitRepository/
# ShareSplitObject/ShareSplitAdjuster. Das ist bewusst so: eine zweite
# Rundungsimplementierung wäre die schlechtere Alternative, weil die
# Cent-Semantik projektweit identisch bleiben muss.
qt_add_executable(tst_portfolioseriescalculator tst_portfolioseriescalculator.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/SaleObject.cpp
    ../../app/models/BrokerageObject.cpp
    ../../app/models/DividendObject.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/repositories/BuyRepository.cpp
    ../../app/repositories/SaleRepository.cpp
    ../../app/repositories/BrokerageRepository.cpp
    ../../app/repositories/DividendRepository.cpp
    ../../app/repositories/ShareSplitRepository.cpp
    ../../app/utils/ShareCalculator.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
    ../../app/utils/PortfolioSeriesCalculator.cpp
)

target_include_directories(tst_portfolioseriescalculator
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
            ${CMAKE_CURRENT_SOURCE_DIR}/../../app/core
)

set_target_properties(tst_portfolioseriescalculator PROPERTIES AUTOMOC ON)

target_link_libraries(tst_portfolioseriescalculator
    PRIVATE Qt6::Test Qt6::Sql Database
)

add_test(NAME tst_portfolioseriescalculator COMMAND tst_portfolioseriescalculator)

# ── CalculationReport tests ────────────────────────────────────────────────────
# Berechnungsbericht (ergänzt 23.10.2026). build() und replayFifoSold() sind
# datenbankfrei, collect() liest wie MainWindow und die Charts alle Aktien
# samt Transaktionen und Tageswerten — daher dieselben Quellen wie
# tst_portfoliochartform (ModelPortfolioChart, Repositories, Modelle) plus
# SaleFifoAllocator für die FIFO-Nachrechnung. Der Test arbeitet gegen eine
# In-Memory-SQLite-Datenbank.
qt_add_executable(tst_calculationreport tst_calculationreport.cpp
    ../../app/utils/CalculationReport.h
    ../../app/utils/CalculationReport.cpp
    ../../app/utils/CalculationBreakdown.h
    ../../app/utils/CalculationBreakdown.cpp
    ../../app/utils/SaleFifoAllocator.cpp
    ../../app/utils/ShareCalculator.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
    ../../app/utils/PortfolioSeriesCalculator.cpp
    ../../app/forms/PortfolioChartForm/ModelPortfolioChart.cpp
    ../../app/models/ShareObject.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/SaleObject.cpp
    ../../app/models/BrokerageObject.cpp
    ../../app/models/DividendObject.cpp
    ../../app/models/DailyValuesObject.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/repositories/ShareRepository.cpp
    ../../app/repositories/BuyRepository.cpp
    ../../app/repositories/SaleRepository.cpp
    ../../app/repositories/BrokerageRepository.cpp
    ../../app/repositories/DividendRepository.cpp
    ../../app/repositories/DailyValuesRepository.cpp
    ../../app/repositories/ShareSplitRepository.cpp
)

target_include_directories(tst_calculationreport
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
            ${CMAKE_CURRENT_SOURCE_DIR}/../../app/core
            ${CMAKE_CURRENT_SOURCE_DIR}/../../app/forms/PortfolioChartForm
)

set_target_properties(tst_calculationreport PROPERTIES AUTOMOC ON)

# Qt6::Gui wegen QColor in PortfolioChartTypes.h (über ModelPortfolioChart),
# gleiche Begründung wie bei tst_portfoliochartform.
target_link_libraries(tst_calculationreport
    PRIVATE Qt6::Test Qt6::Gui Qt6::Sql Database
)

add_test(NAME tst_calculationreport COMMAND tst_calculationreport)

# ── CalculationBreakdown tests ─────────────────────────────────────────────────
# Gemeinsames Zeilenmodell von Berechnungsbericht und Tab "Depot- vs.
# Marktwert" (ergänzt 27.10.2026). Datenbankfrei geprüft; die Quellen sind
# dieselben wie bei tst_calculationreport, weil ein Test Teil 3 des Berichts
# gegen findings() abgleicht und ShareCalculator (Footer-Summen, roundAway())
# die Repositories einbindet.
qt_add_executable(tst_calculationbreakdown tst_calculationbreakdown.cpp
    ../../app/utils/CalculationBreakdown.h
    ../../app/utils/CalculationBreakdown.cpp
    ../../app/utils/CalculationReport.h
    ../../app/utils/CalculationReport.cpp
    ../../app/utils/SaleFifoAllocator.cpp
    ../../app/utils/ShareCalculator.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
    ../../app/utils/PortfolioSeriesCalculator.cpp
    ../../app/forms/PortfolioChartForm/ModelPortfolioChart.cpp
    ../../app/models/ShareObject.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/SaleObject.cpp
    ../../app/models/BrokerageObject.cpp
    ../../app/models/DividendObject.cpp
    ../../app/models/DailyValuesObject.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/repositories/ShareRepository.cpp
    ../../app/repositories/BuyRepository.cpp
    ../../app/repositories/SaleRepository.cpp
    ../../app/repositories/BrokerageRepository.cpp
    ../../app/repositories/DividendRepository.cpp
    ../../app/repositories/DailyValuesRepository.cpp
    ../../app/repositories/ShareSplitRepository.cpp
)

target_include_directories(tst_calculationbreakdown
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
            ${CMAKE_CURRENT_SOURCE_DIR}/../../app/core
            ${CMAKE_CURRENT_SOURCE_DIR}/../../app/forms/PortfolioChartForm
)

set_target_properties(tst_calculationbreakdown PROPERTIES AUTOMOC ON)

target_link_libraries(tst_calculationbreakdown
    PRIVATE Qt6::Test Qt6::Gui Qt6::Sql Database
)

add_test(NAME tst_calculationbreakdown COMMAND tst_calculationbreakdown)

# ── ShareUpdateRules tests ─────────────────────────────────────────────────────
# Regelmodul "Tageswert-Historie bei Bestand > 0 erzwingen" (Feature
# 06.08.2026). ShareUpdateRules.h ist header-only und ohne Zustand — das Ziel
# braucht daher nur ShareObject.cpp (wegen der Enum-Definitionen in
# ShareObject.h) und weder Qt6::Sql noch die Database-Bibliothek. Bewusst der
# schlankeste Testlauf im Projekt: die Regel wird an drei Stellen gebraucht
# (ViewShareEdit, PresenterShareEdit, MainWindow) und muss deshalb losgelöst
# von allen dreien prüfbar bleiben.
qt_add_executable(tst_shareupdaterules tst_shareupdaterules.cpp
    ../../app/models/ShareObject.cpp
)

target_include_directories(tst_shareupdaterules
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_shareupdaterules PROPERTIES AUTOMOC ON)

target_link_libraries(tst_shareupdaterules
    PRIVATE Qt6::Test
)

add_test(NAME tst_shareupdaterules COMMAND tst_shareupdaterules)

# ── ShareSplitAdjuster tests ────────────────────────────────────────────────────
# Rechenkern der Aktiensplit-Behandlung, Phase 1 (siehe ARCHITECTURE.md,
# "Offene Punkte", "Aktiensplits werden nicht behandelt"). Zustandslos und
# datenbankfrei — ShareSplitObject ist ein reines POCO, daher genügt dessen
# .cpp, ohne Repository- oder Database-Abhängigkeit (gleiche Begründung wie
# bei tst_shareupdaterules oben).
qt_add_executable(tst_sharesplitadjuster tst_sharesplitadjuster.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
)

target_include_directories(tst_sharesplitadjuster
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_sharesplitadjuster PROPERTIES AUTOMOC ON)

target_link_libraries(tst_sharesplitadjuster
    PRIVATE Qt6::Test
)

add_test(NAME tst_sharesplitadjuster COMMAND tst_sharesplitadjuster)

# ── SaleFifoAllocator tests ──────────────────────────────────────────────────────
# Split-bewusste FIFO-Verkaufszuteilung, Phase 2c der Aktiensplit-Behandlung
# (07.08.2026, siehe ARCHITECTURE.md "Offene Punkte"). Ersetzt die vormals
# dreifach duplizierte FIFO-Schleife in PresenterSaleEdit/ViewSaleEdit.
# Zustandslos und datenbankfrei, gleiche Begründung wie bei
# tst_sharesplitadjuster oben — BuyObject.cpp wird nur wegen dessen
# Konstruktor gebraucht, keine Repository- oder Database-Abhängigkeit.
qt_add_executable(tst_salefifoallocator tst_salefifoallocator.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
    ../../app/utils/SaleFifoAllocator.cpp
)

target_include_directories(tst_salefifoallocator
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_salefifoallocator PROPERTIES AUTOMOC ON)

target_link_libraries(tst_salefifoallocator
    PRIVATE Qt6::Test
)

add_test(NAME tst_salefifoallocator COMMAND tst_salefifoallocator)

# ── ShareSplitHint tests ─────────────────────────────────────────────────────────
# Formatierung der Split-Hinweise in den Editier-Dialogen, Phase 3b der
# Aktiensplit-Behandlung (09.08.2026, siehe ARCHITECTURE.md). Ausgelagert,
# weil ViewBuyEdit und ViewSaleEdit denselben Text brauchen — eine zweite
# Kopie wäre der direkte Weg zurück zu dem Problem, das Phase 2c mit der
# dreifach duplizierten FIFO-Schleife aufgeräumt hat.
#
# Zustandslos und datenbankfrei, gleiche Begründung wie bei
# tst_sharesplitadjuster oben. Qt6::Gui wird NICHT gebraucht: der Helfer
# liefert reine Strings, die Darstellung entscheiden die Views.
qt_add_executable(tst_sharesplithint tst_sharesplithint.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
    ../../app/utils/ShareSplitHint.cpp
)

target_include_directories(tst_sharesplithint
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_sharesplithint PROPERTIES AUTOMOC ON)

target_link_libraries(tst_sharesplithint
    PRIVATE Qt6::Test
)

add_test(NAME tst_sharesplithint COMMAND tst_sharesplithint)

# ── ValueFormatter tests ─────────────────────────────────────────────────────
# Zentrale Kurs-Formatierung (05.09.2026, siehe ARCHITECTURE.md,
# "Kurs-Anzeige durchgaengig mit vier Nachkommastellen"). Header-only und
# zustandslos, deshalb steht hier keine einzige .cpp aus app/ — es gibt keine.
# Braucht weder Widgets noch Qt6::Sql: QLocale/QString kommen aus Qt6::Core,
# das ueber Qt6::Test ohnehin verlinkt wird.
qt_add_executable(tst_valueformatter tst_valueformatter.cpp)

target_include_directories(tst_valueformatter
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_valueformatter PROPERTIES AUTOMOC ON)

target_link_libraries(tst_valueformatter
    PRIVATE Qt6::Test
)

add_test(NAME tst_valueformatter COMMAND tst_valueformatter)

# ── NumberParser tests ───────────────────────────────────────────────────────
# Zentrale Zahlen-Umwandlung fuer Eingabefelder (06.09.2026, siehe
# ARCHITECTURE.md, "Zahlenfelder verlieren Werte ab 1.000 beim Zuruecklesen").
# Header-only und zustandslos, deshalb keine .cpp aus app/ im Ziel.
qt_add_executable(tst_numberparser tst_numberparser.cpp)

target_include_directories(tst_numberparser
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_numberparser PROPERTIES AUTOMOC ON)

target_link_libraries(tst_numberparser
    PRIVATE Qt6::Test
)

add_test(NAME tst_numberparser COMMAND tst_numberparser)

# ── BrokerageAssignment tests ─────────────────────────────────────────────────
# Zentrale Regel, welcher Kosteneintrag wozu gehört (Refactor v1.42.3,
# 30.12.2026, siehe ARCHITECTURE.md, "Zuordnung der Kosteneinträge").
# Header-only; die Tests bauen echte BrokerageObject-Instanzen, daher nur
# deren .cpp im Ziel, keine Datenbank.
qt_add_executable(tst_brokerageassignment tst_brokerageassignment.cpp
    ../../app/models/BrokerageObject.cpp
)

target_include_directories(tst_brokerageassignment
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_brokerageassignment PROPERTIES AUTOMOC ON)

target_link_libraries(tst_brokerageassignment
    PRIVATE Qt6::Test
)

add_test(NAME tst_brokerageassignment COMMAND tst_brokerageassignment)

# ── ShareApiUrl tests ────────────────────────────────────────────────────────
# URL-Bau fuer Kurs und Tageswerte (Refactor v1.33.1, 12.12.2026, siehe
# ARCHITECTURE.md, "URL-Bau fuer Kurs und Tageswerte (ShareApiUrl)"). Die
# Tests zu buildDailyValuesUrl() standen vorher in tst_mainwindow.
# Header-only; aus models/ShareObject.h werden nur die Aufzaehlung
# ShareParsingType und die inline-Zugriffe gebraucht (seit v1.34.0 auch
# Kuerzel/Zusatz fuer die zentralen URL-Vorlagen). Seit v1.35.0 liest
# effectiveTemplate() abweichende Vorlagen aus der settings.ini, deshalb
# AppSettings.cpp im Ziel (Qt6::Gui nur fuer QColor in AppSettings); die
# Tests lenken den Singleton auf eine INI im QTemporaryDir.
qt_add_executable(tst_shareapiurl tst_shareapiurl.cpp
    ../../app/config/AppSettings.cpp
)

target_include_directories(tst_shareapiurl
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_shareapiurl PROPERTIES AUTOMOC ON)

target_link_libraries(tst_shareapiurl
    PRIVATE Qt6::Test Qt6::Core Qt6::Gui
)

add_test(NAME tst_shareapiurl COMMAND tst_shareapiurl)

# ── SplitPriceJumpDetector tests ─────────────────────────────────────────────────
# Heuristik fuer den "Pruefen"-Knopf im Split-Dialog (13.08.2026, siehe
# ARCHITECTURE.md, "Split-Verhaeltnis: Notation der Bankmitteilungen"):
# vergleicht die gespeicherte Kurshistorie um den Ex-Tag eines Splits mit dem
# erwarteten Umrechnungsfaktor und schlaegt vor, ob
# ShareSplitObject::pricesAdjusted() gesetzt werden sollte.
#
# Zustandslos und datenbankfrei, gleiche Begruendung wie bei
# tst_sharesplitadjuster oben. DailyValuesObject.cpp wird nur wegen dessen
# Konstruktor gebraucht (reines POCO, keine QtSql-Includes) — anders als
# tst_sharecalculator/tst_portfolioseriescalculator braucht dieses Ziel daher
# weder Qt6::Sql noch die Database-Bibliothek.
qt_add_executable(tst_splitpricejumpdetector tst_splitpricejumpdetector.cpp
    ../../app/models/DailyValuesObject.cpp
    ../../app/utils/SplitPriceJumpDetector.cpp
)

target_include_directories(tst_splitpricejumpdetector
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_splitpricejumpdetector PROPERTIES AUTOMOC ON)

target_link_libraries(tst_splitpricejumpdetector
    PRIVATE Qt6::Test
)

add_test(NAME tst_splitpricejumpdetector COMMAND tst_splitpricejumpdetector)

# ── SplitAudit tests ───────────────────────────────────────────────────
# Phase 4 der Aktiensplit-Behandlung (siehe ARCHITECTURE.md, "Offene Punkte",
# "Aktiensplits werden nicht behandelt"): "Automatische Nachprüfung des
# prices_adjusted-Zustands nach jedem Tageswert-Abruf (Kurssprung um den
# Splittag vergleichen) + Startmeldung bei Widerspruch, analog
# warnAboutSharesWithoutDailyValues()". SplitAudit vergleicht dafür
# je Split das gespeicherte ShareSplitObject::pricesAdjusted() mit dem
# Ergebnis von SplitPriceJumpDetector::detect() und meldet Widersprüche —
# schreibt selbst nichts in die Datenbank.
#
# Umbenannt von SplitAdjustmentAudit am 22.08.2026 (Punkt 4 der
# Split-Plausibilitätsprüfung): die Klasse prüft seither auch Verhältnisse,
# der alte Name traf nicht mehr zu. Daher kommen SplitRatioChecker und dessen
# Model-Abhängigkeiten (BuyObject/SaleObject) sowie ShareSplitAdjuster dazu.
#
# Zustandslos und datenbankfrei, gleiche Begründung wie bei
# tst_splitpricejumpdetector oben.
qt_add_executable(tst_splitaudit tst_splitaudit.cpp
    ../../app/models/DailyValuesObject.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/SaleObject.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
    ../../app/utils/SplitPriceJumpDetector.cpp
    ../../app/utils/SplitRatioChecker.cpp
    ../../app/utils/SplitAudit.cpp
)

target_include_directories(tst_splitaudit
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_splitaudit PROPERTIES AUTOMOC ON)

target_link_libraries(tst_splitaudit
    PRIVATE Qt6::Test
)

add_test(NAME tst_splitaudit COMMAND tst_splitaudit)

# ── SplitRatioChecker tests ──────────────────────────────────────────────────────
# Punkt 1 der Split-Plausibilitätsprüfung (22.08.2026, siehe ARCHITECTURE.md,
# "Plausibilitätsprüfung des Split-Verhältnisses"): deutet eine bereits von
# SaleFifoAllocator::isSaleVolumeCovered() festgestellte Mengen-Unterdeckung
# als möglichen Fehler im Split-Verhältnis und rechnet zurück, welches
# Verhältnis die Rechnung aufgehen liesse.
#
# Seit 22.08.2026 zusätzlich checkAgainstHistory() (Punkt 2): der Split-Dialog
# kennt keinen einzelnen Verkauf, sondern nur die gesamte Historie — daher
# kommt SaleObject.cpp hinzu.
#
# Zustandslos und datenbankfrei, gleiche Begründung wie bei
# tst_sharesplitadjuster oben. BuyObject.cpp/SaleObject.cpp werden nur wegen
# deren Konstruktoren gebraucht — wie bei tst_salefifoallocator, mit dem
# dieses Ziel den Eingabe-Zuschnitt (Belege + Splits) teilt.
qt_add_executable(tst_splitratiochecker tst_splitratiochecker.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/SaleObject.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
    ../../app/utils/SplitRatioChecker.cpp
)

target_include_directories(tst_splitratiochecker
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_splitratiochecker PROPERTIES AUTOMOC ON)

target_link_libraries(tst_splitratiochecker
    PRIVATE Qt6::Test
)

add_test(NAME tst_splitratiochecker COMMAND tst_splitratiochecker)

# ── DividendVolumeChecker tests ──────────────────────────────────────────────────
# Phase 3 der Ex-Tag-Behandlung bei Dividenden (21.08.2026, siehe
# ARCHITECTURE.md, "Plausibilitätsprüfung der Dividenden-Stückzahl"): prüft die
# im Dividenden-Dialog eingetragene Stückzahl gegen den Bestand des gewählten
# Depots am Ex-Tag. Rechnet über ShareSplitAdjuster auf die heutige Skala und
# zurück auf die Beleg-Skala des Ex-Tags — ein direktes Aufsummieren von Belegen
# unterschiedlicher Datumsstände wäre bei einem Split dazwischen genau um den
# Split-Faktor falsch (derselbe Fallstrick wie in SaleFifoAllocator).
#
# Zustandslos und datenbankfrei, gleiche Begründung wie bei
# tst_sharesplitadjuster oben. BuyObject.cpp/SaleObject.cpp werden nur wegen
# deren Konstruktoren gebraucht (reine POCOs), daher weder Qt6::Sql noch die
# Database-Bibliothek.
qt_add_executable(tst_dividendvolumechecker tst_dividendvolumechecker.cpp
    ../../app/models/BuyObject.cpp
    ../../app/models/SaleObject.cpp
    ../../app/models/ShareSplitObject.cpp
    ../../app/utils/ShareSplitAdjuster.cpp
    ../../app/utils/DividendVolumeChecker.cpp
)

target_include_directories(tst_dividendvolumechecker
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_dividendvolumechecker PROPERTIES AUTOMOC ON)

target_link_libraries(tst_dividendvolumechecker
    PRIVATE Qt6::Test
)

add_test(NAME tst_dividendvolumechecker COMMAND tst_dividendvolumechecker)

# ── DocumentFieldValue ────────────────────────────────────────────────────────
# Umwandlung der Rohwerte aus Documents.xml in Widget-taugliche Werte
# (22.08.2026, siehe ARCHITECTURE.md, "Rohwerte aus Belegen: eine Regel je
# Zieltyp"). Anlass waren zwei Feldfälle: die Ordernummer "670835/66.00" wurde
# zu "670835/66,00", und der DKB-Verkaufsbeleg liefert Datum und Uhrzeit in
# EINEM Fang ("Schlusstag/-Zeit 27.02.2020 19:16:37"), woran die Datumsübernahme
# scheiterte — im Formular blieb still das heutige Datum stehen.
#
# DocumentFieldValue.h ist header-only (wie ShareUpdateRules.h): reine
# Funktionen, kein Zustand, kein Qt-Objekt. Deshalb steht hier keine .cpp und
# im Ziel nur Qt6::Test — der schlankeste Testlauf neben tst_shareupdaterules.
qt_add_executable(tst_documentfieldvalue tst_documentfieldvalue.cpp)

target_include_directories(tst_documentfieldvalue
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_documentfieldvalue PROPERTIES AUTOMOC ON)

target_link_libraries(tst_documentfieldvalue
    PRIVATE Qt6::Test
)

add_test(NAME tst_documentfieldvalue COMMAND tst_documentfieldvalue)

# ── ChartPointSearch ──────────────────────────────────────────────────────────
# Gemeinsame Naechster-Datenpunkt-Suche fuer die Chart-Tooltips (19.09.2026,
# siehe ARCHITECTURE.md, "Naechster-Datenpunkt-Suche liegt in beiden Charts
# doppelt vor" unter "Erledigt / Archiv"). Fuehrt die bis dahin getrennten
# Umsetzungen aus ViewChart und ViewPortfolioChart zusammen. Header-only und
# zustandslos, deshalb keine .cpp aus app/ im Ziel.
qt_add_executable(tst_chartpointsearch tst_chartpointsearch.cpp)

target_include_directories(tst_chartpointsearch
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

set_target_properties(tst_chartpointsearch PROPERTIES AUTOMOC ON)

target_link_libraries(tst_chartpointsearch
    PRIVATE Qt6::Test
)

add_test(NAME tst_chartpointsearch COMMAND tst_chartpointsearch)

# ── IsinValidator tests ─────────────────────────────────────────────────────────
# Format und Prüfziffer der ISIN (v1.36.1). Header-only, nur Qt6::Test.
qt_add_executable(tst_isinvalidator tst_isinvalidator.cpp)

target_include_directories(tst_isinvalidator
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_isinvalidator
    PRIVATE Qt6::Test
)

set_target_properties(tst_isinvalidator PROPERTIES AUTOMOC ON)

add_test(NAME tst_isinvalidator COMMAND tst_isinvalidator)

# ── TickerCatalog tests ─────────────────────────────────────────────────────────
# Reihenfolge der Ticker-Liste, Kürzel-Prüfung, Vorschlag und EODHD-
# Kontingentzeile (v1.36.1), siehe ARCHITECTURE.md, "Ticker-Liste je ISIN
# (EODHD)". Reine Logik ohne Datenbank.
qt_add_executable(tst_tickercatalog tst_tickercatalog.cpp
    ../../app/utils/TickerCatalog.cpp
)

target_include_directories(tst_tickercatalog
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_tickercatalog
    PRIVATE Qt6::Test
)

set_target_properties(tst_tickercatalog PROPERTIES AUTOMOC ON)

add_test(NAME tst_tickercatalog COMMAND tst_tickercatalog)

# ── EodhdUserStatusQuery tests ──────────────────────────────────────────────────
# EODHD-Nutzerstatus /api/user (v1.37.0) über das Fake-Netz aus tests/parser.
# Ohne Datenbank.
qt_add_executable(tst_eodhduserstatusquery tst_eodhduserstatusquery.cpp
    ../../app/utils/EodhdUserStatusQuery.cpp
    ../parser/FakeNetworkAccessManager.h
    ../parser/FakeNetworkAccessManager.cpp
)

target_include_directories(tst_eodhduserstatusquery
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
            ${CMAKE_CURRENT_SOURCE_DIR}/../../libs/parser/src
)

target_link_libraries(tst_eodhduserstatusquery
    PRIVATE Qt6::Test Qt6::Network Parser
)

set_target_properties(tst_eodhduserstatusquery PROPERTIES AUTOMOC ON)

add_test(NAME tst_eodhduserstatusquery COMMAND tst_eodhduserstatusquery)

# ── TickerListUpdater tests ─────────────────────────────────────────────────────
# Lauf der EODHD-Ticker-Suche über mehrere ISINs (v1.37.0): Fake-Netz aus
# tests/parser und In-Memory-Datenbank wie die Repository-Tests. Siehe
# ARCHITECTURE.md, "Ticker-Liste je ISIN (EODHD)".
qt_add_executable(tst_tickerlistupdater tst_tickerlistupdater.cpp
    ../../app/utils/TickerListUpdater.cpp
    ../../app/repositories/ShareTickerRepository.cpp
    ../parser/FakeNetworkAccessManager.h
    ../parser/FakeNetworkAccessManager.cpp
)

target_include_directories(tst_tickerlistupdater
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
            ${CMAKE_CURRENT_SOURCE_DIR}/../../libs/parser/src
)

target_link_libraries(tst_tickerlistupdater
    PRIVATE Qt6::Test Qt6::Network Qt6::Sql Database Parser
)

set_target_properties(tst_tickerlistupdater PROPERTIES AUTOMOC ON)

add_test(NAME tst_tickerlistupdater COMMAND tst_tickerlistupdater)

# ── ExchangeCatalog / EodhdExchangeListQuery tests ──────────────────────────────
# EODHD-Börsenliste (v1.39.0): Datei eodhd-exchanges.json, Börsennamen und
# Tooltip der Ticker, Abruf über das Fake-Netz aus tests/parser. AppSettings
# nur wegen des Standardpfads neben der settings.ini (Tests setzen ihn selbst).
qt_add_executable(tst_exchangecatalog tst_exchangecatalog.cpp
    ../../app/utils/ExchangeCatalog.cpp
    ../../app/utils/EodhdExchangeListQuery.cpp
    ../../app/config/AppSettings.cpp
    ../parser/FakeNetworkAccessManager.h
    ../parser/FakeNetworkAccessManager.cpp
)

target_include_directories(tst_exchangecatalog
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
            ${CMAKE_CURRENT_SOURCE_DIR}/../../libs/parser/src
)

target_link_libraries(tst_exchangecatalog
    PRIVATE Qt6::Test Qt6::Core Qt6::Gui Qt6::Network Parser
)

set_target_properties(tst_exchangecatalog PROPERTIES AUTOMOC ON)

add_test(NAME tst_exchangecatalog COMMAND tst_exchangecatalog)

# ── CurrencyConverter tests ─────────────────────────────────────────────────────
# Tageswerte in Fremdwährung nach EUR (v1.41.3), siehe ARCHITECTURE.md,
# "Tageswerte in Fremdwährung". Header-only; DailyValuesObject.cpp nur wegen
# des Konstruktors der Tageswerte. Testdaten sind echte EURUSD-Kurse aus
# Nessies Testabruf vom 18.12.2026.
qt_add_executable(tst_currencyconverter tst_currencyconverter.cpp
    ../../app/models/DailyValuesObject.cpp
)

target_include_directories(tst_currencyconverter
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../app
)

target_link_libraries(tst_currencyconverter
    PRIVATE Qt6::Test
)

set_target_properties(tst_currencyconverter PROPERTIES AUTOMOC ON)

add_test(NAME tst_currencyconverter COMMAND tst_currencyconverter)
