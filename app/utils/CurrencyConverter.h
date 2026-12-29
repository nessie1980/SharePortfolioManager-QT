// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/DailyValuesObject.h"

#include <QCoreApplication>
#include <QDate>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

/**
 * @brief Converts prices in a foreign currency to EUR (since v1.41.3).
 *
 * Header-only, stateless, without database or network — like IsinValidator
 * and NumberParser. The caller fetches the exchange rates (FxRateRepository,
 * EODHD) and passes them in; this class only decides which rate applies to
 * which day and does the arithmetic. See ARCHITECTURE.md, "Tageswerte in
 * Fremdwährung".
 *
 * ### Rates
 *
 * A rate is the number of units of the base currency per 1 EUR, the
 * direction EODHD delivers for `EURUSD.FOREX` (about 1.07 USD). Hence
 * `EUR = amount × factor / rate`.
 *
 * ### Sub-units
 *
 * Some exchanges quote in the sub-unit of a currency, the London Stock
 * Exchange in pence for example. There is no exchange rate for pence, only
 * for the pound, so the amount is first brought to the base currency with a
 * fixed factor (100 pence are 1 pound by definition):
 *
 * | Delivered | Base | Factor |
 * | --- | --- | --- |
 * | GBX, GBp | GBP | 0.01 |
 * | ZAc | ZAR | 0.01 |
 * | ILA | ILS | 0.01 |
 *
 * Case matters only for "GBp" (Yahoo's spelling of pence) versus "GBP".
 * Any other code of three letters is taken as an ISO currency with factor
 * 1. Everything else is unknown and leads to an error, never to an
 * unconverted value.
 *
 * ### Days without a rate
 *
 * Each daily value needs the rate of its own day. If that is missing, the
 * newest rate of the kLookbackDays days before is used and the result is
 * marked provisional (DailyValuesObject::isProvisional()); it is recomputed
 * once the exact rate is there (recomputed()). Without any rate in that
 * window nothing is converted (Nessie's decision 26.12.2026).
 */
class CurrencyConverter
{
public:
    /// How many calendar days before a trading day a missing rate may be taken from.
    static constexpr int kLookbackDays = 5;

    /// Base currency and factor of a delivered currency code.
    struct Unit
    {
        QString baseCurrency;  ///< Currency of the exchange rate (GBP for GBX); empty = unknown code
        double  factor = 1.0;  ///< Delivered amount × factor = amount in baseCurrency

        bool isValid() const { return !baseCurrency.isEmpty(); }
    };

    /// The rate found for a day.
    struct RateLookup
    {
        QDate  rateDate;    ///< Day of the rate used; invalid = none found
        double rate = 0.0;  ///< Units of the base currency per 1 EUR

        bool isFound() const { return rateDate.isValid() && rate > 0.0; }
    };

    /// Result of convertDailyValues().
    struct Result
    {
        QList<DailyValuesObject> values;            ///< Converted values; empty unless ok()
        QList<QDate>             missingRateDates;  ///< Trading days without a usable rate
        QString                  errorText;         ///< Empty if ok()

        bool ok() const { return errorText.isEmpty(); }
    };

    // ── Currency codes ────────────────────────────────────────────────────

    /// True for EUR and for an empty code (= EUR, nothing to convert).
    static bool isEuro(const QString& currency)
    {
        const QString code = currency.trimmed();
        return code.isEmpty() || code.compare(QStringLiteral("EUR"), Qt::CaseInsensitive) == 0;
    }

    /// Base currency and factor of @p currency; invalid Unit if the code is unknown.
    static Unit unitOf(const QString& currency)
    {
        const QString code = currency.trimmed();

        // "GBp" before the case-insensitive checks: "GBP" is the pound.
        if (code == QStringLiteral("GBp") || code.compare(QStringLiteral("GBX"), Qt::CaseInsensitive) == 0)
            return { QStringLiteral("GBP"), 0.01 };
        if (code.compare(QStringLiteral("ZAc"), Qt::CaseInsensitive) == 0)
            return { QStringLiteral("ZAR"), 0.01 };
        if (code.compare(QStringLiteral("ILA"), Qt::CaseInsensitive) == 0)
            return { QStringLiteral("ILS"), 0.01 };

        if (code.size() != 3)
            return {};
        for (const QChar ch : code) {
            const bool letter = (ch >= QLatin1Char('A') && ch <= QLatin1Char('Z'))
                             || (ch >= QLatin1Char('a') && ch <= QLatin1Char('z'));
            if (!letter)
                return {};
        }
        return { code.toUpper(), 1.0 };
    }

    // ── Rates ─────────────────────────────────────────────────────────────

    /**
     * @brief Rate for @p day: the day itself, else the newest of up to
     *        @p lookbackDays calendar days before.
     *
     * Rates that are not positive are ignored. A result with a rate date
     * before @p day is a provisional one.
     */
    static RateLookup rateFor(const QMap<QDate, double>& rates, const QDate& day,
                              int lookbackDays = kLookbackDays)
    {
        if (!day.isValid())
            return {};
        for (int back = 0; back <= lookbackDays; ++back) {
            const QDate candidate = day.addDays(-back);
            const auto it = rates.constFind(candidate);
            if (it != rates.constEnd() && it.value() > 0.0)
                return { candidate, it.value() };
        }
        return {};
    }

    /// First day whose rate may be needed for daily values starting at @p firstDay.
    static QDate rateRangeStart(const QDate& firstDay)
    {
        return firstDay.isValid() ? firstDay.addDays(-kLookbackDays) : QDate();
    }

    /// @p amount in the delivered currency of @p unit, converted to EUR with @p rate.
    static double toEuro(double amount, const Unit& unit, double rate)
    {
        return rate > 0.0 ? amount * unit.factor / rate : 0.0;
    }

    // ── Daily values ──────────────────────────────────────────────────────

    /**
     * @brief Convert daily values delivered in @p currency to EUR.
     *
     * Opening, closing, high and low are converted with the closing rate of
     * the day (an approximation for opening/high/low, good enough for a
     * portfolio); the volume stays as it is. Each converted value carries
     * @p currency (as delivered, e.g. "GBX") and the day of the rate used.
     *
     * - EUR or empty code: the values are returned unchanged, marked as not
     *   converted.
     * - Unknown code: error, no values.
     * - Any trading day without a rate in the window: error, no values at
     *   all — the caller stores nothing for this share (all or nothing, so
     *   a gap never mixes EUR and foreign values).
     *
     * @param delivered  Daily values as the source delivered them.
     * @param currency   Currency of the source (ShareObject::dailyValuesCurrency()).
     * @param rates      Rates of the base currency per day (see unitOf()).
     */
    static Result convertDailyValues(const QList<DailyValuesObject>& delivered,
                                     const QString& currency,
                                     const QMap<QDate, double>& rates)
    {
        Result result;

        if (isEuro(currency)) {
            result.values.reserve(delivered.size());
            for (const DailyValuesObject& value : delivered) {
                DailyValuesObject unchanged = value;
                unchanged.clearFxConversion();
                result.values.append(unchanged);
            }
            return result;
        }

        const Unit unit = unitOf(currency);
        if (!unit.isValid()) {
            result.errorText = QCoreApplication::translate("CurrencyConverter",
                "Unbekannte Währung \"%1\" – die Tageswerte können nicht in EUR "
                "umgerechnet werden.").arg(currency.trimmed());
            return result;
        }

        const QString code = currency.trimmed();
        QList<DailyValuesObject> converted;
        converted.reserve(delivered.size());

        for (const DailyValuesObject& value : delivered) {
            const RateLookup lookup = rateFor(rates, value.date());
            if (!lookup.isFound()) {
                result.missingRateDates.append(value.date());
                continue;
            }
            DailyValuesObject euro = value;
            euro.setValues(toEuro(value.openingPrice(), unit, lookup.rate),
                           toEuro(value.closingPrice(), unit, lookup.rate),
                           toEuro(value.top(),          unit, lookup.rate),
                           toEuro(value.bottom(),       unit, lookup.rate),
                           value.volume());
            euro.setFxConversion(code, lookup.rateDate);
            converted.append(euro);
        }

        if (!result.missingRateDates.isEmpty()) {
            result.errorText = missingRatesText(unit.baseCurrency, result.missingRateDates);
            return result;
        }

        result.values = converted;
        return result;
    }

    /**
     * @brief A provisional value recomputed with the exact rate of its day.
     *
     * Works on the stored EUR value: original = EUR × old rate / factor,
     * new EUR = original × factor / new rate, so the factor cancels out.
     *
     * @param provisional  Stored value (isProvisional()).
     * @param oldRate      Rate of provisional.fxRateDate() used so far.
     * @param exactRate    Rate of provisional.date().
     * @return The value with new prices and fxRateDate() == date(); the
     *         unchanged value if one of the rates is not positive.
     */
    static DailyValuesObject recomputed(const DailyValuesObject& provisional,
                                        double oldRate, double exactRate)
    {
        if (!(oldRate > 0.0) || !(exactRate > 0.0))
            return provisional;

        const double ratio = oldRate / exactRate;
        DailyValuesObject exact = provisional;
        exact.setValues(provisional.openingPrice() * ratio,
                        provisional.closingPrice() * ratio,
                        provisional.top()          * ratio,
                        provisional.bottom()       * ratio,
                        provisional.volume());
        exact.setFxConversion(provisional.fxCurrency(), provisional.date());
        return exact;
    }

    /// Error text for trading days without a rate; names at most five days.
    static QString missingRatesText(const QString& baseCurrency, const QList<QDate>& days)
    {
        constexpr int kMaxListed = 5;
        QStringList listed;
        for (int i = 0; i < days.size() && i < kMaxListed; ++i)
            listed << days.at(i).toString(QStringLiteral("dd.MM.yyyy"));
        if (days.size() > kMaxListed)
            listed << QStringLiteral("…");

        return QCoreApplication::translate("CurrencyConverter",
            "Für %1 Tag(e) fehlt ein Devisenkurs EUR/%2 (auch %3 Tage davor): %4. "
            "Es wurde nichts gespeichert.")
            .arg(QString::number(days.size()), baseCurrency,
                 QString::number(kLookbackDays), listed.join(QStringLiteral(", ")));
    }
};
