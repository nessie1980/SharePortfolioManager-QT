// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "RepairSession.h"

#include "models/BuyObject.h"
#include "models/SaleObject.h"
#include "utils/DividendVolumeChecker.h"
#include "utils/ValueFormatter.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>

#include <algorithm>

namespace {

QString tr(const char* text)
{
    return QCoreApplication::translate("RepairSession", text);
}

QDate dateOf(const QString& dateTime)
{
    return QDate::fromString(dateTime.left(10), Qt::ISODate);
}

QString dateText(const QString& dateTime)
{
    return dateOf(dateTime).toString(QStringLiteral("dd.MM.yyyy"));
}

} // namespace

QString RepairSession::tableName(RepairVolumeChange::Table table)
{
    switch (table) {
    case RepairVolumeChange::Table::Buy:      return tr("Kauf");
    case RepairVolumeChange::Table::Sale:     return tr("Verkauf");
    case RepairVolumeChange::Table::Dividend: return tr("Dividende");
    }
    return QString();
}

bool RepairSession::load(const QString& dbPath, const QString& documentsRoot,
                         const DocumentsConfig* config, QString& error)
{
    m_documentsRoot = documentsRoot;
    m_config        = config;
    m_dividendRows.clear();
    m_volumeRows.clear();
    m_fieldCache.clear();
    return RepairDatabase::load(dbPath, m_portfolio, error);
}

QString RepairSession::absoluteDocumentPath(const QString& stored) const
{
    const QString path = stored.trimmed();
    if (path.isEmpty())
        return QString();
    if (QFileInfo(path).isAbsolute() || m_documentsRoot.isEmpty())
        return QDir::cleanPath(path);
    return QDir::cleanPath(QDir(m_documentsRoot).filePath(path));
}

QStringList RepairSession::documentPaths() const
{
    QStringList paths;
    for (const RepairBuy& b : m_portfolio.buys)           paths << absoluteDocumentPath(b.document);
    for (const RepairSale& s : m_portfolio.sales)         paths << absoluteDocumentPath(s.document);
    for (const RepairDividend& d : m_portfolio.dividends) paths << absoluteDocumentPath(d.document);
    paths.removeAll(QString());
    paths.removeDuplicates();
    return paths;
}

ReceiptFields RepairSession::fieldsFor(const QString& documentPath, DocumentType type,
                                       const QHash<QString, ReceiptText>& receipts,
                                       QString& noReceiptReason)
{
    noReceiptReason.clear();

    if (documentPath.isEmpty()) {
        noReceiptReason = tr("Kein Beleg hinterlegt");
        return ReceiptFields();
    }

    const auto it = receipts.constFind(documentPath);
    if (it == receipts.constEnd()) {
        noReceiptReason = tr("Beleg nicht gelesen (Lauf abgebrochen?)");
        return ReceiptFields();
    }
    if (!it->ok) {
        noReceiptReason = it->error;
        return ReceiptFields();
    }
    if (!m_config) {
        noReceiptReason = tr("Documents.xml nicht geladen");
        return ReceiptFields();
    }

    const QString key = documentPath + QLatin1Char('|') + QString::number(static_cast<int>(type));
    const auto cached = m_fieldCache.constFind(key);
    if (cached != m_fieldCache.constEnd())
        return *cached;

    const ReceiptFields fields = ReceiptFieldExtractor::extract(it->text, *m_config, type);
    m_fieldCache.insert(key, fields);
    return fields;
}

void RepairSession::evaluate(const QHash<QString, ReceiptText>& receipts)
{
    m_dividendRows.clear();
    m_volumeRows.clear();

    const auto shareName = [&](const QString& guid) {
        return m_portfolio.shareNames.value(guid, guid);
    };

    // ── Stückzahlen: alle Einträge der drei Tabellen ─────────────────────
    const auto addVolumeRow = [&](RepairVolumeChange::Table table, DocumentType type,
                                  const QString& guid, const QString& shareGuid,
                                  const QString& dateTime, const QString& depot,
                                  const QString& order, const QString& document,
                                  double volume) {
        VolumeRepairRow row;
        row.table        = table;
        row.guid         = guid;
        row.shareGuid    = shareGuid;
        row.shareName    = shareName(shareGuid);
        row.dateTime     = dateTime;
        row.depotNumber  = depot;
        row.orderNumber  = order;
        row.documentPath = absoluteDocumentPath(document);
        row.oldVolume    = volume;

        QString noReceipt;
        const ReceiptFields fields = fieldsFor(row.documentPath, type, receipts, noReceipt);
        row.finding = RepairClassifier::classifyVolume(volume, fields, noReceipt);
        m_volumeRows.append(row);
    };

    for (const RepairBuy& b : m_portfolio.buys)
        addVolumeRow(RepairVolumeChange::Table::Buy, DocumentType::Buy, b.guid, b.shareGuid,
                     b.dateTime, b.depotNumber, b.orderNumber, b.document, b.volume);
    for (const RepairSale& s : m_portfolio.sales)
        addVolumeRow(RepairVolumeChange::Table::Sale, DocumentType::Sale, s.guid, s.shareGuid,
                     s.dateTime, s.depotNumber, s.orderNumber, s.document, s.volume);
    for (const RepairDividend& d : m_portfolio.dividends)
        addVolumeRow(RepairVolumeChange::Table::Dividend, DocumentType::Dividend, d.guid,
                     d.shareGuid, d.dateTime, d.depotNumber, QString(), d.document, d.volume);

    std::stable_sort(m_volumeRows.begin(), m_volumeRows.end(),
                     [](const VolumeRepairRow& a, const VolumeRepairRow& b) {
                         if (a.shareName != b.shareName)
                             return a.shareName.localeAwareCompare(b.shareName) < 0;
                         return a.dateTime < b.dateTime;
                     });

    // ── Dividenden ohne Ex-Tag oder Depotnummer ──────────────────────────
    for (const RepairDividend& d : m_portfolio.dividends) {
        DividendRepairRow row;
        row.dividend      = d;
        row.shareName     = shareName(d.shareGuid);
        row.payday        = dateOf(d.dateTime);
        row.documentPath  = absoluteDocumentPath(d.document);
        row.exDateMissing = RepairClassifier::isExDateMissing(d.exDate);
        row.depotMissing  = RepairClassifier::isDepotMissing(d.depotNumber);
        if (!row.exDateMissing && !row.depotMissing)
            continue;

        QString noReceipt;
        const ReceiptFields fields =
            fieldsFor(row.documentPath, DocumentType::Dividend, receipts, noReceipt);
        if (row.exDateMissing)
            row.exDate = RepairClassifier::classifyExDate(fields, row.payday, noReceipt);
        if (row.depotMissing)
            row.depot = RepairClassifier::classifyDepot(fields, noReceipt);

        row.plausibility = plausibilityFor(row);
        m_dividendRows.append(row);
    }

    std::stable_sort(m_dividendRows.begin(), m_dividendRows.end(),
                     [](const DividendRepairRow& a, const DividendRepairRow& b) {
                         if (a.shareName != b.shareName)
                             return a.shareName.localeAwareCompare(b.shareName) < 0;
                         return a.payday < b.payday;
                     });
}

QString RepairSession::plausibilityFor(const DividendRepairRow& row) const
{
    // Ex-Tag und Depot, wie sie nach dem Übernehmen stünden.
    const QString exDateText = row.exDateMissing
        ? (row.exDate.category == RepairCategory::Fill ? row.exDate.newValue : QString())
        : row.dividend.exDate;
    const QString depot = row.depotMissing
        ? (row.depot.category == RepairCategory::Fill ? row.depot.newValue : QString())
        : row.dividend.depotNumber.trimmed();

    const QDate exDate = QDate::fromString(exDateText.left(10), Qt::ISODate);
    if (!exDate.isValid() || depot.isEmpty())
        return tr("nicht prüfbar (Ex-Tag oder Depot fehlt)");

    QList<BuyObject> buys;
    for (const RepairBuy& b : m_portfolio.buys)
        if (b.shareGuid == row.dividend.shareGuid)
            buys.append(BuyObject(b.guid, b.shareGuid, b.depotNumber, b.orderNumber,
                                  b.dateTime, b.volume, b.volumeSold, b.price));

    QList<SaleObject> sales;
    for (const RepairSale& s : m_portfolio.sales)
        if (s.shareGuid == row.dividend.shareGuid)
            sales.append(SaleObject(s.guid, s.shareGuid, s.depotNumber, s.orderNumber,
                                    s.dateTime, s.volume, s.salePrice, {}));

    const DividendVolumeCheckResult check = DividendVolumeChecker::check(
        row.dividend.volume, exDate, depot, buys, sales,
        m_portfolio.splitsByShare.value(row.dividend.shareGuid));

    if (!check.checkable)
        return tr("nicht prüfbar (keine Käufe im Depot vor dem Ex-Tag)");
    // Zweite Stufe der Prüfung (v1.41.1): passt erst mit den Käufen am Ex-Tag.
    if (check.matchesWithExDateBuys)
        return QCoreApplication::translate("RepairSession", "passt mit %n Kauf/Käufen am Ex-Tag",
                                           nullptr, check.exDateBuys);
    if (check.matches)
        return tr("passt");

    // Alle Zahlen nennen, die zur Klärung nötig sind: Stückzahl der
    // Dividende, Bestand am Ex-Tag, Differenz und die Käufe am bzw. nach dem
    // Ex-Tag (24.12.2026, Nessies Rückfrage zu verbleibenden Abweichungen).
    const double diff = check.deviation();
    QString text = tr("weicht ab: Dividende %1 Stk., Bestand am Ex-Tag %2 Stk., Differenz %3%4")
                       .arg(ValueFormatter::formatVolume(row.dividend.volume),
                            ValueFormatter::formatVolume(check.expectedVolume),
                            diff > 0 ? QStringLiteral("+") : QString(),
                            ValueFormatter::formatVolume(diff));
    if (check.exDateBuys > 0)
        text += tr("; Käufe am Ex-Tag: %1 (%2 Stk.)")
                    .arg(check.exDateBuys)
                    .arg(ValueFormatter::formatVolume(check.exDateBuysVolume));
    if (check.buysOnOrAfterExDate > check.exDateBuys)
        text += tr("; Käufe nach dem Ex-Tag: %1").arg(check.buysOnOrAfterExDate - check.exDateBuys);
    if (!check.otherDepotNumbers.isEmpty())
        text += tr(" (Bestand auch in Depot %1)").arg(check.otherDepotNumbers.join(QStringLiteral(", ")));
    return text;
}

// ── Folgeänderungen ──────────────────────────────────────────────────────────

QHash<QString, PlanShareInput> RepairSession::planInputs(const QSet<int>& selectedVolumeRows,
                                                         QSet<QString>& sharesWithCorrection) const
{
    // Neue Mengen der gewählten Käufe und Verkäufe.
    QHash<QString, double> newBuyVolume, newSaleVolume;
    for (int index : selectedVolumeRows) {
        const VolumeRepairRow& row = m_volumeRows.at(index);
        if (row.table == RepairVolumeChange::Table::Buy)
            newBuyVolume.insert(row.guid, row.finding.newNumber);
        else if (row.table == RepairVolumeChange::Table::Sale)
            newSaleVolume.insert(row.guid, row.finding.newNumber);
        else
            continue; // Dividenden haben keine Folgeänderungen
        sharesWithCorrection.insert(row.shareGuid);
    }

    QHash<QString, PlanShareInput> inputs;
    QHash<QString, QString> shareOfSale;

    for (const RepairBuy& b : m_portfolio.buys) {
        if (!sharesWithCorrection.contains(b.shareGuid))
            continue;
        PlanShareInput& in = inputs[b.shareGuid];
        in.shareGuid = b.shareGuid;
        in.buys.append(PlanBuy{ b.guid, dateOf(b.dateTime), b.volume,
                                newBuyVolume.value(b.guid, b.volume), b.volumeSold });
    }
    for (const RepairSale& s : m_portfolio.sales) {
        if (!sharesWithCorrection.contains(s.shareGuid))
            continue;
        PlanShareInput& in = inputs[s.shareGuid];
        in.shareGuid = s.shareGuid;
        in.sales.append(PlanSale{ s.guid, dateOf(s.dateTime), s.dateTime, s.volume,
                                  newSaleVolume.value(s.guid, s.volume) });
        shareOfSale.insert(s.guid, s.shareGuid);
    }
    for (const RepairDetail& d : m_portfolio.details) {
        const QString share = shareOfSale.value(d.saleGuid);
        if (share.isEmpty())
            continue;
        inputs[share].details.append(PlanDetail{ d.id, d.saleGuid, d.buyGuid, d.volume });
    }
    for (auto it = inputs.begin(); it != inputs.end(); ++it)
        it->splits = m_portfolio.splitsByShare.value(it.key());

    return inputs;
}

void RepairSession::planFollowUps(const QSet<int>& selectedVolumeRows,
                                  QList<FollowUpRow>& followUps,
                                  QList<InconsistentShare>& inconsistent) const
{
    followUps.clear();
    inconsistent.clear();

    QSet<QString> shares;
    const QHash<QString, PlanShareInput> inputs = planInputs(selectedVolumeRows, shares);

    QHash<QString, QString> buyDate, saleDate;
    for (const RepairBuy& b : m_portfolio.buys)   buyDate.insert(b.guid, dateText(b.dateTime));
    for (const RepairSale& s : m_portfolio.sales) saleDate.insert(s.guid, dateText(s.dateTime));

    for (auto it = inputs.constBegin(); it != inputs.constEnd(); ++it) {
        const QString name = m_portfolio.shareNames.value(it.key(), it.key());
        const PlanShareResult plan = VolumeRepairPlanner::plan(it.value());
        if (!plan.consistent) {
            inconsistent.append(InconsistentShare{ it.key(), name, plan.reason });
            continue;
        }
        for (const PlanVolumeSoldChange& c : plan.volumeSoldChanges)
            followUps.append(FollowUpRow{ name, tr("verkaufte Menge"), buyDate.value(c.buyGuid),
                                          QString(), c.oldVolumeSold, c.newVolumeSold });
        for (const PlanDetailChange& c : plan.detailChanges)
            followUps.append(FollowUpRow{ name, tr("Zuordnung"), buyDate.value(c.buyGuid),
                                          saleDate.value(c.saleGuid), c.oldVolume, c.newVolume });
    }

    std::stable_sort(followUps.begin(), followUps.end(),
                     [](const FollowUpRow& a, const FollowUpRow& b) {
                         return a.shareName.localeAwareCompare(b.shareName) < 0;
                     });
}

// ── Änderungssatz ────────────────────────────────────────────────────────────

RepairChangeSet RepairSession::changeSet(const QSet<int>& selectedDividendRows,
                                         const QSet<int>& selectedVolumeRows) const
{
    RepairChangeSet set;

    for (int index : selectedDividendRows) {
        const DividendRepairRow& row = m_dividendRows.at(index);
        RepairDividendFields f;
        f.guid           = row.dividend.guid;
        f.oldExDate      = row.dividend.exDate;
        f.oldDepotNumber = row.dividend.depotNumber;
        if (row.exDateMissing && row.exDate.category == RepairCategory::Fill)
            f.newExDate = row.exDate.newValue;
        if (row.depotMissing && row.depot.category == RepairCategory::Fill)
            f.newDepotNumber = row.depot.newValue;
        if (!f.newExDate.isEmpty() || !f.newDepotNumber.isEmpty())
            set.dividendFields.append(f);
    }

    // Nicht stimmige Aktien blockiert die Oberfläche schon vorher; hier zur
    // Sicherheit nichts von ihnen übernehmen — weder die Folgeänderungen noch
    // die Stückzahlen ihrer Käufe und Verkäufe.
    QSet<QString> shares;
    QSet<QString> skippedShares;
    const QHash<QString, PlanShareInput> inputs = planInputs(selectedVolumeRows, shares);
    for (auto it = inputs.constBegin(); it != inputs.constEnd(); ++it) {
        const PlanShareResult plan = VolumeRepairPlanner::plan(it.value());
        if (!plan.consistent) {
            skippedShares.insert(it.key());
            continue;
        }
        set.details    += plan.detailChanges;
        set.volumeSold += plan.volumeSoldChanges;
    }

    for (int index : selectedVolumeRows) {
        const VolumeRepairRow& row = m_volumeRows.at(index);
        if (!row.finding.selectable())
            continue;
        if (row.table != RepairVolumeChange::Table::Dividend
            && skippedShares.contains(row.shareGuid))
            continue;
        set.volumes.append(RepairVolumeChange{ row.table, row.guid, row.oldVolume,
                                               row.finding.newNumber });
    }

    return set;
}
