// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QString>
#include <QList>

struct ShareCalculationTrace;

/**
 * @brief Aggregated financial values for a single share.
 *
 * The portfolio grid shows two tabs that share the same "current" columns
 * (Einzahlung / Marktwert, Aktuelle Entwicklung) but fill them with two
 * different value sets:
 *
 * - Marktwert-Tab: held-share cost basis WITHOUT brokerage AND WITHOUT
 *   reduction (Rabatt is a discount on brokerage costs, so it is excluded
 *   together with brokerage — corrected 10.07.2026, previously reduction
 *   was still subtracted here even though brokerage itself was excluded).
 * - Depotwert-Tab: held-share cost basis WITH brokerage (with reduction),
 *   plus dividends and realized sale payouts in the complete columns.
 *
 * Both bases are computed over the CURRENTLY HELD shares only (FIFO: each
 * buy contributes its remaining volume), so they stay consistent with
 * curValue, which also counts held shares only.
 *
 * ### Rounding contract (cent-exact, unified)
 *
 * Every monetary amount is rounded to 2 decimals using round-half-away-from-zero
 * (see ShareCalculator::roundAway). This is applied uniformly:
 * - each buy value (volume x price) before adding brokerage / subtracting reduction,
 * - each sale value (volume x salePrice) before fee/tax adjustments,
 * - each proportional brokerage / reduction part of a held position,
 * - the current market value (held volume x curPrice),
 * - and every aggregate that feeds a displayed cell.
 *
 * ### Marktwert-Tab (no brokerage, no reduction)
 *
 * - purchaseValue  = held basis: sum(round(remVol x price))
 * - curValue       = round(heldVolume x curPrice)
 * - profitLoss      = curValue - purchaseValue          [Aktuelle Entwicklung EUR]
 * - profitLossPct   = profitLoss / purchaseValue x 100  [Aktuelle Entwicklung %]
 * - salePayoutMarket = sum(round(saleVol x salePrice))   [gross, no costs, no tax]
 * - saleProfitLoss  = salePayoutMarket - gross buy value of the sold pieces
 *
 * Marktwert complete columns — "rein Kurs": no brokerage, no reduction, no tax,
 * no dividends (Nessies Rechenregel vom 25.10.2026, see ARCHITECTURE.md
 * "Rechenregeln Depotwert und Marktwert"):
 * - completePurchaseMarket   = all buys: sum(round(vol x price))
 * - completeCurValueMarket   = curValue + salePayoutMarket          [Kpl. Marktwert]
 * - completeProfitLossMarket = completeCurValueMarket - completePurchaseMarket
 * - completeProfitPctMarket  = completeProfitLossMarket / completePurchaseMarket x 100
 *
 * Kein eigenes "Marktwert"-Aggregat mehr (marketValue = curValue + saleProfitLoss,
 * entfernt 25.10.2026): der Footer "Aktueller Depotstand" zeigt in beiden Sichten
 * die Summe der Kurswerte, realisierte Gewinne gehören nur in die Gesamt-Spalten.
 *
 * ### Depotwert-Tab (with brokerage + dividends)
 *
 * - purchaseValueFinal = held basis: sum(round(remVol x price) + brokeragePart - reductionPart)
 * - profitLossFinal     = curValue - purchaseValueFinal          [Aktuelle Entwicklung EUR]
 * - profitLossPctFinal  = profitLossFinal / purchaseValueFinal x 100
 * - totalBrokerage      = all brokerage entries (buy + sale + freestanding),
 *                         net of reduction: sum(brokerage - reduction)
 *                         (fixed 30.12.2026, v1.42.2 — gross until then)
 * - totalDividend       = dividends after tax
 * - completePurchase    = all buys: sum(round(vol x price) + brokerage - reduction)
 *                         + freestanding brokerage entries (no buyGuid/saleGuid,
 *                         angelegt über die Kosten-Verwaltung; fixed 20.08.2026 —
 *                         see ARCHITECTURE.md "Footer-Lücke bei freistehenden
 *                         Kosteneinträgen"). completePurchaseMarket stays
 *                         brokerage-free by design and is NOT affected.
 * - completeCurValue    = curValue + sum(sale payout incl. brokerage/reduction) + totalDividend
 * - completeProfitLoss  = completeCurValue - completePurchase
 * - completeProfitPct   = completeProfitLoss / completePurchase x 100
 */
struct ShareValues
{
    // -- Volume / price ----------------------------------------------------
    double volume       = 0.0;
    double curPrice     = 0.0;
    double prevDayPrice = 0.0;
    double prevDayDiff  = 0.0;
    double prevDayPct   = 0.0;

    // -- Marktwert-Tab (no brokerage) --------------------------------------
    double purchaseValue    = 0.0; ///< Held basis without brokerage, without reduction
    double curValue         = 0.0; ///< round(heldVolume x curPrice)
    double profitLoss       = 0.0; ///< Aktuelle Entwicklung EUR (market)
    double profitLossPct    = 0.0; ///< Aktuelle Entwicklung % (market)
    double saleProfitLoss   = 0.0; ///< Realized gain/loss, gross sale - gross buy (no costs, no tax)

    /// Gross sale value: sum(Stück x Verkaufskurs), WITHOUT brokerage, reduction
    /// AND tax (ShareDetailsForm Marktwert-Box "+ Verkäufe" row) —
    /// Marktwert-Pendant to salePayoutFinal.
    double salePayoutMarket = 0.0;

    // -- Marktwert-Tab complete columns ("rein Kurs") ----------------------
    double completePurchaseMarket   = 0.0; ///< All buys, no brokerage, no reduction
    double completeCurValueMarket   = 0.0; ///< Kpl. Marktwert = curValue + salePayoutMarket
    double completeProfitLossMarket = 0.0;
    double completeProfitPctMarket  = 0.0;

    // -- Depotwert-Tab (with brokerage) ------------------------------------
    double purchaseValueFinal = 0.0; ///< Held basis WITH brokerage (with reduction)
    double profitLossFinal    = 0.0; ///< Aktuelle Entwicklung EUR (final)
    double profitLossPctFinal = 0.0; ///< Aktuelle Entwicklung % (final)

    double totalBrokerage     = 0.0; ///< Costs actually paid: brokerage - reduction
    double totalDividend      = 0.0;
    double completePurchase   = 0.0; ///< All buys, with brokerage - reduction
    double completeCurValue   = 0.0; ///< curValue + sale payouts + dividends
    double completeProfitLoss = 0.0;
    double completeProfitPct  = 0.0;

    /// Raw sale proceeds WITH brokerage (ShareDetailsForm "+ Verkäufe" row) —
    /// same underlying aggregate that feeds completeCurValue, exposed as its
    /// own field so callers don't have to re-derive it. Depotwert-Pendant to
    /// nothing in the Marktwert section (Marktwert has no such raw-proceeds row).
    double salePayoutFinal = 0.0;

    /// Realized gain/loss from sales WITH brokerage — Depotwert-Pendant to
    /// saleProfitLoss (which is the brokerage-free Marktwert variant).
    double saleProfitLossFinal = 0.0;
};

/**
 * @brief Computes aggregated financial values for a single share.
 *
 * Stateless: every call reads buys, sales, brokerage, dividends and splits
 * fresh from the repositories and returns a fully populated ShareValues. No
 * running balances, no sentinel guards. The proportional brokerage /
 * reduction of a partly-sold buy is reconstructed here from the buy's linked
 * brokerage record, independent of any values stored on SaleBuyDetail.
 *
 * @note **Split-Umrechnung (Phase 2 der Aktiensplit-Behandlung, 07.08.2026,
 * siehe ARCHITECTURE.md "Offene Punkte"):** `buys`/`sales` liegen in der
 * Beleg-Skala des jeweiligen Transaktionsdatums vor. Vor jeder Berechnung
 * werden Stückzahl und Preis je Transaktion über `ShareSplitAdjuster` auf
 * die heutige, nach allen bekannten Splits gültige Skala umgerechnet —
 * `curPrice`/`prevDayPrice` sind bereits heutige Skala (Live-Kurs). Ohne
 * gespeicherte Splits liefert `ShareSplitAdjuster` überall den Faktor 1.0,
 * das Verhalten ist dann bitgenau identisch zum Stand vor dieser Änderung.
 * Brokerage, Rabatt und Steuern sind reine Geldbeträge und werden nicht
 * skaliert.
 */
class ShareCalculator
{
public:
    ShareCalculator() = delete;

    /**
     * @brief Round to @p digits decimals, half-away-from-zero (matches the
     *        C# reference's MidpointRounding.AwayFromZero and decimal display).
     *
     * A tiny magnitude-direction epsilon is added before rounding so that a
     * value that should sit exactly on a half-cent boundary but is represented
     * slightly low in binary (e.g. 2.4999999998 for 2.50) still rounds away
     * from zero, giving the same cent as the C# decimal computation.
     */
    static double roundAway(double value, int digits = 2);

    /**
     * @brief Rechnet alle Werte einer Aktie.
     *
     * @param guid          GUID der Aktie.
     * @param curPrice      Aktueller Kurs, heutige Skala.
     * @param prevDayPrice  Vortageskurs, heutige Skala.
     * @param trace         Optionales Protokoll (30.12.2026, v1.42.4): ist es
     *                      gesetzt, wird es geleert und je Beleg mit den
     *                      Beträgen gefüllt, die in die Summen eingehen. Auf
     *                      das Ergebnis hat es keinen Einfluss. Siehe
     *                      ShareCalculationTrace.h.
     */
    static ShareValues compute(const QString& guid,
                               double curPrice,
                               double prevDayPrice,
                               ShareCalculationTrace* trace = nullptr);

    /**
     * @brief Footer totals of the Marktwert tab, held shares only.
     *
     * totalCurValue is the footer row "Aktueller Depotstand" — the plain sum of
     * the current values, identical to the Depotwert footer (fixed 25.10.2026;
     * until 25.10.2026 the row showed curValue + realized gains).
     */
    static void portfolioTotalsMarket(const QList<ShareValues>& values,
                                      double& totalPurchase,
                                      double& totalCurValue,
                                      double& totalProfitLoss,
                                      double& totalProfitPct);

    /**
     * @brief Complete (Kpl.) column totals for the Marktwert footer.
     *
     * Separate additive function so existing call sites keep compiling while
     * the Marktwert tab gains its complete columns.
     */
    static void portfolioCompleteTotalsMarket(const QList<ShareValues>& values,
                                              double& completePurchase,
                                              double& completeCurValue,
                                              double& completeProfitLoss,
                                              double& completeProfitPct);

    static void portfolioTotalsFinal(const QList<ShareValues>& values,
                                     double& totalBrokDividend,
                                     double& totalPurchase,
                                     double& totalCurValue,
                                     double& totalProfitLoss,
                                     double& totalProfitPct,
                                     double& completePurchase,
                                     double& completeCurValue,
                                     double& completeProfitLoss,
                                     double& completeProfitPct);
};
