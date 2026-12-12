// MIT License
// Copyright (c) 2021 nessie1980 (nessie1980@gmx.de)
#include <QtTest>
#include "DataTypes.h"
#include "ParsingValues.h"
#include "Parser.h"
#include "JsonObjects/OnVistaObjects.h"
#include "JsonObjects/YahooObjects.h"
#include "JsonObjects/EodhdObjects.h"
#include "FakeNetworkAccessManager.h"

using namespace ParserLib;

class TestParser : public QObject
{
    Q_OBJECT

private slots:

    // ── DataTypes ─────────────────────────────────────────────────────────
    void test_parsingValues_text_mode()
    {
        RegExList rules;
        rules["Price"] = RegExElement{ R"((\d+[.,]\d+))", 0, false, {} };

        ParsingValues pv("Kurs: 123,45 EUR", "UTF-8", rules);

        QCOMPARE(pv.loadingType(), LoadType::Text);
        QCOMPARE(pv.parsingType(), ParsingType::Regex);
        QVERIFY(pv.isValid());
        QCOMPARE(pv.parsingText(), QString("Kurs: 123,45 EUR"));
    }

    void test_parsingValues_web_mode()
    {
        RegExList rules;
        rules["Price"] = RegExElement{ R"((\d+[.,]\d+))", 0, false, {} };

        ParsingValues pv(QUrl("https://example.com"), "UTF-8", rules);

        QCOMPARE(pv.loadingType(), LoadType::Web);
        QVERIFY(pv.isValid());
    }

    void test_parsingValues_invalid_url()
    {
        // QUrl is permissive — an empty URL is reliably invalid
        ParsingValues pv(QUrl(), QString(), "UTF-8", ParsingType::OnVistaRealTime);
        QVERIFY(!pv.isValid());
    }

    // ── Regex parsing (Text mode — synchronous, no network) ─────────────────
    void test_regex_parsing_text_mode()
    {
        RegExList rules;
        rules["Price"] = RegExElement{ R"((\d+[.,]\d+))", 0, false, {} };

        ParsingValues pv("Kurs: 123,45 EUR", "UTF-8", rules);

        Parser parser;
        parser.setParsingValues(pv);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        QVERIFY(parser.startParsing());

        // Text mode is synchronous — result is available immediately
        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::Finished);
        QVERIFY(lastState.searchResult.contains("Price"));
        QCOMPARE(lastState.searchResult["Price"].first(), QString("123,45"));
    }

    void test_regex_parsing_all_matches()
    {
        RegExList rules;
        // foundPosition = -1 → collect all matches
        rules["Prices"] = RegExElement{ R"((\d+[.,]\d+))", -1, false, {} };

        ParsingValues pv("100,00 und 200,50 und 300,75", "UTF-8", rules);

        Parser parser;
        parser.setParsingValues(pv);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        parser.startParsing();

        QCOMPARE(lastState.searchResult["Prices"].size(), 3);
        QCOMPARE(lastState.searchResult["Prices"][0], QString("100,00"));
        QCOMPARE(lastState.searchResult["Prices"][2], QString("300,75"));
    }

    void test_regex_no_match_result_empty_false()
    {
        RegExList rules;
        rules["Missing"] = RegExElement{ R"(XYZNOTFOUND(\d+))", 0, false, {} };

        ParsingValues pv("some text without match", "UTF-8", rules);

        Parser parser;
        parser.setParsingValues(pv);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        parser.startParsing();

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::ParsingFailed);
    }

    void test_regex_no_match_result_empty_true()
    {
        RegExList rules;
        // resultEmpty = true → missing match is allowed
        rules["Optional"] = RegExElement{ R"(XYZNOTFOUND(\d+))", 0, true, {} };

        ParsingValues pv("some text", "UTF-8", rules);

        Parser parser;
        parser.setParsingValues(pv);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        parser.startParsing();

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::Finished);
    }

    // Renamed from the former "test_start_fails_when_busy" (07.07.2026):
    // the body only ever exercised the NoRegexListGiven guard, never busy
    // behaviour — the old name and its "can't easily test without a real
    // network" comment were both inaccurate leftovers. The name now matches
    // what the test actually verifies. A real busy-guard test now exists
    // below (test_start_fails_when_busy_viaFakeNetwork), made possible by
    // the FakeNetworkAccessManager test seam introduced together with this
    // rename.
    void test_start_fails_when_noRegexListGiven()
    {
        RegExList rules;
        rules["P"] = RegExElement{ R"((\d+))", 0, false, {} };
        ParsingValues pv(QUrl("https://example.com"), "UTF-8", rules);

        Parser parser;
        parser.setParsingValues(pv);

        ParsingValues empty(QUrl("https://example.com"), "UTF-8", RegExList{});
        parser.setParsingValues(empty);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        QVERIFY(!parser.startParsing()); // NoRegexListGiven
        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::NoRegexListGiven);
    }

    // ── Regression: reentrancy bugfix 05.07.2026 ───────────────────────────
    //
    // Bug: "Alle aktualisieren" chains directly from one share's finished
    // callback into startRefreshForShare() for the next share, reusing the
    // SAME Parser instance (m_parserDailyValues / m_parserMarketValues in
    // MainWindow). Parser::finish() used to reset m_busy AFTER emitting the
    // Finished signal, but that emit is a synchronous, direct call — so the
    // reentrant startParsing() call for the next share ran while m_busy was
    // still true and was rejected with BusyFailed (-2). This only showed up
    // for "Alle aktualisieren" (chained calls), never for a single
    // "Aktualisieren" (no chaining) — matching the reported symptom exactly.
    //
    // This test exercises the fix via Text mode (synchronous, no network
    // needed to trigger the reentrancy). See
    // test_reentrant_start_from_finished_signal_succeeds_viaFakeNetwork below
    // for the same regression reproduced through the actual Web-mode code
    // path used in production.
    void test_reentrant_start_from_finished_signal_succeeds()
    {
        RegExList rules;
        rules["Price"] = RegExElement{ R"((\d+[.,]\d+))", 0, false, {} };

        ParsingValues pvFirst("Kurs: 100,00 EUR", "UTF-8", rules);
        ParsingValues pvSecond("Kurs: 200,00 EUR", "UTF-8", rules);

        Parser parser;
        parser.setParsingValues(pvFirst);

        bool            reentrantAttempted   = false;
        bool            reentrantStartResult = false;
        ParserInfoState finalState;

        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            // Simulate MainWindow::onRefreshShareFinished() chaining straight
            // into startRefreshForShare() for the next share, from within the
            // Finished callback of the current share.
            if (s.lastErrorCode == ParserErrorCode::Finished && !reentrantAttempted) {
                reentrantAttempted = true;
                parser.setParsingValues(pvSecond);
                reentrantStartResult = parser.startParsing();
            }
            if (reentrantAttempted)
                finalState = s;
        });

        QVERIFY(parser.startParsing());

        QVERIFY2(reentrantStartResult,
                 "Reentrant startParsing() called from within the Finished "
                 "callback must succeed. A 'false' result here reproduces the "
                 "BusyFailed (-2) regression from 'Alle aktualisieren'.");
        QCOMPARE(finalState.lastErrorCode, ParserErrorCode::Finished);
        QVERIFY(finalState.searchResult.contains("Price"));
        QCOMPARE(finalState.searchResult["Price"].first(), QString("200,00"));
        QVERIFY(!parser.isBusy());
    }

    // ── Web mode via FakeNetworkAccessManager (Parser-Mocking-Infrastruktur) ─
    //
    // These tests exercise the full web-download code path — createRequest(),
    // downloadProgress, finished, onDownloadFinished's dispatch by
    // ParsingType — without any real network access, using the
    // QNetworkAccessManager injected via the
    // Parser(QNetworkAccessManager*, QObject*) constructor added 07.07.2026.
    // See FakeNetworkAccessManager.h for the mocking approach and its
    // ownership contract.

    void test_webMode_regexParsing_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://example.com/quote");
        fakeNam.setResponse(url, QByteArrayLiteral("Kurs: 123,45 EUR"));

        RegExList rules;
        rules["Price"] = RegExElement{ R"((\d+[.,]\d+))", 0, false, {} };
        ParsingValues pv(url, "UTF-8", rules);

        Parser parser(&fakeNam);
        parser.setParsingValues(pv);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        // One event-loop turn resolves the fake reply's queued finished()
        // signal; the subsequent regex dispatch through to Finished runs
        // synchronously within that same turn.
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::Finished);
        QVERIFY(lastState.searchResult.contains("Price"));
        QCOMPARE(lastState.searchResult["Price"].first(), QString("123,45"));
        QCOMPARE(fakeNam.requestCount(), 1);
        QCOMPARE(fakeNam.lastRequestedUrl(), url);
        QVERIFY(!parser.isBusy());
    }

    void test_webMode_onVistaRealTime_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://api.onvista.de/api/v1/instruments/STOCK/x/quote");
        fakeNam.setResponse(url, R"({
            "price": 142.56,
            "previousLast": 140.12,
            "isoCurrency": "EUR",
            "idNotation": 12345,
            "idCurrency": 1,
            "datetimePrice": {
                "localTime": "2024-01-15T10:30:00",
                "localTimeZone": "Europe/Berlin",
                "utcTimeStamp": 1705315800
            }
        })");

        ParsingValues pv(url, QString(), "UTF-8", ParsingType::OnVistaRealTime);

        Parser parser(&fakeNam);
        parser.setParsingValues(pv);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::Finished);
        QCOMPARE(lastState.searchResult["Currency"].first(), QString("EUR"));
        QCOMPARE(lastState.searchResult["Price"].first(), QString("142.5600"));
    }

    void test_webMode_yahooHistory_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://query1.finance.yahoo.com/v8/finance/chart/X");
        fakeNam.setResponse(url, R"({
            "chart": {
                "result": [{
                    "timestamp": [1705315800, 1705402200],
                    "indicators": {
                        "quote": [{
                            "open":   [140.0, 142.0],
                            "close":  [141.5, 143.0],
                            "high":   [142.0, 144.0],
                            "low":    [139.0, 141.0],
                            "volume": [100000, 120000]
                        }]
                    }
                }]
            }
        })");

        ParsingValues pv(url, QString(), "UTF-8", ParsingType::YahooHistoryData);

        Parser parser(&fakeNam);
        parser.setParsingValues(pv);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::Finished);
        QCOMPARE(lastState.dailyValuesList.size(), 2);
        QCOMPARE(lastState.dailyValuesList.first().closingPrice, 141.5);
    }

    void test_webMode_networkError_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://example.com/down");
        fakeNam.setError(url, QNetworkReply::HostNotFoundError,
                         QStringLiteral("host not found"));

        RegExList rules;
        rules["Price"] = RegExElement{ R"((\d+[.,]\d+))", 0, false, {} };
        ParsingValues pv(url, "UTF-8", rules);

        Parser parser(&fakeNam);
        parser.setParsingValues(pv);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::NetworkError);
        QVERIFY(!parser.isBusy());
    }

    void test_start_fails_when_busy_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://example.com/quote");
        fakeNam.setResponse(url, QByteArrayLiteral("Kurs: 123,45 EUR"));

        RegExList rules;
        rules["Price"] = RegExElement{ R"((\d+[.,]\d+))", 0, false, {} };
        ParsingValues pv(url, "UTF-8", rules);

        Parser parser(&fakeNam);
        parser.setParsingValues(pv);

        // First call starts the (fake) download and returns true — the fake
        // reply only resolves on the next event-loop turn, so the Parser is
        // genuinely still busy right here, unlike the old text-mode-only
        // "busy" test which never actually reached this state.
        QVERIFY(parser.startParsing());
        QVERIFY(parser.isBusy());

        ParserInfoState busyState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            busyState = s;
        });

        QVERIFY(!parser.startParsing()); // BusyFailed
        QCOMPARE(busyState.lastErrorCode, ParserErrorCode::BusyFailed);

        // Let the first (still in-flight) request finish so it doesn't leak
        // into the next test via a dangling QTimer callback.
        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(spy.wait(1000));
    }

    // ── Regression: reentrancy bugfix 05.07.2026 — Web mode via fake network ─
    //
    // Same scenario as test_reentrant_start_from_finished_signal_succeeds
    // above, but reproduced through the actual Web-mode code path
    // (createRequest() -> onDownloadFinished() -> doRegexParsing() ->
    // finish()) that MainWindow's m_parserDailyValues/m_parserMarketValues
    // use in production, instead of the Text-mode shortcut. Confirms the
    // fix holds end-to-end, not just for the synchronous Text-mode path.
    void test_reentrant_start_from_finished_signal_succeeds_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl urlFirst("https://example.com/first");
        const QUrl urlSecond("https://example.com/second");
        fakeNam.setResponse(urlFirst,  QByteArrayLiteral("Kurs: 100,00 EUR"));
        fakeNam.setResponse(urlSecond, QByteArrayLiteral("Kurs: 200,00 EUR"));

        RegExList rules;
        rules["Price"] = RegExElement{ R"((\d+[.,]\d+))", 0, false, {} };
        ParsingValues pvFirst(urlFirst, "UTF-8", rules);
        ParsingValues pvSecond(urlSecond, "UTF-8", rules);

        Parser parser(&fakeNam);
        parser.setParsingValues(pvFirst);

        bool            reentrantAttempted   = false;
        bool            reentrantStartResult = false;
        ParserInfoState finalState;

        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            if (s.lastErrorCode == ParserErrorCode::Finished && !reentrantAttempted) {
                reentrantAttempted = true;
                parser.setParsingValues(pvSecond);
                reentrantStartResult = parser.startParsing();
            }
            if (reentrantAttempted && s.lastErrorCode == ParserErrorCode::Finished)
                finalState = s;
        });

        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        // Pump the event loop until the chained second request has also
        // resolved (two fake downloads worth of queued callbacks).
        QVERIFY(spy.wait(1000));
        if (finalState.lastErrorCode != ParserErrorCode::Finished)
            QVERIFY(spy.wait(1000));

        QVERIFY2(reentrantStartResult,
                 "Reentrant startParsing() from within the Finished callback "
                 "must succeed in Web mode too — a 'false' result here "
                 "reproduces the BusyFailed (-2) regression from 'Alle "
                 "aktualisieren' via the actual production code path.");
        QCOMPARE(finalState.lastErrorCode, ParserErrorCode::Finished);
        QVERIFY(finalState.searchResult.contains("Price"));
        QCOMPARE(finalState.searchResult["Price"].first(), QString("200,00"));
        QCOMPARE(fakeNam.requestCount(), 2);
        QVERIFY(!parser.isBusy());
    }

    // ── JSON Objects (direct — no Parser/network involved) ─────────────────
    void test_onvista_realtime_json_parsing()
    {
        const QByteArray json = R"({
            "price": 142.56,
            "previousLast": 140.12,
            "isoCurrency": "EUR",
            "idNotation": 12345,
            "idCurrency": 1,
            "datetimePrice": {
                "localTime": "2024-01-15T10:30:00",
                "localTimeZone": "Europe/Berlin",
                "utcTimeStamp": 1705315800
            }
        })";

        const auto rt = JsonObjects::OnVista::RealTimeData::fromJson(json);

        QCOMPARE(rt.isoCurrency, QString("EUR"));
        QVERIFY(qAbs(rt.price - 142.56f) < 0.001f);
        QVERIFY(qAbs(rt.previousLast - 140.12f) < 0.001f);
    }

    void test_onvista_history_json_parsing()
    {
        const QByteArray json = R"({
            "datetimeLast": [1705315800, 1705402200],
            "first":  [140.0, 142.0],
            "last":   [141.5, 143.0],
            "high":   [142.0, 144.0],
            "low":    [139.0, 141.0],
            "volume": [100000.0, 120000.0]
        })";

        const auto hist = JsonObjects::OnVista::HistoryData::fromJson(json);

        QVERIFY(!hist.isEmpty());
        QVERIFY(hist.isValid());
        QCOMPARE(hist.datetimeLast.size(), 2);
        QVERIFY(qAbs(hist.first[0] - 140.0f) < 0.001f);
    }

    void test_yahoo_history_json_parsing()
    {
        const QByteArray json = R"({
            "chart": {
                "result": [{
                    "timestamp": [1705315800, 1705402200],
                    "indicators": {
                        "quote": [{
                            "open":   [140.0, 142.0],
                            "close":  [141.5, 143.0],
                            "high":   [142.0, 144.0],
                            "low":    [139.0, 141.0],
                            "volume": [100000, 120000]
                        }]
                    }
                }]
            }
        })";

        const auto hist = JsonObjects::Yahoo::HistoryData::fromJson(json);

        QVERIFY(hist.isValid());
        QCOMPARE(hist.results.first().timestamps.size(), 2);
        QVERIFY(qAbs(hist.results.first().quotes.first().close[0] - 141.5) < 0.001);
    }

    // ─────────────────────────────────────────────────────────────────────
    // EODHD (Parser 1.1.0 / App v1.33.0)
    // ─────────────────────────────────────────────────────────────────────
    //
    // Testdaten sind gekürzte echte Antworten von eodhd.com vom 11.12.2026
    // (ETF EUNL.XETRA und Fonds DE0009848119.EUFUND). Schlusskurse mit
    // genau zwei Nachkommastellen gewählt, damit die 2-Stellen-Rundung des
    // Parsers (wie bei OnVista/Yahoo) die erwarteten Werte nicht verschiebt.

    static QByteArray eodhdEtfJson()
    {
        return QByteArrayLiteral(R"([
            {"date":"2026-12-02","open":129.8,"high":130.76,"low":129.7,"close":130.52,"adjusted_close":130.52,"volume":200496},
            {"date":"2026-12-08","open":128.32,"high":128.705,"low":127.49,"close":127.59,"adjusted_close":127.59,"volume":186010}
        ])");
    }

    void test_eodhd_history_json_parsing()
    {
        const auto hist = JsonObjects::Eodhd::HistoryData::fromJson(eodhdEtfJson());

        QVERIFY(hist.isValid());
        QCOMPARE(hist.entries.size(), 2);
        QCOMPARE(hist.entries[0].date, QDate(2026, 12, 2));
        QCOMPARE(hist.entries[1].date, QDate(2026, 12, 8));
        QCOMPARE(hist.entries[0].close, 130.52);
        QCOMPARE(hist.entries[0].high,  130.76);
        QCOMPARE(hist.entries[0].volume, 200496.0);
    }

    void test_eodhd_history_json_fund_oneValuePerDay()
    {
        // Fonds: ein Rücknahmepreis pro Tag, open = high = low = close, volume 0.
        const QByteArray json = R"([
            {"date":"2026-12-09","open":177.13,"high":177.13,"low":177.13,"close":177.13,"adjusted_close":177.13,"volume":0}
        ])";
        const auto hist = JsonObjects::Eodhd::HistoryData::fromJson(json);

        QVERIFY(hist.isValid());
        QCOMPARE(hist.entries.size(), 1);
        QCOMPARE(hist.entries[0].close, 177.13);
        QCOMPARE(hist.entries[0].low,   177.13);
        QCOMPARE(hist.entries[0].volume, 0.0);
    }

    void test_eodhd_history_json_usesClose_notAdjustedClose()
    {
        // spm-qt rechnet Splits selbst um (Beleg-Wahrheit) — ein bereits
        // bereinigter Kurs würde den Split doppelt anwenden.
        const QByteArray json = R"([
            {"date":"2026-12-10","open":410.0,"high":412.0,"low":408.0,"close":410.5,"adjusted_close":205.25,"volume":1000}
        ])";
        const auto hist = JsonObjects::Eodhd::HistoryData::fromJson(json);

        QVERIFY(hist.isValid());
        QCOMPARE(hist.entries[0].close, 410.5);
    }

    void test_eodhd_history_json_emptyArray_isValid()
    {
        // Leeres Array = "keine Handelstage im Zeitraum" (z. B. Abruf am
        // Wochenende), KEIN Fehler.
        const auto hist = JsonObjects::Eodhd::HistoryData::fromJson("[]");
        QVERIFY(hist.isValid());
        QVERIFY(hist.entries.isEmpty());
    }

    void test_eodhd_history_json_errorBodies_areInvalid()
    {
        QVERIFY(!JsonObjects::Eodhd::HistoryData::fromJson("Unauthenticated").isValid());
        QVERIFY(!JsonObjects::Eodhd::HistoryData::fromJson(R"({"message":"Ticker not found"})").isValid());
        QVERIFY(!JsonObjects::Eodhd::HistoryData::fromJson(QByteArray()).isValid());
    }

    void test_eodhd_history_json_entryWithoutDate_isSkipped()
    {
        const QByteArray json = R"([
            {"date":"","close":1.0},
            {"date":"2026-12-02","close":130.52}
        ])";
        const auto hist = JsonObjects::Eodhd::HistoryData::fromJson(json);
        QVERIFY(hist.isValid());
        QCOMPARE(hist.entries.size(), 1);
        QCOMPARE(hist.entries[0].date, QDate(2026, 12, 2));
    }

    void test_webMode_eodhdHistory_apiKeyAsQueryParameter_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl templateUrl(QStringLiteral(
            "https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from=2026-12-01"));
        const QUrl requestUrl(QStringLiteral(
            "https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from=2026-12-01&api_token=secret-key"));
        fakeNam.setResponse(requestUrl, eodhdEtfJson());

        ParsingValues pv(templateUrl, QStringLiteral("secret-key"), "UTF-8",
                         ParsingType::EodhdHistoryData, QStringLiteral("api_token"));

        Parser parser(&fakeNam);
        parser.setParsingValues(pv);

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });

        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::Finished);
        QCOMPARE(lastState.dailyValuesList.size(), 2);
        QCOMPARE(lastState.dailyValuesList.first().date, QDate(2026, 12, 2));
        QCOMPARE(lastState.dailyValuesList.first().closingPrice, 130.52);
        QCOMPARE(lastState.dailyValuesList.last().closingPrice,  127.59);
        QCOMPARE(lastState.dailyValuesList.first().volume, 200496.0);

        // Key als URL-Parameter, NICHT als Header …
        QCOMPARE(fakeNam.lastRequestedUrl(), requestUrl);
        QVERIFY(!fakeNam.lastRequest().hasRawHeader("X-API-KEY"));
        // … und nur in der Anfrage, nicht in der gemerkten URL.
        QVERIFY(!lastState.webSite.contains(QStringLiteral("secret-key")));
        QVERIFY(!parser.parsingValues().webSiteUrl().toString()
                     .contains(QStringLiteral("secret-key")));
    }

    void test_webMode_apiKeyWithoutQueryName_staysHeader_viaFakeNetwork()
    {
        // Bisheriges Verhalten (OnVista/Yahoo) unverändert: Key als Header,
        // URL bleibt ohne Key.
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://yfapi.net/v8/finance/chart/X");
        fakeNam.setResponse(url, R"({"chart":{"result":[{"timestamp":[1705315800],
            "indicators":{"quote":[{"open":[1.0],"close":[1.0],"high":[1.0],"low":[1.0],"volume":[1]}]}}]}})");

        ParsingValues pv(url, QStringLiteral("yahoo-key"), "UTF-8",
                         ParsingType::YahooHistoryData);

        Parser parser(&fakeNam);
        parser.setParsingValues(pv);
        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(fakeNam.lastRequestedUrl(), url);
        QCOMPARE(fakeNam.lastRequest().rawHeader("X-API-KEY"), QByteArray("yahoo-key"));
    }

    void test_webMode_eodhdEmptyArray_finishesWithoutEntries_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://eodhd.com/api/eod/X.XETRA?fmt=json&from=2026-12-12");
        fakeNam.setResponse(url, QByteArrayLiteral("[]"));

        Parser parser(&fakeNam);
        parser.setParsingValues(ParsingValues(url, QString(), "UTF-8",
                                              ParsingType::EodhdHistoryData,
                                              QStringLiteral("api_token")));

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });
        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::Finished);
        QVERIFY(lastState.dailyValuesList.isEmpty());
        QVERIFY(!parser.isBusy());
    }

    void test_webMode_eodhdErrorObjectWithHttp200_reportsJsonError_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://eodhd.com/api/eod/NOPE.XETRA?fmt=json&from=2026-12-01");
        fakeNam.setResponse(url, QByteArrayLiteral(R"({"message":"Ticker not found"})"));

        Parser parser(&fakeNam);
        parser.setParsingValues(ParsingValues(url, QString(), "UTF-8",
                                              ParsingType::EodhdHistoryData));

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });
        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::JsonError);
        QCOMPARE(lastState.providerMessage, QStringLiteral("Ticker not found"));
        QVERIFY(!parser.isBusy());
    }

    void test_webMode_http401_statusProviderTextAndMaskedKey_viaFakeNetwork()
    {
        // Echte EODHD-Antwort bei falschem Key: HTTP 401, Body "Unauthenticated".
        // Qts echter Fehlertext enthält die komplette URL samt api_token —
        // der Key darf weder in exceptionMessage noch in providerMessage
        // landen (beides geht in Statuszeile und Log).
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl templateUrl("https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from=2026-12-01");
        const QUrl requestUrl(
            "https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from=2026-12-01&api_token=secret-key");
        fakeNam.setHttpError(requestUrl, 401, QByteArrayLiteral("Unauthenticated"),
                             QNetworkReply::AuthenticationRequiredError,
                             QStringLiteral("Error transferring %1 - server replied: Unauthorized")
                                 .arg(requestUrl.toString()));

        Parser parser(&fakeNam);
        parser.setParsingValues(ParsingValues(templateUrl, QStringLiteral("secret-key"),
                                              "UTF-8", ParsingType::EodhdHistoryData,
                                              QStringLiteral("api_token")));

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });
        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::NetworkError);
        QCOMPARE(lastState.httpStatusCode, 401);
        QCOMPARE(lastState.providerMessage, QStringLiteral("Unauthenticated"));
        QVERIFY2(!lastState.exceptionMessage.contains(QStringLiteral("secret-key")),
                 qPrintable(lastState.exceptionMessage));
        QVERIFY(lastState.exceptionMessage.contains(QStringLiteral("api_token=***")));
        QVERIFY(!parser.isBusy());
    }

    void test_webMode_http429_errorObjectMessage_viaFakeNetwork()
    {
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://api.example.com/eod");
        fakeNam.setHttpError(url, 429,
                             QByteArrayLiteral(R"({"error":{"code":"too_many_requests","message":"Rate limit reached"}})"),
                             QNetworkReply::UnknownContentError);

        Parser parser(&fakeNam);
        parser.setParsingValues(ParsingValues(url, QString(), "UTF-8",
                                              ParsingType::EodhdHistoryData));

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });
        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::NetworkError);
        QCOMPARE(lastState.httpStatusCode, 429);
        QCOMPARE(lastState.providerMessage, QStringLiteral("Rate limit reached"));
    }

    void test_webMode_httpErrorWithHtmlBody_noProviderMessage_viaFakeNetwork()
    {
        // Eine HTML-Fehlerseite wäre in der Statuszeile nur Rauschen.
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://api.example.com/eod");
        fakeNam.setHttpError(url, 503,
                             QByteArrayLiteral("<html><body>Service Unavailable</body></html>"),
                             QNetworkReply::ServiceUnavailableError);

        Parser parser(&fakeNam);
        parser.setParsingValues(ParsingValues(url, QString(), "UTF-8",
                                              ParsingType::EodhdHistoryData));

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });
        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::NetworkError);
        QCOMPARE(lastState.httpStatusCode, 503);
        QVERIFY(lastState.providerMessage.isEmpty());
    }

    void test_webMode_networkErrorWithoutHttpStatus_statusIsZero_viaFakeNetwork()
    {
        // Keine Verbindung / DNS: kein HTTP-Status, Verhalten wie vor 1.1.0.
        ParserTestUtils::FakeNetworkAccessManager fakeNam;
        const QUrl url("https://example.com/down");
        fakeNam.setError(url, QNetworkReply::HostNotFoundError,
                         QStringLiteral("host not found"));

        Parser parser(&fakeNam);
        parser.setParsingValues(ParsingValues(url, QString(), "UTF-8",
                                              ParsingType::EodhdHistoryData));

        ParserInfoState lastState;
        connect(&parser, &Parser::parserUpdated, [&](const ParserInfoState& s) {
            lastState = s;
        });
        QSignalSpy spy(&parser, &Parser::parserUpdated);
        QVERIFY(parser.startParsing());
        QVERIFY(spy.wait(1000));

        QCOMPARE(lastState.lastErrorCode, ParserErrorCode::NetworkError);
        QCOMPARE(lastState.httpStatusCode, 0);
        QVERIFY(lastState.providerMessage.isEmpty());
        QCOMPARE(lastState.exceptionMessage, QStringLiteral("host not found"));
    }
};

QTEST_MAIN(TestParser)
#include "tst_parser.moc"
