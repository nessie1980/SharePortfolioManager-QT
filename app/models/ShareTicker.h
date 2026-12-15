// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>

/**
 * @brief One possible ticker of a security at one listing (since v1.36.1).
 *
 * A row of the `share_tickers` table. Filled from the ticker search of a
 * data provider (EODHD `/api/search/{ISIN}`); in the share dialogs the user
 * picks one of these instead of typing the ticker. See ARCHITECTURE.md,
 * "Ticker-Liste je ISIN (EODHD)".
 *
 * Header-only, plain value type without logic beyond the symbol: sorting,
 * matching and hints live in TickerCatalog.
 *
 * Only the combination exchange + code identifies a listing — EODHD lists
 * e.g. IE00B4L5Y983 at the LSE twice (IWDA in USD and SWDA in GBX).
 */
struct ShareTicker
{
    QString   provider;            ///< e.g. "EODHD"
    QString   isin;                ///< ISIN the search was made for
    QString   exchange;            ///< Exchange code, e.g. "XETRA", "F", "EUFUND"
    QString   code;                ///< Ticker without exchange, e.g. "EUNL"
    QString   name;                ///< Name as delivered by the provider
    QString   type;                ///< "Common Stock", "ETF", "FUND", ...
    QString   currency;            ///< Trading currency, e.g. "EUR", "USD", "GBX"
    bool      isPrimary = false;   ///< Primary listing according to the provider
    double    previousClose = 0.0; ///< Last close known to the search index
    QDate     previousCloseDate;   ///< Date of previousClose
    QDateTime fetchedAt;           ///< When the search was made

    /// Symbol as stored in ShareObject::dailyValuesSymbol(), e.g. "EUNL.XETRA".
    QString symbol() const { return code + QLatin1Char('.') + exchange; }

    /// True if the listing trades in euro.
    bool isEuro() const { return currency.compare(QStringLiteral("EUR"), Qt::CaseInsensitive) == 0; }
};

/**
 * @brief Search state of one ISIN at one provider (row of `share_ticker_searches`).
 *
 * No row at all means "never searched".
 */
struct TickerSearchState
{
    /// Result of the last successful search.
    enum class Result {
        Found,   ///< At least one ticker ("ok")
        None     ///< Provider answered with an empty list ("none")
    };

    QString   provider;              ///< e.g. "EODHD"
    QString   isin;                  ///< ISIN
    QDateTime searchedAt;            ///< Last successful search; invalid = never searched (only marked)
    Result    result = Result::None; ///< What the last search found
    bool      needsSearch = false;   ///< Symbol unknown at the provider -> search again
};
