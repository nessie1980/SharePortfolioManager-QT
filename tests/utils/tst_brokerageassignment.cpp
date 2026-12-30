// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include <QtTest>

#include "../../app/utils/BrokerageAssignment.h"

/**
 * @brief Unit-Tests für BrokerageAssignment (30.12.2026, v1.42.3): welcher
 * Kosteneintrag zu welchem Kauf, zu einem Verkauf oder zu keinem gehört.
 */
class TestBrokerageAssignment : public QObject
{
    Q_OBJECT

private:
    static BrokerageObject entry(const QString& guid, const QString& buyGuid,
                                 const QString& saleGuid, double provision,
                                 double reduction = 0.0)
    {
        return BrokerageObject(guid, QStringLiteral("share-1"), buyGuid, saleGuid,
                               QStringLiteral("2026-01-10T10:00:00"),
                               provision, 0.0, 0.0, reduction);
    }

private slots:

    void test_kindOf_threeKinds()
    {
        QVERIFY(BrokerageAssignment::kindOf(entry(QStringLiteral("k1"), QStringLiteral("b1"),
                                                  QString(), 1.0)) == BrokerageKind::Buy);
        QVERIFY(BrokerageAssignment::kindOf(entry(QStringLiteral("k2"), QString(),
                                                  QStringLiteral("s1"), 1.0)) == BrokerageKind::Sale);
        QVERIFY(BrokerageAssignment::kindOf(entry(QStringLiteral("k3"), QString(),
                                                  QString(), 1.0)) == BrokerageKind::Standalone);
    }

    void test_kindOf_buyAndSale_countsAsBuy()
    {
        QVERIFY(BrokerageAssignment::kindOf(entry(QStringLiteral("k1"), QStringLiteral("b1"),
                                                  QStringLiteral("s1"), 1.0)) == BrokerageKind::Buy);
    }

    void test_forBuy_singleEntry_isReturnedUnchanged()
    {
        const BrokerageAssignment costs({ entry(QStringLiteral("k1"), QStringLiteral("b1"),
                                                QString(), 12.5, 2.5),
                                          entry(QStringLiteral("k2"), QStringLiteral("b2"),
                                                QString(), 4.0) });

        const BrokerageObject b1 = costs.forBuy(QStringLiteral("b1"));
        QCOMPARE(b1.guid(), QStringLiteral("k1"));
        QCOMPARE(b1.brokerage(), 12.5);
        QCOMPARE(b1.reduction(), 2.5);
        QCOMPARE(b1.brokerageReduction(), 10.0);
        QCOMPARE(costs.forBuy(QStringLiteral("b2")).brokerageReduction(), 4.0);
    }

    void test_forBuy_unknownBuy_isInvalidAndZero()
    {
        const QList<BrokerageObject> entries{ entry(QStringLiteral("k1"), QStringLiteral("b1"),
                                                    QString(), 12.5) };
        const BrokerageAssignment costs(entries);

        const BrokerageObject none = costs.forBuy(QStringLiteral("b9"));
        QVERIFY(!none.isValid());
        QCOMPARE(none.brokerage(), 0.0);
        QCOMPARE(none.reduction(), 0.0);
        QCOMPARE(none.brokerageReduction(), 0.0);
    }

    void test_forBuy_severalEntries_areSummed()
    {
        // Legt die Anwendung nicht an; falls es vorkommt, darf kein Betrag
        // verloren gehen. Identität (GUID) vom ersten Eintrag.
        const BrokerageAssignment costs({
            BrokerageObject(QStringLiteral("k1"), QStringLiteral("share-1"), QStringLiteral("b1"),
                            QString(), QStringLiteral("2026-01-10T10:00:00"), 10.0, 1.0, 0.5, 2.0),
            BrokerageObject(QStringLiteral("k2"), QStringLiteral("share-1"), QStringLiteral("b1"),
                            QString(), QStringLiteral("2026-01-11T10:00:00"), 5.0, 2.0, 0.5, 1.0) });

        const BrokerageObject b1 = costs.forBuy(QStringLiteral("b1"));
        QCOMPARE(b1.guid(), QStringLiteral("k1"));
        QCOMPARE(b1.provision(), 15.0);
        QCOMPARE(b1.brokerFee(), 3.0);
        QCOMPARE(b1.traderFee(), 1.0);
        QCOMPARE(b1.brokerage(), 19.0);
        QCOMPARE(b1.reduction(), 3.0);
        QCOMPARE(b1.brokerageReduction(), 16.0);
    }

    void test_standalone_onlyEntriesWithoutLink()
    {
        const BrokerageAssignment costs({ entry(QStringLiteral("k1"), QStringLiteral("b1"),
                                                QString(), 1.0),
                                          entry(QStringLiteral("k2"), QString(), QString(), 7.0),
                                          entry(QStringLiteral("k3"), QString(),
                                                QStringLiteral("s1"), 2.0),
                                          entry(QStringLiteral("k4"), QString(), QString(), 3.0) });

        QCOMPARE(costs.standalone().size(), 2);
        QCOMPARE(costs.standalone().at(0).guid(), QStringLiteral("k2"));
        QCOMPARE(costs.standalone().at(1).guid(), QStringLiteral("k4"));
    }

    void test_emptyList()
    {
        const BrokerageAssignment costs(QList<BrokerageObject>{});
        QVERIFY(costs.standalone().isEmpty());
        QVERIFY(!costs.forBuy(QStringLiteral("b1")).isValid());
    }
};

QTEST_MAIN(TestBrokerageAssignment)
#include "tst_brokerageassignment.moc"
