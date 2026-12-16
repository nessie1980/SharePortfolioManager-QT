// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "TickerListUpdater.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QTime>
#include <QTimeZone>
#include <QUrl>

namespace {

QString trUpdater(const char* text)
{
    return QCoreApplication::translate("TickerListUpdater", text);
}

ShareTicker toTicker(const ParserLib::TickerSearchHit& hit)
{
    ShareTicker ticker;
    ticker.exchange          = hit.exchange;
    ticker.code              = hit.code;
    ticker.name              = hit.name;
    ticker.type              = hit.type;
    ticker.currency          = hit.currency;
    ticker.isPrimary         = hit.isPrimary;
    ticker.previousClose     = hit.previousClose;
    ticker.previousCloseDate = hit.previousCloseDate;
    return ticker;
}

} // namespace

TickerListUpdater::TickerListUpdater(QObject* parent)
    : QObject(parent)
{
    init();
}

TickerListUpdater::TickerListUpdater(QNetworkAccessManager* networkManager, QObject* parent)
    : QObject(parent)
    , m_parser(networkManager)
{
    init();
}

void TickerListUpdater::init()
{
    connect(&m_parser, &ParserLib::Parser::parserUpdated,
            this, &TickerListUpdater::onParserUpdated);
}

QUrl TickerListUpdater::searchUrl(const QString& isin)
{
    // Die ISIN besteht nur aus Großbuchstaben und Ziffern (IsinValidator);
    // trotzdem als Pfadteil kodieren, falls ein Altbestand Sonderzeichen hat.
    return QUrl(QStringLiteral("https://eodhd.com/api/search/%1?fmt=json")
                    .arg(QString::fromLatin1(QUrl::toPercentEncoding(isin.trimmed()))));
}

bool TickerListUpdater::start(const QStringList& isins, const QString& apiKey)
{
    if (m_running || apiKey.trimmed().isEmpty())
        return false;

    QStringList queue;
    for (const QString& isin : isins) {
        const QString trimmed = isin.trimmed();
        if (!trimmed.isEmpty() && !queue.contains(trimmed))
            queue.append(trimmed);
    }
    if (queue.isEmpty())
        return false;

    m_queue           = queue;
    m_apiKey          = apiKey.trimmed();
    m_result          = Result();
    m_result.total    = queue.size();
    m_running         = true;
    m_cancelRequested = false;
    startNext();
    return true;
}

void TickerListUpdater::cancel()
{
    if (m_running)
        m_cancelRequested = true;
}

void TickerListUpdater::startNext()
{
    if (m_cancelRequested) {
        stop(StopReason::Cancelled);
        return;
    }
    if (m_queue.isEmpty()) {
        stop(StopReason::Completed);
        return;
    }

    m_currentIsin = m_queue.takeFirst();
    emit progress(m_result.done, m_result.total, m_currentIsin);

    m_parser.setParsingValues(ParserLib::ParsingValues(
        searchUrl(m_currentIsin), m_apiKey, QStringLiteral("UTF-8"),
        ParserLib::ParsingType::EodhdSearch, QStringLiteral("api_token")));

    // Ein Startfehler kommt synchron über parserUpdated() und beendet den
    // Lauf dort; der Rückgabewert braucht hier nicht ausgewertet zu werden.
    m_parser.startParsing();
}

void TickerListUpdater::onParserUpdated(const ParserLib::ParserInfoState& state)
{
    using EC = ParserLib::ParserErrorCode;
    if (!m_running)
        return;

    if (state.lastErrorCode == EC::Finished) {
        QList<ShareTicker> tickers;
        tickers.reserve(state.tickerSearchHits.size());
        for (const ParserLib::TickerSearchHit& hit : state.tickerSearchHits)
            tickers.append(toTicker(hit));

        const QDateTime now = QDateTime::currentDateTimeUtc();
        if (!m_repository.replaceForIsin(QString::fromLatin1(kProvider), m_currentIsin,
                                         tickers, now)) {
            m_result.failedIsin = m_currentIsin;
            stop(StopReason::Error,
                 trUpdater("Speichern fehlgeschlagen: %1")
                     .arg(m_repository.lastError().text()));
            return;
        }

        ++m_result.done;
        if (tickers.isEmpty())
            ++m_result.none;
        else
            ++m_result.found;
        emit isinSearched(m_currentIsin, tickers.size());

        // Nicht aus dem Signal-Handler heraus direkt weiter, sondern über die
        // Ereignisschleife: Der Parser ist zwar schon wieder frei (Bugfix
        // 05.07.2026), aber so bleibt der Stapel flach, auch bei vielen ISINs.
        QMetaObject::invokeMethod(this, &TickerListUpdater::startNext, Qt::QueuedConnection);
        return;
    }

    if (state.lastErrorCode < EC::NoError) {
        m_result.failedIsin = m_currentIsin;
        const int status = state.httpStatusCode;
        if (status == 402 || status == 429) {
            stop(StopReason::QuotaExhausted);
            return;
        }

        QString reason;
        if (status == 401)
            reason = trUpdater("API-Schlüssel ungültig oder abgelaufen (HTTP 401)");
        else if (status > 0)
            reason = trUpdater("HTTP %1").arg(status);
        else if (state.lastErrorCode == EC::JsonError)
            reason = trUpdater("unerwartete Antwort");
        else if (!state.exceptionMessage.isEmpty())
            reason = state.exceptionMessage;   // vom Parser schon ohne Schlüssel
        else
            reason = trUpdater("Fehler %1").arg(static_cast<int>(state.lastErrorCode));

        if (!state.providerMessage.isEmpty())
            reason += trUpdater(" — Anbieter: %1").arg(state.providerMessage);
        stop(StopReason::Error, reason);
    }
}

void TickerListUpdater::stop(StopReason reason, const QString& errorText)
{
    m_running         = false;
    m_cancelRequested = false;
    m_queue.clear();
    m_result.reason    = reason;
    m_result.errorText = errorText;
    if (reason == StopReason::Error)
        qWarning() << "[TickerListUpdater] Lauf abgebrochen bei" << m_result.failedIsin
                   << ":" << errorText;
    emit finished(m_result);
}

QString TickerListUpdater::describe(const Result& result)
{
    const QString counts =
        trUpdater("%1 von %2 aktualisiert (%3 mit Treffern, %4 ohne)")
            .arg(result.done).arg(result.total).arg(result.found).arg(result.none);

    switch (result.reason) {
    case StopReason::Completed:
        return trUpdater("Ticker-Liste: %1.").arg(counts);
    case StopReason::Cancelled:
        return trUpdater("Ticker-Liste: abgebrochen, %1, %2 offen.")
            .arg(counts).arg(result.open());
    case StopReason::QuotaExhausted:
    {
        // EODHD setzt den Tageszähler um Mitternacht GMT zurück; in
        // Ortszeit genannt (Winter 01:00, Sommer 02:00 Uhr).
        const QDateTime resetUtc(QDateTime::currentDateTimeUtc().date().addDays(1),
                                 QTime(0, 0), QTimeZone::utc());
        return trUpdater("Ticker-Liste: Kontingent für heute erschöpft. %1, %2 offen. "
                         "Ab %3 Uhr (Mitternacht GMT) erneut möglich; der nächste Lauf "
                         "macht bei den offenen ISINs weiter.")
            .arg(counts).arg(result.open())
            .arg(resetUtc.toLocalTime().toString(QStringLiteral("HH:mm")));
    }
    case StopReason::Error:
        return trUpdater("Ticker-Liste: Lauf bei %1 abgebrochen — %2. %3, %4 offen.")
            .arg(result.failedIsin, result.errorText, counts)
            .arg(result.open());
    }
    return counts;
}
