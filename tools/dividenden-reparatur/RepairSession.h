// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "ReceiptRunner.h"
#include "RepairClassifier.h"
#include "RepairDatabase.h"

#include "config/DocumentsConfig.h"

#include <QDate>
#include <QHash>
#include <QList>
#include <QSet>
#include <QString>

/// Zeile im Reiter "Dividenden: Ex-Tag und Depot".
struct DividendRepairRow
{
    RepairDividend dividend;
    QString        shareName;
    QDate          payday;
    QString        documentPath;      ///< absolut, leer wenn keiner hinterlegt

    bool           exDateMissing = false;
    bool           depotMissing  = false;
    RepairFinding  exDate;            ///< nur gültig, wenn exDateMissing
    RepairFinding  depot;             ///< nur gültig, wenn depotMissing

    QString        plausibility;      ///< Hinweis aus DividendVolumeChecker

    /// Wählbar, sobald mindestens ein fehlendes Feld aus dem Beleg kommt.
    bool selectable() const
    {
        return (exDateMissing && exDate.category == RepairCategory::Fill)
            || (depotMissing  && depot.category  == RepairCategory::Fill);
    }
};

/// Zeile im Reiter "Stückzahlen".
struct VolumeRepairRow
{
    RepairVolumeChange::Table table = RepairVolumeChange::Table::Buy;
    QString       guid;
    QString       shareGuid;
    QString       shareName;
    QString       dateTime;
    QString       depotNumber;
    QString       orderNumber;
    QString       documentPath;
    double        oldVolume = 0.0;
    RepairFinding finding;
};

/// Zeile der Tabelle "Folgeänderungen".
struct FollowUpRow
{
    QString shareName;
    QString what;         ///< "verkaufte Menge" oder "Zuordnung"
    QString buyDate;      ///< Datum des Kaufs
    QString saleDate;     ///< Datum des Verkaufs (nur Zuordnung)
    double  oldValue = 0.0;
    double  newValue = 0.0;
};

/// Nicht stimmige Aktie bei der aktuellen Auswahl.
struct InconsistentShare
{
    QString shareGuid;
    QString shareName;
    QString reason;
};

/**
 * @brief Fachlicher Kern eines Prüflaufs: Daten, Belege, Einstufung,
 * Folgeänderungen und der zu schreibende Änderungssatz.
 *
 * Ohne Oberfläche, damit RepairWindow nur anzeigt und auswählt.
 */
class RepairSession
{
public:
    /// Lädt das Portfolio. @return false mit @p error.
    bool load(const QString& dbPath, const QString& documentsRoot,
              const DocumentsConfig* config, QString& error);

    /// Alle absoluten Belegpfade, die gelesen werden müssen.
    QStringList documentPaths() const;

    /// Stuft alles ein, nachdem die Belege gelesen wurden.
    void evaluate(const QHash<QString, ReceiptText>& receipts);

    const QList<DividendRepairRow>& dividendRows() const { return m_dividendRows; }
    const QList<VolumeRepairRow>&   volumeRows()   const { return m_volumeRows; }

    /**
     * @brief Rechnet die Folgeänderungen für die gewählten Stückzahl-Zeilen.
     * @param selectedVolumeRows Indizes in volumeRows().
     * @param followUps          Ausgabe: Tabelle "Folgeänderungen".
     * @param inconsistent       Ausgabe: Aktien, deren Auswahl nicht aufgeht.
     */
    void planFollowUps(const QSet<int>& selectedVolumeRows,
                       QList<FollowUpRow>& followUps,
                       QList<InconsistentShare>& inconsistent) const;

    /// Änderungssatz für die gewählten Zeilen beider Reiter.
    RepairChangeSet changeSet(const QSet<int>& selectedDividendRows,
                              const QSet<int>& selectedVolumeRows) const;

    /// Absoluter Pfad zu einem gespeicherten Belegpfad.
    QString absoluteDocumentPath(const QString& stored) const;

    /// Anzeigename einer Tabelle ("Kauf", "Verkauf", "Dividende").
    static QString tableName(RepairVolumeChange::Table table);

private:
    QHash<QString, PlanShareInput> planInputs(const QSet<int>& selectedVolumeRows,
                                              QSet<QString>& sharesWithCorrection) const;
    ReceiptFields fieldsFor(const QString& documentPath, DocumentType type,
                            const QHash<QString, ReceiptText>& receipts,
                            QString& noReceiptReason);
    QString plausibilityFor(const DividendRepairRow& row) const;

    RepairPortfolio        m_portfolio;
    QString                m_documentsRoot;
    const DocumentsConfig* m_config = nullptr;

    QList<DividendRepairRow> m_dividendRows;
    QList<VolumeRepairRow>   m_volumeRows;

    /// Zwischenspeicher der gelesenen Felder je (Pfad, Belegart).
    QHash<QString, ReceiptFields> m_fieldCache;
};
