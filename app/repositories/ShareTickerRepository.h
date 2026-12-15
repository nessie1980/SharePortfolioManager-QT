// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareTicker.h"

#include <QDateTime>
#include <QList>
#include <QSqlError>
#include <QSqlQuery>
#include <QString>
#include <QStringList>

#include <optional>

/**
 * @brief Repository for the ticker list per ISIN (since v1.36.1).
 *
 * Works on the tables `share_tickers` and `share_ticker_searches`
 * (Database 1.6.0). Keyed by provider + ISIN, not by share: the ticker
 * search in "Aktie hinzufügen" runs before the share exists. See
 * ARCHITECTURE.md, "Ticker-Liste je ISIN (EODHD)".
 *
 * Never touches the `shares` table — taking over a ticker into a share is
 * always the user's decision and happens in the share dialogs.
 *
 * All methods operate on the shared Database::instance() connection.
 */
class ShareTickerRepository
{
public:
    ShareTickerRepository() = default;

    // ── Write ─────────────────────────────────────────────────────────────

    /**
     * @brief Store the result of one search for one ISIN.
     *
     * Replaces ALL tickers of (provider, isin) by @p tickers and writes the
     * search state (searched_at = @p searchedAt, result "ok" or "none",
     * needs_search = 0) in one transaction. An empty @p tickers list is a
     * valid result ("searched, nothing found").
     *
     * provider/isin/fetchedAt of the given tickers are ignored and replaced
     * by the parameters, so the caller cannot mix ISINs by mistake.
     *
     * @return true on success; on failure nothing is changed (rollback).
     */
    bool replaceForIsin(const QString& provider, const QString& isin,
                        const QList<ShareTicker>& tickers, const QDateTime& searchedAt);

    /**
     * @brief Mark an ISIN for a new search (symbol unknown at the provider).
     *
     * Creates the search state row if there is none yet. Keeps the stored
     * tickers — they are only replaced by the next search.
     */
    bool markNeedsSearch(const QString& provider, const QString& isin);

    /**
     * @brief Delete tickers and search state of ISINs no share uses any more.
     *
     * Rows of ISINs in @p keepIsins stay. Rows searched at or after
     * @p notBefore stay as well — a search from a cancelled "Aktie
     * hinzufügen" should survive until the dialog is opened again.
     *
     * @return Number of deleted ISINs, -1 on error.
     */
    int removeUnused(const QString& provider, const QStringList& keepIsins,
                     const QDateTime& notBefore);

    // ── Read ──────────────────────────────────────────────────────────────

    /// All tickers of (provider, isin), unsorted (sort with TickerCatalog::sorted()).
    QList<ShareTicker> findByIsin(const QString& provider, const QString& isin) const;

    /// Search state of (provider, isin); std::nullopt if never searched or marked.
    std::optional<TickerSearchState> searchState(const QString& provider,
                                                 const QString& isin) const;

    /// All search states of a provider, ordered by ISIN.
    QList<TickerSearchState> searchStates(const QString& provider) const;

    // ── Error handling ────────────────────────────────────────────────────

    /// Last SQL error, invalid if none occurred.
    QSqlError lastError() const { return m_lastError; }

private:
    ShareTicker       tickerFromQuery(const QSqlQuery& sqlQuery) const;
    TickerSearchState stateFromQuery(const QSqlQuery& sqlQuery) const;

    mutable QSqlError m_lastError; ///< Last SQL error, set on any failed operation
};
