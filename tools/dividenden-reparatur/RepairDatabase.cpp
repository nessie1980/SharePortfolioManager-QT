// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "RepairDatabase.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

namespace {

QString tr(const char* text)
{
    return QCoreApplication::translate("RepairDatabase", text);
}

const QString kConnectionName = QStringLiteral("dividenden-reparatur");

/// Kleine RAII-Hülle: öffnet die benannte Verbindung und entfernt sie
/// wieder, wenn der letzte QSqlDatabase-Handle weg ist.
class Connection
{
public:
    Connection(const QString& path, bool readOnly)
    {
        {
            QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), kConnectionName);
            db.setDatabaseName(path);
            if (readOnly)
                db.setConnectOptions(QStringLiteral("QSQLITE_OPEN_READONLY"));
            m_ok = db.open();
            if (!m_ok)
                m_error = db.lastError().text();
        }
    }

    ~Connection()
    {
        {
            QSqlDatabase db = QSqlDatabase::database(kConnectionName, false);
            if (db.isOpen())
                db.close();
        }
        QSqlDatabase::removeDatabase(kConnectionName);
    }

    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    bool    ok()    const { return m_ok; }
    QString error() const { return m_error; }
    QSqlDatabase db() const { return QSqlDatabase::database(kConnectionName, false); }

private:
    bool    m_ok = false;
    QString m_error;
};

bool exec(QSqlQuery& q, const QString& sql, QString& error)
{
    if (q.exec(sql))
        return true;
    error = tr("Lesen fehlgeschlagen (%1): %2").arg(sql, q.lastError().text());
    return false;
}

QString str(const QSqlQuery& q, const char* column)
{
    return q.value(QString::fromLatin1(column)).toString();
}

double num(const QSqlQuery& q, const char* column)
{
    return q.value(QString::fromLatin1(column)).toDouble();
}

/// Führt eine vorbereitete UPDATE-Anweisung aus und verlangt genau eine
/// getroffene Zeile — sonst hat sich der Wert seit dem Prüfen geändert.
bool execOne(QSqlQuery& q, const QString& what, QString& error)
{
    if (!q.exec()) {
        error = tr("%1: %2").arg(what, q.lastError().text());
        return false;
    }
    if (q.numRowsAffected() != 1) {
        error = tr("%1: Der Eintrag hat sich seit dem Prüfen geändert oder fehlt. "
                   "Bitte erneut prüfen.").arg(what);
        return false;
    }
    return true;
}

/// Toleranz für den Vergleich mit dem alten Wert in der WHERE-Klausel.
constexpr double kOldValueTolerance = 1e-9;

/// Alter Textwert für den Vergleich mit COALESCE(spalte, '').
///
/// Ein null-QString wird als SQL-NULL gebunden, und "x = NULL" ist in SQL
/// nie wahr — der Vergleich mit einem leeren Feld schlüge dann immer fehl.
/// Deshalb wird leer immer als nicht-null "" gebunden.
QString oldText(const QString& value)
{
    return value.isEmpty() ? QStringLiteral("") : value;
}

} // namespace

// ── load ─────────────────────────────────────────────────────────────────────

bool RepairDatabase::load(const QString& dbPath, RepairPortfolio& out, QString& error)
{
    out = RepairPortfolio();

    if (!QFileInfo::exists(dbPath)) {
        error = tr("Datenbank nicht gefunden: %1").arg(dbPath);
        return false;
    }

    const Connection connection(dbPath, /*readOnly=*/true);
    if (!connection.ok()) {
        error = tr("Datenbank lässt sich nicht öffnen: %1").arg(connection.error());
        return false;
    }

    QSqlQuery q(connection.db());

    if (!exec(q, QStringLiteral("SELECT guid, name FROM shares"), error))
        return false;
    while (q.next())
        out.shareNames.insert(str(q, "guid"), str(q, "name"));

    if (!exec(q, QStringLiteral("SELECT guid, share_guid, depot_number, order_number, datetime, "
                                "volume, volume_sold, price, document FROM buys"), error))
        return false;
    while (q.next()) {
        RepairBuy b;
        b.guid        = str(q, "guid");
        b.shareGuid   = str(q, "share_guid");
        b.depotNumber = str(q, "depot_number");
        b.orderNumber = str(q, "order_number");
        b.dateTime    = str(q, "datetime");
        b.document    = str(q, "document");
        b.volume      = num(q, "volume");
        b.volumeSold  = num(q, "volume_sold");
        b.price       = num(q, "price");
        out.buys.append(b);
    }

    if (!exec(q, QStringLiteral("SELECT guid, share_guid, depot_number, order_number, datetime, "
                                "volume, sale_price, document FROM sales"), error))
        return false;
    while (q.next()) {
        RepairSale s;
        s.guid        = str(q, "guid");
        s.shareGuid   = str(q, "share_guid");
        s.depotNumber = str(q, "depot_number");
        s.orderNumber = str(q, "order_number");
        s.dateTime    = str(q, "datetime");
        s.document    = str(q, "document");
        s.volume      = num(q, "volume");
        s.salePrice   = num(q, "sale_price");
        out.sales.append(s);
    }

    if (!exec(q, QStringLiteral("SELECT id, sale_guid, buy_guid, volume FROM sale_buy_details"), error))
        return false;
    while (q.next()) {
        RepairDetail d;
        d.id       = q.value(QStringLiteral("id")).toLongLong();
        d.saleGuid = str(q, "sale_guid");
        d.buyGuid  = str(q, "buy_guid");
        d.volume   = num(q, "volume");
        out.details.append(d);
    }

    if (!exec(q, QStringLiteral("SELECT guid, share_guid, datetime, volume, document, "
                                "ex_date, depot_number FROM dividends"), error))
        return false;
    while (q.next()) {
        RepairDividend d;
        d.guid        = str(q, "guid");
        d.shareGuid   = str(q, "share_guid");
        d.dateTime    = str(q, "datetime");
        d.document    = str(q, "document");
        d.exDate      = str(q, "ex_date");
        d.depotNumber = str(q, "depot_number");
        d.volume      = num(q, "volume");
        out.dividends.append(d);
    }

    if (!exec(q, QStringLiteral("SELECT guid, share_guid, date, ratio_new, ratio_old, "
                                "prices_adjusted FROM share_splits"), error))
        return false;
    while (q.next()) {
        const QString shareGuid = str(q, "share_guid");
        out.splitsByShare[shareGuid].append(ShareSplitObject(
            str(q, "guid"), shareGuid,
            QDate::fromString(str(q, "date").left(10), Qt::ISODate),
            num(q, "ratio_new"), num(q, "ratio_old"),
            q.value(QStringLiteral("prices_adjusted")).toInt() != 0));
    }

    return true;
}

// ── backup ───────────────────────────────────────────────────────────────────

bool RepairDatabase::backup(const QString& dbPath, QString& backupPath, QString& error)
{
    const QFileInfo fi(dbPath);
    const QString suffix = fi.suffix().isEmpty() ? QStringLiteral("db") : fi.suffix();
    backupPath = fi.absoluteDir().filePath(
        QStringLiteral("%1_vor_Dividenden_Reparatur_%2.%3")
            .arg(fi.completeBaseName(),
                 QDateTime::currentDateTime().toString(QStringLiteral("yyyy_MM_dd_HH_mm_ss")),
                 suffix));

    if (QFileInfo::exists(backupPath)) {
        error = tr("Sicherung existiert bereits: %1").arg(backupPath);
        return false;
    }
    if (!QFile::copy(dbPath, backupPath)) {
        error = tr("Sicherung konnte nicht angelegt werden: %1").arg(backupPath);
        return false;
    }
    return true;
}

// ── apply ────────────────────────────────────────────────────────────────────

bool RepairDatabase::apply(const QString& dbPath, const RepairChangeSet& changes, QString& error)
{
    if (changes.isEmpty())
        return true;

    const Connection connection(dbPath, /*readOnly=*/false);
    if (!connection.ok()) {
        error = tr("Datenbank lässt sich nicht öffnen: %1").arg(connection.error());
        return false;
    }

    QSqlDatabase db = connection.db();
    if (!db.transaction()) {
        error = tr("Transaktion konnte nicht gestartet werden: %1").arg(db.lastError().text());
        return false;
    }

    const auto fail = [&]() {
        db.rollback();
        return false;
    };

    // ── Stückzahlen ──────────────────────────────────────────────────────
    for (const RepairVolumeChange& c : changes.volumes) {
        const char* table = c.table == RepairVolumeChange::Table::Buy  ? "buys"
                          : c.table == RepairVolumeChange::Table::Sale ? "sales"
                                                                        : "dividends";
        QSqlQuery q(db);
        q.prepare(QStringLiteral("UPDATE %1 SET volume = :new "
                                 "WHERE guid = :guid AND ABS(volume - :old) < :tol")
                      .arg(QString::fromLatin1(table)));
        q.bindValue(QStringLiteral(":new"),  c.newVolume);
        q.bindValue(QStringLiteral(":guid"), c.guid);
        q.bindValue(QStringLiteral(":old"),  c.oldVolume);
        q.bindValue(QStringLiteral(":tol"),  kOldValueTolerance);
        if (!execOne(q, tr("Stückzahl in %1 (%2)").arg(QString::fromLatin1(table), c.guid), error))
            return fail();
    }

    // ── Zuordnungen ──────────────────────────────────────────────────────
    for (const PlanDetailChange& c : changes.details) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("UPDATE sale_buy_details SET volume = :new "
                                 "WHERE id = :id AND sale_guid = :sale AND buy_guid = :buy "
                                 "AND ABS(volume - :old) < :tol"));
        q.bindValue(QStringLiteral(":new"),  c.newVolume);
        q.bindValue(QStringLiteral(":id"),   c.id);
        q.bindValue(QStringLiteral(":sale"), c.saleGuid);
        q.bindValue(QStringLiteral(":buy"),  c.buyGuid);
        q.bindValue(QStringLiteral(":old"),  c.oldVolume);
        q.bindValue(QStringLiteral(":tol"),  kOldValueTolerance);
        if (!execOne(q, tr("Zuordnung %1").arg(c.id), error))
            return fail();
    }

    // ── Verkaufte Menge je Kauf ──────────────────────────────────────────
    for (const PlanVolumeSoldChange& c : changes.volumeSold) {
        QSqlQuery q(db);
        q.prepare(QStringLiteral("UPDATE buys SET volume_sold = :new "
                                 "WHERE guid = :guid AND ABS(COALESCE(volume_sold, 0) - :old) < :tol"));
        q.bindValue(QStringLiteral(":new"),  c.newVolumeSold);
        q.bindValue(QStringLiteral(":guid"), c.buyGuid);
        q.bindValue(QStringLiteral(":old"),  c.oldVolumeSold);
        q.bindValue(QStringLiteral(":tol"),  kOldValueTolerance);
        if (!execOne(q, tr("Verkaufte Menge des Kaufs %1").arg(c.buyGuid), error))
            return fail();
    }

    // ── Ex-Tag und Depotnummer der Dividenden ────────────────────────────
    // Nur leere Felder werden gefüllt — die WHERE-Klausel verlangt den alten
    // (leeren bzw. ungültigen) Wert unverändert.
    for (const RepairDividendFields& c : changes.dividendFields) {
        if (!c.newExDate.isEmpty()) {
            QSqlQuery q(db);
            q.prepare(QStringLiteral("UPDATE dividends SET ex_date = :new "
                                     "WHERE guid = :guid AND COALESCE(ex_date, '') = :old"));
            q.bindValue(QStringLiteral(":new"),  c.newExDate);
            q.bindValue(QStringLiteral(":guid"), c.guid);
            q.bindValue(QStringLiteral(":old"),  oldText(c.oldExDate));
            if (!execOne(q, tr("Ex-Tag der Dividende %1").arg(c.guid), error))
                return fail();
        }
        if (!c.newDepotNumber.isEmpty()) {
            QSqlQuery q(db);
            q.prepare(QStringLiteral("UPDATE dividends SET depot_number = :new "
                                     "WHERE guid = :guid AND COALESCE(depot_number, '') = :old"));
            q.bindValue(QStringLiteral(":new"),  c.newDepotNumber);
            q.bindValue(QStringLiteral(":guid"), c.guid);
            q.bindValue(QStringLiteral(":old"),  oldText(c.oldDepotNumber));
            if (!execOne(q, tr("Depotnummer der Dividende %1").arg(c.guid), error))
                return fail();
        }
    }

    if (!db.commit()) {
        error = tr("Speichern fehlgeschlagen: %1").arg(db.lastError().text());
        return fail();
    }
    return true;
}
