// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "models/ShareSplitObject.h"

#include <QDate>
#include <QList>
#include <QString>

/// Ein Kauf mit alter und (ggf. korrigierter) neuer Stückzahl.
struct PlanBuy
{
    QString guid;
    QDate   date;
    double  oldVolume     = 0.0;
    double  newVolume     = 0.0;   ///< gleich oldVolume, wenn nicht korrigiert
    double  oldVolumeSold = 0.0;   ///< buys.volume_sold
};

/// Ein Verkauf mit alter und (ggf. korrigierter) neuer Stückzahl.
struct PlanSale
{
    QString guid;
    QDate   date;
    QString dateTime;              ///< zur Sortierung bei gleichem Datum
    double  oldVolume = 0.0;
    double  newVolume = 0.0;       ///< gleich oldVolume, wenn nicht korrigiert
};

/// Eine Zeile aus sale_buy_details (Beleg-Skala des Kaufs).
struct PlanDetail
{
    qint64  id = 0;
    QString saleGuid;
    QString buyGuid;
    double  oldVolume = 0.0;
};

/// Alle Mengen einer Aktie, die die Mengen-Regel braucht.
struct PlanShareInput
{
    QString                 shareGuid;
    QList<PlanBuy>          buys;
    QList<PlanSale>         sales;
    QList<PlanDetail>       details;
    QList<ShareSplitObject> splits;
};

/// Geänderte Zuordnung.
struct PlanDetailChange
{
    qint64  id = 0;
    QString saleGuid;
    QString buyGuid;
    double  oldVolume = 0.0;
    double  newVolume = 0.0;
};

/// Geänderte verkaufte Menge eines Kaufs.
struct PlanVolumeSoldChange
{
    QString buyGuid;
    double  oldVolumeSold = 0.0;
    double  newVolumeSold = 0.0;
};

/// Ergebnis der Mengen-Regel für eine Aktie.
struct PlanShareResult
{
    /// false: Die Aktie darf nicht geändert werden (Grund in reason).
    bool                        consistent = true;
    QString                     reason;
    QList<PlanDetailChange>     detailChanges;      ///< nur tatsächlich geänderte
    QList<PlanVolumeSoldChange> volumeSoldChanges;  ///< nur tatsächlich geänderte
};

/**
 * @brief Rechnet die Folgeänderungen einer Stückzahl-Korrektur durch: die
 * Mengen in sale_buy_details und buys.volume_sold.
 *
 * Die Mengen-Regel (von Nessie bestätigt am 21.12.2026, siehe
 * ARCHITECTURE.md, offener Punkt "Reparatur aus den Belegen"): Die
 * Zuordnung zwischen Verkäufen und Käufen bleibt — es entstehen keine neuen
 * Paare und keine fallen weg —, nur die Mengen ändern sich. Je Aktie wird
 * mit den neuen Mengen entlang der bestehenden Paare neu durchgerechnet:
 *
 * - Verkäufe nach Datum, je Verkauf seine Zuordnungen in Kauf-Reihenfolge.
 * - Hat eine Zuordnung den Kauf bisher bis zum Ende aufgebraucht, wird sie
 *   auf den neuen Rest dieses Kaufs gesetzt.
 * - Hat sie ihn nicht aufgebraucht, behält sie ihre Menge.
 * - Die letzte Zuordnung eines Verkaufs bekommt den Rest bis zur neuen
 *   Verkaufsmenge.
 * - volume_sold ist danach die Summe der Zuordnungen je Kauf.
 *
 * Zuordnungsmengen liegen wie in SaleFifoAllocator in der Beleg-Skala des
 * Kaufs; Verkaufsmenge und Zuordnungen werden über ShareSplitAdjuster auf
 * heutiger Skala verglichen.
 *
 * Stimmigkeit: Die Altdaten müssen in sich aufgehen (volume_sold gleich der
 * Summe der Zuordnungen, Zuordnungen gleich der Verkaufsmenge), danach darf
 * keine Zuordnung negativ werden, kein Kauf mehr verkauft haben als er hat
 * und sich keine Menge um mehr als kMaxChange ändern. Sonst ist die ganze
 * Aktie nicht stimmig und bleibt unverändert.
 */
class VolumeRepairPlanner
{
public:
    VolumeRepairPlanner() = delete;

    /// Größte zulässige Änderung einer Zuordnung bzw. von volume_sold.
    /// Alles darüber ist kein Rundungsrest, sondern ein anderes Problem.
    static constexpr double kMaxChange = 0.001;

    /// Toleranz für Summenvergleiche.
    static constexpr double kSumTolerance = 1e-6;

    static PlanShareResult plan(const PlanShareInput& input);
};
