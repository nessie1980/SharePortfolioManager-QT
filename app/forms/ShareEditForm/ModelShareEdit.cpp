// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "ModelShareEdit.h"

#include "../../utils/BrokerageAssignment.h"

// ── loadShare ─────────────────────────────────────────────────────────────────

ShareObject ModelShareEdit::loadShare(const QString& guid) const
{
    m_lastError.clear();
    const ShareObject share = m_shareRepo.findByGuid(guid);
    if (!share.isValid())
        m_lastError = QStringLiteral("Aktie nicht gefunden (GUID: %1)").arg(guid);
    return share;
}

// ── saveShare ─────────────────────────────────────────────────────────────────

bool ModelShareEdit::saveShare(const ShareObject& share)
{
    m_lastError.clear();
    if (!m_shareRepo.update(share)) {
        m_lastError = QStringLiteral("Aktie konnte nicht gespeichert werden: ")
                      + m_shareRepo.lastError().text();
        return false;
    }
    return true;
}

// ── Aggregates ────────────────────────────────────────────────────────────────
// Alle Beträge werden seit 30.12.2026 (v1.42.3, Dividenden und Kosten seit
// v1.42.4) aus denselben Objekten summiert, die auch die Übersichten zeigen.
// Vorher standen die Formeln ein zweites Mal als SQL in den Repositories.

double ModelShareEdit::totalBuyValue(const QString& shareGuid) const
{
    const BrokerageAssignment costs(m_brokerageRepo.findByShare(shareGuid));

    double total = 0.0;
    for (const BuyObject& buy : m_buyRepo.findByShare(shareGuid))
        total += buy.buyValue() + costs.forBuy(buy.guid()).brokerageReduction();
    return total;
}

int ModelShareEdit::buyCount(const QString& shareGuid) const
{
    return m_buyRepo.findByShare(shareGuid).size();
}

double ModelShareEdit::totalSaleValue(const QString& shareGuid) const
{
    double total = 0.0;
    for (const SaleObject& sale : m_saleRepo.findByShare(shareGuid))
        total += sale.payoutBrokerageReduction();
    return total;
}

double ModelShareEdit::totalProfitLoss(const QString& shareGuid) const
{
    double total = 0.0;
    for (const SaleObject& sale : m_saleRepo.findByShare(shareGuid))
        total += sale.profitLossBrokerageReduction();
    return total;
}

int ModelShareEdit::saleCount(const QString& shareGuid) const
{
    return m_saleRepo.findByShare(shareGuid).size();
}

double ModelShareEdit::totalDividendValue(const QString& shareGuid) const
{
    double total = 0.0;
    for (const DividendObject& dividend : m_dividendRepo.findByShare(shareGuid))
        total += dividend.dividendPayoutWithTaxes();
    return total;
}

int ModelShareEdit::dividendCount(const QString& shareGuid) const
{
    return m_dividendRepo.findByShare(shareGuid).size();
}

double ModelShareEdit::totalBrokerageValue(const QString& shareGuid) const
{
    // All brokerage costs are stored as linked BrokerageObject entries —
    // one per buy (buyGuid set) and one per sale (saleGuid set).
    // Standalone records (neither buyGuid nor saleGuid) are included too.
    double total = 0.0;
    for (const BrokerageObject& brokerage : m_brokerageRepo.findByShare(shareGuid))
        total += brokerage.brokerageReduction();
    return total;
}

int ModelShareEdit::brokerageCount(const QString& shareGuid) const
{
    return m_brokerageRepo.findByShare(shareGuid).size();
}

double ModelShareEdit::currentVolume(const QString& shareGuid) const
{
    // Total bought minus total already sold = shares currently in depot
    const QList<BuyObject> buys = m_buyRepo.findByShare(shareGuid);
    double total = 0.0;
    for (const BuyObject& b : buys)
        total += b.volume() - b.volumeSold();
    return total;
}

QString ModelShareEdit::firstBuyDate(const QString& shareGuid) const
{
    // findByShare returns rows ordered by datetime ASC → first() is the earliest
    const QList<BuyObject> buys = m_buyRepo.findByShare(shareGuid);
    if (buys.isEmpty())
        return QString();
    return buys.first().dateAsStr();
}

// ── loadSplits ────────────────────────────────────────────────────────────────

QList<ShareSplitObject> ModelShareEdit::loadSplits(const QString& shareGuid) const
{
    // Reine Weiterleitung — findByShare() liefert bereits aufsteigend nach Datum,
    // was ViewShareEdit::setSplitInfo() für "zuletzt ..." voraussetzt.
    return m_splitRepo.findByShare(shareGuid);
}

bool ModelShareEdit::isinUsedByOtherShare(const QString& isin, const QString& exceptGuid) const
{
    if (isin.trimmed().isEmpty())
        return false;
    const ShareObject other = m_shareRepo.findByIsin(isin.trimmed());
    return other.isValid() && other.guid() != exceptGuid;
}
