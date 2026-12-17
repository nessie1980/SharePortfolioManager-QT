// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "EodhdExchangeListQuery.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>

namespace {

QString trQuery(const char* text)
{
    return QCoreApplication::translate("EodhdExchangeListQuery", text);
}

} // namespace

EodhdExchangeListQuery::EodhdExchangeListQuery(QObject* parent)
    : QObject(parent)
{
    init();
}

EodhdExchangeListQuery::EodhdExchangeListQuery(QNetworkAccessManager* networkManager,
                                               QObject* parent)
    : QObject(parent)
    , m_parser(networkManager)
{
    init();
}

void EodhdExchangeListQuery::init()
{
    connect(&m_parser, &ParserLib::Parser::parserUpdated,
            this, &EodhdExchangeListQuery::onParserUpdated);
}

QUrl EodhdExchangeListQuery::listUrl()
{
    return QUrl(QStringLiteral("https://eodhd.com/api/exchanges-list/?fmt=json"));
}

bool EodhdExchangeListQuery::start(const QString& apiKey)
{
    if (apiKey.trimmed().isEmpty() || m_running || m_parser.isBusy())
        return false;

    m_parser.setParsingValues(ParserLib::ParsingValues(
        listUrl(), apiKey.trimmed(), QStringLiteral("UTF-8"),
        ParserLib::ParsingType::EodhdExchangeList, QStringLiteral("api_token")));

    m_running = true;
    if (!m_parser.startParsing()) {
        if (m_running) {
            m_running = false;
            emit finished(false, 0, trQuery("Abfrage konnte nicht gestartet werden"));
        }
        return false;
    }
    return true;
}

void EodhdExchangeListQuery::onParserUpdated(const ParserLib::ParserInfoState& state)
{
    using EC = ParserLib::ParserErrorCode;
    if (!m_running)
        return;

    if (state.lastErrorCode == EC::Finished) {
        m_running = false;
        QList<ExchangeCatalog::Entry> entries;
        entries.reserve(state.exchanges.size());
        for (const ParserLib::ExchangeInfo& info : state.exchanges) {
            ExchangeCatalog::Entry entry;
            entry.code         = info.code;
            entry.name         = info.name;
            entry.operatingMic = info.operatingMic;
            entry.country      = info.country;
            entry.currency     = info.currency;
            entries.append(entry);
        }
        if (entries.isEmpty()) {
            emit finished(false, 0, trQuery("leere Liste"));
            return;
        }
        if (!ExchangeCatalog::instance().save(entries, QDateTime::currentDateTimeUtc())) {
            emit finished(false, 0, trQuery("Datei %1 konnte nicht geschrieben werden")
                                        .arg(ExchangeCatalog::instance().filePath()));
            return;
        }
        emit finished(true, entries.size(), QString());
        return;
    }

    if (state.lastErrorCode < EC::NoError) {
        m_running = false;
        QString reason;
        if (state.httpStatusCode == 401)
            reason = trQuery("API-Schlüssel ungültig oder abgelaufen (HTTP 401)");
        else if (state.httpStatusCode == 402 || state.httpStatusCode == 429)
            reason = trQuery("Kontingent für heute erschöpft (HTTP %1)").arg(state.httpStatusCode);
        else if (state.httpStatusCode > 0)
            reason = trQuery("HTTP %1").arg(state.httpStatusCode);
        else if (state.lastErrorCode == EC::JsonError)
            reason = trQuery("unerwartete Antwort");
        else
            reason = trQuery("Fehler %1").arg(static_cast<int>(state.lastErrorCode));
        qWarning() << "[EodhdExchangeListQuery]" << reason;
        emit finished(false, 0, reason);
    }
}

QString EodhdExchangeListQuery::describe(bool ok, int count, const QString& error)
{
    return ok ? trQuery("EODHD-Börsenliste geladen: %1 Börsen.").arg(count)
              : trQuery("EODHD-Börsenliste konnte nicht geladen werden: %1.").arg(error);
}
