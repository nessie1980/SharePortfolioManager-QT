// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QDate>
#include <QMap>
#include <QSqlError>
#include <QString>

#include <optional>

/**
 * @brief One stored exchange rate (since v1.41.3, Database 1.7.0).
 */
struct FxRate
{
    QDate  date;        ///< Trading day of the rate
    double rate = 0.0;  ///< Units of the currency per 1 EUR (e.g. 1.07 USD)
};

/**
 * @brief Repository for the exchange rates in `fx_rates` (since v1.41.3).
 *
 * Holds the daily closing rates used to convert daily values in a foreign
 * currency to EUR, one rate per provider, currency and day. A rate is the
 * number of units of `currency` per 1 EUR — the direction EODHD delivers
 * for `EURUSD.FOREX` (about 1.07 USD). The currency is always the base
 * currency (GBP, never the sub-unit GBX, see CurrencyConverter).
 *
 * Rates are never deleted: `daily_values.fx_rate_date` refers to them, and
 * without the rate a converted daily value could no longer be traced back.
 * See ARCHITECTURE.md, "Tageswerte in Fremdwährung".
 *
 * All methods operate on the shared Database::instance() connection.
 *
 * ### Typical usage
 * @code
 * FxRateRepository repo;
 * repo.upsertRates(FxRateRepository::providerEodhd(), "USD", parsedRates);
 * const auto rates = repo.ratesInRange(FxRateRepository::providerEodhd(), "USD", from, to);
 * @endcode
 */
class FxRateRepository
{
public:
    /// Provider name stored in `fx_rates.provider` for EODHD rates.
    static QString providerEodhd() { return QStringLiteral("EODHD"); }

    FxRateRepository() = default;

    // ── Write ─────────────────────────────────────────────────────────────

    /**
     * @brief Store rates of one currency, replacing rates of the same days.
     *
     * Runs in one transaction (unless the caller already has one). Rates
     * that are not positive or have an invalid date are skipped — they
     * cannot be used for a conversion, and the table refuses them anyway.
     *
     * @param provider  Provider name, e.g. providerEodhd().
     * @param currency  Base currency (e.g. "USD", "GBP").
     * @param rates     Rate per day.
     * @return Number of stored rates, -1 on error (nothing changed then).
     */
    int upsertRates(const QString& provider, const QString& currency,
                    const QMap<QDate, double>& rates);

    // ── Read ──────────────────────────────────────────────────────────────

    /**
     * @brief All rates of a currency between @p from and @p to (inclusive).
     * @return Rate per day; empty if there are none or on error.
     */
    QMap<QDate, double> ratesInRange(const QString& provider, const QString& currency,
                                     const QDate& from, const QDate& to) const;

    /// Rate of exactly @p date; std::nullopt if there is none.
    std::optional<double> rateOn(const QString& provider, const QString& currency,
                                 const QDate& date) const;

    /// Newest stored rate of a currency; std::nullopt if there is none.
    std::optional<FxRate> latestRate(const QString& provider, const QString& currency) const;

    /// Oldest stored day of a currency; invalid if there is none.
    QDate earliestDate(const QString& provider, const QString& currency) const;

    /// Newest stored day of a currency; invalid if there is none.
    QDate latestDate(const QString& provider, const QString& currency) const;

    // ── Error handling ────────────────────────────────────────────────────

    /// Last SQL error, invalid if none occurred.
    QSqlError lastError() const { return m_lastError; }

private:
    QDate boundaryDate(const QString& provider, const QString& currency,
                       const char* aggregate) const;

    mutable QSqlError m_lastError; ///< Last SQL error, set on any failed operation
};
