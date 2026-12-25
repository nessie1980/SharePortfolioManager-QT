// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
//
// tst_repairclassifier.cpp — Belegfelder lesen und einstufen für die
// Reparatur-Anwendung tools/dividenden-reparatur (21.12.2026, siehe
// ARCHITECTURE.md, offener Punkt "Reparatur aus den Belegen").
//
// Bewusst mit einer eigenen, kleinen Documents.xml statt der echten: die
// Tests prüfen die Regeln der Reparatur, nicht die Bankregeln. Die echten
// Bankregeln prüft tst_documentsxml.
//
// main() setzt QLocale::setDefault(QLocale::German): NumberParser und
// ValueFormatter arbeiten über QLocale(), die CI-Runner laufen englisch.

#include <QtTest>
#include <QFile>
#include <QLocale>
#include <QTemporaryDir>

#include "ReceiptFieldExtractor.h"
#include "RepairClassifier.h"

namespace {

const char* const kTestXml = R"(<?xml version="1.0" encoding="UTF-8"?>
<Documents>
    <Bank Name="Testbank" BankIdentifierValue="1234567890" Encoding="UTF-8">
        <BankIdentifier      Name="BankIdentifier"      FoundIndex="0" ResultEmpty="true" RegexOptions="None">Depot Nr.:\s+([0-9]{1,10})</BankIdentifier>
        <BuyIdentifier       Name="BuyIdentifier"       FoundIndex="0" ResultEmpty="true" RegexOptions="None">(Wertpapierkauf)</BuyIdentifier>
        <SaleIdentifier      Name="SaleIdentifier"      FoundIndex="0" ResultEmpty="true" RegexOptions="None">(Wertpapierverkauf)</SaleIdentifier>
        <DividendIdentifier  Name="DividendIdentifier"  FoundIndex="0" ResultEmpty="true" RegexOptions="None">(Ertragsgutschrift)</DividendIdentifier>
        <BrokerageIdentifier Name="BrokerageIdentifier" FoundIndex="0" ResultEmpty="true" RegexOptions="None">(Gebuehrenabrechnung)</BrokerageIdentifier>
        <Document Type="Buy" TypeIdentifierValue="Wertpapierkauf" Encoding="UTF-8">
            <DepotNumber Name="DepotNumber" FoundIndex="0" ResultEmpty="true" RegexOptions="None">Depot Nr.:\s+([0-9]{1,10})</DepotNumber>
            <Volume      Name="Volume"      FoundIndex="0" ResultEmpty="true" RegexOptions="None">Stück\s+([0-9,. ]{1,})EUR</Volume>
        </Document>
        <Document Type="Dividend" TypeIdentifierValue="Ertragsgutschrift" Encoding="UTF-8">
            <DepotNumber Name="DepotNumber" FoundIndex="0" ResultEmpty="true" RegexOptions="None">Inhaberdepot\s+([0-9]{1,10})</DepotNumber>
            <ExDate      Name="ExDate"      FoundIndex="0" ResultEmpty="true" RegexOptions="None">Ex[- ]?Tag\s+([0-9]{1,2}[.][0-9]{1,2}[.][0-9]{1,4})</ExDate>
            <RecordDate  Name="RecordDate"  FoundIndex="0" ResultEmpty="true" RegexOptions="None">Schlusstag\s+([0-9]{1,2}[.][0-9]{1,2}[.][0-9]{1,4})</RecordDate>
            <Volume      Name="Volume"      FoundIndex="0" ResultEmpty="true" RegexOptions="None">Nominale\s+([0-9,.]{1,})\s+Stück</Volume>
        </Document>
    </Bank>
</Documents>
)";

QString dividendText(const QString& extra)
{
    return QStringLiteral("Depot Nr.: 1234567890\nErtragsgutschrift\n"
                          "Inhaberdepot 1234567890\n"
                          "Nominale 162,7344 Stück\n") + extra
         + QStringLiteral("\nZahltag 17.12.2025\n");
}

ReceiptFields recognizedReceipt()
{
    ReceiptFields r;
    r.recognized  = true;
    r.depotNumber = QStringLiteral("1234567890");
    return r;
}

} // namespace

class TestRepairClassifier : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir   m_dir;
    DocumentsConfig m_config;

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
        const QString path = m_dir.filePath(QStringLiteral("Documents.xml"));
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(kTestXml);
        f.close();
        QCOMPARE(m_config.load(path), DocumentsConfig::LoadResult::Success);
    }

    // ── ReceiptFieldExtractor ─────────────────────────────────────────────

    void test_extract_dividend_readsDepotVolumeAndExDate()
    {
        const ReceiptFields r = ReceiptFieldExtractor::extract(
            dividendText(QStringLiteral("Ex-Tag 15.12.2025")), m_config, DocumentType::Dividend);

        QVERIFY2(r.recognized, qPrintable(r.failReason));
        QCOMPARE(r.depotNumber, QStringLiteral("1234567890"));
        QCOMPARE(r.depotNumberInReceipt, QStringLiteral("1234567890"));
        QVERIFY(r.volumeValid);
        QCOMPARE(r.volume, 162.7344);
        QCOMPARE(r.exDate, QDate(2025, 12, 15));
        QVERIFY(r.recordDateRaw.isEmpty());
    }

    void test_extract_dividend_recordDateOnly()
    {
        const ReceiptFields r = ReceiptFieldExtractor::extract(
            dividendText(QStringLiteral("Schlusstag 14.12.2025")), m_config, DocumentType::Dividend);

        QVERIFY(r.recognized);
        QVERIFY(!r.exDate.isValid());
        QCOMPARE(r.recordDateRaw, QStringLiteral("14.12.2025"));
    }

    void test_extract_buy_volumeWithFiveDecimalsAndGroupSeparator()
    {
        const ReceiptFields r = ReceiptFieldExtractor::extract(
            QStringLiteral("Depot Nr.: 1234567890\nWertpapierkauf\nStück 1.234,56789 EUR\n"),
            m_config, DocumentType::Buy);

        QVERIFY2(r.recognized, qPrintable(r.failReason));
        QVERIFY(r.volumeValid);
        QCOMPARE(r.volume, 1234.56789);
    }

    void test_extract_unknownBank_notRecognized()
    {
        const ReceiptFields r = ReceiptFieldExtractor::extract(
            QStringLiteral("Depot Nr.: 9999999999\nErtragsgutschrift\n"),
            m_config, DocumentType::Dividend);

        QVERIFY(!r.recognized);
        QVERIFY2(r.failReason.contains(QStringLiteral("nicht erkannt")), qPrintable(r.failReason));
    }

    void test_extract_otherDocumentType_notRecognized()
    {
        // Positiv als Kauf erkannt, erwartet war eine Dividende.
        const ReceiptFields r = ReceiptFieldExtractor::extract(
            QStringLiteral("Depot Nr.: 1234567890\nWertpapierkauf\nStück 10 EUR\n"),
            m_config, DocumentType::Dividend);

        QVERIFY(!r.recognized);
        QVERIFY2(r.failReason.contains(QStringLiteral("Belegart passt nicht")), qPrintable(r.failReason));
    }

    void test_extract_noRulesForType_notRecognized()
    {
        const ReceiptFields r = ReceiptFieldExtractor::extract(
            QStringLiteral("Depot Nr.: 1234567890\nWertpapierverkauf\n"),
            m_config, DocumentType::Sale);

        QVERIFY(!r.recognized);
        QVERIFY2(r.failReason.contains(QStringLiteral("Keine Regeln")), qPrintable(r.failReason));
    }

    void test_extract_emptyText_notRecognized()
    {
        const ReceiptFields r = ReceiptFieldExtractor::extract(
            QStringLiteral("  \n"), m_config, DocumentType::Dividend);
        QVERIFY(!r.recognized);
    }

    // ── Stückzahl ─────────────────────────────────────────────────────────

    void test_classifyVolume_fifthDecimalMissing_isFill()
    {
        ReceiptFields r = recognizedReceipt();
        r.volumeRaw = QStringLiteral("0,56153"); r.volumeValid = true; r.volume = 0.56153;

        const RepairFinding f = RepairClassifier::classifyVolume(0.5615, r);
        QCOMPARE(f.category, RepairCategory::Fill);
        QCOMPARE(f.newNumber, 0.56153);
        QVERIFY(f.preselected());
    }

    void test_classifyVolume_equal_isAlreadyOk()
    {
        ReceiptFields r = recognizedReceipt();
        r.volumeRaw = QStringLiteral("10"); r.volumeValid = true; r.volume = 10.0;

        const RepairFinding f = RepairClassifier::classifyVolume(10.0, r);
        QCOMPARE(f.category, RepairCategory::AlreadyOk);
        QVERIFY(!f.selectable());
    }

    void test_classifyVolume_wholeNumberInDb_fractionInReceipt_isDeviation()
    {
        // Anmerkung Nessie (21.12.2026): auch ganze Stückzahlen prüfen —
        // der Beleg kann Bruchstücke nennen.
        ReceiptFields r = recognizedReceipt();
        r.volumeRaw = QStringLiteral("10,5"); r.volumeValid = true; r.volume = 10.5;

        const RepairFinding f = RepairClassifier::classifyVolume(10.0, r);
        QCOMPARE(f.category, RepairCategory::Deviation);
        QVERIFY(f.selectable());
        QVERIFY(!f.preselected());
    }

    void test_classifyVolume_wholeNumberInDb_tinyFractionInReceipt_isFill()
    {
        // 10,00003 auf vier Stellen gerundet ist 10,0000 — das Bild einer
        // gekürzten fünften Stelle, auch bei ganzer Zahl in der Datenbank.
        ReceiptFields r = recognizedReceipt();
        r.volumeRaw = QStringLiteral("10,00003"); r.volumeValid = true; r.volume = 10.00003;

        QCOMPARE(RepairClassifier::classifyVolume(10.0, r).category, RepairCategory::Fill);
    }

    void test_classifyVolume_missingOrUnreadable_isManual()
    {
        ReceiptFields r = recognizedReceipt();
        QCOMPARE(RepairClassifier::classifyVolume(1.0, r).category, RepairCategory::Manual);

        r.volumeRaw = QStringLiteral("abc");
        const RepairFinding f = RepairClassifier::classifyVolume(1.0, r);
        QCOMPARE(f.category, RepairCategory::Manual);
        QVERIFY2(f.reason.contains(QStringLiteral("nicht lesbar")), qPrintable(f.reason));
    }

    void test_classifyVolume_noReceipt_isManualWithReason()
    {
        const RepairFinding f = RepairClassifier::classifyVolume(
            1.0, ReceiptFields(), QStringLiteral("Datei fehlt"));
        QCOMPARE(f.category, RepairCategory::Manual);
        QCOMPARE(f.reason, QStringLiteral("Datei fehlt"));
    }

    // ── Ex-Tag ────────────────────────────────────────────────────────────

    void test_isExDateMissing()
    {
        QVERIFY(RepairClassifier::isExDateMissing(QString()));
        QVERIFY(RepairClassifier::isExDateMissing(QStringLiteral("  ")));
        QVERIFY(RepairClassifier::isExDateMissing(QStringLiteral("2000-01-01")));
        QVERIFY(RepairClassifier::isExDateMissing(QStringLiteral("kein Datum")));
        QVERIFY(!RepairClassifier::isExDateMissing(QStringLiteral("2026-12-14")));
    }

    void test_classifyExDate_fromReceipt_isFillWithIsoDate()
    {
        ReceiptFields r = recognizedReceipt();
        r.exDateRaw = QStringLiteral("15.12.2025"); r.exDate = QDate(2025, 12, 15);

        const RepairFinding f = RepairClassifier::classifyExDate(r, QDate(2025, 12, 17));
        QCOMPARE(f.category, RepairCategory::Fill);
        QCOMPARE(f.newValue, QStringLiteral("2025-12-15"));
    }

    void test_classifyExDate_onlyRecordDate_isManualAndNamesIt()
    {
        // Kein Ex-Tag aus dem Schlusstag errechnen (gleiche Regel wie im
        // Dividendendialog) — nur nennen.
        ReceiptFields r = recognizedReceipt();
        r.recordDateRaw = QStringLiteral("14.03.2019");

        const RepairFinding f = RepairClassifier::classifyExDate(r, QDate(2019, 3, 20));
        QCOMPARE(f.category, RepairCategory::Manual);
        QVERIFY2(f.reason.contains(QStringLiteral("14.03.2019")), qPrintable(f.reason));
        QVERIFY2(f.reason.contains(QStringLiteral("von Hand")), qPrintable(f.reason));
        QVERIFY(f.newValue.isEmpty());
    }

    void test_classifyExDate_afterPayday_isManual()
    {
        ReceiptFields r = recognizedReceipt();
        r.exDateRaw = QStringLiteral("20.12.2025"); r.exDate = QDate(2025, 12, 20);

        QCOMPARE(RepairClassifier::classifyExDate(r, QDate(2025, 12, 17)).category,
                 RepairCategory::Manual);
    }

    void test_classifyExDate_notRecognized_isManual()
    {
        ReceiptFields r;
        r.failReason = QStringLiteral("Bank/Depot im Beleg nicht erkannt");

        const RepairFinding f = RepairClassifier::classifyExDate(r, QDate(2025, 12, 17));
        QCOMPARE(f.category, RepairCategory::Manual);
        QVERIFY(f.reason.startsWith(QStringLiteral("Bank/Depot im Beleg nicht erkannt")));
        QVERIFY(f.reason.contains(QStringLiteral("von Hand")));
    }

    // ── Depotnummer ───────────────────────────────────────────────────────

    void test_classifyDepot_fromReceipt_isFill()
    {
        ReceiptFields r = recognizedReceipt();
        r.depotNumberInReceipt = QStringLiteral("1234567890");

        const RepairFinding f = RepairClassifier::classifyDepot(r);
        QCOMPARE(f.category, RepairCategory::Fill);
        QCOMPARE(f.newValue, QStringLiteral("1234567890"));
    }

    void test_classifyDepot_receiptNamesOtherDepot_isManual()
    {
        ReceiptFields r = recognizedReceipt();
        r.depotNumberInReceipt = QStringLiteral("5555555555");

        const RepairFinding f = RepairClassifier::classifyDepot(r);
        QCOMPARE(f.category, RepairCategory::Manual);
        QVERIFY(f.newValue.isEmpty());
    }

    void test_classifyDepot_notRecognized_isManualNoDerivation()
    {
        // Nessies Vorgabe (21.12.2026): ohne Beleg nichts ableiten.
        const RepairFinding f = RepairClassifier::classifyDepot(
            ReceiptFields(), QStringLiteral("Kein Beleg hinterlegt"));
        QCOMPARE(f.category, RepairCategory::Manual);
        QVERIFY(f.newValue.isEmpty());
        QVERIFY(f.reason.contains(QStringLiteral("von Hand")));
    }

    void test_isDepotMissing()
    {
        QVERIFY(RepairClassifier::isDepotMissing(QString()));
        QVERIFY(RepairClassifier::isDepotMissing(QStringLiteral("  ")));
        QVERIFY(!RepairClassifier::isDepotMissing(QStringLiteral("8006189848")));
    }
};

int main(int argc, char* argv[])
{
    QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
    QCoreApplication app(argc, argv);
    TestRepairClassifier test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_repairclassifier.moc"
