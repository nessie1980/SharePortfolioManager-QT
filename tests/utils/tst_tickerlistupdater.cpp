// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// Unit tests for TickerListUpdater — EODHD ticker search over several ISINs
// (v1.37.0). Fake network (tests/parser/FakeNetworkAccessManager) and an
// in-memory database like the repository tests. Answers follow Nessie's real
// EODHD responses from 15.12.2026.
#include <QtTest>

#include "../parser/FakeNetworkAccessManager.h"
#include "../../app/core/Database.h"
#include "../../app/repositories/ShareTickerRepository.h"
#include "../../app/utils/TickerListUpdater.h"

using ParserTestUtils::FakeNetworkAccessManager;
using StopReason = TickerListUpdater::StopReason;

class TestTickerListUpdater : public QObject
{
    Q_OBJECT

private:
    const QString k_key   = QStringLiteral("secret-key");
    const QString k_etf   = QStringLiteral("IE00B4L5Y983");
    const QString k_apple = QStringLiteral("US0378331005");
    const QString k_fund  = QStringLiteral("LU0114760746");

    static QString provider() { return QString::fromLatin1(TickerListUpdater::kProvider); }

    QUrl requestUrl(const QString& isin) const
    {
        return QUrl(QStringLiteral("https://eodhd.com/api/search/%1?fmt=json&api_token=%2")
                        .arg(isin, k_key));
    }

    static QByteArray etfJson()
    {
        return QByteArrayLiteral(R"JSON([
            {"Code":"IWDA","Exchange":"LSE","Name":"iShares Core MSCI World","Type":"ETF","Country":"UK","Currency":"USD","ISIN":"IE00B4L5Y983","isPrimary":false,"previousClose":133.71,"previousCloseDate":"2026-12-15"},
            {"Code":"EUNL","Exchange":"XETRA","Name":"iShares Core MSCI World","Type":"ETF","Country":"Germany","Currency":"EUR","ISIN":"IE00B4L5Y983","isPrimary":false,"previousClose":124.33,"previousCloseDate":"2026-12-15"},
            {"Code":"SWDA","Exchange":"LSE","Name":"iShares Core MSCI World","Type":"ETF","Country":"UK","Currency":"GBX","ISIN":"IE00B4L5Y983","isPrimary":false,"previousClose":10416,"previousCloseDate":"2026-12-15"}
        ])JSON");
    }

    static QByteArray fundJson()
    {
        return QByteArrayLiteral(R"JSON([{"Code":"LU0114760746","Exchange":"EUFUND","Name":"Templeton Growth (Euro) Fund A(acc)EUR","Type":"FUND","Country":"Unknown","Currency":"EUR","ISIN":"LU0114760746","isPrimary":false,"previousClose":25.21,"previousCloseDate":"2026-12-14"}])JSON");
    }

    /// Runs @p updater to the end and returns its result.
    static TickerListUpdater::Result runToEnd(TickerListUpdater& updater, bool* finishedOut = nullptr)
    {
        TickerListUpdater::Result result;
        bool finished = false;
        auto conn = QObject::connect(&updater, &TickerListUpdater::finished,
                                     [&](const TickerListUpdater::Result& r) {
            result   = r;
            finished = true;
        });
        const bool ok = QTest::qWaitFor([&] { return finished; }, 3000);
        QObject::disconnect(conn);
        if (finishedOut)
            *finishedOut = ok;
        return result;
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

    // ── URL ───────────────────────────────────────────────────────────────

    void test_searchUrl()
    {
        QCOMPARE(TickerListUpdater::searchUrl(QStringLiteral(" IE00B4L5Y983 ")),
                 QUrl(QStringLiteral("https://eodhd.com/api/search/IE00B4L5Y983?fmt=json")));
    }

    // ── Start ─────────────────────────────────────────────────────────────

    void test_start_withoutKeyOrIsins_returnsFalse()
    {
        FakeNetworkAccessManager nam;
        TickerListUpdater updater(&nam);
        QVERIFY(!updater.start({ k_etf }, QString()));
        QVERIFY(!updater.start({}, k_key));
        QVERIFY(!updater.start({ QStringLiteral("  ") }, k_key));
        QVERIFY(!updater.isRunning());
        QCOMPARE(nam.requestCount(), 0);
    }

    void test_start_whileRunning_returnsFalse()
    {
        FakeNetworkAccessManager nam;
        nam.setResponse(requestUrl(k_etf), etfJson());
        TickerListUpdater updater(&nam);
        QVERIFY(updater.start({ k_etf }, k_key));
        QVERIFY(updater.isRunning());
        QVERIFY(!updater.start({ k_apple }, k_key));
        bool finished = false;
        runToEnd(updater, &finished);
        QVERIFY(finished);
    }

    // ── Lauf ──────────────────────────────────────────────────────────────

    void test_run_savesEachIsin_foundAndNone()
    {
        FakeNetworkAccessManager nam;
        nam.setResponse(requestUrl(k_etf), etfJson());
        nam.setResponse(requestUrl(k_apple), QByteArrayLiteral("[]"));

        TickerListUpdater updater(&nam);
        QStringList progressIsins;
        QList<int>  hits;
        connect(&updater, &TickerListUpdater::progress,
                [&](int, int, const QString& isin) { progressIsins << isin; });
        connect(&updater, &TickerListUpdater::isinSearched,
                [&](const QString&, int count) { hits << count; });

        // Doppelte und leere ISINs fallen weg.
        QVERIFY(updater.start({ k_etf, QString(), k_apple, k_etf }, k_key));
        bool finished = false;
        const auto result = runToEnd(updater, &finished);
        QVERIFY(finished);

        QCOMPARE(result.reason, StopReason::Completed);
        QCOMPARE(result.total, 2);
        QCOMPARE(result.done,  2);
        QCOMPARE(result.found, 1);
        QCOMPARE(result.none,  1);
        QCOMPARE(result.open(), 0);
        QCOMPARE(progressIsins, QStringList({ k_etf, k_apple }));
        QCOMPARE(hits, QList<int>({ 3, 0 }));
        QCOMPARE(nam.requestCount(), 2);
        QCOMPARE(nam.lastRequestedUrl(), requestUrl(k_apple));

        ShareTickerRepository repo;
        const QList<ShareTicker> etf = repo.findByIsin(provider(), k_etf);
        QCOMPARE(etf.size(), 3);
        QCOMPARE(etf.at(1).symbol(), QStringLiteral("EUNL.XETRA"));
        QCOMPARE(etf.at(1).currency, QStringLiteral("EUR"));
        QCOMPARE(etf.at(1).previousCloseDate, QDate(2026, 12, 15));
        QCOMPARE(repo.searchState(provider(), k_etf)->result, TickerSearchState::Result::Found);
        QCOMPARE(repo.searchState(provider(), k_apple)->result, TickerSearchState::Result::None);
    }

    void test_run_resetsNeedsSearchFlag()
    {
        ShareTickerRepository repo;
        QVERIFY(repo.markNeedsSearch(provider(), k_fund));

        FakeNetworkAccessManager nam;
        nam.setResponse(requestUrl(k_fund), fundJson());
        TickerListUpdater updater(&nam);
        QVERIFY(updater.start({ k_fund }, k_key));
        runToEnd(updater);

        const auto state = repo.searchState(provider(), k_fund);
        QVERIFY(state.has_value());
        QVERIFY(!state->needsSearch);
        QCOMPARE(repo.findByIsin(provider(), k_fund).first().symbol(),
                 QStringLiteral("LU0114760746.EUFUND"));
    }

    void test_run_quotaExhausted_stopsAndKeepsRestOpen()
    {
        FakeNetworkAccessManager nam;
        nam.setResponse(requestUrl(k_etf), etfJson());
        nam.setHttpError(requestUrl(k_apple), 402,
                         QByteArrayLiteral("You exceeded your daily API requests limit."),
                         QNetworkReply::UnknownContentError);
        nam.setResponse(requestUrl(k_fund), fundJson());

        TickerListUpdater updater(&nam);
        QVERIFY(updater.start({ k_etf, k_apple, k_fund }, k_key));
        const auto result = runToEnd(updater);

        QCOMPARE(result.reason, StopReason::QuotaExhausted);
        QCOMPARE(result.done, 1);
        QCOMPARE(result.open(), 2);
        QCOMPARE(result.failedIsin, k_apple);
        QCOMPARE(nam.requestCount(), 2);   // der Fonds wurde nicht mehr gefragt

        ShareTickerRepository repo;
        QCOMPARE(repo.findByIsin(provider(), k_etf).size(), 3);
        QVERIFY(!repo.searchState(provider(), k_apple).has_value());
        QVERIFY(!repo.searchState(provider(), k_fund).has_value());

        QVERIFY(TickerListUpdater::describe(result)
                    .contains(QStringLiteral("Kontingent für heute erschöpft")));
    }

    void test_run_http429_countsAsQuota()
    {
        FakeNetworkAccessManager nam;
        nam.setHttpError(requestUrl(k_etf), 429, QByteArrayLiteral("Too Many Requests"),
                         QNetworkReply::UnknownContentError);
        TickerListUpdater updater(&nam);
        QVERIFY(updater.start({ k_etf }, k_key));
        QCOMPARE(runToEnd(updater).reason, StopReason::QuotaExhausted);
    }

    void test_run_http401_stopsWithError_keyNotInText()
    {
        FakeNetworkAccessManager nam;
        const QUrl url = requestUrl(k_etf);
        nam.setHttpError(url, 401, QByteArrayLiteral("Unauthenticated"),
                         QNetworkReply::AuthenticationRequiredError,
                         QStringLiteral("Error transferring %1 - server replied: Unauthorized")
                             .arg(url.toString()));
        nam.setResponse(requestUrl(k_apple), QByteArrayLiteral("[]"));

        TickerListUpdater updater(&nam);
        QVERIFY(updater.start({ k_etf, k_apple }, k_key));
        const auto result = runToEnd(updater);

        QCOMPARE(result.reason, StopReason::Error);
        QCOMPARE(result.done, 0);
        QCOMPARE(nam.requestCount(), 1);
        QVERIFY2(result.errorText.contains(QStringLiteral("HTTP 401")), qPrintable(result.errorText));
        QVERIFY2(result.errorText.contains(QStringLiteral("Unauthenticated")),
                 qPrintable(result.errorText));
        const QString text = TickerListUpdater::describe(result);
        QVERIFY2(text.contains(k_etf), qPrintable(text));
        QVERIFY(!text.contains(k_key));
    }

    void test_run_unexpectedAnswer_stopsWithError()
    {
        FakeNetworkAccessManager nam;
        nam.setResponse(requestUrl(k_etf), QByteArrayLiteral(R"JSON({"message":"x"})JSON"));
        TickerListUpdater updater(&nam);
        QVERIFY(updater.start({ k_etf }, k_key));
        const auto result = runToEnd(updater);
        QCOMPARE(result.reason, StopReason::Error);
        QVERIFY(!ShareTickerRepository().searchState(provider(), k_etf).has_value());
    }

    void test_cancel_finishesCurrentIsinThenStops()
    {
        FakeNetworkAccessManager nam;
        nam.setResponse(requestUrl(k_etf), etfJson());
        nam.setResponse(requestUrl(k_apple), QByteArrayLiteral("[]"));
        nam.setResponse(requestUrl(k_fund), fundJson());

        TickerListUpdater updater(&nam);
        QVERIFY(updater.start({ k_etf, k_apple, k_fund }, k_key));
        updater.cancel();   // die erste Anfrage läuft schon
        const auto result = runToEnd(updater);

        QCOMPARE(result.reason, StopReason::Cancelled);
        QCOMPARE(result.done, 1);
        QCOMPARE(result.open(), 2);
        QCOMPARE(nam.requestCount(), 1);
        QCOMPARE(ShareTickerRepository().findByIsin(provider(), k_etf).size(), 3);
        QVERIFY(!updater.isRunning());
    }

    // ── Texte ─────────────────────────────────────────────────────────────

    void test_describe_completed()
    {
        TickerListUpdater::Result result;
        result.total = 34;
        result.done  = 34;
        result.found = 33;
        result.none  = 1;
        QCOMPARE(TickerListUpdater::describe(result),
                 QStringLiteral("Ticker-Liste: 34 von 34 aktualisiert (33 mit Treffern, 1 ohne)."));
    }

    void test_describe_cancelled_namesOpen()
    {
        TickerListUpdater::Result result;
        result.total  = 10;
        result.done   = 4;
        result.found  = 4;
        result.reason = StopReason::Cancelled;
        QCOMPARE(TickerListUpdater::describe(result),
                 QStringLiteral("Ticker-Liste: abgebrochen, 4 von 10 aktualisiert "
                                "(4 mit Treffern, 0 ohne), 6 offen."));
    }
};

QTEST_MAIN(TestTickerListUpdater)
#include "tst_tickerlistupdater.moc"
