// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "TickerListPanel.h"

#include "../../config/AppSettings.h"
#include "../../models/ShareObject.h"
#include "../../repositories/ShareRepository.h"
#include "../../repositories/ShareTickerRepository.h"
#include "../../utils/EodhdUserStatusQuery.h"
#include "../../utils/IsinValidator.h"
#include "../../utils/TickerListUpdater.h"

#include <QDateTime>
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

enum Column { ColName = 0, ColIsin, ColChosen, ColCurrency, ColSearched, ColHint, ColCount };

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
                                         tr("Whg"), tr("Gesucht"), tr("Hinweis") });
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(ColHint, QHeaderView::Stretch);
    m_table->setMinimumHeight(180);
    layout->addWidget(m_table, 1);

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

    connect(m_btnUpdateOpen, &QPushButton::clicked, this,
            [this]() { startRun(TickerCatalog::SearchScope::Open); });
    connect(m_btnUpdateAll, &QPushButton::clicked, this,
            [this]() { startRun(TickerCatalog::SearchScope::All); });
    connect(m_btnCancelRun, &QPushButton::clicked, this, &TickerListPanel::cancelRun);

    reloadOverview();
    showQuota();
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
        const QStringList cells = {
            r.name,
            r.isin.isEmpty() ? QStringLiteral("—") : r.isin,
            r.chosen.isEmpty() ? QStringLiteral("—") : r.chosen,
            r.currency.isEmpty() ? QStringLiteral("—") : r.currency,
            searched,
            r.hintText
        };
        for (int col = 0; col < ColCount; ++col)
            m_table->setItem(row, col, new QTableWidgetItem(cells.at(col)));

        using H = TickerCatalog::RowHint;
        if (r.hint == H::NeverSearched || r.hint == H::NeedsSearch || r.hint == H::NoHits)
            m_table->item(row, ColHint)->setForeground(openColor);
        else if (r.hint != H::None)
            m_table->item(row, ColHint)->setForeground(alertColor);
    }
    m_table->setEnabled(true);
}

TickerCatalog::Overview TickerListPanel::loadOverview()
{
    QList<TickerCatalog::ShareRef> shares;
    QStringList isins;
    for (const ShareObject& share : ShareRepository().findAll()) {
        TickerCatalog::ShareRef ref;
        ref.name           = share.name();
        ref.isin           = share.isin();
        ref.dailySymbol    = share.dailyValuesSymbol();
        ref.dailyFromEodhd = (share.dailyValuesParsingType() == ShareParsingType::ApiEodhd);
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
}

void TickerListPanel::setRunText(const QString& text, int colorIndex)
{
    m_runLabel->setText(text);
    m_runLabel->setStyleSheet(QStringLiteral("color: %1;")
                                  .arg(AppSettings::instance().logColorAt(colorIndex).name()));
}
