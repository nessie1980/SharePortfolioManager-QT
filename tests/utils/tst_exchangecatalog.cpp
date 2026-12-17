// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// Unit tests for ExchangeCatalog (file eodhd-exchanges.json, names for the
// ticker tooltips) and EodhdExchangeListQuery (/api/exchanges-list over the
// fake network) — v1.39.0.
#include <QtTest>
#include <QTemporaryDir>
#include <QTimeZone>

#include "../parser/FakeNetworkAccessManager.h"
#include "../../app/utils/EodhdExchangeListQuery.h"
#include "../../app/utils/ExchangeCatalog.h"

using ParserTestUtils::FakeNetworkAccessManager;

class TestExchangeCatalog : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    QString path() const { return m_dir.filePath(ExchangeCatalog::fileName()); }

    static QList<ExchangeCatalog::Entry> sample()
    {
        ExchangeCatalog::Entry xetra { QStringLiteral("XETRA"), QStringLiteral("XETRA Stock Exchange"),
                                       QStringLiteral("XETR"), QStringLiteral("Germany"),
                                       QStringLiteral("EUR") };
        ExchangeCatalog::Entry lse   { QStringLiteral("LSE"), QStringLiteral("London Exchange"),
                                       QStringLiteral("XLON"), QStringLiteral("UK"),
                                       QStringLiteral("GBP") };
        return { xetra, lse };
    }

    static ShareTicker ticker(const QString& exchange, const QString& code,
                              const QString& currency, const QString& type)
    {
        ShareTicker t;
        t.exchange = exchange;
        t.code     = code;
        t.currency = currency;
        t.type     = type;
        return t;
    }

private slots:

    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
    }

    void init()
    {
        QFile::remove(path());
        ExchangeCatalog::instance().setFilePath(path());
    }

    void cleanupTestCase()
    {
        ExchangeCatalog::instance().setFilePath(QString());
    }

    // ── Datei ─────────────────────────────────────────────────────────────

    void test_withoutFile_emptyAndStatusSaysNotLoaded()
    {
        const ExchangeCatalog& catalog = ExchangeCatalog::instance();
        QVERIFY(!catalog.fileExists());
        QCOMPARE(catalog.size(), 0);
        QVERIFY(!catalog.fetchedAt().isValid());
        QVERIFY(catalog.statusText().startsWith(QStringLiteral("Börsenliste: nicht geladen")));
    }

    void test_save_writesFile_andReloadReadsIt()
    {
        const QDateTime fetched(QDate(2026, 12, 17), QTime(9, 30), QTimeZone::utc());
        QVERIFY(ExchangeCatalog::instance().save(sample(), fetched));
        QVERIFY(ExchangeCatalog::instance().fileExists());

        // Frisch aus der Datei lesen.
        ExchangeCatalog::instance().setFilePath(path());
        QCOMPARE(ExchangeCatalog::instance().size(), 2);
        QCOMPARE(ExchangeCatalog::instance().fetchedAt(), fetched);
        const ExchangeCatalog::Entry* lse = ExchangeCatalog::instance().find(QStringLiteral("lse"));
        QVERIFY(lse);
        QCOMPARE(lse->name, QStringLiteral("London Exchange"));
        QCOMPARE(lse->operatingMic, QStringLiteral("XLON"));
        QVERIFY(ExchangeCatalog::instance().statusText().startsWith(
            QStringLiteral("Börsenliste: 2 Börsen, Stand ")));
    }

    void test_brokenFile_isEmpty()
    {
        QFile file(path());
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("kein json");
        file.close();
        ExchangeCatalog::instance().setFilePath(path());
        QVERIFY(ExchangeCatalog::instance().fileExists());
        QCOMPARE(ExchangeCatalog::instance().size(), 0);
    }

    // ── Anzeige ───────────────────────────────────────────────────────────

    void test_exchangeLabel_nameOrFallback()
    {
        QVERIFY(ExchangeCatalog::instance().exchangeLabel(QStringLiteral("STU"))
                    .contains(QStringLiteral("Börsenliste nicht geladen")));
        QVERIFY(ExchangeCatalog::instance().save(sample(), QDateTime::currentDateTimeUtc()));
        QCOMPARE(ExchangeCatalog::instance().exchangeLabel(QStringLiteral("XETRA")),
                 QStringLiteral("XETRA Stock Exchange"));
        QCOMPARE(ExchangeCatalog::instance().exchangeLabel(QStringLiteral("STU")),
                 QStringLiteral("STU (nicht in der Börsenliste)"));
    }

    void test_tickerTooltip_format()
    {
        QVERIFY(ExchangeCatalog::instance().save(sample(), QDateTime::currentDateTimeUtc()));
        ShareTicker eunl = ticker(QStringLiteral("XETRA"), QStringLiteral("EUNL"),
                                  QStringLiteral("EUR"), QStringLiteral("ETF"));
        eunl.previousClose     = 124.33;
        eunl.previousCloseDate = QDate(2026, 12, 15);
        QCOMPARE(ExchangeCatalog::instance().tickerTooltip(eunl),
                 QStringLiteral("EUNL.XETRA\n"
                                "Börse: XETRA Stock Exchange\n"
                                "Währung: EUR · Art: ETF\n"
                                "Letzter Schlusskurs: 124,33 (15.12.2026)"));

        // Ohne Schlusskurs-Datum keine letzte Zeile.
        const ShareTicker swda = ticker(QStringLiteral("LSE"), QStringLiteral("SWDA"),
                                        QStringLiteral("GBX"), QStringLiteral("ETF"));
        QCOMPARE(ExchangeCatalog::instance().tickerTooltip(swda),
                 QStringLiteral("SWDA.LSE\nBörse: London Exchange\nWährung: GBX · Art: ETF"));
    }

    // ── Abruf ─────────────────────────────────────────────────────────────

    void test_query_ok_savesFile()
    {
        FakeNetworkAccessManager nam;
        nam.setResponse(QUrl(QStringLiteral("https://eodhd.com/api/exchanges-list/?fmt=json&api_token=secret-key")),
                        QByteArrayLiteral(R"JSON([
            {"Name":"XETRA Stock Exchange","Code":"XETRA","OperatingMIC":"XETR","Country":"Germany","Currency":"EUR"},
            {"Name":"USA Stocks","Code":"US","OperatingMIC":"XNAS, XNYS, OTCM","Country":"USA","Currency":"USD"}
        ])JSON"));

        EodhdExchangeListQuery query(&nam);
        bool done = false, ok = false;
        int count = 0;
        connect(&query, &EodhdExchangeListQuery::finished, [&](bool o, int c, const QString&) {
            done = true; ok = o; count = c;
        });
        QVERIFY(query.start(QStringLiteral("secret-key")));
        QVERIFY(QTest::qWaitFor([&] { return done; }, 2000));
        QVERIFY(ok);
        QCOMPARE(count, 2);
        QVERIFY(ExchangeCatalog::instance().fileExists());
        QCOMPARE(ExchangeCatalog::instance().exchangeLabel(QStringLiteral("US")),
                 QStringLiteral("USA Stocks"));
        QCOMPARE(EodhdExchangeListQuery::describe(ok, count, QString()),
                 QStringLiteral("EODHD-Börsenliste geladen: 2 Börsen."));
    }

    void test_query_http401_failsWithoutFile()
    {
        FakeNetworkAccessManager nam;
        nam.setHttpError(QUrl(QStringLiteral("https://eodhd.com/api/exchanges-list/?fmt=json&api_token=k")),
                         401, QByteArrayLiteral("Unauthenticated"),
                         QNetworkReply::AuthenticationRequiredError);
        EodhdExchangeListQuery query(&nam);
        bool done = false, ok = true;
        QString error;
        connect(&query, &EodhdExchangeListQuery::finished, [&](bool o, int, const QString& e) {
            done = true; ok = o; error = e;
        });
        QVERIFY(query.start(QStringLiteral("k")));
        QVERIFY(QTest::qWaitFor([&] { return done; }, 2000));
        QVERIFY(!ok);
        QVERIFY2(error.contains(QStringLiteral("HTTP 401")), qPrintable(error));
        QVERIFY(!ExchangeCatalog::instance().fileExists());
    }

    void test_query_withoutKey_refused()
    {
        FakeNetworkAccessManager nam;
        EodhdExchangeListQuery query(&nam);
        QVERIFY(!query.start(QString()));
        QCOMPARE(nam.requestCount(), 0);
    }
};

QTEST_MAIN(TestExchangeCatalog)
#include "tst_exchangecatalog.moc"
