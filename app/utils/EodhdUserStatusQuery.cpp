// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "EodhdUserStatusQuery.h"

#include <QDebug>

EodhdUserStatusQuery::EodhdUserStatusQuery(QObject* parent)
    : QObject(parent)
{
    connect(&m_parser, &ParserLib::Parser::parserUpdated,
            this, &EodhdUserStatusQuery::onParserUpdated);
}

EodhdUserStatusQuery::EodhdUserStatusQuery(QNetworkAccessManager* networkManager,
                                           QObject* parent)
    : QObject(parent)
    , m_parser(networkManager)
{
    connect(&m_parser, &ParserLib::Parser::parserUpdated,
            this, &EodhdUserStatusQuery::onParserUpdated);
}

QUrl EodhdUserStatusQuery::statusUrl()
{
    return QUrl(QStringLiteral("https://eodhd.com/api/user?fmt=json"));
}

bool EodhdUserStatusQuery::start(const QString& apiKey)
{
    if (apiKey.trimmed().isEmpty() || m_running || m_parser.isBusy())
        return false;

    m_parser.setParsingValues(ParserLib::ParsingValues(
        statusUrl(), apiKey.trimmed(), QStringLiteral("UTF-8"),
        ParserLib::ParsingType::EodhdUserStatus, QStringLiteral("api_token")));

    m_running = true;
    if (!m_parser.startParsing()) {
        // Der Parser meldet einen Startfehler bereits über parserUpdated();
        // onParserUpdated() hat m_running dann schon zurückgesetzt.
        if (m_running) {
            m_running = false;
            emit finished(false, {});
        }
        return false;
    }
    return true;
}

void EodhdUserStatusQuery::onParserUpdated(const ParserLib::ParserInfoState& state)
{
    using EC = ParserLib::ParserErrorCode;
    if (!m_running)
        return;

    if (state.lastErrorCode == EC::Finished) {
        m_running = false;
        emit finished(state.apiUserStatus.valid, state.apiUserStatus);
        return;
    }
    if (state.lastErrorCode < EC::NoError) {
        m_running = false;
        qWarning() << "[EodhdUserStatusQuery] Abfrage fehlgeschlagen, Code"
                   << static_cast<int>(state.lastErrorCode)
                   << "HTTP" << state.httpStatusCode;
        emit finished(false, {});
    }
}
