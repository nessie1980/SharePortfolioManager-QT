// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// Unit tests for TickerCatalog — order of the ticker list, symbol check,
// suggestion and the EODHD quota line (v1.36.1). Pure logic, no database.
#include <QtTest>

#include "../../app/models/ShareTicker.h"
#include "../../app/utils/TickerCatalog.h"

class TestTickerCatalog : public QObject
{
    Q_OBJECT

private:
    static ShareTicker t(const QString& exchange, const QString& code, const QString& currency)
    {
        ShareTicker ticker;
        ticker.provider = QStringLiteral("EODHD");
        ticker.isin     = QStringLiteral("IE00B4L5Y983");
        ticker.exchange = exchange;
        ticker.code     = code;
        ticker.currency = currency;
        return ticker;
    }

    static QStringList symbols(const QList<ShareTicker>& tickers)
    {
        QStringList out;
        for (const ShareTicker& ticker : tickers)
            out << ticker.symbol();
        return out;
    }

    /// The ETF list of Nessie's real answer, in API order.
    static QList<ShareTicker> etf()
    {
        return { t("LSE",   "IWDA", "USD"),
                 t("AS",    "IWDA", "EUR"),
                 t("XETRA", "EUNL", "EUR"),
                 t("LSE",   "SWDA", "GBX"),
                 t("F",     "EUNL", "EUR"),
                 t("SW",    "SWDA", "CHF"),
                 t("MI",    "SWDA", "EUR") };
    }

private slots:

    // ── sorted ────────────────────────────────────────────────────────────

    void test_sorted_euroFirst_xetraThenFrankfurtThenAlphabetical()
    {
        const QStringList order = symbols(TickerCatalog::sorted(etf()));
        QCOMPARE(order, QStringList({
            "EUNL.XETRA", "EUNL.F", "IWDA.AS", "SWDA.MI",   // EUR
            "SWDA.SW",                                      // CHF
            "SWDA.LSE",                                     // GBX
            "IWDA.LSE" }));                                 // USD
    }

    void test_sorted_sameExchange_byCode()
    {
        const QStringList order = symbols(TickerCatalog::sorted(
            { t("LSE", "SWDA", "USD"), t("LSE", "IWDA", "USD") }));
        QCOMPARE(order, QStringList({ "IWDA.LSE", "SWDA.LSE" }));
    }

    void test_sorted_currencyCaseInsensitive_euroFirst()
    {
        const QStringList order = symbols(TickerCatalog::sorted(
            { t("US", "AAPL", "USD"), t("XETRA", "APC", "eur") }));
        QCOMPARE(order.first(), QStringLiteral("APC.XETRA"));
    }

    void test_sorted_emptyList()
    {
        QVERIFY(TickerCatalog::sorted({}).isEmpty());
    }

    // ── splitSymbol / indexOfSymbol ───────────────────────────────────────

    void test_splitSymbol_atLastDot()
    {
        QString code, exchange;
        QVERIFY(TickerCatalog::splitSymbol(QStringLiteral("EUNL.XETRA"), &code, &exchange));
        QCOMPARE(code, QStringLiteral("EUNL"));
        QCOMPARE(exchange, QStringLiteral("XETRA"));

        QVERIFY(TickerCatalog::splitSymbol(QStringLiteral("BRK.B.US"), &code, &exchange));
        QCOMPARE(code, QStringLiteral("BRK.B"));
        QCOMPARE(exchange, QStringLiteral("US"));
    }

    void test_splitSymbol_withoutDot_fails()
    {
        QString code = QStringLiteral("x"), exchange = QStringLiteral("y");
        QVERIFY(!TickerCatalog::splitSymbol(QStringLiteral("EUNL"), &code, &exchange));
        QVERIFY(code.isEmpty());
        QVERIFY(exchange.isEmpty());
    }

    void test_indexOfSymbol_caseInsensitive()
    {
        const QList<ShareTicker> list = etf();
        QCOMPARE(TickerCatalog::indexOfSymbol(list, QStringLiteral("eunl.xetra")), 2);
        QCOMPARE(TickerCatalog::indexOfSymbol(list, QStringLiteral("SWDA.LSE")), 3);
        QCOMPARE(TickerCatalog::indexOfSymbol(list, QStringLiteral("NOPE.XETRA")), -1);
        QCOMPARE(TickerCatalog::indexOfSymbol(list, QString()), -1);
    }

    // ── symbolState ───────────────────────────────────────────────────────

    void test_symbolState_allCases()
    {
        const QList<ShareTicker> list = etf();
        QCOMPARE(TickerCatalog::symbolState(list, QString(), true),
                 TickerCatalog::SymbolState::NoSymbol);
        QCOMPARE(TickerCatalog::symbolState({}, QStringLiteral("EUNL.XETRA"), false),
                 TickerCatalog::SymbolState::NotSearched);
        QCOMPARE(TickerCatalog::symbolState(list, QStringLiteral("EUNL.XETRA"), true),
                 TickerCatalog::SymbolState::InList);
        QCOMPARE(TickerCatalog::symbolState(list, QStringLiteral("EUNL.DE"), true),
                 TickerCatalog::SymbolState::NotInList);
        // Gesucht, aber nichts gefunden -> gespeichertes Kürzel steht nicht in der Liste.
        QCOMPARE(TickerCatalog::symbolState({}, QStringLiteral("EUNL.XETRA"), true),
                 TickerCatalog::SymbolState::NotInList);
    }

    // ── suggestionFor ─────────────────────────────────────────────────────

    void test_suggestion_onlyOtherTickerAtSameExchange()
    {
        // Gespeichert "EUNLX.XETRA" (gibt es nicht mehr), an XETRA nur EUNL.
        QCOMPARE(TickerCatalog::suggestionFor(etf(), QStringLiteral("EUNLX.XETRA")),
                 QStringLiteral("EUNL.XETRA"));
    }

    void test_suggestion_twoAtSameExchange_isEmpty()
    {
        // LSE hat IWDA und SWDA — Raten wäre falsch.
        QVERIFY(TickerCatalog::suggestionFor(etf(), QStringLiteral("CSPX.LSE")).isEmpty());
    }

    void test_suggestion_noneAtExchange_orStillListed_isEmpty()
    {
        QVERIFY(TickerCatalog::suggestionFor(etf(), QStringLiteral("EUNL.DE")).isEmpty());
        QVERIFY(TickerCatalog::suggestionFor(etf(), QStringLiteral("EUNL.XETRA")).isEmpty());
        QVERIFY(TickerCatalog::suggestionFor(etf(), QString()).isEmpty());
    }

    // ── usedToday ─────────────────────────────────────────────────────────

    void test_usedToday_staleDate_meansZero()
    {
        const QDate today(2026, 12, 16);
        QCOMPARE(TickerCatalog::usedToday(7, QDate(2026, 12, 15), today), 0);
        QCOMPARE(TickerCatalog::usedToday(7, today, today), 7);
    }

    // ── quotaLevel ────────────────────────────────────────────────────────

    void test_quotaLevel_data()
    {
        QTest::addColumn<bool>("queryOk");
        QTest::addColumn<int>("used");
        QTest::addColumn<qint64>("extra");
        QTest::addColumn<int>("expected");

        using L = TickerCatalog::QuotaLevel;
        QTest::newRow("daily left")             << true  << 1  << qint64(100486) << int(L::Normal);
        QTest::newRow("daily left, no extra")   << true  << 19 << qint64(0)      << int(L::Normal);
        QTest::newRow("used up, extra plenty")  << true  << 20 << qint64(100486) << int(L::Warning);
        QTest::newRow("used up, extra = limit") << true  << 20 << qint64(200)    << int(L::Warning);
        QTest::newRow("used up, extra < limit") << true  << 20 << qint64(199)    << int(L::Critical);
        QTest::newRow("used up, no extra")      << true  << 25 << qint64(0)      << int(L::Critical);
        QTest::newRow("query failed")           << false << 0  << qint64(100486) << int(L::Critical);
    }

    void test_quotaLevel()
    {
        QFETCH(bool, queryOk);
        QFETCH(int, used);
        QFETCH(qint64, extra);
        QFETCH(int, expected);
        QCOMPARE(int(TickerCatalog::quotaLevel(queryOk, used, 20, extra,
                                               TickerCatalog::kDefaultExtraLimitWarning)),
                 expected);
    }

    // ── quotaMessage ──────────────────────────────────────────────────────

    void test_quotaMessage_withExtra_germanThousands()
    {
        QCOMPARE(TickerCatalog::quotaMessage(true, 1, 20, 100486),
                 QStringLiteral("EODHD-Status: 1 von 20 Abrufen heute verbraucht, noch 19 "
                                "(+ 100.486 Zusatz-Kontingent)"));
    }

    void test_quotaMessage_withoutExtra_noBracket()
    {
        QCOMPARE(TickerCatalog::quotaMessage(true, 3, 20, 0),
                 QStringLiteral("EODHD-Status: 3 von 20 Abrufen heute verbraucht, noch 17"));
    }

    void test_quotaMessage_overDaily_remainingNotNegative()
    {
        QVERIFY(TickerCatalog::quotaMessage(true, 25, 20, 150)
                    .startsWith(QStringLiteral("EODHD-Status: 25 von 20 Abrufen heute verbraucht, noch 0 ")));
    }

    void test_quotaMessage_failed()
    {
        QCOMPARE(TickerCatalog::quotaMessage(false, 0, 0, 0),
                 QStringLiteral("EODHD-Status: Abfrage fehlgeschlagen."));
    }
};

QTEST_MAIN(TestTickerCatalog)
#include "tst_tickercatalog.moc"
