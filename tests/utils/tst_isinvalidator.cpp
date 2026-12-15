// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
//
// Unit tests for IsinValidator — format and check digit of an ISIN
// (v1.36.1). Header-only, no database, no network.
#include <QtTest>

#include "../../app/utils/IsinValidator.h"

class TestIsinValidator : public QObject
{
    Q_OBJECT

private slots:

    void test_isValid_realIsins_data()
    {
        QTest::addColumn<QString>("isin");
        // Aus Nessies Portfolio bzw. den Testabrufen vom 15.12.2026.
        QTest::newRow("SAP")            << QStringLiteral("DE0007164600");
        QTest::newRow("Allianz")        << QStringLiteral("DE0008404005");
        QTest::newRow("Bayer")          << QStringLiteral("DE000BAY0017");
        QTest::newRow("adidas")         << QStringLiteral("DE000A1EWWW0");
        QTest::newRow("Apple")          << QStringLiteral("US0378331005");
        QTest::newRow("iShares World")  << QStringLiteral("IE00B4L5Y983");
        QTest::newRow("Templeton fund") << QStringLiteral("LU0114760746");
        QTest::newRow("EUFUND fund")    << QStringLiteral("LU1508476725");
    }

    void test_isValid_realIsins()
    {
        QFETCH(QString, isin);
        QVERIFY2(IsinValidator::isValid(isin), qPrintable(isin));
        QVERIFY(IsinValidator::errorText(isin).isEmpty());
    }

    void test_computeCheckDigit_matchesLastDigit()
    {
        QCOMPARE(IsinValidator::computeCheckDigit(QStringLiteral("DE0007164600")), 0);
        QCOMPARE(IsinValidator::computeCheckDigit(QStringLiteral("US0378331005")), 5);
        QCOMPARE(IsinValidator::computeCheckDigit(QStringLiteral("IE00B4L5Y983")), 3);
        QCOMPARE(IsinValidator::computeCheckDigit(QStringLiteral("LU0114760746")), 6);
    }

    void test_wrongCheckDigit_isInvalid()
    {
        QVERIFY(!IsinValidator::isValid(QStringLiteral("DE0007164601")));
        QVERIFY(!IsinValidator::isValid(QStringLiteral("US0378331006")));
        QVERIFY(IsinValidator::hasValidFormat(QStringLiteral("US0378331006")));
        QVERIFY(IsinValidator::errorText(QStringLiteral("US0378331006"))
                    .contains(QStringLiteral("erwartet 5")));
    }

    void test_swappedDigits_isInvalid()
    {
        // Häufigster Tippfehler: zwei Ziffern vertauscht.
        QVERIFY(!IsinValidator::isValid(QStringLiteral("DE0007146600")));
    }

    void test_normalized_trimsAndUppercases()
    {
        QCOMPARE(IsinValidator::normalized(QStringLiteral("  ie00b4l5y983 ")),
                 QStringLiteral("IE00B4L5Y983"));
        QVERIFY(IsinValidator::isValid(QStringLiteral(" ie00b4l5y983 ")));
    }

    void test_invalidFormat_data()
    {
        QTest::addColumn<QString>("isin");
        QTest::newRow("empty")          << QString();
        QTest::newRow("too short")      << QStringLiteral("DE000716460");
        QTest::newRow("too long")       << QStringLiteral("DE00071646000");
        QTest::newRow("digit country")  << QStringLiteral("1E00B4L5Y983");
        QTest::newRow("letter check")   << QStringLiteral("IE00B4L5Y98X");
        QTest::newRow("inner space")    << QStringLiteral("DE000 716460");
        QTest::newRow("special char")   << QStringLiteral("DE000716-600");
        QTest::newRow("search example") << QStringLiteral("I0000");
    }

    void test_invalidFormat()
    {
        QFETCH(QString, isin);
        QVERIFY(!IsinValidator::hasValidFormat(isin));
        QVERIFY(!IsinValidator::isValid(isin));
        QCOMPARE(IsinValidator::computeCheckDigit(isin), -1);
        QVERIFY(!IsinValidator::errorText(isin).isEmpty());
    }

    void test_errorText_emptyAsksForInput()
    {
        QCOMPARE(IsinValidator::errorText(QStringLiteral("   ")),
                 QStringLiteral("Bitte eine ISIN eingeben."));
    }
};

QTEST_MAIN(TestIsinValidator)
#include "tst_isinvalidator.moc"
