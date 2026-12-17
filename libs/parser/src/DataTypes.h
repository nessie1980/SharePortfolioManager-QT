// MIT License
// Copyright (c) 2021 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QObject>
#include <QMap>
#include <QList>
#include <QString>
#include <QDate>
#include <QVariant>
#include <QRegularExpression>

/**
 * @namespace ParserLib
 * @brief Contains all classes and types for the Parser library.
 *
 * The Parser library provides asynchronous content retrieval and parsing.
 * It supports four parsing strategies:
 * - **Regex**: apply named regex rules to a text or downloaded URL content
 * - **OnVista JSON**: parse OnVista Finance API responses (real-time + history)
 * - **Yahoo JSON**: parse Yahoo Finance API responses (real-time + history)
 * - **EODHD JSON**: parse EODHD end-of-day history responses (since 1.1.0),
 *   ticker search by ISIN and account usage counters (since 1.2.0)
 *
 * ### Typical usage
 * @code
 * using namespace ParserLib;
 *
 * // Build a regex rule set
 * RegExList rules;
 * rules["Price"] = RegExElement{ R"((\d+[.,]\d+))", 0, false, {} };
 *
 * // Configure and start
 * Parser parser;
 * connect(&parser, &Parser::parserUpdated, this, &MyClass::onUpdate);
 * parser.setParsingValues(ParsingValues(url, "UTF-8", rules));
 * parser.startParsing();
 * @endcode
 */
namespace ParserLib {

/**
 * @brief Daily OHLCV (Open/High/Low/Close/Volume) values for one trading day.
 */
struct DailyValues
{
    QDate   date;                ///< Trading date
    double  openingPrice = 0.0; ///< Opening price
    double  closingPrice = 0.0; ///< Closing price
    double  top          = 0.0; ///< Day high
    double  bottom       = 0.0; ///< Day low
    double  volume       = 0.0; ///< Trading volume
};

/**
 * @brief A single named regex rule used by the Regex parsing strategy.
 *
 * Each RegExElement defines:
 * - The regex pattern to apply
 * - Which match index to use (-1 = all matches)
 * - Whether an empty result is acceptable
 * - Optional Qt regex pattern options (e.g. CaseInsensitiveOption)
 */
struct RegExElement
{
    QString regexExpression;    ///< Qt regular expression pattern
    int     regexFoundPosition = 0; ///< Match index to use; -1 collects all matches
    bool    resultEmpty        = false; ///< If true, no match is not treated as an error
    QList<QRegularExpression::PatternOption> regexOptions; ///< Pattern options
};

/**
 * @brief Named collection of regex rules.
 *
 * Key: result name (e.g. "Price", "Currency", "LastDate")
 * Value: the corresponding RegExElement
 */
using RegExList = QMap<QString, RegExElement>;

/**
 * @brief Specifies where the content to parse comes from.
 */
enum class LoadType {
    Web,    ///< Download content from a URL
    Text    ///< Use a directly provided text string
};

/**
 * @brief Specifies how the downloaded or given content is parsed.
 */
enum class ParsingType {
    Regex,                ///< Apply RegExList rules to the text content
    OnVistaRealTime,      ///< Deserialize OnVista real-time JSON response
    OnVistaHistoryData,   ///< Deserialize OnVista daily OHLCV JSON response
    YahooRealTime,        ///< Deserialize Yahoo Finance real-time JSON response
    YahooHistoryData,     ///< Deserialize Yahoo Finance daily OHLCV JSON response
    EodhdHistoryData,     ///< Deserialize EODHD /api/eod JSON array (since 1.1.0)
    EodhdSearch,          ///< Deserialize EODHD /api/search JSON array (since 1.2.0)
    EodhdUserStatus,      ///< Deserialize EODHD /api/user JSON object (since 1.2.0)
    EodhdExchangeList     ///< Deserialize EODHD /api/exchanges-list JSON array (since 1.3.0)
};

/**
 * @brief One hit of a ticker search by ISIN (since 1.2.0).
 *
 * Filled by ParsingType::EodhdSearch. One ISIN usually has several hits —
 * one per exchange, sometimes more than one per exchange with different
 * trading currencies (e.g. iShares Core MSCI World at LSE: IWDA in USD and
 * SWDA in GBX). Only the combination exchange + code identifies a hit.
 */
struct TickerSearchHit
{
    QString code;               ///< Ticker without exchange, e.g. "EUNL" (funds: the ISIN)
    QString exchange;           ///< Exchange code, e.g. "XETRA", "F", "US", "EUFUND"
    QString name;               ///< Name as delivered by the provider
    QString type;               ///< "Common Stock", "ETF", "FUND", ...
    QString country;            ///< Country of the exchange ("Unknown" for EUFUND)
    QString currency;           ///< Trading currency, e.g. "EUR", "USD", "GBX"
    QString isin;               ///< ISIN as delivered
    bool    isPrimary = false;  ///< Primary listing according to the provider
    double  previousClose = 0.0;  ///< Last close known to the search index
    QDate   previousCloseDate;    ///< Date of previousClose
};

/**
 * @brief One exchange of the provider's exchange list (since 1.3.0).
 *
 * Filled by ParsingType::EodhdExchangeList. Code is the exchange code used in
 * tickers ("XETRA", "F", "US", ...); Name is the provider's full English
 * name. Some codes bundle several venues (e.g. "US": NASDAQ, NYSE, OTC).
 */
struct ExchangeInfo
{
    QString code;           ///< Exchange code used in the APIs, e.g. "XETRA"
    QString name;           ///< Full name as delivered, e.g. "XETRA Stock Exchange"
    QString operatingMic;   ///< ISO 10383 operating MIC(s), comma-separated; may be empty
    QString country;        ///< Country, "Unknown" for virtual exchanges
    QString currency;       ///< Default trading currency
};

/**
 * @brief Usage counters of the API account (since 1.2.0).
 *
 * Filled by ParsingType::EodhdUserStatus. Deliberately only the counters —
 * name and e-mail of the account holder, which the provider also sends,
 * are not read at all.
 */
struct ApiUserStatus
{
    bool    valid = false;          ///< true if the answer contained the counters
    QString subscriptionType;       ///< e.g. "free"
    int     apiRequests    = 0;     ///< Calls used on apiRequestsDate
    QDate   apiRequestsDate;        ///< Day the counter refers to (provider time, GMT)
    int     dailyRateLimit = 0;     ///< Calls per day included in the plan
    qint64  extraLimit     = 0;     ///< Remaining purchased extra calls
};

/**
 * @brief Current lifecycle state of the parser.
 */
enum class ParserState {
    Idle,     ///< No operation running
    Started,  ///< Operation just started
    Loading,  ///< Downloading content
    Parsing   ///< Parsing content
};

/**
 * @brief Result and progress codes emitted with every parserUpdated() signal.
 *
 * Positive values indicate progress; zero means no error; negative values indicate errors.
 *
 * | Code | Value | Meaning |
 * |------|-------|---------|
 * | Finished | 8 | Parsing complete — results available |
 * | SearchFinished | 7 | Search phase complete |
 * | SearchRunning | 6 | Search in progress |
 * | SearchStarted | 5 | Search phase started |
 * | ContentLoadFinished | 4 | Download complete |
 * | ContentLoadStarted | 3 | Download started |
 * | Started | 2 | Operation started |
 * | Starting | 1 | Operation initializing |
 * | NoError | 0 | No error |
 * | StartFailed | -1 | Could not start |
 * | BusyFailed | -2 | Already running |
 * | InvalidWebSiteGiven | -3 | URL is empty or invalid |
 * | NoRegexListGiven | -4 | Regex mode but no rules provided |
 * | NoWebContentLoaded | -5 | Download returned empty content |
 * | ParsingFailed | -6 | A required regex had no match |
 * | CancelOperation | -7 | Cancelled by caller |
 * | NetworkError | -8 | Qt network error |
 * | FileError | -9 | File I/O error |
 * | JsonError | -10 | JSON deserialization error |
 * | UnknownError | -11 | Unexpected exception |
 */
enum class ParserErrorCode : int {
    Finished              =  8,
    SearchFinished        =  7,
    SearchRunning         =  6,
    SearchStarted         =  5,
    ContentLoadFinished   =  4,
    ContentLoadStarted    =  3,
    Started               =  2,
    Starting              =  1,
    NoError               =  0,
    StartFailed           = -1,
    BusyFailed            = -2,
    InvalidWebSiteGiven   = -3,
    NoRegexListGiven      = -4,
    NoWebContentLoaded    = -5,
    ParsingFailed         = -6,
    CancelOperation       = -7,
    NetworkError          = -8,
    FileError             = -9,
    JsonError             = -10,
    UnknownError          = -11
};

/**
 * @brief Complete snapshot of the parser state at a given point in time.
 *
 * A `ParserInfoState` is passed with every parserUpdated() signal emission.
 * When `lastErrorCode == ParserErrorCode::Finished`, the results are available in:
 * - `searchResult` — for Regex parsing
 * - `dailyValuesList` — for history parsing (OnVista / Yahoo)
 *
 * For real-time parsing (OnVista / Yahoo), results are also placed in `searchResult`
 * with keys: `"Currency"`, `"Price"`, `"PriceBefore"`, `"LastDate"`, `"LastTime"`.
 */
struct ParserInfoState
{
    QString                         webSite;                  ///< URL being processed
    QString                         userAgentIdentifier;      ///< HTTP User-Agent used
    ParserState                     state             = ParserState::Idle; ///< Current state
    int                             percentage        = 0;    ///< Overall progress (0–100)
    int                             percentageDownload = 0;   ///< Download progress (0–100)
    QByteArray                      webSiteContentAsByteArray; ///< Raw downloaded bytes
    QString                         webSiteContentAsString;   ///< Downloaded content as string
    ParserErrorCode                 lastErrorCode     = ParserErrorCode::NoError; ///< Last code
    RegExList                       regexList;                ///< Active regex rules
    QString                         lastRegexListKey;         ///< Last processed regex key
    QMap<QString, QList<QString>>   searchResult;             ///< Regex / real-time results
    QList<DailyValues>              dailyValuesList;          ///< History results
    QString                         exceptionMessage;         ///< Error message if any (API key masked)

    /**
     * @brief HTTP status code of the failed request, 0 if none was received.
     *
     * Set together with ParserErrorCode::NetworkError (since 1.1.0). Lets the
     * caller tell "API key invalid" (401), "not included in the plan"
     * (402/403) and "quota exhausted" (429) apart instead of showing Qt's
     * generic error text.
     */
    int                             httpStatusCode    = 0;

    /**
     * @brief Error text sent by the API provider in the response body.
     *
     * Extracted from common JSON shapes (`message`, `errorMessage`,
     * `error.message`) or taken as plain text (EODHD answers e.g. just
     * "Unauthenticated"). Shortened to 200 characters, API key masked.
     * Empty if the body carried no usable text (since 1.1.0).
     */
    QString                         providerMessage;

    /**
     * @brief Hits of a ticker search (ParsingType::EodhdSearch, since 1.2.0).
     *
     * Empty with lastErrorCode == Finished means "searched, nothing found"
     * (the provider answers with an empty JSON array) — not an error.
     */
    QList<TickerSearchHit>          tickerSearchHits;

    /// Account counters (ParsingType::EodhdUserStatus, since 1.2.0).
    ApiUserStatus                   apiUserStatus;

    /// Exchanges (ParsingType::EodhdExchangeList, since 1.3.0).
    QList<ExchangeInfo>             exchanges;

    /**
     * @brief The provider does not know the requested symbol (since 1.2.0).
     *
     * Set for ParsingType::EodhdHistoryData when the answer is HTTP 404 or
     * its body reads "Ticker Not Found." (real EODHD answer, 15.12.2026).
     * Lets the application mark the ISIN for a new ticker search instead of
     * only showing a generic error.
     */
    bool                            symbolNotFound    = false;
};

} // namespace ParserLib
