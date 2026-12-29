// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// tst_shareapiurl.cpp — Unit tests für ShareApiUrl.h (Refactor v1.33.1,
// 12.12.2026; zentrale URL-Vorlagen und Kürzel ergänzt v1.34.0).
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
#include <QCoreApplication>
#include <QLocale>
#include <QTemporaryDir>

#include "utils/ShareApiUrl.h"
#include "utils/ShareApiSource.h"   // maskedPreviewUrl() (v1.35.0)

namespace {
// Fester Stichtag für alle Zeitfenster-Tests.
const QDate kToday(2026, 12, 12);

const QString kOnVistaTpl = QStringLiteral("https://api.example.com/history?from=%1&period=%2");
const QString kYahooTpl   = QStringLiteral("https://api.example.com/chart?range=%1");

// Aktien für die Vorlagen-Tests (v1.34.0).
ShareObject dailyShare(ShareParsingType type, const QString& symbol,
                       const QString& ownUrl = QString())
{
    ShareObject share;   // Standard-Konstruktor: kein Link auf ShareObject.cpp nötig
    share.setIsin(QStringLiteral("LU1508476725"));
    share.setWkn(QStringLiteral("A2DR2M"));
    share.setDailyValuesParsingType(type);
    share.setDailyValuesSymbol(symbol);
    share.setDailyValuesUrl(ownUrl);
    return share;
}

ShareObject marketShare(ShareParsingType type, const QString& symbol,
                        const QString& ownUrl = QString())
{
    ShareObject share;
    share.setMarketPriceParsingType(type);
    share.setMarketPriceSymbol(symbol);
    share.setMarketPriceUrl(ownUrl);
    return share;
}
} // namespace

class TestShareApiUrl : public QObject
{
    Q_OBJECT

private:
    // Seit v1.35.0 liest effectiveTemplate() abweichende Vorlagen aus
    // AppSettings — der Singleton zeigt auf eine INI im Temp-Verzeichnis,
    // niemals auf die echte settings.ini (siehe TESTING.md, Bugfix 19.07.2026).
    QTemporaryDir m_tempDir;

    static void resetTemplates()
    {
        for (ShareParsingType type : { ShareParsingType::ApiYahoo, ShareParsingType::ApiEodhd })
            for (ShareApiUrl::Usage usage : { ShareApiUrl::Usage::MarketPrice,
                                              ShareApiUrl::Usage::DailyValues })
                ShareApiUrl::storeTemplate(type, usage, QString());
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_tempDir.isValid());
        AppSettings::instance().load(m_tempDir.path() + QStringLiteral("/test_settings.ini"));
    }

    void init()
    {
        resetTemplates();
    }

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

    // ═════════════════════════════════════════════════════════════════════
    // Zentrale URL-Vorlagen und Kürzel je Aktie (v1.34.0)
    // ═════════════════════════════════════════════════════════════════════

    // ── Welche Quelle hat Vorlagen ────────────────────────────────────────

    void test_supportsTemplate_matrix()
    {
        using ShareApiUrl::Usage;
        QVERIFY( ShareApiUrl::supportsTemplate(ShareParsingType::ApiYahoo, Usage::MarketPrice));
        QVERIFY( ShareApiUrl::supportsTemplate(ShareParsingType::ApiYahoo, Usage::DailyValues));
        QVERIFY(!ShareApiUrl::supportsTemplate(ShareParsingType::ApiEodhd, Usage::MarketPrice));
        QVERIFY( ShareApiUrl::supportsTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues));
        // OnVista und Regex bewusst ohne Vorlage (Entscheidung 12.12.2026).
        QVERIFY(!ShareApiUrl::supportsTemplate(ShareParsingType::ApiOnVista, Usage::MarketPrice));
        QVERIFY(!ShareApiUrl::supportsTemplate(ShareParsingType::ApiOnVista, Usage::DailyValues));
        QVERIFY(!ShareApiUrl::supportsTemplate(ShareParsingType::Regex, Usage::MarketPrice));
        QVERIFY(!ShareApiUrl::supportsTemplate(ShareParsingType::Regex, Usage::DailyValues));
    }

    void test_defaultTemplates_areValid()
    {
        using ShareApiUrl::Usage;
        for (ShareParsingType type : { ShareParsingType::ApiYahoo, ShareParsingType::ApiEodhd }) {
            for (Usage usage : { Usage::MarketPrice, Usage::DailyValues }) {
                if (!ShareApiUrl::supportsTemplate(type, usage))
                    continue;
                const QString error = ShareApiUrl::validateTemplate(
                    type, usage, ShareApiUrl::defaultTemplate(type, usage));
                QVERIFY2(error.isEmpty(), qPrintable(error));
            }
        }
    }

    void test_placeholdersIn_and_templateUsesExtra()
    {
        const QString tmpl = QStringLiteral("https://x/{KUERZEL}/{ZUSATZ}?a={VON}");
        QCOMPARE(ShareApiUrl::placeholdersIn(tmpl),
                 QStringList({ QStringLiteral("KUERZEL"), QStringLiteral("ZUSATZ"),
                               QStringLiteral("VON") }));
        QVERIFY(ShareApiUrl::templateUsesExtra(tmpl));
        QVERIFY(!ShareApiUrl::templateUsesExtra(QStringLiteral("https://x/{KUERZEL}")));
    }

    // ── Prüfung einer Vorlage ─────────────────────────────────────────────

    void test_validateTemplate_rejects_data()
    {
        QTest::addColumn<int>("type");
        QTest::addColumn<int>("usage");
        QTest::addColumn<QString>("tmpl");
        QTest::addColumn<QString>("expectedPart");

        const int yahoo = int(ShareParsingType::ApiYahoo);
        const int eodhd = int(ShareParsingType::ApiEodhd);
        const int market = int(ShareApiUrl::Usage::MarketPrice);
        const int daily  = int(ShareApiUrl::Usage::DailyValues);

        QTest::newRow("leer") << eodhd << daily << QString() << "leer";
        QTest::newRow("kein http") << eodhd << daily
            << "ftp://eodhd.com/{KUERZEL}?from={VON}" << "http://";
        QTest::newRow("unbekannt") << eodhd << daily
            << "https://eodhd.com/{KUERZEL}?from={VON}&x={FOO}" << "{FOO}";
        QTest::newRow("alter Platzhalter") << eodhd << daily
            << "https://eodhd.com/{KUERZEL}?from={0}" << "{0}";
        QTest::newRow("VON beim Kurs") << yahoo << market
            << "https://yfapi.net/q?symbols={KUERZEL}&from={VON}" << "nur bei Tageswerten";
        QTest::newRow("ZEITRAUM bei EODHD") << eodhd << daily
            << "https://eodhd.com/{KUERZEL}?from={VON}&r={ZEITRAUM}" << "EODHD kennt keinen";
        QTest::newRow("Kuerzel fehlt") << yahoo << market
            << "https://yfapi.net/q?symbols=SAP.DE" << "{KUERZEL}";
        QTest::newRow("VON fehlt") << eodhd << daily
            << "https://eodhd.com/api/eod/{KUERZEL}?fmt=json" << "{VON}";
        QTest::newRow("ZEITRAUM fehlt") << yahoo << daily
            << "https://yfapi.net/v8/finance/chart/{KUERZEL}" << "{ZEITRAUM}";
        QTest::newRow("Schluessel") << eodhd << daily
            << "https://eodhd.com/{KUERZEL}?from={VON}&api_token=abc" << "API-Schlüssel";
        QTest::newRow("Quelle ohne Vorlage") << eodhd << market
            << "https://eodhd.com/api/real-time/{KUERZEL}" << "nicht mit Vorlagen";
    }

    void test_validateTemplate_rejects()
    {
        QFETCH(int, type);
        QFETCH(int, usage);
        QFETCH(QString, tmpl);
        QFETCH(QString, expectedPart);
        const QString error = ShareApiUrl::validateTemplate(
            static_cast<ShareParsingType>(type), static_cast<ShareApiUrl::Usage>(usage), tmpl);
        QVERIFY2(error.contains(expectedPart), qPrintable(error));
    }

    void test_validateTemplate_acceptsOptionalPlaceholders()
    {
        // Jeder Platzhalter des festen Satzes ist erlaubt, Pflicht sind nur
        // die der Quelle (Entscheidung 12.12.2026).
        QVERIFY(ShareApiUrl::validateTemplate(
                    ShareParsingType::ApiEodhd, ShareApiUrl::Usage::DailyValues,
                    QStringLiteral("https://eodhd.com/api/eod/{KUERZEL}?from={VON}&to={BIS}"
                                   "&isin={ISIN}&wkn={WKN}&x={ZUSATZ}")).isEmpty());
    }

    // ── Abruf-URL aus der Vorlage ─────────────────────────────────────────

    void test_buildDailyValuesUrl_share_eodhdTemplate_noData_maximumHistory()
    {
        const ShareApiUrl::Result r = ShareApiUrl::buildDailyValuesUrl(
            dailyShare(ShareParsingType::ApiEodhd, QStringLiteral("EUNL.XETRA")), QDate(), kToday);
        QVERIFY2(r.ok(), qPrintable(r.error));
        QCOMPARE(r.url, QStringLiteral("https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from=1900-01-01"));
    }

    void test_buildDailyValuesUrl_share_eodhdTemplate_startsAtLatestDate()
    {
        const ShareApiUrl::Result r = ShareApiUrl::buildDailyValuesUrl(
            dailyShare(ShareParsingType::ApiEodhd, QStringLiteral("LU1508476725.EUFUND")),
            QDate(2026, 12, 4), kToday);
        QVERIFY2(r.ok(), qPrintable(r.error));
        QCOMPARE(r.url, QStringLiteral(
            "https://eodhd.com/api/eod/LU1508476725.EUFUND?fmt=json&from=2026-12-04"));
    }

    void test_buildDailyValuesUrl_share_ownUrlIgnoredInTemplateMode()
    {
        // Die eigene URL bleibt gespeichert, gilt aber nicht, solange ein
        // Kürzel gesetzt ist.
        const ShareApiUrl::Result r = ShareApiUrl::buildDailyValuesUrl(
            dailyShare(ShareParsingType::ApiEodhd, QStringLiteral("EUNL.XETRA"),
                       QStringLiteral("https://example.com/old?from={0}")),
            QDate(2026, 12, 4), kToday);
        QVERIFY(r.url.startsWith(QStringLiteral("https://eodhd.com/")));
    }

    void test_buildDailyValuesUrl_share_yahooTemplate_periodCodes()
    {
        const ShareObject share = dailyShare(ShareParsingType::ApiYahoo, QStringLiteral("SAP.DE"));
        const QString prefix = QStringLiteral("https://yfapi.net/v8/finance/chart/SAP.DE?range=");
        const QString suffix = QStringLiteral("&region=DE&interval=1d&lang=de&events=div%2Csplit");

        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(share, QDate(), kToday).url,
                 prefix + QStringLiteral("20y") + suffix);
        QCOMPARE(ShareApiUrl::buildDailyValuesUrl(share, QDate(2026, 10, 12), kToday).url,
                 prefix + QStringLiteral("3mo") + suffix);
    }

    void test_buildMarketPriceUrl_share_yahooTemplate()
    {
        const ShareApiUrl::Result r = ShareApiUrl::buildMarketPriceUrl(
            marketShare(ShareParsingType::ApiYahoo, QStringLiteral("AZHB.F")), kToday);
        QVERIFY2(r.ok(), qPrintable(r.error));
        QCOMPARE(r.url, QStringLiteral(
            "https://yfapi.net/v6/finance/quote?region=DE&lang=de&symbols=AZHB.F"));
    }

    void test_buildMarketPriceUrl_share_symbolIsPercentEncoded()
    {
        const ShareApiUrl::Result r = ShareApiUrl::buildMarketPriceUrl(
            marketShare(ShareParsingType::ApiYahoo, QStringLiteral("^GDAXI")), kToday);
        QVERIFY2(r.url.endsWith(QStringLiteral("symbols=%5EGDAXI")), qPrintable(r.url));
    }

    void test_buildUrls_share_withoutSymbol_useOwnUrlAsBefore()
    {
        // Ohne Kürzel: unverändertes Verhalten bis v1.33.1.
        const ShareApiUrl::Result daily = ShareApiUrl::buildDailyValuesUrl(
            dailyShare(ShareParsingType::ApiYahoo, QString(), kYahooTpl), QDate(), kToday);
        QCOMPARE(daily.url, QStringLiteral("https://api.example.com/chart?range=20y"));

        const ShareApiUrl::Result market = ShareApiUrl::buildMarketPriceUrl(
            marketShare(ShareParsingType::ApiOnVista, QString(),
                        QStringLiteral("https://example.com/q?a=1&amp;b=2")), kToday);
        QVERIFY(market.ok());
        QCOMPARE(market.url, QStringLiteral("https://example.com/q?a=1&b=2"));

        // Leere eigene Kurs-URL war nie ein Fehler vor dem Abruf.
        QVERIFY(ShareApiUrl::buildMarketPriceUrl(
                    marketShare(ShareParsingType::Regex, QString()), kToday).ok());
    }

    void test_buildDailyValuesUrl_share_emptyOwnUrl_isReported()
    {
        const ShareApiUrl::Result r = ShareApiUrl::buildDailyValuesUrl(
            dailyShare(ShareParsingType::ApiEodhd, QString()), QDate(), kToday);
        QVERIFY(!r.ok());
        QCOMPARE(r.error, QStringLiteral("Ungültige Tageswerte-URL"));
    }

    void test_buildUrls_share_symbolForSourceWithoutTemplate_isError()
    {
        const ShareApiUrl::Result r = ShareApiUrl::buildDailyValuesUrl(
            dailyShare(ShareParsingType::Regex, QStringLiteral("XYZ")), QDate(), kToday);
        QVERIFY(!r.ok());
        QVERIFY2(r.error.contains(QStringLiteral("nicht mit Vorlagen")), qPrintable(r.error));
    }

    void test_fillTemplate_allPlaceholders()
    {
        ShareObject share = dailyShare(ShareParsingType::ApiYahoo, QStringLiteral("SAP.DE"));
        share.setDailyValuesExtra(QStringLiteral("9385"));
        const ShareApiUrl::Result r = ShareApiUrl::fillTemplate(
            ShareParsingType::ApiYahoo, ShareApiUrl::Usage::DailyValues,
            QStringLiteral("https://example.com/{KUERZEL}/{ZUSATZ}?isin={ISIN}&wkn={WKN}"
                           "&r={ZEITRAUM}&von={VON}&bis={BIS}"),
            share, QDate(2026, 12, 4), kToday);
        QVERIFY2(r.ok(), qPrintable(r.error));
        QCOMPARE(r.url, QStringLiteral(
            "https://example.com/SAP.DE/9385?isin=LU1508476725&wkn=A2DR2M"
            "&r=1mo&von=2026-12-04&bis=2026-12-12"));
    }

    void test_fillTemplate_missingExtra_isError()
    {
        const ShareApiUrl::Result r = ShareApiUrl::fillTemplate(
            ShareParsingType::ApiYahoo, ShareApiUrl::Usage::DailyValues,
            QStringLiteral("https://example.com/{KUERZEL}/{ZUSATZ}?r={ZEITRAUM}"),
            dailyShare(ShareParsingType::ApiYahoo, QStringLiteral("SAP.DE")), QDate(), kToday);
        QVERIFY(!r.ok());
        QVERIFY2(r.error.contains(QStringLiteral("Zusatz")), qPrintable(r.error));
    }

    // ── Eingabeprüfung der Dialoge ────────────────────────────────────────

    void test_checkTemplateInput()
    {
        using ShareApiUrl::Usage;
        QVERIFY(ShareApiUrl::checkTemplateInput(ShareParsingType::ApiEodhd, Usage::DailyValues,
                                                QStringLiteral("EUNL.XETRA"), QString()).isEmpty());

        const QString empty = ShareApiUrl::checkTemplateInput(
            ShareParsingType::ApiEodhd, Usage::DailyValues, QStringLiteral("  "), QString());
        QVERIFY2(empty.startsWith(QStringLiteral("Tageswerte: Bitte das Kürzel")), qPrintable(empty));

        const QString blank = ShareApiUrl::checkTemplateInput(
            ShareParsingType::ApiYahoo, Usage::MarketPrice, QStringLiteral("SAP DE"), QString());
        QVERIFY2(blank.startsWith(QStringLiteral("Kurs: ")) && blank.contains(QStringLiteral("Leerzeichen")),
                 qPrintable(blank));

        const QString url = ShareApiUrl::checkTemplateInput(
            ShareParsingType::ApiYahoo, Usage::MarketPrice,
            QStringLiteral("https://yfapi.net/x"), QString());
        QVERIFY2(url.contains(QStringLiteral("eigene URL")), qPrintable(url));

        const QString noTemplate = ShareApiUrl::checkTemplateInput(
            ShareParsingType::ApiOnVista, Usage::DailyValues, QStringLiteral("X"), QString());
        QVERIFY2(noTemplate.contains(QStringLiteral("nicht mit Vorlagen")), qPrintable(noTemplate));
    }

    // ── Kürzel aus einer eigenen URL (Umstell-Hinweis) ────────────────────

    void test_extractSymbol_data()
    {
        QTest::addColumn<int>("type");
        QTest::addColumn<int>("usage");
        QTest::addColumn<QString>("storedUrl");
        QTest::addColumn<QString>("expected");

        const int yahoo  = int(ShareParsingType::ApiYahoo);
        const int eodhd  = int(ShareParsingType::ApiEodhd);
        const int onvista = int(ShareParsingType::ApiOnVista);
        const int market = int(ShareApiUrl::Usage::MarketPrice);
        const int daily  = int(ShareApiUrl::Usage::DailyValues);

        QTest::newRow("EODHD wie bisher gespeichert") << eodhd << daily
            << "https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from={0}" << "EUNL.XETRA";
        QTest::newRow("EODHD ohne fmt") << eodhd << daily
            << "https://eodhd.com/api/eod/LU1508476725.EUFUND?from={0}" << "LU1508476725.EUFUND";
        QTest::newRow("EODHD mit &amp;") << eodhd << daily
            << "https://eodhd.com/api/eod/MSF.XETRA?fmt=json&amp;from={0}" << "MSF.XETRA";
        QTest::newRow("EODHD zusaetzlicher Parameter") << eodhd << daily
            << "https://eodhd.com/api/eod/MSF.XETRA?fmt=json&period=w&from={0}" << "";
        QTest::newRow("EODHD ohne Startdatum") << eodhd << daily
            << "https://eodhd.com/api/eod/MSF.XETRA?fmt=json" << "";
        QTest::newRow("anderer Host") << eodhd << daily
            << "https://example.com/api/eod/MSF.XETRA?fmt=json&from={0}" << "";
        QTest::newRow("Yahoo Kurs") << yahoo << market
            << "https://yfapi.net/v6/finance/quote?region=DE&lang=de&symbols=AZHB.F" << "AZHB.F";
        QTest::newRow("Yahoo Kurs andere Reihenfolge") << yahoo << market
            << "https://yfapi.net/v6/finance/quote?symbols=AZHB.F&lang=de&region=DE" << "AZHB.F";
        QTest::newRow("Yahoo Tageswerte mit %1") << yahoo << daily
            << "https://yfapi.net/v8/finance/chart/SAP.DE?range=%1&region=DE&interval=1d"
               "&lang=de&events=div%2Csplit" << "SAP.DE";
        QTest::newRow("OnVista hat keine Vorlage") << onvista << daily
            << "https://api.onvista.de/api/v1/instruments/STOCK/1/eod_history?from={0}" << "";
        QTest::newRow("EODHD Kurs hat keine Vorlage") << eodhd << market
            << "https://eodhd.com/api/real-time/EUNL.XETRA?fmt=json" << "";
        QTest::newRow("leer") << eodhd << daily << "" << "";
    }

    // ── Abweichende Vorlagen aus der settings.ini (v1.35.0) ───────────────

    void test_storeTemplate_onlyDeviationIsStored()
    {
        using ShareApiUrl::Usage;
        const QString custom =
            QStringLiteral("https://eodhd.com/api/eod/{KUERZEL}?fmt=json&period=d&from={VON}");

        ShareApiUrl::storeTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues, custom);
        QVERIFY(ShareApiUrl::isCustomTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues));
        QCOMPARE(AppSettings::instance().apiUrlTemplate(QStringLiteral("Eodhd"),
                                                        QStringLiteral("DailyValuesUrl")),
                 custom);
        QCOMPARE(ShareApiUrl::effectiveTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues),
                 custom);

        // Der Standard selbst wird nicht gespeichert, sondern entfernt den Eintrag.
        ShareApiUrl::storeTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues,
            ShareApiUrl::defaultTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues));
        QVERIFY(!ShareApiUrl::isCustomTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues));
        QVERIFY(AppSettings::instance().apiUrlTemplate(QStringLiteral("Eodhd"),
                                                       QStringLiteral("DailyValuesUrl")).isEmpty());
    }

    void test_storeTemplate_sourceWithoutTemplate_isIgnored()
    {
        ShareApiUrl::storeTemplate(ShareParsingType::ApiOnVista, ShareApiUrl::Usage::DailyValues,
                                   QStringLiteral("https://example.com/{KUERZEL}?from={VON}"));
        QVERIFY(ShareApiUrl::effectiveTemplate(ShareParsingType::ApiOnVista,
                                               ShareApiUrl::Usage::DailyValues).isEmpty());
    }

    void test_customTemplate_isUsedForAllSharesWithSymbol()
    {
        // Kern der Anforderung: eine geänderte zentrale Vorlage wirkt überall.
        ShareApiUrl::storeTemplate(ShareParsingType::ApiYahoo, ShareApiUrl::Usage::MarketPrice,
            QStringLiteral("https://query1.example.com/quote?symbols={KUERZEL}&region=DE"));
        for (const QString& symbol : { QStringLiteral("AZHB.F"), QStringLiteral("SAP.DE") }) {
            const ShareApiUrl::Result r = ShareApiUrl::buildMarketPriceUrl(
                marketShare(ShareParsingType::ApiYahoo, symbol), kToday);
            QVERIFY2(r.ok(), qPrintable(r.error));
            QCOMPARE(r.url, QStringLiteral("https://query1.example.com/quote?symbols=%1&region=DE")
                                .arg(symbol));
        }
        // Eine eigene URL bleibt davon unberührt.
        QCOMPARE(ShareApiUrl::buildMarketPriceUrl(
                     marketShare(ShareParsingType::ApiYahoo, QString(),
                                 QStringLiteral("https://yfapi.net/mine")), kToday).url,
                 QStringLiteral("https://yfapi.net/mine"));
    }

    void test_invalidStoredTemplate_isReportedAtBuild()
    {
        // Von Hand in der settings.ini kaputt gemacht: Fehler vor dem Abruf.
        AppSettings::instance().setApiUrlTemplate(QStringLiteral("Eodhd"),
                                                  QStringLiteral("DailyValuesUrl"),
                                                  QStringLiteral("https://eodhd.com/api/eod/x"));
        const ShareApiUrl::Result r = ShareApiUrl::buildDailyValuesUrl(
            dailyShare(ShareParsingType::ApiEodhd, QStringLiteral("EUNL.XETRA")), QDate(), kToday);
        QVERIFY(!r.ok());
        QVERIFY2(r.error.contains(QStringLiteral("ungültig")), qPrintable(r.error));
    }

    void test_validateTemplate_rejectsStoredKeyText()
    {
        const QString error = ShareApiUrl::validateTemplate(
            ShareParsingType::ApiEodhd, ShareApiUrl::Usage::DailyValues,
            QStringLiteral("https://eodhd.com/api/eod/{KUERZEL}?from={VON}&k=abc123secret"),
            QStringLiteral("abc123secret"));
        QVERIFY2(error.contains(QStringLiteral("API-Schlüssel")), qPrintable(error));
    }

    // ── Vorschau mit maskiertem Schlüssel (v1.35.0, 13.12.2026) ──────────

    void test_maskedPreviewUrl_queryKeyAppendedLikeParser()
    {
        // EODHD: api_token hinten, wie Parser::addQueryItem() — mit "***".
        QCOMPARE(ShareApiSource::maskedPreviewUrl(ShareParsingType::ApiEodhd,
                     QStringLiteral("https://eodhd.com/api/eod/LU1508476725.EUFUND?fmt=json&from=2025-12-13")),
                 QStringLiteral("https://eodhd.com/api/eod/LU1508476725.EUFUND?fmt=json"
                                "&from=2025-12-13&api_token=***"));
        QCOMPARE(ShareApiSource::maskedPreviewUrl(ShareParsingType::ApiEodhd,
                     QStringLiteral("https://eodhd.com/api/eod/X")),
                 QStringLiteral("https://eodhd.com/api/eod/X?api_token=***"));
    }

    void test_maskedPreviewUrl_headerKeySources_unchanged()
    {
        const QString url = QStringLiteral("https://yfapi.net/v6/finance/quote?symbols=AZHB.F");
        QCOMPARE(ShareApiSource::maskedPreviewUrl(ShareParsingType::ApiYahoo, url), url);
        QCOMPARE(ShareApiSource::maskedPreviewUrl(ShareParsingType::ApiOnVista, url), url);
        QVERIFY(ShareApiSource::maskedPreviewUrl(ShareParsingType::ApiEodhd, QString()).isEmpty());
        QVERIFY(ShareApiSource::previewKeyHint(ShareParsingType::ApiYahoo)
                    .contains(QStringLiteral("X-API-KEY")));
        QVERIFY(ShareApiSource::previewKeyHint(ShareParsingType::ApiEodhd)
                    .contains(QStringLiteral("api_token=***")));
    }

    void test_customTemplate_extractSymbolUsesIt()
    {
        ShareApiUrl::storeTemplate(ShareParsingType::ApiYahoo, ShareApiUrl::Usage::MarketPrice,
            QStringLiteral("https://query1.example.com/quote?symbols={KUERZEL}"));
        QCOMPARE(ShareApiUrl::extractSymbol(ShareParsingType::ApiYahoo,
                                            ShareApiUrl::Usage::MarketPrice,
                                            QStringLiteral("https://query1.example.com/quote?symbols=SAP.DE")),
                 QStringLiteral("SAP.DE"));
    }

    void test_extractSymbol()
    {
        QFETCH(int, type);
        QFETCH(int, usage);
        QFETCH(QString, storedUrl);
        QFETCH(QString, expected);
        QCOMPARE(ShareApiUrl::extractSymbol(static_cast<ShareParsingType>(type),
                                            static_cast<ShareApiUrl::Usage>(usage), storedUrl),
                 expected);
    }

    // ── Devisenkurse (v1.42.0, Tageswerte in Fremdwährung) ────────────────

    void test_fxRateSymbol()
    {
        QCOMPARE(ShareApiUrl::fxRateSymbol(QStringLiteral("USD")), QStringLiteral("EURUSD.FOREX"));
        QCOMPARE(ShareApiUrl::fxRateSymbol(QStringLiteral(" gbp ")), QStringLiteral("EURGBP.FOREX"));
    }

    void test_buildFxRatesUrl_defaultTemplate()
    {
        const ShareApiUrl::Result r =
            ShareApiUrl::buildFxRatesUrl(QStringLiteral("USD"), QDate(2026, 11, 27), kToday);
        QVERIFY2(r.ok(), qPrintable(r.error));
        QCOMPARE(r.url, QStringLiteral("https://eodhd.com/api/eod/EURUSD.FOREX?fmt=json&from=2026-11-27"));
    }

    void test_buildFxRatesUrl_usesCustomEodhdTemplate()
    {
        // Eine geänderte EODHD-Vorlage gilt auch für die Devisenkurse.
        ShareApiUrl::storeTemplate(ShareParsingType::ApiEodhd, ShareApiUrl::Usage::DailyValues,
            QStringLiteral("https://eu.eodhd.com/api/eod/{KUERZEL}?fmt=json&from={VON}&to={BIS}"));
        const ShareApiUrl::Result r =
            ShareApiUrl::buildFxRatesUrl(QStringLiteral("GBP"), QDate(2026, 12, 1), kToday);
        QVERIFY2(r.ok(), qPrintable(r.error));
        QCOMPARE(r.url, QStringLiteral("https://eu.eodhd.com/api/eod/EURGBP.FOREX?fmt=json"
                                       "&from=2026-12-01&to=2026-12-12"));
    }

    void test_buildFxRatesUrl_templateWithIsin_fallsBackToDefault()
    {
        // Ein Devisenkurs hat keine ISIN: statt eines Fehlers gilt die
        // eingebaute Vorlage.
        ShareApiUrl::storeTemplate(ShareParsingType::ApiEodhd, ShareApiUrl::Usage::DailyValues,
            QStringLiteral("https://eodhd.com/api/eod/{KUERZEL}?fmt=json&from={VON}&isin={ISIN}"));
        const ShareApiUrl::Result r =
            ShareApiUrl::buildFxRatesUrl(QStringLiteral("USD"), QDate(2026, 11, 27), kToday);
        QVERIFY2(r.ok(), qPrintable(r.error));
        QCOMPARE(r.url, QStringLiteral("https://eodhd.com/api/eod/EURUSD.FOREX?fmt=json&from=2026-11-27"));
    }
};

int main(int argc, char* argv[])
{
    // Seit v1.35.0 mit QCoreApplication: AppSettings (QObject-Singleton)
    // liest und schreibt die Sandbox-INI. Keine Widgets.
    QCoreApplication app(argc, argv);
    QLocale::setDefault(QLocale::German);

    TestShareApiUrl t;
    return QTest::qExec(&t, argc, argv);
}

#include "tst_shareapiurl.moc"
