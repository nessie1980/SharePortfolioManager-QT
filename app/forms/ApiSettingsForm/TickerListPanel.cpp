// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "TickerListPanel.h"

#include "../../config/AppSettings.h"
#include "../../models/ShareObject.h"
#include "../../repositories/ShareRepository.h"
#include "../../repositories/ShareTickerRepository.h"
#include "../../utils/EodhdUserStatusQuery.h"
#include "../../utils/EodhdExchangeListQuery.h"
#include "../../utils/ExchangeCatalog.h"
#include "../../utils/IsinValidator.h"
#include "../../utils/DailyValuesCurrency.h"
#include "../../utils/ShareCalculator.h"
#include "../../utils/ShareUpdateRules.h"
#include "../../utils/TickerListUpdater.h"
#include "../../IconProvider.h"

#include <QDateTime>
#include <QComboBox>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimeZone>
#include <QVBoxLayout>

#include <algorithm>

// Zwei Stellen kennen den Standard der Warnschwelle: AppSettings (INI) und
// TickerCatalog (reine Logik, ohne AppSettings testbar). Sie dürfen nicht
// auseinanderlaufen.
static_assert(AppSettings::kDefaultEodhdExtraLimitWarning == TickerCatalog::kDefaultExtraLimitWarning,
              "Standard der EODHD-Warnschwelle in AppSettings und TickerCatalog verschieden");

namespace {

enum Column { ColName = 0, ColIsin, ColChosen, ColFound, ColCurrency, ColSearched, ColHint, ColCount };

QString provider()
{
    return QString::fromLatin1(TickerListUpdater::kProvider);
}

/// Höchstwert des Zahlenfelds (Nessies Konzept: 0 bis 1.000.000).
constexpr int kThresholdMax = 1000000;

} // namespace

// ── Aufbau ────────────────────────────────────────────────────────────────────

TickerListPanel::TickerListPanel(bool portfolioOpen, QWidget* parent)
    : QGroupBox(tr("  Ticker-Liste"), parent)
    , m_portfolioOpen(portfolioOpen)
{
    setObjectName(QStringLiteral("groupTickerList"));
    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(6);

    // ── Kontingent und Warnschwelle ──────────────────────────────────────
    m_quotaLabel = new QLabel(this);
    m_quotaLabel->setObjectName(QStringLiteral("tickerQuotaLabel"));
    m_quotaLabel->setWordWrap(true);
    layout->addWidget(m_quotaLabel);

    auto* thresholdRow = new QHBoxLayout;
    auto* thresholdLabel = new QLabel(tr("Warnschwelle Zusatz-Kontingent:"), this);
    m_thresholdSpin = new QSpinBox(this);
    m_thresholdSpin->setObjectName(QStringLiteral("tickerThresholdSpin"));
    m_thresholdSpin->setRange(0, kThresholdMax);
    m_thresholdSpin->setSingleStep(50);
    m_thresholdSpin->setGroupSeparatorShown(true);
    m_thresholdSpin->setValue(static_cast<int>(std::min<qint64>(
        kThresholdMax, AppSettings::instance().eodhdExtraLimitWarning())));
    m_thresholdSpin->setToolTip(
        tr("Sind die Tages-Abrufe verbraucht, ist die Zeile \"EODHD-Status\" im "
           "Status-Log orange, solange das Zusatz-Kontingent mindestens so groß ist, "
           "darunter rot. Gespeichert wird mit \"Speichern\"."));
    thresholdLabel->setBuddy(m_thresholdSpin);
    thresholdRow->addWidget(thresholdLabel);
    thresholdRow->addWidget(m_thresholdSpin);
    thresholdRow->addWidget(new QLabel(tr("Abrufe"), this));
    thresholdRow->addStretch(1);
    layout->addLayout(thresholdRow);
    connect(m_thresholdSpin, &QSpinBox::valueChanged, this, &TickerListPanel::showQuota);

    // ── Übersicht ────────────────────────────────────────────────────────
    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setObjectName(QStringLiteral("tickerSummaryLabel"));
    m_summaryLabel->setWordWrap(true);
    layout->addWidget(m_summaryLabel);

    m_table = new QTableWidget(0, ColCount, this);
    m_table->setObjectName(QStringLiteral("tickerTable"));
    m_table->setHorizontalHeaderLabels({ tr("Aktie"), tr("ISIN"), tr("Gewählt"),
                                         tr("Gefundene Ticker"), tr("Whg"), tr("Gesucht"),
                                         tr("Hinweis") });
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(ColHint, QHeaderView::Stretch);
    m_table->setMinimumHeight(180);
    layout->addWidget(m_table, 1);

    // Offene Auswahl im Grid (v1.39.0), übernommen mit "Speichern".
    m_pendingLabel = new QLabel(this);
    m_pendingLabel->setObjectName(QStringLiteral("tickerPendingLabel"));
    m_pendingLabel->setWordWrap(true);
    layout->addWidget(m_pendingLabel);

    // ── Läufe ────────────────────────────────────────────────────────────
    auto* buttons = new QHBoxLayout;
    m_btnUpdateOpen = new QPushButton(tr("Offene aktualisieren"), this);
    m_btnUpdateOpen->setObjectName(QStringLiteral("btnTickerUpdateOpen"));
    m_btnUpdateOpen->setToolTip(
        tr("Sucht die Ticker der ISINs, die nie abgefragt wurden oder deren Kürzel "
           "der Anbieter nicht mehr kennt. 1 Abruf je ISIN."));
    m_btnUpdateAll = new QPushButton(tr("Alle neu abfragen"), this);
    m_btnUpdateAll->setObjectName(QStringLiteral("btnTickerUpdateAll"));
    m_btnUpdateAll->setToolTip(tr("Sucht die Ticker aller ISINs neu. 1 Abruf je ISIN."));
    m_btnCancelRun = new QPushButton(tr("Lauf abbrechen"), this);
    m_btnCancelRun->setObjectName(QStringLiteral("btnTickerCancelRun"));
    buttons->addWidget(m_btnUpdateOpen);
    buttons->addWidget(m_btnUpdateAll);
    buttons->addWidget(m_btnCancelRun);
    buttons->addStretch(1);
    layout->addLayout(buttons);

    m_runLabel = new QLabel(this);
    m_runLabel->setObjectName(QStringLiteral("tickerRunLabel"));
    m_runLabel->setWordWrap(true);
    layout->addWidget(m_runLabel);

    // ── Börsenliste (v1.39.0) ─────────────────────────────────────────────
    auto* exchangeRow = new QHBoxLayout;
    m_exchangeLabel = new QLabel(this);
    m_exchangeLabel->setObjectName(QStringLiteral("exchangeListLabel"));
    m_exchangeLabel->setWordWrap(true);
    m_btnLoadExchanges = new QPushButton(tr("Börsenliste laden"), this);
    m_btnLoadExchanges->setObjectName(QStringLiteral("btnLoadExchangeList"));
    m_btnLoadExchanges->setToolTip(
        tr("Lädt die Liste der Börsen von EODHD (ausgeschriebene Namen für die Tooltips) "
           "und speichert sie als %1 neben der settings.ini. Kostet einen EODHD-Abruf.").arg(ExchangeCatalog::fileName()));
    exchangeRow->addWidget(m_exchangeLabel, 1);
    exchangeRow->addWidget(m_btnLoadExchanges, 0);
    layout->addLayout(exchangeRow);
    connect(m_btnLoadExchanges, &QPushButton::clicked, this, &TickerListPanel::loadExchangeList);

    connect(m_btnUpdateOpen, &QPushButton::clicked, this,
            [this]() { startRun(TickerCatalog::SearchScope::Open); });
    connect(m_btnUpdateAll, &QPushButton::clicked, this,
            [this]() { startRun(TickerCatalog::SearchScope::All); });
    connect(m_btnCancelRun, &QPushButton::clicked, this, &TickerListPanel::cancelRun);

    reloadOverview();
    showQuota();
    updateExchangeLabel();
    updateButtons();
}

// ── Dienste ───────────────────────────────────────────────────────────────────

void TickerListPanel::startServices(QNetworkAccessManager* networkManager)
{
    if (m_servicesStarted)
        return;
    m_servicesStarted = true;

    m_quotaQuery = networkManager ? new EodhdUserStatusQuery(networkManager, this)
                                  : new EodhdUserStatusQuery(this);
    m_updater    = networkManager ? new TickerListUpdater(networkManager, this)
                                  : new TickerListUpdater(this);

    connect(m_quotaQuery, &EodhdUserStatusQuery::finished,
            this, &TickerListPanel::onQuotaQueried);

    m_exchangeQuery = networkManager ? new EodhdExchangeListQuery(networkManager, this)
                                     : new EodhdExchangeListQuery(this);
    connect(m_exchangeQuery, &EodhdExchangeListQuery::finished, this,
            [this](bool ok, int count, const QString& error) {
        const QString text = EodhdExchangeListQuery::describe(ok, count, error);
        setRunText(text, ok ? 5 : 3);
        m_runSummaries.append(text);
        updateExchangeLabel();
        reloadOverview();   // Tooltips mit den neuen Namen
        updateButtons();
        queryQuota();
    });

    connect(m_updater, &TickerListUpdater::progress, this,
            [this](int done, int total, const QString& isin) {
        QString text = tr("Läuft: %1 von %2 aktualisiert — jetzt %3")
                           .arg(done).arg(total).arg(isin);
        if (!m_runNote.isEmpty())
            text += QLatin1Char('\n') + m_runNote;
        setRunText(text);
    });
    connect(m_updater, &TickerListUpdater::isinSearched, this,
            [this](const QString&, int) { reloadOverview(); });
    connect(m_updater, &TickerListUpdater::finished, this,
            [this](const TickerListUpdater::Result& result) {
        const QString text = TickerListUpdater::describe(result);
        int color = 1;
        switch (result.reason) {
        case TickerListUpdater::StopReason::Completed:      color = 5; break;
        case TickerListUpdater::StopReason::Cancelled:      color = 1; break;
        case TickerListUpdater::StopReason::QuotaExhausted: color = 2; break;
        case TickerListUpdater::StopReason::Error:          color = 3; break;
        }
        setRunText(text, color);
        m_runSummaries.append(text);
        m_runNote.clear();
        reloadOverview();
        updateButtons();
        queryQuota();   // nach jedem Lauf neu (Nessies Vorgabe 15.12.2026)
        emit runningChanged(false);
    });

    showQuota();
    updateButtons();
    queryQuota();
}

void TickerListPanel::setApiKey(const QString& apiKey)
{
    m_apiKey = apiKey.trimmed();
    showQuota();
    updateButtons();
}

void TickerListPanel::queryQuota()
{
    if (!m_servicesStarted || m_apiKey.isEmpty() || m_quotaQuery->isRunning())
        return;
    if (m_quotaQuery->start(m_apiKey)) {
        m_quotaLabel->setText(tr("EODHD-Status: wird abgefragt…"));
        m_quotaLabel->setStyleSheet(QStringLiteral("color: gray;"));
    }
}

void TickerListPanel::onQuotaQueried(bool ok, const ParserLib::ApiUserStatus& status)
{
    m_quotaKnown = true;
    m_quotaOk    = ok;
    m_quotaDaily = ok ? status.dailyRateLimit : 0;
    m_quotaExtra = ok ? status.extraLimit : 0;
    m_quotaUsed  = ok ? TickerCatalog::usedToday(status.apiRequests, status.apiRequestsDate,
                                                 QDateTime::currentDateTimeUtc().date())
                      : 0;
    showQuota();
}

void TickerListPanel::showQuota()
{
    if (m_apiKey.isEmpty()) {
        m_quotaLabel->setText(tr("Kein EODHD-Schlüssel eingetragen — Kontingent unbekannt, "
                                 "keine Ticker-Suche möglich."));
        m_quotaLabel->setStyleSheet(QStringLiteral("color: gray;"));
        return;
    }
    if (!m_quotaKnown) {
        if (!m_servicesStarted) {
            m_quotaLabel->setText(tr("EODHD-Status: nicht abgefragt."));
            m_quotaLabel->setStyleSheet(QStringLiteral("color: gray;"));
        }
        return;
    }

    const TickerCatalog::QuotaLevel level = TickerCatalog::quotaLevel(
        m_quotaOk, m_quotaUsed, m_quotaDaily, m_quotaExtra, m_thresholdSpin->value());
    int colorIndex = 1;
    switch (level) {
    case TickerCatalog::QuotaLevel::Normal:   colorIndex = 1; break;
    case TickerCatalog::QuotaLevel::Warning:  colorIndex = 2; break;
    case TickerCatalog::QuotaLevel::Critical: colorIndex = 3; break;
    }
    m_quotaLabel->setText(TickerCatalog::quotaMessage(m_quotaOk, m_quotaUsed, m_quotaDaily,
                                                      m_quotaExtra));
    m_quotaLabel->setStyleSheet(QStringLiteral("color: %1;")
                                    .arg(AppSettings::instance().logColorAt(colorIndex).name()));
}

// ── Übersicht ─────────────────────────────────────────────────────────────────

void TickerListPanel::reloadOverview()
{
    m_table->setRowCount(0);
    if (!m_portfolioOpen) {
        m_overview = TickerCatalog::Overview();
        m_summaryLabel->setText(tr("Kein Portfolio geöffnet — Übersicht und Ticker-Suche "
                                   "erst nach dem Öffnen eines Portfolios."));
        m_table->setEnabled(false);
        return;
    }

    m_overview = loadOverview();
    m_summaryLabel->setText(m_overview.summary());

    const QColor openColor  = AppSettings::instance().logColorAt(2);
    const QColor alertColor = AppSettings::instance().logColorAt(3);
    m_table->setRowCount(m_overview.rows.size());
    for (int row = 0; row < m_overview.rows.size(); ++row) {
        const TickerCatalog::OverviewRow& r = m_overview.rows.at(row);
        const QString searched = r.searchedAt.isValid()
            ? r.searchedAt.toLocalTime().toString(QStringLiteral("dd.MM.yyyy"))
            : QStringLiteral("—");
        // "Gewählt": bei offener Auswahl "alt → neu" (v1.39.0).
        QString chosenText = r.chosen.isEmpty() ? QStringLiteral("—") : r.chosen;
        if (m_pending.contains(r.guid))
            chosenText = QStringLiteral("%1 → %2").arg(r.chosen, m_pending.value(r.guid));
        const QStringList cells = {
            r.name,
            r.isin.isEmpty() ? QStringLiteral("—") : r.isin,
            chosenText,
            r.tickers.isEmpty() ? QStringLiteral("—") : QString(),
            r.currency.isEmpty() ? QStringLiteral("—") : r.currency,
            searched,
            r.hintText
        };
        for (int col = 0; col < ColCount; ++col)
            m_table->setItem(row, col, new QTableWidgetItem(cells.at(col)));
        if (m_pending.contains(r.guid)) {
            QFont bold = m_table->item(row, ColChosen)->font();
            bold.setBold(true);
            m_table->item(row, ColChosen)->setFont(bold);
        }
        if (!r.tickers.isEmpty())
            m_table->setCellWidget(row, ColFound, buildTickerCombo(r));

        using H = TickerCatalog::RowHint;
        if (r.hint == H::NeverSearched || r.hint == H::NeedsSearch || r.hint == H::NoHits)
            m_table->item(row, ColHint)->setForeground(openColor);
        else if (r.hint != H::None)
            m_table->item(row, ColHint)->setForeground(alertColor);
    }
    m_table->setEnabled(true);
    updatePendingLabel();
}

TickerCatalog::Overview TickerListPanel::loadOverview()
{
    QList<TickerCatalog::ShareRef> shares;
    QStringList isins;
    for (const ShareObject& share : ShareRepository().findAll()) {
        TickerCatalog::ShareRef ref;
        ref.guid           = share.guid();
        ref.name           = share.name();
        ref.isin           = share.isin();
        ref.dailySymbol    = share.dailyValuesSymbol();
        ref.dailyFromEodhd = (share.dailyValuesParsingType() == ShareParsingType::ApiEodhd);
        // Bestand (v1.40.0): nur Papiere im Depot brauchen eine gültige ISIN.
        // Gleiche Regel wie beim Hinweis "Aktien ohne Tageswerte"
        // (ShareUpdateRules::requiresDailyValues). Kurse spielen für den
        // Bestand keine Rolle, daher 0/0.
        ref.held = ShareUpdateRules::requiresDailyValues(
            ShareCalculator::compute(share.guid(), 0.0, 0.0).volume);
        shares.append(ref);
        if (IsinValidator::isValid(ref.isin)) {
            const QString isin = IsinValidator::normalized(ref.isin);
            if (!isins.contains(isin))
                isins.append(isin);
        }
    }

    ShareTickerRepository repo;
    QHash<QString, QList<ShareTicker>> tickers;
    for (const QString& isin : std::as_const(isins))
        tickers.insert(isin, repo.findByIsin(provider(), isin));

    return TickerCatalog::overview(shares, repo.searchStates(provider()), tickers);
}

// ── Läufe ─────────────────────────────────────────────────────────────────────

bool TickerListPanel::isRunning() const
{
    return m_updater && m_updater->isRunning();
}

bool TickerListPanel::startRun(TickerCatalog::SearchScope scope)
{
    if (isRunning())
        return false;
    if (!m_portfolioOpen) {
        setRunText(tr("Kein Portfolio geöffnet."), 2);
        return false;
    }
    if (!m_servicesStarted) {
        setRunText(tr("EODHD-Abfragen sind hier nicht verfügbar."), 2);
        return false;
    }
    if (m_apiKey.isEmpty()) {
        setRunText(tr("Kein EODHD-Schlüssel eingetragen."), 3);
        return false;
    }

    reloadOverview();
    QList<TickerCatalog::ShareRef> shares;
    for (const ShareObject& share : ShareRepository().findAll()) {
        TickerCatalog::ShareRef ref;
        ref.name = share.name();
        ref.isin = share.isin();
        shares.append(ref);
    }
    const QStringList isins = TickerCatalog::isinsToSearch(
        shares, ShareTickerRepository().searchStates(provider()), scope);
    if (isins.isEmpty()) {
        setRunText(scope == TickerCatalog::SearchScope::Open
                       ? tr("Nichts offen — alle Ticker-Listen sind aktuell.")
                       : tr("Keine Papiere mit gültiger ISIN."), 1);
        return false;
    }

    // Reicht das bekannte Kontingent voraussichtlich nicht, vorab sagen
    // (Nessies Konzept, Abschnitt 4); der Lauf endet dann sauber und macht
    // beim nächsten Mal weiter. Die Zeile steht unter dem Fortschritt.
    m_runNote.clear();
    if (m_quotaKnown && m_quotaOk) {
        const qint64 available = qint64(std::max(0, m_quotaDaily - m_quotaUsed)) + m_quotaExtra;
        if (qint64(isins.size()) > available) {
            m_runNote = tr("Das Kontingent reicht voraussichtlich nur für %1 von %2 ISINs; "
                           "der Rest folgt beim nächsten Lauf.")
                            .arg(available).arg(isins.size());
        }
    }

    if (!m_updater->start(isins, m_apiKey)) {
        m_runNote.clear();
        return false;
    }

    updateButtons();
    // Ein sofort gescheiterter Abruf beendet den Lauf schon in start(); dann
    // ist runningChanged(false) bereits gesendet und hier nichts mehr zu tun.
    if (isRunning())
        emit runningChanged(true);
    return true;
}

void TickerListPanel::cancelRun()
{
    if (!isRunning())
        return;
    m_updater->cancel();
    setRunText(tr("Wird nach der laufenden Abfrage abgebrochen…"), 1);
}

qint64 TickerListPanel::extraLimitWarning() const
{
    return m_thresholdSpin->value();
}

void TickerListPanel::updateButtons()
{
    const bool running = isRunning();
    const bool canRun  = m_portfolioOpen && m_servicesStarted && !m_apiKey.isEmpty() && !running;
    m_btnUpdateOpen->setEnabled(canRun);
    m_btnUpdateAll->setEnabled(canRun);
    m_btnCancelRun->setEnabled(running);
    // Börsenliste gehört zur Installation: auch ohne Portfolio (v1.39.0).
    m_btnLoadExchanges->setEnabled(m_servicesStarted && !m_apiKey.isEmpty() && !running
                                   && !(m_exchangeQuery && m_exchangeQuery->isRunning()));
}

void TickerListPanel::setRunText(const QString& text, int colorIndex)
{
    m_runLabel->setText(text);
    m_runLabel->setStyleSheet(QStringLiteral("color: %1;")
                                  .arg(AppSettings::instance().logColorAt(colorIndex).name()));
}

// ── Auswahl im Grid (v1.39.0) ─────────────────────────────────────────────────

QComboBox* TickerListPanel::buildTickerCombo(const TickerCatalog::OverviewRow& row)
{
    auto* combo = new QComboBox;
    combo->setObjectName(QStringLiteral("gridTickerCombo_") + row.guid);
    combo->setProperty("shareGuid", row.guid);
    const ExchangeCatalog& exchanges = ExchangeCatalog::instance();

    const auto addTicker = [&](const ShareTicker& ticker) {
        const QString text = ticker.isEuro()
            ? ticker.symbol()
            : tr("%1 (%2)").arg(ticker.symbol(), ticker.currency);
        combo->addItem(text, ticker.symbol());
        combo->setItemData(combo->count() - 1, exchanges.tickerTooltip(ticker), Qt::ToolTipRole);
    };

    if (!row.selectable) {
        // Nur Ansicht: Platzhalter mit der Anzahl, Auswahl springt zurück.
        combo->addItem(tr("%n Ticker", nullptr, row.tickers.size()), QString());
        for (const ShareTicker& ticker : row.tickers)
            addTicker(ticker);
        combo->setToolTip(tr("Nur zum Ansehen: Die Tageswerte dieses Papiers kommen nicht "
                             "über EODHD mit Kürzel (andere Quelle oder eigene URL)."));
        connect(combo, QOverload<int>::of(&QComboBox::activated), combo,
                [combo](int) { combo->setCurrentIndex(0); });
        return combo;
    }

    const QString stored  = row.chosen;
    const QString current = m_pending.value(row.guid, stored);
    if (TickerCatalog::indexOfSymbol(row.tickers, stored) < 0) {
        combo->addItem(IconProvider::icon(IconProvider::SearchFailed),
                       tr("%1 (existiert nicht mehr)").arg(stored), stored);
    }
    for (const ShareTicker& ticker : row.tickers)
        addTicker(ticker);

    const int index = std::max(0, combo->findData(current));
    combo->setCurrentIndex(index);
    combo->setToolTip(combo->itemData(index, Qt::ToolTipRole).toString());

    const QString guid = row.guid;
    connect(combo, QOverload<int>::of(&QComboBox::activated), this,
            [this, combo, guid, stored](int i) {
        // Erst nach dem Signal neu aufbauen: reloadOverview() ersetzt die
        // Combo, die gerade ihr Signal sendet.
        const QString chosen = combo->itemData(i).toString();
        QMetaObject::invokeMethod(this, [this, guid, stored, chosen]() {
            onGridTickerChosen(guid, stored, chosen);
        }, Qt::QueuedConnection);
    });
    return combo;
}

void TickerListPanel::onGridTickerChosen(const QString& guid, const QString& stored,
                                         const QString& chosen)
{
    if (chosen.isEmpty() || chosen.compare(stored, Qt::CaseInsensitive) == 0)
        m_pending.remove(guid);
    else
        m_pending.insert(guid, chosen);
    reloadOverview();
}

bool TickerListPanel::chooseTicker(const QString& guid, const QString& symbol)
{
    for (const TickerCatalog::OverviewRow& row : std::as_const(m_overview.rows)) {
        if (row.guid != guid)
            continue;
        if (!row.selectable || TickerCatalog::indexOfSymbol(row.tickers, symbol) < 0)
            return false;
        onGridTickerChosen(guid, row.chosen, symbol);
        return true;
    }
    return false;
}

QList<TickerListPanel::PendingChange> TickerListPanel::pendingChanges() const
{
    QList<PendingChange> changes;
    for (const TickerCatalog::OverviewRow& row : m_overview.rows) {
        if (!m_pending.contains(row.guid))
            continue;
        changes.append({ row.guid, row.name, row.chosen, m_pending.value(row.guid) });
    }
    return changes;
}

QString TickerListPanel::describeChanges(const QList<PendingChange>& changes)
{
    QStringList lines;
    for (const PendingChange& change : changes)
        lines << QStringLiteral("%1: %2 → %3").arg(change.name, change.oldSymbol, change.newSymbol);
    return lines.join(QLatin1Char('\n'));
}

int TickerListPanel::applyPendingChanges()
{
    int changed = 0;
    ShareRepository repo;
    for (const PendingChange& change : pendingChanges()) {
        ShareObject share = repo.findByGuid(change.guid);
        // Nur, was noch so ist wie beim Wählen (Nessies Vorgabe 17.12.2026:
        // nur Papiere ändern, die schon EODHD mit Kürzel verwenden).
        if (!share.isValid()
            || share.dailyValuesParsingType() != ShareParsingType::ApiEodhd
            || share.dailyValuesSymbol().compare(change.oldSymbol, Qt::CaseInsensitive) != 0)
            continue;
        share.setDailyValuesSymbol(change.newSymbol);
        // Währung der Tageswerte geht mit dem Ticker (v1.42.0).
        const QString oldCurrency = share.dailyValuesCurrency();
        share.setDailyValuesCurrency(
            DailyValuesCurrency::forSavedShare(share, share.dailyValuesCurrency()));
        if (!repo.update(share))
            return -1;
        m_runSummaries.append(tr("Ticker-Liste: %1 umgestellt von %2 auf %3.")
                                  .arg(change.name, change.oldSymbol, change.newSymbol));
        if (share.dailyValuesCurrency() != oldCurrency) {
            const auto shown = [](const QString& currency) {
                return currency.isEmpty() ? QStringLiteral("EUR") : currency;
            };
            m_runSummaries.append(tr("Ticker-Liste: %1 — Währung der Tageswerte jetzt %2 "
                                     "(vorher %3).")
                                      .arg(change.name, shown(share.dailyValuesCurrency()),
                                           shown(oldCurrency)));
        }
        ++changed;
    }
    m_pending.clear();
    reloadOverview();
    return changed;
}

void TickerListPanel::updatePendingLabel()
{
    const int count = m_pending.size();
    m_pendingLabel->setVisible(count > 0);
    m_pendingLabel->setText(tr("%n Ticker-Änderung(en) offen — werden mit \"Speichern\" übernommen.",
                               nullptr, count));
}

// ── Börsenliste (v1.39.0) ─────────────────────────────────────────────────────

void TickerListPanel::updateExchangeLabel()
{
    m_exchangeLabel->setText(ExchangeCatalog::instance().statusText());
}

bool TickerListPanel::loadExchangeList()
{
    if (!m_servicesStarted || m_apiKey.isEmpty() || !m_exchangeQuery
        || m_exchangeQuery->isRunning())
        return false;
    if (!m_exchangeQuery->start(m_apiKey))
        return false;
    setRunText(tr("Börsenliste wird geladen …"), 1);
    updateButtons();
    return true;
}
