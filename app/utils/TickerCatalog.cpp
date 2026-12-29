// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "TickerCatalog.h"
#include "IsinValidator.h"

#include <QCoreApplication>
#include <QLocale>

#include <algorithm>
#include <utility>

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

QString TickerCatalog::currencyOf(const QList<ShareTicker>& tickers, const QString& symbol)
{
    const int index = indexOfSymbol(tickers, symbol);
    return index >= 0 ? tickers.at(index).currency.trimmed() : QString();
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
    // Gleicher Text wie in der Gruppenbox "EODHD-Status" der Startdialoge
    // (Nessie 17.12.2026), dort ohne den Vorsatz.
    return QCoreApplication::translate("TickerCatalog", "EODHD-Status: ")
           + quotaStatusText(queryOk, usedToday, dailyRateLimit, extraLimit);
}

QString TickerCatalog::quotaAvailableText(int usedToday, int dailyRateLimit,
                                         qint64 extraLimit)
{
    const QLocale german(QLocale::German, QLocale::Germany);
    QString text = QCoreApplication::translate("TickerCatalog",
                                               "Verfügbare %1 Abrufe von %2 Abrufen")
                       .arg(german.toString(std::max(0, dailyRateLimit - usedToday)),
                            german.toString(dailyRateLimit));
    if (extraLimit > 0)
        text += QCoreApplication::translate("TickerCatalog", " (+ %1 Zusatzkontingent)")
                    .arg(german.toString(extraLimit));
    return text;
}

QString TickerCatalog::quotaStatusText(bool queryOk, int usedToday, int dailyRateLimit,
                                      qint64 extraLimit)
{
    if (!queryOk)
        return QCoreApplication::translate("TickerCatalog", "Abfrage fehlgeschlagen.");
    return quotaAvailableText(usedToday, dailyRateLimit, extraLimit);
}

bool TickerCatalog::quotaExhausted(int usedToday, int dailyRateLimit, qint64 extraLimit)
{
    return usedToday >= dailyRateLimit && extraLimit <= 0;
}

// ── Portfolio view ────────────────────────────────────────────────────────────

namespace {

QString trCatalog(const char* text)
{
    return QCoreApplication::translate("TickerCatalog", text);
}

const TickerSearchState* stateFor(const QList<TickerSearchState>& states, const QString& isin)
{
    for (const TickerSearchState& state : states) {
        if (state.isin == isin)
            return &state;
    }
    return nullptr;
}

bool wasSearched(const TickerSearchState* state)
{
    return state && state->searchedAt.isValid();
}

} // namespace

QStringList TickerCatalog::isinsToSearch(const QList<ShareRef>& shares,
                                         const QList<TickerSearchState>& states,
                                         SearchScope scope)
{
    QStringList marked;
    QStringList never;
    QStringList all;
    for (const ShareRef& share : shares) {
        if (!IsinValidator::isValid(share.isin))
            continue;
        const QString isin = IsinValidator::normalized(share.isin);
        if (!all.contains(isin))
            all.append(isin);

        const TickerSearchState* state = stateFor(states, isin);
        if (state && state->needsSearch) {
            if (!marked.contains(isin))
                marked.append(isin);
        } else if (!wasSearched(state)) {
            if (!never.contains(isin))
                never.append(isin);
        }
    }
    if (scope == SearchScope::All)
        return all;
    for (const QString& isin : std::as_const(never)) {
        if (!marked.contains(isin))
            marked.append(isin);
    }
    return marked;
}

TickerCatalog::Overview TickerCatalog::overview(
    const QList<ShareRef>& shares,
    const QList<TickerSearchState>& states,
    const QHash<QString, QList<ShareTicker>>& tickersByIsin)
{
    Overview result;
    for (const ShareRef& share : shares) {
        OverviewRow row;
        row.guid       = share.guid;
        row.selectable = share.dailyFromEodhd && !share.dailySymbol.trimmed().isEmpty();
        row.name   = share.name;
        row.isin   = share.isin.trimmed();
        row.chosen = share.dailyFromEodhd ? share.dailySymbol.trimmed() : QString();
        ++result.total;

        if (!IsinValidator::isValid(share.isin)) {
            if (share.held) {
                row.hint     = RowHint::NoValidIsin;
                row.hintText = row.isin.isEmpty() ? trCatalog("keine ISIN")
                                                  : trCatalog("ISIN ungültig");
                ++result.withoutIsin;
            } else {
                // Kein Bestand mehr (v1.40.0): die ISIN-Prüfung entfällt, die
                // Zeile bleibt mit neutralem Hinweis sichtbar (Nessies
                // Vorgabe 20.12.2026). Kauft der Benutzer wieder, meldet der
                // nächste Start die fehlende ISIN erneut.
                row.hint     = RowHint::None;
                row.hintText = row.isin.isEmpty() ? trCatalog("keine ISIN (kein Bestand)")
                                                  : trCatalog("ISIN ungültig (kein Bestand)");
                ++result.withoutIsinNotHeld;
            }
            result.rows.append(row);
            continue;
        }

        const QString isin = IsinValidator::normalized(share.isin);
        const TickerSearchState* state = stateFor(states, isin);
        const QList<ShareTicker> tickers = tickersByIsin.value(isin);
        row.tickers    = sorted(tickers);
        row.searchedAt = state ? state->searchedAt : QDateTime();

        const int index = row.chosen.isEmpty() ? -1 : indexOfSymbol(tickers, row.chosen);
        if (index >= 0)
            row.currency = tickers.at(index).currency;

        if (state && state->needsSearch) {
            row.hint     = RowHint::NeedsSearch;
            row.hintText = trCatalog("neu suchen (Kürzel beim Anbieter unbekannt)");
            ++result.needsSearch;
        } else if (!wasSearched(state)) {
            row.hint     = RowHint::NeverSearched;
            row.hintText = trCatalog("nie abgefragt");
            ++result.neverSearched;
        } else {
            ++result.complete;
            if (!row.chosen.isEmpty() && index < 0) {
                row.hint       = RowHint::TickerGone;
                row.suggestion = suggestionFor(tickers, row.chosen);
                row.hintText   = row.suggestion.isEmpty()
                    ? trCatalog("Ticker existiert nicht mehr — bitte neu wählen")
                    : trCatalog("Ticker existiert nicht mehr — vermutlich jetzt %1")
                          .arg(row.suggestion);
                ++result.tickerGone;
            } else if (tickers.isEmpty()) {
                row.hint     = RowHint::NoHits;
                row.hintText = trCatalog("ohne Treffer");
            } else if (index >= 0 && !tickers.at(index).isEuro()) {
                row.hint     = RowHint::ForeignCurrency;
                row.hintText = trCatalog("Fremdwährung %1").arg(row.currency);
            }
        }
        result.rows.append(row);
    }

    std::stable_sort(result.rows.begin(), result.rows.end(),
                     [](const OverviewRow& a, const OverviewRow& b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    return result;
}

QString TickerCatalog::Overview::summary() const
{
    QStringList parts;
    parts << trCatalog("%1 Papiere").arg(total);
    parts << trCatalog("%1 vollständig").arg(complete);
    if (neverSearched > 0)
        parts << trCatalog("%1 nie abgefragt").arg(neverSearched);
    if (needsSearch > 0)
        parts << trCatalog("%1 neu suchen").arg(needsSearch);
    if (withoutIsin > 0)
        parts << trCatalog("%1 ohne gültige ISIN").arg(withoutIsin);
    if (withoutIsinNotHeld > 0)
        parts << trCatalog("%1 ohne ISIN, kein Bestand").arg(withoutIsinNotHeld);
    if (tickerGone > 0)
        parts << trCatalog("%1 Ticker existiert nicht mehr").arg(tickerGone);
    return trCatalog("Stand: %1").arg(parts.join(QStringLiteral(", ")));
}
