// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "ShareTickerRepository.h"
#include "../core/Database.h"

#include <QDebug>
#include <QSet>
#include <QSqlDatabase>
#include <QVariant>

#include <initializer_list>
#include <utility>

namespace {

// Timestamps are stored as UTC ISO text ("2026-12-16T18:42:00.000Z") so
// that they compare correctly and do not depend on the local time zone.
QString toDbTime(const QDateTime& when)
{
    return when.isValid() ? when.toUTC().toString(Qt::ISODateWithMs) : QString();
}

QDateTime fromDbTime(const QVariant& value)
{
    const QString text = value.toString();
    if (text.isEmpty())
        return {};
    QDateTime when = QDateTime::fromString(text, Qt::ISODateWithMs);
    if (!when.isValid())
        when = QDateTime::fromString(text, Qt::ISODate);
    return when;
}

const QString kResultFound = QStringLiteral("ok");
const QString kResultNone  = QStringLiteral("none");

} // namespace

// ── Helpers ───────────────────────────────────────────────────────────────────

ShareTicker ShareTickerRepository::tickerFromQuery(const QSqlQuery& sqlQuery) const
{
    ShareTicker ticker;
    ticker.provider          = sqlQuery.value("provider").toString();
    ticker.isin              = sqlQuery.value("isin").toString();
    ticker.exchange          = sqlQuery.value("exchange").toString();
    ticker.code              = sqlQuery.value("code").toString();
    ticker.name              = sqlQuery.value("name").toString();
    ticker.type              = sqlQuery.value("type").toString();
    ticker.currency          = sqlQuery.value("currency").toString();
    ticker.isPrimary         = sqlQuery.value("is_primary").toBool();
    ticker.previousClose     = sqlQuery.value("previous_close").toDouble();
    ticker.previousCloseDate = QDate::fromString(sqlQuery.value("previous_close_date").toString(),
                                                 Qt::ISODate);
    ticker.fetchedAt         = fromDbTime(sqlQuery.value("fetched_at"));
    return ticker;
}

TickerSearchState ShareTickerRepository::stateFromQuery(const QSqlQuery& sqlQuery) const
{
    TickerSearchState state;
    state.provider    = sqlQuery.value("provider").toString();
    state.isin        = sqlQuery.value("isin").toString();
    state.searchedAt  = fromDbTime(sqlQuery.value("searched_at"));
    state.result      = sqlQuery.value("result").toString() == kResultFound
                            ? TickerSearchState::Result::Found
                            : TickerSearchState::Result::None;
    state.needsSearch = sqlQuery.value("needs_search").toBool();
    return state;
}

// ── Write ─────────────────────────────────────────────────────────────────────

bool ShareTickerRepository::replaceForIsin(const QString& provider, const QString& isin,
                                           const QList<ShareTicker>& tickers,
                                           const QDateTime& searchedAt)
{
    Database& db = Database::instance();
    // Only commit/rollback what this method opened itself — a caller may
    // already run a transaction.
    const bool ownTransaction = db.beginTransaction();

    auto fail = [&](const QSqlQuery& sqlQuery, const char* step) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[ShareTickerRepository] replaceForIsin" << step << "failed:"
                   << m_lastError.text();
        if (ownTransaction)
            db.rollbackTransaction();
        return false;
    };

    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("DELETE FROM share_tickers WHERE provider = :p AND isin = :i");
    sqlQuery.bindValue(":p", provider);
    sqlQuery.bindValue(":i", isin);
    if (!sqlQuery.exec())
        return fail(sqlQuery, "delete");

    const QString fetchedAt = toDbTime(searchedAt);
    for (const ShareTicker& ticker : tickers) {
        // INSERT OR IGNORE: should the provider ever deliver the same
        // listing twice, the first one wins instead of failing the search.
        sqlQuery.prepare(R"(
            INSERT OR IGNORE INTO share_tickers
                (provider, isin, exchange, code, name, type, currency, is_primary,
                 previous_close, previous_close_date, fetched_at)
            VALUES
                (:provider, :isin, :exchange, :code, :name, :type, :currency, :is_primary,
                 :previous_close, :previous_close_date, :fetched_at)
        )");
        sqlQuery.bindValue(":provider",            provider);
        sqlQuery.bindValue(":isin",                isin);
        sqlQuery.bindValue(":exchange",            ticker.exchange);
        sqlQuery.bindValue(":code",                ticker.code);
        sqlQuery.bindValue(":name",                ticker.name);
        sqlQuery.bindValue(":type",                ticker.type);
        sqlQuery.bindValue(":currency",            ticker.currency);
        sqlQuery.bindValue(":is_primary",          ticker.isPrimary ? 1 : 0);
        sqlQuery.bindValue(":previous_close",      ticker.previousClose);
        sqlQuery.bindValue(":previous_close_date", ticker.previousCloseDate.isValid()
                                                       ? ticker.previousCloseDate.toString(Qt::ISODate)
                                                       : QString());
        sqlQuery.bindValue(":fetched_at",          fetchedAt);
        if (!sqlQuery.exec())
            return fail(sqlQuery, "insert");
    }

    sqlQuery.prepare(R"(
        INSERT OR REPLACE INTO share_ticker_searches
            (provider, isin, searched_at, result, needs_search)
        VALUES
            (:p, :i, :searched_at, :result, 0)
    )");
    sqlQuery.bindValue(":p",           provider);
    sqlQuery.bindValue(":i",           isin);
    sqlQuery.bindValue(":searched_at", fetchedAt);
    sqlQuery.bindValue(":result",      tickers.isEmpty() ? kResultNone : kResultFound);
    if (!sqlQuery.exec())
        return fail(sqlQuery, "state");

    if (ownTransaction && !db.commitTransaction()) {
        m_lastError = QSqlDatabase::database("spm_main").lastError();
        qWarning() << "[ShareTickerRepository] replaceForIsin commit failed:"
                   << m_lastError.text();
        db.rollbackTransaction();
        return false;
    }
    return true;
}

bool ShareTickerRepository::markNeedsSearch(const QString& provider, const QString& isin)
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    // Keep searched_at/result of an existing row; create one if missing.
    sqlQuery.prepare(R"(
        INSERT INTO share_ticker_searches (provider, isin, needs_search)
        VALUES (:p, :i, 1)
        ON CONFLICT(provider, isin) DO UPDATE SET needs_search = 1
    )");
    sqlQuery.bindValue(":p", provider);
    sqlQuery.bindValue(":i", isin);
    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[ShareTickerRepository] markNeedsSearch failed:" << m_lastError.text();
        return false;
    }
    return true;
}

int ShareTickerRepository::removeUnused(const QString& provider, const QStringList& keepIsins,
                                        const QDateTime& notBefore)
{
    // Newest timestamp per ISIN across both tables (a row marked via
    // markNeedsSearch() without a search has no searched_at).
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare(R"(
        SELECT isin, MAX(t) AS latest FROM (
            SELECT isin, searched_at AS t FROM share_ticker_searches WHERE provider = :p1
            UNION ALL
            SELECT isin, fetched_at  AS t FROM share_tickers         WHERE provider = :p2
        ) GROUP BY isin
    )");
    sqlQuery.bindValue(":p1", provider);
    sqlQuery.bindValue(":p2", provider);
    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[ShareTickerRepository] removeUnused select failed:" << m_lastError.text();
        return -1;
    }

    const QSet<QString> keep(keepIsins.cbegin(), keepIsins.cend());
    QStringList toDelete;
    while (sqlQuery.next()) {
        const QString isin = sqlQuery.value("isin").toString();
        if (keep.contains(isin))
            continue;
        const QDateTime latest = fromDbTime(sqlQuery.value("latest"));
        if (latest.isValid() && notBefore.isValid() && latest >= notBefore)
            continue;
        toDelete.append(isin);
    }

    for (const QString& isin : std::as_const(toDelete)) {
        for (const char* table : { "share_tickers", "share_ticker_searches" }) {
            QSqlQuery del(QSqlDatabase::database("spm_main"));
            del.prepare(QStringLiteral("DELETE FROM %1 WHERE provider = :p AND isin = :i")
                            .arg(QLatin1String(table)));
            del.bindValue(":p", provider);
            del.bindValue(":i", isin);
            if (!del.exec()) {
                m_lastError = del.lastError();
                qWarning() << "[ShareTickerRepository] removeUnused delete failed:"
                           << m_lastError.text();
                return -1;
            }
        }
    }
    return static_cast<int>(toDelete.size());
}

// ── Read ──────────────────────────────────────────────────────────────────────

QList<ShareTicker> ShareTickerRepository::findByIsin(const QString& provider,
                                                     const QString& isin) const
{
    QList<ShareTicker> result;
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("SELECT * FROM share_tickers WHERE provider = :p AND isin = :i ORDER BY id");
    sqlQuery.bindValue(":p", provider);
    sqlQuery.bindValue(":i", isin);
    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[ShareTickerRepository] findByIsin failed:" << m_lastError.text();
        return result;
    }
    while (sqlQuery.next())
        result.append(tickerFromQuery(sqlQuery));
    return result;
}

std::optional<TickerSearchState> ShareTickerRepository::searchState(const QString& provider,
                                                                    const QString& isin) const
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("SELECT * FROM share_ticker_searches WHERE provider = :p AND isin = :i");
    sqlQuery.bindValue(":p", provider);
    sqlQuery.bindValue(":i", isin);
    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[ShareTickerRepository] searchState failed:" << m_lastError.text();
        return std::nullopt;
    }
    if (!sqlQuery.next())
        return std::nullopt;
    return stateFromQuery(sqlQuery);
}

QList<TickerSearchState> ShareTickerRepository::searchStates(const QString& provider) const
{
    QList<TickerSearchState> result;
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("SELECT * FROM share_ticker_searches WHERE provider = :p ORDER BY isin");
    sqlQuery.bindValue(":p", provider);
    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[ShareTickerRepository] searchStates failed:" << m_lastError.text();
        return result;
    }
    while (sqlQuery.next())
        result.append(stateFromQuery(sqlQuery));
    return result;
}
