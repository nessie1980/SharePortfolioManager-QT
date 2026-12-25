// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
//
// tst_repairdatabase.cpp — Lesen und Schreiben der Reparatur-Anwendung
// tools/dividenden-reparatur (21.12.2026, siehe ARCHITECTURE.md, offener
// Punkt "Reparatur aus den Belegen").
//
// Gegen eine Datei-Datenbank, deren Schema Database::open() anlegt — so
// prüfen die Tests gegen dasselbe Schema wie die Hauptanwendung. Danach
// wird die Verbindung der Database-Klasse geschlossen; RepairDatabase
// arbeitet mit einer eigenen.

#include <QtTest>
#include <QFileInfo>
#include <QLocale>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>

#include "RepairDatabase.h"

#include "Database.h"

class TestRepairDatabase : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    QString       m_dbPath;
    int           m_counter = 0;

    void exec(QSqlQuery& q, const QString& sql)
    {
        QVERIFY2(q.exec(sql), qPrintable(q.lastError().text() + QStringLiteral(" | ") + sql));
    }

    /// Legt eine frische Datenbank mit einer Aktie, zwei Käufen, einem
    /// Verkauf mit zwei Zuordnungen, einer Dividende ohne Ex-Tag/Depot und
    /// einem Split an.
    void createDatabase()
    {
        m_dbPath = m_dir.filePath(QStringLiteral("repair_%1.db").arg(++m_counter));

        // Database::open() nur für das Schema, dann wieder schliessen —
        // connection() ist privat, die Testdaten kommen über eine eigene
        // Verbindung hinein.
        QVERIFY(Database::instance().open(m_dbPath));
        Database::instance().close();

        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("seed"));
            db.setDatabaseName(m_dbPath);
            QVERIFY(db.open());
            seed(db);
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("seed"));
    }

    void seed(const QSqlDatabase& db)
    {
        QSqlQuery q(db);
        exec(q, QStringLiteral("INSERT INTO shares (guid, wkn, name) VALUES ('S1', 'WKN1', 'Test AG')"));
        exec(q, QStringLiteral("INSERT INTO buys (guid, share_guid, depot_number, order_number, datetime, "
                               "volume, volume_sold, price, document) VALUES "
                               "('K1', 'S1', '111', 'o1', '2020-01-10T00:00:00', 10.1234, 10.1234, 50.0, '/belege/k1.pdf'), "
                               "('K2', 'S1', '111', 'o2', '2021-01-10T00:00:00', 5.0, 2.0, 60.0, '')"));
        exec(q, QStringLiteral("INSERT INTO sales (guid, share_guid, depot_number, order_number, datetime, "
                               "volume, sale_price) VALUES "
                               "('V1', 'S1', '111', 'o3', '2022-01-10T00:00:00', 12.1234, 70.0)"));
        exec(q, QStringLiteral("INSERT INTO sale_buy_details (sale_guid, buy_guid, datetime, volume, buy_price) VALUES "
                               "('V1', 'K1', '2020-01-10T00:00:00', 10.1234, 50.0), "
                               "('V1', 'K2', '2021-01-10T00:00:00', 2.0, 60.0)"));
        exec(q, QStringLiteral("INSERT INTO dividends (guid, share_guid, datetime, rate, volume, document) VALUES "
                               "('D1', 'S1', '2021-06-15T00:00:00', 1.5, 15.1234, '/belege/d1.pdf')"));
        exec(q, QStringLiteral("INSERT INTO share_splits (guid, share_guid, date, ratio_new, ratio_old) VALUES "
                               "('SP1', 'S1', '2023-07-18', 2.0, 1.0)"));
    }

    qint64 detailId(const RepairPortfolio& p, const QString& buyGuid) const
    {
        for (const RepairDetail& d : p.details)
            if (d.buyGuid == buyGuid) return d.id;
        return -1;
    }

    double scalar(const QString& sql)
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("verify"));
        db.setDatabaseName(m_dbPath);
        double value = -1.0;
        if (db.open()) {
            QSqlQuery q(db);
            if (q.exec(sql) && q.next())
                value = q.value(0).toDouble();
        }
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("verify"));
        return value;
    }

    QString text(const QString& sql)
    {
        QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("verify"));
        db.setDatabaseName(m_dbPath);
        QString value = QStringLiteral("<fehlt>");
        if (db.open()) {
            QSqlQuery q(db);
            if (q.exec(sql) && q.next())
                value = q.value(0).toString();
        }
        db.close();
        db = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("verify"));
        return value;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
    }

    void test_load_readsAllTables()
    {
        createDatabase();
        RepairPortfolio p;
        QString error;
        QVERIFY2(RepairDatabase::load(m_dbPath, p, error), qPrintable(error));

        QCOMPARE(p.shareNames.value(QStringLiteral("S1")), QStringLiteral("Test AG"));
        QCOMPARE(p.buys.size(), 2);
        QCOMPARE(p.sales.size(), 1);
        QCOMPARE(p.details.size(), 2);
        QCOMPARE(p.dividends.size(), 1);
        QVERIFY(p.dividends.first().exDate.isEmpty());
        QVERIFY(p.dividends.first().depotNumber.isEmpty());
        QCOMPARE(p.dividends.first().document, QStringLiteral("/belege/d1.pdf"));
        QCOMPARE(p.splitsByShare.value(QStringLiteral("S1")).size(), 1);
        QVERIFY(detailId(p, QStringLiteral("K1")) > 0);
    }

    void test_load_missingFile_fails()
    {
        RepairPortfolio p;
        QString error;
        QVERIFY(!RepairDatabase::load(m_dir.filePath(QStringLiteral("gibtsnicht.db")), p, error));
        QVERIFY(!error.isEmpty());
    }

    void test_apply_writesAllKindsOfChanges()
    {
        createDatabase();
        RepairPortfolio p;
        QString error;
        QVERIFY(RepairDatabase::load(m_dbPath, p, error));

        RepairChangeSet set;
        set.volumes << RepairVolumeChange{ RepairVolumeChange::Table::Buy,  QStringLiteral("K1"), 10.1234, 10.12345 }
                    << RepairVolumeChange{ RepairVolumeChange::Table::Sale, QStringLiteral("V1"), 12.1234, 12.12345 }
                    << RepairVolumeChange{ RepairVolumeChange::Table::Dividend, QStringLiteral("D1"), 15.1234, 15.12345 };
        set.details << PlanDetailChange{ detailId(p, QStringLiteral("K1")), QStringLiteral("V1"),
                                         QStringLiteral("K1"), 10.1234, 10.12345 };
        set.volumeSold << PlanVolumeSoldChange{ QStringLiteral("K1"), 10.1234, 10.12345 };
        set.dividendFields << RepairDividendFields{ QStringLiteral("D1"), QString(), QStringLiteral("2021-06-01"),
                                                    QString(), QStringLiteral("111") };

        QVERIFY2(RepairDatabase::apply(m_dbPath, set, error), qPrintable(error));

        QCOMPARE(scalar(QStringLiteral("SELECT volume FROM buys WHERE guid='K1'")), 10.12345);
        QCOMPARE(scalar(QStringLiteral("SELECT volume_sold FROM buys WHERE guid='K1'")), 10.12345);
        QCOMPARE(scalar(QStringLiteral("SELECT volume FROM sales WHERE guid='V1'")), 12.12345);
        QCOMPARE(scalar(QStringLiteral("SELECT volume FROM dividends WHERE guid='D1'")), 15.12345);
        QCOMPARE(scalar(QStringLiteral("SELECT volume FROM sale_buy_details WHERE buy_guid='K1'")), 10.12345);
        QCOMPARE(scalar(QStringLiteral("SELECT volume FROM sale_buy_details WHERE buy_guid='K2'")), 2.0);
        QCOMPARE(text(QStringLiteral("SELECT ex_date FROM dividends WHERE guid='D1'")), QStringLiteral("2021-06-01"));
        QCOMPARE(text(QStringLiteral("SELECT depot_number FROM dividends WHERE guid='D1'")), QStringLiteral("111"));
        // Unbeteiligtes bleibt unverändert.
        QCOMPARE(scalar(QStringLiteral("SELECT volume FROM buys WHERE guid='K2'")), 5.0);
    }

    void test_apply_staleOldValue_rollsBackEverything()
    {
        createDatabase();
        QString error;

        RepairChangeSet set;
        set.volumes << RepairVolumeChange{ RepairVolumeChange::Table::Buy, QStringLiteral("K1"), 10.1234, 10.12345 }
                    // Alter Wert stimmt nicht mehr (in der DB stehen 12,1234):
                    << RepairVolumeChange{ RepairVolumeChange::Table::Sale, QStringLiteral("V1"), 99.0, 12.12345 };

        QVERIFY(!RepairDatabase::apply(m_dbPath, set, error));
        QVERIFY(error.contains(QStringLiteral("erneut prüfen")));
        // Auch die erste, für sich gültige Änderung ist zurückgerollt.
        QCOMPARE(scalar(QStringLiteral("SELECT volume FROM buys WHERE guid='K1'")), 10.1234);
    }

    void test_apply_neverOverwritesExistingExDate()
    {
        createDatabase();
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("prep"));
            db.setDatabaseName(m_dbPath);
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY(q.exec(QStringLiteral("UPDATE dividends SET ex_date='2021-06-10' WHERE guid='D1'")));
            db.close();
        }
        QSqlDatabase::removeDatabase(QStringLiteral("prep"));

        // Prüflauf sah das Feld noch leer — inzwischen steht ein Wert drin.
        RepairChangeSet set;
        set.dividendFields << RepairDividendFields{ QStringLiteral("D1"), QString(), QStringLiteral("2021-06-01"),
                                                    QString(), QString() };
        QString error;
        QVERIFY(!RepairDatabase::apply(m_dbPath, set, error));
        QCOMPARE(text(QStringLiteral("SELECT ex_date FROM dividends WHERE guid='D1'")), QStringLiteral("2021-06-10"));
    }

    void test_backup_createsCopyNextToDatabase()
    {
        createDatabase();
        QString backupPath, error;
        QVERIFY2(RepairDatabase::backup(m_dbPath, backupPath, error), qPrintable(error));
        QVERIFY(QFileInfo::exists(backupPath));
        QVERIFY(QFileInfo(backupPath).fileName().contains(QStringLiteral("_vor_Dividenden_Reparatur_")));
        QCOMPARE(QFileInfo(backupPath).absolutePath(), QFileInfo(m_dbPath).absolutePath());
        QCOMPARE(QFileInfo(backupPath).size(), QFileInfo(m_dbPath).size());
    }
};

int main(int argc, char* argv[])
{
    QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
    QCoreApplication app(argc, argv);
    TestRepairDatabase test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_repairdatabase.moc"
