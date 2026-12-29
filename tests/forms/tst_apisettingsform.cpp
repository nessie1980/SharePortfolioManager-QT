// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include <QtTest>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>

#include "../../app/forms/ApiSettingsForm/ApiSettingsForm.h"
#include "../../app/forms/ApiSettingsForm/TickerListPanel.h"
#include "../../app/config/AppSettings.h"
#include "../../app/core/Database.h"
#include "../../app/models/BuyObject.h"
#include "../../app/models/ShareObject.h"
#include "../../app/repositories/BuyRepository.h"
#include "../../app/repositories/ShareRepository.h"
#include "../../app/repositories/ShareTickerRepository.h"
#include "../../app/utils/ExchangeCatalog.h"
#include "../../app/utils/ShareApiUrl.h"
#include "../parser/FakeNetworkAccessManager.h"

#include <QSignalSpy>
#include <QFile>
#include <QComboBox>
#include <QSpinBox>
#include <QTableWidget>

// ─────────────────────────────────────────────────────────────────────────────
// tst_apisettingsform — Dialog "API-Einstellungen" (v1.35.0, 12.12.2026).
//
// Dritter Schritt der zentralen API-URL-Vorlagen: ein Reiter je Quelle
// (Yahoo, EODHD) mit Schlüssel, Kurs- und Tageswerte-Vorlage, Prüfung,
// Vorschau und "Genutzt von". Einzelner QDialog ohne IView/IModel/Presenter,
// analog TraySettingsForm — eigene Executable ohne MainWindow. Seit v1.37.0
// prüfen die Tests am Ende auch die Gruppe "Ticker-Liste" im Reiter EODHD,
// mit In-Memory-Datenbank und FakeNetworkAccessManager. QDialog::exec() wird nicht aufgerufen; die Tests sprechen die
// Felder über findChild() an.
//
// AppSettings ist ein Singleton: initTestCase() lenkt ihn auf eine INI im
// QTemporaryDir (nie load(QString()) — Bugfix 19.07.2026), init() setzt
// Schlüssel und Vorlagen vor jedem Test zurück.
// ─────────────────────────────────────────────────────────────────────────────

using Usage = ShareApiUrl::Usage;

class TestApiSettingsForm : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_tempDir;

    template <typename T>
    static T* child(ApiSettingsForm& dialog, const QString& name)
    {
        return dialog.findChild<T*>(name);
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_tempDir.isValid());
        AppSettings::instance().load(m_tempDir.path() + QStringLiteral("/test_settings.ini"));
    }

    void init()
    {
        AppSettings::instance().setApiKeyYahoo(QString());
        AppSettings::instance().setApiKeyEodhd(QString());
        AppSettings::instance().setEodhdExtraLimitWarning(200);
        if (Database::instance().isOpen())
            Database::instance().close();
        // Börsenliste (v1.39.0): neben der Test-INI, vor jedem Test entfernt.
        ExchangeCatalog::instance().setFilePath(QString());
        QFile::remove(ExchangeCatalog::defaultFilePath());
        for (ShareParsingType type : ApiSettingsForm::sources())
            for (Usage usage : { Usage::MarketPrice, Usage::DailyValues })
                ShareApiUrl::storeTemplate(type, usage, QString());
    }

    // ── Öffnen ────────────────────────────────────────────────────────────

    void test_opensOnRequestedTab()
    {
        ApiSettingsForm yahoo(ShareParsingType::ApiYahoo);
        QCOMPARE(yahoo.currentSource(), ShareParsingType::ApiYahoo);

        ApiSettingsForm eodhd(ShareParsingType::ApiEodhd);
        QCOMPARE(eodhd.currentSource(), ShareParsingType::ApiEodhd);
        auto* tabs = child<QTabWidget>(eodhd, QStringLiteral("tabs"));
        QVERIFY(tabs);
        QCOMPARE(tabs->count(), 2);   // Yahoo, EODHD — OnVista bewusst nicht
        QCOMPARE(tabs->tabText(tabs->currentIndex()), QStringLiteral("EODHD"));
    }

    void test_loadsKeysAndDefaultTemplates()
    {
        AppSettings::instance().setApiKeyEodhd(QStringLiteral("eodhd-key"));
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);

        QCOMPARE(dialog.apiKey(ShareParsingType::ApiEodhd), QStringLiteral("eodhd-key"));
        QCOMPARE(dialog.templateText(ShareParsingType::ApiEodhd, Usage::DailyValues),
                 ShareApiUrl::defaultTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues));
        QCOMPARE(dialog.templateText(ShareParsingType::ApiYahoo, Usage::MarketPrice),
                 ShareApiUrl::defaultTemplate(ShareParsingType::ApiYahoo, Usage::MarketPrice));
        QVERIFY(dialog.isInputValid());
        auto* save = child<QPushButton>(dialog, QStringLiteral("btnSave"));
        QVERIFY(save && save->isEnabled());
    }

    void test_loadsStoredCustomTemplate()
    {
        const QString custom = QStringLiteral("https://query1.example.com/q?symbols={KUERZEL}");
        ShareApiUrl::storeTemplate(ShareParsingType::ApiYahoo, Usage::MarketPrice, custom);

        ApiSettingsForm dialog(ShareParsingType::ApiYahoo);
        QCOMPARE(dialog.templateText(ShareParsingType::ApiYahoo, Usage::MarketPrice), custom);
        auto* info = child<QLabel>(dialog, QStringLiteral("infoMarket_Yahoo"));
        QVERIFY(info);
        QVERIFY2(info->text().contains(QStringLiteral("angepasst")), qPrintable(info->text()));
    }

    void test_eodhdMarketPrice_isNotOffered()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
        auto* edit = child<QLineEdit>(dialog, QStringLiteral("urlEditMarket_Eodhd"));
        QVERIFY(edit);
        QVERIFY(!edit->isEnabled());
        QVERIFY(dialog.templateText(ShareParsingType::ApiEodhd, Usage::MarketPrice).isEmpty());
        QVERIFY(dialog.templateError(ShareParsingType::ApiEodhd, Usage::MarketPrice).isEmpty());

        // Seit 14.12.2026 sieht die Box aus wie bei unterstützten
        // Verwendungen: alle Zeilen da, nur gesperrt bzw. mit Hinweistext.
        auto* button = child<QPushButton>(dialog, QStringLiteral("defaultButtonMarket_Eodhd"));
        auto* status = child<QLabel>(dialog, QStringLiteral("statusMarket_Eodhd"));
        QVERIFY(button && status);
        QVERIFY(!button->isHidden());
        QVERIFY(!button->isEnabled());
        QVERIFY(!status->isHidden());
        QVERIFY2(status->text().contains(QStringLiteral("noch nicht unterstützt")),
                 qPrintable(status->text()));
    }

    // ── Prüfung ───────────────────────────────────────────────────────────

    void test_invalidTemplate_showsErrorAndDisablesSave()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
        auto* edit  = child<QLineEdit>(dialog, QStringLiteral("urlEditDaily_Eodhd"));
        // Seit 14.12.2026 eine Statuszeile statt der Fehlerzeile: rot mit
        // Fehler, grün mit "Vorlage in Ordnung."
        auto* status = child<QLabel>(dialog, QStringLiteral("statusDaily_Eodhd"));
        auto* save   = child<QPushButton>(dialog, QStringLiteral("btnSave"));
        QVERIFY(edit && status && save);

        edit->setText(QStringLiteral("https://eodhd.com/api/eod/{KUERZEL}?fmt=json"));
        QVERIFY(!dialog.isInputValid());
        QVERIFY(!save->isEnabled());
        QVERIFY2(status->text().contains(QStringLiteral("{VON}")), qPrintable(status->text()));
        // Dunkleres Rot der negativen Zahlen im Übersichts-Grid (14.12.2026).
        QVERIFY2(status->styleSheet().contains(AppSettings::instance().logColorAt(3).name()),
                 qPrintable(status->styleSheet()));
        QVERIFY2(edit->styleSheet().contains(AppSettings::instance().logColorAt(3).name()),
                 qPrintable(edit->styleSheet()));

        edit->setText(ShareApiUrl::defaultTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues));
        QVERIFY(dialog.isInputValid());
        QVERIFY(save->isEnabled());
        QCOMPARE(status->text(), QStringLiteral("Vorlage in Ordnung."));
        QVERIFY2(status->styleSheet().contains(AppSettings::instance().logColorAt(5).name()),
                 qPrintable(status->styleSheet()));
    }

    void test_errorOnOtherTab_alsoDisablesSave()
    {
        // Ein Fehler auf dem nicht sichtbaren Reiter sperrt "Speichern" ebenso.
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
        child<QLineEdit>(dialog, QStringLiteral("urlEditMarket_Yahoo"))
            ->setText(QStringLiteral("https://yfapi.net/q?symbols=SAP.DE"));
        QVERIFY(!child<QPushButton>(dialog, QStringLiteral("btnSave"))->isEnabled());
    }

    void test_keyTextInTemplate_isRefused()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
        child<QLineEdit>(dialog, QStringLiteral("keyEdit_Eodhd"))
            ->setText(QStringLiteral("abc123secret"));
        child<QLineEdit>(dialog, QStringLiteral("urlEditDaily_Eodhd"))
            ->setText(QStringLiteral("https://eodhd.com/api/eod/{KUERZEL}?from={VON}&t=abc123secret"));
        QVERIFY(dialog.templateError(ShareParsingType::ApiEodhd, Usage::DailyValues)
                    .contains(QStringLiteral("API-Schlüssel")));
        QVERIFY(!dialog.isInputValid());
    }

    void test_defaultButton_restoresBuiltInTemplate()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiYahoo);
        auto* edit   = child<QLineEdit>(dialog, QStringLiteral("urlEditDaily_Yahoo"));
        auto* button = child<QPushButton>(dialog, QStringLiteral("defaultButtonDaily_Yahoo"));
        QVERIFY(edit && button);
        QVERIFY(!button->isEnabled());   // steht schon auf Standard

        edit->setText(QStringLiteral("https://example.com/{KUERZEL}?r={ZEITRAUM}"));
        QVERIFY(button->isEnabled());
        button->click();
        QCOMPARE(edit->text(),
                 ShareApiUrl::defaultTemplate(ShareParsingType::ApiYahoo, Usage::DailyValues));
    }

    // ── Vorschau und Nutzung ──────────────────────────────────────────────

    void test_preview_usesSampleSymbol()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
        auto* sample  = child<QLineEdit>(dialog, QStringLiteral("sampleSymbol_Eodhd"));
        auto* preview = child<QLabel>(dialog, QStringLiteral("previewDaily_Eodhd"));
        QVERIFY(sample && preview);

        sample->setText(QStringLiteral("MSF.XETRA"));
        const QString yearAgo =
            QDate::currentDate().addYears(-1).toString(QStringLiteral("yyyy-MM-dd"));
        QCOMPARE(preview->text(),
                 QStringLiteral("https://eodhd.com/api/eod/MSF.XETRA?fmt=json&from=") + yearAgo
                     + QStringLiteral("&api_token=***"));
    }

    void test_preview_neverShowsRealKey()
    {
        // EODHD: Schlüssel als "***" im Parameter; Yahoo: als Header, die URL
        // bleibt ohne Schlüssel, der Hinweis steht im Tooltip.
        AppSettings::instance().setApiKeyEodhd(QStringLiteral("real-eodhd-key"));
        AppSettings::instance().setApiKeyYahoo(QStringLiteral("real-yahoo-key"));
        ApiSettingsForm dialog(ShareParsingType::ApiYahoo);

        const QString eodhd = child<QLabel>(dialog, QStringLiteral("previewDaily_Eodhd"))->text();
        QVERIFY2(eodhd.endsWith(QStringLiteral("&api_token=***")), qPrintable(eodhd));
        QVERIFY(!eodhd.contains(QStringLiteral("real-eodhd-key")));

        auto* yahoo = child<QLabel>(dialog, QStringLiteral("previewMarket_Yahoo"));
        QCOMPARE(yahoo->text(), QStringLiteral(
            "https://yfapi.net/v6/finance/quote?region=DE&lang=de&symbols=AZHB.F"));
        QVERIFY(yahoo->toolTip().contains(QStringLiteral("X-API-KEY")));
    }

    void test_usageLabel_countsAndUnknown()
    {
        {
            ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
            auto* label = child<QLabel>(dialog, QStringLiteral("usageLabel_Eodhd"));
            QVERIFY(label && label->text().contains(QStringLiteral("Kein Portfolio geöffnet")));
        }
        ApiSettingsForm::UsageMap usage;
        usage[static_cast<int>(ShareParsingType::ApiEodhd)].daily    = 7;
        usage[static_cast<int>(ShareParsingType::ApiEodhd)].dailyOwn = 2;
        usage[static_cast<int>(ShareParsingType::ApiYahoo)].market   = 3;
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true, usage);

        const QString eodhd = child<QLabel>(dialog, QStringLiteral("usageLabel_Eodhd"))->text();
        QCOMPARE(eodhd, QStringLiteral("Genutzt von: Tageswerte 7 Aktien (davon 2 mit eigener URL)"));
        const QString yahoo = child<QLabel>(dialog, QStringLiteral("usageLabel_Yahoo"))->text();
        QCOMPARE(yahoo, QStringLiteral("Genutzt von: Kurs 3 Aktien (davon 0 mit eigener URL), "
                                       "Tageswerte 0 Aktien (davon 0 mit eigener URL)"));
    }

    // ── Speichern ─────────────────────────────────────────────────────────

    void test_save_writesKeysAndOnlyDeviations()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiYahoo);
        const QString custom = QStringLiteral("https://query1.example.com/q?symbols={KUERZEL}");
        child<QLineEdit>(dialog, QStringLiteral("keyEdit_Yahoo"))->setText(QStringLiteral("yahoo-key"));
        child<QLineEdit>(dialog, QStringLiteral("urlEditMarket_Yahoo"))->setText(custom);

        child<QPushButton>(dialog, QStringLiteral("btnSave"))->click();

        QCOMPARE(dialog.result(), int(QDialog::Accepted));
        QCOMPARE(AppSettings::instance().apiKeyYahoo(), QStringLiteral("yahoo-key"));
        QCOMPARE(AppSettings::instance().apiUrlTemplate(QStringLiteral("Yahoo"),
                                                        QStringLiteral("MarketPriceUrl")), custom);
        // Unveränderte Vorlagen werden nicht in die INI geschrieben.
        QVERIFY(AppSettings::instance().apiUrlTemplate(QStringLiteral("Yahoo"),
                                                       QStringLiteral("DailyValuesUrl")).isEmpty());
        QVERIFY(AppSettings::instance().apiUrlTemplate(QStringLiteral("Eodhd"),
                                                       QStringLiteral("DailyValuesUrl")).isEmpty());
        QCOMPARE(ShareApiUrl::effectiveTemplate(ShareParsingType::ApiYahoo, Usage::MarketPrice), custom);
    }

    void test_save_backToDefault_removesIniEntry()
    {
        ShareApiUrl::storeTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues,
            QStringLiteral("https://eodhd.com/api/eod/{KUERZEL}?fmt=json&period=d&from={VON}"));

        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
        child<QPushButton>(dialog, QStringLiteral("defaultButtonDaily_Eodhd"))->click();
        child<QPushButton>(dialog, QStringLiteral("btnSave"))->click();

        QVERIFY(!ShareApiUrl::isCustomTemplate(ShareParsingType::ApiEodhd, Usage::DailyValues));
        QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
        QVERIFY(!ini.contains(QStringLiteral("API/Eodhd/DailyValuesUrl")));
    }

    void test_cancel_changesNothing()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiYahoo);
        child<QLineEdit>(dialog, QStringLiteral("keyEdit_Yahoo"))->setText(QStringLiteral("x"));
        child<QPushButton>(dialog, QStringLiteral("btnCancel"))->click();
        QVERIFY(AppSettings::instance().apiKeyYahoo().isEmpty());
    }

    // ── Gruppe "Ticker-Liste" im Reiter EODHD (v1.37.0) ──────────────────

private:
    static QUrl statusUrl(const QString& key)
    {
        return QUrl(QStringLiteral("https://eodhd.com/api/user?fmt=json&api_token=") + key);
    }

    static QUrl searchUrl(const QString& isin, const QString& key)
    {
        return QUrl(QStringLiteral("https://eodhd.com/api/search/%1?fmt=json&api_token=%2")
                        .arg(isin, key));
    }

    static QByteArray statusJson(int used, qint64 extra)
    {
        return QString::fromUtf8(
            R"({"subscriptionType":"free","apiRequests":%1,"apiRequestsDate":"%2","dailyRateLimit":20,"extraLimit":%3})")
            .arg(used)
            .arg(QDateTime::currentDateTimeUtc().date().toString(Qt::ISODate))
            .arg(extra).toUtf8();
    }

    /// In-Memory-Portfolio: ETF (EODHD, EUNL.XETRA), SAP (EODHD, ohne Kürzel),
    /// "XY AG" ohne ISIN.
    static void seedPortfolio()
    {
        QVERIFY(Database::instance().open(QStringLiteral(":memory:")));
        ShareObject etf(QStringLiteral("g-etf"), QStringLiteral("A0RPWH"),
                        QStringLiteral("IE00B4L5Y983"), QStringLiteral("iShares MSCI World"));
        etf.setDailyValuesParsingType(ShareParsingType::ApiEodhd);
        etf.setDailyValuesSymbol(QStringLiteral("EUNL.XETRA"));
        QVERIFY(ShareRepository().insert(etf));

        ShareObject sap(QStringLiteral("g-sap"), QStringLiteral("716460"),
                        QStringLiteral("DE0007164600"), QStringLiteral("SAP SE"));
        sap.setDailyValuesParsingType(ShareParsingType::ApiEodhd);
        QVERIFY(ShareRepository().insert(sap));

        ShareObject xy(QStringLiteral("g-xy"), QStringLiteral("XY0000"),
                       QString(), QStringLiteral("XY AG"));
        QVERIFY(ShareRepository().insert(xy));
        // Bestand (v1.40.0): ohne Bestand würde die fehlende ISIN nicht
        // gemeldet — XY AG liegt also noch im Depot.
        QVERIFY(insertBuy(QStringLiteral("g-xy"), 10.0, 0.0));
    }

    /// Kauf ohne Kosten; volumeSold == volume heißt "komplett verkauft".
    static bool insertBuy(const QString& shareGuid, double volume, double volumeSold)
    {
        const QString guid = QStringLiteral("buy-") + shareGuid;
        return BuyRepository().insert(BuyObject(guid, shareGuid, QStringLiteral("depot1"),
                                                QStringLiteral("ord-") + guid,
                                                QStringLiteral("2026-01-02T10:00:00"),
                                                volume, volumeSold, 50.0));
    }

    static QString colorOf(const QLabel* label)
    {
        return label->styleSheet();
    }

private slots:

    void test_tickerPanel_onlyInEodhdTab()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiYahoo);
        auto* panel = child<TickerListPanel>(dialog, QStringLiteral("groupTickerList"));
        QVERIFY(panel);
        QCOMPARE(panel, dialog.tickerListPanel());
        auto* tabs = child<QTabWidget>(dialog, QStringLiteral("tabs"));
        QVERIFY(tabs->widget(1)->isAncestorOf(panel));    // Reiter EODHD
        QVERIFY(!tabs->widget(0)->isAncestorOf(panel));   // nicht bei Yahoo
    }

    void test_tickerPanel_withoutPortfolio_onlyQuotaAndThreshold()
    {
        AppSettings::instance().setApiKeyEodhd(QStringLiteral("k"));
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);   // kein Portfolio
        auto* summary = child<QLabel>(dialog, QStringLiteral("tickerSummaryLabel"));
        QVERIFY(summary);
        QVERIFY2(summary->text().contains(QStringLiteral("Kein Portfolio geöffnet")),
                 qPrintable(summary->text()));
        QVERIFY(!child<QTableWidget>(dialog, QStringLiteral("tickerTable"))->isEnabled());
        QVERIFY(!child<QPushButton>(dialog, QStringLiteral("btnTickerUpdateOpen"))->isEnabled());
        QVERIFY(!child<QPushButton>(dialog, QStringLiteral("btnTickerUpdateAll"))->isEnabled());
        QVERIFY(child<QSpinBox>(dialog, QStringLiteral("tickerThresholdSpin"))->isEnabled());
        // Ohne startEodhdServices() wird nichts abgefragt.
        QVERIFY2(child<QLabel>(dialog, QStringLiteral("tickerQuotaLabel"))->text()
                     .contains(QStringLiteral("nicht abgefragt")),
                 qPrintable(child<QLabel>(dialog, QStringLiteral("tickerQuotaLabel"))->text()));
    }

    void test_tickerPanel_withoutKey_saysSo()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
        QVERIFY(child<QLabel>(dialog, QStringLiteral("tickerQuotaLabel"))->text()
                    .contains(QStringLiteral("Kein EODHD-Schlüssel")));
        // Schlüssel eintippen reicht für die Anzeige, gespeichert ist noch nichts.
        child<QLineEdit>(dialog, QStringLiteral("keyEdit_Eodhd"))->setText(QStringLiteral("k"));
        QVERIFY(!child<QLabel>(dialog, QStringLiteral("tickerQuotaLabel"))->text()
                     .contains(QStringLiteral("Kein EODHD-Schlüssel")));
    }

    void test_threshold_savedWithSave_onlyDeviation()
    {
        {
            ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
            auto* spin = child<QSpinBox>(dialog, QStringLiteral("tickerThresholdSpin"));
            QVERIFY(spin);
            QCOMPARE(spin->value(), 200);
            spin->setValue(1000);
            child<QPushButton>(dialog, QStringLiteral("btnSave"))->click();
        }
        QCOMPARE(AppSettings::instance().eodhdExtraLimitWarning(), qint64(1000));
        {
            QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
            QCOMPARE(ini.value(QStringLiteral("API/Eodhd/ExtraLimitWarning")).toInt(), 1000);
        }
        {
            ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
            auto* spin = child<QSpinBox>(dialog, QStringLiteral("tickerThresholdSpin"));
            QCOMPARE(spin->value(), 1000);
            spin->setValue(200);
            child<QPushButton>(dialog, QStringLiteral("btnSave"))->click();
        }
        QSettings ini(AppSettings::instance().settingsPath(), QSettings::IniFormat);
        QVERIFY(!ini.contains(QStringLiteral("API/Eodhd/ExtraLimitWarning")));
    }

    void test_threshold_notSavedOnCancel()
    {
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
        child<QSpinBox>(dialog, QStringLiteral("tickerThresholdSpin"))->setValue(50);
        child<QPushButton>(dialog, QStringLiteral("btnCancel"))->click();
        QCOMPARE(AppSettings::instance().eodhdExtraLimitWarning(), qint64(200));
    }

    void test_quota_colorFollowsThreshold()
    {
        const QString key = QStringLiteral("secret-key");
        AppSettings::instance().setApiKeyEodhd(key);
        ParserTestUtils::FakeNetworkAccessManager nam;
        nam.setResponse(statusUrl(key), statusJson(20, 150));   // Tag verbraucht, 150 Zusatz

        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);
        dialog.startEodhdServices(&nam);
        auto* quota = child<QLabel>(dialog, QStringLiteral("tickerQuotaLabel"));
        QVERIFY(QTest::qWaitFor([&] {
            return quota->text().startsWith(QStringLiteral("EODHD-Status: Verfügbare 0 Abrufe von 20 Abrufen")); }, 2000));
        QVERIFY2(quota->text().contains(QStringLiteral("(+ 150 Zusatzkontingent)")),
                 qPrintable(quota->text()));

        const QString red    = AppSettings::instance().logColorAt(3).name();
        const QString orange = AppSettings::instance().logColorAt(2).name();
        QVERIFY2(colorOf(quota).contains(red), qPrintable(colorOf(quota)));   // 150 < 200
        child<QSpinBox>(dialog, QStringLiteral("tickerThresholdSpin"))->setValue(100);
        QVERIFY2(colorOf(quota).contains(orange), qPrintable(colorOf(quota))); // 150 >= 100
        QCOMPARE(nam.requestCount(), 1);
    }

    void test_overview_showsPortfolio()
    {
        seedPortfolio();
        ShareTickerRepository().replaceForIsin(QStringLiteral("EODHD"), QStringLiteral("IE00B4L5Y983"),
                                               {}, QDateTime::currentDateTimeUtc());
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
        auto* table = child<QTableWidget>(dialog, QStringLiteral("tickerTable"));
        QVERIFY(table && table->isEnabled());
        QCOMPARE(table->rowCount(), 3);
        QCOMPARE(dialog.tickerListPanel()->overview().withoutIsin, 1);
        QCOMPARE(dialog.tickerListPanel()->overview().neverSearched, 1);
        // ETF gesucht, aber leer -> gewählter Ticker steht nicht mehr in der Liste.
        QCOMPARE(dialog.tickerListPanel()->overview().tickerGone, 1);
        QVERIFY(child<QLabel>(dialog, QStringLiteral("tickerSummaryLabel"))->text()
                    .startsWith(QStringLiteral("Stand: 3 Papiere")));
        Database::instance().close();
    }

    void test_overview_withoutHolding_isinNotRequired_rowStays()
    {
        // v1.40.0: komplett verkauftes Papier ohne ISIN wird nicht gemeldet,
        // bleibt aber mit neutralem Hinweis in der Tabelle.
        QVERIFY(Database::instance().open(QStringLiteral(":memory:")));
        ShareObject sold(QStringLiteral("g-sold"), QStringLiteral("XY0001"),
                         QString(), QStringLiteral("Verkauft AG"));
        QVERIFY(ShareRepository().insert(sold));
        QVERIFY(insertBuy(QStringLiteral("g-sold"), 10.0, 10.0));
        ShareObject never(QStringLiteral("g-never"), QStringLiteral("XY0002"),
                          QString(), QStringLiteral("Nie gekauft AG"));
        QVERIFY(ShareRepository().insert(never));

        ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
        auto* table = child<QTableWidget>(dialog, QStringLiteral("tickerTable"));
        QVERIFY(table && table->isEnabled());
        QCOMPARE(table->rowCount(), 2);
        const TickerCatalog::Overview view = dialog.tickerListPanel()->overview();
        QCOMPARE(view.withoutIsin, 0);
        QCOMPARE(view.withoutIsinNotHeld, 2);
        for (const TickerCatalog::OverviewRow& row : view.rows) {
            QCOMPARE(row.hint, TickerCatalog::RowHint::None);
            QCOMPARE(row.hintText, QStringLiteral("keine ISIN (kein Bestand)"));
        }
        QVERIFY2(child<QLabel>(dialog, QStringLiteral("tickerSummaryLabel"))->text()
                     .contains(QStringLiteral("2 ohne ISIN, kein Bestand")),
                 qPrintable(child<QLabel>(dialog, QStringLiteral("tickerSummaryLabel"))->text()));
        Database::instance().close();
    }

    void test_runOpen_searchesOpenIsins_blocksClosingWhileRunning()
    {
        seedPortfolio();
        const QString key = QStringLiteral("secret-key");
        AppSettings::instance().setApiKeyEodhd(key);
        ParserTestUtils::FakeNetworkAccessManager nam;
        nam.setResponse(statusUrl(key), statusJson(1, 100486));
        nam.setResponse(searchUrl(QStringLiteral("IE00B4L5Y983"), key), QByteArrayLiteral(
            R"([{"Code":"EUNL","Exchange":"XETRA","Name":"iShares","Type":"ETF","Country":"Germany","Currency":"EUR","ISIN":"IE00B4L5Y983","isPrimary":false,"previousClose":124.33,"previousCloseDate":"2026-12-15"}])"));
        nam.setResponse(searchUrl(QStringLiteral("DE0007164600"), key), QByteArrayLiteral("[]"));

        ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
        dialog.startEodhdServices(&nam);
        auto* runLabel = child<QLabel>(dialog, QStringLiteral("tickerRunLabel"));
        auto* save     = child<QPushButton>(dialog, QStringLiteral("btnSave"));
        auto* cancel   = child<QPushButton>(dialog, QStringLiteral("btnCancel"));
        auto* open     = child<QPushButton>(dialog, QStringLiteral("btnTickerUpdateOpen"));
        QVERIFY(QTest::qWaitFor([&] { return open->isEnabled(); }, 1000));

        open->click();
        QVERIFY(dialog.tickerListPanel()->isRunning());
        QVERIFY(!save->isEnabled());
        QVERIFY(!cancel->isEnabled());
        QSignalSpy rejected(&dialog, &QDialog::rejected);
        dialog.reject();                       // Schließen wird ignoriert
        QCOMPARE(rejected.count(), 0);

        QVERIFY2(QTest::qWaitFor([&] { return !dialog.tickerListPanel()->isRunning(); }, 3000),
                 qPrintable(runLabel->text()));
        QCOMPARE(runLabel->text(),
                 QStringLiteral("Ticker-Liste: 2 von 2 aktualisiert (1 mit Treffern, 1 ohne)."));
        QVERIFY(save->isEnabled());
        QVERIFY(cancel->isEnabled());
        QCOMPARE(dialog.tickerRunSummaries().size(), 1);

        // Gesucht wurden nur die beiden gültigen ISINs; "XY AG" ohne ISIN nicht.
        QCOMPARE(ShareTickerRepository().findByIsin(QStringLiteral("EODHD"),
                                                    QStringLiteral("IE00B4L5Y983")).size(), 1);
        QVERIFY(ShareTickerRepository().searchState(QStringLiteral("EODHD"),
                                                    QStringLiteral("DE0007164600")).has_value());
        QCOMPARE(dialog.tickerListPanel()->overview().neverSearched, 0);
        QCOMPARE(dialog.tickerListPanel()->overview().tickerGone, 0);

        // Danach ist nichts mehr offen.
        QVERIFY(!dialog.startTickerRun(TickerCatalog::SearchScope::Open));
        QVERIFY(runLabel->text().contains(QStringLiteral("Nichts offen")));

        // Status vor und nach dem Lauf, dazu zwei Suchen.
        QVERIFY(QTest::qWaitFor([&] { return nam.requestCount() == 4; }, 2000));
        Database::instance().close();
    }

    void test_runWithoutServices_isRefused()
    {
        seedPortfolio();
        AppSettings::instance().setApiKeyEodhd(QStringLiteral("k"));
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
        QVERIFY(!dialog.startTickerRun(TickerCatalog::SearchScope::All));
        QVERIFY(!dialog.tickerListPanel()->isRunning());
        Database::instance().close();
    }

    // ── Ticker im Grid wählen, Börsenliste (v1.39.0) ──────────────────────

private:
    static ShareTicker gridTicker(const QString& exchange, const QString& code,
                                  const QString& currency)
    {
        ShareTicker t;
        t.exchange = exchange;
        t.code     = code;
        t.currency = currency;
        t.type     = QStringLiteral("ETF");
        return t;
    }

    /// seedPortfolio() plus Ticker-Listen für ETF und SAP.
    static void seedWithTickers()
    {
        seedPortfolio();
        const QDateTime now = QDateTime::currentDateTimeUtc();
        ShareTickerRepository repo;
        QVERIFY(repo.replaceForIsin(QStringLiteral("EODHD"), QStringLiteral("IE00B4L5Y983"),
                                    { gridTicker("LSE", "IWDA", "USD"),
                                      gridTicker("F", "EUNL", "EUR"),
                                      gridTicker("XETRA", "EUNL", "EUR") }, now));
        QVERIFY(repo.replaceForIsin(QStringLiteral("EODHD"), QStringLiteral("DE0007164600"),
                                    { gridTicker("XETRA", "SAP", "EUR") }, now));
    }

private slots:

    void test_grid_selectableOnlyForEodhdWithSymbol()
    {
        seedWithTickers();
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
        auto* etf = child<QComboBox>(dialog, QStringLiteral("gridTickerCombo_g-etf"));
        auto* sap = child<QComboBox>(dialog, QStringLiteral("gridTickerCombo_g-sap"));
        QVERIFY(etf);
        QVERIFY(sap);
        QVERIFY(!child<QComboBox>(dialog, QStringLiteral("gridTickerCombo_g-xy")));   // keine ISIN

        // ETF: EODHD mit Kürzel — wählbar, aktuell EUNL.XETRA, sortiert.
        QCOMPARE(etf->count(), 3);
        QCOMPARE(etf->currentData().toString(), QStringLiteral("EUNL.XETRA"));
        QCOMPARE(etf->itemText(2), QStringLiteral("IWDA.LSE (USD)"));
        QVERIFY(etf->itemData(0, Qt::ToolTipRole).toString().contains(QStringLiteral("Börse: ")));

        // SAP: EODHD ohne Kürzel (eigene URL) — nur Ansicht.
        QCOMPARE(sap->itemText(0), QStringLiteral("1 Ticker"));
        QVERIFY(!dialog.tickerListPanel()->chooseTicker(QStringLiteral("g-sap"),
                                                        QStringLiteral("SAP.XETRA")));
        QVERIFY(dialog.tickerListPanel()->pendingChanges().isEmpty());
        Database::instance().close();
    }

    void test_grid_choose_confirmYes_switchesShare()
    {
        seedWithTickers();
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
        QString asked;
        dialog.setConfirmHandler([&](const QString& text) { asked = text; return true; });

        QVERIFY(dialog.tickerListPanel()->chooseTicker(QStringLiteral("g-etf"),
                                                       QStringLiteral("EUNL.F")));
        QCOMPARE(dialog.tickerListPanel()->pendingChanges().size(), 1);
        QVERIFY(!child<QLabel>(dialog, QStringLiteral("tickerPendingLabel"))->isHidden());
        auto* table = child<QTableWidget>(dialog, QStringLiteral("tickerTable"));
        bool arrowShown = false;
        for (int r = 0; r < table->rowCount(); ++r)
            arrowShown |= table->item(r, 2)->text() == QStringLiteral("EUNL.XETRA → EUNL.F");
        QVERIFY(arrowShown);

        QSignalSpy accepted(&dialog, &QDialog::accepted);
        child<QPushButton>(dialog, QStringLiteral("btnSave"))->click();
        QCOMPARE(accepted.count(), 1);
        QVERIFY2(asked.contains(QStringLiteral("iShares MSCI World: EUNL.XETRA → EUNL.F")),
                 qPrintable(asked));
        QCOMPARE(dialog.changedShareCount(), 1);
        QCOMPARE(ShareRepository().findByGuid(QStringLiteral("g-etf")).dailyValuesSymbol(),
                 QStringLiteral("EUNL.F"));
        QVERIFY(dialog.tickerRunSummaries().last().contains(QStringLiteral("umgestellt")));
        Database::instance().close();
    }

    void test_grid_choose_usdTicker_setsDailyValuesCurrency()
    {
        // v1.42.0: die Währung der Tageswerte geht mit dem Ticker — USD-Ticker
        // gewählt, also USD; zurück auf einen EUR-Ticker, also wieder leer.
        seedWithTickers();
        {
            ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
            dialog.setConfirmHandler([](const QString&) { return true; });
            QVERIFY(dialog.tickerListPanel()->chooseTicker(QStringLiteral("g-etf"),
                                                           QStringLiteral("IWDA.LSE")));
            child<QPushButton>(dialog, QStringLiteral("btnSave"))->click();
            QCOMPARE(ShareRepository().findByGuid(QStringLiteral("g-etf")).dailyValuesCurrency(),
                     QStringLiteral("USD"));
            QVERIFY2(dialog.tickerRunSummaries().last().contains(
                         QStringLiteral("Währung der Tageswerte jetzt USD (vorher EUR)")),
                     qPrintable(dialog.tickerRunSummaries().join(QLatin1Char('\n'))));
        }
        {
            ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
            dialog.setConfirmHandler([](const QString&) { return true; });
            QVERIFY(dialog.tickerListPanel()->chooseTicker(QStringLiteral("g-etf"),
                                                           QStringLiteral("EUNL.XETRA")));
            child<QPushButton>(dialog, QStringLiteral("btnSave"))->click();
            QVERIFY(ShareRepository().findByGuid(QStringLiteral("g-etf")).dailyValuesCurrency().isEmpty());
        }
        Database::instance().close();
    }

    void test_grid_choose_confirmNo_savesNothing()
    {
        seedWithTickers();
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
        dialog.setConfirmHandler([](const QString&) { return false; });
        QVERIFY(dialog.tickerListPanel()->chooseTicker(QStringLiteral("g-etf"),
                                                       QStringLiteral("IWDA.LSE")));
        child<QSpinBox>(dialog, QStringLiteral("tickerThresholdSpin"))->setValue(1000);

        QSignalSpy accepted(&dialog, &QDialog::accepted);
        child<QPushButton>(dialog, QStringLiteral("btnSave"))->click();
        QCOMPARE(accepted.count(), 0);                     // Dialog bleibt offen
        QCOMPARE(ShareRepository().findByGuid(QStringLiteral("g-etf")).dailyValuesSymbol(),
                 QStringLiteral("EUNL.XETRA"));
        QCOMPARE(AppSettings::instance().eodhdExtraLimitWarning(), qint64(200));
        QCOMPARE(dialog.tickerListPanel()->pendingChanges().size(), 1);   // Auswahl bleibt
        Database::instance().close();
    }

    void test_grid_chooseStoredAgain_removesPending()
    {
        seedWithTickers();
        ApiSettingsForm dialog(ShareParsingType::ApiEodhd, true);
        QVERIFY(dialog.tickerListPanel()->chooseTicker(QStringLiteral("g-etf"),
                                                       QStringLiteral("EUNL.F")));
        QVERIFY(dialog.tickerListPanel()->chooseTicker(QStringLiteral("g-etf"),
                                                       QStringLiteral("EUNL.XETRA")));
        QVERIFY(dialog.tickerListPanel()->pendingChanges().isEmpty());
        QVERIFY(child<QLabel>(dialog, QStringLiteral("tickerPendingLabel"))->isHidden());
        Database::instance().close();
    }

    void test_exchangeList_buttonLoadsAndShowsNames()
    {
        const QString key = QStringLiteral("secret-key");
        AppSettings::instance().setApiKeyEodhd(key);
        ParserTestUtils::FakeNetworkAccessManager nam;
        nam.setResponse(statusUrl(key), statusJson(1, 0));
        nam.setResponse(QUrl(QStringLiteral("https://eodhd.com/api/exchanges-list/?fmt=json&api_token=") + key),
                        QByteArrayLiteral(R"([{"Name":"XETRA Stock Exchange","Code":"XETRA","OperatingMIC":"XETR","Country":"Germany","Currency":"EUR"}])"));

        ApiSettingsForm dialog(ShareParsingType::ApiEodhd);   // ohne Portfolio möglich
        auto* label  = child<QLabel>(dialog, QStringLiteral("exchangeListLabel"));
        auto* button = child<QPushButton>(dialog, QStringLiteral("btnLoadExchangeList"));
        QVERIFY(label && button);
        QVERIFY(label->text().startsWith(QStringLiteral("Börsenliste: nicht geladen")));
        QVERIFY(!button->isEnabled());                     // vor startEodhdServices()

        dialog.startEodhdServices(&nam);
        QVERIFY(button->isEnabled());
        button->click();
        QVERIFY2(QTest::qWaitFor([&] {
                     return label->text().startsWith(QStringLiteral("Börsenliste: 1 Börsen")); }, 2000),
                 qPrintable(label->text()));
        QVERIFY(ExchangeCatalog::instance().fileExists());
        QVERIFY(dialog.tickerRunSummaries().contains(
            QStringLiteral("EODHD-Börsenliste geladen: 1 Börsen.")));
    }
};

QTEST_MAIN(TestApiSettingsForm)
#include "tst_apisettingsform.moc"
