// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
//
// tst_appsettings.cpp - Unit-Tests fuer den AppSettings-Singleton.
//
// Aus tst_mainwindow.cpp ausgelagert (26.08.2026). Die zehn Tests pruefen
// ausschliesslich Setzen und Zuruecklesen von Einstellungen (Logger-Farben,
// -Level und -Komponenten, Sound-Optionen, Yahoo-API-Schluessel, Portfolio-
// Pfad) - kein Dialog, kein MainWindow. Sie lagen bisher zwischen den
// MainWindow-Tests, obwohl sie mit MainWindow nichts zu tun haben; deshalb
// tests/config/ statt tests/forms/.
//
// Seit 19.09.2026 drei weitere Tests fuer den Schalter
// "Debug/ShowDiagnostics" (Default, Schreiben in die INI, Lesen aus der INI),
// seit 20.09.2026 drei fuer die Zeitraum-Einstellungen der Charts (Charts/*).
//
// @note Die Tests setzen den geaenderten Wert am Ende jeweils wieder auf den
// Ausgangswert zurueck - das Muster stammt aus tst_mainwindow.cpp und bleibt
// erhalten, weil AppSettings ein prozessweiter Singleton ist.
//
// initTestCase() lenkt den Singleton auf eine sandboxte INI-Datei im
// QTemporaryDir. Ein AppSettings::instance().load(QString()) in
// cleanupTestCase() ist verboten - es wuerde den Singleton auf die echte
// settings.ini umlenken (Bugfix 19.07.2026, siehe TESTING.md).

#include <QtTest>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDir>
#include <QColor>
#include <QLocale>
#include <QSettings>

#include "../../app/config/AppSettings.h"
#include "../../app/core/Database.h"

class TestAppSettings : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tempDir;

    void loadSandboxedSettings()
    {
        const QString sandboxIni = m_tempDir.path() + QStringLiteral("/test_settings.ini");
        AppSettings::instance().load(sandboxIni);
    }

private slots:

    void initTestCase()
    {
        QVERIFY(m_tempDir.isValid());
        loadSandboxedSettings();
    }

    void cleanupTestCase()
    {
        if (Database::instance().isOpen())
            Database::instance().close();
    }

    void init()
    {
        loadSandboxedSettings();
        if (Database::instance().isOpen())
            Database::instance().close();
    }

    // ── Debug/ShowDiagnostics (ergänzt 19.09.2026) ───────────────────────
    // Der Default-Test muss VOR den beiden anderen laufen (QtTest arbeitet
    // die Slots in Deklarationsreihenfolge ab): load() übernimmt fehlende
    // Schlüssel aus dem aktuellen Member, ein einmal gesetztes true ließe
    // sich per load() also nicht mehr "wegladen".

    void test_debugSettings_showDiagnosticsDefaultsToFalse()
    {
        QVERIFY(!AppSettings::instance().showDiagnostics());
    }

    void test_debugSettings_setShowDiagnosticsIsWrittenToIni()
    {
        AppSettings::instance().setShowDiagnostics(true);
        QVERIFY(AppSettings::instance().showDiagnostics());

        // Direkt aus der Datei gelesen — prüft den INI-Schlüsselnamen, den
        // Nessie von Hand setzt, nicht nur den Member.
        QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
        QCOMPARE(ini.value(QStringLiteral("Debug/ShowDiagnostics")).toBool(), true);

        AppSettings::instance().setShowDiagnostics(false);
        QSettings iniAfter(AppSettings::instance().settingsPath(), QSettings::IniFormat);
        QCOMPARE(iniAfter.value(QStringLiteral("Debug/ShowDiagnostics")).toBool(), false);
    }

    void test_debugSettings_showDiagnosticsIsReadFromIni()
    {
        // Genau der Weg aus der Praxis: Wert von Hand in der INI setzen,
        // dann laden (entspricht dem Neustart).
        {
            QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
            ini.setValue(QStringLiteral("Debug/ShowDiagnostics"), true);
        } // QSettings schreibt spätestens im Destruktor
        loadSandboxedSettings();
        QVERIFY(AppSettings::instance().showDiagnostics());

        AppSettings::instance().setShowDiagnostics(false);
    }

    // ── Charts/* — Zeitraum-Einstellungen (ergänzt 20.09.2026) ────────────
    // Gleiche Reihenfolge-Regel wie oben: der Default-Test zuerst.

    void test_chartSettings_defaultsMatchPreviousViewDefaults()
    {
        QCOMPARE(AppSettings::instance().shareChartIntervalUnit(),      QStringLiteral("Month"));
        QCOMPARE(AppSettings::instance().shareChartIntervalCount(),     1);
        QCOMPARE(AppSettings::instance().portfolioChartIntervalUnit(),  QStringLiteral("Year"));
        QCOMPARE(AppSettings::instance().portfolioChartIntervalCount(), 1);
    }

    void test_chartSettings_settersAreWrittenToIniSeparately()
    {
        AppSettings::instance().setShareChartInterval(QStringLiteral("Week"), 6);
        AppSettings::instance().setPortfolioChartInterval(QStringLiteral("Month"), 24);

        QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
        QCOMPARE(ini.value(QStringLiteral("Charts/ShareIntervalUnit")).toString(),     QStringLiteral("Week"));
        QCOMPARE(ini.value(QStringLiteral("Charts/ShareIntervalCount")).toInt(),       6);
        QCOMPARE(ini.value(QStringLiteral("Charts/PortfolioIntervalUnit")).toString(), QStringLiteral("Month"));
        QCOMPARE(ini.value(QStringLiteral("Charts/PortfolioIntervalCount")).toInt(),   24);

        AppSettings::instance().setShareChartInterval(QStringLiteral("Month"), 1);
        AppSettings::instance().setPortfolioChartInterval(QStringLiteral("Year"), 1);
    }

    void test_chartSettings_readFromIniAndCountBelowOneIsRaised()
    {
        {
            QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
            ini.setValue(QStringLiteral("Charts/ShareIntervalUnit"),      QStringLiteral("Day"));
            ini.setValue(QStringLiteral("Charts/ShareIntervalCount"),     0);   // von Hand verbogen
            ini.setValue(QStringLiteral("Charts/PortfolioIntervalUnit"),  QStringLiteral("Week"));
            ini.setValue(QStringLiteral("Charts/PortfolioIntervalCount"), 12);
        }
        loadSandboxedSettings();

        QCOMPARE(AppSettings::instance().shareChartIntervalUnit(),      QStringLiteral("Day"));
        QCOMPARE(AppSettings::instance().shareChartIntervalCount(),     1);
        QCOMPARE(AppSettings::instance().portfolioChartIntervalUnit(),  QStringLiteral("Week"));
        QCOMPARE(AppSettings::instance().portfolioChartIntervalCount(), 12);

        AppSettings::instance().setShareChartInterval(QStringLiteral("Month"), 1);
        AppSettings::instance().setPortfolioChartInterval(QStringLiteral("Year"), 1);
    }

    void test_newPortfolio_settingsPathUpdated()
    {
        const QString dbPath = m_tempDir.path() + QStringLiteral("/new_portfolio.db");
        Database::instance().open(dbPath);
        AppSettings::instance().setPortfolioPath(dbPath);
        QCOMPARE(AppSettings::instance().portfolioPath(), dbPath);
    }

    void test_loggerSettings_saveColors()
    {
        const QColor c(QStringLiteral("#44ff44"));
        QList<QColor> colors = AppSettings::instance().logColors();
        colors[5] = c;
        AppSettings::instance().setLogColors(colors);
        QCOMPARE(AppSettings::instance().logColorAt(5).name(), c.name());
    }

    void test_loggerSettings_saveLevels()
    {
        AppSettings::instance().setLogLevels(0b00111);
        QCOMPARE(AppSettings::instance().logLevels(), 0b00111);
        AppSettings::instance().setLogLevels(31);
    }

    void test_loggerSettings_saveComponents()
    {
        AppSettings::instance().setLogComponents(0b011);
        QCOMPARE(AppSettings::instance().logComponents(), 0b011);
        AppSettings::instance().setLogComponents(7);
    }

    void test_soundSettings_saveUpdateEnabled()
    {
        AppSettings::instance().setSoundUpdateEnabled(false);
        QVERIFY(!AppSettings::instance().soundUpdateEnabled());
        AppSettings::instance().setSoundUpdateEnabled(true);
    }

    void test_soundSettings_saveErrorEnabled()
    {
        AppSettings::instance().setSoundErrorEnabled(false);
        QVERIFY(!AppSettings::instance().soundErrorEnabled());
        AppSettings::instance().setSoundErrorEnabled(true);
    }

    void test_soundSettings_saveUpdateFile()
    {
        AppSettings::instance().setSoundUpdateFile(QStringLiteral("Error.wav"));
        QCOMPARE(AppSettings::instance().soundUpdateFile(), QStringLiteral("Error.wav"));
        AppSettings::instance().setSoundUpdateFile(QStringLiteral("UpdateFinished.wav"));
    }

    void test_soundSettings_saveErrorFile()
    {
        AppSettings::instance().setSoundErrorFile(QStringLiteral("UpdateFinished.wav"));
        QCOMPARE(AppSettings::instance().soundErrorFile(), QStringLiteral("UpdateFinished.wav"));
        AppSettings::instance().setSoundErrorFile(QStringLiteral("Error.wav"));
    }

    void test_soundSettings_scanFallback()
    {
        QDir d(m_tempDir.path() + QStringLiteral("/nosounds"));
        const QStringList files = d.entryList(QStringList() << QStringLiteral("*.wav"),
                                              QDir::Files, QDir::Name);
        QVERIFY(files.isEmpty());
    }

    void test_apiSettings_saveYahooKey()
    {
        AppSettings::instance().setApiKeyYahoo(QStringLiteral("test-key-123"));
        QCOMPARE(AppSettings::instance().apiKeyYahoo(), QStringLiteral("test-key-123"));
        AppSettings::instance().setApiKeyYahoo(QString());
    }

    void test_apiSettings_saveEodhdKey_writesIniAndSurvivesReload()
    {
        // Ergänzt v1.33.0: eigener Schlüssel "API/KeyEodhd" in der INI.
        AppSettings::instance().setApiKeyEodhd(QStringLiteral("eodhd-key-456"));
        QCOMPARE(AppSettings::instance().apiKeyEodhd(), QStringLiteral("eodhd-key-456"));
        {
            QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
            QCOMPARE(ini.value(QStringLiteral("API/KeyEodhd")).toString(),
                     QStringLiteral("eodhd-key-456"));
        }
        AppSettings::instance().load(AppSettings::instance().settingsPath());
        QCOMPARE(AppSettings::instance().apiKeyEodhd(), QStringLiteral("eodhd-key-456"));

        AppSettings::instance().setApiKeyEodhd(QString());
        QVERIFY(AppSettings::instance().apiKeyEodhd().isEmpty());
    }

    // ── API-URL-Vorlagen (v1.35.0) ────────────────────────────────────────

    void test_apiUrlTemplate_writesIniAndSurvivesReload()
    {
        const QString tmpl =
            QStringLiteral("https://query1.example.com/q?region=DE&symbols={KUERZEL}");
        AppSettings::instance().setApiUrlTemplate(QStringLiteral("Yahoo"),
                                                  QStringLiteral("MarketPriceUrl"), tmpl);
        {
            QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
            QCOMPARE(ini.value(QStringLiteral("API/Yahoo/MarketPriceUrl")).toString(), tmpl);
        }
        AppSettings::instance().load(AppSettings::instance().settingsPath());
        QCOMPARE(AppSettings::instance().apiUrlTemplate(QStringLiteral("Yahoo"),
                                                        QStringLiteral("MarketPriceUrl")), tmpl);
        // Nicht gesetzte Vorlagen bleiben leer (dann gilt der Standard im Code).
        QVERIFY(AppSettings::instance().apiUrlTemplate(QStringLiteral("Yahoo"),
                                                       QStringLiteral("DailyValuesUrl")).isEmpty());

        AppSettings::instance().setApiUrlTemplate(QStringLiteral("Yahoo"),
                                                  QStringLiteral("MarketPriceUrl"), QString());
    }

    void test_apiUrlTemplate_emptyRemovesIniEntry_keysUntouched()
    {
        AppSettings::instance().setApiKeyEodhd(QStringLiteral("eodhd-key-789"));
        AppSettings::instance().setApiUrlTemplate(QStringLiteral("Eodhd"),
            QStringLiteral("DailyValuesUrl"),
            QStringLiteral("https://eodhd.com/api/eod/{KUERZEL}?fmt=json&period=d&from={VON}"));
        AppSettings::instance().setApiUrlTemplate(QStringLiteral("Eodhd"),
                                                  QStringLiteral("DailyValuesUrl"), QString());
        {
            QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
            QVERIFY(!ini.contains(QStringLiteral("API/Eodhd/DailyValuesUrl")));
            // "API/KeyEodhd" hat dieselbe Gruppe, darf aber nicht mit verschwinden.
            QCOMPARE(ini.value(QStringLiteral("API/KeyEodhd")).toString(),
                     QStringLiteral("eodhd-key-789"));
        }
        AppSettings::instance().setApiKeyEodhd(QString());
    }

    // ── Warnschwelle EODHD-Zusatz-Kontingent (v1.37.0) ───────────────────

    void test_eodhdExtraLimitWarning_defaultIs200_notInIni()
    {
        AppSettings::instance().setEodhdExtraLimitWarning(
            AppSettings::kDefaultEodhdExtraLimitWarning);
        QCOMPARE(AppSettings::instance().eodhdExtraLimitWarning(), qint64(200));
        QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
        QVERIFY(!ini.contains(QStringLiteral("API/Eodhd/ExtraLimitWarning")));
    }

    void test_eodhdExtraLimitWarning_deviation_writesIniAndSurvivesReload()
    {
        AppSettings::instance().setEodhdExtraLimitWarning(1500);
        {
            QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
            QCOMPARE(ini.value(QStringLiteral("API/Eodhd/ExtraLimitWarning")).toLongLong(),
                     qint64(1500));
        }
        AppSettings::instance().load(AppSettings::instance().settingsPath());
        QCOMPARE(AppSettings::instance().eodhdExtraLimitWarning(), qint64(1500));

        // Zurück auf den Standard entfernt den Eintrag wieder.
        AppSettings::instance().setEodhdExtraLimitWarning(200);
        {
            QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
            QVERIFY(!ini.contains(QStringLiteral("API/Eodhd/ExtraLimitWarning")));
        }
    }

    void test_eodhdExtraLimitWarning_missingEntryAfterReload_isDefaultAgain()
    {
        AppSettings::instance().setEodhdExtraLimitWarning(50);
        {
            QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
            ini.remove(QStringLiteral("API/Eodhd/ExtraLimitWarning"));
        }
        AppSettings::instance().load(AppSettings::instance().settingsPath());
        QCOMPARE(AppSettings::instance().eodhdExtraLimitWarning(), qint64(200));
    }

    void test_eodhdExtraLimitWarning_negativeIsZero()
    {
        AppSettings::instance().setEodhdExtraLimitWarning(-5);
        QCOMPARE(AppSettings::instance().eodhdExtraLimitWarning(), qint64(0));
        AppSettings::instance().setEodhdExtraLimitWarning(200);
    }
}; // end of TestAppSettings

int main(int argc, char* argv[])
{
    QLocale::setDefault(QLocale::German);

    QCoreApplication app(argc, argv);

    TestAppSettings t;
    return QTest::qExec(&t, argc, argv);
}

#include "tst_appsettings.moc"
