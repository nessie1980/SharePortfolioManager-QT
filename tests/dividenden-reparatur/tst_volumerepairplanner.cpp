// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
//
// tst_volumerepairplanner.cpp — Mengen-Regel der Reparatur-Anwendung
// tools/dividenden-reparatur (21.12.2026, siehe ARCHITECTURE.md, offener
// Punkt "Reparatur aus den Belegen"). Die Zuordnung zwischen Verkäufen und
// Käufen bleibt, nur die Mengen ändern sich.

#include <QtTest>
#include <QLocale>

#include "VolumeRepairPlanner.h"

namespace {

PlanBuy buy(const QString& guid, const QDate& date, double oldVol, double newVol, double sold)
{
    return PlanBuy{ guid, date, oldVol, newVol, sold };
}

PlanSale sale(const QString& guid, const QDate& date, double oldVol, double newVol)
{
    return PlanSale{ guid, date, date.toString(Qt::ISODate) + QStringLiteral("T00:00:00"),
                     oldVol, newVol };
}

PlanDetail detail(qint64 id, const QString& saleGuid, const QString& buyGuid, double vol)
{
    return PlanDetail{ id, saleGuid, buyGuid, vol };
}

const PlanDetailChange* findDetail(const PlanShareResult& r, qint64 id)
{
    for (const PlanDetailChange& c : r.detailChanges)
        if (c.id == id) return &c;
    return nullptr;
}

const PlanVolumeSoldChange* findSold(const PlanShareResult& r, const QString& buyGuid)
{
    for (const PlanVolumeSoldChange& c : r.volumeSoldChanges)
        if (c.buyGuid == buyGuid) return &c;
    return nullptr;
}

const QDate kD1(2020, 1, 10);
const QDate kD2(2021, 1, 10);
const QDate kD3(2022, 1, 10);
const QDate kD4(2023, 1, 10);

} // namespace

class TestVolumeRepairPlanner : public QObject
{
    Q_OBJECT

private slots:
    void test_noCorrection_nothingToDo()
    {
        PlanShareInput in;
        in.buys    = { buy("K1", kD1, 10.0, 10.0, 10.0) };
        in.sales   = { sale("V1", kD2, 10.0, 10.0) };
        in.details = { detail(1, "V1", "K1", 10.0) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY(r.consistent);
        QVERIFY(r.detailChanges.isEmpty());
        QVERIFY(r.volumeSoldChanges.isEmpty());
    }

    void test_conceptExample_buyAndSaleCorrected()
    {
        // Rechenbeispiel aus dem Konzept: K1 komplett und von K2 zwei Stück
        // an V1; K1 und V1 bekommen beide ihre fünfte Stelle.
        PlanShareInput in;
        in.buys    = { buy("K1", kD1, 10.1234, 10.12345, 10.1234),
                       buy("K2", kD2,  5.0,     5.0,      2.0) };
        in.sales   = { sale("V1", kD3, 12.1234, 12.12345) };
        in.details = { detail(1, "V1", "K1", 10.1234),
                       detail(2, "V1", "K2",  2.0) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY2(r.consistent, qPrintable(r.reason));

        const PlanDetailChange* d1 = findDetail(r, 1);
        QVERIFY(d1);
        QCOMPARE(d1->newVolume, 10.12345);
        QVERIFY2(!findDetail(r, 2), "V1-K2 muss bei 2 Stück bleiben");

        const PlanVolumeSoldChange* s1 = findSold(r, "K1");
        QVERIFY(s1);
        QCOMPARE(s1->newVolumeSold, 10.12345);
        QVERIFY(!findSold(r, "K2"));
    }

    void test_buyWithRemainder_onlyRemainderGrows()
    {
        // K1 nicht aufgebraucht: Zuordnung und volume_sold bleiben, nur der
        // Rest von K1 wird um die fünfte Stelle größer.
        PlanShareInput in;
        in.buys    = { buy("K1", kD1, 10.1234, 10.12345, 5.0) };
        in.sales   = { sale("V1", kD2, 5.0, 5.0) };
        in.details = { detail(1, "V1", "K1", 5.0) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY2(r.consistent, qPrintable(r.reason));
        QVERIFY(r.detailChanges.isEmpty());
        QVERIFY(r.volumeSoldChanges.isEmpty());
    }

    void test_saleCorrection_goesToLastDetail()
    {
        PlanShareInput in;
        in.buys    = { buy("K1", kD1, 10.0, 10.0, 10.0),
                       buy("K2", kD2, 10.0, 10.0,  2.1234) };
        in.sales   = { sale("V1", kD3, 12.1234, 12.12345) };
        in.details = { detail(1, "V1", "K1", 10.0),
                       detail(2, "V1", "K2",  2.1234) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY2(r.consistent, qPrintable(r.reason));
        QVERIFY(!findDetail(r, 1));
        QVERIFY(findDetail(r, 2));
        QCOMPARE(findDetail(r, 2)->newVolume, 2.12345);
        QVERIFY(findSold(r, "K2"));
        QCOMPARE(findSold(r, "K2")->newVolumeSold, 2.12345);
    }

    void test_twoSalesConsumeOneBuy_secondSaleTakesTheRest()
    {
        PlanShareInput in;
        in.buys    = { buy("K1", kD1, 10.1234, 10.12345, 10.1234) };
        in.sales   = { sale("V1", kD2, 5.0,    5.0),
                       sale("V2", kD3, 5.1234, 5.12345) };
        in.details = { detail(1, "V1", "K1", 5.0),
                       detail(2, "V2", "K1", 5.1234) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY2(r.consistent, qPrintable(r.reason));
        QVERIFY(!findDetail(r, 1));
        QCOMPARE(findDetail(r, 2)->newVolume, 5.12345);
        QCOMPARE(findSold(r, "K1")->newVolumeSold, 10.12345);
    }

    void test_splitBetweenBuyAndSale_detailStaysInBuyScale()
    {
        // 2:1-Split zwischen Kauf und Verkauf: der Verkauf zählt doppelt so
        // viele Stücke, die Zuordnung liegt in der Skala des Kaufs.
        PlanShareInput in;
        in.splits  = { ShareSplitObject(QStringLiteral("s1"), QStringLiteral("share"),
                                        kD2, 2.0, 1.0) };
        in.buys    = { buy("K1", kD1, 10.1234, 10.12345, 10.1234) };
        in.sales   = { sale("V1", kD3, 20.2468, 20.2469) };
        in.details = { detail(1, "V1", "K1", 10.1234) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY2(r.consistent, qPrintable(r.reason));
        QVERIFY(findDetail(r, 1));
        QCOMPARE(findDetail(r, 1)->newVolume, 10.12345);
        QCOMPARE(findSold(r, "K1")->newVolumeSold, 10.12345);
    }

    void test_oldDataInconsistent_shareIsSkipped()
    {
        // volume_sold passt nicht zur Summe der Zuordnungen — Altdaten wie
        // der Google-Fall vom 10.08.2026.
        PlanShareInput in;
        in.buys    = { buy("K1", kD1, 10.1234, 10.12345, 200.0) };
        in.sales   = { sale("V1", kD2, 10.1234, 10.12345) };
        in.details = { detail(1, "V1", "K1", 10.1234) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY(!r.consistent);
        QVERIFY(r.reason.contains(QStringLiteral("Altdaten")));
        QVERIFY(r.detailChanges.isEmpty());
        QVERIFY(r.volumeSoldChanges.isEmpty());
    }

    void test_largeChange_shareIsSkipped()
    {
        // Eine echte Abweichung von 0,5 Stück ist kein Rundungsrest.
        PlanShareInput in;
        in.buys    = { buy("K1", kD1, 10.0, 10.5, 10.0),
                       buy("K2", kD2, 10.0, 10.0,  2.0) };
        in.sales   = { sale("V1", kD3, 12.0, 12.0) };
        in.details = { detail(1, "V1", "K1", 10.0),
                       detail(2, "V1", "K2",  2.0) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY(!r.consistent);
    }

    void test_buyCorrectedDownward_wouldOversell_shareIsSkipped()
    {
        PlanShareInput in;
        in.buys    = { buy("K1", kD1, 10.1235, 10.12345, 10.1235) };
        in.sales   = { sale("V1", kD2, 10.1235, 10.1235) };
        in.details = { detail(1, "V1", "K1", 10.1235) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY(!r.consistent);
        QVERIFY2(r.reason.contains(QStringLiteral("mehr verkauft")), qPrintable(r.reason));
    }

    void test_unknownBuyInDetail_shareIsSkipped()
    {
        PlanShareInput in;
        in.buys    = { buy("K1", kD1, 10.1234, 10.12345, 10.1234) };
        in.sales   = { sale("V1", kD2, 10.1234, 10.12345) };
        in.details = { detail(1, "V1", "K9", 10.1234) };

        QVERIFY(!VolumeRepairPlanner::plan(in).consistent);
    }

    void test_saleWithoutDetails_onlySaleChanges()
    {
        PlanShareInput in;
        in.buys  = { buy("K1", kD1, 10.0, 10.0, 0.0) };
        in.sales = { sale("V1", kD2, 5.1234, 5.12345) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY2(r.consistent, qPrintable(r.reason));
        QVERIFY(r.detailChanges.isEmpty());
        QVERIFY(r.volumeSoldChanges.isEmpty());
    }

    void test_detailsOrderedByBuyDate_notByInputOrder()
    {
        // Zuordnungen kommen in beliebiger Reihenfolge; maßgeblich ist das
        // Kaufdatum. Der jüngere Kauf K2 bekommt den Rest.
        PlanShareInput in;
        in.buys    = { buy("K2", kD2, 10.0,    10.0,     2.0),
                       buy("K1", kD1, 10.1234, 10.12345, 10.1234) };
        in.sales   = { sale("V1", kD4, 12.1234, 12.12345) };
        in.details = { detail(7, "V1", "K2",  2.0),
                       detail(3, "V1", "K1", 10.1234) };

        const PlanShareResult r = VolumeRepairPlanner::plan(in);
        QVERIFY2(r.consistent, qPrintable(r.reason));
        QCOMPARE(findDetail(r, 3)->newVolume, 10.12345);
        QVERIFY(!findDetail(r, 7));
    }
};

int main(int argc, char* argv[])
{
    QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
    QCoreApplication app(argc, argv);
    TestVolumeRepairPlanner test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_volumerepairplanner.moc"
