// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QByteArray>
#include <QDate>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QString>

/**
 * @namespace ParserLib::JsonObjects::Eodhd
 * @brief Data structures for the EODHD REST API (eodhd.com), since Parser 1.1.0.
 *
 * Only the end-of-day history endpoint is used so far:
 * `https://eodhd.com/api/eod/{SYMBOL}?fmt=json&from=yyyy-MM-dd`
 *
 * The key is passed as query parameter `api_token` (see
 * ParsingValues::apiKeyQueryName()), not as header.
 *
 * Response shape (checked against real answers for a stock, an ETF and a
 * fund, 11.12.2026): a plain JSON array, oldest day first, one object per
 * trading day.
 * @code
 * [{"date":"2026-12-01","open":128.895,"high":130.055,"low":128.66,
 *   "close":129.975,"adjusted_close":129.975,"volume":739050}, ...]
 * @endcode
 *
 * Funds deliver one price per day: open = high = low = close, volume 0.
 *
 * On errors EODHD does not answer with an array (e.g. HTTP 401 with the
 * plain text body "Unauthenticated"), which HistoryData::fromJson() reports
 * via isValid() == false.
 */
namespace ParserLib::JsonObjects::Eodhd {

/**
 * @brief One trading day from the EODHD history endpoint.
 */
struct HistoryEntry
{
    QDate  date;          ///< Trading date ("yyyy-MM-dd" in the JSON, no time part)
    double open   = 0.0;  ///< Opening price
    double high   = 0.0;  ///< Day high
    double low    = 0.0;  ///< Day low
    double close  = 0.0;  ///< Closing price — NOT split-adjusted, see below
    double volume = 0.0;  ///< Traded volume (0 for funds)
};

/**
 * @brief EODHD end-of-day history — wraps the full JSON array.
 *
 * Uses the raw `close`, deliberately not `adjusted_close`: spm-qt keeps the
 * original prices and applies share splits itself (ShareSplitAdjuster, see
 * ARCHITECTURE.md "Beleg-Wahrheit"). An already adjusted price would apply
 * a split twice.
 */
struct HistoryData
{
    QList<HistoryEntry> entries; ///< Trading days, in the order delivered (oldest first)
    bool                valid = false; ///< true if the body was a JSON array

    /**
     * @brief True if the response was a JSON array.
     *
     * An EMPTY array is valid: it simply means "no trading days in the
     * requested range" (e.g. a refresh on a weekend). Only a body that is
     * not an array at all (error text, error object, garbage) is invalid.
     */
    bool isValid() const { return valid; }

    /**
     * @brief Deserialize from raw JSON response bytes.
     * @param data  Raw response body of the EODHD /api/eod endpoint
     * @return Parsed data; isValid() is false if the body is not a JSON array
     */
    static HistoryData fromJson(const QByteArray& data)
    {
        HistoryData result;
        const QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isArray())
            return result;

        result.valid = true;
        const QJsonArray days = doc.array();
        result.entries.reserve(days.size());
        for (const auto& value : days) {
            const QJsonObject day = value.toObject();
            HistoryEntry entry;
            entry.date   = QDate::fromString(day.value(QStringLiteral("date")).toString(),
                                             Qt::ISODate);
            entry.open   = day.value(QStringLiteral("open")).toDouble();
            entry.high   = day.value(QStringLiteral("high")).toDouble();
            entry.low    = day.value(QStringLiteral("low")).toDouble();
            entry.close  = day.value(QStringLiteral("close")).toDouble();
            entry.volume = day.value(QStringLiteral("volume")).toDouble();

            // A day without a readable date cannot be stored (the date is
            // part of the daily_values primary key) — skip it rather than
            // failing the whole response.
            if (entry.date.isValid())
                result.entries.append(entry);
        }
        return result;
    }
};

} // namespace ParserLib::JsonObjects::Eodhd
