// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// Unit tests for EodhdUserStatusQuery — one query of EODHD's /api/user
// (v1.37.0). Fake network, no database.
#include <QtTest>

#include "../parser/FakeNetworkAccessManager.h"
#include "../../app/utils/EodhdUserStatusQuery.h"

using ParserTestUtils::FakeNetworkAccessManager;

class TestEodhdUserStatusQuery : public QObject
{
    Q_OBJECT

private:
    static QUrl requestUrl()
    {
        return QUrl(QStringLiteral("https://eodhd.com/api/user?fmt=json&api_token=secret-key"));
    }

    struct Outcome
    {
        bool                     done = false;
        bool                     ok   = false;
        ParserLib::ApiUserStatus status;
    };

    static Outcome waitFor(EodhdUserStatusQuery& query)
    {
        Outcome outcome;
        auto conn = QObject::connect(&query, &EodhdUserStatusQuery::finished,
                                     [&](bool ok, const ParserLib::ApiUserStatus& status) {
            outcome.done   = true;
            outcome.ok     = ok;
            outcome.status = status;
        });
        // Ergebnis von qWaitFor() nicht verwerfen ([[nodiscard]] seit Qt 6):
        // bei Zeitüberschreitung bleibt outcome.done false, die Tests prüfen das.
        if (!QTest::qWaitFor([&] { return outcome.done; }, 2000))
            qWarning("EodhdUserStatusQuery: keine Antwort innerhalb von 2 s");
        QObject::disconnect(conn);
        return outcome;
    }

private slots:

    void test_statusUrl()
    {
        QCOMPARE(EodhdUserStatusQuery::statusUrl(),
                 QUrl(QStringLiteral("https://eodhd.com/api/user?fmt=json")));
    }

    void test_ok_deliversCounters()
    {
        // Echte Antwort vom 15.12.2026, Name und E-Mail ersetzt.
        FakeNetworkAccessManager nam;
        nam.setResponse(requestUrl(), QByteArrayLiteral(
            R"JSON({"name":"XXX","email":"YYY","subscriptionType":"free","apiRequests":1,"apiRequestsDate":"2026-12-15","dailyRateLimit":20,"extraLimit":100486})JSON"));

        EodhdUserStatusQuery query(&nam);
        QVERIFY(query.start(QStringLiteral(" secret-key ")));
        QVERIFY(query.isRunning());
        const Outcome outcome = waitFor(query);

        QVERIFY(outcome.done);
        QVERIFY(outcome.ok);
        QCOMPARE(outcome.status.apiRequests, 1);
        QCOMPARE(outcome.status.apiRequestsDate, QDate(2026, 12, 15));
        QCOMPARE(outcome.status.dailyRateLimit, 20);
        QCOMPARE(outcome.status.extraLimit, qint64(100486));
        QCOMPARE(nam.lastRequestedUrl(), requestUrl());
        QVERIFY(!query.isRunning());
    }

    void test_withoutKey_noRequest()
    {
        FakeNetworkAccessManager nam;
        EodhdUserStatusQuery query(&nam);
        QVERIFY(!query.start(QString()));
        QVERIFY(!query.start(QStringLiteral("  ")));
        QCOMPARE(nam.requestCount(), 0);
    }

    void test_secondStartWhileRunning_isRefused()
    {
        FakeNetworkAccessManager nam;
        nam.setResponse(requestUrl(), QByteArrayLiteral(
            R"JSON({"apiRequests":0,"apiRequestsDate":"2026-12-16","dailyRateLimit":20,"extraLimit":0})JSON"));
        EodhdUserStatusQuery query(&nam);
        QVERIFY(query.start(QStringLiteral("secret-key")));
        QVERIFY(!query.start(QStringLiteral("secret-key")));
        QVERIFY(waitFor(query).ok);
        QCOMPARE(nam.requestCount(), 1);
    }

    void test_http401_isFailure()
    {
        FakeNetworkAccessManager nam;
        nam.setHttpError(requestUrl(), 401, QByteArrayLiteral("Unauthenticated"),
                         QNetworkReply::AuthenticationRequiredError);
        EodhdUserStatusQuery query(&nam);
        QVERIFY(query.start(QStringLiteral("secret-key")));
        const Outcome outcome = waitFor(query);
        QVERIFY(outcome.done);
        QVERIFY(!outcome.ok);
    }

    void test_answerWithoutCounters_isFailure()
    {
        FakeNetworkAccessManager nam;
        nam.setResponse(requestUrl(), QByteArrayLiteral(R"JSON({"message":"x"})JSON"));
        EodhdUserStatusQuery query(&nam);
        QVERIFY(query.start(QStringLiteral("secret-key")));
        const Outcome outcome = waitFor(query);
        QVERIFY(outcome.done);
        QVERIFY(!outcome.ok);
    }
};

QTEST_MAIN(TestEodhdUserStatusQuery)
#include "tst_eodhduserstatusquery.moc"
