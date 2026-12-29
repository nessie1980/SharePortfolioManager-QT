// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "FxRateQuery.h"
#include "../../libs/parser/src/JsonObjects/EodhdObjects.h"

#include <QDebug>

FxRateQuery::FxRateQuery(QObject* parent)
    : QObject(parent)
{
    connect(&m_parser, &ParserLib::Parser::parserUpdated,
            this, &FxRateQuery::onParserUpdated);
}

FxRateQuery::FxRateQuery(QNetworkAccessManager* networkManager, QObject* parent)
    : QObject(parent)
    , m_parser(networkManager)
{
    connect(&m_parser, &ParserLib::Parser::parserUpdated,
            this, &FxRateQuery::onParserUpdated);
}

bool FxRateQuery::start(const QUrl& url, const QString& apiKey,
                        const QString& apiKeyQueryName, const QString& baseCurrency)
{
    if (apiKey.trimmed().isEmpty() || !url.isValid() || m_running || m_parser.isBusy())
        return false;

    m_parser.setParsingValues(ParserLib::ParsingValues(
        url, apiKey.trimmed(), QStringLiteral("UTF-8"),
        ParserLib::ParsingType::EodhdHistoryData, apiKeyQueryName));

    m_baseCurrency = baseCurrency;
    m_running      = true;
    if (!m_parser.startParsing() && m_running) {
        // Startfehler, den der Parser nicht schon über parserUpdated()
        // gemeldet hat: trotzdem genau ein finished().
        m_running = false;
        ParserLib::ParserInfoState state;
        state.lastErrorCode = ParserLib::ParserErrorCode::StartFailed;
        emit finished(false, m_baseCurrency, {}, state);
    }
    return true;
}

void FxRateQuery::onParserUpdated(const ParserLib::ParserInfoState& state)
{
    using EC = ParserLib::ParserErrorCode;
    if (!m_running)
        return;

    if (state.lastErrorCode == EC::Finished) {
        m_running = false;
        // Die Kurse aus der Rohantwort, nicht aus state.dailyValuesList: der
        // Parser rundet Tageswerte auf zwei Nachkommastellen (gewollt für
        // Aktienkurse), ein Devisenkurs wie 1,08576 würde dadurch zu 1,09.
        const auto history = ParserLib::JsonObjects::Eodhd::HistoryData::fromJson(
            state.webSiteContentAsByteArray);
        QMap<QDate, double> rates;
        for (const auto& entry : history.entries) {
            if (entry.date.isValid() && entry.close > 0.0)
                rates.insert(entry.date, entry.close);
        }
        emit finished(history.isValid(), m_baseCurrency, rates, state);
        return;
    }
    if (state.lastErrorCode < EC::NoError) {
        m_running = false;
        qWarning() << "[FxRateQuery] Abfrage EUR/" << m_baseCurrency
                   << "fehlgeschlagen, Code" << static_cast<int>(state.lastErrorCode)
                   << "HTTP" << state.httpStatusCode;
        emit finished(false, m_baseCurrency, {}, state);
    }
}
