// MIT License -- spm-qt
#include "ShareCalculator.h"
#include "../repositories/BuyRepository.h"
#include "../repositories/SaleRepository.h"
#include "../repositories/DividendRepository.h"
#include "../repositories/BrokerageRepository.h"
#include "../repositories/ShareSplitRepository.h"
#include "../models/BuyObject.h"
#include "../models/SaleObject.h"
#include "../models/BrokerageObject.h"
#include "../models/DividendObject.h"
#include "../models/ShareSplitObject.h"
#include "BrokerageAssignment.h"
#include "ShareCalculationTrace.h"
#include "ShareSplitAdjuster.h"

#include <QList>
#include <QHash>
#include <cmath>

// -- roundAway -----------------------------------------------------------------

double ShareCalculator::roundAway(double value, int digits)
{
    const double factor = std::pow(10.0, digits);
    const double scaled = value * factor;
    const double sign   = (scaled < 0.0) ? -1.0 : 1.0;
    // +1e-9 neutralises binary representation error at exact half-cent
    // boundaries so the result matches C# decimal half-away-from-zero rounding.
    return sign * std::floor(std::abs(scaled) + 0.5 + 1e-9) / factor;
}

// -- compute -------------------------------------------------------------------

ShareValues ShareCalculator::compute(const QString& guid,
                                     double curPrice,
                                     double prevDayPrice,
                                     ShareCalculationTrace* trace)
{
    if (trace)
        *trace = ShareCalculationTrace{};

    ShareValues v;
    v.curPrice     = curPrice;
    v.prevDayPrice = prevDayPrice;

    BuyRepository        buyRepo;
    SaleRepository       saleRepo;
    DividendRepository   divRepo;
    BrokerageRepository  brokerageRepo;
    ShareSplitRepository splitRepo;

    // -- Previous day ------------------------------------------------------
    v.prevDayDiff = curPrice - prevDayPrice;
    v.prevDayPct  = (prevDayPrice > 0.0)
                    ? (v.prevDayDiff / prevDayPrice * 100.0)
                    : 0.0;

    // -- Load all buys, sales and splits ------------------------------------
    const QList<BuyObject>         buys   = buyRepo.findByShare(guid);
    const QList<SaleObject>        sales  = saleRepo.findByShare(guid);
    const QList<ShareSplitObject>  splits = splitRepo.findByShare(guid);

    // Welcher Kosteneintrag zu welchem Kauf gehört oder freistehend ist,
    // entscheidet allein BrokerageAssignment (30.12.2026, v1.42.3). Die
    // Kosten der Verkäufe stehen nach derselben Regel bereits im SaleObject.
    const QList<BrokerageObject> brokerages = brokerageRepo.findByShare(guid);
    const BrokerageAssignment    costs(brokerages);

    // -- Held cost basis (current columns) ---------------------------------
    //
    // Both bases use the REMAINING volume of each buy. The Marktwert basis
    // omits brokerage; the Depotwert basis includes it. Reduction (Rabatt) is
    // included in both. Brokerage/reduction are attributed proportionally to
    // the still-held fraction of each buy.
    //
    // Split-Umrechnung (Phase 2, 07.08.2026, siehe ShareSplitAdjuster.h):
    // buy.volume()/buy.volumeSold()/buy.price() liegen in der Beleg-Skala des
    // Kaufs vor (unverändert seit dem Kaufdatum) und werden hier auf die
    // heutige, nach allen bekannten Splits gültige Skala umgerechnet, BEVOR
    // irgendetwas berechnet wird — curPrice ist bereits heutige Skala (Live-
    // Kurs), curValue braucht also einen ebenso umgerechneten Bestand.
    // volume und volumeSold werden mit demselben, vom Kaufdatum abhängigen
    // Faktor skaliert, wodurch der Anteil remVol/volume unverändert bleibt
    // und die bestehende Pro-Lot-Zuordnung von Brokerage/Rabatt exakt
    // erhalten bleibt. Brokerage und Rabatt sind reine Geldbeträge und werden
    // NICHT skaliert — ein Split verändert weder Gewinn noch Kosten. Ohne
    // Splits liefert ShareSplitAdjuster überall den Faktor 1.0 (Division/
    // Multiplikation mit 1.0 ist bitgenau), das Ergebnis ist also identisch
    // zum bisherigen Verhalten.

    double purchaseValueMarket = 0.0; // held basis, no brokerage, no reduction
    double purchaseValueFinal  = 0.0; // held basis, with brokerage
    double completePurchase    = 0.0; // ALL buys, with brokerage - reduction
    double completePurchaseMarket = 0.0; // ALL buys, no brokerage, no reduction
    double netVolume           = 0.0;

    for (const BuyObject& buy : buys) {
        const BrokerageObject brk = costs.forBuy(buy.guid());
        const double buyBrokerage = brk.brokerage();   // 0 if none linked
        const double buyReduction = brk.reduction();

        const double adjVolume     = ShareSplitAdjuster::adjustedVolume(
            buy.volume(), splits, buy.date());
        const double adjVolumeSold = ShareSplitAdjuster::adjustedVolume(
            buy.volumeSold(), splits, buy.date());
        const double adjPrice      = ShareSplitAdjuster::adjustedTransactionPrice(
            buy.price(), splits, buy.date());

        const double remVol  = adjVolume - adjVolumeSold;
        const double frac    = (adjVolume > 0.0) ? remVol / adjVolume : 0.0;

        // Complete (Kpl.) Einzahlung: full buy, with brokerage - reduction
        const double fullBuyValue = roundAway(adjVolume * adjPrice);
        const double deposit      = fullBuyValue + buyBrokerage - buyReduction;
        completePurchase       += deposit;
        // Marktwert: no brokerage AND no reduction — Rabatt is a discount on
        // brokerage costs, so it belongs together with "Kosten" and is
        // excluded from the Marktwert figures just like the brokerage itself
        // (confirmed 10.07.2026 — previously reduction was subtracted here,
        // which was inconsistent with excluding brokerage but not its discount).
        completePurchaseMarket += fullBuyValue;

        // Protokollzeile: dieselben Variablen, die oben und unten addiert
        // werden, damit Herleitung und Ergebnis nie auseinanderlaufen.
        ShareTraceBuy row;
        row.guid       = buy.guid();
        row.date       = buy.date();
        row.volume     = adjVolume;
        row.volumeSold = adjVolumeSold;
        row.price      = adjPrice;
        row.value      = fullBuyValue;
        row.fees       = buyBrokerage;
        row.reduction  = buyReduction;
        row.deposit    = deposit;

        if (remVol > 0.0) {
            const double heldBuyValue  = roundAway(remVol * adjPrice);
            const double heldBrokerage = roundAway(buyBrokerage * frac);
            const double heldReduction = roundAway(buyReduction * frac);

            purchaseValueMarket += heldBuyValue; // no brokerage, no reduction
            const double heldDeposit   = heldBuyValue + heldBrokerage - heldReduction;
            purchaseValueFinal  += heldDeposit;
            netVolume           += remVol;

            row.volumeHeld    = remVol;
            row.heldValue     = heldBuyValue;
            row.heldFees      = heldBrokerage;
            row.heldReduction = heldReduction;
            row.heldDeposit   = heldDeposit;
        }

        if (trace)
            trace->buys.append(row);
    }

    // Freestanding brokerage entries (Bug, 05.08.2026 — siehe ARCHITECTURE.md
    // "Footer-Lücke bei freistehenden Kosteneinträgen"): Kosten-Einträge ohne
    // buy_guid/sale_guid, angelegt über die Kosten-Verwaltung. Sie waren
    // bislang nur in v.totalBrokerage (Anzeige) enthalten, nicht aber in
    // completePurchase — dadurch war "Komplette Entwicklung" (Depotwert UND
    // Marktwert, beide hängen von realizedProfitLossWithFees ab) um ihren
    // Betrag zu hoch. completePurchaseMarket bleibt bewusst unverändert, da
    // der Marktwert-Zweig grundsätzlich jede Brokerage ausschließt — exakt
    // dasselbe Muster wie bei den kauf-/verkaufsgebundenen Einträgen oben.
    // Analog zur bereits korrekten Kosten-Aggregation in
    // ModelPortfolioChart::loadPortfolioInput() (Depotwert-Chart).
    for (const BrokerageObject& brokerage : costs.standalone())
        completePurchase += brokerage.brokerageReduction();

    const double curValue = roundAway(netVolume * curPrice);

    // -- Realized sale figures --------------------------------------------
    //
    // Derived purely from sale-side aggregates and the buy-side cost basis
    // (full buys minus still-held buys). This does NOT depend on the per-sale
    // SaleBuyDetail records, which may be stored without their proportional
    // brokerage/reduction parts (or empty). Relying on them would leave the
    // sold shares' buy cost unsubtracted and massively overstate the gain.
    //
    // salePayoutFinal:  net cash from sales WITH brokerage (- tax)
    // salePayoutMarket: gross sale value (Stück x Verkaufskurs) — WITHOUT
    //                    brokerage, reduction AND tax. Marktwert = "rein Kurs"
    //                    (Nessies Rechenregel vom 25.10.2026, ARCHITECTURE.md
    //                    "Rechenregeln Depotwert und Marktwert"); bis 25.10.2026
    //                    wurde hier fälschlich die Steuer abgezogen.

    double salePayoutFinal  = 0.0;
    double salePayoutMarket = 0.0;

    for (const SaleObject& sale : sales) {
        // Dieselbe Split-Umrechnung wie bei den Käufen, bezogen auf das
        // Verkaufsdatum — siehe Kommentar oben. sale.brokerage()/reduction()/
        // taxSum() sind Geldbeträge und bleiben unskaliert.
        const double adjVolume = ShareSplitAdjuster::adjustedVolume(
            sale.volume(), splits, sale.date());
        const double adjPrice  = ShareSplitAdjuster::adjustedTransactionPrice(
            sale.salePrice(), splits, sale.date());
        const double saleValue = roundAway(adjVolume * adjPrice);

        const double payout    = roundAway(saleValue
                                           - sale.brokerage()
                                           + sale.reduction()
                                           - sale.taxSum());

        salePayoutFinal  += payout;
        salePayoutMarket += saleValue;

        if (trace) {
            ShareTraceSale row;
            row.guid      = sale.guid();
            row.date      = sale.date();
            row.volume    = adjVolume;
            row.price     = adjPrice;
            row.value     = saleValue;
            row.fees      = sale.brokerage();
            row.reduction = sale.reduction();
            row.taxes     = sale.taxSum();
            row.payout    = payout;
            trace->sales.append(row);
        }
    }

    // Cost basis of the SOLD shares = all buys minus still-held buys.
    const double soldCostFinal  = completePurchase       - purchaseValueFinal;  // with brokerage
    const double soldCostMarket = completePurchaseMarket - purchaseValueMarket; // no brokerage

    // Realized P/L with brokerage and tax (= C# profitLossBrokerageReduction)
    // and purely price-based (Marktwert: gross sale value - gross buy value of
    // the sold pieces).
    const double realizedProfitLossWithFees = salePayoutFinal  - soldCostFinal;
    const double saleProfitLossMarket       = salePayoutMarket - soldCostMarket;

    // -- Kosten und Dividenden ---------------------------------------------
    // Seit 30.12.2026 (v1.42.4) hier je Eintrag summiert statt als fertige
    // SQL-Summe geholt: die Formeln stehen damit nur noch in BrokerageObject
    // und DividendObject, und jeder Betrag kann ins Protokoll.
    //
    // Kosten netto, also abzüglich Rabatt (Bugfix 30.12.2026, v1.42.2): das
    // ist der tatsächlich bezahlte Betrag, und nur er passt zu
    // completePurchase und salePayoutFinal, die beide mit Rabatt rechnen.
    // Bis v1.42.1 stand hier die Summe der Gebühren ohne Rabattabzug.
    double totalCosts = 0.0;
    for (const BrokerageObject& brokerage : brokerages) {
        totalCosts += brokerage.brokerageReduction();

        if (trace) {
            ShareTraceCost row;
            row.guid      = brokerage.guid();
            row.date      = brokerage.date();
            row.kind      = BrokerageAssignment::kindOf(brokerage);
            row.fees      = brokerage.brokerage();
            row.reduction = brokerage.reduction();
            row.net       = brokerage.brokerageReduction();
            trace->costs.append(row);
        }
    }
    v.totalBrokerage = roundAway(totalCosts);

    double totalDividends = 0.0;
    for (const DividendObject& dividend : divRepo.findByShare(guid)) {
        totalDividends += dividend.dividendPayoutWithTaxes();

        if (trace) {
            ShareTraceDividend row;
            row.guid  = dividend.guid();
            row.date  = dividend.date();
            row.gross = dividend.dividendPayout();
            row.taxes = dividend.taxSum();
            row.net   = dividend.dividendPayoutWithTaxes();
            trace->dividends.append(row);
        }
    }
    v.totalDividend = roundAway(totalDividends);

    // -- Marktwert-Tab -----------------------------------------------------
    v.volume          = netVolume;
    v.curValue        = curValue;
    v.purchaseValue   = purchaseValueMarket;
    v.profitLoss      = roundAway(curValue - purchaseValueMarket);
    v.profitLossPct   = (purchaseValueMarket > 0.0)
                        ? (v.profitLoss / purchaseValueMarket * 100.0)
                        : 0.0;
    v.saleProfitLoss  = roundAway(saleProfitLossMarket);
    v.salePayoutMarket = roundAway(salePayoutMarket);

    // Marktwert complete columns — "rein Kurs" (Nessies Rechenregel vom
    // 25.10.2026): keine Kosten, keine Steuern, keine Dividenden.
    //   Kpl. Einzahlung = Summe aller Käufe (Stück x Kaufkurs)
    //   Kpl. Marktwert  = Kurswert + Summe aller Verkäufe (Stück x Verkaufskurs)
    //   Kompl. Entw.    = Kpl. Marktwert - Kpl. Einzahlung
    // Bis 25.10.2026 wurde die Entwicklung aus dem unrealisierten Marktwert-Teil
    // plus dem realisierten Ergebnis MIT Kosten und Steuern zusammengesetzt —
    // eine Mischung aus beiden Sichten.
    v.completePurchaseMarket   = roundAway(completePurchaseMarket);
    v.completeCurValueMarket   = roundAway(curValue + salePayoutMarket);
    v.completeProfitLossMarket = roundAway(v.completeCurValueMarket
                                           - v.completePurchaseMarket);
    v.completeProfitPctMarket  = (v.completePurchaseMarket > 0.0)
                                 ? (v.completeProfitLossMarket / v.completePurchaseMarket * 100.0)
                                 : 0.0;

    // -- Depotwert-Tab -----------------------------------------------------
    v.purchaseValueFinal = purchaseValueFinal;
    v.profitLossFinal    = roundAway(curValue - purchaseValueFinal);
    v.profitLossPctFinal = (purchaseValueFinal > 0.0)
                           ? (v.profitLossFinal / purchaseValueFinal * 100.0)
                           : 0.0;

    v.completePurchase   = roundAway(completePurchase);
    v.completeCurValue   = roundAway(curValue + salePayoutFinal + v.totalDividend);
    v.completeProfitLoss = roundAway(v.completeCurValue - v.completePurchase);
    v.completeProfitPct  = (v.completePurchase > 0.0)
                           ? (v.completeProfitLoss / v.completePurchase * 100.0)
                           : 0.0;

    // ShareDetailsForm "Komplette Depotbewertung" box needs the raw sale
    // proceeds and the realized brokerage-inclusive P/L as their own fields
    // (both already computed above as locals for completeCurValue /
    // realizedProfitLossWithFees).
    v.salePayoutFinal     = roundAway(salePayoutFinal);
    v.saleProfitLossFinal = roundAway(realizedProfitLossWithFees);

    return v;
}

// -- portfolioTotalsMarket -----------------------------------------------------

void ShareCalculator::portfolioTotalsMarket(const QList<ShareValues>& values,
                                             double& totalPurchase,
                                             double& totalCurValue,
                                             double& totalProfitLoss,
                                             double& totalProfitPct)
{
    totalPurchase   = 0.0;
    totalCurValue   = 0.0;
    totalProfitLoss = 0.0;
    totalProfitPct  = 0.0;

    for (const ShareValues& v : values) {
        totalPurchase   += v.purchaseValue;
        totalCurValue   += v.curValue;
        totalProfitLoss += v.profitLoss;
    }

    totalProfitPct = (totalPurchase > 0.0)
                     ? (totalProfitLoss / totalPurchase * 100.0)
                     : 0.0;
}

// -- portfolioCompleteTotalsMarket ---------------------------------------------

void ShareCalculator::portfolioCompleteTotalsMarket(const QList<ShareValues>& values,
                                                    double& completePurchase,
                                                    double& completeCurValue,
                                                    double& completeProfitLoss,
                                                    double& completeProfitPct)
{
    completePurchase   = 0.0;
    completeCurValue   = 0.0;
    completeProfitLoss = 0.0;
    completeProfitPct  = 0.0;

    for (const ShareValues& v : values) {
        completePurchase += v.completePurchaseMarket;
        completeCurValue += v.completeCurValueMarket;
    }

    completeProfitLoss = completeCurValue - completePurchase;
    completeProfitPct  = (completePurchase > 0.0)
                         ? (completeProfitLoss / completePurchase * 100.0)
                         : 0.0;
}

// -- portfolioTotalsFinal ------------------------------------------------------

void ShareCalculator::portfolioTotalsFinal(const QList<ShareValues>& values,
                                            double& totalBrokDividend,
                                            double& totalPurchase,
                                            double& totalCurValue,
                                            double& totalProfitLoss,
                                            double& totalProfitPct,
                                            double& completePurchase,
                                            double& completeCurValue,
                                            double& completeProfitLoss,
                                            double& completeProfitPct)
{
    totalBrokDividend  = 0.0;
    totalPurchase      = 0.0;
    totalCurValue      = 0.0;
    totalProfitLoss    = 0.0;
    totalProfitPct     = 0.0;
    completePurchase   = 0.0;
    completeCurValue   = 0.0;
    completeProfitLoss = 0.0;
    completeProfitPct  = 0.0;

    for (const ShareValues& v : values) {
        totalBrokDividend += v.totalBrokerage + v.totalDividend;
        totalPurchase     += v.purchaseValueFinal; // Depotwert Einzahlung (with brokerage)
        totalCurValue     += v.curValue;
        completePurchase  += v.completePurchase;
        completeCurValue  += v.completeCurValue;
    }

    totalProfitLoss    = totalCurValue - totalPurchase;
    totalProfitPct     = (totalPurchase > 0.0)
                         ? (totalProfitLoss / totalPurchase * 100.0)
                         : 0.0;
    completeProfitLoss = completeCurValue - completePurchase;
    completeProfitPct  = (completePurchase > 0.0)
                         ? (completeProfitLoss / completePurchase * 100.0)
                         : 0.0;
}
