// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareTicker.h"

#include <QDate>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>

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

    /**
     * @brief Trading currency of @p symbol as listed (v1.42.0), e.g. "USD",
     * "GBX", "EUR"; empty if the symbol is not in @p tickers or the list has
     * no currency for it. Used for the currency of a share's daily values,
     * see DailyValuesCurrency.
     */
    static QString currencyOf(const QList<ShareTicker>& tickers, const QString& symbol);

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
     * @brief Text of the quota line in the status log and the EODHD tab.
     *
     * "EODHD-Status: " followed by quotaStatusText(), e.g. "EODHD-Status:
     * Verfügbare 19 Abrufe von 20 Abrufen (+ 100.486 Zusatzkontingent)", or
     * "EODHD-Status: Abfrage fehlgeschlagen." (same wording as the group box
     * "EODHD-Status" of the startup dialogs since v1.39.0).
     */
    static QString quotaMessage(bool queryOk, int usedToday, int dailyRateLimit,
                                qint64 extraLimit);

    /**
     * @brief Quota line of the startup dialogs (v1.39.0, Nessie 17.12.2026).
     *
     * "Verfügbare 20 Abrufe von 20 Abrufen (+ 100.459 Zusatzkontingent)";
     * without extra quota the bracket is left out. Remaining daily calls are
     * never negative.
     */
    static QString quotaAvailableText(int usedToday, int dailyRateLimit, qint64 extraLimit);

    /**
     * @brief Quota text without prefix (v1.39.0).
     *
     * quotaAvailableText(), or "Abfrage fehlgeschlagen." if the query
     * failed. Content of the group box "EODHD-Status" in the startup
     * dialogs; quotaMessage() puts "EODHD-Status: " in front for the
     * status log, so both say the same.
     */
    static QString quotaStatusText(bool queryOk, int usedToday, int dailyRateLimit,
                                   qint64 extraLimit);

    /// Default of the warning threshold for the extra quota.
    static constexpr qint64 kDefaultExtraLimitWarning = 200;

    /**
     * @brief true if no call is possible today: daily calls used up and no
     * extra quota left (v1.37.0). Used by the startup hint, which then shows
     * no dialog for open searches (Nessies Vorgabe F1, 15.12.2026).
     */
    static bool quotaExhausted(int usedToday, int dailyRateLimit, qint64 extraLimit);

    // ── Portfolio view (v1.37.0) ──────────────────────────────────────────

    /// What the ticker list needs to know about one share of the portfolio.
    struct ShareRef
    {
        QString guid;                 ///< Aktie (v1.39.0, für die Auswahl im Reiter EODHD)
        QString name;                 ///< Display name
        QString isin;                 ///< ISIN as stored (may be empty or invalid)
        QString dailySymbol;          ///< Stored daily-values symbol, e.g. "EUNL.XETRA"
        bool    dailyFromEodhd = false; ///< Daily values come from EODHD
        /// true if shares are still in the depot (v1.40.0). Without a holding a missing
        /// or invalid ISIN is not reported (Nessies Vorgabe 20.12.2026); the
        /// row stays in the overview with a neutral hint. Default true, so a
        /// caller that does not know the holding keeps the strict check.
        bool    held = true;
    };

    /// Which ISINs a run of the ticker search covers.
    enum class SearchScope {
        Open,  ///< "Offene aktualisieren": to be searched again, then never searched
        All    ///< "Alle neu abfragen": every valid ISIN
    };

    /**
     * @brief ISINs for a run, in query order, without duplicates.
     *
     * Shares without a valid ISIN are skipped (IsinValidator). Open: first
     * all ISINs marked "neu suchen" (symbol unknown at the provider), then
     * all never searched, each in the order of @p shares (Nessies Festlegung
     * 15.12.2026). There is no age after which a list counts as outdated.
     */
    static QStringList isinsToSearch(const QList<ShareRef>& shares,
                                     const QList<TickerSearchState>& states,
                                     SearchScope scope);

    /// Hint of one overview row; the first that applies wins.
    enum class RowHint {
        None,            ///< nothing to report
        NoValidIsin,     ///< no or invalid ISIN, share in the depot — no search possible
                         ///< (without a holding: None with a neutral hintText, v1.40.0)
        NeverSearched,   ///< ISIN never searched
        NeedsSearch,     ///< symbol unknown at the provider, search again
        NoHits,          ///< searched, provider knows no ticker
        TickerGone,      ///< chosen ticker no longer in the list
        ForeignCurrency  ///< chosen ticker does not trade in EUR
    };

    /// One row of the overview in the EODHD tab.
    struct OverviewRow
    {
        QString   name;
        QString   isin;
        QString   chosen;        ///< chosen EODHD daily symbol, empty if none
        QString   currency;      ///< currency of the chosen ticker, if listed
        QDateTime searchedAt;    ///< last search (invalid = never)
        RowHint   hint = RowHint::None;
        QString   suggestion;    ///< for TickerGone: suggestionFor(), may be empty
        QString   hintText;      ///< German text for the "Hinweis" column
        QString   guid;          ///< share (v1.39.0)
        QList<ShareTicker> tickers;  ///< found tickers of the ISIN, sorted() (v1.39.0)
        /// The ticker may be changed in the EODHD tab (v1.39.0): only if the
        /// daily values already come from EODHD with a symbol. Shares with
        /// another source or with an own URL are view-only (Nessie, 17.12.2026).
        bool      selectable = false;
    };

    /// Overview of the portfolio and the counts for the summary line.
    struct Overview
    {
        QList<OverviewRow> rows;     ///< sorted by name
        int total         = 0;       ///< shares
        int complete      = 0;       ///< valid ISIN, searched, nothing to search again
        int neverSearched = 0;       ///< shares whose ISIN was never searched
        int needsSearch   = 0;       ///< shares whose ISIN is marked "neu suchen"
        int withoutIsin   = 0;       ///< shares in the depot without a valid ISIN
        /// Shares without a holding and without a valid ISIN (v1.40.0): shown
        /// with a neutral hint, not counted in withoutIsin, not reported at
        /// startup.
        int withoutIsinNotHeld = 0;
        int tickerGone    = 0;       ///< shares whose chosen ticker is gone

        /// "Stand: 34 Papiere, 29 vollständig, ..."; zero counts are left out.
        QString summary() const;
    };

    /**
     * @brief Build the overview from the shares, the search states and the
     * stored ticker lists (key of @p tickersByIsin: ISIN).
     */
    static Overview overview(const QList<ShareRef>& shares,
                             const QList<TickerSearchState>& states,
                             const QHash<QString, QList<ShareTicker>>& tickersByIsin);
};
