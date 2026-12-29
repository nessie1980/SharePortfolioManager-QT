// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "MainWindow.h"
#include "../../config/AppSettings.h"
#include "../../config/WebSitesConfig.h"
#include "../../config/DocumentsConfig.h"
#include "../../core/Database.h"
#include "../LoggerSettingsForm/LoggerSettingsForm.h"
#include "../SoundSettingsForm/SoundSettingsForm.h"
#include "../BackupSettingsForm/BackupSettingsForm.h"
#include "../DocumentsSettingsForm/DocumentsSettingsForm.h"
#include "../TraySettingsForm/TraySettingsForm.h"
#include "../ShareDetailsForm/ViewShareDetails.h"
#include "../ChartForm/ChartPopup.h"
#include "../AboutForm/AboutForm.h"
#include "../../utils/PdfTextExtractor.h"
#include "../../utils/ValueFormatter.h"

#include "../ApiSettingsForm/ApiSettingsForm.h"
#include "../ApiSettingsForm/TickerListPanel.h"
#include "../../repositories/ShareRepository.h"
#include "../../repositories/DailyValuesRepository.h"
#include "../../repositories/ShareSplitRepository.h"
#include "../../repositories/ShareTickerRepository.h"
#include "../../repositories/FxRateRepository.h"
#include "../../utils/CurrencyConverter.h"
#include "../../utils/DailyValuesCurrency.h"
#include "../../utils/FxRateQuery.h"
#include "../../utils/EodhdUserStatusQuery.h"
#include "../../utils/EodhdExchangeListQuery.h"
#include "../../utils/ExchangeCatalog.h"
#include "../../utils/TickerCatalog.h"
#include "../../utils/TickerListUpdater.h"
#include "../../repositories/BuyRepository.h"
#include "../../repositories/SaleRepository.h"
#include "../../models/ShareObject.h"
#include "../../utils/ShareCalculator.h"
#include "../../utils/CalculationReport.h"
#include "../../utils/DocumentClassifier.h"
#include "../../utils/ShareSplitHint.h"
#include "../../utils/ShareApiSource.h"
#include "../../utils/ShareApiUrl.h"
#include "../../IconProvider.h"
#include "../../widgets/GridStyle.h"

// ── Direkte Dokumentenerfassung (Drag+Drop, Feature 27.07.2026) ───────────────
// Full presenter headers (not just the forward-declared View headers) are
// needed here because openCaptureDialog() calls a method directly on the
// presenter returned by each dialog's presenter() accessor.
#include "../BuysForm/ViewBuyEdit.h"
#include "../BuysForm/PresenterBuyEdit.h"
#include "../SalesForm/ViewSaleEdit.h"
#include "../SalesForm/PresenterSaleEdit.h"
#include "../DividendForm/ViewDividendEdit.h"
#include "../DividendForm/PresenterDividendEdit.h"
#include "../ShareAddForm/PresenterShareAdd.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMenuBar>
#include <QStatusBar>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSizePolicy>
#include <QFileDialog>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QDateTime>
#include <QSoundEffect>
#include <QUrl>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QStandardPaths>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <algorithm>
#include <utility>
#include "../OwnMessageBoxForm/OwnMessageBox.h"
#include "../BackupProgressForm/BackupProgressDialog.h"
#include <QTime>
#include <QLocale>
#include <QTextCursor>
#include <QDebug>
#include "../../../libs/parser/src/Parser.h"
#include "../../../libs/parser/src/DataTypes.h"

namespace {

/**
 * @brief Vorzeichenbehaftete Kursdifferenz je Aktie, vier Nachkommastellen.
 *
 * Gegenstueck zu MainWindow::formatSignedMoney(), aber auf der Kurs-Skala
 * (05.09.2026). Die Vortagsdifferenz ist die Differenz zweier Kurse und steht
 * im Tooltip als Faktor in der Gleichung "Anteile mal Kurswert-Entw. ergibt
 * Gesamtaenderung" — mit zwei Stellen ging die Rechnung von Auge nicht auf.
 *
 * Kein "+" bei exakt 0, gleiche Regel wie bei formatSignedMoney().
 */
QString formatSignedPrice(double value)
{
    return (value > 0.0 ? QStringLiteral("+") : QString())
         + ValueFormatter::formatPrice(value) + QStringLiteral(" €");
}

} // namespace

// ── setStartupDialogsEnabled ──────────────────────────────────────────────────

bool MainWindow::s_startupDialogsEnabled = false;
bool MainWindow::s_eodhdStatusQueryEnabled = false;

void MainWindow::setStartupDialogsEnabled(bool enabled)
{
    s_startupDialogsEnabled = enabled;
}

void MainWindow::setEodhdStatusQueryEnabled(bool enabled)
{
    s_eodhdStatusQueryEnabled = enabled;
}

// ── Constructor ───────────────────────────────────────────────────────────────

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    // Modale Start-Meldungen sind seit dem 04.09.2026 per Vorgabe AUS; die
    // Anwendung schaltet sie in main.cpp frei. Der Test-Konstruktor unten
    // laesst sie unangetastet auf false. Siehe setStartupDialogsEnabled().
    m_showStartupWarnings = s_startupDialogsEnabled;

    initialize();
}

// Test-only constructor (07.07.2026): injects a QNetworkAccessManager into
// both internal Parser instances so tests can exercise the real refresh flow
// against a ParserTestUtils::FakeNetworkAccessManager instead of a real
// network — see tests/parser/FakeNetworkAccessManager.h. The member
// initializer list is the only difference from the constructor above; the
// rest of construction is identical and shared via initialize().
MainWindow::MainWindow(QNetworkAccessManager* networkManagerForTesting, QWidget* parent)
    : QMainWindow(parent)
    , m_parserMarketValues(networkManagerForTesting)
    , m_parserDailyValues(networkManagerForTesting)
{
    Q_ASSERT_X(networkManagerForTesting, "MainWindow",
              "Test-only constructor requires a non-null QNetworkAccessManager "
              "(e.g. a ParserTestUtils::FakeNetworkAccessManager). Use the "
              "MainWindow(QWidget*) constructor in production code.");

    // 06.08.2026: Zweiter Unterschied zum Produktivkonstruktor. Modale
    // Start-Meldungen bleiben hier aus, siehe m_showStartupWarnings.
    //
    // Seit dem 04.09.2026 ist das ohnehin die Vorgabe — die Zuweisung bleibt
    // trotzdem stehen: dieser Konstruktor soll still sein, egal was ein
    // Testziel sonst noch ueber setStartupDialogsEnabled() schaltet.
    m_showStartupWarnings = false;

    // v1.37.0: dieselbe Test-Naht auch für die EODHD-Statusabfrage, die
    // initialize() anlegt. Im Rumpf statt in der Initialisierungsliste, weil
    // der Member im Header vor den Parsern steht.
    m_networkManagerForTesting = networkManagerForTesting;

    initialize();
}

// ── initialize ────────────────────────────────────────────────────────────────
//
// Shared construction body for both constructors above. Extracted 07.07.2026
// so the test-only constructor doesn't have to duplicate it — the only thing
// that differs between the two constructors is which Parser constructor
// m_parserMarketValues/m_parserDailyValues are built with, which is decided
// in each constructor's member initializer list, before this method runs.
// No behavioral change versus the previous single-constructor version.
void MainWindow::initialize()
{
    setWindowTitle(baseWindowTitle());
    setMinimumSize(900, 600);

    // Activate the configured icon set (default for now)
    IconProvider::setIconSet(QStringLiteral("default"));

    setupActions();
    setupMenuBar();
    setupToolBar();
    setupCentralWidget();
    setupStatusBar();
    restoreWindowGeometry();
    setupTrayIcon();

    // EODHD-Statusabfrage (v1.37.0): gleicher QNetworkAccessManager wie die
    // Parser, damit Tests sie über das Fake-Netz führen können.
    m_eodhdStatusQuery = m_networkManagerForTesting
        ? new EodhdUserStatusQuery(m_networkManagerForTesting, this)
        : new EodhdUserStatusQuery(this);
    connect(m_eodhdStatusQuery, &EodhdUserStatusQuery::finished,
            this, &MainWindow::onEodhdStatusQueried);

    // Devisenkurse für Tageswerte in Fremdwährung (v1.42.0), gleiche Test-Naht.
    m_fxRateQuery = m_networkManagerForTesting
        ? new FxRateQuery(m_networkManagerForTesting, this)
        : new FxRateQuery(this);
    connect(m_fxRateQuery, &FxRateQuery::finished, this, &MainWindow::onFxRatesFetched);

    // Börsenliste (v1.39.0), gleiche Test-Naht.
    m_exchangeListQuery = m_networkManagerForTesting
        ? new EodhdExchangeListQuery(m_networkManagerForTesting, this)
        : new EodhdExchangeListQuery(this);
    connect(m_exchangeListQuery, &EodhdExchangeListQuery::finished, this,
            [this](bool ok, int count, const QString& error) {
        addStatusMessage(EodhdExchangeListQuery::describe(ok, count, error),
                         ok ? MessageType::Info : MessageType::Warning);
        queryEodhdStatus();
    });

    // Show startup info in status message area
    addStatusMessage(tr("Anwendung gestartet."), MessageType::Info);

    // Load and validate all configuration files
    // If any fail, all controls are disabled except Quit
    if (!checkAndLoadConfigurations())
        return;

    const QString portfolioPath = AppSettings::instance().portfolioPath();
    if (portfolioPath.isEmpty()) {
        // No portfolio configured yet — normal first start
        addStatusMessage(tr("Kein Portfolio konfiguriert. Bitte legen Sie ein neues Portfolio an oder öffnen Sie ein vorhandenes."),
                         MessageType::Warning);
        updateStatusBarPortfolio(QString());
    } else if (!QFileInfo::exists(portfolioPath)) {
        // Configured portfolio file no longer exists — do NOT create a new one
        addStatusMessage(tr("Portfolio nicht gefunden: %1").arg(portfolioPath),
                         MessageType::FatalError);
        addStatusMessage(tr("Bitte legen Sie ein neues Portfolio an oder öffnen Sie ein vorhandenes."),
                         MessageType::Warning);
        // Clear the invalid path from settings
        AppSettings::instance().setPortfolioPath(QString());
        updateStatusBarPortfolio(QString());
    } else {
        // Portfolio loaded successfully by AppStartup — create backup first
        createBackup(portfolioPath);
        addStatusMessage(tr("Portfolio geladen: %1").arg(portfolioPath),
                         MessageType::Success);
        updateStatusBarPortfolio(portfolioPath);
        populatePortfolioTables();

        // Depotnummern im alten Format (18.09.2026): Database::open() hat
        // bereits in AppStartup umgestellt, hier wird nur noch berichtet.
        // Vor den übrigen Start-Hinweisen, damit dieser Dialog als erster
        // erscheint — er erklärt eine Änderung an den Daten selbst.
        reportDepotNumberMigration();

        // Auffällige Splits: Bereinigungs-Zustand und Verhältnis (siehe
        // ARCHITECTURE.md, "Plausibilitätsprüfung des Split-Verhältnisses").
        // Bewusst ein eigener Durchlauf statt Teil von
        // populatePortfolioTables() — siehe populateSplitAuditWarnings().
        populateSplitAuditWarnings();

        // Hinweis auf Aktien ohne Tageswert-Historie (06.08.2026). Verzögert
        // per singleShot(0), damit das Hauptfenster erst fertig gezeichnet
        // ist — sonst erscheint der modale Dialog vor einem noch leeren
        // Fenster und der Nutzer sieht seinen Kontext nicht (dieselbe
        // Begründung wie beim Tray-Start weiter unten).
        if (m_showStartupWarnings) {
            QTimer::singleShot(0, this, [this]() {
                warnAboutSharesWithoutDailyValues();
                warnAboutSplitAuditFindings();
            });
        }

        // Ticker-Liste (v1.37.0): ISIN fehlt, offene Suchen, Ticker weg.
        // Der Dialog dazu wartet ggf. auf das Kontingent, siehe
        // checkTickerListAtStartup().
        checkTickerListAtStartup();
    }

    // Kein Root-Verzeichnis für Dokumente konfiguriert: Dialog wird angeboten
    // (nicht zwingend), egal welcher der drei Zweige oben gelaufen ist.
    // Muss nach dem Öffnen der Portfolio-DB laufen, damit DocumentRootMigrator
    // vorhandene Dokumentpfade auswerten kann (siehe ARCHITECTURE.md).
    ensureDocumentsRootConfigured();

    // EODHD-Kontingent ins Status-Log (v1.37.0): nur der Schlüssel zählt,
    // nicht ob ein Portfolio offen ist oder eine Aktie EODHD nutzt
    // (Nessies Vorgabe 15.12.2026).
    queryEodhdStatus();

    // Börsenliste fehlt (v1.39.0): bei jedem Start fragen.
    checkExchangeListAtStartup();
}

// ── setupActions ──────────────────────────────────────────────────────────────

void MainWindow::setupActions()
{
    // ── File ──────────────────────────────────────────────────────────────
    m_actionNew = new QAction(IconProvider::icon(IconProvider::MenuFileAdd),
                              tr("&Neu"), this);
    m_actionNew->setShortcut(QKeySequence::New);
    m_actionNew->setStatusTip(tr("Neues Portfolio erstellen"));
    connect(m_actionNew, &QAction::triggered, this, &MainWindow::onNewPortfolio);

    m_actionOpen = new QAction(IconProvider::icon(IconProvider::MenuFolderOpen),
                               tr("&Öffnen..."), this);
    m_actionOpen->setShortcut(QKeySequence::Open);
    m_actionOpen->setStatusTip(tr("Vorhandenes Portfolio öffnen"));
    connect(m_actionOpen, &QAction::triggered, this, &MainWindow::onOpenPortfolio);

    m_actionSaveAs = new QAction(IconProvider::icon(IconProvider::ButtonSaveAs),
                                 tr("Speichern &unter..."), this);
    m_actionSaveAs->setShortcut(QKeySequence::SaveAs);
    m_actionSaveAs->setStatusTip(tr("Portfolio unter neuem Namen speichern"));
    connect(m_actionSaveAs, &QAction::triggered, this, &MainWindow::onSaveAsPortfolio);

    m_actionQuit = new QAction(IconProvider::icon(IconProvider::ButtonExit),
                               tr("&Beenden"), this);
    m_actionQuit->setShortcut(QKeySequence::Quit);
    m_actionQuit->setStatusTip(tr("Anwendung beenden"));
    connect(m_actionQuit, &QAction::triggered, qApp, &QApplication::quit);

    // ── Share ─────────────────────────────────────────────────────────────
    m_actionAdd = new QAction(IconProvider::icon(IconProvider::ButtonAdd),
                              tr("&Hinzufügen"), this);
    m_actionAdd->setStatusTip(tr("Neue Aktie hinzufügen"));
    m_actionAdd->setEnabled(false);
    connect(m_actionAdd, &QAction::triggered, this, &MainWindow::onAddShare);

    m_actionEdit = new QAction(IconProvider::icon(IconProvider::ButtonEdit),
                               tr("&Editieren"), this);
    m_actionEdit->setStatusTip(tr("Ausgewählte Aktie bearbeiten"));
    m_actionEdit->setEnabled(false);
    connect(m_actionEdit, &QAction::triggered, this, &MainWindow::onEditShare);

    m_actionDelete = new QAction(IconProvider::icon(IconProvider::ButtonDelete),
                                 tr("En&tfernen"), this);
    m_actionDelete->setStatusTip(tr("Ausgewählte Aktie entfernen"));
    m_actionDelete->setEnabled(false);
    connect(m_actionDelete, &QAction::triggered, this, &MainWindow::onDeleteShare);

    m_actionRefresh = new QAction(IconProvider::icon(IconProvider::ButtonUpdate),
                                  tr("&Aktualisieren"), this);
    m_actionRefresh->setStatusTip(tr("Kurs der ausgewählten Aktie aktualisieren"));
    m_actionRefresh->setEnabled(false);
    connect(m_actionRefresh, &QAction::triggered, this, &MainWindow::onRefreshShare);

    m_actionRefreshAll = new QAction(IconProvider::icon(IconProvider::ButtonUpdateAll),
                                     tr("Alle &aktualisieren"), this);
    m_actionRefreshAll->setStatusTip(tr("Kurse aller Aktien aktualisieren"));
    m_actionRefreshAll->setEnabled(false);
    connect(m_actionRefreshAll, &QAction::triggered, this, &MainWindow::onRefreshAll);

    // ── Parser setup ──────────────────────────────────────────────────────
    connect(&m_parserMarketValues, &ParserLib::Parser::parserUpdated,
            this, &MainWindow::onMarketValuesUpdated);
    connect(&m_parserDailyValues, &ParserLib::Parser::parserUpdated,
            this, &MainWindow::onDailyValuesUpdated);

    // ── Settings ──────────────────────────────────────────────────────────
    m_actionLanguage = new QAction(IconProvider::icon(IconProvider::MenuFlagGerman),
                                   tr("&Sprache..."), this);
    m_actionLogger   = new QAction(IconProvider::icon(IconProvider::MenuEventLog),
                                   tr("&Logger..."), this);
    connect(m_actionLogger, &QAction::triggered, this, [this]() {
        LoggerSettingsForm dialog(this);
        dialog.exec();
    });
    m_actionSound    = new QAction(IconProvider::icon(IconProvider::MenuSound),
                                   tr("S&ound..."), this);
    connect(m_actionSound, &QAction::triggered, this, [this]() {
        SoundSettingsForm dialog(this);
        dialog.exec();
    });
    m_actionBackup   = new QAction(IconProvider::icon(IconProvider::MenuSettings),
                                   tr("&Backup..."), this);
    connect(m_actionBackup, &QAction::triggered, this, [this]() {
        BackupSettingsForm dialog(this);
        dialog.exec();
    });
    m_actionDocuments = new QAction(IconProvider::icon(IconProvider::MenuFolderOpen),
                                    tr("&Dokumente..."), this);
    connect(m_actionDocuments, &QAction::triggered, this, [this]() {
        DocumentsSettingsForm dialog(this);
        dialog.exec();
    });

    // Feature 03.08.2026 ("Minimieren wahlweise in Taskleiste oder Tray"):
    // wiederverwendet IconProvider::ShowWindow, siehe ARCHITECTURE.md.
    m_actionTraySettings = new QAction(IconProvider::icon(IconProvider::ShowWindow),
                                       tr("&Tray..."), this);
    connect(m_actionTraySettings, &QAction::triggered, this, [this]() {
        TraySettingsForm dialog(this);
        dialog.exec();
    });

    // ── API Settings ──────────────────────────────────────────────────────
    // v1.35.0: ein Eintrag je Quelle (Menü Variante 2, Nessies Entscheidung
    // 12.12.2026); jeder öffnet den Dialog "API-Einstellungen" direkt auf
    // dem Reiter dieser Quelle — Schlüssel und URL-Vorlagen an einer Stelle.
    m_actionApiKeyYahoo = new QAction(IconProvider::icon(IconProvider::MenuKey),
                                      tr("&Yahoo Finance..."), this);
    connect(m_actionApiKeyYahoo, &QAction::triggered, this,
            [this]() { openApiSettings(ShareParsingType::ApiYahoo); });

    m_actionApiKeyEodhd = new QAction(IconProvider::icon(IconProvider::MenuKey),
                                      tr("&EODHD..."), this);
    connect(m_actionApiKeyEodhd, &QAction::triggered, this,
            [this]() { openApiSettings(ShareParsingType::ApiEodhd); });

    // ── Help ──────────────────────────────────────────────────────────────
    m_actionAbout = new QAction(IconProvider::icon(IconProvider::MenuAbout),
                                tr("&Über..."), this);
    connect(m_actionAbout, &QAction::triggered, this, [this]() {
        AboutForm dialog(this);
        dialog.exec();
    });

    // Berechnungsbericht (ergänzt 23.10.2026). Nur bei "Debug/ShowDiagnostics"
    // sichtbar, gelesen einmalig beim Start wie der Diagnose-Knopf der Charts;
    // eine Änderung in der INI greift nach einem Neustart.
    m_actionCalculationReport = new QAction(tr("&Berechnungsbericht speichern..."), this);
    m_actionCalculationReport->setObjectName(QStringLiteral("actionCalculationReport"));
    m_actionCalculationReport->setVisible(AppSettings::instance().showDiagnostics());
    connect(m_actionCalculationReport, &QAction::triggered,
            this, &MainWindow::onSaveCalculationReport);
}

// ── setupMenuBar ──────────────────────────────────────────────────────────────

void MainWindow::setupMenuBar()
{
    QMenu* fileMenu = menuBar()->addMenu(tr("&Datei"));
    fileMenu->addAction(m_actionNew);
    fileMenu->addAction(m_actionOpen);
    fileMenu->addAction(m_actionSaveAs);
    fileMenu->addSeparator();
    fileMenu->addAction(m_actionQuit);

    QMenu* settingsMenu = menuBar()->addMenu(tr("&Einstellungen"));
    settingsMenu->addAction(m_actionLanguage);
    settingsMenu->addSeparator();
    settingsMenu->addAction(m_actionLogger);
    settingsMenu->addAction(m_actionSound);
    settingsMenu->addAction(m_actionBackup);
    settingsMenu->addAction(m_actionDocuments);
    settingsMenu->addAction(m_actionTraySettings);

    QMenu* apiMenu = menuBar()->addMenu(tr("&API-Einstellung"));
    apiMenu->addAction(m_actionApiKeyYahoo);
    apiMenu->addAction(m_actionApiKeyEodhd);

    QMenu* helpMenu = menuBar()->addMenu(tr("&Hilfe"));
    helpMenu->addAction(m_actionCalculationReport);
    // Bei ausgeblendetem Bericht blendet QMenu den dann führenden Trenner
    // selbst aus (separatorsCollapsible, Standard true).
    helpMenu->addSeparator();
    helpMenu->addAction(m_actionAbout);
}

// ── setupToolBar ──────────────────────────────────────────────────────────────

void MainWindow::setupToolBar()
{
    m_toolBar = addToolBar(tr("Hauptleiste"));
    m_toolBar->setObjectName(QStringLiteral("MainToolBar"));
    m_toolBar->setMovable(false);
    m_toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    m_toolBar->setIconSize(QSize(24, 24));

    m_toolBar->addAction(m_actionNew);
    m_toolBar->addAction(m_actionOpen);
    m_toolBar->addSeparator();
    m_toolBar->addAction(m_actionRefreshAll);
    m_toolBar->addAction(m_actionRefresh);
    m_toolBar->addSeparator();
    m_toolBar->addAction(m_actionAdd);
    m_toolBar->addAction(m_actionEdit);
    m_toolBar->addAction(m_actionDelete);

    // Separators: same color and thickness as toolbar top/bottom border lines.
    // QPalette::Light matches the highlight border Qt draws around toolbars.
    const QString borderColor = palette().color(QPalette::Light).name();
    m_toolBar->setStyleSheet(QStringLiteral(
        "QToolBar::separator {"
        "  background: transparent;"
        "  border-left: 2px solid %1;"
        "  width: 2px;"
        "  margin: 2px 6px;"
        "}").arg(borderColor));
}

// ── setupCentralWidget ────────────────────────────────────────────────────────

void MainWindow::setupCentralWidget()
{
    // ── Portfolio label ───────────────────────────────────────────────────
    m_portfolioLabel = new QLabel(
        tr("Portfolio-Übersicht ( Einträge: 0 ) / Letzte Aktualisierung: -"));

    // ── Tab widget ────────────────────────────────────────────────────────
    m_portfolioTabs = new QTabWidget();

    auto setupTable = [](QTableWidget* tbl) {
        tbl->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
        tbl->verticalHeader()->setVisible(false);
        tbl->setSelectionBehavior(QAbstractItemView::SelectRows);
        tbl->setSelectionMode(QAbstractItemView::SingleSelection);
        tbl->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tbl->setAlternatingRowColors(true);
        tbl->setSortingEnabled(false); // disabled while inserting; enabled after load
        tbl->setShowGrid(true);
        tbl->setIconSize(QSize(24, 24)); // development arrows ship as 24px PNGs
        // Einheitliche App-weite Selektionsfarbe (Blau/Gelb, wie C#-Referenz);
        // derselbe Helper wird von OverviewTabWidget für alle Edit-Dialoge und
        // ShareDetailsForm verwendet, siehe GridStyle.h.
        GridStyle::applySelectionStyle(tbl);
    };

    auto setupFooter = [](QTableWidget* tbl) {
        tbl->horizontalHeader()->setVisible(false);
        tbl->verticalHeader()->setVisible(false);
        tbl->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tbl->setSelectionMode(QAbstractItemView::NoSelection);
        tbl->setFocusPolicy(Qt::NoFocus);
        tbl->setShowGrid(true);
        tbl->setAlternatingRowColors(true);
        tbl->setIconSize(QSize(24, 24));
        // Fixed 3-row footer: never scroll.
        tbl->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        tbl->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        // Rows are 34px each (set in updatePortfolioFooters); fit them exactly
        // plus the frame so no vertical scrollbar is needed.
        tbl->setFixedHeight(34 * 3 + 2 * tbl->frameWidth());
    };

    // ── Depotwert-Tab ─────────────────────────────────────────────────────
    m_finalValueTable = new QTableWidget(0, static_cast<int>(FinalValueColumn::Count));
    m_finalValueTable->setHorizontalHeaderLabels({
        QStringLiteral(""),          // Icon
        tr("WKN"),
        tr("Name"),
        tr("Anteile"),
        tr("Kosten /\nDividenden"),
        tr("Preis"),
        QStringLiteral(""),          // PrevDay chart icon
        tr("Vortag"),
        tr("Aktuelle\nEntwicklung"),
        tr("Einzahlung\nMarktwert"),
        QStringLiteral(""),          // Complete chart icon
        tr("Komplette\nEntwicklung"),
        tr("Kpl. Einzahlung\nKpl. Marktwert")
    });
    setupTable(m_finalValueTable);
    m_finalValueTable->horizontalHeader()->setStretchLastSection(false);
    m_finalValueTable->horizontalHeader()->setSectionResizeMode(
        static_cast<int>(FinalValueColumn::Name), QHeaderView::Stretch);

    // Icon columns — fixed width
    m_finalValueTable->setColumnWidth(static_cast<int>(FinalValueColumn::Icon),         28);
    m_finalValueTable->setColumnWidth(static_cast<int>(FinalValueColumn::PrevDayChart), 32);
    m_finalValueTable->setColumnWidth(static_cast<int>(FinalValueColumn::CompleteChart),32);

    m_finalValueFooter = new QTableWidget(3, static_cast<int>(FinalValueColumn::Count));
    setupFooter(m_finalValueFooter);
    // Mirror column widths from main table — done after population

    auto* finalContainer = new QWidget();
    auto* finalLayout    = new QVBoxLayout(finalContainer);
    finalLayout->setContentsMargins(0, 0, 0, 0);
    finalLayout->setSpacing(0);
    finalLayout->addWidget(m_finalValueTable, 1);
    finalLayout->addWidget(m_finalValueFooter, 0);

    // ── Marktwert-Tab ─────────────────────────────────────────────────────
    m_marketValueTable = new QTableWidget(0, static_cast<int>(MarketValueColumn::Count));
    m_marketValueTable->setHorizontalHeaderLabels({
        QStringLiteral(""),          // Icon
        tr("WKN"),
        tr("Name"),
        tr("Anteile"),
        tr("Preis"),
        QStringLiteral(""),          // PrevDay chart icon
        tr("Vortag"),
        tr("Aktuelle\nEntwicklung"),
        tr("Einzahlung\nMarktwert"),
        QStringLiteral(""),          // Complete chart icon
        tr("Komplette\nEntwicklung"),
        tr("Kpl. Einzahlung\nKpl. Marktwert")
    });
    setupTable(m_marketValueTable);
    m_marketValueTable->horizontalHeader()->setStretchLastSection(false);
    m_marketValueTable->horizontalHeader()->setSectionResizeMode(
        static_cast<int>(MarketValueColumn::Name), QHeaderView::Stretch);

    m_marketValueTable->setColumnWidth(static_cast<int>(MarketValueColumn::Icon),         28);
    m_marketValueTable->setColumnWidth(static_cast<int>(MarketValueColumn::PrevDayChart), 32);
    m_marketValueTable->setColumnWidth(static_cast<int>(MarketValueColumn::CompleteChart),32);

    m_marketValueFooter = new QTableWidget(3, static_cast<int>(MarketValueColumn::Count));
    setupFooter(m_marketValueFooter);

    auto* marketContainer = new QWidget();
    auto* marketLayout    = new QVBoxLayout(marketContainer);
    marketLayout->setContentsMargins(0, 0, 0, 0);
    marketLayout->setSpacing(0);
    marketLayout->addWidget(m_marketValueTable, 1);
    marketLayout->addWidget(m_marketValueFooter, 0);

    // ── Depotwert-Chart-Tab ───────────────────────────────────────────────
    // Zunächst nur ein leerer Container: die ViewPortfolioChart-Instanz
    // entsteht erst beim ersten Betreten des Tabs (siehe
    // ensurePortfolioChartUpToDate()), da ihr Konstruktor das gesamte
    // Portfolio samt Tageswert-Historie liest. Zum Zeitpunkt von
    // setupCentralWidget() ist ausserdem noch gar kein Portfolio geöffnet.
    m_portfolioChartContainer = new QWidget();
    auto* chartLayout = new QVBoxLayout(m_portfolioChartContainer);
    chartLayout->setContentsMargins(0, 0, 0, 0);
    chartLayout->setSpacing(0);

    // ── Marktwert-Chart-Tab (ergänzt 17.10.2026) ────────────────────────────
    // Gleiche verzögerte Erzeugung wie beim Depotwert-Chart.
    m_marketValueChartContainer = new QWidget();
    auto* marketChartLayout = new QVBoxLayout(m_marketValueChartContainer);
    marketChartLayout->setContentsMargins(0, 0, 0, 0);
    marketChartLayout->setSpacing(0);

    // ── Tab "Depot- vs. Marktwert" (ergänzt 27.10.2026) ──────────────────────
    // Stellt Marktwert- und Depotwert-Sicht je Aktie und für die Footer
    // nebeneinander, mit Rechenweg und "Fließt ein in" — siehe
    // ARCHITECTURE.md, "Tab Depot- vs. Marktwert". Immer sichtbar und an
    // letzter Stelle (Nessies Entscheidungen 27.10.2026); gleiche verzögerte
    // Erzeugung wie die Charts.
    m_calculationOverviewContainer = new QWidget();
    auto* overviewLayout = new QVBoxLayout(m_calculationOverviewContainer);
    overviewLayout->setContentsMargins(0, 0, 0, 0);
    overviewLayout->setSpacing(0);

    m_portfolioTabs->addTab(finalContainer,                 tr("Kompletter Depotwert"));
    m_portfolioTabs->addTab(m_portfolioChartContainer,      tr("Depotwert-Chart"));
    m_portfolioTabs->addTab(marketContainer,                tr("Kompletter Marktwert"));
    m_portfolioTabs->addTab(m_marketValueChartContainer,    tr("Marktwert-Chart"));
    m_portfolioTabs->addTab(m_calculationOverviewContainer, tr("Depot- vs. Marktwert"));

    connect(m_portfolioTabs, &QTabWidget::currentChanged, this, [this](int index) {
        if (index == kTabPortfolioChart)
            ensurePortfolioChartUpToDate();
        else if (index == kTabMarketValueChart)
            ensureMarketValueChartUpToDate();
        else if (index == kTabCalculationOverview)
            ensureCalculationOverviewUpToDate();
    });

    // Install two-line delegates
    setupTableDelegates();

    // Keep each footer's column widths in sync with its grid continuously.
    // The grid's "Name" column is stretched and only reaches its real width
    // during layout (after the first show / on every resize). A one-off mirror
    // at data-update time would capture a stale (default) width and shift all
    // footer value columns left, so they would no longer sit under the grid
    // columns. sectionResized fires whenever a column (incl. the stretched one)
    // changes width, keeping the footer aligned.
    connect(m_finalValueTable->horizontalHeader(), &QHeaderView::sectionResized,
            this, [this](int idx, int /*oldSize*/, int newSize) {
                m_finalValueFooter->setColumnWidth(idx, newSize);
            });
    connect(m_marketValueTable->horizontalHeader(), &QHeaderView::sectionResized,
            this, [this](int idx, int /*oldSize*/, int newSize) {
                m_marketValueFooter->setColumnWidth(idx, newSize);
            });

    // Enable Edit / Delete / Refresh when a row is selected
    auto enableShareActions = [this]() {
        // While a refresh is running (single share or "Alle aktualisieren"),
        // Edit/Delete/Refresh must stay disabled — selectShareRow() moves the
        // table selection programmatically to follow the share currently
        // being updated, which would otherwise re-enable these actions via
        // this same selectionChanged handler.
        //
        // Bugfix 07.07.2026: m_refreshInProgress is checked IN ADDITION to
        // Parser::isBusy(), not instead of it — startRefreshForShare() calls
        // selectShareRow() before either Parser's startParsing(), so on a
        // table's first-ever selection, isBusy() can still be false at the
        // exact moment selectShareRow() fires selectionChanged(). Relying on
        // isBusy() alone let that one selectionChanged() through and
        // re-enabled the actions mid-refresh.
        if (m_refreshInProgress ||
            m_parserMarketValues.isBusy() || m_parserDailyValues.isBusy())
            return;

        const bool hasSelection =
            m_finalValueTable->selectionModel()->hasSelection() ||
            m_marketValueTable->selectionModel()->hasSelection();
        m_actionEdit->setEnabled(hasSelection);
        m_actionDelete->setEnabled(hasSelection);
        m_actionRefresh->setEnabled(hasSelection);
    };
    connect(m_finalValueTable->selectionModel(),
            &QItemSelectionModel::selectionChanged,
            this, enableShareActions);
    connect(m_marketValueTable->selectionModel(),
            &QItemSelectionModel::selectionChanged,
            this, enableShareActions);

    // Double-click on a portfolio row opens the read-only share-details dialog
    // (ShareDetailsForm) — independent of which of the two tabs is active.
    connect(m_finalValueTable, &QTableWidget::itemDoubleClicked,
            this, &MainWindow::onPortfolioRowDoubleClicked);
    connect(m_marketValueTable, &QTableWidget::itemDoubleClicked,
            this, &MainWindow::onPortfolioRowDoubleClicked);

    // Rechtsklick auf eine Portfolio-Zeile öffnet stattdessen das rahmenlose
    // ChartPopup (nur Graph + Legende, siehe ARCHITECTURE.md, "ChartPopup —
    // Rechtsklick-Popup-Chart", Feature 31.07.2026). Qt::CustomContextMenu
    // wird bewusst zweckentfremdet, um Rechtsklicks abzufangen, ohne ein
    // natives Kontextmenü zu zeigen.
    m_finalValueTable->setContextMenuPolicy(Qt::CustomContextMenu);
    m_marketValueTable->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_finalValueTable, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onPortfolioRowRightClicked);
    connect(m_marketValueTable, &QTableWidget::customContextMenuRequested,
            this, &MainWindow::onPortfolioRowRightClicked);

    // ── Main layout: portfolio (expands) + bottom panel (fixed) ──────────
    auto* centralWidget = new QWidget(this);
    auto* mainLayout    = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(4);

    // Top area — label + tabs — takes all available space
    auto* topWidget = new QWidget();
    auto* topLayout = new QVBoxLayout(topWidget);
    topLayout->setContentsMargins(0, 0, 0, 0);
    topLayout->setSpacing(2);
    // Indent the portfolio label slightly from the left edge
    m_portfolioLabel->setContentsMargins(6, 2, 0, 2);
    topLayout->addWidget(m_portfolioLabel);
    topLayout->addWidget(m_portfolioTabs);

    mainLayout->addWidget(topWidget, 1);   // stretch = 1 → takes all remaining space

    // ── Bottom panel — left: Status-Meldungen ─────────────────────────────
    m_statusMessageGroup = new QGroupBox(tr("  Status-Meldungen"));
    m_statusMessageText  = new QTextEdit();
    m_statusMessageText->setReadOnly(true);
    m_statusMessageText->setAcceptRichText(true);
    // Transparent background so theme colors don't override text colors
    m_statusMessageText->setStyleSheet(
        QStringLiteral("QTextEdit { background-color: transparent; border: none; }"));
    auto* statusLayout = new QVBoxLayout(m_statusMessageGroup);
    statusLayout->setContentsMargins(8, 8, 4, 4);
    statusLayout->addWidget(m_statusMessageText);

    // ── Bottom panel — right: Document capture (compact) ──────────────────
    m_documentCaptureGroup = new QGroupBox(tr("  Direkte Dokumentenerfassung"));
    m_documentCaptureEdit  = new QLineEdit();
    m_documentCaptureEdit->setReadOnly(true);
    m_documentCaptureEdit->setPlaceholderText(
        tr("PDF-Dokument hier ablegen (Kauf/Verkauf/Dividende)"));
    // Explizit deaktiviert: ein QLineEdit kann eigene Drop-Handhabung mitbringen,
    // die das Event abfangen würde, bevor es (per Qt-Default-Bubbling an den
    // nächsten Vorfahren mit acceptDrops == true) bei m_documentCaptureGroup
    // ankommt — siehe eventFilter() weiter unten.
    m_documentCaptureEdit->setAcceptDrops(false);
    auto* captureLayout = new QVBoxLayout(m_documentCaptureGroup);
    captureLayout->setContentsMargins(8, 8, 4, 4);
    captureLayout->addWidget(m_documentCaptureEdit);
    m_documentCaptureGroup->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    // Direkte Dokumentenerfassung per Drag+Drop (Feature 27.07.2026): Drops
    // werden bewusst nur auf dieser einen Gruppe akzeptiert (nicht auf dem
    // gesamten Fenster) — siehe eventFilter() und ARCHITECTURE.md.
    m_documentCaptureGroup->setAcceptDrops(true);
    m_documentCaptureGroup->installEventFilter(this);
    connect(&m_documentCaptureExtractor, &PdfTextExtractor::finished,
            this, &MainWindow::onDocumentCaptureTextExtracted);

    // ── Bottom panel — right: Aktualisierungs-Status ──────────────────────
    m_updateStateGroup      = new QGroupBox(tr("  Aktualisierungs-Status"));
    m_marketValueStateLabel = new QLabel(tr("Marktwert:"));
    m_marketValueProgress   = new QProgressBar();
    m_marketValueProgress->setRange(0, 100);
    m_marketValueProgress->setValue(0);
    m_marketValueProgress->setMinimumHeight(24);
    m_dailyValuesStateLabel = new QLabel(tr("Tageswerte:"));
    m_dailyValuesProgress   = new QProgressBar();
    m_dailyValuesProgress->setRange(0, 100);
    m_dailyValuesProgress->setValue(0);
    m_dailyValuesProgress->setMinimumHeight(24);

    auto* updateLayout = new QVBoxLayout(m_updateStateGroup);
    updateLayout->setContentsMargins(8, 8, 4, 4);
    updateLayout->setSpacing(6);
    updateLayout->addWidget(m_marketValueStateLabel);
    updateLayout->addWidget(m_marketValueProgress);
    updateLayout->addWidget(m_dailyValuesStateLabel);
    updateLayout->addWidget(m_dailyValuesProgress);

    // Right column: document capture (fixed height) on top,
    // update state expands to fill remaining space — flush with left groupbox bottom
    auto* rightWidget = new QWidget();
    auto* rightLayout = new QVBoxLayout(rightWidget);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(4);
    rightLayout->addWidget(m_documentCaptureGroup, 0); // fixed height
    rightLayout->addWidget(m_updateStateGroup,     1); // expands to fill remaining

    // Bottom row: status messages left (~75%) + right column (~25%)
    auto* bottomWidget = new QWidget();
    bottomWidget->setFixedHeight(200);
    auto* bottomLayout = new QHBoxLayout(bottomWidget);
    bottomLayout->setContentsMargins(0, 0, 0, 0);
    bottomLayout->setSpacing(4);
    bottomLayout->addWidget(m_statusMessageGroup, 3);
    bottomLayout->addWidget(rightWidget, 1);

    mainLayout->addWidget(bottomWidget, 0);  // stretch = 0 → fixed height

    setCentralWidget(centralWidget);
}

// ── setupStatusBar ────────────────────────────────────────────────────────────

void MainWindow::setupStatusBar()
{
    m_statusLabel = new QLabel(tr("Bereit"), this);
    statusBar()->addWidget(m_statusLabel, 1);

    m_portfolioPathLabel = new QLabel(this);
    m_portfolioPathLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_portfolioPathLabel->setContentsMargins(0, 0, 6, 0);
    statusBar()->addPermanentWidget(m_portfolioPathLabel);
    updateStatusBarPortfolio(QString());
}

// ── restoreWindowGeometry ─────────────────────────────────────────────────────

void MainWindow::restoreWindowGeometry()
{
    const auto& settings = AppSettings::instance();
    if (settings.windowSize().isValid())
        resize(settings.windowSize());
    if (!settings.windowPos().isNull())
        move(settings.windowPos());
    if (settings.windowState() == QStringLiteral("Maximized"))
        showMaximized();
}

// ── Tray (Feature 03.08.2026) ─────────────────────────────────────────────────
//
// "Minimieren wahlweise in Taskleiste oder Tray": AppSettings::trayOnMinimizeEnabled()
// (Standard: aus) steuert, ob changeEvent() das Fenster beim Minimieren normal
// in der Taskleiste belässt oder stattdessen versteckt und ein Tray-Icon zeigt.
// Siehe ARCHITECTURE.md.

void MainWindow::setupTrayIcon()
{
    // Manche Linux-Desktopumgebungen (und headless/offscreen CI) bieten
    // keinen Infobereich an — in dem Fall bleibt m_trayIcon nullptr und
    // shouldMinimizeToTray() liefert dank trayIconAvailable=false immer
    // false, MainWindow verhält sich dann unverändert wie vor diesem Feature.
    if (!QSystemTrayIcon::isSystemTrayAvailable())
        return;

    // Bugfix (03.08.2026, Nessies Rückmeldung): ursprünglich hier ebenfalls
    // IconProvider::ShowWindow verwendet — das passt zwar als Kontextmenü-
    // Icon (normale QIcon-Menü-Größe), sah als eigentliches Tray-Icon aber
    // "komisch" aus, da QSystemTrayIcon das einzelne 24px-Pixmap auf die
    // systemeigene (meist kleinere) Tray-Zielgröße strecken/stauchen muss.
    // IconProvider::appIcon() liefert stattdessen ein mehrstufiges QIcon
    // (16/32/48/256px) der tatsächlichen App-Identität — Qt wählt daraus
    // automatisch die zur Tray-Zielgröße passende Auflösung.
    m_trayIcon = new QSystemTrayIcon(IconProvider::appIcon(), this);
    m_trayIcon->setToolTip(baseWindowTitle());

    auto* trayMenu = new QMenu(this);
    m_actionTrayShow = new QAction(IconProvider::icon(IconProvider::ShowWindow),
                                   tr("&Anzeigen"), this);
    connect(m_actionTrayShow, &QAction::triggered, this, &MainWindow::restoreFromTray);
    trayMenu->addAction(m_actionTrayShow);
    trayMenu->addSeparator();
    trayMenu->addAction(m_actionQuit);
    m_trayIcon->setContextMenu(trayMenu);

    // Einfacher Klick (QSystemTrayIcon::Trigger) stellt das Fenster wieder
    // her (Nessies Vorgabe 03.08.2026) — Doppelklick löst zusätzlich
    // DoubleClick aus, was hier bewusst ignoriert wird: Trigger allein
    // reicht bereits aus, ein zusätzlicher Handler dafür wäre redundant.
    connect(m_trayIcon, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger)
                    restoreFromTray();
            });
}

void MainWindow::restoreFromTray()
{
    if (m_trayIcon)
        m_trayIcon->hide();
    showNormal();
    raise();
    activateWindow();
}

bool MainWindow::shouldMinimizeToTray(bool settingEnabled, bool trayIconAvailable)
{
    return settingEnabled && trayIconAvailable;
}

void MainWindow::changeEvent(QEvent* event)
{
    QMainWindow::changeEvent(event);

    if (event->type() != QEvent::WindowStateChange || !isMinimized())
        return;

    if (!shouldMinimizeToTray(AppSettings::instance().trayOnMinimizeEnabled(),
                              m_trayIcon != nullptr))
        return;

    // QTimer::singleShot(0, ...) statt direktem hide()/show() hier im
    // changeEvent()-Handler selbst — gleiches Muster wie andernorts in dieser
    // Klasse für nach dem aktuellen Event-Durchlauf verzögerte Operationen
    // (siehe ARCHITECTURE.md, Qt-Eigenheiten): hide() aus einem laufenden
    // WindowStateChange-Event heraus überschneidet sich auf manchen
    // Plattformen mit dem noch nicht abgeschlossenen Fensterzustandswechsel
    // des Fenstermanagers selbst.
    QTimer::singleShot(0, this, [this]() {
        hide();
        if (m_trayIcon)
            m_trayIcon->show();
    });
}

// ── Configuration loading ─────────────────────────────────────────────────────

bool MainWindow::checkAndLoadConfigurations()
{
    bool allOk = true;
    const QString appDir = QCoreApplication::applicationDirPath();

    // ── settings.ini ──────────────────────────────────────────────────────
    // Already loaded by AppStartup — just verify it is accessible.
    //
    // Bugfix (24.07.2026): Fehlende settings.ini war bis hierhin ein
    // FatalError, der über allOk=false disableAllControls() auslöste — die
    // komplette App war dann bis auf "Beenden" gesperrt. Das traf jede
    // frische Installation (z. B. Linux-AppImage), weil settings.ini nur
    // durch einen tatsächlichen AppSettings::save()-Aufruf entsteht und der
    // Installer bewusst keine Vorlage mitliefert (siehe ARCHITECTURE.md,
    // "Erstlauf ohne settings.ini"). AppSettings::load() kommt mit fehlender
    // Datei aber längst klar — es verwendet dann einfach die in AppSettings.h
    // einprogrammierten Member-Defaults, mit denen die App voll funktionsfähig
    // ist (leeres Portfolio/Dokumente-Root führt zu den üblichen, nicht
    // fatalen Erstlauf-Hinweisen weiter unten). Fehlende settings.ini ist
    // daher nur eine Warnung, kein Grund, allOk auf false zu setzen.
    const QString settingsPath = AppSettings::instance().settingsPath();
    if (!QFileInfo::exists(settingsPath)) {
        addStatusMessage(tr("Einstellungsdatei nicht gefunden — Standardwerte werden verwendet."),
                         MessageType::Warning);
    } else {
        addStatusMessage(tr("Einstellungen geladen."),
                         MessageType::Success);
    }

    // ── WebSites.xml ──────────────────────────────────────────────────────
    const QString webSitesPath = appDir + QStringLiteral("/WebSites.xml");
    const auto webResult = m_webSitesConfig.load(webSitesPath);

    if (webResult == WebSitesConfig::LoadResult::Success) {
        addStatusMessage(tr("WebSites-Konfiguration geladen: %1 Einträge.")
                             .arg(m_webSitesConfig.count()),
                         MessageType::Success);
    } else {
        addStatusMessage(tr("WebSites-Konfiguration konnte nicht geladen werden: %1")
                             .arg(m_webSitesConfig.lastError()),
                         webResult == WebSitesConfig::LoadResult::FileNotFound
                             ? MessageType::FatalError
                             : MessageType::Error);
        allOk = false;
    }

    // ── Documents.xml ─────────────────────────────────────────────────────
    const QString documentsPath = appDir + QStringLiteral("/Documents.xml");
    const auto docResult = m_documentsConfig.load(documentsPath);

    if (docResult == DocumentsConfig::LoadResult::Success) {
        addStatusMessage(tr("Dokument-Konfiguration geladen: %1 Bank(en).")
                             .arg(m_documentsConfig.count()),
                         MessageType::Success);
    } else {
        addStatusMessage(tr("Dokument-Konfiguration konnte nicht geladen werden: %1")
                             .arg(m_documentsConfig.lastError()),
                         docResult == DocumentsConfig::LoadResult::FileNotFound
                             ? MessageType::FatalError
                             : MessageType::Error);
        allOk = false;
    }

    if (!allOk) {
        addStatusMessage(tr("Kritische Konfigurationsfehler — bitte Konfigurationsdateien prüfen."),
                         MessageType::FatalError);
        disableAllControls();
    }

    // ── Sound files (non-critical — warn but don't disable controls) ──────
    const QString soundsDir = appDir + QStringLiteral("/sounds");
    const QString updateSoundFile = soundsDir + QStringLiteral("/")
                                  + AppSettings::instance().soundUpdateFile();
    const QString errorSoundFile  = soundsDir + QStringLiteral("/")
                                  + AppSettings::instance().soundErrorFile();

    if (!QFileInfo::exists(updateSoundFile)) {
        addStatusMessage(tr("Update-Sound nicht gefunden: %1 — Sound deaktiviert.")
                             .arg(AppSettings::instance().soundUpdateFile()),
                         MessageType::Warning);
        AppSettings::instance().setSoundUpdateEnabled(false);
    }

    if (!QFileInfo::exists(errorSoundFile)) {
        addStatusMessage(tr("Fehler-Sound nicht gefunden: %1 — Sound deaktiviert.")
                             .arg(AppSettings::instance().soundErrorFile()),
                         MessageType::Warning);
        AppSettings::instance().setSoundErrorEnabled(false);
    }

    // ── PDF-Wandler (nicht-kritisch, aber Error statt Warning) ────────────
    //
    // Gleiche Bauweise wie der Sound-Abschnitt darueber: allOk bleibt
    // unangetastet, disableAllControls() laeuft nicht, die Anwendung bleibt
    // voll bedienbar. Nur MessageType::Error statt Warning (Nessies
    // Entscheidung, 03.09.2026) — Sounddateien sind Beiwerk, das Einlesen
    // von Belegen ist eine Kernfunktion.
    //
    // Der eigentliche Zweck: bis hierhin bekam der Benutzer erst beim
    // Einlesen eine Meldung, und die lautete "PDF-Konvertierung
    // fehlgeschlagen oder kein Text extrahierbar" — dieselbe wie bei einem
    // Beleg ohne Textebene. Er suchte den Fehler beim Dokument statt bei der
    // fehlenden Installation. Siehe ARCHITECTURE.md, "Fehlendes pdftotext
    // wird nicht als solches benannt".
    if (!PdfTextExtractor::converterInfo().available) {
        addStatusMessage(PdfTextExtractor::converterMissingMessage(),
                         MessageType::Error);

        // Zusaetzlich modal (Nessies Entscheidung, 04.09.2026). Eine Zeile im
        // Meldungsbereich ist fuer diesen Fall zu leise: ohne Wandler laesst
        // sich keine einzige Belegfunktion benutzen, und wer die Zeile beim
        // Start ueberliest, sucht spaeter an der falschen Stelle. Der
        // Meldungsbereich behaelt seinen Eintrag trotzdem — nach dem
        // Schliessen des Dialogs soll der Hinweis nicht spurlos verschwinden
        // (gleiche Ueberlegung wie in warnAboutSharesWithoutDailyValues()).
        //
        // Verzoegert per singleShot(0), damit das Hauptfenster erst fertig
        // gezeichnet ist: checkAndLoadConfigurations() laeuft mitten im
        // Konstruktor, ein modaler Dialog erschiene sonst vor einem leeren
        // Fenster und der Benutzer saehe seinen Kontext nicht. Dieselbe
        // Begruendung wie bei den Start-Hinweisen weiter oben.
        //
        // m_showStartupWarnings haelt den Dialog aus den Tests heraus. Ohne
        // diese Schranke bliebe tst_mainwindow auf einem Rechner ohne
        // pdftotext an einem Dialog haengen, auf den niemand klickt — die CI
        // liefe in den Zeitablauf statt in einen Fehlschlag.
        if (m_showStartupWarnings) {
            QTimer::singleShot(0, this, [this]() {
                OwnMessageBox::critical(this,
                    tr("PDF-Wandler fehlt"),
                    PdfTextExtractor::converterMissingMessage());
            });
        }
    }

    return allOk;
}

// ── ensureDocumentsRootConfigured ───────────────────────────────────────────────

void MainWindow::ensureDocumentsRootConfigured()
{
    if (!AppSettings::instance().documentsRootPath().isEmpty())
        return;

    // Nicht mehr zwingend — bricht der Benutzer ab, bleibt der Root-Pfad
    // leer und der Dialog wird beim nächsten Start erneut angeboten.
    DocumentsSettingsForm dialog(this);
    dialog.exec();
}

void MainWindow::disableAllControls()
{
    // Disable all toolbar actions
    m_actionNew->setEnabled(false);
    m_actionOpen->setEnabled(false);
    m_actionSaveAs->setEnabled(false);
    m_actionAdd->setEnabled(false);
    m_actionEdit->setEnabled(false);
    m_actionDelete->setEnabled(false);
    m_actionRefresh->setEnabled(false);
    m_actionRefreshAll->setEnabled(false);

    // Disable settings and API menus
    m_actionLanguage->setEnabled(false);
    m_actionLogger->setEnabled(false);
    m_actionSound->setEnabled(false);
    m_actionBackup->setEnabled(false);
    m_actionDocuments->setEnabled(false);
    m_actionTraySettings->setEnabled(false);
    m_actionApiKeyYahoo->setEnabled(false);
    m_actionApiKeyEodhd->setEnabled(false);

    // Disable portfolio tabs
    m_portfolioTabs->setEnabled(false);

    // Only Quit remains enabled — already connected and always active
    addStatusMessage(tr("Nur Beenden ist verfügbar."), MessageType::Warning);
}

ApiSettingsForm::UsageMap MainWindow::apiSourceUsage()
{
    // Nutzung je Quelle im geöffneten Portfolio für "Genutzt von" im Dialog
    // "API-Einstellungen" (v1.35.0). Eigene URL = kein Kürzel; diese Aktien
    // erreicht eine geänderte Vorlage nicht.
    ApiSettingsForm::UsageMap usage;
    for (const ShareObject& share : ShareRepository().findAll()) {
        ApiSettingsForm::SourceUsage& market =
            usage[static_cast<int>(share.marketPriceParsingType())];
        ++market.market;
        if (share.marketPriceSymbol().trimmed().isEmpty())
            ++market.marketOwn;

        ApiSettingsForm::SourceUsage& daily =
            usage[static_cast<int>(share.dailyValuesParsingType())];
        ++daily.daily;
        if (share.dailyValuesSymbol().trimmed().isEmpty())
            ++daily.dailyOwn;
    }
    return usage;
}

void MainWindow::openApiSettings(ShareParsingType source, bool startOpenTickerRun)
{
    const bool portfolioOpen = Database::instance().isOpen();
    ApiSettingsForm dialog(source, portfolioOpen,
                           portfolioOpen ? apiSourceUsage() : ApiSettingsForm::UsageMap(),
                           this);

    // Gruppe "Ticker-Liste" im Reiter EODHD (v1.37.0): Kontingent und
    // Ticker-Suche nur, wenn die EODHD-Abfragen freigeschaltet sind (siehe
    // setEodhdStatusQueryEnabled()), über denselben QNetworkAccessManager
    // wie die Kursabrufe.
    if (s_eodhdStatusQueryEnabled) {
        dialog.startEodhdServices(m_networkManagerForTesting);
        if (startOpenTickerRun)
            dialog.startTickerRun(TickerCatalog::SearchScope::Open);
    }

    // Gespeichert wird im Dialog selbst (applyToSettings()); die nächste
    // Aktualisierung baut die URLs mit den neuen Vorlagen.
    const bool accepted = (dialog.exec() == QDialog::Accepted);

    // Ergebnisse der Ticker-Läufe ins Status-Log, damit sie nach dem
    // Schließen nicht verschwinden.
    const QStringList summaries = dialog.tickerRunSummaries();
    for (const QString& summary : summaries)
        addStatusMessage(summary, MessageType::Info);

    if (accepted)
        addStatusMessage(tr("API-Einstellungen gespeichert."), MessageType::Info);

    // Im Reiter EODHD umgestellte Ticker (v1.39.0): Tabellen neu.
    if (accepted && dialog.changedShareCount() > 0)
        populatePortfolioTables();

    // Neuer Schlüssel bzw. neue Warnschwelle oder Abrufe im Dialog:
    // Kontingent neu ins Status-Log (Nessies Vorgabe 15.12.2026).
    if (accepted || !summaries.isEmpty())
        queryEodhdStatus();

    // Eine neu geladene Ticker-Liste kennt ggf. jetzt die Währung (v1.42.0).
    if (portfolioOpen && !summaries.isEmpty())
        assignDailyValuesCurrencies();
}

void MainWindow::refetchDailyValues(const QString& shareGuid)
{
    if (m_refreshInProgress || m_parserMarketValues.isBusy() || m_parserDailyValues.isBusy()) {
        addStatusMessage(tr("Tageswerte neu abrufen: Es läuft bereits eine Aktualisierung — "
                            "bitte danach erneut versuchen."), MessageType::Warning);
        return;
    }

    const ShareObject share = ShareRepository().findByGuid(shareGuid);
    if (!share.isValid())
        return;
    if (share.updateType() != ShareUpdateType::DailyValues
        && share.updateType() != ShareUpdateType::Both) {
        addStatusMessage(tr("Tageswerte neu abrufen: \"%1\" holt laut Update-Einstellung keine "
                            "Tageswerte.").arg(share.name()), MessageType::Warning);
        return;
    }

    addStatusMessage(tr("Tageswerte für \"%1\" werden vollständig neu abgerufen.").arg(share.name()),
                     MessageType::Info);

    m_updateAllFlag      = false;
    m_fxFetchedInRun.clear();
    m_refetchFullHistory = true;

    m_actionRefresh->setEnabled(false);
    m_actionRefreshAll->setEnabled(false);
    m_actionAdd->setEnabled(false);
    m_actionEdit->setEnabled(false);
    m_actionDelete->setEnabled(false);

    startRefreshForShare(share);
}

void MainWindow::reportUnconvertedOlderDailyValues(const QList<DailyValuesObject>& delivered)
{
    QDate firstDelivered;
    for (const DailyValuesObject& value : delivered) {
        if (!firstDelivered.isValid() || value.date() < firstDelivered)
            firstDelivered = value.date();
    }
    if (!firstDelivered.isValid())
        return;

    int   count = 0;
    QDate oldest, newest;
    const QList<DailyValuesObject> stored = DailyValuesRepository().findByShare(m_refreshShare.guid());
    for (const DailyValuesObject& value : stored) {
        if (value.date() >= firstDelivered || value.isConverted())
            continue;
        ++count;
        if (!oldest.isValid() || value.date() < oldest) oldest = value.date();
        if (!newest.isValid() || value.date() > newest) newest = value.date();
    }
    if (count == 0)
        return;

    addStatusMessage(
        tr("Tageswerte: \"%1\" — %2 ältere(r) Wert(e) vom %3 bis %4 hat die Quelle nicht mehr "
           "geliefert; sie sind nicht umgerechnet und gelten weiter als EUR. Berechnungen für "
           "diesen Zeitraum können deshalb falsch sein.")
            .arg(m_refreshShare.name(), QString::number(count),
                 oldest.toString(QStringLiteral("dd.MM.yyyy")),
                 newest.toString(QStringLiteral("dd.MM.yyyy"))),
        MessageType::Warning);
}

void MainWindow::assignDailyValuesCurrencies()
{
    if (!Database::instance().isOpen())
        return;

    const DailyValuesCurrency::AssignResult result = DailyValuesCurrency::assignMissing();
    if (!result.assigned.isEmpty()) {
        addStatusMessage(
            tr("Währung der Tageswerte aus der Ticker-Liste übernommen: %1. Neue Tageswerte "
               "werden ab jetzt in EUR umgerechnet; bereits gespeicherte stammen noch aus der "
               "Zeit ohne Umrechnung und gelten weiter als EUR — bitte unter \"Aktie "
               "editieren\" die Tageswerte neu abrufen.")
                .arg(result.assigned.join(QStringLiteral(", "))),
            MessageType::Warning);
    }
    if (!result.unknown.isEmpty()) {
        addStatusMessage(
            tr("Währung der Tageswerte unbekannt bei %1 Papier(en): %2 — sie gelten als EUR. "
               "Bitte die Ticker-Liste aktualisieren (\"API-Einstellungen\", Reiter EODHD) "
               "oder den Ticker unter \"Aktie editieren\" prüfen.")
                .arg(QString::number(result.unknown.size()),
                     result.unknown.join(QStringLiteral(", "))),
            MessageType::Warning);
    }
    if (!result.ok)
        addStatusMessage(tr("Währung der Tageswerte: Mindestens ein Papier konnte nicht "
                            "gespeichert werden."), MessageType::Error);
}

void MainWindow::checkExchangeListAtStartup()
{
    // Nur mit Schlüssel — ohne liefe die Abfrage ins Leere (Nessie, 17.12.2026).
    const QString key = AppSettings::instance().apiKeyEodhd().trimmed();
    if (key.isEmpty() || ExchangeCatalog::instance().fileExists())
        return;

    addStatusMessage(tr("EODHD-Börsenliste fehlt — die Tooltips der Ticker zeigen nur die "
                        "Börsencodes. Laden über \"API-Einstellungen\", Reiter EODHD."),
                     MessageType::Info);

    // Frage nur mit freigeschalteten Start-Dialogen und EODHD-Abfragen; bei
    // "Nein" wird beim nächsten Start wieder gefragt (Nessies Vorgabe).
    if (!m_showStartupWarnings || !s_eodhdStatusQueryEnabled)
        return;

    // Die Frage nennt die verfügbaren Abrufe (Nessie 17.12.2026): auf das
    // Kontingent warten. queryEodhdStatus() lief in initialize() direkt
    // davor; läuft keine Abfrage, ließ sie sich nicht starten.
    if (m_eodhdStatusQuery && m_eodhdStatusQuery->isRunning()) {
        m_exchangeQuestionPending = true;
        return;
    }
    QTimer::singleShot(0, this, [this]() { showExchangeListQuestion(false, 0, 0, 0); });
}

void MainWindow::showExchangeListQuestion(bool quotaOk, int usedToday, int dailyRateLimit,
                                          qint64 extraLimit)
{
    const QString apiKey = AppSettings::instance().apiKeyEodhd().trimmed();
    if (apiKey.isEmpty() || ExchangeCatalog::instance().fileExists())
        return;

    // Kein Abruf mehr möglich: Laden würde scheitern, also nicht fragen.
    if (quotaOk && TickerCatalog::quotaExhausted(usedToday, dailyRateLimit, extraLimit)) {
        addStatusMessage(tr("EODHD-Börsenliste nicht geladen — das Kontingent für heute ist "
                            "erschöpft; beim nächsten Start wird erneut gefragt."),
                         MessageType::Info);
        return;
    }

    // Gruppenboxen "Hinweis" und "EODHD-Status", darunter die Frage
    // (Nessies Vorgabe 17.12.2026). Der Status hat denselben Wortlaut wie im
    // Status-Log, nur die Warnfarben.
    const QList<OwnMessageBox::Section> sections{
        {tr("Hinweis"),
         tr("Die Liste der Börsen von EODHD ist noch nicht geladen.\n"
            "Sie liefert die ausgeschriebenen Börsenplatznamen."),
         QColor()},
        {tr("EODHD-Status"),
         TickerCatalog::quotaStatusText(quotaOk, usedToday, dailyRateLimit, extraLimit),
         quotaColor(quotaOk, usedToday, dailyRateLimit, extraLimit)}};
    const bool load = OwnMessageBox::question(
        this, tr("EODHD-Börsenliste"), sections,
        tr("Jetzt laden? Das Laden kostet einen Abruf Ihres Kontingents."));
    if (load)
        m_exchangeListQuery->start(apiKey);
    else
        addStatusMessage(tr("EODHD-Börsenliste nicht geladen — beim nächsten Start wird "
                            "erneut gefragt."), MessageType::Info);
}

QColor MainWindow::quotaColor(bool quotaOk, int usedToday, int dailyRateLimit,
                              qint64 extraLimit)
{
    // In den Dialogen nur die Warnfarben; normal = Farbe des übrigen Texts
    // (Nessie 17.12.2026).
    const TickerCatalog::QuotaLevel level = TickerCatalog::quotaLevel(
        quotaOk, usedToday, dailyRateLimit, extraLimit,
        AppSettings::instance().eodhdExtraLimitWarning());
    if (level == TickerCatalog::QuotaLevel::Normal)
        return {};
    return messageColor(quotaMessageType(level));
}

MainWindow::MessageType MainWindow::quotaMessageType(TickerCatalog::QuotaLevel level)
{
    switch (level) {
    case TickerCatalog::QuotaLevel::Normal:   return MessageType::Info;
    case TickerCatalog::QuotaLevel::Warning:  return MessageType::Warning;
    case TickerCatalog::QuotaLevel::Critical: return MessageType::Error;
    }
    return MessageType::Info;
}

void MainWindow::reportDataSourceActivity(const QStringList& messages,
                                          const QStringList& problems, bool usedNetwork)
{
    // Ticker-Suche und Testabruf aus den Aktien-Dialogen (v1.38.0): ihre
    // Ergebnisse ins Status-Log, danach das Kontingent neu (Nessies Vorgabe
    // 15.12.2026: nach "Ticker suchen", "Liste neu laden" und "Testabruf").
    for (const QString& message : messages)
        addStatusMessage(message, problems.contains(message) ? MessageType::Warning
                                                             : MessageType::Info);
    if (usedNetwork)
        queryEodhdStatus();
}

void MainWindow::queryEodhdStatus()
{
    if (!s_eodhdStatusQueryEnabled || !m_eodhdStatusQuery)
        return;
    const QString key = AppSettings::instance().apiKeyEodhd().trimmed();
    if (key.isEmpty() || m_eodhdStatusQuery->isRunning())
        return;
    if (!m_eodhdStatusQuery->start(key) && (m_tickerHintPending || m_exchangeQuestionPending)) {
        // Abfrage ließ sich nicht starten: wartende Startdialoge ohne Kontingent.
        const bool hint     = std::exchange(m_tickerHintPending, false);
        const bool question = std::exchange(m_exchangeQuestionPending, false);
        QTimer::singleShot(0, this, [this, hint, question]() {
            if (hint)
                showTickerStartupHint(false, 0, 0, 0);
            if (question)
                showExchangeListQuestion(false, 0, 0, 0);
        });
    }
}

void MainWindow::onEodhdStatusQueried(bool ok, const ParserLib::ApiUserStatus& status)
{
    // "Heute" aus Sicht von EODHD: der Zähler läuft nach GMT.
    const QDate todayGmt = QDateTime::currentDateTimeUtc().date();
    const int used = ok ? TickerCatalog::usedToday(status.apiRequests,
                                                   status.apiRequestsDate, todayGmt)
                        : 0;
    const TickerCatalog::QuotaLevel level = TickerCatalog::quotaLevel(
        ok, used, status.dailyRateLimit, status.extraLimit,
        AppSettings::instance().eodhdExtraLimitWarning());

    addStatusMessage(TickerCatalog::quotaMessage(ok, used, status.dailyRateLimit,
                                                 status.extraLimit),
                     quotaMessageType(level));

    // Wartende Startdialoge: erst der Hinweis der Ticker-Liste (v1.37.0),
    // dann die Frage zur Börsenliste (v1.39.0).
    if (m_tickerHintPending || m_exchangeQuestionPending) {
        const bool hint     = std::exchange(m_tickerHintPending, false);
        const bool question = std::exchange(m_exchangeQuestionPending, false);
        const int daily = status.dailyRateLimit;
        const qint64 extra = status.extraLimit;
        QTimer::singleShot(0, this, [this, hint, question, ok, used, daily, extra]() {
            if (hint)
                showTickerStartupHint(ok, used, daily, extra);
            if (question)
                showExchangeListQuestion(ok, used, daily, extra);
        });
    }
}

// ── Starthinweis Ticker-Liste (v1.37.0) ───────────────────────────────────────

QString MainWindow::buildTickerStartupMessage(const TickerCatalog::Overview& overview,
                                              bool includeSearches,
                                              bool quotaExhausted)
{
    using H = TickerCatalog::RowHint;
    constexpr int kMaxListed = 10;   // längere Listen kürzen, Rest im Reiter EODHD

    const auto bulletList = [](const QStringList& items) {
        QStringList lines;
        for (int i = 0; i < items.size() && i < kMaxListed; ++i)
            lines << QStringLiteral("   • ") + items.at(i);
        if (items.size() > kMaxListed)
            lines << tr("   … und %1 weitere").arg(items.size() - kMaxListed);
        return lines.join(QLatin1Char('\n'));
    };

    QStringList missing;
    QStringList gone;
    for (const TickerCatalog::OverviewRow& row : overview.rows) {
        if (row.hint == H::NoValidIsin) {
            missing << (row.isin.isEmpty() ? row.name
                                           : tr("%1 (%2)").arg(row.name, row.isin));
        } else if (row.hint == H::TickerGone) {
            gone << (row.suggestion.isEmpty()
                         ? tr("%1 (%2)").arg(row.name, row.chosen)
                         : tr("%1 (%2, vermutlich jetzt %3)")
                               .arg(row.name, row.chosen, row.suggestion));
        }
    }
    const int open = overview.neverSearched + overview.needsSearch;

    QStringList blocks;
    if (!missing.isEmpty()) {
        blocks << tr("ISIN fehlt oder ist ungültig bei %1 Papier(en) — bitte unter "
                     "\"Aktie editieren\" ergänzen, sonst ist keine Ticker-Suche möglich:")
                      .arg(missing.size())
                  + QLatin1Char('\n') + bulletList(missing);
    }
    if (includeSearches && open > 0) {
        QString text = tr("Ticker-Liste EODHD: %1 Papier(e) offen (%2 noch nie abgefragt, "
                          "%3 Kürzel beim Anbieter unbekannt).")
                           .arg(open).arg(overview.neverSearched).arg(overview.needsSearch);
        if (quotaExhausted)
            text += QLatin1Char('\n') + tr("Das Kontingent für heute ist erschöpft; "
                                           "Aktualisieren ist ab Mitternacht GMT wieder möglich.");
        blocks << text;
    }
    if (!gone.isEmpty()) {
        blocks << tr("Ticker existiert nicht mehr bei %1 Papier(en) — bitte unter "
                     "\"Aktie editieren\" einen anderen wählen:")
                      .arg(gone.size())
                  + QLatin1Char('\n') + bulletList(gone);
    }
    if (blocks.isEmpty())
        return {};
    return blocks.join(QStringLiteral("\n\n"));
}

void MainWindow::checkTickerListAtStartup()
{
    if (!Database::instance().isOpen())
        return;

    // Währung der Tageswerte aus der Ticker-Liste (W8, v1.42.0) — vor der
    // Übersicht, damit sie schon den neuen Stand sieht.
    assignDailyValuesCurrencies();

    m_tickerHintPending  = false;
    m_tickerHintOverview = TickerListPanel::loadOverview();
    const TickerCatalog::Overview& view = m_tickerHintOverview;
    const bool hasKey = !AppSettings::instance().apiKeyEodhd().trimmed().isEmpty();
    const int  open   = view.neverSearched + view.needsSearch;

    // Status-Log: je Befund ein Eintrag (R1), immer — auch ohne Dialog.
    if (view.withoutIsin > 0) {
        addStatusMessage(tr("Ticker-Liste: %1 Papier(e) ohne gültige ISIN — bitte unter "
                            "\"Aktie editieren\" ergänzen.").arg(view.withoutIsin),
                         MessageType::Warning);
    }
    if (hasKey && open > 0) {
        addStatusMessage(tr("Ticker-Liste EODHD: %1 Papier(e) offen (%2 noch nie abgefragt, "
                            "%3 Kürzel beim Anbieter unbekannt) — \"API-Einstellungen\", "
                            "Reiter EODHD.")
                             .arg(open).arg(view.neverSearched).arg(view.needsSearch),
                         MessageType::Info);
    }
    if (view.tickerGone > 0) {
        addStatusMessage(tr("Ticker-Liste: Bei %1 Papier(en) existiert der gewählte Ticker "
                            "nicht mehr — bitte neu wählen.").arg(view.tickerGone),
                         MessageType::Warning);
    }

    const bool anything = view.withoutIsin > 0 || view.tickerGone > 0 || (hasKey && open > 0);
    if (!anything || !m_showStartupWarnings)
        return;

    if (hasKey && s_eodhdStatusQueryEnabled) {
        // Auf das Kontingent warten (queryEodhdStatus() folgt nach diesem
        // Aufruf bzw. läuft schon); onEodhdStatusQueried() zeigt den Hinweis.
        m_tickerHintPending = true;
        return;
    }
    QTimer::singleShot(0, this, [this]() { showTickerStartupHint(false, 0, 0, 0); });
}

void MainWindow::showTickerStartupHint(bool quotaOk, int usedToday, int dailyRateLimit,
                                       qint64 extraLimit)
{
    const TickerCatalog::Overview& view = m_tickerHintOverview;
    const bool hasKey    = !AppSettings::instance().apiKeyEodhd().trimmed().isEmpty();
    const bool searches  = hasKey && (view.neverSearched + view.needsSearch) > 0;
    const bool exhausted = quotaOk && TickerCatalog::quotaExhausted(usedToday, dailyRateLimit,
                                                                    extraLimit);
    const bool others    = view.withoutIsin > 0 || view.tickerGone > 0;

    // Kontingent erschöpft und nur offene Suchen: kein Dialog, der Eintrag
    // im Status-Log genügt (F1).
    if (!others && (!searches || exhausted))
        return;

    const QString message = buildTickerStartupMessage(view, searches, exhausted);
    if (message.isEmpty())
        return;

    const bool offerUpdate = searches && !exhausted;

    QDialog dialog(this);
    dialog.setWindowTitle(tr("Datenquellen prüfen"));
    dialog.setModal(true);
    auto* layout = new QVBoxLayout(&dialog);
    // Gruppenboxen "Hinweis" und "EODHD-Status" (Nessies Vorgabe 17.12.2026),
    // gebaut wie in OwnMessageBox. Der Status hat denselben Wortlaut wie im
    // Status-Log, nur die Warnfarben; ohne EODHD-Schlüssel gibt es ihn nicht.
    layout->addWidget(OwnMessageBox::createSectionBox({tr("Hinweis"), message, QColor()},
                                                      &dialog));
    if (hasKey) {
        QGroupBox* status = OwnMessageBox::createSectionBox(
            {tr("EODHD-Status"),
             TickerCatalog::quotaStatusText(quotaOk, usedToday, dailyRateLimit, extraLimit),
             quotaColor(quotaOk, usedToday, dailyRateLimit, extraLimit)},
            &dialog);
        status->setObjectName(QStringLiteral("tickerHintQuota"));
        layout->addWidget(status);
    }
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    QPushButton* update = nullptr;
    if (offerUpdate) {
        update = new QPushButton(IconProvider::icon(IconProvider::ButtonUpdateAll),
                                 tr("Ticker-Liste aktualisieren"), &dialog);
        buttons->addWidget(update);
        connect(update, &QPushButton::clicked, &dialog, &QDialog::accept);
    }
    auto* later = new QPushButton(offerUpdate ? tr("Später") : tr("OK"), &dialog);
    buttons->addWidget(later);
    connect(later, &QPushButton::clicked, &dialog, &QDialog::reject);
    (update ? update : later)->setDefault(true);
    layout->addLayout(buttons);

    if (dialog.exec() == QDialog::Accepted && offerUpdate)
        openApiSettings(ShareParsingType::ApiEodhd, /*startOpenTickerRun=*/true);
}

QColor MainWindow::messageColor(MessageType type)
{
    // Map MessageType to AppSettings color index:
    // 0=Start, 1=Info, 2=Warning, 3=Error, 4=FatalError, 5=Success
    int colorIndex = 1;
    switch (type) {
    case MessageType::Info:       colorIndex = 1; break;
    case MessageType::Success:    colorIndex = 5; break;
    case MessageType::Warning:    colorIndex = 2; break;
    case MessageType::Error:      colorIndex = 3; break;
    case MessageType::FatalError: colorIndex = 4; break;
    default:                      colorIndex = 1; break;
    }
    return AppSettings::instance().logColorAt(colorIndex);
}

void MainWindow::addStatusMessage(const QString& message, MessageType type)
{
    const QString colorName = messageColor(type).name();
    const QString timestamp = QTime::currentTime().toString(QStringLiteral("hh:mm:ss"));

    // Move cursor to end and insert colored HTML.
    // insertHtml() is used instead of append() because append() wraps each
    // call in its own paragraph block which resets inline color styles under
    // some Qt themes. insertHtml() with moveCursor(End) inserts the HTML
    // directly at the current position and reliably preserves inline styles.
    m_statusMessageText->moveCursor(QTextCursor::End);
    if (!m_statusMessageText->document()->isEmpty())
        m_statusMessageText->insertHtml(QStringLiteral("<br>"));
    m_statusMessageText->insertHtml(
        QStringLiteral("<span style=\"color:%1;\">%2 %3</span>")
            .arg(colorName,
                 timestamp.toHtmlEscaped(),
                 message.toHtmlEscaped()));
    m_statusMessageText->moveCursor(QTextCursor::End);
}


QString MainWindow::formatLastPortfolioUpdate() const
{
    ShareRepository shareRepo;
    const QString iso = shareRepo.maxLastInternetUpdate();
    if (iso.isEmpty())
        return tr("-");

    const QDateTime dt = QDateTime::fromString(iso, Qt::ISODate);
    if (!dt.isValid())
        return iso; // defensiver Fallback, analog zu formatDateTime() in PresenterShareDetails

    const QLocale locale;
    return locale.toString(dt, QLocale::ShortFormat);
}

QString MainWindow::formatSignedMoney(double value) const
{
    const QLocale locale;
    // Kein "+" bei exakt 0 (Nessies Vorgabe 02.08.2026) — QLocale::toString()
    // liefert für negative Werte bereits selbst ein "-", daher genügt hier
    // ein "value > 0.0"-Check statt ">= 0.0".
    return (value > 0.0 ? QStringLiteral("+") : QString())
         + locale.toString(value, 'f', 2) + QStringLiteral(" €");
}

QString MainWindow::colorizeToolTip(const QString& text, const QColor& color) const
{
    return QStringLiteral("<span style=\"color:%1;\">%2</span>").arg(color.name(), text);
}

QString MainWindow::formatSignedMoneyMaybeColored(double value, const QColor& color) const
{
    if (qFuzzyIsNull(value))
        return formatSignedMoney(value);
    return colorizeToolTip(formatSignedMoney(value), color);
}

void MainWindow::updatePortfolioLabel(int entryCount, const QString& lastUpdate)
{
    m_portfolioLabel->setText(
        tr("Portfolio-Übersicht ( Einträge: %1 ) / Letzte Aktualisierung: %2")
            .arg(entryCount)
            .arg(lastUpdate));
}

void MainWindow::clearPortfolioTables()
{
    m_finalValueTable->setRowCount(0);
    m_marketValueTable->setRowCount(0);
    // Clear footer contents but keep row structure
    for (int r = 0; r < m_finalValueFooter->rowCount(); ++r)
        for (int c = 0; c < m_finalValueFooter->columnCount(); ++c)
            if (auto* it = m_finalValueFooter->item(r, c)) it->setText(QString());
    for (int r = 0; r < m_marketValueFooter->rowCount(); ++r)
        for (int c = 0; c < m_marketValueFooter->columnCount(); ++c)
            if (auto* it = m_marketValueFooter->item(r, c)) it->setText(QString());
}

QString MainWindow::baseWindowTitle() const
{
    return tr("Share Portfolio Manager (Version %1)")
        .arg(QCoreApplication::applicationVersion());
}

// ── updateStatusBarPortfolio ──────────────────────────────────────────────────

void MainWindow::updateStatusBarPortfolio(const QString& portfolioPath)
{
    if (portfolioPath.isEmpty())
        m_portfolioPathLabel->setText(tr("Kein Portfolio geladen"));
    else
        m_portfolioPathLabel->setText(tr("Portfolio: %1").arg(portfolioPath));
}

// ── Slots ─────────────────────────────────────────────────────────────────────

void MainWindow::onNewPortfolio()
{
    // Let the user choose where to save the new portfolio
    const QString filePath = QFileDialog::getSaveFileName(
        this,
        tr("Neues Portfolio anlegen"),
        AppSettings::instance().portfolioPath(),
        tr("Portfolio-Datenbank (*.db);;Alle Dateien (*)"));

    if (filePath.isEmpty())
        return; // User cancelled

    // Close existing database if open
    if (Database::instance().isOpen()) {
        Database::instance().close();
        qInfo() << "[MainWindow] Closed current portfolio.";
    }

    // Open (create) the new database
    if (!Database::instance().open(filePath)) {
        OwnMessageBox::critical(this,
            tr("Fehler"),
            tr("Das neue Portfolio konnte nicht angelegt werden:\n\n%1").arg(filePath));
        qCritical() << "[MainWindow] Failed to create new portfolio:" << filePath;
        return;
    }

    // Persist the new path
    AppSettings::instance().setPortfolioPath(filePath);

    // Update UI
    clearPortfolioTables();
    updatePortfolioLabel(0);
    updateStatusBarPortfolio(filePath);

    // New empty portfolio: only Add is enabled — nothing to update yet
    m_actionAdd->setEnabled(true);
    m_actionRefreshAll->setEnabled(false);
    m_actionRefresh->setEnabled(false);
    m_actionEdit->setEnabled(false);
    m_actionDelete->setEnabled(false);

    addStatusMessage(tr("Neues Portfolio angelegt: %1").arg(filePath),
                     MessageType::Success);

    qInfo() << "[MainWindow] New portfolio created:" << filePath;
}

void MainWindow::onOpenPortfolio()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Portfolio öffnen"),
        AppSettings::instance().portfolioPath(),
        tr("Portfolio-Datenbank (*.db);;Alle Dateien (*)"));

    if (filePath.isEmpty())
        return; // User cancelled

    // Close existing database if open
    if (Database::instance().isOpen()) {
        Database::instance().close();
        qInfo() << "[MainWindow] Closed current portfolio.";
    }

    // Open the selected database
    if (!Database::instance().open(filePath)) {
        OwnMessageBox::critical(this,
            tr("Fehler"),
            tr("Das Portfolio konnte nicht geöffnet werden:\n\n%1").arg(filePath));
        qCritical() << "[MainWindow] Failed to open portfolio:" << filePath;
        return;
    }

    // Create a timestamped backup of the opened portfolio
    createBackup(filePath);

    // Persist the new path
    AppSettings::instance().setPortfolioPath(filePath);

    // Update UI
    updateStatusBarPortfolio(filePath);
    addStatusMessage(tr("Portfolio geöffnet: %1").arg(filePath),
                     MessageType::Success);
    populatePortfolioTables();

    // Depotnummern im alten Format (18.09.2026), siehe initialize().
    reportDepotNumberMigration();

    // Ticker-Liste und EODHD-Kontingent (v1.37.0), siehe initialize().
    checkTickerListAtStartup();
    queryEodhdStatus();

    qInfo() << "[MainWindow] Portfolio opened:" << filePath;
}

void MainWindow::populatePortfolioTables()
{
    clearPortfolioTables();

    // Jeder Neuaufbau der Tabellen bedeutet geänderte Datenlage — der Chart
    // rechnet beim nächsten Betreten seines Tabs neu, ebenso der Tab
    // "Depot- vs. Marktwert".
    invalidatePortfolioChart();
    invalidateCalculationOverview();

    ShareRepository shareRepo;
    const QList<ShareObject> shares = shareRepo.findAll();
    const int shareCount = shares.size();

    const QLocale locale;

    // Helper: create a colored two-line item
    auto makeTwoLine = [&](const QString& top,    const QColor& topColor,
                           const QString& bottom, const QColor& bottomColor) {
        auto* item = new QTableWidgetItem();
        item->setData(TwoLineRole::Top,         top);
        item->setData(TwoLineRole::Bottom,       bottom);
        item->setData(TwoLineRole::TopColor,     topColor);
        item->setData(TwoLineRole::BottomColor,  bottomColor);
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        return item;
    };

    // Helper: performance color — same green/red as the status message box
    // (AppSettings log colors: 5 = success green, 3 = error red).
    auto perfColor = [this](double value) -> QColor {
        if (value >  0.0) return AppSettings::instance().logColorAt(5);
        if (value <  0.0) return AppSettings::instance().logColorAt(3);
        return palette().color(QPalette::Text);          // neutral (theme-aware)
    };

    // Helper: pick development icon
    auto devIcon = [](double pct) -> QIcon {
        if (pct >  2.0)  return IconProvider::icon(IconProvider::PositivStrong);
        if (pct >  0.0)  return IconProvider::icon(IconProvider::PositivNormal);
        if (pct <  -2.0) return IconProvider::icon(IconProvider::NegativStrong);
        if (pct <  0.0)  return IconProvider::icon(IconProvider::NegativNormal);
        return IconProvider::icon(IconProvider::Neutral);
    };

    // Helper: update state icon from ShareObject
    auto stateIcon = [](const ShareObject& s) -> QIcon {
        using T = ShareUpdateType;
        switch (s.updateType()) {
        case T::Both:        return IconProvider::icon(IconProvider::StateUpdateBoth);
        case T::MarketPrice: return IconProvider::icon(IconProvider::StateUpdateMarket);
        case T::DailyValues: return IconProvider::icon(IconProvider::StateUpdateDaily);
        default:             return IconProvider::icon(IconProvider::StateNoUpdate);
        }
    };

    QList<ShareValues> allValues;
    allValues.reserve(shareCount);

    // Wird in der Schleife unten mitgefüllt, siehe
    // warnAboutSharesWithoutDailyValues(). ShareValues::volume ist bereits der
    // gehaltene Bestand (Käufe minus Verkäufe), es braucht also keine eigene
    // Abfrage — nur diese eine Zuweisung je Aktie.
    m_sharesMissingDailyValues.clear();

    for (const ShareObject& share : shares) {
        const ShareValues v = ShareCalculator::compute(
            share.guid(), share.curPrice(), share.prevDayPrice());
        allValues.append(v);

        if (!ShareUpdateRules::isUpdateTypeAllowed(share.updateType(), v.volume)) {
            m_sharesMissingDailyValues.append(
                ShareUpdateRules::ShareState{ share.guid(),
                                              share.wkn(),
                                              share.name(),
                                              share.updateType(),
                                              v.volume });
        }

        const QColor neutral = palette().color(QPalette::Text);
        QColor muted = neutral;
        muted.setAlpha(140); // dimmed toward background, works in light + dark

        // ── Formatted strings ─────────────────────────────────────────────
        const QString curPriceStr   = ValueFormatter::formatPrice(v.curPrice)
                                    + QStringLiteral(" €");
        const QString prevPriceStr  = ValueFormatter::formatPrice(v.prevDayPrice)
                                    + QStringLiteral(" €");
        const QString prevDiffStr   = (v.prevDayDiff >= 0 ? QStringLiteral("+") : QString())
                                    + ValueFormatter::formatPrice(v.prevDayDiff)
                                    + QStringLiteral(" €");
        const QString prevPctStr    = (v.prevDayPct >= 0 ? QStringLiteral("+") : QString())
                                    + locale.toString(v.prevDayPct, 'f', 2)
                                    + QStringLiteral(" %");
        const QString purchaseStr   = locale.toString(v.purchaseValue, 'f', 2)
                                    + QStringLiteral(" €");
        const QString curValueStr   = locale.toString(v.curValue, 'f', 2)
                                    + QStringLiteral(" €");
        // Seit 21.12.2026 mit fuenf Nachkommastellen wie ueberall (vorher
        // zwei, mit vier Stellen nur im Vortag-Tooltip). Siehe
        // ValueFormatter::kVolumeDecimals.
        const QString volumeStr     = ValueFormatter::formatVolume(v.volume);
        const QString brokerDivStr  = locale.toString(v.totalBrokerage, 'f', 2)
                                    + QStringLiteral(" €");
        const QString dividendStr   = locale.toString(v.totalDividend, 'f', 2)
                                    + QStringLiteral(" €");
        const QString cProfitStr    = locale.toString(v.completeProfitLoss, 'f', 2)
                                    + QStringLiteral(" €");
        const QString cProfitPctStr = locale.toString(v.completeProfitPct, 'f', 2)
                                    + QStringLiteral(" %");
        const QString cPurchaseStr  = locale.toString(v.completePurchase, 'f', 2)
                                    + QStringLiteral(" €");
        const QString cCurValueStr  = locale.toString(v.completeCurValue, 'f', 2)
                                    + QStringLiteral(" €");

        // ── Depotwert-Tab ──────────────────────────────────────────────────
        const int fr = m_finalValueTable->rowCount();
        m_finalValueTable->insertRow(fr);
        m_finalValueTable->setRowHeight(fr, 38);

        // Icon
        auto* iconItemF = new QTableWidgetItem();
        iconItemF->setIcon(stateIcon(share));
        iconItemF->setData(Qt::UserRole, share.guid());
        iconItemF->setFlags(iconItemF->flags() & ~Qt::ItemIsEditable);

        // WKN
        auto* wknItemF = new QTableWidgetItem(share.wkn());
        wknItemF->setData(Qt::UserRole, share.guid());
        wknItemF->setTextAlignment(Qt::AlignCenter);

        // Name
        auto* nameItemF = new QTableWidgetItem(share.name());

        // Volume
        auto* volItemF = new QTableWidgetItem(volumeStr);
        volItemF->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        // Kosten / Dividenden (2-line)
        auto* bdItemF = makeTwoLine(brokerDivStr, neutral,
                                    dividendStr,  neutral);

        // Preis (2-line)
        auto* priceItemF = makeTwoLine(curPriceStr,  neutral,
                                       prevPriceStr, neutral);

        // PrevDay chart icon
        auto* prevChartItemF = new QTableWidgetItem();
        prevChartItemF->setIcon(devIcon(v.prevDayPct));
        prevChartItemF->setFlags(prevChartItemF->flags() & ~Qt::ItemIsEditable);

        // Vortag (2-line, colored)
        auto* prevDayItemF = makeTwoLine(prevDiffStr, perfColor(v.prevDayDiff),
                                         prevPctStr,  perfColor(v.prevDayPct));
        // Feature 02.08.2026: Tooltip zeigt die Gesamtänderung (Tagesänderung
        // pro Aktie x aktuell gehaltene Anteile) statt der Pro-Aktie-Änderung —
        // dieselbe Formel wie ShareDetailsForm-Vortag-Box
        // (PresenterShareDetails::buildVortagBox()), hier direkt über
        // ShareCalculator::roundAway() statt der dortigen DB-freien Kopie, da
        // MainWindow ShareCalculator.cpp ohnehin schon linkt.
        // Identisch für Depotwert- und Marktwert-Tab (Anteile/Vortagsdiff sind
        // unabhängig vom Brokerage), daher nur einmal berechnet und unten für
        // prevDayItemM wiederverwendet.
        const double prevDayTotal = ShareCalculator::roundAway(v.volume * v.prevDayDiff);
        // Farbe richtet sich nach dem TOTAL, nicht nach der reinen Kursbewegung
        // (Nessies Vorgabe 02.08.2026): hält man 0 Anteile, ist das Ergebnis 0
        // und damit neutral, auch wenn sich der Kurs bewegt hat — umgekehrt
        // genauso neutral, wenn sich der Kurs nicht bewegt hat, auch bei
        // gehaltenen Anteilen. perfColor(0.0) liefert bereits neutral/schwarz,
        // die Fallunterscheidung ergibt sich also allein aus prevDayTotal.
        const QColor prevDayColor = perfColor(prevDayTotal);
        // Der Tooltip zeigt die Anteile genau wie die Anteile-Spalte
        // (volumeStr). Bis 21.12.2026 hatte er eigene vier Nachkommastellen,
        // weil die Spalte nur zwei zeigte (Nessies Vorgabe 02.08.2026: die
        // Rechnung Stk. x Kurswert-Entw. muss von Auge zum Ergebnis passen).
        // Seit beide formatVolume() nutzen, ist die Sonderbehandlung
        // ueberfluessig.
        // Vierter Anlauf (Nessies Vorgabe 02.08.2026): der Pro-Stück-Wert
        // wird jetzt DOCH wieder eingefärbt — nach seinem EIGENEN Vorzeichen
        // (perfColor(v.prevDayDiff)), unabhängig von der Farbe des
        // Gesamtergebnisses (die weiterhin nach prevDayTotal geht). Beide
        // Werte nutzen denselben Zero-Aware-Helfer, zeigen also bei 0 jeweils
        // schwarzen Text ohne "+".
        // Kurs-Skala statt Geld-Skala (05.09.2026) — der Wert je Stueck muss
        // dieselbe Genauigkeit haben wie die Kursspalte darueber, sonst
        // stimmt die im Tooltip gezeigte Multiplikation nicht.
        const QString coloredDiffStr =
            qFuzzyIsNull(v.prevDayDiff)
                ? formatSignedPrice(v.prevDayDiff)
                : colorizeToolTip(formatSignedPrice(v.prevDayDiff),
                                  perfColor(v.prevDayDiff));
        // Layout (Nessies Vorgabe 02.08.2026): Zeile 1 nur die Beschriftung
        // (kein Wert — der stand vorher bereits in Zeile 2 und wurde damit
        // doppelt angezeigt), Zeile 2 der Rechenweg, beide Werte farbig nach
        // ihrem jeweils eigenen Vorzeichen. `white-space:nowrap` verhindert
        // einen Zeilenumbruch in Zeile 2 — ohne das bricht Qt die Rich-Text-
        // Zeile sonst an der verfügbaren Tooltip-Breite um.
        const QString prevDayTotalTooltip =
            tr("<div style=\"white-space:nowrap;\">Gesamtänderung Aktie:<br>"
               "%1 Stk. × %2 = %3</div>")
                .arg(volumeStr, coloredDiffStr,
                     formatSignedMoneyMaybeColored(prevDayTotal, prevDayColor));
        prevDayItemF->setToolTip(prevDayTotalTooltip);
        // Nessies Vorgabe 02.08.2026: derselbe Tooltip auch auf der
        // Piktogramm-Spalte davor (Entwicklungs-Pfeil-Icon), nicht nur auf
        // "Vortag" selbst.
        prevChartItemF->setToolTip(prevDayTotalTooltip);

        // Depotwert-specific strings (WITH brokerage)
        const QString profitFinalStr    = locale.toString(v.profitLossFinal, 'f', 2)
                                        + QStringLiteral(" €");
        const QString profitFinalPctStr = locale.toString(v.profitLossPctFinal, 'f', 2)
                                        + QStringLiteral(" %");
        const QString purchaseFinalStr  = locale.toString(v.purchaseValueFinal, 'f', 2)
                                        + QStringLiteral(" €");

        // Aktuelle Entwicklung (2-line, colored)
        auto* perfItemF = makeTwoLine(profitFinalStr,    perfColor(v.profitLossFinal),
                                      profitFinalPctStr, perfColor(v.profitLossPctFinal));

        // Einzahlung / Marktwert (2-line) — Einzahlung WITH brokerage, Marktwert = curValue
        auto* pvItemF = makeTwoLine(purchaseFinalStr, neutral,
                                    curValueStr, neutral);

        // Complete chart icon
        auto* cChartItemF = new QTableWidgetItem();
        cChartItemF->setIcon(devIcon(v.completeProfitPct));
        cChartItemF->setFlags(cChartItemF->flags() & ~Qt::ItemIsEditable);

        // Komplette Entwicklung (2-line, colored)
        auto* cPerfItemF = makeTwoLine(cProfitStr,    perfColor(v.completeProfitLoss),
                                       cProfitPctStr, perfColor(v.completeProfitPct));

        // Kpl. Einzahlung / Kpl. Marktwert (2-line)
        auto* cPvItemF = makeTwoLine(cPurchaseStr, neutral,
                                     cCurValueStr, neutral);

        using FC = FinalValueColumn;
        m_finalValueTable->setItem(fr, static_cast<int>(FC::Icon),                     iconItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::Wkn),                      wknItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::Name),                     nameItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::Volume),                   volItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::BrokerageDividend),        bdItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::Price),                    priceItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::PrevDayChart),             prevChartItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::PrevDay),                  prevDayItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::Performance),              perfItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::PurchaseFinalValue),       pvItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::CompleteChart),            cChartItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::CompletePerformance),      cPerfItemF);
        m_finalValueTable->setItem(fr, static_cast<int>(FC::CompletePurchaseFinalValue), cPvItemF);

        // ── Marktwert-Tab ──────────────────────────────────────────────────
        const int mr = m_marketValueTable->rowCount();
        m_marketValueTable->insertRow(mr);
        m_marketValueTable->setRowHeight(mr, 38);

        auto* iconItemM = new QTableWidgetItem();
        iconItemM->setIcon(stateIcon(share));
        iconItemM->setData(Qt::UserRole, share.guid());
        iconItemM->setFlags(iconItemM->flags() & ~Qt::ItemIsEditable);

        auto* wknItemM = new QTableWidgetItem(share.wkn());
        wknItemM->setData(Qt::UserRole, share.guid());
        wknItemM->setTextAlignment(Qt::AlignCenter);

        auto* nameItemM  = new QTableWidgetItem(share.name());
        auto* volItemM   = new QTableWidgetItem(volumeStr);
        volItemM->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);

        // Marktwert-specific strings
        const QString profitMStr     = locale.toString(v.profitLoss, 'f', 2)
                                     + QStringLiteral(" €");
        const QString profitMPctStr  = locale.toString(v.profitLossPct, 'f', 2)
                                     + QStringLiteral(" %");

        auto* priceItemM = makeTwoLine(curPriceStr, neutral, prevPriceStr, neutral);
        auto* prevChartItemM = new QTableWidgetItem();
        prevChartItemM->setIcon(devIcon(v.prevDayPct));
        prevChartItemM->setFlags(prevChartItemM->flags() & ~Qt::ItemIsEditable);
        prevChartItemM->setToolTip(prevDayTotalTooltip);
        auto* prevDayItemM   = makeTwoLine(prevDiffStr, perfColor(v.prevDayDiff),
                                           prevPctStr,  perfColor(v.prevDayPct));
        prevDayItemM->setToolTip(prevDayTotalTooltip);
        // Aktuelle Entwicklung: profitLoss per buy (no brokerage)
        auto* perfItemM      = makeTwoLine(profitMStr,    perfColor(v.profitLoss),
                                           profitMPctStr, perfColor(v.profitLossPct));
        // Einzahlung (upper) = purchaseValue, Marktwert (lower) = reiner Marktwert (curValue)
        auto* pvItemM        = makeTwoLine(purchaseStr, neutral, curValueStr, neutral);

        // Marktwert complete columns (brokerage-free)
        const QString cProfitMStr    = locale.toString(v.completeProfitLossMarket, 'f', 2)
                                     + QStringLiteral(" €");
        const QString cProfitMPctStr = locale.toString(v.completeProfitPctMarket, 'f', 2)
                                     + QStringLiteral(" %");
        const QString cPurchaseMStr  = locale.toString(v.completePurchaseMarket, 'f', 2)
                                     + QStringLiteral(" €");
        const QString cCurValueMStr  = locale.toString(v.completeCurValueMarket, 'f', 2)
                                     + QStringLiteral(" €");

        auto* cChartItemM = new QTableWidgetItem();
        cChartItemM->setIcon(devIcon(v.completeProfitPctMarket));
        cChartItemM->setFlags(cChartItemM->flags() & ~Qt::ItemIsEditable);
        auto* cPerfItemM  = makeTwoLine(cProfitMStr,    perfColor(v.completeProfitLossMarket),
                                        cProfitMPctStr, perfColor(v.completeProfitPctMarket));
        auto* cPvItemM    = makeTwoLine(cPurchaseMStr, neutral, cCurValueMStr, neutral);

        using MC = MarketValueColumn;
        m_marketValueTable->setItem(mr, static_cast<int>(MC::Icon),                iconItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::Wkn),                 wknItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::Name),                nameItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::Volume),              volItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::Price),               priceItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::PrevDayChart),        prevChartItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::PrevDay),             prevDayItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::Performance),         perfItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::PurchaseMarketValue), pvItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::CompleteChart),               cChartItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::CompletePerformance),         cPerfItemM);
        m_marketValueTable->setItem(mr, static_cast<int>(MC::CompletePurchaseMarketValue), cPvItemM);
    }

    updatePortfolioFooters(allValues);
    updatePortfolioLabel(shareCount, formatLastPortfolioUpdate());

    m_actionAdd->setEnabled(true);
    m_actionRefreshAll->setEnabled(shareCount > 0);
    m_actionEdit->setEnabled(false);
    m_actionDelete->setEnabled(false);
    m_actionRefresh->setEnabled(false);
}

// ── updateTypeLabel ───────────────────────────────────────────────────────────

QString MainWindow::updateTypeLabel(ShareUpdateType type)
{
    switch (type) {
    case ShareUpdateType::None:        return tr("Keine");
    case ShareUpdateType::MarketPrice: return tr("Markt-Preis");
    case ShareUpdateType::DailyValues: return tr("Tages-Werte");
    case ShareUpdateType::Both:        return tr("Beide");
    }
    return tr("Unbekannt");
}

// ── buildDailyValuesWarningMessage ────────────────────────────────────────────

QString MainWindow::buildDailyValuesWarningMessage(
    const QList<ShareUpdateRules::ShareState>& shares)
{
    if (shares.isEmpty())
        return QString();

    QStringList lines;
    lines.reserve(shares.size());
    for (const ShareUpdateRules::ShareState& s : shares) {
        lines.append(tr("• %1 (%2) — Update-Typ: %3")
                     .arg(s.name, s.wkn, updateTypeLabel(s.updateType)));
    }

    return tr("Die folgenden Aktien haben Anteile im Bestand, rufen aber keine "
              "Tageswerte ab:\n\n%1\n\n"
              "Ohne Tageswert-Historie fehlt diesen Aktien die Kursvergangenheit. "
              "Im Depotwert-Chart und im Marktwert-Chart werden sie deshalb nur "
              "mit den Kursen ihrer eigenen Käufe und Verkäufe und dem aktuellen "
              "Kurs bewertet — dazwischen zeigt der Verlauf für diese Positionen "
              "nur eine Näherung.\n\n"
              "Bitte den Update-Typ dieser Aktien auf \"Beide\" oder "
              "\"Tages-Werte\" umstellen (Aktie editieren) und anschließend eine "
              "Aktualisierung durchführen. Je länger damit gewartet wird, desto "
              "mehr Historie liefert die Quelle rückwirkend nicht mehr — die "
              "fehlenden Tage sind dann dauerhaft verloren.")
        .arg(lines.join(QStringLiteral("\n")));
}

// ── buildDepotNumberMigrationMessage ──────────────────────────────────────────

QString MainWindow::buildDepotNumberMigrationMessage(const DepotNumberMigrationReport& report)
{
    if (!report.attempted)
        return QString();

    const QString counts =
        tr("%1 Käufe, %2 Verkäufe, %3 Dividenden")
            .arg(report.buys).arg(report.sales).arg(report.dividends);

    QStringList examples;
    for (auto it = report.replacements.cbegin(); it != report.replacements.cend(); ++it)
        examples.append(QStringLiteral("    „%1“  →  „%2“").arg(it.key(), it.value()));

    if (!report.succeeded) {
        QString text = tr(
            "Im Portfolio wurden Depotnummern im alten Format gefunden "
            "(%1), die nicht umgestellt werden konnten.\n\n"
            "Fehler: %2\n\n"
            "Das Portfolio ist unverändert. Solange die Umstellung aussteht, "
            "finden die Bestandsprüfung bei Dividenden und die Zuordnung von "
            "Käufen beim Verkauf diese Einträge nicht. Beim nächsten Öffnen "
            "des Portfolios wird die Umstellung erneut versucht.")
            .arg(counts, report.errorText);
        if (!report.backupPath.isEmpty())
            text += tr("\n\nEine Sicherung wurde bereits angelegt:\n%1").arg(report.backupPath);
        return text;
    }

    QString text = tr(
        "Beim Öffnen des Portfolios wurden Depotnummern vereinheitlicht.\n\n"
        "Betroffen: %1.\n\n"
        "Warum:\n"
        "Ältere Einträge, vor allem aus dem Import der früheren Anwendung, "
        "enthielten neben der Depotnummer auch den Namen der Bank. Die "
        "Depotnummer ist aber der eindeutige Schlüssel eines Depots. Die "
        "Bestandsprüfung bei Dividenden und die Zuordnung von Käufen beim "
        "Verkauf (FIFO) haben diese Einträge deshalb nicht gefunden.\n\n"
        "Wie:\n"
        "Übernommen wurde nur die Nummer vor dem Bindestrich:\n%2\n\n"
        "Stückzahlen, Kurse, Daten und alle übrigen Belegwerte sind "
        "unverändert.")
        .arg(counts, examples.join(QLatin1Char('\n')));

    if (!report.backupPath.isEmpty())
        text += tr("\n\nDer vorherige Stand wurde gesichert unter:\n%1").arg(report.backupPath);

    return text;
}

// ── reportDepotNumberMigration ────────────────────────────────────────────────

void MainWindow::reportDepotNumberMigration()
{
    const DepotNumberMigrationReport report = Database::instance().depotNumberMigrationReport();
    if (!report.attempted)
        return;

    // Immer in den Meldungsbereich — auch ohne Start-Dialoge und auch
    // nachdem der Dialog geschlossen wurde, bleibt so sichtbar, was mit den
    // Daten passiert ist.
    if (report.succeeded) {
        addStatusMessage(tr("Depotnummern vereinheitlicht: %n Datensatz/Datensätze umgestellt.",
                            nullptr, report.total()),
                         MessageType::Info);
    } else {
        addStatusMessage(tr("Depotnummern konnten nicht vereinheitlicht werden: %1")
                             .arg(report.errorText),
                         MessageType::Warning);
    }
    if (!report.backupPath.isEmpty()) {
        addStatusMessage(tr("Sicherung vor der Umstellung: %1").arg(report.backupPath),
                         MessageType::Info);
    }

    if (!m_showStartupWarnings)
        return;

    // Verzögert, gleiche Begründung wie bei den übrigen Start-Hinweisen in
    // initialize(): erst das fertig gezeichnete Hauptfenster, dann der Dialog.
    const QString message = buildDepotNumberMigrationMessage(report);
    const bool    ok      = report.succeeded;
    QTimer::singleShot(0, this, [this, message, ok]() {
        if (ok)
            OwnMessageBox::information(this, tr("Depotnummern vereinheitlicht"), message);
        else
            OwnMessageBox::critical(this, tr("Depotnummern nicht umgestellt"), message);
    });
}

// ── warnAboutSharesWithoutDailyValues ─────────────────────────────────────────

void MainWindow::warnAboutSharesWithoutDailyValues()
{
    // Bewusst dünn gehalten: alles Prüfbare steckt in
    // buildDailyValuesWarningMessage(). Was hier bleibt, ist nur noch das
    // Öffnen des modalen Dialogs — und modale exec()-Pfade automatisiert
    // dieses Projekt generell nicht (siehe openCaptureDialog()).
    const QString message =
        buildDailyValuesWarningMessage(m_sharesMissingDailyValues);
    if (message.isEmpty())
        return;

    OwnMessageBox::information(this, tr("Tageswert-Historie fehlt"), message);

    // Zusätzlich in den Meldungsbereich, damit der Hinweis nach dem Schließen
    // des Dialogs nicht spurlos verschwindet.
    addStatusMessage(tr("%n Aktie(n) mit Bestand rufen keine Tageswerte ab und fehlen "
                        "im Depotwert-Chart und im Marktwert-Chart.", nullptr,
                        m_sharesMissingDailyValues.size()),
                     MessageType::Warning);
}

// ── buildSplitAuditWarningMessage ────────────────────────────────────────

QString MainWindow::buildSplitAuditWarningMessage(
    const QList<SplitAuditWarning>& warnings)
{
    if (warnings.isEmpty())
        return QString();

    const QLocale locale;
    QStringList flagLines;
    QStringList ratioLines;

    for (const SplitAuditWarning& w : warnings) {
        const SplitAudit::Discrepancy& d = w.discrepancy;
        const QString head = tr("%1 (%2), Split %3")
            .arg(w.shareName, w.wkn, ShareSplitHint::describeSplit(d.split));

        switch (d.kind) {
        case SplitAudit::Kind::AdjustmentFlag: {
            const QString storedLabel = d.split.pricesAdjusted()
                ? tr("gespeichert: bereinigt")
                : tr("gespeichert: unbereinigt");
            const QString detectedLabel =
                (d.outcome.result == SplitPriceJumpDetector::Result::Adjusted)
                    ? tr("erkannt: bereinigt")
                    : tr("erkannt: unbereinigt");

            flagLines.append(tr("• %1 — %2, aber %3 (%4: %5 → %6: %7)")
                             .arg(head, storedLabel, detectedLabel)
                             .arg(locale.toString(d.outcome.dateBefore, QLocale::ShortFormat),
                                  ValueFormatter::formatPrice(d.outcome.priceBefore))
                             .arg(locale.toString(d.outcome.dateAfter, QLocale::ShortFormat),
                                  ValueFormatter::formatPrice(d.outcome.priceAfter)));
            break;
        }

        case SplitAudit::Kind::RatioFromPrices:
            ratioLines.append(tr("• %1 — der Kurssprung um den Ex-Tag passt eher zu %2 "
                                 "(%3: %4 → %5: %6)")
                              .arg(head, describeFactorAsRatio(d.outcome.impliedFactor))
                              .arg(locale.toString(d.outcome.dateBefore, QLocale::ShortFormat),
                                   ValueFormatter::formatPrice(d.outcome.priceBefore))
                              .arg(locale.toString(d.outcome.dateAfter, QLocale::ShortFormat),
                                   ValueFormatter::formatPrice(d.outcome.priceAfter)));
            break;

        case SplitAudit::Kind::RatioFromHoldings: {
            const QString depot = d.conflict.depotNumber.isEmpty()
                ? tr("ohne Depotnummer")
                : tr("Depot %1").arg(d.conflict.depotNumber);
            const double proposed = (d.conflict.suspicion.proposedRatioOld > 0.0)
                ? d.conflict.suspicion.proposedRatioNew / d.conflict.suspicion.proposedRatioOld
                : 0.0;

            ratioLines.append(tr("• %1 — bis zum %2 sind %3 Stk. verkauft, gekauft wurden "
                                 "nur %4 Stk. (%5). Mit %6 ginge die Rechnung exakt auf.")
                              .arg(head,
                                   locale.toString(d.conflict.conflictDate, QLocale::ShortFormat),
                                   ValueFormatter::formatVolume(d.conflict.requiredToday),
                                   ValueFormatter::formatVolume(d.conflict.availableToday),
                                   depot,
                                   describeFactorAsRatio(proposed)));
            break;
        }
        }
    }

    QStringList blocks;

    if (!flagLines.isEmpty()) {
        blocks.append(tr("Bei den folgenden Splits weicht der gespeicherte "
                         "Bereinigungs-Zustand von dem ab, was die aktuelle "
                         "Kurshistorie um den Ex-Tag zeigt:\n\n%1\n\n"
                         "Das kann bedeuten, dass die Kursquelle die Historie inzwischen "
                         "anders liefert als beim Erfassen des Splits.")
                      .arg(flagLines.join(QStringLiteral("\n"))));
    }

    if (!ratioLines.isEmpty()) {
        blocks.append(tr("Bei den folgenden Splits spricht die Datenlage gegen das "
                         "eingetragene Verhältnis:\n\n%1\n\n"
                         "Bankmitteilungen nennen das Zuteilungsverhältnis häufig als "
                         "\"1:19\" — das sind die ZUSÄTZLICHEN Stücke je gehaltenem Stück, "
                         "nicht das von der Anwendung erwartete Umrechnungsverhältnis "
                         "(20:1).")
                      .arg(ratioLines.join(QStringLiteral("\n"))));
    }

    // Der Schlusssatz steht einmal am Ende und nicht je Block: er gilt für
    // beide gleichermassen, und zweimal derselbe Hinweis liest sich wie ein
    // Fehler in der Meldung.
    blocks.append(tr("Bitte im Split-Dialog der jeweiligen Aktie (Stift-Button "
                     "\"Splits\") gegenprüfen und bei Bedarf korrigieren — "
                     "automatisch geändert wird hier nichts."));

    return blocks.join(QStringLiteral("\n\n"));
}

// ── describeFactorAsRatio ─────────────────────────────────────────────────────

QString MainWindow::describeFactorAsRatio(double factor)
{
    if (factor <= 0.0)
        return QString();

    const QLocale locale;
    // Faktor >= 1 ist ein normaler Split ("20:1"), darunter ein
    // Reverse-Split, den man als "1:10" schreibt. Dieselbe Schreibweise wie
    // PresenterShareSplitEdit::describeImpliedRatio() — hier eine eigene
    // Fassung, weil MainWindow den Presenter nicht kennt und ihn fuer eine
    // Formatierung nicht kennen sollte.
    if (factor >= 1.0)
        return locale.toString(factor, 'f', 0) + QStringLiteral(":1");

    return QStringLiteral("1:") + locale.toString(1.0 / factor, 'f', 0);
}

// ── populateSplitAuditWarnings ───────────────────────────────────────────

void MainWindow::populateSplitAuditWarnings()
{
    m_splitAuditWarnings.clear();

    ShareRepository shareRepo;
    ShareSplitRepository splitRepo;
    DailyValuesRepository dvRepo;
    BuyRepository buyRepo;
    SaleRepository saleRepo;

    for (const ShareObject& share : shareRepo.findAll()) {
        const QList<ShareSplitObject> splits = splitRepo.findByShare(share.guid());
        if (splits.isEmpty())
            continue; // Aktien ohne Split sind für diese Prüfung irrelevant.

        // Käufe und Verkäufe für die Bestandsprüfung (Punkt 4). Sie stehen
        // hinter der Splits-Abfrage, damit Aktien ohne Split gar nicht erst
        // dafür bezahlen — das ist die Mehrheit.
        const QList<DailyValuesObject> dailyValues = dvRepo.findByShare(share.guid());
        const QList<SplitAudit::Discrepancy> found = SplitAudit::check(
            splits, dailyValues,
            buyRepo.findByShare(share.guid()), saleRepo.findByShare(share.guid()));

        for (const SplitAudit::Discrepancy& d : found) {
            m_splitAuditWarnings.append(
                SplitAuditWarning{ share.name(), share.wkn(), d });
        }
    }
}

// ── refreshSplitAuditWarningsForShare ────────────────────────────────────

int MainWindow::refreshSplitAuditWarningsForShare(const QString& shareGuid,
                                                        const QString& shareName,
                                                        const QString& wkn)
{
    // Vorherige Einträge dieser Aktie entfernen — sie könnten durch den
    // gerade abgeschlossenen Tageswert-Abruf überholt sein (Widerspruch
    // behoben oder neu entstanden).
    for (int i = m_splitAuditWarnings.size() - 1; i >= 0; --i) {
        if (m_splitAuditWarnings.at(i).discrepancy.split.shareGuid() == shareGuid)
            m_splitAuditWarnings.removeAt(i);
    }

    ShareSplitRepository splitRepo;
    const QList<ShareSplitObject> splits = splitRepo.findByShare(shareGuid);
    if (splits.isEmpty())
        return 0;

    DailyValuesRepository dvRepo;
    BuyRepository         buyRepo;
    SaleRepository        saleRepo;
    const QList<DailyValuesObject> dailyValues = dvRepo.findByShare(shareGuid);
    // Die Bestandsprüfung hängt nicht an Kursdaten und könnte hier entfallen.
    // Sie läuft trotzdem mit: sonst bliebe ein Bestandsbefund stehen, den ein
    // zwischenzeitlich korrigierter Split längst aufgelöst hat.
    const QList<SplitAudit::Discrepancy> found = SplitAudit::check(
        splits, dailyValues,
        buyRepo.findByShare(shareGuid), saleRepo.findByShare(shareGuid));

    for (const SplitAudit::Discrepancy& d : found)
        m_splitAuditWarnings.append(SplitAuditWarning{ shareName, wkn, d });

    return found.size();
}

// ── warnAboutSplitAuditFindings ─────────────────────────────────────

void MainWindow::warnAboutSplitAuditFindings()
{
    // Bewusst dünn gehalten, gleiche Begründung wie
    // warnAboutSharesWithoutDailyValues() oben.
    const QString message = buildSplitAuditWarningMessage(m_splitAuditWarnings);
    if (message.isEmpty())
        return;

    OwnMessageBox::information(this, tr("Splits prüfen"), message);

    addStatusMessage(tr("%n auffällige(r) Split(s) gefunden.",
                        nullptr, m_splitAuditWarnings.size()),
                     MessageType::Warning);
}

void MainWindow::onSaveAsPortfolio()
{
    const QString currentPath = AppSettings::instance().portfolioPath();

    const QString filePath = QFileDialog::getSaveFileName(
        this,
        tr("Portfolio speichern unter"),
        currentPath,
        tr("Portfolio-Datenbank (*.db);;Alle Dateien (*)"));

    if (filePath.isEmpty())
        return; // User cancelled

    if (filePath == currentPath) {
        OwnMessageBox::information(this,
            tr("Hinweis"),
            tr("Das Portfolio ist bereits unter diesem Namen gespeichert."));
        return;
    }

    // Copy current database file to new location
    if (QFile::exists(filePath))
        QFile::remove(filePath);

    if (!QFile::copy(currentPath, filePath)) {
        OwnMessageBox::critical(this,
            tr("Fehler"),
            tr("Das Portfolio konnte nicht gespeichert werden:\n\n%1").arg(filePath));
        return;
    }

    // Switch to the new file
    Database::instance().close();
    AppSettings::instance().setPortfolioPath(filePath);
    Database::instance().open(filePath);
    updateStatusBarPortfolio(filePath);

    addStatusMessage(tr("Portfolio gespeichert unter: %1").arg(filePath),
                     MessageType::Success);

    qInfo() << "[MainWindow] Portfolio saved as:" << filePath;
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onAddShare()
{
    ViewShareAdd dlg(&m_documentsConfig, this);
    dlg.setNetworkAccessManager(m_networkManagerForTesting);
    const bool accepted = (dlg.exec() == QDialog::Accepted);
    reportDataSourceActivity(dlg.dataSourceActivityLog(), dlg.dataSourceActivityProblems(),
                             dlg.dataSourceUsedNetwork());
    if (accepted) {
        addStatusMessage(
            tr("Aktie \"%1\" (%2) wurde erfolgreich hinzugefügt.")
                .arg(dlg.name().trimmed(), dlg.wkn().trimmed()),
            MessageType::Success);
        populatePortfolioTables();
    } else {
        addStatusMessage(
            tr("Aktie hinzufügen wurde abgebrochen."),
            MessageType::Info);
    }
}

void MainWindow::onEditShare()
{
    // Find the selected row in whichever table is currently active
    QTableWidget* table = nullptr;
    int row = -1;

    if (m_finalValueTable->selectionModel()->hasSelection()) {
        table = m_finalValueTable;
        row   = m_finalValueTable->currentRow();
    } else if (m_marketValueTable->selectionModel()->hasSelection()) {
        table = m_marketValueTable;
        row   = m_marketValueTable->currentRow();
    }

    if (!table || row < 0)
        return;

    // The GUID is stored in the WKN cell (column 0) via Qt::UserRole
    QTableWidgetItem* wknItem = table->item(row, 0);
    if (!wknItem)
        return;

    const QString shareGuid = wknItem->data(Qt::UserRole).toString();
    if (shareGuid.isEmpty())
        return;

    ViewShareEdit dlg(shareGuid, &m_documentsConfig, this);
    // Kopier-Knöpfe im Dialog (13.12.2026): jeder kopierte Wert landet als
    // Eintrag im Status-Log (Nessies Vorgabe).
    connect(&dlg, &ViewShareEdit::valueCopied, this, [this](const QString& value) {
        addStatusMessage(tr("Wert in die Zwischenablage kopiert: %1").arg(value),
                         MessageType::Info);
    });
    dlg.setNetworkAccessManager(m_networkManagerForTesting);
    const bool accepted = (dlg.exec() == QDialog::Accepted);
    reportDataSourceActivity(dlg.dataSourceActivityLog(), dlg.dataSourceActivityProblems(),
                             dlg.dataSourceUsedNetwork());
    if (accepted) {
        addStatusMessage(tr("Aktie wurde gespeichert."), MessageType::Success);
        populatePortfolioTables();
        if (dlg.refetchDailyValuesRequested())
            refetchDailyValues(shareGuid);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onDeleteShare()
{
    // Find the selected row in whichever table is currently active
    QTableWidget* table = nullptr;
    int row = -1;

    if (m_finalValueTable->selectionModel()->hasSelection()) {
        table = m_finalValueTable;
        row   = m_finalValueTable->currentRow();
    } else if (m_marketValueTable->selectionModel()->hasSelection()) {
        table = m_marketValueTable;
        row   = m_marketValueTable->currentRow();
    }

    if (!table || row < 0)
        return;

    // GUID and display name from the selected row
    QTableWidgetItem* wknItem  = table->item(row, 0);
    QTableWidgetItem* nameItem = table->item(row, 1);
    if (!wknItem || !nameItem)
        return;

    const QString shareGuid = wknItem->data(Qt::UserRole).toString();
    const QString shareName = nameItem->text();
    if (shareGuid.isEmpty())
        return;

    // Confirmation dialog
    const bool confirmed = OwnMessageBox::question(
        this,
        tr("Aktie entfernen"),
        tr("Möchten Sie den Aktien-Eintrag \"%1\" wirklich aus dem Portfolio entfernen?\n\n"
           "Alle zugehörigen Käufe, Verkäufe, Dividenden und Kosten werden ebenfalls gelöscht.")
            .arg(shareName));

    if (!confirmed)
        return;

    // Delete from database
    ShareRepository shareRepo;
    if (!shareRepo.remove(shareGuid)) {
        OwnMessageBox::critical(
            this,
            tr("Fehler"),
            tr("Die Aktie \"%1\" konnte nicht entfernt werden:\n\n%2")
                .arg(shareName, shareRepo.lastError().text()));
        return;
    }

    m_actionDelete->setEnabled(false);
    m_actionEdit->setEnabled(false);
    populatePortfolioTables();

    addStatusMessage(
        tr("Aktie \"%1\" wurde aus dem Portfolio entfernt.").arg(shareName),
        MessageType::Success);

    qInfo() << "[MainWindow] Share removed:" << shareName << shareGuid;
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onPortfolioRowDoubleClicked(QTableWidgetItem* item)
{
    if (!item)
        return;

    QTableWidget* table = item->tableWidget();
    if (!table)
        return;

    // The GUID is stored in the WKN cell (column 0) via Qt::UserRole,
    // regardless of which cell in the row was actually double-clicked.
    QTableWidgetItem* wknItem = table->item(item->row(), 0);
    if (!wknItem)
        return;

    const QString shareGuid = wknItem->data(Qt::UserRole).toString();
    if (shareGuid.isEmpty())
        return;

    // m_marketValueTable triggers the brokerage-free "Komplette Marktbewertung"
    // mode; any other table (currently only m_finalValueTable) triggers the
    // default Depotwert mode.
    const bool marketValueMode = (table == m_marketValueTable);

    ViewShareDetails dlg(shareGuid, marketValueMode, this);
    if (!dlg.hasValidShare())
        return; // Error already reported via showError() inside the presenter

    dlg.exec();
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onPortfolioRowRightClicked(const QPoint& pos)
{
    // Anders als bei onPortfolioRowDoubleClicked() liefert customContextMenuRequested()
    // nur die Klick-Position, kein QTableWidgetItem — sender() liefert die auslösende
    // Tabelle, dieselbe Konvention, die beide Tabellen mit einem gemeinsamen Slot
    // verbindet (siehe Verbindung in setupCentralWidget()).
    auto* table = qobject_cast<QTableWidget*>(sender());
    if (!table)
        return;

    QTableWidgetItem* item = table->itemAt(pos);
    if (!item)
        return;

    // Gleiche GUID-Ermittlung wie onPortfolioRowDoubleClicked() — siehe dort.
    QTableWidgetItem* wknItem = table->item(item->row(), 0);
    if (!wknItem)
        return;

    const QString shareGuid = wknItem->data(Qt::UserRole).toString();
    if (shareGuid.isEmpty())
        return;

    // Name-Spalte für die Popup-Überschrift (siehe ChartPopup) — Index 2 bei
    // FinalValueColumn UND MarketValueColumn (praktischer Zufall, siehe
    // beide Enums in dieser Datei), daher hier ohne Fallunterscheidung
    // zwischen den beiden Tabellen lesbar. Einfacher QTableWidgetItem::text()
    // statt TwoLineRole, da die Name-Zelle (anders als die meisten übrigen
    // Spalten) nur eine Zeile trägt (siehe populatePortfolioTables()).
    QTableWidgetItem* nameItem = table->item(item->row(), 2);
    const QString shareName = nameItem ? nameItem->text() : QString();

    // Kein Owner: ChartPopup zerstört sich per Qt::WA_DeleteOnClose selbst,
    // sobald die Maus das Popup verlässt (siehe ChartPopup::leaveEvent()).
    auto* popup = new ChartPopup(shareGuid, shareName);

    // Breite: Hauptfensterbreite − 50px (Nessies Vereinfachung, 31.07.2026:
    // "Hauptfensterbreite − 50px" statt der vorherigen 2×5px+50px-Rechnung —
    // mathematisch dasselbe Ergebnis bei zentrierter Ausrichtung, siehe
    // unten). Horizontal zentriert zum Hauptfenster (Nessies Vorgabe:
    // "horizontal zentriert zum Hauptfenster ausgerichtet") statt links
    // ausgerichtet — ergibt bei dieser Breite automatisch 25px Rand auf
    // jeder Seite. Nur die vertikale Position folgt weiterhin dem
    // Rechtsklick. Höhe bleibt bei ChartPopup's kompaktem Standardmaß.
    constexpr int kNarrower = 50;
    const int popupWidth = qMax(200, this->width() - kNarrower);
    popup->resize(popupWidth, popup->height());

    const QPoint clickGlobalPos = table->viewport()->mapToGlobal(pos);
    const int mainWindowGlobalCenterX = this->mapToGlobal(QPoint(this->width() / 2, 0)).x();
    const QPoint topLeft(mainWindowGlobalCenterX - popupWidth / 2, clickGlobalPos.y());
    popup->showAt(topLeft);
}

// ── Direkte Dokumentenerfassung (Drag+Drop, Feature 27.07.2026) ───────────────

// ── eventFilter ───────────────────────────────────────────────────────────────
// Scopes drag&drop handling to m_documentCaptureGroup only (installed via
// setAcceptDrops(true) + installEventFilter(this) in setupCentralWidget()).

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_documentCaptureGroup) {
        if (event->type() == QEvent::DragEnter) {
            auto* dragEvent = static_cast<QDragEnterEvent*>(event);
            const QList<QUrl> urls = dragEvent->mimeData()->urls();
            const bool singlePdf = urls.size() == 1
                && urls.first().isLocalFile()
                && urls.first().toLocalFile().endsWith(
                       QStringLiteral(".pdf"), Qt::CaseInsensitive);
            if (singlePdf)
                dragEvent->acceptProposedAction();
            else
                dragEvent->ignore();
            return true;
        }

        if (event->type() == QEvent::Drop) {
            auto* dropEvent = static_cast<QDropEvent*>(event);
            const QList<QUrl> urls = dropEvent->mimeData()->urls();

            // Einzeldatei-Drop only (Nessies Vorgabe, 27.07.2026) — bei
            // Mehrfachauswahl: Ablehnung mit Statusmeldung, keine Verarbeitung.
            if (urls.size() != 1) {
                addStatusMessage(
                    tr("Bitte nur ein Dokument gleichzeitig ablegen."),
                    MessageType::Warning);
                dropEvent->ignore();
                return true;
            }

            const QUrl& url = urls.first();
            if (!url.isLocalFile()
                || !url.toLocalFile().endsWith(QStringLiteral(".pdf"), Qt::CaseInsensitive)) {
                dropEvent->ignore();
                return true;
            }

            dropEvent->acceptProposedAction();
            handleDroppedDocument(url.toLocalFile());
            return true;
        }
    }

    return QMainWindow::eventFilter(watched, event);
}

// ── handleDroppedDocument ──────────────────────────────────────────────────────

void MainWindow::handleDroppedDocument(const QString& pdfPath)
{
    // Ohne Wandler gar nicht erst anfangen (03.09.2026). Sonst stuende hier
    // "Analysiere Dokument …", gefolgt von "PDF-Konvertierung fehlgeschlagen
    // oder kein Text extrahierbar" — eine Meldung ueber das Dokument, wo es
    // um die fehlende Installation geht.
    if (!PdfTextExtractor::converterInfo().available) {
        addStatusMessage(PdfTextExtractor::converterMissingMessage(),
                         MessageType::Error);
        m_documentCaptureEdit->clear();
        return;
    }

    m_pendingCaptureDocumentPath = pdfPath;
    m_documentCaptureEdit->setText(QFileInfo(pdfPath).fileName());

    addStatusMessage(
        tr("Analysiere Dokument: %1 …").arg(QFileInfo(pdfPath).fileName()),
        MessageType::Info);

    m_documentCaptureExtractor.extract(pdfPath);
}

// ── onDocumentCaptureTextExtracted ─────────────────────────────────────────────

void MainWindow::onDocumentCaptureTextExtracted(bool success, const QString& text)
{
    const QString fileName = QFileInfo(m_pendingCaptureDocumentPath).fileName();

    if (!success) {
        addStatusMessage(
            tr("PDF-Konvertierung fehlgeschlagen oder kein Text extrahierbar: %1")
                .arg(fileName),
            MessageType::Error);
        m_documentCaptureEdit->clear();
        return;
    }

    const DocumentClassifier::Result result =
        DocumentClassifier::classify(text, m_documentsConfig);
    if (!result.matched) {
        // Die beiden Fehlerursachen getrennt benennen (21.08.2026): ein
        // unbekanntes Depot heisst, dass ein Eintrag in Documents.xml fehlt —
        // ein unbekannter Dokumenttyp dagegen, dass die Anwendung diese
        // Belegart nicht verarbeitet (z. B. eine Vorabpauschale-Abrechnung für
        // thesaurierende Fonds). Vorher lautete die Meldung in beiden Fällen
        // gleich und liess offen, woran es lag.
        //
        // Die zweite Meldung nennt seit dem 25.08.2026 ausdrücklich die
        // Depotnummer als Ursache: die Erkennung vergleicht die Nummer aus dem
        // Beleg gegen die hinterlegte, ein Beleg aus einem noch nicht
        // eingetragenen Depot fällt also hier heraus — auch dann, wenn die
        // BANK längst in Documents.xml steht. Ohne den Zusatz suchte der
        // Benutzer den Fehler an der falschen Stelle.
        addStatusMessage(
            result.depotMatched
                ? tr("Dokumenttyp nicht erkannt (Bank %1, Depot %2). Verarbeitet "
                     "werden Kauf-, Verkauf-, Dividenden- und Kostenabrechnungen: %3")
                      .arg(result.depot.bankName, result.depot.depotNumber, fileName)
                : tr("Dokument konnte keinem hinterlegten Depot zugeordnet werden — "
                     "die Depotnummer im Beleg steht nicht in Documents.xml: %1")
                      .arg(fileName),
            MessageType::Error);
        m_documentCaptureEdit->clear();
        return;
    }

    openCaptureDialog(text, m_pendingCaptureDocumentPath, result.type, result.docEntry);
    // Feld erst nach Rückkehr aus openCaptureDialog() leeren — dessen
    // dlg.exec()-Aufrufe blockieren, bis der Benutzer den geöffneten Dialog
    // schließt, das Feld soll den Dateinamen also so lange sichtbar halten.
    m_documentCaptureEdit->clear();
}

// ── resolveShareGuidForDocument ────────────────────────────────────────────────

QString MainWindow::resolveShareGuidForDocument(const QString& pdfText,
                                                const DocumentEntry& docEntry)
{
    const QString wkn  = DocumentClassifier::extractWkn(pdfText, docEntry).toUpper();
    const QString isin = DocumentClassifier::extractIsin(pdfText, docEntry).toUpper();

    ShareRepository shareRepo;

    if (!wkn.isEmpty()) {
        const ShareObject share = shareRepo.findByWkn(wkn);
        if (share.isValid())
            return share.guid();
    }
    if (!isin.isEmpty()) {
        const ShareObject share = shareRepo.findByIsin(isin);
        if (share.isValid())
            return share.guid();
    }
    return QString();
}

// ── openCaptureDialog ──────────────────────────────────────────────────────────

void MainWindow::openCaptureDialog(const QString& pdfText,
                                   const QString& pdfPath,
                                   DocumentType docType,
                                   const DocumentEntry& docEntry)
{
    const QString fileName = QFileInfo(pdfPath).fileName();

    switch (docType) {
    case DocumentType::Buy: {
        const QString shareGuid = resolveShareGuidForDocument(pdfText, docEntry);
        if (shareGuid.isEmpty()) {
            addStatusMessage(
                tr("Keine passende Aktie im Portfolio gefunden — öffne "
                   "\"Aktie hinzufügen\" für %1").arg(fileName),
                MessageType::Info);

            ViewShareAdd dlg(&m_documentsConfig, this);
            dlg.setNetworkAccessManager(m_networkManagerForTesting);
            dlg.presenter()->onDocumentSelected(pdfPath);
            const bool accepted = (dlg.exec() == QDialog::Accepted);
            reportDataSourceActivity(dlg.dataSourceActivityLog(), dlg.dataSourceActivityProblems(),
                             dlg.dataSourceUsedNetwork());
            if (accepted) {
                addStatusMessage(
                    tr("Aktie \"%1\" (%2) wurde erfolgreich hinzugefügt.")
                        .arg(dlg.name().trimmed(), dlg.wkn().trimmed()),
                    MessageType::Success);
                populatePortfolioTables();
            } else {
                addStatusMessage(tr("Aktie hinzufügen wurde abgebrochen."),
                                 MessageType::Info);
            }
        } else {
            addStatusMessage(
                tr("Kauf-Dokument erkannt — öffne \"Käufe\" für %1").arg(fileName),
                MessageType::Info);

            ViewBuyEdit dlg(shareGuid, &m_documentsConfig, this);
            dlg.presenter()->onDocumentSelected(pdfPath);
            dlg.exec();
            populatePortfolioTables();
        }
        break;
    }
    case DocumentType::Sale: {
        const QString shareGuid = resolveShareGuidForDocument(pdfText, docEntry);
        if (shareGuid.isEmpty()) {
            addStatusMessage(
                tr("Keine passende Aktie im Portfolio gefunden für "
                   "Verkaufs-Dokument: %1").arg(fileName),
                MessageType::Error);
            break;
        }

        addStatusMessage(
            tr("Verkaufs-Dokument erkannt — öffne \"Verkäufe\" für %1").arg(fileName),
            MessageType::Info);

        ViewSaleEdit dlg(shareGuid, &m_documentsConfig, this);
        dlg.presenter()->onDocumentSelected(pdfPath);
        dlg.exec();
        populatePortfolioTables();
        break;
    }
    case DocumentType::Dividend: {
        const QString shareGuid = resolveShareGuidForDocument(pdfText, docEntry);
        if (shareGuid.isEmpty()) {
            addStatusMessage(
                tr("Keine passende Aktie im Portfolio gefunden für "
                   "Dividenden-Dokument: %1").arg(fileName),
                MessageType::Error);
            break;
        }

        addStatusMessage(
            tr("Dividenden-Dokument erkannt — öffne \"Dividenden\" für %1").arg(fileName),
            MessageType::Info);

        ViewDividendEdit dlg(shareGuid, &m_documentsConfig, this);
        dlg.presenter()->onDocumentSelected(pdfPath);
        dlg.exec();
        populatePortfolioTables();
        break;
    }
    case DocumentType::Brokerage:
        // Bewusst außen vor (Nessies Vorgabe, 27.07.2026) — siehe ARCHITECTURE.md.
        addStatusMessage(
            tr("Dokumenttyp \"Kosten\" wird über die Direkte Dokumentenerfassung "
               "aktuell nicht unterstützt: %1").arg(fileName),
            MessageType::Info);
        break;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::createBackup(const QString& portfolioPath)
{
    const auto& settings = AppSettings::instance();

    // BackupSettingsForm — "Backup aktivieren" (Standard: an). Ist Backup
    // deaktiviert, wird die Methode ohne Statusmeldung sofort verlassen —
    // analog zum bisherigen Verhalten, wenn die Portfolio-Datei fehlt.
    if (!settings.backupEnabled()) {
        qInfo() << "[MainWindow] Backup deaktiviert (Einstellungen) — kein Backup erstellt.";
        return;
    }

    const QFileInfo fi(portfolioPath);
    if (!fi.exists())
        return;

    // Zielverzeichnis: konfiguriertes Backup-Verzeichnis, sonst (Standard,
    // leer) wie bisher der Ordner der Portfolio-Datei selbst.
    QString dir = settings.backupDirectory();
    if (dir.isEmpty())
        dir = fi.absolutePath();

    if (!QDir(dir).exists() && !QDir().mkpath(dir)) {
        qWarning() << "[MainWindow] Backup-Verzeichnis konnte nicht angelegt werden:" << dir;
        addStatusMessage(tr("Backup-Verzeichnis konnte nicht angelegt werden: %1").arg(dir),
                         MessageType::Warning);
        return;
    }

    const QString baseName = fi.baseName();                 // e.g. "ShareList"
    const QString suffix   = fi.suffix();                   // e.g. "db"

    // Defensive Fallback auf die Standardwerte — BackupSettingsForm::saveSettings()
    // verhindert leere Werte zwar bereits vor dem Speichern, aber AppSettings
    // liest auch eine von Hand editierte INI ein, daher hier zusätzlich abgesichert.
    const QString prefixRaw = settings.backupNamePrefix().trimmed();
    const QString prefix    = prefixRaw.isEmpty() ? QStringLiteral("Backup") : prefixRaw;
    const QString dateFormatRaw = settings.backupDateFormat().trimmed();
    const QString dateFormat    = dateFormatRaw.isEmpty()
        ? QStringLiteral("yyyy_MM_dd_HH_mm_ss") : dateFormatRaw;
    const QString timestamp = QDateTime::currentDateTime().toString(dateFormat);

    // <Präfix>_ShareList_2026_06_16_21_59_30.db — mit Standardeinstellungen
    // identisch zum bisherigen fest codierten Schema.
    const QString backupName = QStringLiteral("%1_%2_%3.%4")
                                   .arg(prefix, baseName, timestamp, suffix);
    const QString backupPath = dir + QDir::separator() + backupName;

    // Show progress dialog — copy runs in background thread
    BackupProgressDialog dlg(portfolioPath, backupPath, this);
    dlg.exec();

    if (!dlg.wasSuccessful()) {
        qWarning() << "[MainWindow] Backup failed or cancelled:" << backupPath;
        addStatusMessage(tr("Backup fehlgeschlagen oder abgebrochen: %1").arg(backupName),
                         MessageType::Warning);
        return;
    }

    qInfo() << "[MainWindow] Backup created:" << backupPath;
    addStatusMessage(tr("Backup erstellt: %1").arg(backupName), MessageType::Info);

    // Keep only the most recent backupMaxCount() — delete oldest if exceeded.
    //
    // Namensfilter bewusst OHNE Präfix ("*_<Portfolioname>_*.<Endung>" statt
    // "<Präfix>_<Portfolioname>_*.<Endung>"): "Max. Anzahl Backups" soll eine
    // Obergrenze über ALLE Backups dieses Portfolios sein, unabhängig davon,
    // mit welchem Präfix sie jeweils erzeugt wurden. Würde der Filter am
    // aktuell konfigurierten Präfix festhalten, würde eine Präfix-Änderung in
    // BackupSettingsForm alle bisherigen Backups aus der Zählung herausfallen
    // lassen — sie würden nie mehr rotiert und blieben unbegrenzt liegen, weil
    // sie den neuen Filter nicht mehr treffen. Der Portfolioname (baseName)
    // plus Endung reicht als Anker aus, um Backups dieses Portfolios von
    // fremden Dateien im selben Verzeichnis zu unterscheiden.
    //
    // Sortierung nach tatsächlichem Änderungsdatum (QFileInfo::lastModified()),
    // NICHT nach Dateiname: eine rein alphabetische Sortierung wäre nur zufällig
    // korrekt, solange backupDateFormat() nullgepolstert und groß-nach-klein ist
    // (wie der Standard "yyyy_MM_dd_HH_mm_ss"). Ändert der Benutzer das Format
    // in BackupSettingsForm (z. B. auf "dd_MM_yyyy_..."), würde eine
    // Namens-Sortierung lautlos die falschen Dateien als "älteste" ansehen —
    // insbesondere wenn ältere Backups noch mit dem alten Format benannt sind
    // und im selben Namensfilter-Match landen. lastModified() ist von der
    // gewählten Textdarstellung völlig unabhängig und bleibt daher auch nach
    // einer Formatänderung korrekt.
    const int maxBackups = qMax(1, settings.backupMaxCount());
    QDir backupDir(dir);
    backupDir.setNameFilters({ QStringLiteral("*_%1_*.%2").arg(baseName, suffix) });
    backupDir.setFilter(QDir::Files);

    QFileInfoList backupInfos = backupDir.entryInfoList();
    std::sort(backupInfos.begin(), backupInfos.end(),
              [](const QFileInfo& a, const QFileInfo& b) {
                  return a.lastModified() < b.lastModified();
              });

    if (backupInfos.size() > maxBackups) {
        const int toDelete = backupInfos.size() - maxBackups;
        for (int i = 0; i < toDelete; ++i) {
            const QString oldBackupName = backupInfos.at(i).fileName();
            const QString oldBackup     = backupInfos.at(i).absoluteFilePath();
            if (QFile::remove(oldBackup)) {
                qInfo() << "[MainWindow] Old backup removed:" << oldBackup;
                addStatusMessage(tr("Altes Backup entfernt: %1").arg(oldBackupName),
                                 MessageType::Info);
            } else {
                qWarning() << "[MainWindow] Could not remove old backup:" << oldBackup;
                addStatusMessage(tr("Altes Backup konnte nicht entfernt werden: %1").arg(oldBackupName),
                                 MessageType::Warning);
            }
        }
    }
}

// ── describeFetchError ────────────────────────────────────────────────────────

QString MainWindow::describeFetchError(const QString& prefix,
                                       const QString& shareName,
                                       const ParserLib::ParserInfoState& state)
{
    using EC = ParserLib::ParserErrorCode;

    // Text des Anbieters (z. B. EODHD "Unauthenticated") — bereits gekürzt
    // und ohne API-Key, siehe ParserLib::Parser::extractProviderMessage().
    const QString providerSuffix = state.providerMessage.isEmpty()
        ? QString()
        : tr(" — Anbieter: %1").arg(state.providerMessage);

    switch (state.lastErrorCode) {
    case EC::InvalidWebSiteGiven:
        return tr("%1: Ungültige URL für \"%2\"").arg(prefix, shareName);
    case EC::NoWebContentLoaded:
        return tr("%1: Kein Inhalt geladen für \"%2\"").arg(prefix, shareName);
    case EC::ParsingFailed:
        return tr("%1: Parsing fehlgeschlagen für \"%2\"").arg(prefix, shareName);
    case EC::JsonError:
        return tr("%1: JSON-Fehler für \"%2\"").arg(prefix, shareName) + providerSuffix;
    case EC::NetworkError: {
        const int status = state.httpStatusCode;
        if (status == 401)
            return tr("%1: API-Schlüssel ungültig oder abgelaufen für \"%2\"")
                       .arg(prefix, shareName) + providerSuffix;
        if (status == 402 || status == 403)
            return tr("%1: Abruf für \"%2\" nicht erlaubt — Wert im gebuchten "
                      "Tarif nicht enthalten oder Zugriff verweigert (HTTP %3)")
                       .arg(prefix, shareName).arg(status) + providerSuffix;
        if (status == 404)
            return tr("%1: \"%2\" beim Anbieter nicht gefunden — Kürzel in der "
                      "URL prüfen").arg(prefix, shareName) + providerSuffix;
        if (status == 429)
            return tr("%1: Abruf-Kontingent erschöpft oder zu viele Abrufe "
                      "(\"%2\")").arg(prefix, shareName) + providerSuffix;
        if (status >= 500)
            return tr("%1: Störung beim Anbieter für \"%2\" (HTTP %3)")
                       .arg(prefix, shareName).arg(status) + providerSuffix;
        if (status > 0)
            return tr("%1: Abruf für \"%2\" fehlgeschlagen (HTTP %3)")
                       .arg(prefix, shareName).arg(status) + providerSuffix;
        // Keine HTTP-Antwort (keine Verbindung, DNS, Zeitüberschreitung):
        // wie bisher Qts Fehlertext, vom Parser schon ohne API-Key.
        return tr("%1: Netzwerkfehler für \"%2\" — %3")
                   .arg(prefix, shareName, state.exceptionMessage);
    }
    default:
        return tr("%1: Fehler beim Abruf von \"%2\" (%3)")
                   .arg(prefix, shareName,
                        QString::number(static_cast<int>(state.lastErrorCode)));
    }
}

// ── marketPriceRejection ──────────────────────────────────────────────────────

QString MainWindow::marketPriceRejection(const QString& shareName,
                                         double price,
                                         const QString& currency)
{
    // !(price > 0.0) statt price <= 0.0: fängt auch NaN ab.
    if (!(price > 0.0))
        return tr("Kurswert: Kein gültiger Kurs für \"%1\" geliefert — nichts "
                  "gespeichert, der bisherige Kurs bleibt").arg(shareName);

    const QString code = currency.trimmed();
    // Vor isEuro(): dort gilt ein leerer Code als EUR (richtig für die
    // Tageswerte-Währung einer Aktie, hier wäre es geraten).
    if (code.isEmpty())
        return tr("Kurswert: Die Quelle nennt keine Währung für \"%1\" — nichts "
                  "gespeichert, der bisherige Kurs bleibt").arg(shareName);

    if (!CurrencyConverter::isEuro(code))
        return tr("Kurswert: Der Kurs für \"%1\" kommt in %2 statt in EUR — nichts "
                  "gespeichert, der bisherige Kurs bleibt. Bitte unter \"Aktie "
                  "editieren\" ein Kürzel wählen, das in EUR gehandelt wird")
                   .arg(shareName, code);

    return {};
}

// ── selectFirstShareRow ────────────────────────────────────────────────────────

void MainWindow::selectFirstShareRow()
{
    for (QTableWidget* table : { m_finalValueTable, m_marketValueTable }) {
        if (table->rowCount() > 0) {
            table->setCurrentCell(0, 0);
            table->scrollToTop();
        }
    }
}

// ── selectShareRow ─────────────────────────────────────────────────────────────

void MainWindow::selectShareRow(const QString& guid)
{
    if (guid.isEmpty())
        return;

    for (QTableWidget* table : { m_finalValueTable, m_marketValueTable }) {
        for (int row = 0; row < table->rowCount(); ++row) {
            QTableWidgetItem* item = table->item(row, 0);
            if (item && item->data(Qt::UserRole).toString() == guid) {
                table->setCurrentCell(row, 0);
                table->scrollToItem(item, QAbstractItemView::PositionAtCenter);
                break;
            }
        }
    }
}

// ── startRefreshForShare ──────────────────────────────────────────────────────

void MainWindow::startRefreshForShare(const ShareObject& share)
{
    m_refreshShare  = share;
    m_marketDone    = false;
    m_dailyDone     = false;
    m_errorOccurred = false;
    m_fxWaiting     = false;
    m_fxPendingValues.clear();

    // Bugfix 07.07.2026: set BEFORE selectShareRow() — see m_refreshInProgress
    // doc comment in MainWindow.h for why isBusy() alone isn't sufficient here.
    m_refreshInProgress = true;

    // Keep the grid selection in sync with whichever share is currently
    // being updated — both for a single refresh and for every step of the
    // "Alle aktualisieren" queue.
    selectShareRow(share.guid());

    const bool doMarket = (share.updateType() == ShareUpdateType::MarketPrice ||
                           share.updateType() == ShareUpdateType::Both);
    const bool doDaily  = (share.updateType() == ShareUpdateType::DailyValues ||
                           share.updateType() == ShareUpdateType::Both);

    if (!doMarket) m_marketDone = true;
    if (!doDaily)  m_dailyDone  = true;

    addStatusMessage(tr("Aktualisierung gestartet: %1").arg(share.name()),
                     MessageType::Info);

    // Konfigurationsfehler (Quelle kann das nicht liefern, Key fehlt, URL
    // ungültig) zählen seit v1.33.0 wie ein fehlgeschlagener Abruf: Meldung,
    // m_errorOccurred setzen, "Alle aktualisieren" bricht ab (Nessies
    // Entscheidung 11.12.2026: "Wann immer eine Anfrage fehlschlägt, soll
    // abgebrochen werden"). Vorher lief die Queue bei einer ungültigen
    // Tageswerte-URL einfach weiter.
    auto failBeforeRequest = [this](const QString& message, bool isMarket) {
        addStatusMessage(message, MessageType::Error);
        m_errorOccurred = true;
        if (isMarket) m_marketDone = true;
        else          m_dailyDone  = true;
    };
    bool requestStarted = false;

    // ── MarketPrice parser ────────────────────────────────────────────────
    if (doMarket) {
        const ShareApiSource::Source source =
            ShareApiSource::sourceFor(share.marketPriceParsingType());

        if (!source.supportsMarketPrice) {
            failBeforeRequest(
                tr("Kurswert: Die Quelle %1 liefert (noch) keine aktuellen Kurse — "
                   "\"%2\" bitte auf eine andere Kurs-Quelle umstellen")
                    .arg(source.displayName, share.name()),
                /*isMarket=*/true);
        } else if (const ShareApiUrl::Result market =
                       ShareApiUrl::buildMarketPriceUrl(share, QDate::currentDate());
                   !market.ok()) {
            // Nur im Vorlagen-Modus (Kürzel gesetzt, v1.34.0) möglich; eine
            // eigene URL wird wie bisher unverändert abgerufen.
            failBeforeRequest(tr("Kurswert: %1 (\"%2\")").arg(market.error, share.name()),
                              /*isMarket=*/true);
        } else {
            m_parserMarketValues.setParsingValues(
                ParserLib::ParsingValues(
                    QUrl(market.url),
                    source.apiKey,
                    share.marketPriceEncoding(),
                    source.marketPriceParsingType,
                    source.apiKeyQueryName));
            m_marketValueProgress->setValue(0);
            m_marketValueStateLabel->setText(tr("Kurswert: gestartet..."));
            requestStarted = true;
            m_parserMarketValues.startParsing();
        }
    }

    // ── DailyValues parser ────────────────────────────────────────────────
    if (doDaily) {
        const ShareApiSource::Source source =
            ShareApiSource::sourceFor(share.dailyValuesParsingType());

        DailyValuesRepository dvRepo;
        // Vollständiger Neuabruf (v1.42.0): ohne letzten Tag, also ab dem
        // frühesten Datum der Quelle.
        const QDate latestDate = m_refetchFullHistory ? QDate() : dvRepo.latestDate(share.guid());
        const ShareApiUrl::Result daily =
            ShareApiUrl::buildDailyValuesUrl(share, latestDate, QDate::currentDate());
        const QString url = daily.url;
        if (!daily.ok()) {
            // Eigene URL: Wortlaut wie bis v1.33.1. Vorlage (Kürzel gesetzt,
            // v1.34.0): der Grund aus ShareApiUrl, z. B. fehlender Zusatz.
            failBeforeRequest(
                share.dailyValuesSymbol().trimmed().isEmpty()
                    ? tr("Fehler: Ungültige Tageswerte-URL für \"%1\"").arg(share.name())
                    : tr("Tageswerte: %1 (\"%2\")").arg(daily.error, share.name()),
                /*isMarket=*/false);
        } else if (source.requiresApiKey && source.apiKey.isEmpty()) {
            failBeforeRequest(
                tr("Tageswerte: Kein API-Schlüssel für %1 hinterlegt — bitte unter "
                   "\"API-Einstellung\" eintragen (\"%2\")")
                    .arg(source.displayName, share.name()),
                /*isMarket=*/false);
        } else {
            m_parserDailyValues.setParsingValues(
                ParserLib::ParsingValues(
                    QUrl(url),
                    source.apiKey,
                    share.dailyValuesEncoding(),
                    source.dailyValuesParsingType,
                    source.apiKeyQueryName));
            m_dailyValuesProgress->setValue(0);
            m_dailyValuesStateLabel->setText(tr("Tageswerte: gestartet..."));
            requestStarted = true;
            m_parserDailyValues.startParsing();
        }
    }

    // Kein einziger Abruf gestartet (beide angeforderten Teile sind schon an
    // der Konfiguration gescheitert): selbst abschließen — es kommt kein
    // Parser-Signal mehr, das onRefreshShareFinished() auslösen würde. Wurde
    // dagegen ein Parser gestartet, schließt dessen Signal den Durchlauf ab;
    // ein zusätzlicher Aufruf hier würde ihn doppelt beenden (der Parser kann
    // bei einem Startfehler sogar synchron innerhalb von startParsing()
    // melden, siehe Bugfix 05.07.2026 in ParserLib::Parser::finish()).
    if (!requestStarted && m_marketDone && m_dailyDone)
        onRefreshShareFinished();
}

// ── onRefreshShare ────────────────────────────────────────────────────────────

void MainWindow::onRefreshShare()
{
    if (m_parserMarketValues.isBusy() || m_parserDailyValues.isBusy())
        return;

    // Determine selected row in the active tab
    QTableWidget* activeTable = activePortfolioTable();
    if (!activeTable)
        return; // Chart-Tab aktiv — dort gibt es keine Zeilenauswahl

    const QList<QTableWidgetItem*> selected = activeTable->selectedItems();
    if (selected.isEmpty())
        return;

    const QString guid = activeTable->item(selected.first()->row(), 0)
                             ->data(Qt::UserRole).toString();
    if (guid.isEmpty())
        return;

    ShareRepository repo;
    const ShareObject share = repo.findByGuid(guid);
    if (!share.isValid() || share.updateType() == ShareUpdateType::None)
        return;

    m_updateAllFlag = false;
    m_fxFetchedInRun.clear();

    // Disable actions while updating
    m_actionRefresh->setEnabled(false);
    m_actionRefreshAll->setEnabled(false);
    m_actionAdd->setEnabled(false);
    m_actionEdit->setEnabled(false);
    m_actionDelete->setEnabled(false);

    startRefreshForShare(share);
}

// ── onRefreshAll ──────────────────────────────────────────────────────────────

void MainWindow::onRefreshAll()
{
    if (m_parserMarketValues.isBusy() || m_parserDailyValues.isBusy())
        return;

    ShareRepository repo;
    const QList<ShareObject> all = repo.findAll();

    m_refreshQueue.clear();
    for (const ShareObject& s : all) {
        if (s.updateType() != ShareUpdateType::None)
            m_refreshQueue.enqueue(s);
    }

    if (m_refreshQueue.isEmpty()) {
        addStatusMessage(tr("Keine Aktien für Aktualisierung konfiguriert."),
                         MessageType::Warning);
        return;
    }

    m_updateAllFlag = true;
    m_fxFetchedInRun.clear();

    m_actionRefresh->setEnabled(false);
    m_actionRefreshAll->setEnabled(false);
    m_actionAdd->setEnabled(false);
    m_actionEdit->setEnabled(false);
    m_actionDelete->setEnabled(false);

    startRefreshForShare(m_refreshQueue.dequeue());
}

// ── onRefreshShareFinished ────────────────────────────────────────────────────

void MainWindow::onRefreshShareFinished()
{
    if (m_errorOccurred) {
        // At least one parser failed — stop the queue entirely
        m_errorOccurred = false;
        m_refreshQueue.clear();
        m_updateAllFlag = false;
        finaliseRefresh();
        return;
    }

    // The share's market price and/or daily values have now been fully
    // fetched and persisted (m_marketDone && m_dailyDone, no error) — refresh
    // both footer tables immediately so the totals stay in sync, not just
    // once "Alle aktualisieren" has finished.
    refreshPortfolioFooters();

    // Feature 21.07.2026: Portfolio-Label ("Letzte Aktualisierung") live
    // mitziehen — nicht erst beim nächsten populatePortfolioTables()
    // (Neustart/Neuladen). Entry-Count bleibt unverändert (kein Hinzufügen/
    // Entfernen während eines Refreshs), daher genügt m_finalValueTable->
    // rowCount() statt einer erneuten ShareRepository::findAll()-Abfrage.
    updatePortfolioLabel(m_finalValueTable->rowCount(), formatLastPortfolioUpdate());

    if (m_updateAllFlag && !m_refreshQueue.isEmpty()) {
        // Start next share in queue
        startRefreshForShare(m_refreshQueue.dequeue());
    } else {
        // Capture before finaliseRefresh() resets it — only reset the
        // selection back to the first share when the whole "Alle
        // aktualisieren" run has just finished (queue now empty). A
        // completed single-share refresh leaves the selection untouched.
        const bool wasUpdateAll = m_updateAllFlag;
        finaliseRefresh();
        if (wasUpdateAll)
            selectFirstShareRow();

        // Dieser Zweig wird genau einmal pro abgeschlossenem Refresh-Lauf
        // erreicht — entweder ein fertiger Einzel-Refresh, oder das Ende
        // eines erfolgreichen "Alle aktualisieren"-Laufs (Queue jetzt leer) —
        // niemals pro einzelner Aktie innerhalb der Queue. Die Prüfung auf
        // m_errorOccurred oben (early return) stellt sicher, dass dies nur
        // bei Erfolg läuft.
        playUpdateFinishedSound();
    }
}

// ── finaliseRefresh ───────────────────────────────────────────────────────────

void MainWindow::finaliseRefresh()
{
    m_updateAllFlag     = false;
    m_refreshInProgress = false;
    m_refreshQueue.clear();
    m_fxWaiting         = false;
    m_fxPendingValues.clear();
    m_fxFetchedInRun.clear();
    m_refetchFullHistory = false;

    m_marketValueProgress->setValue(0);
    m_dailyValuesProgress->setValue(0);
    m_marketValueStateLabel->setText(tr("Kurswert:"));
    m_dailyValuesStateLabel->setText(tr("Tageswerte:"));

    m_actionAdd->setEnabled(true);
    m_actionRefreshAll->setEnabled(true);

    // Re-enable Edit/Delete/Refresh only if a row is still selected. Auf dem
    // Chart-Tab gibt es keine Auswahl, dort bleiben die drei Aktionen aus.
    QTableWidget* active = activePortfolioTable();
    const bool hasSelection = active && !active->selectedItems().isEmpty();
    m_actionEdit->setEnabled(hasSelection);
    m_actionDelete->setEnabled(hasSelection);
    m_actionRefresh->setEnabled(hasSelection);

    // Während des Abrufs zurückgehaltene Neuberechnung des Tabs
    // "Depot- vs. Marktwert" nachholen, siehe invalidateCalculationOverview().
    if (m_portfolioTabs->currentIndex() == kTabCalculationOverview)
        ensureCalculationOverviewUpToDate();

    // Nach jeder Einzel- und Gesamtaktualisierung, auch nach einem Abbruch
    // (v1.37.0, Nessies Vorgabe 15.12.2026).
    queryEodhdStatus();
}

// ── playUpdateFinishedSound ────────────────────────────────────────────────────

void MainWindow::playUpdateFinishedSound()
{
    const auto& settings = AppSettings::instance();
    if (!settings.soundUpdateEnabled())
        return;

    const QString soundsDir = QCoreApplication::applicationDirPath()
                             + QStringLiteral("/sounds");
    const QString filePath  = soundsDir + QStringLiteral("/") + settings.soundUpdateFile();

    // Defensive erneute Prüfung — checkAndLoadConfigurations() deaktiviert
    // den Sound bereits beim Start, falls die Datei fehlt; der Nutzer könnte
    // sie aber danach ohne Neustart gelöscht haben.
    if (!QFileInfo::exists(filePath))
        return;

    m_updateSoundEffect.setSource(QUrl::fromLocalFile(filePath));
    m_updateSoundEffect.setVolume(1.0);
    m_updateSoundEffect.play();
}

// ── onMarketValuesUpdated ─────────────────────────────────────────────────────

void MainWindow::onMarketValuesUpdated(const ParserLib::ParserInfoState& state)
{
    using EC = ParserLib::ParserErrorCode;

    // Update progress bar
    m_marketValueProgress->setValue(state.percentage);

    // Progress state labels
    if (state.lastErrorCode == EC::Starting) {
        m_marketValueStateLabel->setText(tr("Kurswert:"));
        m_marketValueProgress->setValue(0);
        return;
    }
    if (state.lastErrorCode == EC::Started) {
        m_marketValueStateLabel->setText(
            tr("Kurswert: lädt... (%1 %)").arg(state.percentage));
        return;
    }
    if (state.lastErrorCode == EC::ContentLoadStarted ||
        state.lastErrorCode == EC::ContentLoadFinished ||
        state.lastErrorCode == EC::SearchStarted ||
        state.lastErrorCode == EC::SearchRunning ||
        state.lastErrorCode == EC::SearchFinished) {
        m_marketValueStateLabel->setText(
            tr("Kurswert: %1 %").arg(state.percentage));
        return;
    }

    // ── Error handling ────────────────────────────────────────────────────
    if (state.lastErrorCode < EC::NoError) {
        if (m_marketDone) return; // guard against double-firing
        const QString errMsg = describeFetchError(tr("Kurswert"),
                                                  m_refreshShare.name(), state);
        failMarketPriceStep(errMsg);
        return;
    }

    // ── Finished ──────────────────────────────────────────────────────────
    if (state.lastErrorCode == EC::Finished) {
        if (m_marketDone) return; // guard against double-firing
        const auto& result = state.searchResult;

        // Extract price
        double newPrice = 0.0;
        const auto& priceList = result[QStringLiteral("Price")];
        if (!priceList.isEmpty())
            newPrice = QLocale::c().toDouble(priceList.first());

        // Schutz (v1.42.1): Der Kurs gilt überall als EUR. Ein Kurs in
        // Fremdwährung, ohne Währungsangabe oder ohne Preis wird deshalb
        // nicht gespeichert, sondern zählt wie ein fehlgeschlagener Abruf.
        const QString currency = result[QStringLiteral("Currency")].value(0);
        const QString rejection =
            marketPriceRejection(m_refreshShare.name(), newPrice, currency);
        if (!rejection.isEmpty()) {
            failMarketPriceStep(rejection);
            return;
        }

        // prevDayPrice: most recent entry in daily_values before today
        double prevDay = 0.0;
        {
            DailyValuesRepository dvRepo;
            const QDate today = QDate::currentDate();
            const QList<DailyValuesObject> entries =
                dvRepo.findByShareAndDateRange(m_refreshShare.guid(),
                                              QDate(1900, 1, 1),
                                              today.addDays(-1));
            if (!entries.isEmpty())
                prevDay = entries.last().closingPrice();
        }

        // Persist to DB
        const QString now = QDateTime::currentDateTime()
                                .toString(Qt::ISODate);
        ShareRepository shareRepo;
        shareRepo.updatePrice(m_refreshShare.guid(), newPrice, prevDay, now);
        shareRepo.updateLastInternetUpdate(m_refreshShare.guid(), now);

        // Update the in-memory copy
        m_refreshShare.setCurPrice(newPrice);
        m_refreshShare.setPrevDayPrice(prevDay);

        // Recompute all values for this share and update both grid rows
        const ShareValues v = ShareCalculator::compute(
            m_refreshShare.guid(), newPrice, prevDay);
        const QLocale locale;

        auto perfColor = [this](double val) -> QColor {
            if (val > 0.0) return AppSettings::instance().logColorAt(5);
            if (val < 0.0) return AppSettings::instance().logColorAt(3);
            return palette().color(QPalette::Text);
        };

        // Pick development icon — mirrors the devIcon lambda in
        // populatePortfolioTables()/updatePortfolioFooters(). Needed here too,
        // since a single-share refresh must also refresh the PrevDayChart/
        // CompleteChart icon cells, not just their text (Bugfix: Icon blieb
        // nach Einzel-Refresh auf dem alten, ggf. fallenden Stand stehen).
        auto devIcon = [](double pct) -> QIcon {
            if (pct >  2.0)  return IconProvider::icon(IconProvider::PositivStrong);
            if (pct >  0.0)  return IconProvider::icon(IconProvider::PositivNormal);
            if (pct <  -2.0) return IconProvider::icon(IconProvider::NegativStrong);
            if (pct <  0.0)  return IconProvider::icon(IconProvider::NegativNormal);
            return IconProvider::icon(IconProvider::Neutral);
        };

        auto setTwoLine = [&](QTableWidget* tbl, int row, int col,
                               const QString& top,    const QColor& tc,
                               const QString& bottom, const QColor& bc) {
            if (auto* it = tbl->item(row, col)) {
                it->setData(TwoLineRole::Top,         top);
                it->setData(TwoLineRole::Bottom,       bottom);
                it->setData(TwoLineRole::TopColor,     tc);
                it->setData(TwoLineRole::BottomColor,  bc);
            }
        };

        const QColor neutral = palette().color(QPalette::Text);
        QColor muted = neutral;
        muted.setAlpha(140);

        auto findRow = [&](QTableWidget* tbl) -> int {
            for (int r = 0; r < tbl->rowCount(); ++r) {
                auto* it = tbl->item(r, 0);
                if (it && it->data(Qt::UserRole).toString() == m_refreshShare.guid())
                    return r;
            }
            return -1;
        };

        const QString curPriceStr  = ValueFormatter::formatPrice(v.curPrice) + QStringLiteral(" €");
        const QString prevPriceStr = ValueFormatter::formatPrice(v.prevDayPrice) + QStringLiteral(" €");
        const QString prevDiffStr  = (v.prevDayDiff >= 0 ? QStringLiteral("+") : QString())
                                   + ValueFormatter::formatPrice(v.prevDayDiff) + QStringLiteral(" €");
        const QString prevPctStr   = (v.prevDayPct >= 0 ? QStringLiteral("+") : QString())
                                   + locale.toString(v.prevDayPct, 'f', 2) + QStringLiteral(" %");
        const QString profitStr    = locale.toString(v.profitLoss, 'f', 2) + QStringLiteral(" €");
        const QString profitPctStr = locale.toString(v.profitLossPct, 'f', 2) + QStringLiteral(" %");
        const QString purchaseStr  = locale.toString(v.purchaseValue, 'f', 2) + QStringLiteral(" €");
        const QString curValStr    = locale.toString(v.curValue, 'f', 2) + QStringLiteral(" €");

        // Vortag-Tooltip (Feature 02.08.2026, siehe populatePortfolioTables()) —
        // muss beim Einzel-Refresh ebenfalls aktualisiert werden, sonst zeigt
        // der Tooltip nach einem Refresh weiterhin den alten Wert.
        const double prevDayTotal = ShareCalculator::roundAway(v.volume * v.prevDayDiff);
        // Farbe richtet sich nach dem TOTAL, nicht nach der reinen Kursbewegung
        // (Nessies Vorgabe 02.08.2026, siehe populatePortfolioTables()).
        const QColor prevDayColor = perfColor(prevDayTotal);
        // Anteile wie in der Anteile-Spalte, siehe populatePortfolioTables().
        const QString tooltipVolumeStr = ValueFormatter::formatVolume(v.volume);
        // Pro-Stück-Wert nach eigenem Vorzeichen eingefärbt, siehe
        // populatePortfolioTables().
        // Kurs-Skala statt Geld-Skala (05.09.2026) — der Wert je Stueck muss
        // dieselbe Genauigkeit haben wie die Kursspalte darueber, sonst
        // stimmt die im Tooltip gezeigte Multiplikation nicht.
        const QString coloredDiffStr =
            qFuzzyIsNull(v.prevDayDiff)
                ? formatSignedPrice(v.prevDayDiff)
                : colorizeToolTip(formatSignedPrice(v.prevDayDiff),
                                  perfColor(v.prevDayDiff));
        const QString prevDayTotalTooltip =
            tr("<div style=\"white-space:nowrap;\">Gesamtänderung Aktie:<br>"
               "%1 Stk. × %2 = %3</div>")
                .arg(tooltipVolumeStr, coloredDiffStr,
                     formatSignedMoneyMaybeColored(prevDayTotal, prevDayColor));

        // Update Depotwert row
        if (const int fr = findRow(m_finalValueTable); fr >= 0) {
            using FC = FinalValueColumn;
            // Depotwert-specific strings (WITH brokerage)
            const QString profitFinalStr    = locale.toString(v.profitLossFinal, 'f', 2) + QStringLiteral(" €");
            const QString profitFinalPctStr = locale.toString(v.profitLossPctFinal, 'f', 2) + QStringLiteral(" %");
            const QString purchaseFinalStr  = locale.toString(v.purchaseValueFinal, 'f', 2) + QStringLiteral(" €");
            setTwoLine(m_finalValueTable, fr, static_cast<int>(FC::Price),
                       curPriceStr, neutral, prevPriceStr, neutral);
            setTwoLine(m_finalValueTable, fr, static_cast<int>(FC::PrevDay),
                       prevDiffStr, perfColor(v.prevDayDiff), prevPctStr, perfColor(v.prevDayPct));
            if (auto* it = m_finalValueTable->item(fr, static_cast<int>(FC::PrevDay)))
                it->setToolTip(prevDayTotalTooltip);
            if (auto* it = m_finalValueTable->item(fr, static_cast<int>(FC::PrevDayChart))) {
                it->setIcon(devIcon(v.prevDayPct));
                it->setToolTip(prevDayTotalTooltip);
            }
            setTwoLine(m_finalValueTable, fr, static_cast<int>(FC::Performance),
                       profitFinalStr, perfColor(v.profitLossFinal),
                       profitFinalPctStr, perfColor(v.profitLossPctFinal));
            setTwoLine(m_finalValueTable, fr, static_cast<int>(FC::PurchaseFinalValue),
                       purchaseFinalStr, neutral, curValStr, neutral);

            const QString cProfitStr    = locale.toString(v.completeProfitLoss, 'f', 2) + QStringLiteral(" €");
            const QString cProfitPctStr = locale.toString(v.completeProfitPct,  'f', 2) + QStringLiteral(" %");
            const QString cPurchaseStr  = locale.toString(v.completePurchase,   'f', 2) + QStringLiteral(" €");
            const QString cCurValStr    = locale.toString(v.completeCurValue,   'f', 2) + QStringLiteral(" €");
            setTwoLine(m_finalValueTable, fr, static_cast<int>(FC::CompletePerformance),
                       cProfitStr, perfColor(v.completeProfitLoss), cProfitPctStr, perfColor(v.completeProfitPct));
            setTwoLine(m_finalValueTable, fr, static_cast<int>(FC::CompletePurchaseFinalValue),
                       cPurchaseStr, neutral, cCurValStr, neutral);
            if (auto* it = m_finalValueTable->item(fr, static_cast<int>(FC::CompleteChart)))
                it->setIcon(devIcon(v.completeProfitPct));
        }

        // Update Marktwert row
        if (const int mr = findRow(m_marketValueTable); mr >= 0) {
            using MC = MarketValueColumn;
            setTwoLine(m_marketValueTable, mr, static_cast<int>(MC::Price),
                       curPriceStr, neutral, prevPriceStr, neutral);
            setTwoLine(m_marketValueTable, mr, static_cast<int>(MC::PrevDay),
                       prevDiffStr, perfColor(v.prevDayDiff), prevPctStr, perfColor(v.prevDayPct));
            if (auto* it = m_marketValueTable->item(mr, static_cast<int>(MC::PrevDay)))
                it->setToolTip(prevDayTotalTooltip);
            if (auto* it = m_marketValueTable->item(mr, static_cast<int>(MC::PrevDayChart))) {
                it->setIcon(devIcon(v.prevDayPct));
                it->setToolTip(prevDayTotalTooltip);
            }
            setTwoLine(m_marketValueTable, mr, static_cast<int>(MC::Performance),
                       profitStr, perfColor(v.profitLoss), profitPctStr, perfColor(v.profitLossPct));
            setTwoLine(m_marketValueTable, mr, static_cast<int>(MC::PurchaseMarketValue),
                       purchaseStr, neutral, curValStr, neutral);

            const QString cProfitMStr    = locale.toString(v.completeProfitLossMarket, 'f', 2) + QStringLiteral(" €");
            const QString cProfitMPctStr = locale.toString(v.completeProfitPctMarket,  'f', 2) + QStringLiteral(" %");
            const QString cPurchaseMStr  = locale.toString(v.completePurchaseMarket,   'f', 2) + QStringLiteral(" €");
            const QString cCurValMStr    = locale.toString(v.completeCurValueMarket,   'f', 2) + QStringLiteral(" €");
            setTwoLine(m_marketValueTable, mr, static_cast<int>(MC::CompletePerformance),
                       cProfitMStr, perfColor(v.completeProfitLossMarket), cProfitMPctStr, perfColor(v.completeProfitPctMarket));
            setTwoLine(m_marketValueTable, mr, static_cast<int>(MC::CompletePurchaseMarketValue),
                       cPurchaseMStr, neutral, cCurValMStr, neutral);
            if (auto* it = m_marketValueTable->item(mr, static_cast<int>(MC::CompleteChart)))
                it->setIcon(devIcon(v.completeProfitPctMarket));
        }

        const QString priceStr = ValueFormatter::formatPrice(newPrice);
        addStatusMessage(
            tr("Kurswert aktualisiert: %1 — %2")
                .arg(m_refreshShare.name(), priceStr),
            MessageType::Success);

        m_marketValueStateLabel->setText(tr("Kurswert: %1").arg(priceStr));

        m_marketDone = true;
        if (m_dailyDone)
            onRefreshShareFinished();
    }
}

void MainWindow::failMarketPriceStep(const QString& message)
{
    addStatusMessage(message, MessageType::Error);
    m_marketDone    = true;
    m_errorOccurred = true; // signals onRefreshShareFinished() to stop the queue

    // Let the daily parser finish on its own — do not cancel it
    if (m_dailyDone)
        onRefreshShareFinished();
}

// ── onDailyValuesUpdated ──────────────────────────────────────────────────────

void MainWindow::onDailyValuesUpdated(const ParserLib::ParserInfoState& state)
{
    using EC = ParserLib::ParserErrorCode;

    // Update progress bar
    m_dailyValuesProgress->setValue(state.percentage);

    // Progress state labels
    if (state.lastErrorCode == EC::Starting) {
        m_dailyValuesStateLabel->setText(tr("Tageswerte:"));
        m_dailyValuesProgress->setValue(0);
        return;
    }
    if (state.lastErrorCode == EC::Started) {
        m_dailyValuesStateLabel->setText(
            tr("Tageswerte: lädt... (%1 %)").arg(state.percentage));
        return;
    }
    if (state.lastErrorCode == EC::ContentLoadStarted ||
        state.lastErrorCode == EC::ContentLoadFinished ||
        state.lastErrorCode == EC::SearchStarted ||
        state.lastErrorCode == EC::SearchRunning ||
        state.lastErrorCode == EC::SearchFinished) {
        m_dailyValuesStateLabel->setText(
            tr("Tageswerte: %1 %").arg(state.percentage));
        return;
    }

    // ── Error handling ────────────────────────────────────────────────────
    if (state.lastErrorCode < EC::NoError) {
        if (m_dailyDone) return; // guard against double-firing
        QString errMsg = describeFetchError(tr("Tageswerte"),
                                            m_refreshShare.name(), state);

        // EODHD kennt das Kürzel nicht (HTTP 404 bzw. "Ticker Not Found.",
        // v1.37.0): ISIN für eine neue Ticker-Suche vormerken. Nur vormerken —
        // nichts wird sofort gesucht und kein Kürzel geändert (Nessies
        // Vorgaben F2/G1, 15.12.2026). "Alle aktualisieren" bricht wie bisher ab.
        const QString isin = m_refreshShare.isin().trimmed();
        if (state.symbolNotFound && !isin.isEmpty()) {
            if (ShareTickerRepository().markNeedsSearch(
                    QString::fromLatin1(TickerListUpdater::kProvider), isin)) {
                errMsg += tr(" — ISIN %1 für eine neue Ticker-Suche vorgemerkt "
                             "(\"API-Einstellungen\", Reiter EODHD)").arg(isin);
            }
        }
        addStatusMessage(errMsg, MessageType::Error);

        m_dailyDone     = true;
        m_errorOccurred = true; // signals onRefreshShareFinished() to stop the queue

        // Let the market parser finish on its own — do not cancel it
        if (m_marketDone)
            onRefreshShareFinished();
        return;
    }

    // ── Finished ──────────────────────────────────────────────────────────
    if (state.lastErrorCode == EC::Finished) {
        // guard against double-firing; m_fxWaiting: the step already
        // continues with the exchange rates (v1.42.0)
        if (m_dailyDone || m_fxWaiting) return;

        // Feature 21.07.2026: last_internet_update wurde bisher nur von
        // onMarketValuesUpdated() gesetzt — ein reiner DailyValues-Refresh
        // (ShareUpdateType::DailyValues) blieb dadurch unberücksichtigt,
        // obwohl der Internet-Zugriff erfolgreich war. Analog zu
        // onMarketValuesUpdated() unbedingt bei Finished setzen (auch wenn
        // dvList leer ist oder der Upsert unten fehlschlägt — der
        // Internet-Abruf selbst war erfolgreich), damit
        // ShareRepository::maxLastInternetUpdate() auch reine
        // Tageswerte-Refreshs im Portfolio-Label widerspiegelt.
        const QString now = QDateTime::currentDateTime().toString(Qt::ISODate);
        ShareRepository().updateLastInternetUpdate(m_refreshShare.guid(), now);

        const QList<ParserLib::DailyValues>& dvList = state.dailyValuesList;

        QList<DailyValuesObject> objects;
        objects.reserve(dvList.size());
        for (const auto& dv : dvList) {
            objects.append(DailyValuesObject(
                m_refreshShare.guid(),
                dv.date,
                dv.openingPrice,
                dv.closingPrice,
                dv.top,
                dv.bottom,
                dv.volume));
        }

        // Tageswerte in Fremdwährung (v1.42.0): erst umrechnen, dann
        // speichern. Der Schritt schliesst sich dort selbst ab, ggf. erst
        // nach dem Abruf der Devisenkurse.
        if (!CurrencyConverter::isEuro(m_refreshShare.dailyValuesCurrency())) {
            processForeignDailyValues(objects);
            return;
        }

        storeEuroDailyValues(objects);
        finishDailyValuesStep();
    }
}

// ── Tageswerte: Speichern und Abschluss (v1.42.0 aus onDailyValuesUpdated()) ──

void MainWindow::storeEuroDailyValues(const QList<DailyValuesObject>& objects)
{
    if (objects.isEmpty()) {
        addStatusMessage(
            tr("Tageswerte: Keine neuen Einträge für \"%1\"")
                .arg(m_refreshShare.name()),
            MessageType::Info);
        return;
    }

    DailyValuesRepository dvRepo;
    DailyValuesRepository::UpsertStats stats;
    if (!dvRepo.upsertList(objects, &stats)) {
        addStatusMessage(
            tr("Tageswerte: Speichern fehlgeschlagen für \"%1\": %2")
                .arg(m_refreshShare.name(), dvRepo.lastError().text()),
            MessageType::Error);
    } else {
        addStatusMessage(
            tr("Tageswerte aktualisiert: %1 — %2 Einträge geholt "
               "(Eingefügt: %3 / Aktualisiert: %4 / Unverändert: %5)")
                .arg(m_refreshShare.name())
                .arg(stats.fetched)
                .arg(stats.inserted)
                .arg(stats.updated)
                .arg(stats.unchanged),
            MessageType::Success);
    }

    m_dailyValuesStateLabel->setText(
        tr("Tageswerte: %1 Einträge").arg(objects.size()));
}

void MainWindow::finishDailyValuesStep()
{
    // Phase 4 der Aktiensplit-Behandlung (siehe ARCHITECTURE.md, "Offene
    // Punkte"): nach jedem Tageswert-Abruf erneut prüfen, ob der
    // gespeicherte prices_adjusted-Zustand der Splits dieser Aktie noch
    // zur (jetzt ggf. frisch aktualisierten) Kurshistorie passt. Läuft
    // unabhängig davon, ob der Abruf neue Zeilen brachte — siehe
    // refreshSplitAuditWarningsForShare(). Schreibt nichts in die
    // Datenbank; die eigentliche Korrektur bleibt dem ShareSplitsForm
    // überlassen.
    const int splitIssues = refreshSplitAuditWarningsForShare(
        m_refreshShare.guid(), m_refreshShare.name(), m_refreshShare.wkn());
    if (splitIssues > 0) {
        addStatusMessage(
            tr("Tageswerte: \"%1\" — %2 auffällige(r) Split(s) erkannt, "
               "bitte im Split-Dialog prüfen.")
                .arg(m_refreshShare.name())
                .arg(splitIssues),
            MessageType::Warning);
    }

    m_dailyDone = true;
    if (m_marketDone)
        onRefreshShareFinished();
}

void MainWindow::failDailyValuesStep(const QString& message)
{
    addStatusMessage(message, MessageType::Error);
    m_fxWaiting = false;
    m_fxPendingValues.clear();
    m_dailyDone     = true;
    m_errorOccurred = true; // signals onRefreshShareFinished() to stop the queue

    // Let the market parser finish on its own — do not cancel it
    if (m_marketDone)
        onRefreshShareFinished();
}

// ── Tageswerte in Fremdwährung (v1.42.0) ──────────────────────────────────────

namespace {

/// Erster und letzter Tag, für den Devisenkurse gebraucht werden: die
/// gelieferten Tageswerte und die noch vorläufig umgerechneten Zeilen.
void neededFxRange(const QList<DailyValuesObject>& delivered,
                   const QList<DailyValuesObject>& provisional,
                   QDate* first, QDate* last)
{
    QDate lo, hi;
    auto take = [&](const QDate& day) {
        if (!day.isValid())
            return;
        if (!lo.isValid() || day < lo) lo = day;
        if (!hi.isValid() || day > hi) hi = day;
    };
    for (const DailyValuesObject& value : delivered)
        take(value.date());
    for (const DailyValuesObject& value : provisional)
        take(value.date());
    *first = lo;
    *last  = hi;
}

} // namespace

void MainWindow::processForeignDailyValues(const QList<DailyValuesObject>& delivered)
{
    const QString currency = m_refreshShare.dailyValuesCurrency().trimmed();
    const CurrencyConverter::Unit unit = CurrencyConverter::unitOf(currency);
    if (!unit.isValid()) {
        failDailyValuesStep(tr("Tageswerte: \"%1\" — %2").arg(
            m_refreshShare.name(),
            CurrencyConverter::convertDailyValues(delivered, currency, {}).errorText));
        return;
    }

    const QList<DailyValuesObject> provisional =
        DailyValuesRepository().findProvisional(m_refreshShare.guid());
    if (delivered.isEmpty() && provisional.isEmpty()) {
        storeEuroDailyValues({});   // "Keine neuen Einträge"
        finishDailyValuesStep();
        return;
    }

    QDate first, last;
    neededFxRange(delivered, provisional, &first, &last);
    const QDate from = CurrencyConverter::rateRangeStart(first);

    const QString provider = FxRateRepository::providerEodhd();
    FxRateRepository fxRepo;
    const QDate earliest = fxRepo.earliestDate(provider, unit.baseCurrency);
    const QDate latest   = fxRepo.latestDate(provider, unit.baseCurrency);
    const bool covered   = earliest.isValid() && earliest <= from && latest >= last;

    // Schon abgedeckt, oder in diesem Lauf schon ab diesem Tag (oder
    // früher) angefragt: mehr liefert der Anbieter heute nicht, also ohne
    // Abruf umrechnen. Fehlt dann ein Kurs, greift der Rückblick bzw. die
    // Fehlermeldung des Umrechners. Braucht eine weitere Aktie Kurse vor dem
    // damals angefragten Tag (längere Historie), wird trotzdem geholt.
    const auto fetched = m_fxFetchedInRun.constFind(unit.baseCurrency);
    const bool fetchedInRun = fetched != m_fxFetchedInRun.constEnd() && fetched.value() <= from;
    if (covered || fetchedInRun) {
        completeForeignDailyValues(delivered);
        return;
    }

    // Nur holen, was fehlt: ab dem letzten gespeicherten Tag, ausser die
    // gespeicherten Kurse beginnen zu spät (neue Aktie mit älterer Historie).
    const QDate fetchFrom = (!earliest.isValid() || earliest > from) ? from : latest;
    const ShareApiUrl::Result url =
        ShareApiUrl::buildFxRatesUrl(unit.baseCurrency, fetchFrom, QDate::currentDate());
    const ShareApiSource::Source source = ShareApiSource::sourceFor(ShareParsingType::ApiEodhd);

    if (!url.ok()) {
        failDailyValuesStep(tr("Devisenkurse EUR/%1: %2 (\"%3\")")
                                .arg(unit.baseCurrency, url.error, m_refreshShare.name()));
        return;
    }
    if (source.apiKey.isEmpty()) {
        failDailyValuesStep(
            tr("Devisenkurse EUR/%1: Kein API-Schlüssel für %2 hinterlegt — bitte unter "
               "\"API-Einstellung\" eintragen (\"%3\")")
                .arg(unit.baseCurrency, source.displayName, m_refreshShare.name()));
        return;
    }

    m_fxPendingValues = delivered;
    m_fxWaiting       = true;
    m_fxRequestedFrom = fetchFrom;
    m_dailyValuesStateLabel->setText(tr("Tageswerte: Devisenkurse EUR/%1...").arg(unit.baseCurrency));
    if (!m_fxRateQuery->start(QUrl(url.url), source.apiKey, source.apiKeyQueryName,
                              unit.baseCurrency)) {
        failDailyValuesStep(tr("Devisenkurse EUR/%1: Abruf konnte nicht gestartet werden (\"%2\")")
                                .arg(unit.baseCurrency, m_refreshShare.name()));
    }
}

void MainWindow::onFxRatesFetched(bool ok, const QString& baseCurrency,
                                  const QMap<QDate, double>& rates,
                                  const ParserLib::ParserInfoState& state)
{
    if (!m_fxWaiting)
        return;   // gehört zu keinem laufenden Tageswerte-Schritt
    m_fxWaiting = false;

    if (!ok) {
        failDailyValuesStep(describeFetchError(tr("Devisenkurse EUR/%1").arg(baseCurrency),
                                               m_refreshShare.name(), state));
        return;
    }

    m_fxFetchedInRun.insert(baseCurrency, m_fxRequestedFrom);
    if (FxRateRepository().upsertRates(FxRateRepository::providerEodhd(), baseCurrency, rates) < 0) {
        failDailyValuesStep(tr("Devisenkurse EUR/%1: Speichern fehlgeschlagen (\"%2\")")
                                .arg(baseCurrency, m_refreshShare.name()));
        return;
    }
    addStatusMessage(tr("Devisenkurse EUR/%1: %2 Kurs(e) geholt").arg(baseCurrency, QString::number(rates.size())),
                     MessageType::Info);

    const QList<DailyValuesObject> delivered = m_fxPendingValues;
    m_fxPendingValues.clear();
    completeForeignDailyValues(delivered);
}

void MainWindow::completeForeignDailyValues(const QList<DailyValuesObject>& delivered)
{
    const QString currency = m_refreshShare.dailyValuesCurrency().trimmed();
    const CurrencyConverter::Unit unit = CurrencyConverter::unitOf(currency);

    QDate first, last;
    neededFxRange(delivered, {}, &first, &last);
    const QMap<QDate, double> rates = first.isValid()
        ? FxRateRepository().ratesInRange(FxRateRepository::providerEodhd(), unit.baseCurrency,
                                          CurrencyConverter::rateRangeStart(first), last)
        : QMap<QDate, double>();

    const CurrencyConverter::Result result =
        CurrencyConverter::convertDailyValues(delivered, currency, rates);
    if (!result.ok()) {
        failDailyValuesStep(tr("Tageswerte: \"%1\" — %2").arg(m_refreshShare.name(), result.errorText));
        return;
    }

    if (!result.values.isEmpty()) {
        storeEuroDailyValues(result.values);

        int provisionalCount = 0;
        QDate rateDate;
        for (const DailyValuesObject& value : result.values) {
            if (value.isProvisional())
                ++provisionalCount;
            if (!rateDate.isValid() || value.fxRateDate() > rateDate)
                rateDate = value.fxRateDate();
        }
        addStatusMessage(
            tr("Tageswerte: \"%1\" aus %2 in EUR umgerechnet (Devisenkurse EUR/%3 bis %4)")
                .arg(m_refreshShare.name(), currency, unit.baseCurrency,
                     rateDate.toString(QStringLiteral("dd.MM.yyyy"))),
            MessageType::Info);
        if (provisionalCount > 0) {
            addStatusMessage(
                tr("Tageswerte: \"%1\" — %2 Wert(e) vorläufig mit dem Devisenkurs eines "
                   "Vortags umgerechnet; sie werden beim nächsten Abruf nachgerechnet.")
                    .arg(m_refreshShare.name(), QString::number(provisionalCount)),
                MessageType::Info);
        }
    } else {
        storeEuroDailyValues({});   // "Keine neuen Einträge"
    }

    if (m_refetchFullHistory)
        reportUnconvertedOlderDailyValues(delivered);

    const int recomputed = recomputeProvisionalDailyValues(m_refreshShare.guid());
    if (recomputed < 0) {
        failDailyValuesStep(tr("Tageswerte: Nachrechnen fehlgeschlagen für \"%1\"")
                                .arg(m_refreshShare.name()));
        return;
    }
    if (recomputed > 0) {
        addStatusMessage(
            tr("Tageswerte: \"%1\" — %2 vorläufige(r) Wert(e) mit dem genauen Devisenkurs "
               "nachgerechnet.").arg(m_refreshShare.name(), QString::number(recomputed)),
            MessageType::Info);
    }

    finishDailyValuesStep();
}

int MainWindow::recomputeProvisionalDailyValues(const QString& shareGuid)
{
    DailyValuesRepository dvRepo;
    FxRateRepository      fxRepo;
    const QString provider = FxRateRepository::providerEodhd();

    QList<DailyValuesObject> exact;
    const QList<DailyValuesObject> provisional = dvRepo.findProvisional(shareGuid);
    for (const DailyValuesObject& value : provisional) {
        // Die Basiswährung der Zeile, nicht die heutige des Papiers — ein
        // Papier kann den Ticker gewechselt haben.
        const CurrencyConverter::Unit unit = CurrencyConverter::unitOf(value.fxCurrency());
        if (!unit.isValid())
            continue;
        const std::optional<double> exactRate = fxRepo.rateOn(provider, unit.baseCurrency, value.date());
        const std::optional<double> oldRate   = fxRepo.rateOn(provider, unit.baseCurrency, value.fxRateDate());
        if (!exactRate || !oldRate)
            continue;
        exact.append(CurrencyConverter::recomputed(value, *oldRate, *exactRate));
    }

    if (exact.isEmpty())
        return 0;
    return dvRepo.upsertList(exact) ? static_cast<int>(exact.size()) : -1;
}

// ── setupTableDelegates ───────────────────────────────────────────────────────

void MainWindow::setupTableDelegates()
{
    // One delegate instance per table — parented so Qt manages lifetime.
    // setItemDelegateForColumn() does NOT take ownership; the parent does.

    // Depotwert tab — two-line columns
    using FC = FinalValueColumn;
    auto* delF = new TwoLineDelegate(m_finalValueTable);
    for (int col : {
            static_cast<int>(FC::BrokerageDividend),
            static_cast<int>(FC::Price),
            static_cast<int>(FC::PrevDay),
            static_cast<int>(FC::Performance),
            static_cast<int>(FC::PurchaseFinalValue),
            static_cast<int>(FC::CompletePerformance),
            static_cast<int>(FC::CompletePurchaseFinalValue) }) {
        m_finalValueTable->setItemDelegateForColumn(col, delF);
        m_finalValueFooter->setItemDelegateForColumn(col, delF);
    }

    // Marktwert tab — two-line columns
    using MC = MarketValueColumn;
    auto* delM = new TwoLineDelegate(m_marketValueTable);
    for (int col : {
            static_cast<int>(MC::Price),
            static_cast<int>(MC::PrevDay),
            static_cast<int>(MC::Performance),
            static_cast<int>(MC::PurchaseMarketValue),
            static_cast<int>(MC::CompletePerformance),
            static_cast<int>(MC::CompletePurchaseMarketValue) }) {
        m_marketValueTable->setItemDelegateForColumn(col, delM);
        m_marketValueFooter->setItemDelegateForColumn(col, delM);
    }

    // Center the decoration (icon) in all icon columns of both tabs and footers.
    auto* iconDelF = new CenterIconDelegate(m_finalValueTable);
    for (int col : { static_cast<int>(FC::Icon),
                     static_cast<int>(FC::PrevDayChart),
                     static_cast<int>(FC::CompleteChart) }) {
        m_finalValueTable->setItemDelegateForColumn(col, iconDelF);
        m_finalValueFooter->setItemDelegateForColumn(col, iconDelF);
    }
    auto* iconDelM = new CenterIconDelegate(m_marketValueTable);
    for (int col : { static_cast<int>(MC::Icon),
                     static_cast<int>(MC::PrevDayChart),
                     static_cast<int>(MC::CompleteChart) }) {
        m_marketValueTable->setItemDelegateForColumn(col, iconDelM);
        m_marketValueFooter->setItemDelegateForColumn(col, iconDelM);
    }

    // The Depotwert footer merges Preis+(Chart-)Icon+Vortag into a single
    // right-aligned row label whose span anchor is the Price column. Give that
    // column a plain-text delegate in the FOOTER only, so the label renders —
    // the two-line price delegate would swallow plain DisplayRole text. The
    // main table keeps its two-line price delegate untouched.
    m_finalValueFooter->setItemDelegateForColumn(static_cast<int>(FC::Price), iconDelF);
    // The "Kosten / Dividenden (ges.)" footer label is two-line; its span anchor
    // is the Icon column, which therefore uses the two-line delegate (footer only).
    m_finalValueFooter->setItemDelegateForColumn(static_cast<int>(FC::Icon), delF);
}

// ── updatePortfolioFooters ────────────────────────────────────────────────────

void MainWindow::updatePortfolioFooters(const QList<ShareValues>& shareValues)
{
    const QLocale locale;
    const QColor  neutral = palette().color(QPalette::Text);
    QColor        muted   = neutral;
    muted.setAlpha(140);

    auto perfColor = [this](double value) -> QColor {
        if (value > 0.0) return AppSettings::instance().logColorAt(5);
        if (value < 0.0) return AppSettings::instance().logColorAt(3);
        return palette().color(QPalette::Text);
    };

    auto devIcon = [](double pct) -> QIcon {
        if (pct >  2.0)  return IconProvider::icon(IconProvider::PositivStrong);
        if (pct >  0.0)  return IconProvider::icon(IconProvider::PositivNormal);
        if (pct <  -2.0) return IconProvider::icon(IconProvider::NegativStrong);
        if (pct <  0.0)  return IconProvider::icon(IconProvider::NegativNormal);
        return IconProvider::icon(IconProvider::Neutral);
    };

    auto makeFooterItem = [&](const QString& top,    const QColor& topColor,
                               const QString& bottom, const QColor& bottomColor) {
        auto* item = new QTableWidgetItem();
        item->setData(TwoLineRole::Top,         top);
        item->setData(TwoLineRole::Bottom,       bottom);
        item->setData(TwoLineRole::TopColor,     topColor);
        item->setData(TwoLineRole::BottomColor,  bottomColor);
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        return item;
    };

    auto makeTextItem = [&](const QString& text, const QColor& color = QColor(Qt::black),
                             Qt::Alignment align = Qt::AlignRight | Qt::AlignVCenter) {
        auto* item = new QTableWidgetItem(text);
        item->setForeground(color);
        item->setTextAlignment(align);
        item->setFlags(item->flags() & ~Qt::ItemIsEditable);
        return item;
    };

    // ── Depotwert footer ──────────────────────────────────────────────────
    double bd = 0, tPurchase = 0, tCurValue = 0, tProfit = 0, tProfitPct = 0;
    double cPurchase = 0, cCurValue = 0, cProfit = 0, cProfitPct = 0;
    ShareCalculator::portfolioTotalsFinal(shareValues,
        bd, tPurchase, tCurValue, tProfit, tProfitPct,
        cPurchase, cCurValue, cProfit, cProfitPct);

    // Initialise footer rows (3 rows: Einzahlung / Entwicklung / Depotstand)
    for (int r = 0; r < 3; ++r) {
        if (m_finalValueFooter->item(r, 0) == nullptr) {
            for (int c = 0; c < m_finalValueFooter->columnCount(); ++c)
                m_finalValueFooter->setItem(r, c, new QTableWidgetItem());
        }
    }
    m_finalValueFooter->setRowHeight(0, 34);
    m_finalValueFooter->setRowHeight(1, 34);
    m_finalValueFooter->setRowHeight(2, 34);

    // Separate totals for the Kosten / Dividenden cell (2-line, middle row).
    // Feature 02.08.2026: Gesamtänderung Vortag über das ganze Portfolio —
    // Summe der bereits pro Aktie gerundeten Einzelwerte (nicht: Summe der
    // Rohwerte, dann einmal gerundet), damit die Portfolio-Summe exakt der
    // Summe der einzelnen Grid-Tooltips entspricht.
    double tBrokerage = 0.0, tDividend = 0.0, tPrevDayTotal = 0.0;
    for (const ShareValues& v : shareValues) {
        tBrokerage    += v.totalBrokerage;
        tDividend     += v.totalDividend;
        tPrevDayTotal += ShareCalculator::roundAway(v.volume * v.prevDayDiff);
    }
    const QString footerPrevDayTooltip =
        tr("<div style=\"white-space:nowrap;\">Gesamtänderung Portfolio: %1</div>")
            .arg(formatSignedMoneyMaybeColored(tPrevDayTotal, perfColor(tPrevDayTotal)));

    using FC = FinalValueColumn;
    // Merge Preis + (Chart-)Icon + Vortag so the row label is right-aligned up
    // to the Vortag column, mirroring the Marktwert footer. The Kosten /
    // Dividenden column (left of Preis) stays separate for its own 2-line total.
    m_finalValueFooter->setSpan(0, static_cast<int>(FC::Price), 1, 3);
    m_finalValueFooter->setSpan(1, static_cast<int>(FC::Price), 1, 3);
    m_finalValueFooter->setSpan(2, static_cast<int>(FC::Price), 1, 3);

    // Row 0 — Einzahlung (gesamt): single-line (current Depotstand is row 2).
    m_finalValueFooter->setItem(0, static_cast<int>(FC::Price),
        makeTextItem(tr("Einzahlung (gesamt)"), neutral, Qt::AlignRight | Qt::AlignVCenter));
    // Tooltip auf den Span-Anker (Price) gesetzt — der Span deckt
    // Preis/Chart-Icon/Vortag ab (setSpan oben), Hovern über die
    // Vortag-Spalte des Footers zeigt daher denselben Tooltip.
    m_finalValueFooter->item(0, static_cast<int>(FC::Price))->setToolTip(footerPrevDayTooltip);
    m_finalValueFooter->setItem(0, static_cast<int>(FC::PurchaseFinalValue),
        makeFooterItem(locale.toString(tPurchase, 'f', 2) + QStringLiteral(" €"), neutral,
                       QString(), muted));
    m_finalValueFooter->setItem(0, static_cast<int>(FC::CompletePurchaseFinalValue),
        makeFooterItem(locale.toString(cPurchase, 'f', 2) + QStringLiteral(" €"), neutral,
                       QString(), muted));

    // Row 1 — Entwicklung (gesamt); Kosten / Dividenden total (2-line) in the
    // Kosten / Dividenden column, plus the complete-development icon.
    m_finalValueFooter->setItem(1, static_cast<int>(FC::Price),
        makeTextItem(tr("Entwicklung (gesamt)"), neutral, Qt::AlignRight | Qt::AlignVCenter));
    m_finalValueFooter->item(1, static_cast<int>(FC::Price))->setToolTip(footerPrevDayTooltip);
    // "Kosten / Dividenden (ges.)" label, two-line to match its value:
    // Kosten (top) / Dividenden (bottom), both full neutral (no dimming).
    m_finalValueFooter->setSpan(1, static_cast<int>(FC::Icon), 1, 4);
    m_finalValueFooter->setItem(1, static_cast<int>(FC::Icon),
        makeFooterItem(tr("Kosten (ges.)"),     neutral,
                       tr("Dividenden (ges.)"), neutral));
    m_finalValueFooter->setItem(1, static_cast<int>(FC::BrokerageDividend),
        makeFooterItem(locale.toString(tBrokerage, 'f', 2) + QStringLiteral(" €"), neutral,
                       locale.toString(tDividend, 'f', 2) + QStringLiteral(" €"), neutral));
    m_finalValueFooter->setItem(1, static_cast<int>(FC::Performance),
        makeFooterItem(locale.toString(tProfit, 'f', 2) + QStringLiteral(" €"),
                       perfColor(tProfit),
                       locale.toString(tProfitPct, 'f', 2) + QStringLiteral(" %"),
                       perfColor(tProfitPct)));
    m_finalValueFooter->setItem(1, static_cast<int>(FC::CompletePerformance),
        makeFooterItem(locale.toString(cProfit, 'f', 2) + QStringLiteral(" €"),
                       perfColor(cProfit),
                       locale.toString(cProfitPct, 'f', 2) + QStringLiteral(" %"),
                       perfColor(cProfitPct)));
    {
        auto* chartItem = new QTableWidgetItem();
        chartItem->setIcon(devIcon(cProfitPct));
        chartItem->setFlags(chartItem->flags() & ~Qt::ItemIsEditable);
        m_finalValueFooter->setItem(1, static_cast<int>(FC::CompleteChart), chartItem);
    }

    // Row 2 — Aktueller Depotstand: single-line.
    m_finalValueFooter->setItem(2, static_cast<int>(FC::Price),
        makeTextItem(tr("Aktueller Depotstand"), neutral, Qt::AlignRight | Qt::AlignVCenter));
    m_finalValueFooter->item(2, static_cast<int>(FC::Price))->setToolTip(footerPrevDayTooltip);
    m_finalValueFooter->setItem(2, static_cast<int>(FC::PurchaseFinalValue),
        makeFooterItem(locale.toString(tCurValue, 'f', 2) + QStringLiteral(" €"), neutral,
                       QString(), muted));
    m_finalValueFooter->setItem(2, static_cast<int>(FC::CompletePurchaseFinalValue),
        makeFooterItem(locale.toString(cCurValue, 'f', 2) + QStringLiteral(" €"), neutral,
                       QString(), muted));

    // Mirror column widths from main table
    for (int c = 0; c < m_finalValueTable->columnCount(); ++c)
        m_finalValueFooter->setColumnWidth(c, m_finalValueTable->columnWidth(c));

    // ── Marktwert footer ──────────────────────────────────────────────────
    double mPurchase = 0, mCurValue = 0, mProfit = 0, mProfitPct = 0;
    ShareCalculator::portfolioTotalsMarket(shareValues,
        mPurchase, mCurValue, mProfit, mProfitPct);

    double mcPurchase = 0, mcCurValue = 0, mcProfit = 0, mcProfitPct = 0;
    ShareCalculator::portfolioCompleteTotalsMarket(shareValues,
        mcPurchase, mcCurValue, mcProfit, mcProfitPct);

    for (int r = 0; r < 3; ++r) {
        if (m_marketValueFooter->item(r, 0) == nullptr) {
            for (int c = 0; c < m_marketValueFooter->columnCount(); ++c)
                m_marketValueFooter->setItem(r, c, new QTableWidgetItem());
        }
    }
    m_marketValueFooter->setRowHeight(0, 34);
    m_marketValueFooter->setRowHeight(1, 34);
    m_marketValueFooter->setRowHeight(2, 34);

    // Merge only the label area (Icon..Vortag) so the row label is right-aligned
    // up to the Vortag column. Columns after Vortag are NOT merged (matches C#).
    m_marketValueFooter->setSpan(0, 0, 1, 7);
    m_marketValueFooter->setSpan(1, 0, 1, 7);
    m_marketValueFooter->setSpan(2, 0, 1, 7);

    using MC = MarketValueColumn;
    // Row 0 — Einzahlung (gesamt): only the Einzahlung total (the current
    // Marktwert total is shown in row 2 "Aktueller Depotstand").
    m_marketValueFooter->setItem(0, static_cast<int>(MC::Icon),
        makeTextItem(tr("Einzahlung (gesamt)"), neutral, Qt::AlignRight | Qt::AlignVCenter));
    // tPrevDayTotal/footerPrevDayTooltip oben beim Depotwert-Footer berechnet —
    // Wert ist brokerageunabhängig (Anteile x Vortagsdiff) und daher für
    // beide Footer identisch, keine zweite Berechnung nötig.
    m_marketValueFooter->item(0, static_cast<int>(MC::Icon))->setToolTip(footerPrevDayTooltip);
    m_marketValueFooter->setItem(0, static_cast<int>(MC::PurchaseMarketValue),
        makeFooterItem(locale.toString(mPurchase, 'f', 2) + QStringLiteral(" €"), neutral,
                       QString(), muted));
    m_marketValueFooter->setItem(0, static_cast<int>(MC::CompletePurchaseMarketValue),
        makeFooterItem(locale.toString(mcPurchase, 'f', 2) + QStringLiteral(" €"), neutral,
                       QString(), muted));

    // Row 1 — Entwicklung (gesamt)
    m_marketValueFooter->setItem(1, static_cast<int>(MC::Icon),
        makeTextItem(tr("Entwicklung (gesamt)"), neutral, Qt::AlignRight | Qt::AlignVCenter));
    m_marketValueFooter->item(1, static_cast<int>(MC::Icon))->setToolTip(footerPrevDayTooltip);
    m_marketValueFooter->setItem(1, static_cast<int>(MC::Performance),
        makeFooterItem(locale.toString(mProfit, 'f', 2) + QStringLiteral(" €"),
                       perfColor(mProfit),
                       locale.toString(mProfitPct, 'f', 2) + QStringLiteral(" %"),
                       perfColor(mProfitPct)));
    m_marketValueFooter->setItem(1, static_cast<int>(MC::CompletePerformance),
        makeFooterItem(locale.toString(mcProfit, 'f', 2) + QStringLiteral(" €"),
                       perfColor(mcProfit),
                       locale.toString(mcProfitPct, 'f', 2) + QStringLiteral(" %"),
                       perfColor(mcProfitPct)));
    {
        auto* chartItem = new QTableWidgetItem();
        chartItem->setIcon(devIcon(mcProfitPct));
        chartItem->setFlags(chartItem->flags() & ~Qt::ItemIsEditable);
        m_marketValueFooter->setItem(1, static_cast<int>(MC::CompleteChart), chartItem);
    }

    // Row 2 — Aktueller Depotstand = Summe der Kurswerte, genau wie im
    // Depotwert-Footer (Bugfix 25.10.2026, Entscheidung 3: bis 25.10.2026 stand
    // hier Kurswert + realisierter Gewinn, bei leerem Depot also ein Betrag
    // ungleich 0). Realisierte Gewinne zeigt nur die Gesamt-Spalte.
    m_marketValueFooter->setItem(2, static_cast<int>(MC::Icon),
        makeTextItem(tr("Aktueller Depotstand"), neutral, Qt::AlignRight | Qt::AlignVCenter));
    m_marketValueFooter->item(2, static_cast<int>(MC::Icon))->setToolTip(footerPrevDayTooltip);
    m_marketValueFooter->setItem(2, static_cast<int>(MC::PurchaseMarketValue),
        makeFooterItem(locale.toString(mCurValue, 'f', 2) + QStringLiteral(" €"), neutral,
                       QString(), muted));
    m_marketValueFooter->setItem(2, static_cast<int>(MC::CompletePurchaseMarketValue),
        makeFooterItem(locale.toString(mcCurValue, 'f', 2) + QStringLiteral(" €"), neutral,
                       QString(), muted));

    for (int c = 0; c < m_marketValueTable->columnCount(); ++c)
        m_marketValueFooter->setColumnWidth(c, m_marketValueTable->columnWidth(c));
}

// ── refreshPortfolioFooters ───────────────────────────────────────────────────

void MainWindow::refreshPortfolioFooters()
{
    // Recompute ShareValues for ALL shares (not just the one just refreshed) —
    // the footer totals are portfolio-wide aggregates, so a single-share price
    // update still needs a full recompute to stay correct.
    ShareRepository shareRepo;
    const QList<ShareObject> shares = shareRepo.findAll();

    QList<ShareValues> allValues;
    allValues.reserve(shares.size());
    for (const ShareObject& share : shares) {
        allValues.append(ShareCalculator::compute(
            share.guid(), share.curPrice(), share.prevDayPrice()));
    }

    updatePortfolioFooters(allValues);

    // Neue Kurse ändern auch die Werte im Tab "Depot- vs. Marktwert"
    // (ergänzt 27.10.2026).
    invalidateCalculationOverview();
}

// ── onSaveCalculationReport ───────────────────────────────────────────────────

void MainWindow::onSaveCalculationReport()
{
    const QString suggested =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
        + QStringLiteral("/spm-berechnungsbericht-")
        + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"))
        + QStringLiteral(".txt");

    const QString path = QFileDialog::getSaveFileName(
        this, tr("Berechnungsbericht speichern"), suggested, tr("Textdateien (*.txt)"));
    if (path.isEmpty())
        return; // vom Benutzer abgebrochen

    const CalculationReportInput input = CalculationReport::collect(
        QDateTime::currentDateTime(), AppSettings::instance().portfolioPath());

    // Zwei Dateien aus einem Aufruf (Nessies Vorgabe 24.10.2026): Realwerte
    // unter dem gewählten Namen, die anonymisierte Fassung daneben.
    const QString anonPath = CalculationReport::anonymizedFilePath(path);

    QString error;
    if (!CalculationReport::writeToFile(path, CalculationReport::build(input), &error)
        || !CalculationReport::writeToFile(anonPath,
                                           CalculationReport::build(CalculationReport::anonymize(input)),
                                           &error)) {
        OwnMessageBox::critical(this, tr("Fehler"),
                                tr("Der Berechnungsbericht konnte nicht geschrieben werden:\n%1")
                                    .arg(error));
        return;
    }

    addStatusMessage(tr("Berechnungsbericht gespeichert: %1 (anonymisiert: %2)").arg(path, anonPath),
                     MessageType::Success);
}

// ── activePortfolioTable ──────────────────────────────────────────────────────

QTableWidget* MainWindow::activePortfolioTable() const
{
    switch (m_portfolioTabs->currentIndex()) {
    case kTabFinalValue:  return m_finalValueTable;
    case kTabMarketValue: return m_marketValueTable;
    default:              return nullptr; // Chart-Tab
    }
}

// ── invalidatePortfolioChart ──────────────────────────────────────────────────

void MainWindow::invalidatePortfolioChart()
{
    m_portfolioChartDirty   = true;
    m_marketValueChartDirty = true;

    // Liegt ein Chart-Tab gerade vorn, sofort neu rechnen — sonst zeigte er
    // bis zum nächsten Tabwechsel veraltete Zahlen.
    if (m_portfolioTabs->currentIndex() == kTabPortfolioChart)
        ensurePortfolioChartUpToDate();
    else if (m_portfolioTabs->currentIndex() == kTabMarketValueChart)
        ensureMarketValueChartUpToDate();
}

// ── ensurePortfolioChartUpToDate ──────────────────────────────────────────────

void MainWindow::ensurePortfolioChartUpToDate()
{
    ensureChartTabUpToDate(m_portfolioChart, m_portfolioChartContainer,
                           m_portfolioChartDirty, kTabPortfolioChart,
                           PortfolioChartMode::Development);
}

// ── ensureMarketValueChartUpToDate ────────────────────────────────────────────

void MainWindow::ensureMarketValueChartUpToDate()
{
    ensureChartTabUpToDate(m_marketValueChart, m_marketValueChartContainer,
                           m_marketValueChartDirty, kTabMarketValueChart,
                           PortfolioChartMode::MarketValue);
}

// ── ensureChartTabUpToDate ────────────────────────────────────────────────────

void MainWindow::ensureChartTabUpToDate(ViewPortfolioChart*& chart, QWidget* container,
                                        bool& dirty, int tabIndex, PortfolioChartMode mode)
{
    if (!dirty && chart)
        return;

    if (!chart) {
        // Erst hier erzeugen: der Konstruktor liest bereits das gesamte
        // Portfolio (siehe ViewPortfolioChart), was zum Zeitpunkt von
        // setupCentralWidget() noch gar nicht möglich wäre.
        chart = new ViewPortfolioChart(mode, container);
        container->layout()->addWidget(chart);

        connect(chart, &ViewPortfolioChart::titleInfoChanged,
                this, [this, tabIndex](const QString& infoText) {
                    // Zeitraum und Entwicklung bzw. Marktwert wandern in den
                    // Tab-Tooltip — der Tab-Text selbst soll seine Breite
                    // nicht ändern.
                    m_portfolioTabs->setTabToolTip(tabIndex, infoText);
                });
        m_portfolioTabs->setTabToolTip(tabIndex, chart->rangeInfo());
    } else {
        chart->reload();
    }

    dirty = false;
}

// ── invalidateCalculationOverview ─────────────────────────────────────────────

void MainWindow::invalidateCalculationOverview()
{
    m_calculationOverviewDirty = true;

    // Liegt der Tab vorn, sofort neu rechnen — außer während eines Abrufs,
    // dann holt finaliseRefresh() das einmal nach (siehe Header).
    if (!m_refreshInProgress && m_portfolioTabs->currentIndex() == kTabCalculationOverview)
        ensureCalculationOverviewUpToDate();
}

// ── ensureCalculationOverviewUpToDate ─────────────────────────────────────────

void MainWindow::ensureCalculationOverviewUpToDate()
{
    if (!m_calculationOverviewDirty && m_calculationOverview)
        return;

    // collect() liest das ganze Portfolio und rechnet die Chart-Historie je
    // Aktie — bei großen Depots spürbar, daher der Warte-Mauszeiger.
    QApplication::setOverrideCursor(Qt::WaitCursor);
    if (!m_calculationOverview) {
        m_calculationOverview = new ViewCalculationOverview(m_calculationOverviewContainer);
        m_calculationOverviewContainer->layout()->addWidget(m_calculationOverview);

        // "Bericht speichern…" im Tab schreibt denselben Bericht wie das
        // Hilfe-Menü — im Tab ohne Debug-Schalter erreichbar.
        connect(m_calculationOverview, &ViewCalculationOverview::saveReportRequested,
                this, &MainWindow::onSaveCalculationReport);
    } else {
        m_calculationOverview->reload();
    }
    QApplication::restoreOverrideCursor();

    m_calculationOverviewDirty = false;
}
