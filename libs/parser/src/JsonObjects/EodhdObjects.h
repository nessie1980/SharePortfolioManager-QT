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

#include "../DataTypes.h"

/**
 * @namespace ParserLib::JsonObjects::Eodhd
 * @brief Data structures for the EODHD REST API (eodhd.com), since Parser 1.1.0.
 *
 * Endpoints used:
 * - end-of-day history: `https://eodhd.com/api/eod/{SYMBOL}?fmt=json&from=yyyy-MM-dd`
 * - ticker search (since 1.2.0): `https://eodhd.com/api/search/{ISIN}?fmt=json`
 * - account counters (since 1.2.0): `https://eodhd.com/api/user?fmt=json`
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

/**
 * @brief Result of the EODHD search endpoint (since 1.2.0).
 *
 * Response shape (real answers for a stock, an ETF and a fund, 15.12.2026):
 * a JSON array, one object per listing.
 * @code
 * [{"Code":"EUNL","Exchange":"XETRA","Name":"iShares Core MSCI World ...",
 *   "Type":"ETF","Country":"Germany","Currency":"EUR","ISIN":"IE00B4L5Y983",
 *   "isPrimary":false,"previousClose":124.33,"previousCloseDate":"2026-12-15"}, ...]
 * @endcode
 *
 * Funds are listed on the virtual exchange "EUFUND" with the ISIN as code.
 * "Nothing found" is an empty array `[]` — valid, not an error.
 */
struct SearchData
{
    QList<TickerSearchHit> hits;   ///< Listings in the order delivered
    bool                   valid = false; ///< true if the body was a JSON array

    /// True if the response was a JSON array (an empty array is valid).
    bool isValid() const { return valid; }

    /**
     * @brief Deserialize from raw JSON response bytes.
     * @param data  Raw response body of the EODHD /api/search endpoint
     * @return Parsed data; isValid() is false if the body is not a JSON array
     */
    static SearchData fromJson(const QByteArray& data)
    {
        SearchData result;
        const QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isArray())
            return result;

        result.valid = true;
        const QJsonArray entries = doc.array();
        result.hits.reserve(entries.size());
        for (const auto& value : entries) {
            const QJsonObject entry = value.toObject();
            TickerSearchHit hit;
            hit.code      = entry.value(QStringLiteral("Code")).toString().trimmed();
            hit.exchange  = entry.value(QStringLiteral("Exchange")).toString().trimmed();
            hit.name      = entry.value(QStringLiteral("Name")).toString().trimmed();
            hit.type      = entry.value(QStringLiteral("Type")).toString().trimmed();
            hit.country   = entry.value(QStringLiteral("Country")).toString().trimmed();
            hit.currency  = entry.value(QStringLiteral("Currency")).toString().trimmed();
            hit.isin      = entry.value(QStringLiteral("ISIN")).toString().trimmed();
            hit.isPrimary = entry.value(QStringLiteral("isPrimary")).toBool();
            hit.previousClose = entry.value(QStringLiteral("previousClose")).toDouble();
            hit.previousCloseDate = QDate::fromString(
                entry.value(QStringLiteral("previousCloseDate")).toString(), Qt::ISODate);

            // Without code or exchange there is no usable symbol — skip the
            // entry rather than failing the whole answer.
            if (!hit.code.isEmpty() && !hit.exchange.isEmpty())
                result.hits.append(hit);
        }
        return result;
    }
};

/**
 * @brief Account counters of the EODHD user endpoint (since 1.2.0).
 *
 * Response shape (real answer, 15.12.2026; personal fields omitted here):
 * @code
 * {"name":"…","email":"…","subscriptionType":"free",
 *  "apiRequests":1,"apiRequestsDate":"2026-12-15",
 *  "dailyRateLimit":20,"extraLimit":100486, ...}
 * @endcode
 *
 * Only the counters are read; name and e-mail are ignored on purpose. The
 * call itself does not count against the quota.
 */
struct UserStatus
{
    /**
     * @brief Deserialize from raw JSON response bytes.
     * @param data  Raw response body of the EODHD /api/user endpoint
     * @return Counters; valid is false if the body is not an object with
     *         "dailyRateLimit" (e.g. the plain text "Unauthenticated")
     */
    static ApiUserStatus fromJson(const QByteArray& data)
    {
        ApiUserStatus status;
        const QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isObject())
            return status;
        const QJsonObject root = doc.object();
        if (!root.contains(QStringLiteral("dailyRateLimit")))
            return status;

        status.valid            = true;
        status.subscriptionType = root.value(QStringLiteral("subscriptionType")).toString();
        status.apiRequests      = root.value(QStringLiteral("apiRequests")).toInt();
        status.apiRequestsDate  = QDate::fromString(
            root.value(QStringLiteral("apiRequestsDate")).toString(), Qt::ISODate);
        status.dailyRateLimit   = root.value(QStringLiteral("dailyRateLimit")).toInt();
        status.extraLimit       = static_cast<qint64>(
            root.value(QStringLiteral("extraLimit")).toDouble());
        return status;
    }
};

/**
 * @brief Answer of /api/exchanges-list (since 1.3.0).
 *
 * A JSON array with one object per exchange: Name, Code, OperatingMIC,
 * Country, Currency, CountryISO2, CountryISO3. Entries without Code are
 * skipped. Anything other than an array (e.g. "Unauthenticated") is invalid.
 */
struct ExchangeList
{
    QList<ExchangeInfo> exchanges;     ///< In the order delivered
    bool                valid = false; ///< true if the body was a JSON array

    bool isValid() const { return valid; }

    static ExchangeList fromJson(const QByteArray& data)
    {
        ExchangeList result;
        const QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isArray())
            return result;
        result.valid = true;
        const QJsonArray array = doc.array();
        for (const QJsonValue& value : array) {
            const QJsonObject obj = value.toObject();
            ExchangeInfo info;
            info.code         = obj.value(QStringLiteral("Code")).toString().trimmed();
            info.name         = obj.value(QStringLiteral("Name")).toString().trimmed();
            info.operatingMic = obj.value(QStringLiteral("OperatingMIC")).toString().trimmed();
            info.country      = obj.value(QStringLiteral("Country")).toString().trimmed();
            info.currency     = obj.value(QStringLiteral("Currency")).toString().trimmed();
            if (!info.code.isEmpty())
                result.exchanges.append(info);
        }
        return result;
    }
};

/**
 * @brief True if an EODHD answer body says the symbol is unknown (since 1.2.0).
 *
 * Real answer of /api/eod for an unknown ticker (15.12.2026): the plain
 * text "Ticker Not Found.". Compared case-insensitively and without the
 * trailing dot, so a JSON variant {"message":"Ticker not found"} matches too.
 */
inline bool isTickerNotFoundText(const QString& text)
{
    return text.contains(QStringLiteral("ticker not found"), Qt::CaseInsensitive);
}

} // namespace ParserLib::JsonObjects::Eodhd
