// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "TickerCatalog.h"

#include <QCoreApplication>
#include <QLocale>

#include <algorithm>

namespace {

/// Rank of a euro exchange: XETRA first, then Frankfurt, then the rest.
int euroExchangeRank(const QString& exchange)
{
    if (exchange.compare(QStringLiteral("XETRA"), Qt::CaseInsensitive) == 0)
        return 0;
    if (exchange.compare(QStringLiteral("F"), Qt::CaseInsensitive) == 0)
        return 1;
    return 2;
}

} // namespace

// ── Order ─────────────────────────────────────────────────────────────────────

QList<ShareTicker> TickerCatalog::sorted(QList<ShareTicker> tickers)
{
    std::stable_sort(tickers.begin(), tickers.end(),
                     [](const ShareTicker& a, const ShareTicker& b) {
        // Euro listings before all others.
        if (a.isEuro() != b.isEuro())
            return a.isEuro();

        if (a.isEuro()) {
            const int rankA = euroExchangeRank(a.exchange);
            const int rankB = euroExchangeRank(b.exchange);
            if (rankA != rankB)
                return rankA < rankB;
        } else {
            const int byCurrency = a.currency.compare(b.currency, Qt::CaseInsensitive);
            if (byCurrency != 0)
                return byCurrency < 0;
        }

        const int byExchange = a.exchange.compare(b.exchange, Qt::CaseInsensitive);
        if (byExchange != 0)
            return byExchange < 0;
        return a.code.compare(b.code, Qt::CaseInsensitive) < 0;
    });
    return tickers;
}

// ── Symbol ────────────────────────────────────────────────────────────────────

bool TickerCatalog::splitSymbol(const QString& symbol, QString* code, QString* exchange)
{
    const QString trimmed = symbol.trimmed();
    const int dot = trimmed.lastIndexOf(QLatin1Char('.'));
    const bool ok = dot > 0 && dot < trimmed.size() - 1;
    if (code)
        *code = ok ? trimmed.left(dot) : QString();
    if (exchange)
        *exchange = ok ? trimmed.mid(dot + 1) : QString();
    return ok;
}

int TickerCatalog::indexOfSymbol(const QList<ShareTicker>& tickers, const QString& symbol)
{
    const QString wanted = symbol.trimmed();
    if (wanted.isEmpty())
        return -1;
    for (int i = 0; i < tickers.size(); ++i) {
        if (tickers.at(i).symbol().compare(wanted, Qt::CaseInsensitive) == 0)
            return i;
    }
    return -1;
}

TickerCatalog::SymbolState TickerCatalog::symbolState(const QList<ShareTicker>& tickers,
                                                      const QString& symbol, bool searched)
{
    if (symbol.trimmed().isEmpty())
        return SymbolState::NoSymbol;
    if (!searched)
        return SymbolState::NotSearched;
    return indexOfSymbol(tickers, symbol) >= 0 ? SymbolState::InList
                                               : SymbolState::NotInList;
}

QString TickerCatalog::suggestionFor(const QList<ShareTicker>& tickers, const QString& symbol)
{
    if (indexOfSymbol(tickers, symbol) >= 0)
        return {};

    QString exchange;
    if (!splitSymbol(symbol, nullptr, &exchange))
        return {};

    QString candidate;
    int matches = 0;
    for (const ShareTicker& ticker : tickers) {
        if (ticker.exchange.compare(exchange, Qt::CaseInsensitive) == 0) {
            candidate = ticker.symbol();
            ++matches;
        }
    }
    return matches == 1 ? candidate : QString();
}

// ── EODHD quota ───────────────────────────────────────────────────────────────

int TickerCatalog::usedToday(int apiRequests, const QDate& apiRequestsDate, const QDate& todayGmt)
{
    if (apiRequestsDate.isValid() && todayGmt.isValid() && apiRequestsDate < todayGmt)
        return 0;
    return std::max(0, apiRequests);
}

TickerCatalog::QuotaLevel TickerCatalog::quotaLevel(bool queryOk, int usedToday,
                                                    int dailyRateLimit, qint64 extraLimit,
                                                    qint64 threshold)
{
    if (!queryOk)
        return QuotaLevel::Critical;
    if (usedToday < dailyRateLimit)
        return QuotaLevel::Normal;
    return extraLimit >= threshold ? QuotaLevel::Warning : QuotaLevel::Critical;
}

QString TickerCatalog::quotaMessage(bool queryOk, int usedToday, int dailyRateLimit,
                                    qint64 extraLimit)
{
    if (!queryOk)
        return QCoreApplication::translate("TickerCatalog",
                                           "EODHD-Status: Abfrage fehlgeschlagen.");

    const QLocale german(QLocale::German, QLocale::Germany);
    const int left = std::max(0, dailyRateLimit - usedToday);
    QString text = QCoreApplication::translate(
                       "TickerCatalog",
                       "EODHD-Status: %1 von %2 Abrufen heute verbraucht, noch %3")
                       .arg(german.toString(usedToday),
                            german.toString(dailyRateLimit),
                            german.toString(left));
    if (extraLimit > 0)
        text += QCoreApplication::translate("TickerCatalog", " (+ %1 Zusatz-Kontingent)")
                    .arg(german.toString(extraLimit));
    return text;
}
