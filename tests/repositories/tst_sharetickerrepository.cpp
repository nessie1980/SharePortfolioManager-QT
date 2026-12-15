// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// Unit tests for ShareTickerRepository — ticker list per ISIN and search
// state (tables share_tickers / share_ticker_searches, Database 1.6.0).
// Same in-memory-SQLite pattern as the other repository tests.
#include <QtTest>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTimeZone>

#include "../../app/models/ShareTicker.h"
#include "../../app/repositories/ShareTickerRepository.h"
#include "../../app/core/Database.h"

class TestShareTickerRepository : public QObject
{
    Q_OBJECT

private:
    const QString k_provider = QStringLiteral("EODHD");
    const QString k_etf      = QStringLiteral("IE00B4L5Y983");
    const QString k_apple    = QStringLiteral("US0378331005");

    static ShareTicker makeTicker(const QString& exchange, const QString& code,
                                  const QString& currency, bool primary = false)
    {
        ShareTicker ticker;
        ticker.exchange          = exchange;
        ticker.code              = code;
        ticker.name              = QStringLiteral("Name ") + code;
        ticker.type              = QStringLiteral("ETF");
        ticker.currency          = currency;
        ticker.isPrimary         = primary;
        ticker.previousClose     = 124.33;
        ticker.previousCloseDate = QDate(2026, 12, 15);
        return ticker;
    }

    /// The ETF of Nessie's real answer, incl. two listings at the LSE.
    QList<ShareTicker> etfTickers() const
    {
        return { makeTicker("LSE",   "IWDA", "USD"),
                 makeTicker("XETRA", "EUNL", "EUR"),
                 makeTicker("LSE",   "SWDA", "GBX") };
    }

    static QDateTime at(int day, int hour = 12)
    {
        return QDateTime(QDate(2026, 12, day), QTime(hour, 0), QTimeZone::utc());
    }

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
        Database::instance().execute("DELETE FROM share_tickers");
        Database::instance().execute("DELETE FROM share_ticker_searches");
    }

    // ── replaceForIsin / findByIsin ──────────────────────────────────────

    void test_replaceForIsin_storesAllListings_inclTwoAtSameExchange()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_etf, etfTickers(), at(15)));

        const QList<ShareTicker> found = repo.findByIsin(k_provider, k_etf);
        QCOMPARE(found.size(), 3);

        int lseCount = 0;
        for (const ShareTicker& t : found) {
            QCOMPARE(t.provider, k_provider);
            QCOMPARE(t.isin, k_etf);
            QCOMPARE(t.fetchedAt, at(15));
            if (t.exchange == QStringLiteral("LSE"))
                ++lseCount;
        }
        QCOMPARE(lseCount, 2);

        const ShareTicker& xetra = found.at(1);
        QCOMPARE(xetra.symbol(), QStringLiteral("EUNL.XETRA"));
        QCOMPARE(xetra.currency, QStringLiteral("EUR"));
        QCOMPARE(xetra.previousClose, 124.33);
        QCOMPARE(xetra.previousCloseDate, QDate(2026, 12, 15));
    }

    void test_replaceForIsin_replacesPreviousList()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_etf, etfTickers(), at(14)));
        QVERIFY(repo.replaceForIsin(k_provider, k_etf,
                                    { makeTicker("XETRA", "EUNL", "EUR") }, at(15)));

        const QList<ShareTicker> found = repo.findByIsin(k_provider, k_etf);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().symbol(), QStringLiteral("EUNL.XETRA"));
        QCOMPARE(found.first().fetchedAt, at(15));
    }

    void test_replaceForIsin_keepsOtherIsinsAndProviders()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_etf, etfTickers(), at(15)));
        QVERIFY(repo.replaceForIsin(k_provider, k_apple,
                                    { makeTicker("XETRA", "APC", "EUR") }, at(15)));
        QVERIFY(repo.replaceForIsin(QStringLiteral("YAHOO"), k_etf,
                                    { makeTicker("DE", "EUNL", "EUR") }, at(15)));

        QVERIFY(repo.replaceForIsin(k_provider, k_etf, {}, at(16)));

        QVERIFY(repo.findByIsin(k_provider, k_etf).isEmpty());
        QCOMPARE(repo.findByIsin(k_provider, k_apple).size(), 1);
        QCOMPARE(repo.findByIsin(QStringLiteral("YAHOO"), k_etf).size(), 1);
    }

    void test_replaceForIsin_ignoresIsinOfGivenTickers()
    {
        ShareTicker foreign = makeTicker("XETRA", "EUNL", "EUR");
        foreign.isin     = QStringLiteral("DE0000000000");
        foreign.provider = QStringLiteral("OTHER");

        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_etf, { foreign }, at(15)));
        const QList<ShareTicker> found = repo.findByIsin(k_provider, k_etf);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().isin, k_etf);
        QCOMPARE(found.first().provider, k_provider);
    }

    void test_replaceForIsin_duplicateListing_firstWins()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_etf,
                                    { makeTicker("XETRA", "EUNL", "EUR"),
                                      makeTicker("XETRA", "EUNL", "USD") }, at(15)));
        const QList<ShareTicker> found = repo.findByIsin(k_provider, k_etf);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().currency, QStringLiteral("EUR"));
    }

    // ── Suchstand ─────────────────────────────────────────────────────────

    void test_searchState_neverSearched_isNullopt()
    {
        ShareTickerRepository repo;
        QVERIFY(!repo.searchState(k_provider, k_etf).has_value());
    }

    void test_searchState_afterSearch_foundOrNone()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_etf, etfTickers(), at(15)));
        QVERIFY(repo.replaceForIsin(k_provider, QStringLiteral("I0000"), {}, at(15)));

        const auto found = repo.searchState(k_provider, k_etf);
        QVERIFY(found.has_value());
        QCOMPARE(found->result, TickerSearchState::Result::Found);
        QCOMPARE(found->searchedAt, at(15));
        QVERIFY(!found->needsSearch);

        const auto none = repo.searchState(k_provider, QStringLiteral("I0000"));
        QVERIFY(none.has_value());
        QCOMPARE(none->result, TickerSearchState::Result::None);
    }

    void test_markNeedsSearch_keepsTickersUntilNextSearch()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_etf, etfTickers(), at(15)));
        QVERIFY(repo.markNeedsSearch(k_provider, k_etf));

        const auto marked = repo.searchState(k_provider, k_etf);
        QVERIFY(marked.has_value());
        QVERIFY(marked->needsSearch);
        QCOMPARE(marked->searchedAt, at(15));       // Stand bleibt erhalten
        QCOMPARE(repo.findByIsin(k_provider, k_etf).size(), 3);

        // Die nächste Suche setzt den Merker zurück.
        QVERIFY(repo.replaceForIsin(k_provider, k_etf, etfTickers(), at(16)));
        QVERIFY(!repo.searchState(k_provider, k_etf)->needsSearch);
    }

    void test_markNeedsSearch_withoutPreviousSearch_createsRow()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.markNeedsSearch(k_provider, k_apple));
        const auto marked = repo.searchState(k_provider, k_apple);
        QVERIFY(marked.has_value());
        QVERIFY(marked->needsSearch);
        QVERIFY(!marked->searchedAt.isValid());
    }

    void test_searchStates_orderedByIsin()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_apple, {}, at(15)));
        QVERIFY(repo.replaceForIsin(k_provider, k_etf, {}, at(15)));
        QVERIFY(repo.replaceForIsin(QStringLiteral("YAHOO"), k_etf, {}, at(15)));

        const QList<TickerSearchState> states = repo.searchStates(k_provider);
        QCOMPARE(states.size(), 2);
        QCOMPARE(states.at(0).isin, k_etf);    // "IE…" vor "US…"
        QCOMPARE(states.at(1).isin, k_apple);
    }

    // ── removeUnused ──────────────────────────────────────────────────────

    void test_removeUnused_deletesOldIsinsNotInUse()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_etf, etfTickers(), at(10)));
        QVERIFY(repo.replaceForIsin(k_provider, k_apple,
                                    { makeTicker("XETRA", "APC", "EUR") }, at(10)));

        QCOMPARE(repo.removeUnused(k_provider, { k_etf }, at(15)), 1);
        QCOMPARE(repo.findByIsin(k_provider, k_etf).size(), 3);
        QVERIFY(repo.findByIsin(k_provider, k_apple).isEmpty());
        QVERIFY(!repo.searchState(k_provider, k_apple).has_value());
    }

    void test_removeUnused_keepsRecentSearchOfCancelledAddDialog()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(k_provider, k_apple,
                                    { makeTicker("XETRA", "APC", "EUR") }, at(15, 18)));

        // Grenze "nicht vor" liegt vor der Suche -> bleibt.
        QCOMPARE(repo.removeUnused(k_provider, {}, at(15, 6)), 0);
        QCOMPARE(repo.findByIsin(k_provider, k_apple).size(), 1);
    }

    void test_removeUnused_markedWithoutSearch_isRemovedWhenUnused()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.markNeedsSearch(k_provider, k_apple));
        QCOMPARE(repo.removeUnused(k_provider, {}, at(15)), 1);
        QVERIFY(!repo.searchState(k_provider, k_apple).has_value());
    }
};

QTEST_MAIN(TestShareTickerRepository)
#include "tst_sharetickerrepository.moc"
