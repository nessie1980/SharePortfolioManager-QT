// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/BrokerageObject.h"

#include <QHash>
#include <QList>
#include <QString>

/// Wozu ein Kosteneintrag gehört — siehe BrokerageAssignment::kindOf().
enum class BrokerageKind
{
    Buy,         ///< gehört zu einem Kauf (BrokerageObject::buyGuid() gesetzt)
    Sale,        ///< gehört zu einem Verkauf (nur saleGuid() gesetzt)
    Standalone   ///< freistehend, keins von beiden gesetzt
};

/**
 * @brief Die eine Regel, welcher Kosteneintrag wozu gehört (30.12.2026,
 * v1.42.3).
 *
 * Es zählt allein, worauf der Kosteneintrag selbst zeigt
 * (`brokerage.buy_guid`, `brokerage.sale_guid`). Die Gegenrichtung
 * (`buys.brokerage_guid`, `sales.brokerage_guid`) wird weiterhin
 * gespeichert, aber für keine Rechnung mehr gelesen. Damit hat jeder Eintrag
 * genau eine Art und zählt genau einmal.
 *
 * Sonderfälle, die die Anwendung selbst nicht anlegt:
 * - mehrere Einträge zu einem Kauf: Gebühren und Rabatt werden addiert;
 * - ein Eintrag mit Kauf UND Verkauf: er zählt zum Kauf.
 *
 * Verkäufe: SaleRepository lädt die Kosten schon beim Lesen in das
 * SaleObject und wendet dabei dieselbe Regel in SQL an
 * (kSelectWithBrokerage). Wer die Regel ändert, ändert beide Stellen.
 *
 * Header-only wie NumberParser und IsinValidator: klein, ohne Zugriff auf die
 * Datenbank, und kein Testziel braucht dafür eine weitere .cpp.
 *
 * @code
 * const BrokerageAssignment costs(brokerageRepo.findByShare(shareGuid));
 * const double buyCosts = costs.forBuy(buy.guid()).brokerageReduction();
 * @endcode
 */
class BrokerageAssignment
{
public:
    /// @param brokerages  Alle Kosteneinträge EINER Aktie, z. B. aus
    ///                    BrokerageRepository::findByShare().
    explicit BrokerageAssignment(const QList<BrokerageObject>& brokerages)
    {
        for (const BrokerageObject& b : brokerages) {
            switch (kindOf(b)) {
            case BrokerageKind::Buy: {
                const auto it = m_byBuy.find(b.buyGuid());
                if (it == m_byBuy.end())
                    m_byBuy.insert(b.buyGuid(), b);
                else
                    *it = merged(*it, b);
                break;
            }
            case BrokerageKind::Sale:
                break;   // liegt bereits im SaleObject, siehe Klassenkommentar
            case BrokerageKind::Standalone:
                m_standalone.append(b);
                break;
            }
        }
    }

    /// Art eines einzelnen Eintrags.
    static BrokerageKind kindOf(const BrokerageObject& brokerage)
    {
        if (!brokerage.buyGuid().isEmpty())
            return BrokerageKind::Buy;
        if (!brokerage.saleGuid().isEmpty())
            return BrokerageKind::Sale;
        return BrokerageKind::Standalone;
    }

    /**
     * @brief Kosten eines Kaufs; ohne Eintrag ein ungültiges Objekt, dessen
     * Beträge alle 0 sind.
     *
     * Bei genau einem Eintrag ist es dieser unverändert, bei mehreren der
     * erste mit den aufsummierten Beträgen.
     */
    BrokerageObject forBuy(const QString& buyGuid) const
    {
        return m_byBuy.value(buyGuid);
    }

    /// Alle freistehenden Einträge, Reihenfolge wie übergeben.
    const QList<BrokerageObject>& standalone() const { return m_standalone; }

private:
    static BrokerageObject merged(const BrokerageObject& first, const BrokerageObject& next)
    {
        return BrokerageObject(first.guid(), first.shareGuid(),
                               first.buyGuid(), first.saleGuid(), first.dateTime(),
                               first.provision() + next.provision(),
                               first.brokerFee() + next.brokerFee(),
                               first.traderFee() + next.traderFee(),
                               first.reduction() + next.reduction(),
                               first.document());
    }

    QHash<QString, BrokerageObject> m_byBuy;
    QList<BrokerageObject>          m_standalone;
};
