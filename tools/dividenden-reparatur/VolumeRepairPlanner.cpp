// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "VolumeRepairPlanner.h"

#include "utils/ShareSplitAdjuster.h"
#include "utils/ValueFormatter.h"

#include <QCoreApplication>
#include <QHash>

#include <algorithm>
#include <cmath>

namespace {

QString tr(const char* text)
{
    return QCoreApplication::translate("VolumeRepairPlanner", text);
}

/// Schneidet das Rundungsrauschen eines double ab (neun Stellen, weit
/// jenseits der fünften Nachkommastelle eines Belegs).
double clean(double value)
{
    return std::round(value * 1e9) / 1e9;
}

/// Ab welcher Differenz ein Wert als geändert gilt. Kleinere Abweichungen
/// sind Rundungsrauschen der Umrechnung und werden nicht geschrieben.
constexpr double kNoise = 1e-9;

bool changed(double a, double b)
{
    return std::abs(a - b) > kNoise;
}

QString dateText(const QDate& d)
{
    return d.toString(QStringLiteral("dd.MM.yyyy"));
}

PlanShareResult inconsistent(const QString& reason)
{
    PlanShareResult r;
    r.consistent = false;
    r.reason     = reason;
    return r;
}

} // namespace

PlanShareResult VolumeRepairPlanner::plan(const PlanShareInput& input)
{
    // Ohne Korrektur gibt es nichts zu rechnen — auch keine Prüfung der
    // Altdaten, die Aktie wird ja nicht angefasst.
    bool anyCorrection = false;
    for (const PlanBuy& b : input.buys)
        anyCorrection = anyCorrection || changed(b.oldVolume, b.newVolume);
    for (const PlanSale& s : input.sales)
        anyCorrection = anyCorrection || changed(s.oldVolume, s.newVolume);
    if (!anyCorrection)
        return PlanShareResult();

    QHash<QString, const PlanBuy*> buyByGuid;
    for (const PlanBuy& b : input.buys)
        buyByGuid.insert(b.guid, &b);

    QHash<QString, const PlanSale*> saleByGuid;
    for (const PlanSale& s : input.sales)
        saleByGuid.insert(s.guid, &s);

    // ── Zuordnungen je Verkauf, in Kauf-Reihenfolge ──────────────────────
    QHash<QString, QList<PlanDetail>> detailsBySale;
    for (const PlanDetail& d : input.details) {
        if (!buyByGuid.contains(d.buyGuid))
            return inconsistent(tr("Zuordnung verweist auf einen unbekannten Kauf"));
        if (!saleByGuid.contains(d.saleGuid))
            return inconsistent(tr("Zuordnung verweist auf einen unbekannten Verkauf"));
        detailsBySale[d.saleGuid].append(d);
    }
    for (auto it = detailsBySale.begin(); it != detailsBySale.end(); ++it) {
        std::stable_sort(it->begin(), it->end(),
                         [&](const PlanDetail& a, const PlanDetail& b) {
                             const QDate da = buyByGuid.value(a.buyGuid)->date;
                             const QDate db = buyByGuid.value(b.buyGuid)->date;
                             return da != db ? da < db : a.id < b.id;
                         });
    }

    // ── Altdaten müssen in sich aufgehen ─────────────────────────────────
    QHash<QString, double> oldSoldByBuy;
    for (const PlanDetail& d : input.details)
        oldSoldByBuy[d.buyGuid] += d.oldVolume;

    for (const PlanBuy& b : input.buys) {
        if (std::abs(oldSoldByBuy.value(b.guid) - b.oldVolumeSold) > kSumTolerance)
            return inconsistent(
                tr("Altdaten: verkaufte Menge des Kaufs vom %1 (%2) passt nicht zu den Zuordnungen (%3)")
                    .arg(dateText(b.date),
                         ValueFormatter::formatVolume(b.oldVolumeSold),
                         ValueFormatter::formatVolume(oldSoldByBuy.value(b.guid))));
    }

    for (const PlanSale& s : input.sales) {
        const QList<PlanDetail> details = detailsBySale.value(s.guid);
        if (details.isEmpty())
            continue; // Verkauf ohne Zuordnungen: nur seine eigene Menge ändert sich
        double sumToday = 0.0;
        for (const PlanDetail& d : details)
            sumToday += ShareSplitAdjuster::adjustedVolume(
                d.oldVolume, input.splits, buyByGuid.value(d.buyGuid)->date);
        const double saleToday =
            ShareSplitAdjuster::adjustedVolume(s.oldVolume, input.splits, s.date);
        if (std::abs(sumToday - saleToday) > kSumTolerance)
            return inconsistent(
                tr("Altdaten: Zuordnungen des Verkaufs vom %1 ergeben nicht die Verkaufsmenge")
                    .arg(dateText(s.date)));
    }

    // ── Neu durchrechnen entlang der bestehenden Paare ───────────────────
    QList<PlanSale> salesSorted = input.sales;
    std::stable_sort(salesSorted.begin(), salesSorted.end(),
                     [](const PlanSale& a, const PlanSale& b) {
                         return a.dateTime != b.dateTime ? a.dateTime < b.dateTime
                                                         : a.guid < b.guid;
                     });

    QHash<QString, double> consumedOld;   // je Kauf, Beleg-Skala des Kaufs
    QHash<QString, double> consumedNew;
    QHash<qint64, double>  newDetailVolume;

    for (const PlanSale& s : salesSorted) {
        const QList<PlanDetail> details = detailsBySale.value(s.guid);
        if (details.isEmpty())
            continue;

        double othersToday = 0.0;
        for (int i = 0; i < details.size(); ++i) {
            const PlanDetail& d   = details.at(i);
            const PlanBuy*    buy = buyByGuid.value(d.buyGuid);
            double newVolume = d.oldVolume;

            if (i + 1 < details.size()) {
                const double oldRemaining = buy->oldVolume - consumedOld.value(d.buyGuid);
                if (std::abs(d.oldVolume - oldRemaining) <= kSumTolerance)
                    newVolume = buy->newVolume - consumedNew.value(d.buyGuid);
                othersToday += ShareSplitAdjuster::adjustedVolume(
                    newVolume, input.splits, buy->date);
            } else {
                const double saleToday =
                    ShareSplitAdjuster::adjustedVolume(s.newVolume, input.splits, s.date);
                newVolume = ShareSplitAdjuster::belegVolume(
                    saleToday - othersToday, input.splits, buy->date);
            }

            newVolume = clean(newVolume);
            if (!changed(newVolume, d.oldVolume))
                newVolume = d.oldVolume;   // Rauschen nicht als Änderung führen
            consumedOld[d.buyGuid] += d.oldVolume;
            consumedNew[d.buyGuid] += newVolume;
            newDetailVolume.insert(d.id, newVolume);
        }
    }

    // ── Ergebnis und Stimmigkeit danach ──────────────────────────────────
    PlanShareResult result;

    for (const PlanDetail& d : input.details) {
        const double newVolume = newDetailVolume.value(d.id, d.oldVolume);
        if (newVolume < -kNoise)
            return inconsistent(tr("Eine Zuordnung würde negativ"));
        if (std::abs(newVolume - d.oldVolume) > kMaxChange)
            return inconsistent(tr("Eine Zuordnung würde sich um mehr als %1 Stück ändern")
                                    .arg(ValueFormatter::formatVolume(kMaxChange)));
        if (changed(newVolume, d.oldVolume))
            result.detailChanges.append(PlanDetailChange{ d.id, d.saleGuid, d.buyGuid, d.oldVolume, newVolume });
    }

    for (const PlanBuy& b : input.buys) {
        double newSold = 0.0;
        for (const PlanDetail& d : input.details)
            if (d.buyGuid == b.guid)
                newSold += newDetailVolume.value(d.id, d.oldVolume);
        newSold = clean(newSold);
        if (!changed(newSold, b.oldVolumeSold))
            newSold = b.oldVolumeSold;

        if (newSold > b.newVolume + kSumTolerance)
            return inconsistent(tr("Kauf vom %1 hätte mehr verkauft (%2) als gekauft (%3)")
                                    .arg(dateText(b.date),
                                         ValueFormatter::formatVolume(newSold),
                                         ValueFormatter::formatVolume(b.newVolume)));
        if (std::abs(newSold - b.oldVolumeSold) > kMaxChange)
            return inconsistent(tr("Verkaufte Menge des Kaufs vom %1 würde sich um mehr als %2 Stück ändern")
                                    .arg(dateText(b.date),
                                         ValueFormatter::formatVolume(kMaxChange)));
        if (changed(newSold, b.oldVolumeSold))
            result.volumeSoldChanges.append(PlanVolumeSoldChange{ b.guid, b.oldVolumeSold, newSold });
    }

    return result;
}
