// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// Unit tests for FxRateRepository — exchange rates in fx_rates
// (v1.41.3, Database 1.7.0). In-memory database.
#include <QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>

#include "../../app/core/Database.h"
#include "../../app/repositories/FxRateRepository.h"

namespace {

const QString kUsd = QStringLiteral("USD");
const QString kGbp = QStringLiteral("GBP");

QString eodhd() { return FxRateRepository::providerEodhd(); }

/// EURUSD.FOREX from Nessie's test call (18.12.2026).
QMap<QDate, double> eurUsd()
{
    return {
        { QDate(2026, 12, 14), 1.0743  },
        { QDate(2026, 12, 15), 1.07593 },
        { QDate(2026, 12, 16), 1.06713 },
        { QDate(2026, 12, 17), 1.07297 },
    };
}

int rowCount()
{
    QSqlQuery q(QSqlDatabase::database("spm_main"));
    if (!q.exec("SELECT COUNT(*) FROM fx_rates") || !q.next())
        return -1;
    return q.value(0).toInt();
}

} // namespace

class TestFxRateRepository : public QObject
{
    Q_OBJECT

private slots:

    void initTestCase()
    {
        QVERIFY(Database::instance().open(":memory:"));
    }

    void cleanupTestCase()
    {
        Database::instance().close();
    }

    void init()
    {
        Database::instance().execute("DELETE FROM fx_rates");
    }

    // ── Write ─────────────────────────────────────────────────────────────

    void test_upsertRates_storesAll()
    {
        FxRateRepository repo;
        QCOMPARE(repo.upsertRates(eodhd(), kUsd, eurUsd()), 4);
        QCOMPARE(rowCount(), 4);
    }

    void test_upsertRates_replacesSameDay()
    {
        FxRateRepository repo;
        QCOMPARE(repo.upsertRates(eodhd(), kUsd, eurUsd()), 4);
        QCOMPARE(repo.upsertRates(eodhd(), kUsd, { { QDate(2026, 12, 17), 1.08 } }), 1);

        QCOMPARE(rowCount(), 4);
        QCOMPARE(repo.rateOn(eodhd(), kUsd, QDate(2026, 12, 17)).value_or(0.0), 1.08);
    }

    void test_upsertRates_skipsUnusableRates()
    {
        FxRateRepository repo;
        const QMap<QDate, double> rates = {
            { QDate(2026, 12, 17), 1.07297 },
            { QDate(2026, 12, 18), 0.0 },     // not positive
            { QDate(2026, 12, 19), -1.0 },
            { QDate(),             1.07 },    // invalid date
        };
        QCOMPARE(repo.upsertRates(eodhd(), kUsd, rates), 1);
        QCOMPARE(rowCount(), 1);
    }

    void test_upsertRates_emptyMap()
    {
        FxRateRepository repo;
        QCOMPARE(repo.upsertRates(eodhd(), kUsd, {}), 0);
        QCOMPARE(rowCount(), 0);
    }

    void test_table_refusesNonPositiveRate()
    {
        // CHECK(rate > 0) — the last line of defence behind upsertRates().
        QSqlQuery q(QSqlDatabase::database("spm_main"));
        QVERIFY(!q.exec("INSERT INTO fx_rates (provider, currency, date, rate) "
                        "VALUES ('EODHD', 'USD', '2026-12-17', 0)"));
    }

    // ── Read ──────────────────────────────────────────────────────────────

    void test_ratesInRange_inclusiveAndPerCurrency()
    {
        FxRateRepository repo;
        QCOMPARE(repo.upsertRates(eodhd(), kUsd, eurUsd()), 4);
        QCOMPARE(repo.upsertRates(eodhd(), kGbp, { { QDate(2026, 12, 15), 0.85 } }), 1);

        const auto rates = repo.ratesInRange(eodhd(), kUsd, QDate(2026, 12, 15), QDate(2026, 12, 16));
        QCOMPARE(rates.size(), 2);
        QCOMPARE(rates.value(QDate(2026, 12, 15)), 1.07593);
        QCOMPARE(rates.value(QDate(2026, 12, 16)), 1.06713);

        const auto gbp = repo.ratesInRange(eodhd(), kGbp, QDate(2026, 12, 1), QDate(2026, 12, 31));
        QCOMPARE(gbp.size(), 1);
    }

    void test_ratesInRange_otherProviderSeparate()
    {
        FxRateRepository repo;
        QCOMPARE(repo.upsertRates(QStringLiteral("OTHER"), kUsd, eurUsd()), 4);
        QVERIFY(repo.ratesInRange(eodhd(), kUsd, QDate(2026, 1, 1), QDate(2026, 12, 31)).isEmpty());
    }

    void test_rateOn_missingDay()
    {
        FxRateRepository repo;
        QCOMPARE(repo.upsertRates(eodhd(), kUsd, eurUsd()), 4);
        QVERIFY(!repo.rateOn(eodhd(), kUsd, QDate(2026, 12, 18)).has_value());
        QCOMPARE(repo.rateOn(eodhd(), kUsd, QDate(2026, 12, 16)).value_or(0.0), 1.06713);
    }

    void test_latestRate()
    {
        FxRateRepository repo;
        QVERIFY(!repo.latestRate(eodhd(), kUsd).has_value());

        QCOMPARE(repo.upsertRates(eodhd(), kUsd, eurUsd()), 4);
        const auto latest = repo.latestRate(eodhd(), kUsd);
        QVERIFY(latest.has_value());
        QCOMPARE(latest->date, QDate(2026, 12, 17));
        QCOMPARE(latest->rate, 1.07297);
    }

    void test_earliestAndLatestDate()
    {
        FxRateRepository repo;
        QVERIFY(!repo.earliestDate(eodhd(), kUsd).isValid());
        QVERIFY(!repo.latestDate(eodhd(), kUsd).isValid());

        QCOMPARE(repo.upsertRates(eodhd(), kUsd, eurUsd()), 4);
        QCOMPARE(repo.earliestDate(eodhd(), kUsd), QDate(2026, 12, 14));
        QCOMPARE(repo.latestDate(eodhd(), kUsd),   QDate(2026, 12, 17));
        QVERIFY(!repo.latestDate(eodhd(), kGbp).isValid());
    }
};

QTEST_MAIN(TestFxRateRepository)
#include "tst_fxraterepository.moc"
