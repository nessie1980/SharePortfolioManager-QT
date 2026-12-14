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
#include "../../app/config/AppSettings.h"
#include "../../app/utils/ShareApiUrl.h"

// ─────────────────────────────────────────────────────────────────────────────
// tst_apisettingsform — Dialog "API-Einstellungen" (v1.35.0, 12.12.2026).
//
// Dritter Schritt der zentralen API-URL-Vorlagen: ein Reiter je Quelle
// (Yahoo, EODHD) mit Schlüssel, Kurs- und Tageswerte-Vorlage, Prüfung,
// Vorschau und "Genutzt von". Einzelner QDialog ohne IView/IModel/Presenter,
// analog TraySettingsForm — eigene Executable, braucht weder Datenbank noch
// MainWindow. QDialog::exec() wird nicht aufgerufen; die Tests sprechen die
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
};

QTEST_MAIN(TestApiSettingsForm)
#include "tst_apisettingsform.moc"
