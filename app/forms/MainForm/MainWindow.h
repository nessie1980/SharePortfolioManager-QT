// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QMainWindow>
#include <QAction>
#include <QMenu>
#include <QToolBar>
#include <QTableWidget>
#include <QTabWidget>
#include <QLabel>
#include <QProgressBar>
#include <QGroupBox>
#include <QTextEdit>
#include <QLineEdit>
#include <QSoundEffect>
#include <QPoint>
#include <QSystemTrayIcon>

#include "../../config/WebSitesConfig.h"
#include "../../config/DocumentsConfig.h"
#include "../ShareAddForm/ViewShareAdd.h"
#include "../ShareEditForm/ViewShareEdit.h"
#include "../PortfolioChartForm/ViewPortfolioChart.h"
#include "../CalculationOverviewForm/ViewCalculationOverview.h"
#include "../ApiSettingsForm/ApiSettingsForm.h"   // UsageMap (v1.35.0)
#include "../../models/ShareObject.h"
#include "../../../libs/parser/src/Parser.h"
#include "../../../libs/parser/src/DataTypes.h"
#include "TwoLineDelegate.h"
#include "CenterIconDelegate.h"
#include "../../utils/ShareCalculator.h"
#include "../../utils/ShareUpdateRules.h"
#include "../../utils/PdfTextExtractor.h"
#include "../../utils/SplitAudit.h"
#include "../../utils/TickerCatalog.h"
#include "../../core/Database.h"          // DepotNumberMigrationReport
#include "../../models/DailyValuesObject.h"

#include <QDate>
#include <QList>
#include <QMap>
#include <QQueue>

class QNetworkAccessManager;
class EodhdUserStatusQuery;
class EodhdExchangeListQuery;
class FxRateQuery;

/**
 * @brief Main application window.
 *
 * Layout (top to bottom):
 * - Menu bar  (Datei | Einstellungen | API-Einstellung | Hilfe)
 * - Toolbar   (Neu | Öffnen | --- | Alle aktualisieren | Aktualisieren | --- | Hinzufügen | Editieren | Entfernen)
 * - Portfolio label ("Portfolio-Übersicht ( Einträge: X ) / Letzte Aktualisierung: -")
 * - QTabWidget:
 *     - "Kompletter Depotwert"  (final value)
 *     - "Depotwert-Chart"       (ViewPortfolioChart, Development)
 *     - "Kompletter Marktwert"  (market value)
 *     - "Marktwert-Chart"       (ViewPortfolioChart, MarketValue — 17.10.2026)
 *     - "Depot- vs. Marktwert"  (ViewCalculationOverview — 27.10.2026)
 * - Bottom area (horizontal, via QSplitter):
 *     - Left  (~75%): Status-Meldungen (scrollable log)
 *     - Right (~25%): Direkte Dokumentenerfassung (compact) + Aktualisierungs-Status (2 progress bars)
 * - Status bar
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    /**
     * @brief Schaltet modale Start-Meldungen fuer den ganzen Prozess frei.
     *
     * Standard ist AUS. `main.cpp` schaltet sie fuer die Anwendung ein; jedes
     * Testziel bleibt damit still, ohne selbst etwas tun zu muessen — auch
     * ein kuenftig neu angelegtes.
     *
     * Die Richtung ist bewusst so herum (04.09.2026). Die beiden Fehlermodi
     * sind unsymmetrisch: vergisst jemand die Zeile in `main.cpp`, fehlt ein
     * Dialog — aergerlich, aber sofort sichtbar. Vergaesse ein Testziel den
     * umgekehrten Aufruf, haengt es an einem Klick, den niemand macht, und
     * die CI liefe in den Zeitablauf statt in einen Fehlschlag.
     *
     * @note Bis hierhin setzte allein der Test-Konstruktor mit dem
     * QNetworkAccessManager das Kennzeichen auf false. `tst_mainwindow`
     * benutzt aber 36-mal den Produktivkonstruktor; dort war der Schutz
     * wirkungslos. Dass die beiden bestehenden Start-Hinweise trotzdem nie
     * gestoert haben, lag nur daran, dass ihr Text in diesen Tests leer
     * bleibt und die Methoden vorher aussteigen — kein Schutz, sondern
     * Zufall. Aufgefallen ist das erst, als der PDF-Wandler-Dialog dazukam
     * (siehe ARCHITECTURE.md, "Fehlendes pdftotext wird nicht als solches
     * benannt").
     */
    static void setStartupDialogsEnabled(bool enabled);

    /**
     * @brief Schaltet die EODHD-Statusabfrage (`/api/user`) für den ganzen
     * Prozess frei (v1.37.0).
     *
     * Standard ist AUS, `main.cpp` schaltet sie für die Anwendung ein —
     * dieselbe Richtung wie bei setStartupDialogsEnabled(). Grund: Die
     * Abfrage läuft nach jeder Aktualisierung über denselben
     * QNetworkAccessManager wie die Kursabrufe. Die vorhandenen Tests mit
     * FakeNetworkAccessManager zählen ihre Anfragen (requestCount()); eine
     * zusätzliche Statusabfrage würde sie verfälschen, und mit dem
     * Produktivkonstruktor ginge sie ins echte Netz. Tests der
     * Kontingentzeile schalten sie gezielt ein und danach wieder aus.
     */
    static void setEodhdStatusQueryEnabled(bool enabled);

    explicit MainWindow(QWidget* parent = nullptr);

    /**
     * @brief Test-only constructor: injects a QNetworkAccessManager into both
     * internal Parser instances (m_parserMarketValues, m_parserDailyValues).
     *
     * Lets unit tests exercise the real refresh flow (startRefreshForShare(),
     * onMarketValuesUpdated(), onDailyValuesUpdated(), onRefreshShareFinished(),
     * "Alle aktualisieren") against a ParserTestUtils::FakeNetworkAccessManager
     * (see tests/parser/FakeNetworkAccessManager.h) instead of a real network,
     * while running through the exact same production code path otherwise.
     *
     * @param networkManagerForTesting  Non-null QNetworkAccessManager (typically
     *        a FakeNetworkAccessManager) to inject into both parsers. Ownership
     *        stays with the caller. Must not be null — use the
     *        MainWindow(QWidget*) constructor in production code.
     * @param parent  Optional parent widget.
     */
    explicit MainWindow(QNetworkAccessManager* networkManagerForTesting, QWidget* parent = nullptr);

    ~MainWindow() override = default;

    // ── Column indices — Final value tab ──────────────────────────────────
    // ── Column indices — Depotwert tab ────────────────────────────────────
    /// @note Columns marked (2-line) use TwoLineDelegate; data stored via TwoLineRole.
    enum class FinalValueColumn {
        Icon                = 0,  ///< Update state icon (StateUpdate*/StateNoUpdate)
        Wkn                 = 1,  ///< WKN string
        Name                = 2,  ///< Share name (stretch)
        Volume              = 3,  ///< Net volume (buys – sold)
        BrokerageDividend   = 4,  ///< Σ brokerage + Σ dividend (2-line)
        Price               = 5,  ///< curPrice / prevDayPrice (2-line)
        PrevDayChart        = 6,  ///< Development icon (Negativ/Neutral/Positiv)
        PrevDay             = 7,  ///< Δ€ / Δ% vs. previous day (2-line, colored)
        Performance         = 8,  ///< profitLoss€ / profitLoss% (2-line, colored)
        PurchaseFinalValue  = 9,  ///< purchaseValue€ / curValue€ (2-line)
        CompleteChart       = 10, ///< Complete development icon
        CompletePerformance = 11, ///< completeProfitLoss€ / completeProfitPct% (2-line, colored)
        CompletePurchaseFinalValue = 12, ///< completePurchase€ / completeCurValue€ (2-line)
        Count               = 13
    };

    // ── Column indices — Marktwert tab ────────────────────────────────────
    enum class MarketValueColumn {
        Icon                = 0,  ///< Update state icon
        Wkn                 = 1,  ///< WKN string
        Name                = 2,  ///< Share name (stretch)
        Volume              = 3,  ///< Net volume
        Price               = 4,  ///< curPrice / prevDayPrice (2-line)
        PrevDayChart        = 5,  ///< Development icon
        PrevDay             = 6,  ///< Δ€ / Δ% vs. previous day (2-line, colored)
        Performance         = 7,  ///< profitLoss€ / profitLoss% (2-line, colored)
        PurchaseMarketValue = 8,  ///< purchaseValue€ / curValue€ (2-line)
        CompleteChart               = 9,  ///< Complete development icon
        CompletePerformance         = 10, ///< completeProfitLossMarket€ / completeProfitPctMarket% (2-line, colored)
        CompletePurchaseMarketValue = 11, ///< completePurchaseMarket€ / completeCurValueMarket€ (2-line)
        Count               = 12
    };

    /**
     * @brief Status-line text for a failed price or daily-values request —
     * ergänzt v1.33.0.
     *
     * Replaces the two near-identical error switches of
     * onMarketValuesUpdated()/onDailyValuesUpdated(). For network errors the
     * HTTP status decides the wording (401 key invalid, 402/403 not in the
     * plan, 404 symbol unknown, 429 quota exhausted, 5xx provider problem)
     * and the provider's own text is appended ("— Anbieter: Unauthenticated").
     * Without an HTTP status (no connection, DNS, …) Qt's masked error text
     * is shown as before.
     *
     * Declared `public static` rather than as a `private slot` (the
     * pattern used for selectShareRow()/selectFirstShareRow()): it touches no
     * instance state and is a pure function of its arguments, so `static` is
     * both more correct and lets tests call it directly
     * (`MainWindow::describeFetchError(...)`) without any
     * QMetaObject::invokeMethod involvement. Until v1.33.0 this rationale was
     * documented at `buildDailyValuesUrl()`, which moved to ShareApiUrl.h
     * (Refactor v1.33.1).
     *
     * @param prefix     "Kurswert" or "Tageswerte".
     * @param shareName  Name of the share being refreshed.
     * @param state      Parser state carrying lastErrorCode, httpStatusCode,
     *                   providerMessage and exceptionMessage.
     * @return           Complete message for addStatusMessage().
     */
    static QString describeFetchError(const QString& prefix,
                                      const QString& shareName,
                                      const ParserLib::ParserInfoState& state);

    /**
     * @brief Reason why a delivered market price must not be stored; empty if
     * it may be stored (v1.42.1).
     *
     * The current price of a share is always EUR. Until v1.42.0 the currency
     * of the answer was ignored, so a USD quote was stored as EUR, and a
     * missing price was stored as 0. Checked in this order:
     *
     * 1. price missing, not a number, zero or negative,
     * 2. currency missing — deliberately an error and not "EUR", unlike
     *    CurrencyConverter::isEuro(), where an empty code means EUR,
     * 3. currency other than EUR (sub-units such as GBp included).
     *
     * `public static` for the same reason as describeFetchError(): a pure
     * function of its arguments, tested directly.
     *
     * @param shareName  Name of the share being refreshed.
     * @param price      Price as delivered.
     * @param currency   Currency as delivered, e.g. "EUR", "USD", "GBp".
     * @return           Complete message for addStatusMessage(), or empty.
     */
    static QString marketPriceRejection(const QString& shareName,
                                        double price,
                                        const QString& currency);

    /**
     * @brief Resolve which existing share (if any) a parsed document belongs to.
     *
     * Extracts WKN/ISIN from @p pdfText via DocumentClassifier::extractWkn()/
     * extractIsin() and looks the share up via ShareRepository::findByWkn()/
     * findByIsin(). WKN takes precedence if both are present (WKN is the
     * primary identifier elsewhere in the app, e.g. ViewShareAdd's duplicate
     * check). Returns an empty string — not an error — if the DocumentEntry
     * has no Wkn/Isin rule at all.
     *
     * Declared `public static` (27.07.2026, corrected from an earlier private
     * non-static version that was wrongly documented as "directly callable
     * from tests" — a private method has no such access) for the same reason
     * as describeFetchError(): it touches no instance state (only
     * DocumentClassifier + a locally constructed ShareRepository), so static
     * is both more correct and lets tests call it directly
     * (`MainWindow::resolveShareGuidForDocument(...)`) against a real test
     * database without any MainWindow instance or QMetaObject::invokeMethod
     * involved.
     *
     * @param pdfText   Plain text extracted from the PDF.
     * @param docEntry  Matched DocumentEntry (regex rules) from DocumentsConfig.
     * @return Matching share's GUID, or an empty string if none found.
     */
    static QString resolveShareGuidForDocument(const QString& pdfText,
                                                const DocumentEntry& docEntry);

    /**
     * @brief Decide whether minimizing should hide the window into the tray.
     *
     * Feature 03.08.2026 ("Minimieren wahlweise in Taskleiste oder Tray"):
     * pure decision function used by changeEvent() — declared `public static`
     * (same rationale as describeFetchError()/resolveShareGuidForDocument()
     * above) so it is directly testable without constructing a real
     * QSystemTrayIcon or MainWindow, and without depending on whether a tray
     * is actually available in the test/CI environment.
     *
     * @param settingEnabled     AppSettings::trayOnMinimizeEnabled().
     * @param trayIconAvailable  true if a QSystemTrayIcon was successfully
     *                           created for this MainWindow (setupTrayIcon()
     *                           only creates one when
     *                           QSystemTrayIcon::isSystemTrayAvailable()).
     * @return true if minimizing should hide the window and show the tray
     *         icon instead of the normal taskbar minimize.
     */
    static bool shouldMinimizeToTray(bool settingEnabled, bool trayIconAvailable);

    /**
     * @brief Beschriftung eines Update-Typs für Benutzertexte.
     *
     * Feature 06.08.2026. Wortgleich zu den Radiobuttons in ViewShareEdit,
     * damit der Nutzer die in einer Meldung genannte Einstellung im Dialog
     * direkt wiederfindet.
     *
     * @param type  Der Update-Typ.
     * @return Die deutsche Beschriftung, bei unbekanntem Wert "Unbekannt".
     */
    static QString updateTypeLabel(ShareUpdateType type);

    /**
     * @brief Baut den Text der Start-Meldung über fehlende Tageswerte.
     *
     * Feature 06.08.2026. Als `public static` herausgezogen (gleiche
     * Begründung wie bei describeFetchError()/shouldMinimizeToTray() weiter
     * oben) — der eigentliche Inhalt der Meldung ist damit gegen feste
     * Eingaben prüfbar, ohne ein MainWindow zu bauen und ohne den modalen
     * Dialog zu öffnen.
     *
     * Der Anlass war die Fehlerform: liefe der Textaufbau falsch, bliebe die
     * Meldung leer oder nennte falsche Beschriftungen — und das Ausbleiben
     * eines Dialogs sieht für den Nutzer genauso aus wie "alles in Ordnung".
     * Ein solcher Fehler würde also nie auffallen.
     *
     * @param shares  Aktien mit Bestand, die keine Tageswerte abrufen.
     * @return Fertiger Meldungstext, oder ein leerer String bei leerer Liste.
     */
    static QString buildDailyValuesWarningMessage(
        const QList<ShareUpdateRules::ShareState>& shares);

    /**
     * @brief Ein Befund aus der Split-Nachprüfung, angereichert um
     * Aktienname/WKN für die Meldung.
     *
     * `SplitAudit::Discrepancy` selbst kennt nur den Split (siehe dort) —
     * Name und WKN sind hier ergänzt, damit buildSplitAuditWarningMessage()
     * sie für den Text verwenden kann, ohne dafür je Zeile erneut die
     * Datenbank abzufragen.
     *
     * Hiess bis zum 22.08.2026 `SplitAdjustmentWarning`; seit Punkt 4 der
     * Split-Plausibilitätsprüfung trägt die Liste auch Verhältnis-Befunde
     * (siehe ARCHITECTURE.md).
     */
    struct SplitAuditWarning
    {
        QString shareName;
        QString wkn;
        SplitAudit::Discrepancy discrepancy;
    };

    /**
     * @brief Baut den Text der Start-Meldung über auffällige Splits.
     *
     * Als `public static` herausgezogen, gleiche Begründung wie bei
     * buildDailyValuesWarningMessage() oben: der Meldungstext bleibt damit
     * ohne MainWindow und ohne modalen Dialog prüfbar.
     *
     * Die Befunde werden nach Art gruppiert — Bereinigungs-Zustand und
     * Verhältnis sagen Verschiedenes und brauchen unterschiedliche
     * Erklärungen. Bewusst EIN Text statt zweier Dialoge (Nessies
     * Entscheidung 22.08.2026): zwei modale Fenster hintereinander beim
     * Programmstart wären lästig.
     *
     * @param warnings  Auffällige Splits, beliebig gemischte Befundarten.
     * @return Fertiger Meldungstext, oder ein leerer String bei leerer Liste.
     */
    static QString buildSplitAuditWarningMessage(
        const QList<SplitAuditWarning>& warnings);

    /**
     * @brief Baut den Text des Starthinweises zur Ticker-Liste (v1.37.0).
     *
     * Als `public static` herausgezogen, gleiche Begründung wie bei
     * buildDailyValuesWarningMessage() oben. Ein gemeinsamer Hinweis für drei
     * Befunde (Nessies Vorgaben R1/F1/F3/G3, 15.12.2026): Papiere ohne
     * gültige ISIN, offene Ticker-Suchen und Ticker, die es beim Anbieter
     * nicht mehr gibt (mit Vorschlag, wenn eindeutig).
     *
     * @param overview         Übersicht aus TickerListPanel::loadOverview().
     * @param includeSearches  Offene Suchen erwähnen (nur mit Schlüssel).
     * @param quotaExhausted   Kontingent heute erschöpft: Hinweis statt Angebot.
     * @return Fertiger Text, oder leer, wenn nichts zu melden ist. Die Zeile
     *         zum Kontingent steht seit v1.39.0 nicht mehr im Text, sondern
     *         farbig darunter (showTickerStartupHint()).
     */
    static QString buildTickerStartupMessage(const TickerCatalog::Overview& overview,
                                             bool includeSearches,
                                             bool quotaExhausted);

    /**
     * @brief Farbe der Kontingent-Zeile in den Startdialogen (v1.39.0).
     *
     * Nur die Warnfarben wie bei "EODHD-Status: ..." im Status-Log (nach
     * TickerCatalog::quotaLevel() mit der Warnschwelle aus den
     * Einstellungen, Farben aus den Log-Farben). Ist alles normal, eine
     * ungültige Farbe: die Zeile hat dann die Farbe des übrigen Texts
     * (Nessie 17.12.2026). Als `public static` herausgezogen, damit die
     * Zuordnung ohne modalen Dialog prüfbar ist.
     */
    static QColor quotaColor(bool quotaOk, int usedToday, int dailyRateLimit,
                             qint64 extraLimit);

    /**
     * @brief Baut den Text des Hinweises zur Depotnummer-Migration.
     *
     * Bugfix 18.09.2026 (Nessies Vorgabe: "der User sollte informiert
     * werden, dass seine DB-Werte angepasst werden — vor allem warum und
     * wie"). Als `public static` herausgezogen, gleiche Begründung wie bei
     * buildDailyValuesWarningMessage() oben: der Meldungstext bleibt ohne
     * MainWindow und ohne modalen Dialog prüfbar.
     *
     * Der Text nennt WAS (Anzahl je Tabelle), WARUM (Bankname im Schlüssel
     * verhindert Bestandsprüfung und FIFO-Zuordnung), WIE (Nummer vor dem
     * Bindestrich, mit den tatsächlich vorkommenden Ersetzungen) und wo die
     * Sicherung des vorherigen Stands liegt. Bei einem Fehlschlag sagt er
     * stattdessen, dass das Portfolio unverändert ist und der nächste Start
     * es erneut versucht.
     *
     * @param report  Bericht aus Database::depotNumberMigrationReport().
     * @return Fertiger Meldungstext, oder ein leerer String, wenn nichts
     *         umzustellen war (`report.attempted == false`).
     */
    static QString buildDepotNumberMigrationMessage(const DepotNumberMigrationReport& report);

    /**
     * @brief Schreibt einen Umrechnungsfaktor als Verhältnis, z. B. "20:1".
     *
     * Faktor >= 1 als "20:1", darunter — Reverse-Split — als "1:10". Eigene
     * Fassung neben PresenterShareSplitEdit::describeImpliedRatio(), weil
     * MainWindow den Presenter nicht kennt und ihn für eine Formatierung
     * auch nicht kennen sollte.
     */
    static QString describeFactorAsRatio(double factor);

    /**
     * @brief Restore the main window to the foreground.
     *
     * Hides the tray icon again (no-op if it wasn't shown) and brings the
     * window back via `showNormal()` + `raise()` + `activateWindow()`.
     * Used for two independent purposes, both connected in `setupTrayIcon()`
     * and `main.cpp` respectively:
     * - the tray icon's own single-click activation / its "Anzeigen"
     *   context-menu action (m_actionTrayShow) — reversing a
     *   minimize-to-tray (Feature 03.08.2026, "Minimieren wahlweise in
     *   Taskleiste oder Tray");
     * - `SingleInstanceGuard::activationRequested()` — bringing this,
     *   the already-running instance, to the foreground when a second
     *   launch attempt is detected (Feature 03.08.2026, "Die Anwendung
     *   darf nur einmal gestartet werden"), regardless of whether the
     *   window is currently hidden in the tray, minimized, or simply
     *   behind other windows.
     *
     * Public specifically for the second use case above — main.cpp
     * connects to it directly without any MainWindow-internal trigger.
     */
    void restoreFromTray();

protected:
    /**
     * @brief Intercepts the minimize state change to optionally route it to the tray.
     *
     * Feature 03.08.2026: when the window becomes minimized and
     * shouldMinimizeToTray() returns true (AppSettings::trayOnMinimizeEnabled()
     * is set and a tray icon is available), the window is hidden and the
     * tray icon (m_trayIcon) is shown instead of the normal taskbar
     * minimize — restoreFromTray() reverses this. The actual hide() is
     * deferred via `QTimer::singleShot(0, ...)` rather than called directly
     * from within changeEvent() — same idiom already used elsewhere in this
     * class for post-event-loop deferred operations — to avoid interfering
     * with the platform's own in-progress window-state transition.
     */
    void changeEvent(QEvent* event) override;

    /**
     * @brief Scopes drag&drop handling to m_documentCaptureGroup only.
     *
     * "Direkte Dokumentenerfassung" (Feature 27.07.2026): rather than
     * overriding dragEnterEvent()/dropEvent() on the whole MainWindow (which
     * would trigger on a PDF dropped anywhere, e.g. onto the portfolio
     * table), setupCentralWidget() calls
     * `m_documentCaptureGroup->setAcceptDrops(true)` +
     * `m_documentCaptureGroup->installEventFilter(this)` — this filter then
     * only reacts to QEvent::DragEnter/QEvent::Drop on that one widget.
     * Accepts exactly one dropped `*.pdf`; anything else (multiple files,
     * non-PDF) is rejected with a status message (multi-file) or silently
     * ignored (wrong type), per Nessies Vorgabe vom 27.07.2026 — siehe
     * ARCHITECTURE.md, "Direkte Dokumentenerfassung per Drag+Drop".
     */
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    /**
     * @brief Create a new empty portfolio database.
     *
     * Prompts the user for a file path, closes the current database if open,
     * creates a new empty database and updates AppSettings.
     * Only activates the "Hinzufügen" button — all other share-related
     * actions remain disabled until at least one share has been added.
     */
    void onNewPortfolio();

    /**
     * @brief Open an existing portfolio database.
     */
    void onOpenPortfolio();

    /**
     * @brief Save the current portfolio under a new name.
     */
    void onSaveAsPortfolio();

    /**
     * @brief Open the "Aktie hinzufügen" dialog.
     *
     * Shows ViewShareAdd as a modal dialog. On success, reloads
     * the share table to reflect the newly added entry.
     */
    void onAddShare();

    /**
     * @brief Open the "Aktie editieren" dialog for the currently selected share.
     *
     * Connected to m_actionEdit. Reads the GUID from the selected row's
     * WKN cell (Qt::UserRole) and opens ViewShareEdit as a modal dialog.
     */
    void onEditShare();

    /**
     * @brief Remove the currently selected share from the portfolio.
     *
     * Connected to m_actionDelete. Shows a confirmation dialog before
     * deleting the share and all associated data (buys, sales, dividends,
     * brokerages, daily values) via cascade delete.
     */
    void onDeleteShare();

    /**
     * @brief Start a price/history update for the currently selected share.
     *
     * Reads the share GUID from the selected row, loads the ShareObject,
     * and starts ParserLib for MarketPrice and/or DailyValues depending
     * on the share's updateType(). If a parse is already running, the
     * call is ignored.
     */
    void onRefreshShare();

    /**
     * @brief Start a sequential price/history update for all shares.
     *
     * Builds a queue of all shares with updateType() != None and triggers
     * the first update. After each share completes (both parsers finished),
     * the next share in the queue is started automatically.
     * On any parser error the queue is cleared and the update stops.
     */
    void onRefreshAll();

    /**
     * @brief Slot called by m_parserMarketValues on every state change.
     * @param state  Current parser state snapshot.
     */
    void onMarketValuesUpdated(const ParserLib::ParserInfoState& state);

    /**
     * @brief Slot called by m_parserDailyValues on every state change.
     * @param state  Current parser state snapshot.
     */
    void onDailyValuesUpdated(const ParserLib::ParserInfoState& state);

    /**
     * @brief Select the first row and scroll to the top in both portfolio tables.
     *
     * Called once the "Alle aktualisieren" run has fully completed without
     * any error, so the grid resets back to showing the first share instead
     * of leaving the last-processed share selected. Not called when an
     * error occurred — in that case the selection stays on the share that
     * failed so the problem is immediately visible. No-op if a table is
     * empty.
     *
     * Declared as a slot (rather than a plain private method) solely so
     * unit tests can invoke it directly via QMetaObject::invokeMethod
     * without needing a real ParserLib::Parser run — it has no Parser or
     * network dependency of its own. No behavioral difference otherwise.
     */
    void selectFirstShareRow();

    /**
     * @brief Select the row belonging to the given share in both portfolio tables.
     *
     * Called at the start of each refresh (single share or as part of the
     * "Alle aktualisieren" queue) so the grid always highlights whichever
     * share is currently being updated — regardless of which tab is
     * currently visible. No-op if the GUID is empty or not found in either
     * table.
     *
     * Declared as a slot (rather than a plain private method) solely so
     * unit tests can invoke it directly via QMetaObject::invokeMethod
     * without needing a real ParserLib::Parser run — it has no Parser or
     * network dependency of its own. No behavioral difference otherwise.
     *
     * @param guid  GUID of the share to select.
     */
    void selectShareRow(const QString& guid);

    /**
     * @brief Opens ShareDetailsForm (read-only) for a double-clicked portfolio row.
     *
     * Connected to itemDoubleClicked() of both m_finalValueTable and
     * m_marketValueTable (setupCentralWidget()). Reads the GUID from column 0
     * of the clicked row (Qt::UserRole) — same pattern as onEditShare()/
     * onDeleteShare() — and shows ViewShareDetails modally. If the GUID does
     * not resolve to a valid share, ViewShareDetails::hasValidShare() is
     * false; in that case the error has already been reported by the
     * presenter (showError()) and the dialog is not exec()'d.
     *
     * @param item  The QTableWidgetItem that was double-clicked (any column).
     */
    void onPortfolioRowDoubleClicked(QTableWidgetItem* item);

    /**
     * @brief Öffnet ChartPopup (rahmenloses Popup mit nur Graph + Legende)
     * für eine rechtsgeklickte Portfolio-Zeile — Pendant zu
     * onPortfolioRowDoubleClicked(), aber für Rechtsklick statt Doppelklick
     * und ChartPopup statt ViewShareDetails (Feature 31.07.2026, siehe
     * ARCHITECTURE.md, "ChartPopup — Rechtsklick-Popup-Chart").
     *
     * Verbunden mit customContextMenuRequested() beider Portfolio-Tabellen
     * statt einem echten Kontextmenü — Qt::CustomContextMenu wird hier
     * bewusst zweckentfremdet, um Rechtsklicks direkt abzufangen, ohne ein
     * natives Kontextmenü zu zeigen (Nessies Vorgabe: einfacher Rechtsklick
     * öffnet das Popup unmittelbar).
     *
     * Gleiche GUID-Ermittlung wie onPortfolioRowDoubleClicked() (WKN-Zelle,
     * Spalte 0, Qt::UserRole) — anders als dort aber keine
     * hasValidShare()-Prüfung nötig: eine leere/unbekannte GUID führt in
     * ChartPopup/PresenterChart lediglich zum "keine Kursdaten"-Leerzustand,
     * kein modaler Fehlerdialog.
     *
     * @param pos  Position (in Tabellen-Koordinaten) des Rechtsklicks — von
     *             customContextMenuRequested() geliefert.
     */
    void onPortfolioRowRightClicked(const QPoint& pos);

    /**
     * @brief Fragt einen Dateinamen ab und schreibt den Berechnungsbericht
     * (ergänzt 23.10.2026, siehe CalculationReport und ARCHITECTURE.md,
     * "Berechnungsbericht").
     *
     * Erreichbar über Hilfe → "Berechnungsbericht speichern…", nur sichtbar,
     * wenn "Debug/ShowDiagnostics" in settings.ini gesetzt ist (Nessies
     * Vorgabe 23.10.2026). Schreibt seit 24.10.2026 zwei Dateien: Realwerte
     * unter dem gewählten Namen und daneben die anonymisierte Fassung
     * (CalculationReport::anonymizedFilePath()). Bewusst dünn: Sammeln, Formatieren und Schreiben
     * stecken vollständig in CalculationReport und sind dort getestet; hier
     * bleibt nur der Dateidialog, der wie alle exec()-Pfade nicht
     * automatisiert wird.
     */
    void onSaveCalculationReport();

    /**
     * @brief Called when PdfTextExtractor finishes converting a document
     * dropped onto "Direkte Dokumentenerfassung" (Feature 27.07.2026).
     *
     * On success: classifies the text via DocumentClassifier and routes to
     * openCaptureDialog(). On failure: status message only, no dialog.
     *
     * @param success  true if pdftotext produced text.
     * @param text     Extracted plain text, empty on failure.
     */
    void onDocumentCaptureTextExtracted(bool success, const QString& text);

    /**
     * @brief Entry point for a single PDF dropped onto "Direkte Dokumentenerfassung".
     *
     * Kicks off m_documentCaptureExtractor; classification and dialog
     * routing happen in onDocumentCaptureTextExtracted() once the text is
     * ready.
     *
     * Declared as a slot (27.07.2026, corrected from an earlier plain
     * private method that was wrongly documented as "directly callable from
     * tests" — a private non-slot method has no such access) solely so unit
     * tests can invoke it via QMetaObject::invokeMethod without a real
     * Qt drag&drop — same reasoning and pattern as selectShareRow()/
     * selectFirstShareRow() above. No behavioral difference otherwise;
     * called directly (not via invokeMethod) from eventFilter().
     *
     * @param pdfPath  Full path to the dropped PDF file.
     */
    void handleDroppedDocument(const QString& pdfPath);

private:
    /**
     * @brief Create a timestamped backup of the given portfolio file.
     *
     * The backup is placed in the same directory as the original file.
     * Filename format: Backup_<basename>_YYYY_MM_DD_HH_MM_SS.db
     * At most 5 backups are kept — the oldest is deleted when the limit
     * is exceeded.
     *
     * @param portfolioPath  Full path to the portfolio file to back up.
     */
    void createBackup(const QString& portfolioPath);

    // ── EODHD-Kontingent im Status-Log (v1.37.0) ───────────────────────────

    /**
     * @brief Fragt den EODHD-Nutzerstatus ab, wenn ein Schlüssel hinterlegt ist.
     *
     * Ergebnis als Zeile "EODHD-Status: ..." im Status-Log, Farbe nach
     * TickerCatalog::quotaLevel() (Nessies Regeln 16.12.2026). Aufgerufen beim
     * Programmstart, nach dem Öffnen eines Portfolios, am Ende jeder Einzel-
     * und Gesamtaktualisierung (finaliseRefresh()) und nach dem Dialog
     * "API-Einstellungen". Ohne Schlüssel oder bei gesperrter Abfrage (siehe
     * setEodhdStatusQueryEnabled()) passiert nichts. Läuft schon eine
     * Abfrage, wird keine zweite gestartet. Hält nichts auf und öffnet keinen
     * Dialog.
     */
    void queryEodhdStatus();

    /**
     * @brief Fehlt die EODHD-Börsenliste (eodhd-exchanges.json) und ist ein
     * Schlüssel hinterlegt, ein Eintrag im Status-Log und bei jedem Start die
     * Frage, ob sie jetzt geladen werden soll (v1.39.0, Nessie 17.12.2026).
     *
     * Die Frage wartet auf das Kontingent (onEodhdStatusQueried()), weil sie
     * die verfügbaren Abrufe nennt; kommt nach dem Starthinweis der
     * Ticker-Liste.
     */
    void checkExchangeListAtStartup();

    /**
     * @brief Stellt die Frage zur Börsenliste (v1.39.0).
     *
     * Mit bekanntem Kontingent steht darunter "Verfügbare ... Abrufe",
     * farbig wie die Zeile im Status-Log. Ist das Kontingent erschöpft,
     * kommt keine Frage, nur ein Eintrag im Status-Log.
     * @param quotaOk  true, wenn das Kontingent bekannt ist.
     */
    void showExchangeListQuestion(bool quotaOk, int usedToday, int dailyRateLimit,
                                  qint64 extraLimit);


    /**
     * @brief Meldungen von "Ticker suchen", "Liste neu laden" und "Testabruf"
     * aus "Aktie hinzufügen"/"Aktie editieren" ins Status-Log; hat ein Dialog
     * EODHD gefragt, danach queryEodhdStatus() (v1.38.0).
     */
    void reportDataSourceActivity(const QStringList& messages, const QStringList& problems,
                                  bool usedNetwork);

    /// Ergebnis von queryEodhdStatus() ins Status-Log schreiben.
    void onEodhdStatusQueried(bool ok, const ParserLib::ApiUserStatus& status);

    // ── Starthinweis Ticker-Liste (v1.37.0) ────────────────────────────────

    /**
     * @brief Prüft nach dem Laden eines Portfolios die Ticker-Liste.
     *
     * Je Befund ein Eintrag im Status-Log (immer). Bei freigeschalteten
     * Start-Dialogen zusätzlich ein gemeinsamer Hinweis; ist ein
     * EODHD-Schlüssel da, wartet er auf das Kontingent (onEodhdStatusQueried()),
     * damit bei erschöpftem Kontingent und nur offenen Suchen kein Dialog
     * kommt (F1). Aufgerufen aus initialize() und onOpenPortfolio().
     */
    void checkTickerListAtStartup();

    /**
     * @brief Zeigt den Starthinweis; "Ticker-Liste aktualisieren" öffnet
     * "API-Einstellungen" auf dem Reiter EODHD und startet "Offene
     * aktualisieren" (F1).
     * @param quotaOk  true, wenn das Kontingent bekannt ist.
     */
    void showTickerStartupHint(bool quotaOk, int usedToday, int dailyRateLimit,
                               qint64 extraLimit);

    // ── Direkte Dokumentenerfassung (Drag+Drop, Feature 27.07.2026) ────────
    // handleDroppedDocument() ist jetzt privater Slot (siehe oben,
    // "private slots:"), resolveShareGuidForDocument() public static (siehe
    // "public:" ganz oben) — beide aus demselben Grund aus diesem rein
    // privaten Block herausgezogen: Testbarkeit.

    /**
     * @brief Open the correct edit dialog for a classified, dropped document.
     *
     * - Buy + unknown share  → ViewShareAdd (legt Aktie + Kauf gemeinsam an).
     * - Buy + known share    → ViewBuyEdit(shareGuid, ...).
     * - Sale/Dividend + known share   → ViewSaleEdit/ViewDividendEdit(shareGuid, ...).
     * - Sale/Dividend + unknown share → Statusmeldung, kein Dialog (fachlich
     *   nicht möglich: Verkauf/Dividende ohne vorhandene Aktie).
     * - Brokerage → Statusmeldung, kein Dialog (bewusst außen vor, siehe
     *   ARCHITECTURE.md).
     *
     * Each opened dialog receives the already-extracted document via its
     * presenter's onDocumentSelected(pdfPath) — same effect as the user
     * clicking "…" manually, so the document re-parses inside that dialog's
     * own, unmodified pipeline (a second pdftotext run; see ARCHITECTURE.md
     * for why this deliberate small redundancy was chosen over threading
     * pre-extracted text through all four presenters). Not directly
     * unit-tested — opens real, modal QDialogs (dlg.exec()), same as the
     * rest of the codebase never unit-tests real dialog-exec() flows.
     *
     * @param pdfText   Plain text extracted from the dropped PDF.
     * @param pdfPath   Full path to the dropped PDF file.
     * @param docType   Document type determined by DocumentClassifier.
     * @param docEntry  Matching DocumentEntry for the WKN/ISIN lookup.
     */
    void openCaptureDialog(const QString& pdfText,
                           const QString& pdfPath,
                           DocumentType docType,
                           const DocumentEntry& docEntry);

private:
    /**
     * @brief Shared construction body for both constructors.
     *
     * Extracted 07.07.2026 so the test-only MainWindow(QNetworkAccessManager*, ...)
     * constructor doesn't have to duplicate it — the only difference between
     * the two constructors is which Parser constructor
     * m_parserMarketValues/m_parserDailyValues are built with (decided in
     * each constructor's member initializer list, before this method runs).
     * No behavioral change versus the previous single-constructor version.
     *
     * @note Seit 06.08.2026 gibt es einen zweiten Unterschied: der
     * Test-Konstruktor setzt m_showStartupWarnings auf false, damit beim
     * Aufbau keine modalen Hinweis-Dialoge erscheinen.
     */
    void initialize();

    void setupActions();
    void setupMenuBar();
    void setupToolBar();
    void setupCentralWidget();
    void setupStatusBar();
    void restoreWindowGeometry();

    /**
     * @brief Create the tray icon and its context menu, if a tray is available.
     *
     * Feature 03.08.2026: no-op (m_trayIcon stays nullptr) if
     * `QSystemTrayIcon::isSystemTrayAvailable()` is false — e.g. some Linux
     * desktop environments without a notification area, or headless/offscreen
     * CI. The icon itself is only made visible while the window is actually
     * hidden into the tray (see changeEvent()/restoreFromTray()), not shown
     * permanently once created.
     */
    void setupTrayIcon();

    /**
     * @brief Start the parser(s) for a single share.
     *
     * Called both from onRefreshShare() (single) and from the "all" queue.
     * Stores the share in m_refreshShare so callbacks can access it.
     *
     * @param share  The ShareObject to update.
     */
    void startRefreshForShare(const ShareObject& share);

    /**
     * @brief Called when both parsers for the current share have finished (or errored).
     *
     * In "all" mode: pops the next share from m_refreshQueue and calls
     * startRefreshForShare(), or finalises the run if the queue is empty.
     * In single mode: re-enables all actions.
     */
    void onRefreshShareFinished();

    /**
     * @brief Re-enable all actions after a refresh run has completed or failed.
     */
    void finaliseRefresh();

    // ── Tageswerte in Fremdwährung (v1.42.0) ──────────────────────────────
    //
    // Liefert die Tageswerte-Quelle in einer Fremdwährung
    // (ShareObject::dailyValuesCurrency()), werden die Tageswerte vor dem
    // Speichern in EUR umgerechnet. Fehlen dafür Devisenkurse in fx_rates,
    // holt m_fxRateQuery sie zuerst (1 Abruf, höchstens einmal je Währung
    // und Lauf). Siehe ARCHITECTURE.md, "Tageswerte in Fremdwährung".

    /// Tageswerte in EUR speichern und melden (Weg wie bis v1.41.x).
    void storeEuroDailyValues(const QList<DailyValuesObject>& values);

    /**
     * @brief Tageswerte in Fremdwährung: Devisenkurse prüfen, ggf. holen,
     * dann completeForeignDailyValues(). Schliesst den Tageswerte-Schritt
     * selbst ab (finishDailyValuesStep() / failDailyValuesStep()).
     */
    void processForeignDailyValues(const QList<DailyValuesObject>& delivered);

    /// Umrechnen, speichern, vorläufige Zeilen nachrechnen, Schritt abschliessen.
    void completeForeignDailyValues(const QList<DailyValuesObject>& delivered);

    /// Vorläufig umgerechnete Zeilen mit dem genauen Kurs nachrechnen; Anzahl oder -1.
    int recomputeProvisionalDailyValues(const QString& shareGuid);

    /// Antwort von m_fxRateQuery.
    void onFxRatesFetched(bool ok, const QString& baseCurrency,
                          const QMap<QDate, double>& rates,
                          const ParserLib::ParserInfoState& state);

    /// Gemeinsamer Abschluss eines erfolgreichen Tageswerte-Schritts (Split-Prüfung, Weiterschalten).
    void finishDailyValuesStep();

    /// Tageswerte-Schritt mit Fehler beenden ("Alle aktualisieren" bricht ab).
    void failDailyValuesStep(const QString& message);

    /// Kurs-Schritt mit Fehler beenden ("Alle aktualisieren" bricht ab, v1.42.1).
    void failMarketPriceStep(const QString& message);

    /**
     * @brief Leere Tageswerte-Währung bestehender EODHD-Papiere aus der
     * Ticker-Liste setzen und ins Status-Log schreiben (W8, v1.42.0).
     *
     * Läuft beim Öffnen eines Portfolios (aus checkTickerListAtStartup())
     * und nach dem Dialog "API-Einstellungen" (die Ticker-Liste kann sich
     * dort geändert haben). Papiere, deren Währung die Liste nicht kennt,
     * werden nur gemeldet. Siehe DailyValuesCurrency::assignMissing().
     */
    void assignDailyValuesCurrencies();

    /**
     * @brief Tageswerte eines Papiers vollständig neu abrufen (W5, v1.42.0).
     *
     * Aus "Aktie editieren" (Häkchen "Tageswerte beim Speichern neu
     * abrufen"): Abruf ab dem frühesten Datum statt ab dem letzten
     * gespeicherten Tag; die gelieferten Tage werden überschrieben (bei
     * Fremdwährung umgerechnet), ältere bleiben und werden gemeldet.
     */
    Q_INVOKABLE void refetchDailyValues(const QString& shareGuid);   // Q_INVOKABLE für die Tests

    /// Nach einem vollständigen Neuabruf: ältere, nicht umgerechnete Zeilen melden (W5).
    void reportUnconvertedOlderDailyValues(const QList<DailyValuesObject>& delivered);

    /**
     * @brief Play the configured "Aktualisierung erfolgreich"-Sound (Feature 21.07.2026).
     *
     * Called exactly once per abgeschlossenem Refresh-Lauf — sowohl bei
     * einem einzelnen Refresh als auch am Ende eines kompletten "Alle
     * aktualisieren"-Laufs (nicht nach jeder einzelnen Aktie in der Queue) —
     * und nur, wenn der Lauf ohne Fehler zu Ende ging
     * (`m_errorOccurred == false`). No-op, wenn
     * `AppSettings::soundUpdateEnabled()` false ist oder die konfigurierte
     * Datei (`sounds/<AppSettings::soundUpdateFile()>` neben der
     * Executable) nicht existiert.
     *
     * Deklariert als `private virtual`, damit eine Testklasse sie per
     * `override` abfangen kann, um Aufrufzeitpunkt/-anzahl zu prüfen — ohne
     * von echter QSoundEffect-Wiedergabe (benötigt ein Audio-Gerät, das in
     * CI/Testumgebungen ggf. fehlt) abhängig zu sein.
     */
    virtual void playUpdateFinishedSound();

    /**
     * @brief Compute the display string for the portfolio-wide "Letzte
     * Aktualisierung" im Portfolio-Label (Feature 21.07.2026).
     *
     * Liest MAX(last_internet_update) über alle Aktien via
     * ShareRepository::maxLastInternetUpdate() und formatiert das Ergebnis
     * mit der App-Locale (QLocale::ShortFormat) — gleiche Konvention wie
     * PresenterShareDetails::formatDateTime(). Fällt auf "-" zurück, wenn
     * noch keine Aktie jemals aktualisiert wurde (oder das Portfolio leer ist).
     */
    QString formatLastPortfolioUpdate() const;

    /**
     * @brief Formats a money value with an explicit sign, e.g. "+123,45 €"
     * or "-42,00 €" (locale-aware via QLocale). Exakt 0 bekommt bewusst KEIN
     * "+" (Nessies Vorgabe 02.08.2026) — "0,00 €", nicht "+0,00 €", da ein
     * neutraler Wert kein Vorzeichen tragen soll.
     *
     * Feature 02.08.2026 ("Vortag"-Tooltip): dieselbe Vorzeichen-Formatierung,
     * die bereits lokal für prevDiffStr/prevPctStr dupliziert war
     * (populatePortfolioTables()/onMarketValuesUpdated()), hier einmalig als
     * Hilfsmethode, da sie jetzt zusätzlich für den Tooltip-Text der
     * Vortag-Spalte (Grid + Footer-Gesamtsumme) gebraucht wird.
     */
    QString formatSignedMoney(double value) const;

    /**
     * @brief Wraps a preformatted tooltip text fragment in a colored HTML
     * `<span>` (rot/grün je nach Entwicklung, wie im Grid selbst).
     *
     * Feature 02.08.2026 (Vortag-Tooltip, Nessies Vorgabe): `QToolTip`
     * unterstützt einen Rich-Text-Teilsatz (Qt erkennt "sieht nach HTML aus"
     * automatisch via `Qt::mightBeRichText()`) — ein `<span
     * style="color:...">`-Tag genügt, kein `<html>`-Wrapper nötig. `color`
     * kommt aus derselben `perfColor()`-Lambda, die auch die Grid-Zellen
     * selbst einfärbt, daher garantiert farblich konsistent.
     */
    QString colorizeToolTip(const QString& text, const QColor& color) const;

    /**
     * @brief Formats a signed money value for a tooltip, colored only when
     * non-zero (used both for the per-unit price movement and the total
     * result in the "Vortag"-Tooltip — each colored by its own sign).
     *
     * Bugfix 02.08.2026: Bei exakt 0 wird bewusst KEIN `<span
     * style="color:...">` angewendet — weder Farbe noch führendes "+". Ein
     * expliziter Farb-Span mit `palette().color(QPalette::Text)` (der Farbe,
     * die `perfColor()` für den Neutral-Fall liefert) rendert im `QToolTip`
     * sichtbar gräulich statt sattem Schwarz, da `QToolTip` intern eine
     * eigene Palette (`ToolTipText`) statt der `MainWindow`-Palette
     * verwendet. Reiner Text ohne Span übernimmt automatisch dieselbe
     * (korrekte) Standard-Tooltip-Textfarbe wie der übrige, ungefärbte
     * Tooltip-Text.
     */
    QString formatSignedMoneyMaybeColored(double value, const QColor& color) const;

    /**
     * @brief Update the portfolio label with entry count and last update time.
     * @param entryCount      Number of shares in the portfolio.
     * @param lastUpdate      Last update timestamp string (e.g. "15.06.2024 10:30").
     */
    void updatePortfolioLabel(int entryCount = 0,
                              const QString& lastUpdate = QStringLiteral("-"));

    /**
     * @brief Clear all rows from both portfolio tables.
     */
    void clearPortfolioTables();

    /**
     * @brief Baut den Basis-Fenstertitel "Share Portfolio Manager (Version X.Y.Z)".
     *
     * Feature (01.08.2026): Versionsnummer im Fenstertitel, dynamisch aus
     * `QCoreApplication::applicationVersion()` — dieselbe App-weite Quelle,
     * die `AboutForm` bereits verwendet (siehe main.cpp,
     * `app.setApplicationVersion(SPM_VERSION_STRING)`, aus der von CMake
     * generierten Version.h). Kein zusätzlicher Header-Include (Version.h)
     * hier nötig, kein zweiter Versionsbump-Ort — siehe ARCHITECTURE.md,
     * Abschnitt "Versionierung".
     *
     * Im selben Zug (Bugfix 01.08.2026) verwendet als alleinige Quelle für
     * den Fenstertitel — der zuvor zusätzlich per updateWindowTitle()
     * angehängte Portfolio-Dateiname wurde entfernt, siehe dort.
     */
    QString baseWindowTitle() const;

    /**
     * @brief Update the right-hand status-bar label with the current portfolio path.
     * @param portfolioPath  Full path to the open portfolio, or empty string to
     *                       show "Kein Portfolio geladen".
     */
    void updateStatusBarPortfolio(const QString& portfolioPath);

    /**
     * @brief Load all shares from the database and populate both portfolio tables.
     */
    void populatePortfolioTables();

    /**
     * @brief Weist beim Start auf Aktien hin, die trotz Bestand keine
     * Tageswerte abrufen.
     *
     * Feature 06.08.2026. Aktien mit Update-Typ "Markt-Preis" oder "Keine"
     * bauen keine Tageswert-Historie auf und werden deshalb vollständig aus
     * dem Depotwert-Chart ausgeschlossen — der dort gezeigte Verlauf lässt
     * diese Positionen stillschweigend weg. Seit demselben Datum lässt sich
     * die Einstellung in ViewShareEdit gar nicht mehr so wählen; für Aktien,
     * die vor der Umstellung angelegt wurden, braucht es aber einen aktiven
     * Hinweis, sonst bleibt der Fehlstand unbemerkt.
     *
     * Läuft einmal je Programmstart, nicht bei jedem Neuaufbau der Tabellen.
     * Die Liste selbst entsteht ohne zusätzliche Datenbankzugriffe in
     * populatePortfolioTables(), das den Bestand je Aktie ohnehin berechnet.
     *
     * @see m_sharesMissingDailyValues
     */
    void warnAboutSharesWithoutDailyValues();

    /**
     * @brief Füllt m_splitAuditWarnings neu, über alle Aktien mit
     * mindestens einem Split.
     *
     * Phase 4 der Aktiensplit-Behandlung (siehe ARCHITECTURE.md, "Offene
     * Punkte"). Läuft einmal je Programmstart (analog
     * warnAboutSharesWithoutDailyValues()) — anders als
     * m_sharesMissingDailyValues braucht das Ergebnis hier je Aktie mit
     * Splits einen eigenen Datenbankzugriff (Splits + komplette
     * Kurshistorie), daher bewusst NICHT Teil von populatePortfolioTables()
     * (das bei jeder Tabellen-Neuaufbau läuft, auch nach einzelnen
     * Beleg-Änderungen ohne jeden Bezug zu Splits).
     *
     * @see refreshSplitAuditWarningsForShare() für die gezielte
     * Aktualisierung einer einzelnen Aktie nach ihrem Tageswert-Abruf.
     */
    void populateSplitAuditWarnings();

    /**
     * @brief Prüft eine einzelne Aktie erneut und aktualisiert ihren Anteil
     * an m_splitAuditWarnings.
     *
     * Phase 4 der Aktiensplit-Behandlung — "automatische Nachprüfung des
     * prices_adjusted-Zustands nach jedem Tageswert-Abruf" (siehe
     * ARCHITECTURE.md, "Offene Punkte"). Aufgerufen aus
     * onDailyValuesUpdated() nach jedem erfolgreichen Abruf, unabhängig
     * davon, ob dabei neue Tageswerte hinzukamen — ein Split kann auch ohne
     * neuen Tageswert-Abruf zwischenzeitlich angelegt oder geändert worden
     * sein. Schreibt nichts in die Datenbank, siehe SplitAudit.h.
     *
     * @param shareGuid  GUID der geprüften Aktie.
     * @param shareName  Name der Aktie, für die Statusmeldung.
     * @param wkn        WKN der Aktie, für eine spätere Startmeldung.
     * @return Anzahl der für diese Aktie gefundenen Widersprüche.
     */
    int refreshSplitAuditWarningsForShare(const QString& shareGuid,
                                               const QString& shareName,
                                               const QString& wkn);

    /**
     * @brief Weist beim Start auf auffällige Splits hin.
     *
     * Analog warnAboutSharesWithoutDailyValues() oben. Deckt seit Punkt 4
     * der Split-Plausibilitätsprüfung drei Befundarten ab: abweichender
     * Bereinigungs-Zustand, Verhältnis gegen den gemessenen Kurssprung und
     * Verhältnis gegen die Verkaufshistorie (siehe ARCHITECTURE.md).
     *
     * @see m_splitAuditWarnings
     */
    void warnAboutSplitAuditFindings();

    /**
     * @brief Meldet das Ergebnis der Depotnummer-Migration des gerade
     * geöffneten Portfolios (Bugfix 18.09.2026).
     *
     * Liest Database::depotNumberMigrationReport(). War nichts umzustellen,
     * passiert nichts. Sonst immer eine Zeile im Meldungsbereich und — nur
     * bei freigeschalteten Start-Dialogen (m_showStartupWarnings) — ein
     * modaler Hinweis mit dem Text aus buildDepotNumberMigrationMessage(),
     * verzögert per singleShot(0) wie die übrigen Start-Hinweise.
     *
     * Aufgerufen nach dem Laden beim Programmstart und in onOpenPortfolio().
     * Nicht in onNewPortfolio() (ein neues Portfolio hat nichts umzustellen)
     * und nicht in onSaveAsPortfolio() (die Kopie ist bereits umgestellt).
     */
    void reportDepotNumberMigration();

    /**
     * @brief Refresh the summary footer rows for both portfolio tabs.
     *
     * Called after populatePortfolioTables() and after any single-share
     * refresh so totals stay in sync.
     *
     * @param shareValues  Per-share computed values (same order as table rows).
     */
    void updatePortfolioFooters(const QList<ShareValues>& shareValues);

    /**
     * @brief Recompute ShareValues for all shares and refresh both footer tables.
     *
     * Called from onRefreshShareFinished() once a single share's parsers have
     * both completed successfully (market price and/or daily values, per its
     * ShareUpdateType) — independent of whether this is a single-share refresh
     * or part of "Alle aktualisieren". Loads all shares fresh from the DB so
     * the totals reflect the just-persisted price/daily-values update.
     */
    void refreshPortfolioFooters();

    /**
     * @brief Dialog "API-Einstellungen" auf dem Reiter von @p source öffnen
     * (v1.35.0; ein Menüeintrag je Quelle, alle auf denselben Dialog).
     *
     * Seit v1.37.0 mit der Gruppe "Ticker-Liste" im Reiter EODHD. Ihre
     * Laufergebnisse kommen nach dem Schließen ins Status-Log, danach eine
     * neue Zeile "EODHD-Status".
     *
     * @param source              Reiter, auf dem der Dialog öffnet.
     * @param startOpenTickerRun  true: sofort "Offene aktualisieren" starten
     *                            (Knopf im Starthinweis, Nessies Vorgabe F1).
     */
    void openApiSettings(ShareParsingType source, bool startOpenTickerRun = false);

    /**
     * @brief Nutzung je Quelle im geöffneten Portfolio für "Genutzt von"
     * (Aktien je Quelle und Verwendung, davon mit eigener URL).
     */
    ApiSettingsForm::UsageMap apiSourceUsage();

    /**
     * @brief Liefert die Tabelle des aktuell sichtbaren Portfolio-Tabs.
     *
     * Seit dem Depotwert-Chart (05.08.2026) liegen die beiden Tabellen nicht
     * mehr auf den Indizes 0 und 1: der Chart-Tab sitzt dazwischen. Statt an
     * mehreren Stellen auf konkrete Indizes zu prüfen, kapselt dieser Helfer
     * die Zuordnung an einer Stelle.
     *
     * @return Zeiger auf die Tabelle, oder nullptr auf den beiden Chart-Tabs
     *         und auf dem Tab "Depot- vs. Marktwert" (seit 27.10.2026) —
     *         keiner von ihnen hat eine Portfolio-Tabelle mit Auswahl.
     */
    QTableWidget* activePortfolioTable() const;

    /**
     * @brief Erzeugt den Depotwert-Chart beim ersten Betreten seines Tabs
     * bzw. lässt ihn neu rechnen, wenn seine Daten veraltet sind.
     *
     * Bewusst verzögert: die Aggregation über alle Aktien und deren gesamte
     * Tageswert-Historie ist der teure Teil und soll nicht bei jedem
     * Portfolio-Ladevorgang mitlaufen, sondern nur, wenn der Tab auch
     * tatsächlich angesehen wird (Nessies Vorgabe 05.08.2026).
     */
    void ensurePortfolioChartUpToDate();

    /** Gegenstück zu ensurePortfolioChartUpToDate() für den Marktwert-Chart
     *  (ergänzt 17.10.2026), gleiche Regeln. */
    void ensureMarketValueChartUpToDate();

    /**
     * @brief Gemeinsamer Ablauf beider ensure…UpToDate()-Funktionen
     * (ergänzt 17.10.2026): legt den Chart beim ersten Aufruf im Container
     * an und verdrahtet den Tab-Tooltip, sonst lädt er ihn neu, sofern
     * @p dirty gesetzt ist.
     */
    void ensureChartTabUpToDate(ViewPortfolioChart*& chart, QWidget* container,
                                bool& dirty, int tabIndex, PortfolioChartMode mode);

    /**
     * @brief Markiert die Daten beider Portfolio-Charts als veraltet.
     *
     * Aufgerufen nach einer Kursaktualisierung und bei jedem Portfoliowechsel.
     * Neu gerechnet wird erst beim nächsten Betreten des jeweiligen Tabs,
     * der gerade sichtbare Chart-Tab sofort. Seit 17.10.2026 gilt das für
     * Depotwert- und Marktwert-Chart gleichermaßen.
     */
    void invalidatePortfolioChart();

    /**
     * @brief Erzeugt den Tab "Depot- vs. Marktwert" beim ersten Betreten bzw.
     * lässt ihn neu rechnen, wenn seine Daten veraltet sind (ergänzt
     * 27.10.2026).
     *
     * Gleiche verzögerte Erzeugung wie bei den Charts: der Tab liest über
     * CalculationReport::collect() das gesamte Portfolio samt
     * Chart-Historie. Während der Rechnung zeigt der Mauszeiger "bitte
     * warten".
     */
    void ensureCalculationOverviewUpToDate();

    /**
     * @brief Markiert den Tab "Depot- vs. Marktwert" als veraltet (ergänzt
     * 27.10.2026).
     *
     * Aufgerufen bei jedem Neuaufbau der Tabellen und nach jeder
     * Kursaktualisierung einer Aktie — anders als die Charts zeigt der Tab
     * auch die Tabellenwerte, die sich mit dem Kurs ändern. Liegt der Tab
     * vorn, rechnet er sofort neu, außer während eines laufenden Abrufs:
     * dann erst in finaliseRefresh(), damit "Alle aktualisieren" nicht nach
     * jeder einzelnen Aktie das ganze Portfolio neu liest.
     */
    void invalidateCalculationOverview();

    /**
     * @brief Install TwoLineDelegate on all two-line columns of both tables.
     *
     * Called once from setupCentralWidget() after the tables are created.
     */
    void setupTableDelegates();

    /**
     * @brief Message type for status message coloring.
     *
     * Matches the color scheme from the original C# application:
     * - Info:       black   — normal informational messages
     * - Success:    green   — operation completed successfully
     * - Warning:    orange  — non-critical issue
     * - Error:      red     — recoverable error
     * - FatalError: dark red — unrecoverable error
     */
    enum class MessageType {
        Info,
        Success,
        Warning,
        Error,
        FatalError
    };

    /**
     * @brief Load and validate all required configuration files at startup.
     *
     * Loads WebSitesConfig and DocumentsConfig, writes status messages
     * for each result, and disables all UI controls if any configuration
     * fails to load. Only Quit remains accessible in the error case.
     *
     * @return true if all configurations loaded successfully, false otherwise.
     */
    bool checkAndLoadConfigurations();

    /**
     * @brief Offers the documents root directory dialog if none is configured.
     *
     * If AppSettings::documentsRootPath() is empty, opens
     * DocumentsSettingsForm once. Not mandatory — if the user cancels,
     * nothing changes and the dialog is simply offered again on the next
     * start. No-op if a root is already configured. Must be called after
     * the portfolio database (if any) has been opened, so
     * DocumentRootMigrator::detectCommonRoot() can inspect existing
     * document paths for its suggestion.
     */
    void ensureDocumentsRootConfigured();

    /**
     * @brief Disable all UI controls except Quit.
     *
     * Called when a critical configuration error occurs at startup.
     * The user can only quit the application in this state.
     */
    void disableAllControls();

    /**
     * @brief Append a timestamped colored message to the status message log.
     * @param message  The message text to display.
     * @param type     Message type that determines the text color.
     */
    void addStatusMessage(const QString& message,
                          MessageType type = MessageType::Info);

    /// Farbe einer Meldungsart aus den Log-Farben der Einstellungen.
    static QColor messageColor(MessageType type);

    /// Meldungsart der Kontingent-Zeile nach TickerCatalog::quotaLevel().
    static MessageType quotaMessageType(TickerCatalog::QuotaLevel level);

    // ── Toolbar ───────────────────────────────────────────────────────────
    QToolBar*     m_toolBar               = nullptr;

    // ── Portfolio area ────────────────────────────────────────────────────
    QLabel*       m_portfolioLabel        = nullptr; ///< Entry count + last update
    QTabWidget*   m_portfolioTabs         = nullptr;
    QTableWidget* m_finalValueTable       = nullptr; ///< "Kompletter Depotwert"
    QTableWidget* m_marketValueTable      = nullptr; ///< "Kompletter Marktwert"
    QTableWidget* m_finalValueFooter      = nullptr; ///< Summary footer for Depotwert tab
    QTableWidget* m_marketValueFooter     = nullptr; ///< Summary footer for Marktwert tab

    /** Tab-Indizes des Portfolio-Tabwidgets. Jeder Chart sitzt direkt hinter
     *  seinem Grid (Nessies Vorgaben 05.08.2026 und 20.09.2026). */
    static constexpr int kTabFinalValue       = 0;
    static constexpr int kTabPortfolioChart   = 1;
    static constexpr int kTabMarketValue      = 2;
    static constexpr int kTabMarketValueChart = 3;
    static constexpr int kTabCalculationOverview = 4; ///< "Depot- vs. Marktwert", an letzter Stelle (27.10.2026)

    /** Aktien mit Bestand > 0, die keine Tageswerte abrufen — bei jedem
     *  populatePortfolioTables() neu gefüllt, ausgewertet von
     *  warnAboutSharesWithoutDailyValues(). */
    QList<ShareUpdateRules::ShareState> m_sharesMissingDailyValues;

    /** Auffällige Splits (Bereinigungs-Zustand und Verhältnis) — von
     *  populateSplitAuditWarnings() (Programmstart) bzw.
     *  refreshSplitAuditWarningsForShare() (je Tageswert-Abruf)
     *  gefüllt, ausgewertet von warnAboutSplitAuditFindings().
     *  Siehe ARCHITECTURE.md, "Plausibilitätsprüfung des
     *  Split-Verhältnisses". */
    QList<SplitAuditWarning> m_splitAuditWarnings;

    /**
     * @brief Dürfen beim Start modale Hinweis-Dialoge erscheinen?
     *
     * Nur der Produktivkonstruktor lässt sie zu; der Test-Konstruktor
     * MainWindow(QNetworkAccessManager*, QWidget*) setzt das Flag auf false
     * (06.08.2026).
     *
     * Grund: warnAboutSharesWithoutDailyValues() öffnet einen modalen
     * OwnMessageBox per exec(). Zahlreiche Tests in tst_mainwindow.cpp legen
     * Aktien mit Update-Typ MarketPrice samt Käufen an — also genau den Fall,
     * den die Meldung anprangert — und rufen anschliessend
     * QApplication::processEvents(). Der verzögerte Aufruf würde dort feuern
     * und den Test in exec() dauerhaft blockieren, im CI-Runner ebenso.
     *
     * @note Damit bleibt die Meldung selbst untestbar. Das ist konsistent mit
     * der bestehenden Projektkonvention, exec()-getriebene Dialogpfade nicht
     * zu automatisieren (siehe openCaptureDialog()). Die Regel dahinter ist
     * über tst_shareupdaterules abgedeckt, ihre Anwendung im Presenter über
     * die PresenterShareEdit-Tests weiter unten in dieser Datei.
     */
    bool m_showStartupWarnings = false;   ///< aus s_startupDialogsEnabled, siehe setStartupDialogsEnabled()

    /**
     * @brief Prozessweiter Freischalter, siehe setStartupDialogsEnabled().
     *
     * Standard false. Der Konstruktor uebernimmt den Wert nach
     * m_showStartupWarnings; der Test-Konstruktor setzt das Kennzeichen
     * zusaetzlich hart auf false, damit sein Verhalten unabhaengig davon
     * bleibt, was ein Testziel sonst noch schaltet.
     */
    static bool s_startupDialogsEnabled;

    /// Prozessweiter Freischalter der EODHD-Statusabfrage, siehe
    /// setEodhdStatusQueryEnabled(). Standard false.
    static bool s_eodhdStatusQueryEnabled;

    /// Vom Test-Konstruktor injizierter QNetworkAccessManager (sonst nullptr);
    /// auch für die EODHD-Statusabfrage genutzt (v1.37.0).
    QNetworkAccessManager* m_networkManagerForTesting = nullptr;

    /// EODHD-Statusabfrage (v1.37.0), in initialize() angelegt.
    EodhdUserStatusQuery*  m_eodhdStatusQuery = nullptr;

    /// Abfrage der EODHD-Börsenliste (v1.39.0), in initialize() angelegt.
    EodhdExchangeListQuery* m_exchangeListQuery = nullptr;

    /// Devisenkurse für Tageswerte in Fremdwährung (v1.42.0), in initialize() angelegt.
    FxRateQuery*             m_fxRateQuery = nullptr;
    /// Tageswerte von m_refreshShare, die auf die Devisenkurse warten (v1.42.0).
    QList<DailyValuesObject> m_fxPendingValues;
    /// true, solange m_fxRateQuery für m_refreshShare läuft (v1.42.0).
    bool                     m_fxWaiting = false;
    /// Erster angefragter Tag der laufenden Devisenabfrage (v1.42.0).
    QDate                    m_fxRequestedFrom;
    /// Laufender Abruf holt die ganze Historie (refetchDailyValues(), v1.42.0).
    bool                     m_refetchFullHistory = false;
    /// Basiswährungen, deren Kurse im laufenden Aktualisierungslauf schon
    /// geholt wurden, mit dem Tag, ab dem angefragt wurde — je Währung
    /// höchstens ein Abruf je Lauf, solange kein früherer Tag gebraucht
    /// wird (v1.42.0).
    QMap<QString, QDate>     m_fxFetchedInRun;

    /// Starthinweis Ticker-Liste wartet auf das Kontingent (v1.37.0).
    bool                    m_tickerHintPending = false;
    /// Frage zur Börsenliste wartet auf das Kontingent (v1.39.0).
    bool                    m_exchangeQuestionPending = false;
    /// Übersicht für den Starthinweis, von checkTickerListAtStartup() gefüllt.
    TickerCatalog::Overview m_tickerHintOverview;

    QWidget*            m_portfolioChartContainer = nullptr; ///< Platzhalter, siehe ensurePortfolioChartUpToDate()
    ViewPortfolioChart* m_portfolioChart          = nullptr; ///< erst beim ersten Betreten erzeugt
    bool                m_portfolioChartDirty     = true;    ///< siehe invalidatePortfolioChart()

    QWidget*            m_marketValueChartContainer = nullptr; ///< wie m_portfolioChartContainer (17.10.2026)
    ViewPortfolioChart* m_marketValueChart          = nullptr; ///< Modus MarketValue, erst beim ersten Betreten erzeugt
    bool                m_marketValueChartDirty     = true;    ///< siehe invalidatePortfolioChart()

    QWidget*                 m_calculationOverviewContainer = nullptr; ///< Platzhalter wie bei den Charts (27.10.2026)
    ViewCalculationOverview* m_calculationOverview          = nullptr; ///< erst beim ersten Betreten erzeugt
    bool                     m_calculationOverviewDirty     = true;    ///< siehe invalidateCalculationOverview()

    // ── Bottom panel — left ───────────────────────────────────────────────
    QGroupBox*    m_statusMessageGroup    = nullptr;
    QTextEdit*    m_statusMessageText     = nullptr;

    // ── Bottom panel — right ──────────────────────────────────────────────
    QGroupBox*    m_documentCaptureGroup  = nullptr;
    QLineEdit*    m_documentCaptureEdit   = nullptr;

    /// PDF→Text-Konvertierung für Direkte Dokumentenerfassung (Feature 27.07.2026).
    PdfTextExtractor m_documentCaptureExtractor;
    /// Pfad des zuletzt abgelegten Dokuments — zwischen handleDroppedDocument()
    /// und onDocumentCaptureTextExtracted() gültig (analog m_pendingPdfPath in
    /// den vier Presentern).
    QString          m_pendingCaptureDocumentPath;

    QGroupBox*    m_updateStateGroup      = nullptr;
    QLabel*       m_marketValueStateLabel = nullptr;
    QProgressBar* m_marketValueProgress   = nullptr;
    QLabel*       m_dailyValuesStateLabel = nullptr;
    QProgressBar* m_dailyValuesProgress   = nullptr;

    // ── Status bar ────────────────────────────────────────────────────────
    QLabel*       m_statusLabel           = nullptr;
    QLabel*       m_portfolioPathLabel    = nullptr; ///< Status-Bar: aktuell geladenes Portfolio

    // ── Configuration ─────────────────────────────────────────────────────
    WebSitesConfig  m_webSitesConfig;  ///< Website parsing configuration
    DocumentsConfig m_documentsConfig; ///< Document parsing configuration

    // ── Parser ────────────────────────────────────────────────────────────
    ParserLib::Parser m_parserMarketValues; ///< Parser for current price (MarketPrice)
    ParserLib::Parser m_parserDailyValues;  ///< Parser for OHLCV history (DailyValues)

    // ── Refresh state ─────────────────────────────────────────────────────
    ShareObject        m_refreshShare;       ///< Share currently being updated
    QQueue<ShareObject> m_refreshQueue;      ///< Queue for "Alle aktualisieren"
    bool               m_updateAllFlag = false; ///< true while "Alle aktualisieren" is running
    bool               m_marketDone    = false; ///< MarketValues parser finished/idle for current share
    bool               m_dailyDone     = false; ///< DailyValues parser finished/idle for current share
    bool               m_errorOccurred = false; ///< At least one parser failed for current share
    QSoundEffect       m_updateSoundEffect;  ///< Wiederverwendete Instanz für playUpdateFinishedSound()
    /**
     * @brief True from the start of startRefreshForShare() until finaliseRefresh().
     *
     * Bugfix 07.07.2026: startRefreshForShare() calls selectShareRow() BEFORE
     * either Parser's startParsing() — so on the very first refresh (when a
     * table has never been selected before), selectShareRow() can trigger a
     * genuine selectionChanged() while m_parserMarketValues.isBusy() and
     * m_parserDailyValues.isBusy() are still both false, letting the
     * enableShareActions busy-guard (setupCentralWidget()) slip through and
     * re-enable Edit/Delete/Refresh mid-refresh. m_refreshInProgress closes
     * that gap by being set before selectShareRow() runs, independent of
     * whether either Parser has actually started yet.
     */
    bool               m_refreshInProgress = false;
    QAction* m_actionNew                  = nullptr;
    QAction* m_actionOpen                 = nullptr;
    QAction* m_actionSaveAs               = nullptr;
    QAction* m_actionQuit                 = nullptr;

    // ── Actions — Share ───────────────────────────────────────────────────
    QAction* m_actionAdd                  = nullptr;
    QAction* m_actionEdit                 = nullptr;
    QAction* m_actionDelete               = nullptr;
    QAction* m_actionRefresh              = nullptr;
    QAction* m_actionRefreshAll           = nullptr;

    // ── Actions — Settings ────────────────────────────────────────────────
    QAction* m_actionLanguage             = nullptr;
    QAction* m_actionLogger               = nullptr;
    QAction* m_actionSound                = nullptr;
    QAction* m_actionBackup               = nullptr;
    QAction* m_actionDocuments            = nullptr;
    QAction* m_actionTraySettings         = nullptr;

    // ── Actions — API Settings ────────────────────────────────────────────
    QAction* m_actionApiKeyYahoo          = nullptr;
    QAction* m_actionApiKeyEodhd          = nullptr; ///< "EODHD…" (ergänzt v1.33.0)

    // ── Actions — Help ────────────────────────────────────────────────────
    QAction* m_actionAbout                = nullptr;
    /** "Berechnungsbericht speichern…" (ergänzt 23.10.2026), nur sichtbar bei
     *  AppSettings::showDiagnostics() — siehe onSaveCalculationReport(). */
    QAction* m_actionCalculationReport    = nullptr;

    // ── Tray (Feature 03.08.2026) ─────────────────────────────────────────
    QSystemTrayIcon* m_trayIcon           = nullptr; ///< nullptr wenn kein Tray verfügbar (isSystemTrayAvailable())
    QAction*         m_actionTrayShow     = nullptr; ///< "Anzeigen" im Tray-Kontextmenü
};
