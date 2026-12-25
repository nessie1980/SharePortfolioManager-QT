// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "VolumeRepairPlanner.h"

#include "models/ShareSplitObject.h"

#include <QHash>
#include <QList>
#include <QString>

/// Kauf, wie die Reparatur ihn braucht (direkt aus `buys`).
struct RepairBuy
{
    QString guid, shareGuid, depotNumber, orderNumber, dateTime, document;
    double  volume = 0.0, volumeSold = 0.0, price = 0.0;
};

/// Verkauf (direkt aus `sales`).
struct RepairSale
{
    QString guid, shareGuid, depotNumber, orderNumber, dateTime, document;
    double  volume = 0.0, salePrice = 0.0;
};

/// Zuordnung (direkt aus `sale_buy_details`, mit Schlüssel `id`).
struct RepairDetail
{
    qint64  id = 0;
    QString saleGuid, buyGuid;
    double  volume = 0.0;
};

/// Dividende (direkt aus `dividends`).
struct RepairDividend
{
    QString guid, shareGuid, dateTime, document, exDate, depotNumber;
    double  volume = 0.0;
};

/// Alles, was die Reparatur aus einem Portfolio liest.
struct RepairPortfolio
{
    QHash<QString, QString>                 shareNames;      ///< guid -> Name
    QList<RepairBuy>                        buys;
    QList<RepairSale>                       sales;
    QList<RepairDetail>                     details;
    QList<RepairDividend>                   dividends;
    QHash<QString, QList<ShareSplitObject>> splitsByShare;
};

/// Neue Stückzahl eines Kaufs, Verkaufs oder einer Dividende.
struct RepairVolumeChange
{
    enum class Table { Buy, Sale, Dividend };
    Table   table = Table::Buy;
    QString guid;
    double  oldVolume = 0.0;
    double  newVolume = 0.0;
};

/// Nachgetragener Ex-Tag und/oder Depotnummer einer Dividende. Leere
/// neue Werte bedeuten "Feld nicht ändern".
struct RepairDividendFields
{
    QString guid;
    QString oldExDate,      newExDate;
    QString oldDepotNumber, newDepotNumber;
};

/// Alle Änderungen eines Übernehmen-Vorgangs.
struct RepairChangeSet
{
    QList<RepairVolumeChange>   volumes;
    QList<RepairDividendFields> dividendFields;
    QList<PlanDetailChange>     details;
    QList<PlanVolumeSoldChange> volumeSold;

    bool isEmpty() const
    {
        return volumes.isEmpty() && dividendFields.isEmpty()
            && details.isEmpty() && volumeSold.isEmpty();
    }
};

/**
 * @brief Lese- und Schreibzugriff der Reparatur-Anwendung auf die
 * Portfolio-Datenbank.
 *
 * Bewusst eine eigene, benannte SQLite-Verbindung statt der Repositories der
 * Hauptanwendung: Die Reparatur braucht den Schlüssel `id` der Zuordnungen
 * (die Repositories reichen ihn nicht durch) und schreibt ausschließlich
 * einzelne Spalten. Gelesen wird schreibgeschützt; geschrieben wird nur in
 * apply(), in einer einzigen Transaktion.
 *
 * Jede UPDATE-Anweisung prüft den alten Wert mit. Hat sich ein Wert seit dem
 * Prüfen geändert, trifft sie keine Zeile, und alles wird zurückgerollt.
 */
class RepairDatabase
{
public:
    RepairDatabase() = delete;

    /// Liest alle benötigten Tabellen. @return false mit @p error bei Fehler.
    static bool load(const QString& dbPath, RepairPortfolio& out, QString& error);

    /**
     * @brief Kopiert die Datenbankdatei neben sich selbst.
     *
     * Name `<Portfolio>_vor_Dividenden_Reparatur_<Zeitstempel>.<Endung>`,
     * nach dem Muster der Depotnummer-Migration
     * (Database::migrationBackupPath()).
     */
    static bool backup(const QString& dbPath, QString& backupPath, QString& error);

    /// Schreibt alle Änderungen in einer Transaktion. Bei einem Fehler wird
    /// alles zurückgerollt. @return false mit @p error bei Fehler.
    static bool apply(const QString& dbPath, const RepairChangeSet& changes, QString& error);
};
