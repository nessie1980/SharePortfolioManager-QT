// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareTicker.h"

#include <QDate>
#include <QList>
#include <QString>

/**
 * @brief Pure logic around the ticker list of one ISIN (since v1.36.1).
 *
 * No network, no database — the caller passes the list read from
 * ShareTickerRepository. Covers:
 * - the order shown in the selection list (euro listings first),
 * - checking a stored symbol against the list ("does it still exist?"),
 * - a suggestion when the stored ticker is gone,
 * - the colour (message type) of the EODHD quota line in the status log.
 *
 * Deliberately never changes a stored symbol: taking over a ticker is
 * always the user's decision (Nessie 15.12.2026). See ARCHITECTURE.md,
 * "Ticker-Liste je ISIN (EODHD)".
 */
class TickerCatalog
{
public:
    // ── Order ─────────────────────────────────────────────────────────────

    /**
     * @brief Sort for the selection list (Nessie's rule 15.12.2026).
     *
     * 1. Euro listings first: XETRA, then F (Frankfurt), then all other
     *    euro exchanges alphabetically.
     * 2. Then all other currencies, by currency, then exchange.
     * Within the same exchange by code. Stable for equal keys.
     */
    static QList<ShareTicker> sorted(QList<ShareTicker> tickers);

    // ── Symbol ────────────────────────────────────────────────────────────

    /**
     * @brief Split "CODE.EXCHANGE" at the LAST dot.
     *
     * The code itself may contain dots (e.g. "BRK.B" -> "BRK.B.US"). Without
     * a dot both parts are empty.
     */
    static bool splitSymbol(const QString& symbol, QString* code, QString* exchange);

    /// Index of @p symbol in @p tickers (case-insensitive), -1 if not found.
    static int indexOfSymbol(const QList<ShareTicker>& tickers, const QString& symbol);

    /// What a stored symbol means relative to the list of its ISIN.
    enum class SymbolState {
        NoSymbol,     ///< Nothing stored (empty symbol)
        NotSearched,  ///< ISIN never searched — nothing to compare with
        InList,       ///< Symbol is one of the listed tickers
        NotInList     ///< Searched, but the symbol is not (or no longer) listed
    };

    /**
     * @brief Compare a stored symbol with the ticker list.
     * @param tickers   List for the ISIN (may be empty)
     * @param symbol    Stored symbol, e.g. "EUNL.XETRA"
     * @param searched  true if the ISIN has been searched at least once
     */
    static SymbolState symbolState(const QList<ShareTicker>& tickers,
                                   const QString& symbol, bool searched);

    /**
     * @brief Suggestion when the stored ticker is gone.
     *
     * Returns the symbol of the ONLY other ticker at the same exchange, or an
     * empty string if there is none or more than one (e.g. LSE with IWDA and
     * SWDA — then guessing would be wrong). Empty as well if @p symbol is
     * still in the list. Only a hint; never applied automatically.
     */
    static QString suggestionFor(const QList<ShareTicker>& tickers, const QString& symbol);

    // ── EODHD quota ───────────────────────────────────────────────────────

    /// Message type of the quota line (maps to Info / Warning / Error).
    enum class QuotaLevel {
        Normal,    ///< grey  — daily calls left
        Warning,   ///< orange — daily calls used up, extra quota >= threshold
        Critical   ///< red   — daily calls used up, extra quota < threshold, or query failed
    };

    /**
     * @brief Calls used today, corrected for a stale counter.
     *
     * EODHD resets the counter only with the first request after midnight
     * (GMT); until then the user status still shows yesterday's number with
     * yesterday's date. A date before @p todayGmt therefore means 0 calls.
     */
    static int usedToday(int apiRequests, const QDate& apiRequestsDate, const QDate& todayGmt);

    /**
     * @brief Colour rule for the quota line (Nessie 16.12.2026).
     *
     * | daily calls  | extra quota      | level    |
     * |--------------|------------------|----------|
     * | left         | any              | Normal   |
     * | used up      | >= threshold     | Warning  |
     * | used up      | <  threshold     | Critical |
     * | query failed | —                | Critical |
     *
     * @param queryOk         false if the user status could not be fetched
     * @param usedToday       result of usedToday()
     * @param dailyRateLimit  calls per day of the plan
     * @param extraLimit      remaining extra calls
     * @param threshold       warning threshold for the extra quota (setting, default 200)
     */
    static QuotaLevel quotaLevel(bool queryOk, int usedToday, int dailyRateLimit,
                                 qint64 extraLimit, qint64 threshold);

    /**
     * @brief Text of the quota line in the status log.
     *
     * "EODHD-Status: 1 von 20 Abrufen heute verbraucht, noch 19
     * (+ 100.486 Zusatz-Kontingent)"; without extra quota the bracket is
     * left out. On failure: "EODHD-Status: Abfrage fehlgeschlagen."
     */
    static QString quotaMessage(bool queryOk, int usedToday, int dailyRateLimit,
                                qint64 extraLimit);

    /// Default of the warning threshold for the extra quota.
    static constexpr qint64 kDefaultExtraLimitWarning = 200;
};
