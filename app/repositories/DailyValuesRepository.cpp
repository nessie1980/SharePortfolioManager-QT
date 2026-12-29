// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "DailyValuesRepository.h"
#include "../core/Database.h"

#include <QSqlQuery>
#include <QVariant>
#include <QDebug>

#include <cmath>

namespace {

// Absolute tolerance for OHLCV double comparison. Values come from different
// upstream sources (OnVista/Yahoo, re-parsed on every refresh) and can carry
// up to 5 decimal places, i.e. real differences as small as 0.00001 must be
// detected. The tolerance is set well below that (several orders of
// magnitude smaller) so it only absorbs genuine floating-point
// representation noise, never an actual change in the underlying data.
constexpr double kValueEpsilon = 1e-9;

bool valuesEqual(const DailyValuesObject& a, const DailyValuesObject& b)
{
    return std::abs(a.openingPrice() - b.openingPrice()) < kValueEpsilon
        && std::abs(a.closingPrice() - b.closingPrice()) < kValueEpsilon
        && std::abs(a.top()          - b.top())          < kValueEpsilon
        && std::abs(a.bottom()       - b.bottom())       < kValueEpsilon
        && std::abs(a.volume()       - b.volume())       < kValueEpsilon
        // A changed conversion is a change, even with identical prices
        // (e.g. a provisional row recomputed to the same rounded value).
        && a.fxCurrency() == b.fxCurrency()
        && a.fxRateDate() == b.fxRateDate();
}

// NULL for "not converted" instead of an empty string, so that SQL
// (fx_currency IS NULL) and the rows written before Database 1.7.0 agree.
QVariant nullIfEmpty(const QString& text)
{
    return text.isEmpty() ? QVariant() : QVariant(text);
}

QVariant nullIfInvalid(const QDate& date)
{
    return date.isValid() ? QVariant(date.toString(Qt::ISODate)) : QVariant();
}

} // namespace

// ── Helpers ───────────────────────────────────────────────────────────────────

DailyValuesObject DailyValuesRepository::fromQuery(const QSqlQuery& sqlQuery) const
{
    DailyValuesObject dailyValues(
        sqlQuery.value("share_guid").toString(),
        QDate::fromString(sqlQuery.value("date").toString(), Qt::ISODate),
        sqlQuery.value("opening").toDouble(),
        sqlQuery.value("closing").toDouble(),
        sqlQuery.value("top").toDouble(),
        sqlQuery.value("bottom").toDouble(),
        sqlQuery.value("volume").toDouble()
    );
    // NULL (rows before Database 1.7.0, EUR sources) reads as "not converted".
    const QString fxCurrency = sqlQuery.value("fx_currency").toString();
    if (!fxCurrency.isEmpty())
        dailyValues.setFxConversion(
            fxCurrency,
            QDate::fromString(sqlQuery.value("fx_rate_date").toString(), Qt::ISODate));
    return dailyValues;
}

// ── Create / Update ───────────────────────────────────────────────────────────

bool DailyValuesRepository::upsert(const DailyValuesObject& dailyValues)
{
    // INSERT OR REPLACE handles both insert and update for the composite PK (share_guid, date).
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare(R"(
        INSERT OR REPLACE INTO daily_values
            (share_guid, date, opening, closing, top, bottom, volume,
             fx_currency, fx_rate_date)
        VALUES
            (:share_guid, :date, :opening, :closing, :top, :bottom, :volume,
             :fx_currency, :fx_rate_date)
    )");

    sqlQuery.bindValue(":share_guid", dailyValues.shareGuid());
    sqlQuery.bindValue(":date",       dailyValues.date().toString(Qt::ISODate));
    sqlQuery.bindValue(":opening",    dailyValues.openingPrice());
    sqlQuery.bindValue(":closing",    dailyValues.closingPrice());
    sqlQuery.bindValue(":top",        dailyValues.top());
    sqlQuery.bindValue(":bottom",     dailyValues.bottom());
    sqlQuery.bindValue(":volume",     dailyValues.volume());
    sqlQuery.bindValue(":fx_currency",  nullIfEmpty(dailyValues.fxCurrency()));
    sqlQuery.bindValue(":fx_rate_date", dailyValues.isConverted()
                                            ? nullIfInvalid(dailyValues.fxRateDate())
                                            : QVariant());

    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[DailyValuesRepository] upsert failed:" << m_lastError.text();
        return false;
    }
    return true;
}

bool DailyValuesRepository::upsertList(const QList<DailyValuesObject>& dailyValuesList,
                                        UpsertStats* stats)
{
    // Change tracking always runs (per-row comparison against the existing DB
    // state), independent of whether the caller wants the counts reported.
    // This ensures unchanged rows are never rewritten, regardless of the
    // caller. `localStats` is copied out to `stats` at the end if requested.
    UpsertStats localStats;

    // Wrap all inserts in a single transaction for performance.
    Database::instance().beginTransaction();
    for (const auto& dailyValues : dailyValuesList) {
        ++localStats.fetched;

        const DailyValuesObject existing =
            findByShareAndDate(dailyValues.shareGuid(), dailyValues.date());

        if (!existing.isValid()) {
            ++localStats.inserted;
        } else if (valuesEqual(existing, dailyValues)) {
            ++localStats.unchanged;
            continue; // Values identical — nothing to write for this row.
        } else {
            ++localStats.updated;
        }

        if (!upsert(dailyValues)) {
            Database::instance().rollbackTransaction();
            return false;
        }
    }

    if (stats)
        *stats = localStats;

    return Database::instance().commitTransaction();
}

// ── Read ──────────────────────────────────────────────────────────────────────

QList<DailyValuesObject> DailyValuesRepository::findByShare(const QString& shareGuid) const
{
    QList<DailyValuesObject> result;
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("SELECT * FROM daily_values WHERE share_guid = :sg ORDER BY date ASC");
    sqlQuery.bindValue(":sg", shareGuid);

    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[DailyValuesRepository] findByShare failed:" << m_lastError.text();
        return result;
    }
    while (sqlQuery.next())
        result.append(fromQuery(sqlQuery));
    return result;
}

QList<DailyValuesObject> DailyValuesRepository::findByShareAndDateRange(
    const QString& shareGuid, const QDate& from, const QDate& to) const
{
    QList<DailyValuesObject> result;
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare(R"(
        SELECT * FROM daily_values
        WHERE share_guid = :sg
          AND date BETWEEN :from AND :to
        ORDER BY date ASC
    )");
    sqlQuery.bindValue(":sg",   shareGuid);
    sqlQuery.bindValue(":from", from.toString(Qt::ISODate));
    sqlQuery.bindValue(":to",   to.toString(Qt::ISODate));

    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[DailyValuesRepository] findByShareAndDateRange failed:" << m_lastError.text();
        return result;
    }
    while (sqlQuery.next())
        result.append(fromQuery(sqlQuery));
    return result;
}

DailyValuesObject DailyValuesRepository::findByShareAndDate(
    const QString& shareGuid, const QDate& date) const
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("SELECT * FROM daily_values WHERE share_guid = :sg AND date = :date LIMIT 1");
    sqlQuery.bindValue(":sg",   shareGuid);
    sqlQuery.bindValue(":date", date.toString(Qt::ISODate));

    if (!sqlQuery.exec() || !sqlQuery.next()) {
        m_lastError = sqlQuery.lastError();
        return DailyValuesObject{};
    }
    return fromQuery(sqlQuery);
}

QList<DailyValuesObject> DailyValuesRepository::findProvisional(const QString& shareGuid) const
{
    QList<DailyValuesObject> result;
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    // ISO dates compare correctly as text.
    sqlQuery.prepare(R"(
        SELECT * FROM daily_values
        WHERE share_guid = :sg
          AND fx_currency IS NOT NULL
          AND fx_rate_date IS NOT NULL
          AND fx_rate_date < date
        ORDER BY date ASC
    )");
    sqlQuery.bindValue(":sg", shareGuid);

    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[DailyValuesRepository] findProvisional failed:" << m_lastError.text();
        return result;
    }
    while (sqlQuery.next())
        result.append(fromQuery(sqlQuery));
    return result;
}

QDate DailyValuesRepository::latestDate(const QString& shareGuid) const
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("SELECT MAX(date) FROM daily_values WHERE share_guid = :sg");
    sqlQuery.bindValue(":sg", shareGuid);

    if (!sqlQuery.exec() || !sqlQuery.next() || sqlQuery.value(0).isNull()) {
        m_lastError = sqlQuery.lastError();
        return QDate{};
    }
    return QDate::fromString(sqlQuery.value(0).toString(), Qt::ISODate);
}

QDate DailyValuesRepository::earliestDate(const QString& shareGuid) const
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("SELECT MIN(date) FROM daily_values WHERE share_guid = :sg");
    sqlQuery.bindValue(":sg", shareGuid);

    if (!sqlQuery.exec() || !sqlQuery.next() || sqlQuery.value(0).isNull()) {
        m_lastError = sqlQuery.lastError();
        return QDate{};
    }
    return QDate::fromString(sqlQuery.value(0).toString(), Qt::ISODate);
}

int DailyValuesRepository::count(const QString& shareGuid) const
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("SELECT COUNT(*) FROM daily_values WHERE share_guid = :sg");
    sqlQuery.bindValue(":sg", shareGuid);

    if (!sqlQuery.exec() || !sqlQuery.next()) {
        m_lastError = sqlQuery.lastError();
        return 0;
    }
    return sqlQuery.value(0).toInt();
}

// ── Delete ────────────────────────────────────────────────────────────────────

bool DailyValuesRepository::remove(const QString& shareGuid, const QDate& date)
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("DELETE FROM daily_values WHERE share_guid = :sg AND date = :date");
    sqlQuery.bindValue(":sg",   shareGuid);
    sqlQuery.bindValue(":date", date.toString(Qt::ISODate));

    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[DailyValuesRepository] remove failed:" << m_lastError.text();
        return false;
    }
    return true;
}

int DailyValuesRepository::removeByShare(const QString& shareGuid)
{
    QSqlQuery sqlQuery(QSqlDatabase::database("spm_main"));
    sqlQuery.prepare("DELETE FROM daily_values WHERE share_guid = :sg");
    sqlQuery.bindValue(":sg", shareGuid);

    if (!sqlQuery.exec()) {
        m_lastError = sqlQuery.lastError();
        qWarning() << "[DailyValuesRepository] removeByShare failed:" << m_lastError.text();
        return -1;
    }
    return sqlQuery.numRowsAffected();
}
