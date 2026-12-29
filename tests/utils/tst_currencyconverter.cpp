// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// Unit tests for CurrencyConverter — daily values in a foreign currency to
// EUR (v1.41.3). Header-only, no database, no network. The rates are real
// EURUSD.FOREX closing rates from Nessie's test call of 18.12.2026.
#include <QtTest>

#include "../../app/models/DailyValuesObject.h"
#include "../../app/utils/CurrencyConverter.h"

namespace {

const QString kShare = QStringLiteral("share-usd");

/// EURUSD.FOREX, USD per 1 EUR (Nessie's test call, 18.12.2026).
QMap<QDate, double> eurUsd()
{
    return {
        { QDate(2026, 12, 11), 1.07867 },  // Friday
        { QDate(2026, 12, 12), 1.07868 },  // Saturday (thin weekend quote)
        { QDate(2026, 12, 13), 1.07846 },  // Sunday
        { QDate(2026, 12, 14), 1.0743  },
        { QDate(2026, 12, 15), 1.07593 },
        { QDate(2026, 12, 16), 1.06713 },
        { QDate(2026, 12, 17), 1.07297 },  // last rate of the call
    };
}

DailyValuesObject usdDay(const QDate& date, double close, double volume = 1000.0)
{
    // opening/top/bottom around the close so each field is checked.
    return DailyValuesObject(kShare, date, close - 1.0, close, close + 2.0, close - 3.0, volume);
}

} // namespace

class TestCurrencyConverter : public QObject
{
    Q_OBJECT

private slots:

    // ── Currency codes ────────────────────────────────────────────────────

    void test_isEuro()
    {
        QVERIFY(CurrencyConverter::isEuro(QString()));
        QVERIFY(CurrencyConverter::isEuro(QStringLiteral("EUR")));
        QVERIFY(CurrencyConverter::isEuro(QStringLiteral(" eur ")));
        QVERIFY(!CurrencyConverter::isEuro(QStringLiteral("USD")));
        QVERIFY(!CurrencyConverter::isEuro(QStringLiteral("GBX")));
    }

    void test_unitOf_data()
    {
        QTest::addColumn<QString>("code");
        QTest::addColumn<QString>("base");
        QTest::addColumn<double>("factor");

        QTest::newRow("USD")            << "USD" << "USD" << 1.0;
        QTest::newRow("usd lower case") << "usd" << "USD" << 1.0;
        QTest::newRow("GBP pound")      << "GBP" << "GBP" << 1.0;
        QTest::newRow("GBX pence")      << "GBX" << "GBP" << 0.01;   // EODHD, LSE
        QTest::newRow("GBp pence")      << "GBp" << "GBP" << 0.01;   // Yahoo
        QTest::newRow("ZAc cent")       << "ZAc" << "ZAR" << 0.01;
        QTest::newRow("ZAC cent")       << "ZAC" << "ZAR" << 0.01;
        QTest::newRow("ILA agorot")     << "ILA" << "ILS" << 0.01;
        QTest::newRow("CHF")            << "CHF" << "CHF" << 1.0;
        QTest::newRow("spaces")         << " USD " << "USD" << 1.0;
    }

    void test_unitOf()
    {
        QFETCH(QString, code);
        QFETCH(QString, base);
        QFETCH(double, factor);

        const CurrencyConverter::Unit unit = CurrencyConverter::unitOf(code);
        QVERIFY(unit.isValid());
        QCOMPARE(unit.baseCurrency, base);
        QCOMPARE(unit.factor, factor);
    }

    void test_unitOf_unknown_data()
    {
        QTest::addColumn<QString>("code");
        QTest::newRow("empty")      << "";
        QTest::newRow("two chars")  << "US";
        QTest::newRow("four chars") << "USDX";
        QTest::newRow("digits")     << "US1";
        QTest::newRow("symbol")     << "$";
    }

    void test_unitOf_unknown()
    {
        QFETCH(QString, code);
        QVERIFY(!CurrencyConverter::unitOf(code).isValid());
    }

    // ── Rates ─────────────────────────────────────────────────────────────

    void test_rateFor_sameDay()
    {
        const auto lookup = CurrencyConverter::rateFor(eurUsd(), QDate(2026, 12, 16));
        QVERIFY(lookup.isFound());
        QCOMPARE(lookup.rateDate, QDate(2026, 12, 16));
        QCOMPARE(lookup.rate, 1.06713);
    }

    void test_rateFor_today_takesYesterday()
    {
        // The practical case (W4): the rate of the day is not there yet.
        const auto lookup = CurrencyConverter::rateFor(eurUsd(), QDate(2026, 12, 18));
        QVERIFY(lookup.isFound());
        QCOMPARE(lookup.rateDate, QDate(2026, 12, 17));
        QCOMPARE(lookup.rate, 1.07297);
    }

    void test_rateFor_exactlyFiveDaysBack()
    {
        // 17.12. + 5 days = 22.12.: still inside the window.
        const auto lookup = CurrencyConverter::rateFor(eurUsd(), QDate(2026, 12, 22));
        QVERIFY(lookup.isFound());
        QCOMPARE(lookup.rateDate, QDate(2026, 12, 17));
    }

    void test_rateFor_sixDaysBack_notFound()
    {
        QVERIFY(!CurrencyConverter::rateFor(eurUsd(), QDate(2026, 12, 23)).isFound());
    }

    void test_rateFor_ignoresNonPositiveRate()
    {
        QMap<QDate, double> rates = eurUsd();
        rates.insert(QDate(2026, 12, 17), 0.0);
        const auto lookup = CurrencyConverter::rateFor(rates, QDate(2026, 12, 17));
        QVERIFY(lookup.isFound());
        QCOMPARE(lookup.rateDate, QDate(2026, 12, 16));
    }

    void test_rateFor_invalidDay()
    {
        QVERIFY(!CurrencyConverter::rateFor(eurUsd(), QDate()).isFound());
    }

    void test_rateRangeStart()
    {
        QCOMPARE(CurrencyConverter::rateRangeStart(QDate(2026, 12, 17)), QDate(2026, 12, 12));
        QVERIFY(!CurrencyConverter::rateRangeStart(QDate()).isValid());
    }

    void test_toEuro()
    {
        const auto usd = CurrencyConverter::unitOf(QStringLiteral("USD"));
        QCOMPARE(CurrencyConverter::toEuro(200.0, usd, 1.07297), 200.0 / 1.07297);

        // 7.450 GBX = 74,50 GBP; at 0,85 GBP per EUR -> 87,647... EUR.
        const auto gbx = CurrencyConverter::unitOf(QStringLiteral("GBX"));
        QVERIFY(qAbs(CurrencyConverter::toEuro(7450.0, gbx, 0.85) - 74.50 / 0.85) < 1e-9);

        QCOMPARE(CurrencyConverter::toEuro(100.0, usd, 0.0), 0.0);
    }

    // ── convertDailyValues ────────────────────────────────────────────────

    void test_convert_usd_allFieldsButVolume()
    {
        const QList<DailyValuesObject> delivered = {
            usdDay(QDate(2026, 12, 16), 200.0, 1234.0),
            usdDay(QDate(2026, 12, 17), 210.0, 5678.0),
        };

        const auto result = CurrencyConverter::convertDailyValues(
            delivered, QStringLiteral("USD"), eurUsd());

        QVERIFY2(result.ok(), qPrintable(result.errorText));
        QVERIFY(result.missingRateDates.isEmpty());
        QCOMPARE(result.values.size(), 2);

        const DailyValuesObject& first = result.values.at(0);
        QCOMPARE(first.shareGuid(), kShare);
        QCOMPARE(first.date(), QDate(2026, 12, 16));
        QCOMPARE(first.closingPrice(), 200.0 / 1.06713);
        QCOMPARE(first.openingPrice(), 199.0 / 1.06713);
        QCOMPARE(first.top(),          202.0 / 1.06713);
        QCOMPARE(first.bottom(),       197.0 / 1.06713);
        QCOMPARE(first.volume(), 1234.0);
        QCOMPARE(first.fxCurrency(), QStringLiteral("USD"));
        QCOMPARE(first.fxRateDate(), QDate(2026, 12, 16));
        QVERIFY(first.isConverted());
        QVERIFY(!first.isProvisional());

        QCOMPARE(result.values.at(1).closingPrice(), 210.0 / 1.07297);
        QCOMPARE(result.values.at(1).volume(), 5678.0);
    }

    void test_convert_todayWithYesterdaysRate_isProvisional()
    {
        const auto result = CurrencyConverter::convertDailyValues(
            { usdDay(QDate(2026, 12, 18), 200.0) }, QStringLiteral("USD"), eurUsd());

        QVERIFY(result.ok());
        QCOMPARE(result.values.size(), 1);
        QCOMPARE(result.values.at(0).fxRateDate(), QDate(2026, 12, 17));
        QCOMPARE(result.values.at(0).closingPrice(), 200.0 / 1.07297);
        QVERIFY(result.values.at(0).isProvisional());
    }

    void test_convert_gbx_keepsDeliveredCode()
    {
        const QMap<QDate, double> eurGbp = { { QDate(2026, 12, 17), 0.85 } };
        const auto result = CurrencyConverter::convertDailyValues(
            { DailyValuesObject(kShare, QDate(2026, 12, 17), 7400.0, 7450.0, 7500.0, 7350.0, 10.0) },
            QStringLiteral("GBX"), eurGbp);

        QVERIFY(result.ok());
        const DailyValuesObject& value = result.values.at(0);
        QVERIFY(qAbs(value.closingPrice() - 74.50 / 0.85) < 1e-9);
        // The row keeps the currency as delivered, not the base currency.
        QCOMPARE(value.fxCurrency(), QStringLiteral("GBX"));
    }

    void test_convert_euro_passesThroughUnchanged()
    {
        DailyValuesObject marked = usdDay(QDate(2026, 12, 17), 124.33);
        marked.setFxConversion(QStringLiteral("USD"), QDate(2026, 12, 17));  // must be cleared

        for (const QString& code : { QString(), QStringLiteral("EUR") }) {
            const auto result = CurrencyConverter::convertDailyValues({ marked }, code, {});
            QVERIFY(result.ok());
            QCOMPARE(result.values.size(), 1);
            QCOMPARE(result.values.at(0).closingPrice(), 124.33);
            QVERIFY(!result.values.at(0).isConverted());
            QVERIFY(!result.values.at(0).fxRateDate().isValid());
        }
    }

    void test_convert_unknownCurrency_errorNoValues()
    {
        const auto result = CurrencyConverter::convertDailyValues(
            { usdDay(QDate(2026, 12, 17), 200.0) }, QStringLiteral("US$"), eurUsd());

        QVERIFY(!result.ok());
        QVERIFY(result.values.isEmpty());
        QVERIFY(result.errorText.contains(QStringLiteral("US$")));
    }

    void test_convert_missingRate_allOrNothing()
    {
        // 23.12. has no rate within five days; 17.12. does. Nothing may be
        // returned, otherwise EUR and unconverted values would be mixed.
        const auto result = CurrencyConverter::convertDailyValues(
            { usdDay(QDate(2026, 12, 17), 200.0), usdDay(QDate(2026, 12, 23), 205.0) },
            QStringLiteral("USD"), eurUsd());

        QVERIFY(!result.ok());
        QVERIFY(result.values.isEmpty());
        QCOMPARE(result.missingRateDates, QList<QDate>{ QDate(2026, 12, 23) });
        QVERIFY(result.errorText.contains(QStringLiteral("23.12.2026")));
        QVERIFY(result.errorText.contains(QStringLiteral("EUR/USD")));
    }

    void test_convert_emptyList_ok()
    {
        const auto result = CurrencyConverter::convertDailyValues({}, QStringLiteral("USD"), {});
        QVERIFY(result.ok());
        QVERIFY(result.values.isEmpty());
    }

    // ── recomputed ────────────────────────────────────────────────────────

    void test_recomputed_matchesDirectConversion()
    {
        // Provisional: 18.12. converted with the rate of 17.12. When the
        // rate of 18.12. arrives (here 1.0672358, Yahoo, 28.12.), the
        // recomputed value must equal a direct conversion with that rate.
        const double exactRate = 1.0672358;
        const DailyValuesObject delivered = usdDay(QDate(2026, 12, 18), 200.0, 42.0);

        const auto provisional = CurrencyConverter::convertDailyValues(
            { delivered }, QStringLiteral("USD"), eurUsd()).values.at(0);
        QVERIFY(provisional.isProvisional());

        const DailyValuesObject exact =
            CurrencyConverter::recomputed(provisional, 1.07297, exactRate);

        QVERIFY(qAbs(exact.closingPrice() - 200.0 / exactRate) < 1e-9);
        QVERIFY(qAbs(exact.openingPrice() - 199.0 / exactRate) < 1e-9);
        QVERIFY(qAbs(exact.top()          - 202.0 / exactRate) < 1e-9);
        QVERIFY(qAbs(exact.bottom()       - 197.0 / exactRate) < 1e-9);
        QCOMPARE(exact.volume(), 42.0);
        QCOMPARE(exact.fxCurrency(), QStringLiteral("USD"));
        QCOMPARE(exact.fxRateDate(), QDate(2026, 12, 18));
        QVERIFY(!exact.isProvisional());
    }

    void test_recomputed_invalidRates_unchanged()
    {
        DailyValuesObject provisional = usdDay(QDate(2026, 12, 18), 186.0);
        provisional.setFxConversion(QStringLiteral("USD"), QDate(2026, 12, 17));

        const DailyValuesObject same = CurrencyConverter::recomputed(provisional, 0.0, 1.07);
        QCOMPARE(same.closingPrice(), 186.0);
        QCOMPARE(same.fxRateDate(), QDate(2026, 12, 17));
    }

    // ── Text ──────────────────────────────────────────────────────────────

    void test_missingRatesText_listsAtMostFiveDays()
    {
        QList<QDate> days;
        for (int i = 0; i < 7; ++i)
            days << QDate(2026, 1, 1).addDays(i);

        const QString text = CurrencyConverter::missingRatesText(QStringLiteral("USD"), days);
        QVERIFY(text.contains(QStringLiteral("7 Tag(e)")));
        QVERIFY(text.contains(QStringLiteral("05.01.2026")));
        QVERIFY(!text.contains(QStringLiteral("06.01.2026")));
        QVERIFY(text.contains(QStringLiteral("…")));
    }
};

QTEST_MAIN(TestCurrencyConverter)
#include "tst_currencyconverter.moc"
