// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// tst_shareapiurl.cpp — Unit tests für ShareApiUrl.h (Refactor v1.33.1,
// 12.12.2026).
//
// Der URL-Bau für Kurs und Tageswerte stand bis v1.33.0 als
// MainWindow::buildDailyValuesUrl() im Hauptfenster; die Tests dazu standen
// in tst_mainwindow.cpp und rechneten relativ zu QDate::currentDate(), weil
// die Funktion "heute" selbst las. Seit dem Umzug wird "heute" übergeben —
// alle Zeitfenster sind hier deshalb auf feste Daten geprüft, und die
// Grenzfälle (genau ein Monat, Tag davor) lassen sich jetzt überhaupt erst
// zuverlässig testen.
//
// QLocale::setDefault(QLocale::German) in main(), wie in allen Testzielen
// dieses Projekts (die CI-Runner laufen nicht deutsch); die Datumsformate
// hier sind zahlenbasiert und hängen davon nicht ab.

#include <QtTest>
#include <QLocale>

#include "utils/ShareApiUrl.h"

namespace {
// Fester Stichtag für alle Zeitfenster-Tests.
const QDate kToday(2026, 12, 12);

const QString kOnVistaTpl = QStringLiteral("https://api.example.com/history?from=%1&period=%2");
const QString kYahooTpl   = QStringLiteral("https://api.example.com/chart?range=%1");
} // namespace

class TestShareApiUrl : public QObject
{
    Q_OBJECT

private slots:
    // ── Kurs-URL ──────────────────────────────────────────────────────────

    void test_buildMarketPriceUrl_xmlEscapedAmpersand_isResolved()
    {
        QCOMPARE(ShareApiUrl::buildMarketPriceUrl(
                     QStringLiteral("https://yfapi.net/v6/finance/quote?region=DE&amp;symbols=AZHB.F")),
                 QStringLiteral("https://yfapi.net/v6/finance/quote?region=DE&symbols=AZHB.F"));
    }

    void test_buildMarketPriceUrl_otherwiseUnchanged()
    {
        // Kein Platzhalter-Ersatz bei der Kurs-URL — {0} bleibt stehen, wie
        // bisher in startRefreshForShare().
        const QString url = QStringLiteral("https://example.com/quote/{0}?a=1&b=2");
        QCOMPARE(ShareApiUrl::buildMarketPriceUrl(url), url);
        QVERIFY(ShareApiUrl::buildMarketPriceUrl(QString()).isEmpty());
    }

    // ── Normalisierung ────────────────────────────────────────────────────

    void test_normaliseTemplate_convertsCSharpPlaceholdersAndAmpersand()
    {
        QCOMPARE(ShareApiUrl::normaliseTemplate(
                     QStringLiteral("https://api.example.com/history?from={0}&amp;period={1}")),
                 QStringLiteral("https://api.example.com/history?from=%1&period=%2"));
    }

    void test_buildDailyValuesUrl_normalizesPlaceholdersAndAmpersand()
    {
        const QString url = ShareApiUrl::buildDailyValuesUrl(
            QStringLiteral("https://api.example.com/history?from={0}&amp;period={1}"),
            QDate(), ShareParsingType::ApiOnVista, kToday);

        QCOMPARE(url, QStringLiteral("https://api.example.com/history?from=2021-12-12&period=Y5"));
    }

    // ── Keine Tageswerte vorhanden ────────────────────────────────────────

    void test_buildDailyValuesUrl_noExistingData_onVista_returns5YearWindow()
    {
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(kOnVistaTpl, QDate(),
                                                  ShareParsingType::ApiOnVista, kToday),
                 QStringLiteral("https://api.example.com/history?from=2021-12-12&period=Y5"));
    }

    void test_buildDailyValuesUrl_noExistingData_yahoo_returns20yPeriod()
    {
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(kYahooTpl, QDate(),
                                                  ShareParsingType::ApiYahoo, kToday),
                 QStringLiteral("https://api.example.com/chart?range=20y"));
    }

    // ── Zeitfenster nach Monatsabstand ────────────────────────────────────

    void test_buildDailyValuesUrl_periodWindows_data()
    {
        QTest::addColumn<QDate>("latest");
        QTest::addColumn<QString>("expectedYahooRange");
        QTest::addColumn<QString>("expectedOnVista");

        QTest::newRow("5 Tage -> 1 Monat")
            << QDate(2026, 12, 7)  << "1mo" << "from=2026-11-12&period=M1";
        QTest::newRow("Tag vor einem Monat -> 1 Monat")
            << QDate(2026, 11, 13) << "1mo" << "from=2026-11-12&period=M1";
        QTest::newRow("genau 1 Monat -> 3 Monate")
            << QDate(2026, 11, 12) << "3mo" << "from=2026-09-12&period=M3";
        QTest::newRow("2 Monate -> 3 Monate")
            << QDate(2026, 10, 12) << "3mo" << "from=2026-09-12&period=M3";
        QTest::newRow("4 Monate -> 6 Monate")
            << QDate(2026, 8, 12)  << "6mo" << "from=2026-06-12&period=M6";
        QTest::newRow("9 Monate -> 1 Jahr")
            << QDate(2026, 3, 12)  << "1y"  << "from=2025-12-12&period=Y1";
        QTest::newRow("20 Monate -> 3 Jahre")
            << QDate(2025, 4, 12)  << "3y"  << "from=2023-12-12&period=Y3";
        QTest::newRow("40 Monate -> 5 Jahre")
            << QDate(2023, 8, 12)  << "5y"  << "from=2021-12-12&period=Y5";
        // diff >= 60 Monate trifft keine Stufe der Schleife und läuft in den
        // ausdrücklichen "Fallback: 5 years"-Zweig — gleiches Ergebnis.
        QTest::newRow("genau 60 Monate -> Rückfall 5 Jahre")
            << QDate(2021, 12, 12) << "5y"  << "from=2021-12-12&period=Y5";
        QTest::newRow("70 Monate -> Rückfall 5 Jahre")
            << QDate(2021, 2, 12)  << "5y"  << "from=2021-12-12&period=Y5";
    }

    void test_buildDailyValuesUrl_periodWindows()
    {
        QFETCH(QDate, latest);
        QFETCH(QString, expectedYahooRange);
        QFETCH(QString, expectedOnVista);

        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(kYahooTpl, latest,
                                                  ShareParsingType::ApiYahoo, kToday),
                 QStringLiteral("https://api.example.com/chart?range=") + expectedYahooRange);
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(kOnVistaTpl, latest,
                                                  ShareParsingType::ApiOnVista, kToday),
                 QStringLiteral("https://api.example.com/history?") + expectedOnVista);
    }

    // ── Regex ─────────────────────────────────────────────────────────────

    void test_buildDailyValuesUrl_regexParsingType_returnsEmptyString()
    {
        // ShareParsingType::Regex ist für Tageswerte keine gültige Quelle —
        // sowohl der "noch keine Daten"- als auch der Zeitfenster-Zweig
        // landen in ihrem `default: return {};`.
        QVERIFY(ShareApiUrl::buildDailyValuesUrl(kYahooTpl, QDate(),
                                                 ShareParsingType::Regex, kToday).isEmpty());
        QVERIFY(ShareApiUrl::buildDailyValuesUrl(kYahooTpl, QDate(2026, 12, 7),
                                                 ShareParsingType::Regex, kToday).isEmpty());
    }

    // ── EODHD (ergänzt v1.33.0) ───────────────────────────────────────────
    //
    // Nur ein Platzhalter = Startdatum. Ohne Tageswerte ab
    // eodhdEarliestStartDate() (maximale Historie, Nessies Entscheidung
    // 11.12.2026), sonst ab dem letzten gespeicherten Tag. Kein API-Key in
    // der URL — den hängt erst der Parser an die Anfrage.

    void test_eodhdEarliestStartDate_is1900()
    {
        QCOMPARE(ShareApiUrl::eodhdEarliestStartDate(), QDate(1900, 1, 1));
    }

    void test_buildDailyValuesUrl_eodhd_noExistingData_requestsMaximumHistory()
    {
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(
                     QStringLiteral("https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from={0}"),
                     QDate(), ShareParsingType::ApiEodhd, kToday),
                 QStringLiteral("https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from=1900-01-01"));
    }

    void test_buildDailyValuesUrl_eodhd_existingData_startsAtLatestDate()
    {
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(
                     QStringLiteral("https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from={0}"),
                     QDate(2026, 12, 4), ShareParsingType::ApiEodhd, kToday),
                 QStringLiteral("https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from=2026-12-04"));
    }

    void test_buildDailyValuesUrl_eodhd_ignoresToday()
    {
        // EODHD kennt keine Zeitfenster — ein anderer Stichtag ändert nichts.
        const QString tpl = QStringLiteral("https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from={0}");
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(tpl, QDate(2026, 12, 4),
                                                  ShareParsingType::ApiEodhd, kToday),
                 ShareApiUrl::buildDailyValuesUrl(tpl, QDate(2026, 12, 4),
                                                  ShareParsingType::ApiEodhd, QDate(2030, 1, 1)));
    }

    void test_buildDailyValuesUrl_eodhd_missingFmt_isAdded()
    {
        // Ohne fmt=json antwortet EODHD mit CSV.
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(
                     QStringLiteral("https://eodhd.com/api/eod/LU1508476725.EUFUND?from={0}"),
                     QDate(2026, 12, 4), ShareParsingType::ApiEodhd, kToday),
                 QStringLiteral("https://eodhd.com/api/eod/LU1508476725.EUFUND?from=2026-12-04&fmt=json"));
    }

    void test_buildDailyValuesUrl_eodhd_xmlEscapedAmpersand_isNormalised()
    {
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(
                     QStringLiteral("https://eodhd.com/api/eod/MSF.XETRA?fmt=json&amp;from={0}"),
                     QDate(2026, 12, 4), ShareParsingType::ApiEodhd, kToday),
                 QStringLiteral("https://eodhd.com/api/eod/MSF.XETRA?fmt=json&from=2026-12-04"));
    }

    void test_buildDailyValuesUrl_eodhd_templateWithoutPlaceholder_keptAsIs()
    {
        // Ohne {0} holt EODHD bei jedem Abruf die ganze Historie — unschön,
        // aber kein Fehler; die URL wird unverändert benutzt.
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(
                     QStringLiteral("https://eodhd.com/api/eod/MSF.XETRA?fmt=json"),
                     QDate(2026, 12, 4), ShareParsingType::ApiEodhd, kToday),
                 QStringLiteral("https://eodhd.com/api/eod/MSF.XETRA?fmt=json"));
    }

    void test_buildDailyValuesUrl_eodhd_emptyTemplate_returnsEmpty()
    {
        QVERIFY(ShareApiUrl::buildDailyValuesUrl(
                    QString(), QDate(), ShareParsingType::ApiEodhd, kToday).isEmpty());
    }
};

int main(int argc, char* argv[])
{
    // Kein QCoreApplication nötig — zustandslos, kein Qt SQL, keine Widgets
    // (gleiche Bauweise wie tst_numberparser und tst_valueformatter).
    QLocale::setDefault(QLocale::German);

    TestShareApiUrl t;
    return QTest::qExec(&t, argc, argv);
}

#include "tst_shareapiurl.moc"
