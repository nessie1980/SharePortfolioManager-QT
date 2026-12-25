// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "RepairClassifier.h"

#include "utils/ValueFormatter.h"

#include <QCoreApplication>

#include <cmath>

namespace {

QString tr(const char* text)
{
    return QCoreApplication::translate("RepairClassifier", text);
}

const QString& manualSuffix()
{
    static const QString suffix = tr(" — bitte von Hand nachtragen");
    return suffix;
}

RepairFinding manual(const QString& reason)
{
    RepairFinding f;
    f.category = RepairCategory::Manual;
    f.reason   = reason;
    return f;
}

/// Grund, wenn der Beleg selbst nicht verwendbar ist.
QString unusableReason(const ReceiptFields& receipt, const QString& noReceiptReason)
{
    if (!noReceiptReason.isEmpty())
        return noReceiptReason;
    return receipt.failReason.isEmpty()
        ? QCoreApplication::translate("RepairClassifier", "Beleg nicht verwendbar")
        : receipt.failReason;
}

} // namespace

QString RepairClassifier::formatVolume(double value)
{
    return ValueFormatter::formatVolume(value);
}

bool RepairClassifier::isExDateMissing(const QString& storedExDate)
{
    const QString text = storedExDate.trimmed();
    if (text.isEmpty())
        return true;
    const QDate date = QDate::fromString(text.left(10), Qt::ISODate);
    return !date.isValid() || date <= QDate(2000, 1, 1);
}

bool RepairClassifier::isDepotMissing(const QString& storedDepotNumber)
{
    return storedDepotNumber.trimmed().isEmpty();
}

// ── Stückzahl ────────────────────────────────────────────────────────────────

RepairFinding RepairClassifier::classifyVolume(double               storedVolume,
                                               const ReceiptFields& receipt,
                                               const QString&       noReceiptReason)
{
    if (!noReceiptReason.isEmpty() || !receipt.recognized)
        return manual(unusableReason(receipt, noReceiptReason));

    if (receipt.volumeRaw.trimmed().isEmpty())
        return manual(tr("Stückzahl im Beleg nicht gefunden"));

    if (!receipt.volumeValid)
        return manual(tr("Stückzahl im Beleg nicht lesbar (\"%1\")")
                          .arg(receipt.volumeRaw.trimmed()));

    RepairFinding f;
    f.newNumber = receipt.volume;
    f.newValue  = formatVolume(receipt.volume);

    if (std::abs(receipt.volume - storedVolume) <= kEqualTolerance) {
        f.category = RepairCategory::AlreadyOk;
        f.reason   = tr("stimmt mit dem Beleg überein");
        return f;
    }

    // Auf vier Stellen gerundet gleich: genau das Bild einer gekürzten
    // fünften Stelle (0,56153 im Beleg, 0,5615 in der Datenbank).
    const double rounded4 = std::round(receipt.volume * 10000.0) / 10000.0;
    if (std::abs(rounded4 - storedVolume) <= kEqualTolerance) {
        f.category = RepairCategory::Fill;
        f.reason   = tr("fünfte Nachkommastelle fehlt");
        return f;
    }

    f.category = RepairCategory::Deviation;
    f.reason   = tr("Beleg nennt eine andere Stückzahl — bitte am Beleg prüfen");
    return f;
}

// ── Ex-Tag ───────────────────────────────────────────────────────────────────

RepairFinding RepairClassifier::classifyExDate(const ReceiptFields& receipt,
                                               const QDate&         payday,
                                               const QString&       noReceiptReason)
{
    if (!noReceiptReason.isEmpty() || !receipt.recognized)
        return manual(unusableReason(receipt, noReceiptReason) + manualSuffix());

    if (receipt.exDateRaw.trimmed().isEmpty()) {
        // Gleiche Regel wie im Dividendendialog (21.08.2026): aus dem
        // Schlusstag wird nichts errechnet, er wird nur genannt.
        if (!receipt.recordDateRaw.isEmpty())
            return manual(tr("Beleg nennt keinen Ex-Tag, nur den Schlusstag %1")
                              .arg(receipt.recordDateRaw) + manualSuffix());
        return manual(tr("Ex-Tag im Beleg nicht gefunden") + manualSuffix());
    }

    if (!receipt.exDate.isValid())
        return manual(tr("Ex-Tag im Beleg nicht lesbar (\"%1\")")
                          .arg(receipt.exDateRaw.trimmed()) + manualSuffix());

    if (receipt.exDate <= QDate(2000, 1, 1))
        return manual(tr("Ex-Tag im Beleg unplausibel (%1)")
                          .arg(receipt.exDate.toString(QStringLiteral("dd.MM.yyyy")))
                      + manualSuffix());

    if (payday.isValid() && receipt.exDate > payday)
        return manual(tr("Ex-Tag im Beleg (%1) liegt nach dem Zahltag")
                          .arg(receipt.exDate.toString(QStringLiteral("dd.MM.yyyy")))
                      + manualSuffix());

    RepairFinding f;
    f.category = RepairCategory::Fill;
    f.newValue = receipt.exDate.toString(Qt::ISODate);
    f.reason   = tr("aus dem Beleg");
    return f;
}

// ── Depotnummer ──────────────────────────────────────────────────────────────

RepairFinding RepairClassifier::classifyDepot(const ReceiptFields& receipt,
                                              const QString&       noReceiptReason)
{
    if (!noReceiptReason.isEmpty() || !receipt.recognized)
        return manual(unusableReason(receipt, noReceiptReason) + manualSuffix());

    if (receipt.depotNumber.isEmpty())
        return manual(tr("Depotnummer nicht ermittelbar") + manualSuffix());

    // Gegenprobe: nennt der Beleg selbst eine Depotnummer, muss sie zum
    // erkannten Depot passen. Sonst ist unklar, welche gilt.
    if (!receipt.depotNumberInReceipt.isEmpty()
        && receipt.depotNumberInReceipt != receipt.depotNumber)
    {
        return manual(tr("Depotnummer im Beleg (%1) passt nicht zum erkannten Depot (%2)")
                          .arg(receipt.depotNumberInReceipt, receipt.depotNumber)
                      + manualSuffix());
    }

    RepairFinding f;
    f.category = RepairCategory::Fill;
    f.newValue = receipt.depotNumber;
    f.reason   = tr("aus dem Beleg");
    return f;
}
