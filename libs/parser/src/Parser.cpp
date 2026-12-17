// MIT License
// Copyright (c) 2021 nessie1980 (nessie1980@gmx.de)
#include "Parser.h"
#include "JsonObjects/OnVistaObjects.h"
#include "JsonObjects/YahooObjects.h"
#include "JsonObjects/EodhdObjects.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QUrlQuery>
#include <QDateTime>
#include <QLocale>
#include <QDebug>

namespace ParserLib {

// ── Construction ──────────────────────────────────────────────────────────────
Parser::Parser(QObject* parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
{}

Parser::Parser(QNetworkAccessManager* networkManager, QObject* parent)
    : QObject(parent)
    , m_networkManager(networkManager)
{}

// ── Public API ────────────────────────────────────────────────────────────────
void Parser::setParsingValues(const ParsingValues& values)
{
    m_parsingValues = values;
}

bool Parser::startParsing()
{
    if (m_busy) {
        setState(ParserErrorCode::BusyFailed, 0);
        return false;
    }

    if (m_parsingValues.loadingType() == LoadType::Web && !m_parsingValues.isValid()) {
        setState(ParserErrorCode::InvalidWebSiteGiven, 0);
        return false;
    }

    if (m_parsingValues.parsingType() == ParsingType::Regex &&
        m_parsingValues.regexList().isEmpty()) {
        setState(ParserErrorCode::NoRegexListGiven, 0);
        return false;
    }

    m_busy      = true;
    m_cancelled = false;
    m_infoState = ParserInfoState{};
    m_infoState.webSite             = m_parsingValues.webSiteUrl().toString();
    m_infoState.userAgentIdentifier = m_userAgentIdentifier;

    setState(ParserErrorCode::Starting, 0);
    setState(ParserErrorCode::Started,  0);

    // ── Text mode: parse directly ─────────────────────────────────────────
    if (m_parsingValues.loadingType() == LoadType::Text) {
        doRegexParsing(m_parsingValues.parsingText());
        return true;
    }

    // ── Web mode: download first ──────────────────────────────────────────
    setState(ParserErrorCode::ContentLoadStarted, 5);

    // API key placement (since 1.1.0): as query parameter when the provider
    // expects it there (EODHD: "api_token"), otherwise as X-API-KEY header
    // like before. The key goes ONLY into the outgoing request — the stored
    // webSiteUrl() and m_infoState.webSite stay key-free.
    QUrl requestUrl = m_parsingValues.webSiteUrl();
    const QString apiKey          = m_parsingValues.apiKey();
    const QString apiKeyQueryName = m_parsingValues.apiKeyQueryName();
    if (!apiKey.isEmpty() && !apiKeyQueryName.isEmpty()) {
        QUrlQuery query(requestUrl);
        query.addQueryItem(apiKeyQueryName, apiKey);
        requestUrl.setQuery(query);
    }

    QNetworkRequest request(requestUrl);
    request.setHeader(QNetworkRequest::UserAgentHeader, m_userAgentIdentifier);

    if (!apiKey.isEmpty() && apiKeyQueryName.isEmpty())
        request.setRawHeader("X-API-KEY", apiKey.toUtf8());

    m_reply = m_networkManager->get(request);

    connect(m_reply, &QNetworkReply::downloadProgress,
            this, &Parser::onDownloadProgress);
    connect(m_reply, &QNetworkReply::finished,
            this, &Parser::onDownloadFinished);
    connect(m_reply, &QNetworkReply::errorOccurred,
            this, &Parser::onNetworkError);

    return true;
}

void Parser::cancelParsing()
{
    m_cancelled = true;
    if (m_reply && m_reply->isRunning())
        m_reply->abort();

    // NOTE (Bugfix 05.07.2026): m_busy must be reset BEFORE emitting the
    // state change. See the detailed explanation in finish() below — the
    // same reentrancy hazard applies here.
    m_busy = false;
    setState(ParserErrorCode::CancelOperation, 0);
}

// ── Network slots ─────────────────────────────────────────────────────────────
void Parser::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (bytesTotal > 0)
        m_infoState.percentageDownload =
            static_cast<int>((bytesReceived * 100) / bytesTotal);
    emit parserUpdated(m_infoState);
}

void Parser::onDownloadFinished()
{
    if (!m_reply) return;

    m_reply->deleteLater();

    if (m_cancelled) {
        m_busy = false;
        return;
    }

    if (m_reply->error() != QNetworkReply::NoError) {
        // Since 1.1.0 the error is evaluated HERE and not in onNetworkError():
        // finished() is guaranteed to come last, so the HTTP status and the
        // complete error body sent by the provider (e.g. EODHD's
        // "Unauthenticated") are available. errorOccurred() can fire before
        // the body has arrived.
        reportNetworkError();
        return;
    }

    const QByteArray rawData = m_reply->readAll();

    if (rawData.isEmpty()) {
        // Bugfix 05.07.2026: reset m_busy before emitting the error state —
        // see finish() for the full explanation of the reentrancy hazard.
        m_busy = false;
        setState(ParserErrorCode::NoWebContentLoaded, 0);
        return;
    }

    m_infoState.webSiteContentAsByteArray = rawData;
    m_infoState.webSiteContentAsString    =
        QString::fromUtf8(rawData); // encoding handling can be extended

    setState(ParserErrorCode::ContentLoadFinished, 10);

    // ── Dispatch to correct parser ────────────────────────────────────────
    switch (m_parsingValues.parsingType()) {
    case ParsingType::Regex:
        doRegexParsing(m_infoState.webSiteContentAsString);
        break;
    case ParsingType::OnVistaRealTime:
        doOnVistaRealTimeParsing(rawData);
        break;
    case ParsingType::OnVistaHistoryData:
        doOnVistaHistoryParsing(rawData);
        break;
    case ParsingType::YahooRealTime:
        doYahooRealTimeParsing(rawData);
        break;
    case ParsingType::YahooHistoryData:
        doYahooHistoryParsing(rawData);
        break;
    case ParsingType::EodhdHistoryData:
        doEodhdHistoryParsing(rawData);
        break;
    case ParsingType::EodhdSearch:
        doEodhdSearchParsing(rawData);
        break;
    case ParsingType::EodhdUserStatus:
        doEodhdUserStatusParsing(rawData);
        break;
    case ParsingType::EodhdExchangeList:
        doEodhdExchangeListParsing(rawData);
        break;
    }
}

void Parser::onNetworkError(QNetworkReply::NetworkError /*error*/)
{
    // Since 1.1.0 only logged here — the error state itself is emitted from
    // onDownloadFinished() -> reportNetworkError(), see there. Qt's error
    // text contains the full request URL, so the API key is masked.
    if (!m_reply) return;
    qWarning() << "[Parser] Network error:" << maskApiKey(m_reply->errorString());
}

void Parser::reportNetworkError()
{
    const QVariant status = m_reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    m_infoState.httpStatusCode  = status.isValid() ? status.toInt() : 0;
    m_infoState.providerMessage = maskApiKey(extractProviderMessage(m_reply->readAll()));

    // Since 1.2.0: an unknown symbol is worth its own flag — the application
    // marks the ISIN for a new ticker search (EODHD answers HTTP 404 with the
    // text "Ticker Not Found.").
    if (m_parsingValues.parsingType() == ParsingType::EodhdHistoryData
        && (m_infoState.httpStatusCode == 404
            || JsonObjects::Eodhd::isTickerNotFoundText(m_infoState.providerMessage))) {
        m_infoState.symbolNotFound = true;
    }

    // Bugfix 05.07.2026: reset m_busy before emitting the error state —
    // see finish() for the full explanation of the reentrancy hazard.
    m_busy = false;
    setState(ParserErrorCode::NetworkError, 0, maskApiKey(m_reply->errorString()));
}

QString Parser::maskApiKey(const QString& text) const
{
    const QString apiKey = m_parsingValues.apiKey();
    if (apiKey.isEmpty())
        return text;
    // Qt may show the key raw or percent-encoded inside the URL — mask both.
    QString masked = text;
    masked.replace(apiKey, QStringLiteral("***"));
    const QString encoded = QString::fromLatin1(QUrl::toPercentEncoding(apiKey));
    if (encoded != apiKey)
        masked.replace(encoded, QStringLiteral("***"));
    return masked;
}

QString Parser::extractProviderMessage(const QByteArray& body)
{
    const QByteArray trimmed = body.trimmed();
    if (trimmed.isEmpty())
        return {};

    QString message;
    const QJsonDocument doc = QJsonDocument::fromJson(trimmed);
    if (doc.isObject()) {
        // Common shapes: {"message": ...} (EODHD/general),
        // {"errorMessage": ...} (OnVista), {"error": {"message": ...}}
        // (marketstack and others), {"error": "..."}.
        const QJsonObject root = doc.object();
        const QJsonValue error = root.value(QStringLiteral("error"));
        if (root.value(QStringLiteral("message")).isString())
            message = root.value(QStringLiteral("message")).toString();
        else if (root.value(QStringLiteral("errorMessage")).isString())
            message = root.value(QStringLiteral("errorMessage")).toString();
        else if (error.isObject() && error.toObject().value(QStringLiteral("message")).isString())
            message = error.toObject().value(QStringLiteral("message")).toString();
        else if (error.isString())
            message = error.toString();
    } else if (doc.isNull() && !trimmed.startsWith('<')) {
        // Plain text body, e.g. EODHD's "Unauthenticated". An HTML error page
        // ("<html>...") is not shown — it would only clutter the status line.
        message = QString::fromUtf8(trimmed);
    }

    message = message.simplified();
    constexpr int kMaxLength = 200;
    if (message.size() > kMaxLength)
        message = message.left(kMaxLength) + QStringLiteral("...");
    return message;
}

// ── Regex parsing ─────────────────────────────────────────────────────────────
void Parser::doRegexParsing(const QString& text)
{
    setState(ParserErrorCode::SearchStarted, 15);

    const auto& rules       = m_parsingValues.regexList();
    const int   stepSize    = rules.isEmpty() ? 0 : (100 - 15) / rules.size();
    int         progressPercent = 15;

    for (auto it = rules.cbegin(); it != rules.cend(); ++it) {
        if (m_cancelled) {
            // Bugfix 05.07.2026: reset m_busy before emitting — see finish().
            m_busy = false;
            setState(ParserErrorCode::CancelOperation, 0);
            return;
        }

        const QString&    key     = it.key();
        const RegExElement& element = it.value();

        m_infoState.lastRegexListKey = key;

        // Build QRegularExpression options
        QRegularExpression::PatternOptions opts = QRegularExpression::NoPatternOption;
        for (auto opt : element.regexOptions)
            opts |= opt;

        QRegularExpression regularExpression(element.regexExpression, opts);
        if (!regularExpression.isValid()) {
            qWarning() << "[Parser] Invalid regex for key:" << key << regularExpression.errorString();
            if (!element.resultEmpty) {
                // Bugfix 05.07.2026: reset m_busy before emitting — see finish().
                m_busy = false;
                setState(ParserErrorCode::ParsingFailed, 0);
                return;
            }
            continue;
        }

        QList<QString> results;

        if (element.regexFoundPosition >= 0) {
            // Specific match index
            auto matchIt = regularExpression.globalMatch(text);
            int  currentMatchIndex = 0;
            while (matchIt.hasNext()) {
                auto match = matchIt.next();
                if (currentMatchIndex == element.regexFoundPosition) {
                    // Collect first non-empty capture group
                    for (int captureIndex = 1; captureIndex <= match.lastCapturedIndex(); ++captureIndex) {
                        if (!match.captured(captureIndex).isEmpty()) {
                            results.append(match.captured(captureIndex));
                            break;
                        }
                    }
                    break;
                }
                ++currentMatchIndex;
            }
        } else {
            // All matches
            auto matchIt = regularExpression.globalMatch(text);
            while (matchIt.hasNext()) {
                auto match = matchIt.next();
                for (int captureIndex = 1; captureIndex <= match.lastCapturedIndex(); ++captureIndex) {
                    if (!match.captured(captureIndex).isEmpty())
                        results.append(match.captured(captureIndex));
                }
            }
        }

        if (results.isEmpty() && !element.resultEmpty) {
            // Bugfix 05.07.2026: reset m_busy before emitting — see finish().
            m_busy = false;
            setState(ParserErrorCode::ParsingFailed, 0);
            return;
        }

        m_infoState.searchResult.insert(key, results);

        progressPercent += stepSize;
        if (progressPercent < 100)
            setState(ParserErrorCode::SearchRunning, progressPercent);
    }

    finish(ParserErrorCode::Finished);
}

// ── OnVista JSON ──────────────────────────────────────────────────────────────
void Parser::doOnVistaRealTimeParsing(const QByteArray& data)
{
    const auto realTimeData = JsonObjects::OnVista::RealTimeData::fromJson(data);

    m_infoState.searchResult["Currency"]    = { realTimeData.isoCurrency };
    m_infoState.searchResult["Price"]       = { QString::number(static_cast<double>(realTimeData.price), 'f', 4) };
    m_infoState.searchResult["PriceBefore"] = { QString::number(static_cast<double>(realTimeData.previousLast), 'f', 4) };

    const QDateTime dateTime = QDateTime::fromSecsSinceEpoch(realTimeData.datetimePrice.utcTimeStamp);
    m_infoState.searchResult["LastDate"] = { QLocale().toString(dateTime.date(), QLocale::ShortFormat) };
    m_infoState.searchResult["LastTime"] = { QLocale().toString(dateTime.time(), QLocale::ShortFormat) };

    finish();
}

// ── OnVista History ───────────────────────────────────────────────────────────
void Parser::doOnVistaHistoryParsing(const QByteArray& data)
{
    const auto historyData = JsonObjects::OnVista::HistoryData::fromJson(data);

    if (historyData.isEmpty() || !historyData.isValid()) {
        // Bugfix 05.07.2026: reset m_busy before emitting — see finish().
        m_busy = false;
        setState(ParserErrorCode::NoWebContentLoaded, 0);
        return;
    }

    m_infoState.dailyValuesList.clear();
    const double progressStep = (100.0 - 10.0) / historyData.datetimeLast.size();
    double       progressPercent = 10.0;

    for (int dayIndex = 0; dayIndex < historyData.datetimeLast.size(); ++dayIndex) {
        DailyValues dailyValues;
        dailyValues.date         = QDateTime::fromSecsSinceEpoch(historyData.datetimeLast[dayIndex]).date();
        dailyValues.openingPrice = qRound(static_cast<double>(historyData.first[dayIndex]) * 100.0) / 100.0;
        dailyValues.closingPrice = qRound(static_cast<double>(historyData.last[dayIndex])  * 100.0) / 100.0;
        dailyValues.top          = qRound(static_cast<double>(historyData.high[dayIndex])  * 100.0) / 100.0;
        dailyValues.bottom       = qRound(static_cast<double>(historyData.low[dayIndex])   * 100.0) / 100.0;
        dailyValues.volume       = qRound(static_cast<double>(historyData.volume[dayIndex])* 100.0) / 100.0;
        m_infoState.dailyValuesList.append(dailyValues);

        progressPercent += progressStep;
        if (progressPercent < 100)
            setState(ParserErrorCode::SearchRunning, static_cast<int>(progressPercent));
    }

    finish();
}

// ── Yahoo RealTime ────────────────────────────────────────────────────────────
void Parser::doYahooRealTimeParsing(const QByteArray& data)
{
    const auto realTimeData = JsonObjects::Yahoo::RealTimeData::fromJson(data);

    if (!realTimeData.isValid()) {
        // Bugfix 05.07.2026: reset m_busy before emitting — see finish().
        m_busy = false;
        setState(ParserErrorCode::ParsingFailed, 0);
        return;
    }

    const auto& realTimeDataElement = realTimeData.results.first();
    m_infoState.searchResult["Currency"]    = { realTimeDataElement.currency };
    m_infoState.searchResult["Price"]       = { QString::number(realTimeDataElement.regularMarketPrice, 'f', 4) };
    m_infoState.searchResult["PriceBefore"] = { QString::number(realTimeDataElement.regularMarketPreviousClose, 'f', 4) };

    const QDateTime dateTime = QDateTime::fromSecsSinceEpoch(realTimeDataElement.regularMarketTime);
    m_infoState.searchResult["LastDate"] = { QLocale().toString(dateTime.date(), QLocale::ShortFormat) };
    m_infoState.searchResult["LastTime"] = { QLocale().toString(dateTime.time(), QLocale::ShortFormat) };

    finish();
}

// ── Yahoo History ─────────────────────────────────────────────────────────────
void Parser::doYahooHistoryParsing(const QByteArray& data)
{
    const auto historyData = JsonObjects::Yahoo::HistoryData::fromJson(data);

    if (!historyData.isValid()) {
        // Bugfix 05.07.2026: reset m_busy before emitting — see finish().
        m_busy = false;
        setState(ParserErrorCode::NoWebContentLoaded, 0);
        return;
    }

    const auto& result = historyData.results.first();
    const auto& quote  = result.quotes.first();

    m_infoState.dailyValuesList.clear();
    const double progressStep = (100.0 - 10.0) / result.timestamps.size();
    double       progressPercent = 10.0;

    for (int dayIndex = 0; dayIndex < result.timestamps.size(); ++dayIndex) {
        DailyValues dailyValues;
        dailyValues.date         = QDateTime::fromSecsSinceEpoch(result.timestamps[dayIndex]).date();
        dailyValues.openingPrice = qRound(quote.open[dayIndex]  * 100.0) / 100.0;
        dailyValues.closingPrice = qRound(quote.close[dayIndex] * 100.0) / 100.0;
        dailyValues.top          = qRound(quote.high[dayIndex]  * 100.0) / 100.0;
        dailyValues.bottom       = qRound(quote.low[dayIndex]   * 100.0) / 100.0;
        dailyValues.volume       = static_cast<double>(quote.volume[dayIndex]);
        m_infoState.dailyValuesList.append(dailyValues);

        progressPercent += progressStep;
        if (progressPercent < 100)
            setState(ParserErrorCode::SearchRunning, static_cast<int>(progressPercent));
    }

    finish();
}

// ── EODHD History (since 1.1.0) ──────────────────────────────────────────────
void Parser::doEodhdHistoryParsing(const QByteArray& data)
{
    const auto historyData = JsonObjects::Eodhd::HistoryData::fromJson(data);

    if (!historyData.isValid()) {
        // Not a JSON array — e.g. an error object delivered with HTTP 200.
        // Bugfix 05.07.2026: reset m_busy before emitting — see finish().
        m_infoState.providerMessage = maskApiKey(extractProviderMessage(data));
        // Since 1.2.0: "Ticker Not Found." delivered with HTTP 200.
        m_infoState.symbolNotFound =
            JsonObjects::Eodhd::isTickerNotFoundText(m_infoState.providerMessage);
        m_busy = false;
        setState(ParserErrorCode::JsonError, 0);
        return;
    }

    // An empty array is a valid answer ("no trading days in the requested
    // range", e.g. a refresh on a weekend) and finishes with an empty
    // dailyValuesList — the caller then reports "no new entries".
    m_infoState.dailyValuesList.clear();
    const int    dayCount        = static_cast<int>(historyData.entries.size());
    const double progressStep    = dayCount > 0 ? (100.0 - 10.0) / dayCount : 0.0;
    double       progressPercent = 10.0;
    int          lastReported    = -1;
    m_infoState.dailyValuesList.reserve(dayCount);

    for (const auto& entry : historyData.entries) {
        appendDailyValues(entry.date, entry.open, entry.high,
                          entry.low, entry.close, entry.volume);

        // Report progress only when the percentage changes: the first
        // EODHD request with maximum history can cover several thousand
        // trading days — one signal per day would be needlessly many
        // (at most ~90 emissions instead of ~7,500 for 30 years).
        progressPercent += progressStep;
        const int percent = static_cast<int>(progressPercent);
        if (percent < 100 && percent != lastReported) {
            lastReported = percent;
            setState(ParserErrorCode::SearchRunning, percent);
        }
    }

    finish();
}

// ── EODHD Search (since 1.2.0) ───────────────────────────────────────────────
void Parser::doEodhdSearchParsing(const QByteArray& data)
{
    const auto searchData = JsonObjects::Eodhd::SearchData::fromJson(data);

    if (!searchData.isValid()) {
        // Not a JSON array — error text or error object with HTTP 200.
        // Reset m_busy before emitting — see finish().
        m_infoState.providerMessage = maskApiKey(extractProviderMessage(data));
        m_busy = false;
        setState(ParserErrorCode::JsonError, 0);
        return;
    }

    // An empty array means "nothing found" and finishes normally with an
    // empty tickerSearchHits list.
    m_infoState.tickerSearchHits = searchData.hits;
    finish();
}

// ── EODHD User status (since 1.2.0) ──────────────────────────────────────────
void Parser::doEodhdUserStatusParsing(const QByteArray& data)
{
    const ApiUserStatus status = JsonObjects::Eodhd::UserStatus::fromJson(data);

    if (!status.valid) {
        // Reset m_busy before emitting — see finish().
        m_infoState.providerMessage = maskApiKey(extractProviderMessage(data));
        m_busy = false;
        setState(ParserErrorCode::JsonError, 0);
        return;
    }

    m_infoState.apiUserStatus = status;
    finish();
}

void Parser::doEodhdExchangeListParsing(const QByteArray& data)
{
    const auto list = JsonObjects::Eodhd::ExchangeList::fromJson(data);

    if (!list.isValid()) {
        // Reset m_busy before emitting — see finish().
        m_infoState.providerMessage = maskApiKey(extractProviderMessage(data));
        m_busy = false;
        setState(ParserErrorCode::JsonError, 0);
        return;
    }

    m_infoState.exchanges = list.exchanges;
    finish();
}

// ── Helpers ───────────────────────────────────────────────────────────────────
void Parser::appendDailyValues(const QDate& date, double open, double high,
                               double low, double close, double volume)
{
    // Same rounding as the OnVista/Yahoo history parsers (2 decimals for
    // prices) so that all sources store comparable values.
    DailyValues dailyValues;
    dailyValues.date         = date;
    dailyValues.openingPrice = qRound(open  * 100.0) / 100.0;
    dailyValues.closingPrice = qRound(close * 100.0) / 100.0;
    dailyValues.top          = qRound(high  * 100.0) / 100.0;
    dailyValues.bottom       = qRound(low   * 100.0) / 100.0;
    dailyValues.volume       = volume;
    m_infoState.dailyValuesList.append(dailyValues);
}

void Parser::setState(ParserErrorCode code, int percentage, const QString& exception)
{
    m_infoState.lastErrorCode = code;
    m_infoState.percentage    = percentage;
    if (!exception.isEmpty())
        m_infoState.exceptionMessage = exception;
    emit parserUpdated(m_infoState);
}

void Parser::finish(ParserErrorCode code)
{
    // Bugfix 05.07.2026 ("Alle aktualisieren" / Tageswerte-Fehler -2 BusyFailed):
    //
    // m_busy MUST be reset to false BEFORE the Finished state is emitted, not
    // after. setState() -> emit parserUpdated(...) is a synchronous, direct
    // call for same-thread slots (which MainWindow's connections are). That
    // means MainWindow::onDailyValuesUpdated()/onMarketValuesUpdated() runs
    // *inside* this very call stack.
    //
    // During "Alle aktualisieren", if the just-finished share had no
    // outstanding sibling parser (e.g. ShareUpdateType::DailyValues only, so
    // m_marketDone was already true), MainWindow chains directly into
    // onRefreshShareFinished() -> startRefreshForShare() for the NEXT share,
    // which calls this same Parser instance's startParsing() again — all
    // still within this finish() call. If m_busy were still true at that
    // point (as it was before this fix), startParsing() would reject the
    // call with BusyFailed (-2), exactly as observed for "Tageswerte: Fehler
    // beim Abruf ... (-2)" right after a fast-finishing previous share.
    //
    // Resetting m_busy first makes the object correctly report "not busy" to
    // any reentrant caller invoked from within the signal emission below.
    m_busy = false;
    setState(ParserErrorCode::SearchFinished, 100);
    setState(code, 100);
}

} // namespace ParserLib
