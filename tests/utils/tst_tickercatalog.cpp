// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// Unit tests for TickerCatalog — order of the ticker list, symbol check,
// suggestion and the EODHD quota line (v1.36.1). Pure logic, no database.
#include <QtTest>
#include <QTimeZone>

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

    void test_currencyOf_listedSymbol_caseInsensitive()
    {
        // Echte Liste IE00B4L5Y983 (15.12.2026): zwei Handelslinien an der LSE.
        const QList<ShareTicker> list = { t("XETRA", "EUNL", "EUR"),
                                          t("LSE", "IWDA", "USD"),
                                          t("LSE", "SWDA", "GBX") };
        QCOMPARE(TickerCatalog::currencyOf(list, QStringLiteral("SWDA.LSE")), QStringLiteral("GBX"));
        QCOMPARE(TickerCatalog::currencyOf(list, QStringLiteral("iwda.lse")), QStringLiteral("USD"));
        QCOMPARE(TickerCatalog::currencyOf(list, QStringLiteral("EUNL.XETRA")), QStringLiteral("EUR"));
    }

    void test_currencyOf_notListedOrEmpty()
    {
        const QList<ShareTicker> list = { t("XETRA", "EUNL", "EUR"), t("US", "XYZ", "") };
        QVERIFY(TickerCatalog::currencyOf(list, QStringLiteral("EUNL.F")).isEmpty());
        QVERIFY(TickerCatalog::currencyOf(list, QStringLiteral("XYZ.US")).isEmpty());
        QVERIFY(TickerCatalog::currencyOf({}, QStringLiteral("EUNL.XETRA")).isEmpty());
    }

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
                 QStringLiteral("EODHD-Status: Verfügbare 19 Abrufe von 20 Abrufen "
                                "(+ 100.486 Zusatzkontingent)"));
    }

    void test_quotaMessage_withoutExtra_noBracket()
    {
        QCOMPARE(TickerCatalog::quotaMessage(true, 3, 20, 0),
                 QStringLiteral("EODHD-Status: Verfügbare 17 Abrufe von 20 Abrufen"));
    }

    void test_quotaMessage_overDaily_remainingNotNegative()
    {
        QVERIFY(TickerCatalog::quotaMessage(true, 25, 20, 150)
                    .startsWith(QStringLiteral("EODHD-Status: Verfügbare 0 Abrufe von 20 Abrufen ")));
    }

    // ── quotaAvailableText (v1.39.0) ──────────────────────────────────────

    void test_quotaAvailableText_withExtra()
    {
        QCOMPARE(TickerCatalog::quotaAvailableText(0, 20, 100459),
                 QStringLiteral("Verfügbare 20 Abrufe von 20 Abrufen (+ 100.459 Zusatzkontingent)"));
    }

    void test_quotaAvailableText_withoutExtra_overDailyNotNegative()
    {
        QCOMPARE(TickerCatalog::quotaAvailableText(3, 20, 0),
                 QStringLiteral("Verfügbare 17 Abrufe von 20 Abrufen"));
        QCOMPARE(TickerCatalog::quotaAvailableText(25, 20, 0),
                 QStringLiteral("Verfügbare 0 Abrufe von 20 Abrufen"));
    }

    void test_quotaStatusText_isStatusLogTextWithoutPrefix()
    {
        QCOMPARE(TickerCatalog::quotaStatusText(true, 0, 20, 0),
                 QStringLiteral("Verfügbare 20 Abrufe von 20 Abrufen"));
        QCOMPARE(TickerCatalog::quotaStatusText(false, 0, 0, 0),
                 QStringLiteral("Abfrage fehlgeschlagen."));
        for (bool ok : {true, false})
            QCOMPARE(TickerCatalog::quotaMessage(ok, 1, 20, 100486),
                     QStringLiteral("EODHD-Status: ")
                         + TickerCatalog::quotaStatusText(ok, 1, 20, 100486));
    }

    void test_quotaMessage_failed()
    {
        QCOMPARE(TickerCatalog::quotaMessage(false, 0, 0, 0),
                 QStringLiteral("EODHD-Status: Abfrage fehlgeschlagen."));
    }

    // ── quotaExhausted (v1.37.0) ──────────────────────────────────────────

    void test_quotaExhausted()
    {
        QVERIFY(!TickerCatalog::quotaExhausted(19, 20, 0));
        QVERIFY(!TickerCatalog::quotaExhausted(20, 20, 1));
        QVERIFY(TickerCatalog::quotaExhausted(20, 20, 0));
        QVERIFY(TickerCatalog::quotaExhausted(25, 20, 0));
    }

    // ── isinsToSearch / overview (v1.37.0) ────────────────────────────────

private:
    static TickerCatalog::ShareRef ref(const QString& name, const QString& isin,
                                       const QString& symbol = QString(), bool eodhd = true,
                                       bool held = true)
    {
        TickerCatalog::ShareRef share;
        share.name           = name;
        share.isin           = isin;
        share.dailySymbol    = symbol;
        share.dailyFromEodhd = eodhd;
        share.held           = held;
        return share;
    }

    static TickerSearchState searched(const QString& isin, bool needsSearch = false,
                                      bool searchedBefore = true)
    {
        TickerSearchState state;
        state.provider    = QStringLiteral("EODHD");
        state.isin        = isin;
        state.searchedAt  = searchedBefore
            ? QDateTime(QDate(2026, 12, 15), QTime(10, 0), QTimeZone::utc()) : QDateTime();
        state.needsSearch = needsSearch;
        return state;
    }

    // Echte, gültige ISINs (Prüfziffern siehe tst_isinvalidator).
    static QString sap()    { return QStringLiteral("DE0007164600"); }
    static QString allianz(){ return QStringLiteral("DE0008404005"); }
    static QString etfIsin(){ return QStringLiteral("IE00B4L5Y983"); }
    static QString apple()  { return QStringLiteral("US0378331005"); }
    static QString fund()   { return QStringLiteral("LU0114760746"); }

private slots:

    void test_isinsToSearch_open_markedFirstThenNever_skipsInvalidAndDuplicates()
    {
        const QList<TickerCatalog::ShareRef> shares = {
            ref("SAP",     sap()),                       // nie gesucht
            ref("XY AG",   QString()),                   // keine ISIN
            ref("Allianz", allianz()),                   // neu suchen
            ref("ETF",     etfIsin()),                   // gesucht, ok
            ref("Falsch",  QStringLiteral("DE0007164601")), // Prüfziffer falsch
            ref("SAP 2",   QStringLiteral(" de0007164600 ")), // doppelt
            ref("Apple",   apple()),                     // nur vorgemerkt, nie gesucht
        };
        const QList<TickerSearchState> states = {
            searched(allianz(), true),
            searched(etfIsin()),
            searched(apple(), true, false),
        };
        QCOMPARE(TickerCatalog::isinsToSearch(shares, states, TickerCatalog::SearchScope::Open),
                 QStringList({ allianz(), apple(), sap() }));
        QCOMPARE(TickerCatalog::isinsToSearch(shares, states, TickerCatalog::SearchScope::All),
                 QStringList({ sap(), allianz(), etfIsin(), apple() }));
    }

    void test_isinsToSearch_nothingOpen_isEmpty()
    {
        QVERIFY(TickerCatalog::isinsToSearch({ ref("ETF", etfIsin()) }, { searched(etfIsin()) },
                                             TickerCatalog::SearchScope::Open).isEmpty());
    }

    void test_overview_hintsAndCounts()
    {
        const QList<TickerCatalog::ShareRef> shares = {
            ref("ETF in EUR",  etfIsin(), "EUNL.XETRA"),
            ref("ETF in USD",  etfIsin(), "IWDA.LSE"),
            ref("Ticker weg",  etfIsin(), "EUNLX.XETRA"),
            ref("LSE weg",     etfIsin(), "CSPX.LSE"),
            ref("Fonds",       fund(),    "LU0114760746.EUFUND"),
            ref("Ohne Treffer", apple(),  QString(), /*eodhd*/ false),
            ref("Nie gesucht", sap()),
            ref("Neu suchen",  allianz(), "ALV.XETRA"),
            ref("XY AG",       QString()),
            ref("Ungültig",    QStringLiteral("DE000716460")),
            ref("Yahoo-Aktie", fund(),    "EUNL.XETRA", /*eodhd*/ false),
        };
        const QList<TickerSearchState> states = {
            searched(etfIsin()), searched(fund()), searched(apple()), searched(allianz(), true),
        };
        QHash<QString, QList<ShareTicker>> tickers;
        tickers.insert(etfIsin(), etf());
        ShareTicker fundTicker = t("EUFUND", "LU0114760746", "EUR");
        tickers.insert(fund(), { fundTicker });

        const auto view = TickerCatalog::overview(shares, states, tickers);
        QCOMPARE(view.total, 11);
        QCOMPARE(view.withoutIsin, 2);
        QCOMPARE(view.neverSearched, 1);
        QCOMPARE(view.needsSearch, 1);
        QCOMPARE(view.complete, 7);
        QCOMPARE(view.tickerGone, 2);

        auto rowOf = [&](const QString& name) -> TickerCatalog::OverviewRow {
            for (const auto& row : view.rows)
                if (row.name == name) return row;
            return {};
        };
        using H = TickerCatalog::RowHint;
        QCOMPARE(rowOf("ETF in EUR").hint, H::None);
        QCOMPARE(rowOf("ETF in EUR").currency, QStringLiteral("EUR"));
        QCOMPARE(rowOf("ETF in USD").hint, H::ForeignCurrency);
        QCOMPARE(rowOf("ETF in USD").hintText, QStringLiteral("Fremdwährung USD"));
        QCOMPARE(rowOf("Ticker weg").hint, H::TickerGone);
        QCOMPARE(rowOf("Ticker weg").suggestion, QStringLiteral("EUNL.XETRA"));
        QVERIFY(rowOf("Ticker weg").hintText.contains(QStringLiteral("vermutlich jetzt EUNL.XETRA")));
        QCOMPARE(rowOf("LSE weg").hint, H::TickerGone);
        QVERIFY(rowOf("LSE weg").suggestion.isEmpty());   // LSE hat zwei — kein Raten
        QCOMPARE(rowOf("Fonds").hint, H::None);
        QCOMPARE(rowOf("Ohne Treffer").hint, H::NoHits);
        QVERIFY(rowOf("Ohne Treffer").chosen.isEmpty());
        QCOMPARE(rowOf("Nie gesucht").hint, H::NeverSearched);
        QVERIFY(!rowOf("Nie gesucht").searchedAt.isValid());
        QCOMPARE(rowOf("Neu suchen").hint, H::NeedsSearch);
        QCOMPARE(rowOf("XY AG").hintText, QStringLiteral("keine ISIN"));
        QCOMPARE(rowOf("Ungültig").hintText, QStringLiteral("ISIN ungültig"));
        // Tageswerte nicht über EODHD: kein "gewählter" EODHD-Ticker, kein Hinweis.
        QVERIFY(rowOf("Yahoo-Aktie").chosen.isEmpty());
        QCOMPARE(rowOf("Yahoo-Aktie").hint, H::None);

        // Sortiert nach Name.
        QCOMPARE(view.rows.first().name, QStringLiteral("ETF in EUR"));
        QCOMPARE(view.rows.last().name, QStringLiteral("Yahoo-Aktie"));
    }

    void test_overview_invalidIsinWithoutHolding_neutralHint_notCounted()
    {
        // v1.40.0: ohne Bestand entfällt die ISIN-Prüfung; die Zeile bleibt.
        const QList<TickerCatalog::ShareRef> shares = {
            ref("Verkauft ohne ISIN", QString(), QString(), true, /*held*/ false),
            ref("Verkauft ungültig", QStringLiteral("DE000716460"), QString(), true, false),
            ref("Im Depot ohne ISIN", QString()),
            ref("Verkauft mit ISIN", sap(), QString(), true, false),
        };
        const auto view = TickerCatalog::overview(shares, {}, {});
        QCOMPARE(view.total, 4);
        QCOMPARE(view.rows.size(), 4);
        QCOMPARE(view.withoutIsin, 1);
        QCOMPARE(view.withoutIsinNotHeld, 2);
        // Gültige ISIN ohne Bestand: unverändert (vorerst nur die ISIN-Prüfung).
        QCOMPARE(view.neverSearched, 1);
        QCOMPARE(view.complete, 0);

        auto rowOf = [&](const QString& name) -> TickerCatalog::OverviewRow {
            for (const auto& row : view.rows)
                if (row.name == name) return row;
            return {};
        };
        using H = TickerCatalog::RowHint;
        QCOMPARE(rowOf("Verkauft ohne ISIN").hint, H::None);
        QCOMPARE(rowOf("Verkauft ohne ISIN").hintText, QStringLiteral("keine ISIN (kein Bestand)"));
        QCOMPARE(rowOf("Verkauft ungültig").hint, H::None);
        QCOMPARE(rowOf("Verkauft ungültig").hintText,
                 QStringLiteral("ISIN ungültig (kein Bestand)"));
        QCOMPARE(rowOf("Im Depot ohne ISIN").hint, H::NoValidIsin);
        QCOMPARE(rowOf("Verkauft mit ISIN").hint, H::NeverSearched);
        QVERIFY(view.summary().contains(QStringLiteral("2 ohne ISIN, kein Bestand")));
    }

    void test_overview_heldDefaultsToTrue()
    {
        // Wer den Bestand nicht kennt, behält die strenge Prüfung.
        TickerCatalog::ShareRef share;
        share.name = QStringLiteral("XY AG");
        QVERIFY(share.held);
        QCOMPARE(TickerCatalog::overview({ share }, {}, {}).withoutIsin, 1);
    }

    void test_overview_summary()
    {
        TickerCatalog::Overview view;
        view.total = 34; view.complete = 29; view.neverSearched = 2;
        view.needsSearch = 1; view.withoutIsin = 2;
        QCOMPARE(view.summary(),
                 QStringLiteral("Stand: 34 Papiere, 29 vollständig, 2 nie abgefragt, "
                                "1 neu suchen, 2 ohne gültige ISIN"));
        TickerCatalog::Overview clean;
        clean.total = 3; clean.complete = 3;
        QCOMPARE(clean.summary(), QStringLiteral("Stand: 3 Papiere, 3 vollständig"));
    }
};

QTEST_MAIN(TestTickerCatalog)
#include "tst_tickercatalog.moc"
