// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "FxRateRepository.h"
#include "../core/Database.h"

#include <QDebug>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>

// ── Write ─────────────────────────────────────────────────────────────────────

int FxRateRepository::upsertRates(const QString& provider, const QString& currency,
                                  const QMap<QDate, double>& rates)
{
    Database& db = Database::instance();
    // Only commit/rollback what this method opened itself — a caller may
    // already run a transaction.
    const bool ownTransaction = db.beginTransaction();

    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare(R"(
        INSERT OR REPLACE INTO fx_rates (provider, currency, date, rate)
        VALUES (:provider, :currency, :date, :rate)
    )");

    int stored = 0;
    for (auto it = rates.constBegin(); it != rates.constEnd(); ++it) {
        if (!it.key().isValid() || !(it.value() > 0.0))
            continue;

        sqlQuery.bindValue(":provider", provider);
        sqlQuery.bindValue(":currency", currency);
        sqlQuery.bindValue(":date",     it.key().toString(Qt::ISODate));
        sqlQuery.bindValue(":rate",     it.value());
        if (!sqlQuery.exec()) {
            m_lastError = sqlQuery.lastError();
            qWarning() << "[FxRateRepository] upsertRates failed:" << m_lastError.text();
            if (ownTransaction)
                db.rollbackTransaction();
            return -1;
        }
        ++stored;
    }

    if (ownTransaction && !db.commitTransaction()) {
        m_lastError = db.lastError();
        qWarning() << "[FxRateRepository] upsertRates commit failed:" << m_lastError.text();
        db.rollbackTransaction();
        return -1;
    }
    return stored;
}

// ── Read ──────────────────────────────────────────────────────────────────────

QMap<QDate, double> FxRateRepository::ratesInRange(const QString& provider,
                                                   const QString& currency,
                                                   const QDate& from,
                                                   const QDate& to) const
{
    QMap<QDate, double> result;
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    // ISO dates compare correctly as text.
    sqlQuery.prepare(R"(
        SELECT date, rate FROM fx_rates
        WHERE provider = :provider AND currency = :currency
          AND date BETWEEN :from AND :to
        ORDER BY date ASC
    )");
    sqlQuery.bindValue(":provider", provider);
    sqlQuery.bindValue(":currency", currency);
    sqlQuery.bindValue(":from",     from.toString(Qt::ISODate));
    sqlQuery.bindValue(":to",       to.toString(Qt::ISODate));

    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[FxRateRepository] ratesInRange failed:" << m_lastError.text();
        return result;
    }
    while (sqlQuery.next()) {
        const QDate date = QDate::fromString(sqlQuery.value(0).toString(), Qt::ISODate);
        if (date.isValid())
            result.insert(date, sqlQuery.value(1).toDouble());
    }
    return result;
}

std::optional<double> FxRateRepository::rateOn(const QString& provider,
                                               const QString& currency,
                                               const QDate& date) const
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare(R"(
        SELECT rate FROM fx_rates
        WHERE provider = :provider AND currency = :currency AND date = :date
        LIMIT 1
    )");
    sqlQuery.bindValue(":provider", provider);
    sqlQuery.bindValue(":currency", currency);
    sqlQuery.bindValue(":date",     date.toString(Qt::ISODate));

    if (!sqlQuery.exec() || !sqlQuery.next()) {
        m_lastError = sqlQuery.lastError();
        return std::nullopt;
    }
    return sqlQuery.value(0).toDouble();
}

std::optional<FxRate> FxRateRepository::latestRate(const QString& provider,
                                                   const QString& currency) const
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare(R"(
        SELECT date, rate FROM fx_rates
        WHERE provider = :provider AND currency = :currency
        ORDER BY date DESC
        LIMIT 1
    )");
    sqlQuery.bindValue(":provider", provider);
    sqlQuery.bindValue(":currency", currency);

    if (!sqlQuery.exec() || !sqlQuery.next()) {
        m_lastError = sqlQuery.lastError();
        return std::nullopt;
    }
    FxRate fxRate;
    fxRate.date = QDate::fromString(sqlQuery.value(0).toString(), Qt::ISODate);
    fxRate.rate = sqlQuery.value(1).toDouble();
    return fxRate;
}

QDate FxRateRepository::earliestDate(const QString& provider, const QString& currency) const
{
    return boundaryDate(provider, currency, "MIN");
}

QDate FxRateRepository::latestDate(const QString& provider, const QString& currency) const
{
    return boundaryDate(provider, currency, "MAX");
}

// ── Helpers ───────────────────────────────────────────────────────────────────

QDate FxRateRepository::boundaryDate(const QString& provider, const QString& currency,
                                     const char* aggregate) const
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare(QStringLiteral("SELECT %1(date) FROM fx_rates "
                                    "WHERE provider = :provider AND currency = :currency")
                         .arg(QString::fromLatin1(aggregate)));
    sqlQuery.bindValue(":provider", provider);
    sqlQuery.bindValue(":currency", currency);

    if (!sqlQuery.exec() || !sqlQuery.next() || sqlQuery.value(0).isNull()) {
        m_lastError = sqlQuery.lastError();
        return QDate{};
    }
    return QDate::fromString(sqlQuery.value(0).toString(), Qt::ISODate);
}
