// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "CalculationBreakdown.h"

#include "SaleFifoAllocator.h"
#include "ShareCalculator.h"
#include "ShareSplitAdjuster.h"
#include "ValueFormatter.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace {

// ── Bausteine für "Fließt ein in" ─────────────────────────────────────────────
// Spaltennamen genau wie die Überschriften in MainWindow::setupCentralWidget()
// (dort zweizeilig mit "\n", hier mit " / "). Die Footer-Werte stehen immer
// in derselben Spalte wie der Tabellenwert darüber — "→ Footer" meint deshalb
// stets die eigene Spalte. Bewusst knapp gehalten, damit die Spalte im Tab
// lesbar bleibt (27.10.2026).

const QString kBoth  = QStringLiteral("beide Tabs");
const QString kDepot = QStringLiteral("Kompletter Depotwert");

const QString kColPurchase = QStringLiteral("Einzahlung / Marktwert");
const QString kColComplete = QStringLiteral("Kpl. Einzahlung / Kpl. Marktwert");
const QString kColPerf     = QStringLiteral("Aktuelle Entwicklung");
const QString kColCPerf    = QStringLiteral("Komplette Entwicklung");
const QString kColBrokDiv  = QStringLiteral("Kosten / Dividenden");

const QString kRowPurchase = QStringLiteral("Einzahlung (gesamt)");
const QString kRowPerf     = QStringLiteral("Entwicklung (gesamt)");
const QString kRowDepot    = QStringLiteral("Aktueller Depotstand");

/// "beide Tabs: Spalte "Einzahlung / Marktwert" oben"
QString cell(const QString& where, const QString& column, bool top)
{
    return QStringLiteral("%1: Spalte \"%2\" %3")
        .arg(where, column, top ? QStringLiteral("oben") : QStringLiteral("unten"));
}

/// "→ Footer "Einzahlung (gesamt)" (Summe)" — in derselben Spalte.
QString footer(const QString& row, const QString& how = QStringLiteral("Summe"))
{
    return QStringLiteral("→ Footer \"%1\" (%2)").arg(row, how);
}

/// Für die Footer-Gegenüberstellung: "beide Footer: Zeile "…", Spalte "…"".
QString footerCell(const QString& where, const QString& row, const QString& column,
                   const QString& suffix = QString())
{
    QString text = QStringLiteral("%1: Zeile \"%2\", Spalte \"%3\"").arg(where, row, column);
    if (!suffix.isEmpty())
        text += QStringLiteral(" ") + suffix;
    return text;
}

// Seit 30.10.2026 rechnen die Charts am rechten Rand mit dem aktuellen Kurs,
// sofern der Kursabruf nicht älter ist als der letzte Tageswert.
const QString kMarketChart = QStringLiteral("Marktwert-Chart: Endwert Linie Aktuell");
const QString kDepotChart  = QStringLiteral("Depotwert-Chart: Endwert Linie Komplett");
// Zweite Linien (ergänzt 01.11.2026).
const QString kDepotHeldChart      = QStringLiteral("Depotwert-Chart: Endwert Linie Aktuell");
const QString kMarketCompleteChart = QStringLiteral("Marktwert-Chart: Endwert Linie Komplett");

/// "a − b = c"
QString minus(double a, double b, double result)
{
    return QStringLiteral("%1 − %2 = %3").arg(CalculationBreakdown::money(a),
                                             CalculationBreakdown::money(b),
                                             CalculationBreakdown::money(result));
}

/// "a / b × 100 = c %"
QString ratio(double a, double b, double result)
{
    return QStringLiteral("%1 / %2 × 100 = %3").arg(CalculationBreakdown::money(a),
                                                   CalculationBreakdown::money(b),
                                                   CalculationBreakdown::percent(result));
}

} // namespace

// ── Formatierung ──────────────────────────────────────────────────────────────

double CalculationBreakdown::clean(double value, double tolerance)
{
    return std::abs(value) < tolerance ? 0.0 : value;
}

QString CalculationBreakdown::money(double value)
{
    return ValueFormatter::formatMoney(clean(value, 0.005));
}

QString CalculationBreakdown::euro(double value)
{
    return money(value) + QStringLiteral(" €");
}

QString CalculationBreakdown::volume(double value)
{
    return ValueFormatter::formatVolume(clean(value, CalculationReport::kVolumeTolerance));
}

QString CalculationBreakdown::price(double value)
{
    return ValueFormatter::formatPrice(clean(value, CalculationReport::kPriceTolerance));
}

QString CalculationBreakdown::percent(double value)
{
    return ValueFormatter::formatPercent(value) + QStringLiteral(" %");
}

// ── shareRows ─────────────────────────────────────────────────────────────────

QList<CalculationBreakdownRow> CalculationBreakdown::shareRows(const ShareValues& v)
{
    // Bezeichnungen und Rechenwege unverändert aus dem Bericht v1.27.0
    // (dort bis 27.10.2026 direkt in buildShareSection()). Reihenfolge und
    // Wortlaut sind Teil des Berichts — nicht ohne Not ändern.
    const QString held = QStringLiteral("%1 × %2").arg(volume(v.volume), price(v.curPrice));

    QList<CalculationBreakdownRow> rows;

    {   // 1
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Einzahlung (gehaltene Stücke)");
        r.hasMarket = true;  r.market = v.purchaseValue;
        r.hasDepot  = true;  r.depot  = v.purchaseValueFinal;
        r.marketWay = QStringLiteral("Σ Reststück × Kaufkurs je Kauf");
        r.depotWay  = QStringLiteral("Σ je Kauf: Reststück × Kaufkurs + Kaufkosten × Reststück / Stück "
                                     "− anteiliger Rabatt (FIFO, Kosten je Kauf)");
        r.usedIn    = { cell(kBoth, kColPurchase, true), footer(kRowPurchase) };
        rows.append(r);
    }
    {   // 2
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Kurswert gehaltener Stücke");
        r.hasMarket = true;  r.market = v.curValue;
        r.hasDepot  = true;  r.depot  = v.curValue;
        r.marketWay = held;
        r.depotWay  = held;
        r.marketFigures = r.depotFigures = held + QStringLiteral(" = ") + money(v.curValue);
        r.usedIn    = { cell(kBoth, kColPurchase, false), footer(kRowDepot), kMarketChart };
        rows.append(r);
    }
    {   // 3
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Aktuelle Entwicklung");
        r.hasMarket = true;  r.market = v.profitLoss;
        r.hasDepot  = true;  r.depot  = v.profitLossFinal;
        r.marketWay = r.depotWay = QStringLiteral("Kurswert − Einzahlung");
        r.marketFigures = minus(v.curValue, v.purchaseValue, v.profitLoss);
        r.depotFigures  = minus(v.curValue, v.purchaseValueFinal, v.profitLossFinal);
        r.usedIn    = { cell(kBoth, kColPerf, true),
                        footer(kRowPerf, QStringLiteral("Markt: Summe, Depot: Depotstand − Einzahlung")),
                        kDepotHeldChart + QStringLiteral(" (Depotwert)") };
        rows.append(r);
    }
    {   // 4
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Aktuelle Entwicklung %");
        r.hasMarket = true;  r.market = v.profitLossPct;
        r.hasDepot  = true;  r.depot  = v.profitLossPctFinal;
        r.percent   = true;
        r.marketWay = r.depotWay = QStringLiteral("Aktuelle Entwicklung / Einzahlung");
        r.marketFigures = ratio(v.profitLoss, v.purchaseValue, v.profitLossPct);
        r.depotFigures  = ratio(v.profitLossFinal, v.purchaseValueFinal, v.profitLossPctFinal);
        r.usedIn    = { cell(kBoth, kColPerf, false) };
        rows.append(r);
    }
    {   // 5
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Kosten gesamt");
        r.hasDepot  = true;  r.depot = v.totalBrokerage;
        r.marketWay = QStringLiteral("nicht enthalten");
        r.depotWay  = QStringLiteral("alle Kosteneinträge (Kauf, Verkauf, freistehend) − Rabatt");
        r.usedIn    = { cell(kDepot, kColBrokDiv, true), footer(QStringLiteral("Kosten (ges.)")) };
        rows.append(r);
    }
    {   // 6
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Dividenden netto");
        r.hasDepot  = true;  r.depot = v.totalDividend;
        r.marketWay = QStringLiteral("nicht enthalten");
        r.depotWay  = QStringLiteral("Σ Dividende brutto − Steuern");
        r.usedIn    = { cell(kDepot, kColBrokDiv, false), footer(QStringLiteral("Dividenden (ges.)")),
                        QStringLiteral("steckt im Kpl. Wert (Nr. 11)") };
        rows.append(r);
    }
    {   // 7
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Verkäufe (Markt brutto / Depot netto)");
        r.hasMarket = true;  r.market = v.salePayoutMarket;
        r.hasDepot  = true;  r.depot  = v.salePayoutFinal;
        r.marketWay = QStringLiteral("Σ Stück × Verkaufskurs (ohne Kosten, ohne Steuern)");
        r.depotWay  = QStringLiteral("Σ Stück × Verkaufskurs − Kosten + Rabatt − Steuern");
        r.usedIn    = { QStringLiteral("keine eigene Spalte — steckt in Nr. 11") };
        rows.append(r);
    }
    {   // 8
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Realisiert rein Kurs");
        r.hasMarket = true;  r.market = v.saleProfitLoss;
        r.marketWay = QStringLiteral("Verkäufe brutto − Kaufwert verkaufter Stücke; nur informativ, "
                                     "steckt bereits im Kpl. Marktwert");
        r.depotWay  = QStringLiteral("nicht verwendet");
        r.usedIn    = { QStringLiteral("keine eigene Spalte — nur informativ") };
        rows.append(r);
    }
    {   // 9
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Realisiert mit Kosten und Steuern");
        r.hasDepot  = true;  r.depot = v.saleProfitLossFinal;
        r.marketWay = QStringLiteral("nicht verwendet");
        r.depotWay  = QStringLiteral("Verkäufe netto − Kaufwert verkaufter Stücke inkl. anteiliger "
                                     "Kaufkosten; nur informativ, steckt bereits im Kpl. Wert");
        r.usedIn    = { QStringLiteral("keine eigene Spalte — nur informativ") };
        rows.append(r);
    }
    {   // 10
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Kpl. Einzahlung");
        r.hasMarket = true;  r.market = v.completePurchaseMarket;
        r.hasDepot  = true;  r.depot  = v.completePurchase;
        r.marketWay = QStringLiteral("Σ Stück × Kaufkurs aller Käufe");
        r.depotWay  = QStringLiteral("alle Käufe + Kaufgebühren − Rabatt + freistehende Kosten");
        r.usedIn    = { cell(kBoth, kColComplete, true), footer(kRowPurchase) };
        rows.append(r);
    }
    {   // 11
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Kpl. Marktwert / Kpl. Wert");
        r.hasMarket = true;  r.market = v.completeCurValueMarket;
        r.hasDepot  = true;  r.depot  = v.completeCurValue;
        r.marketWay = QStringLiteral("Kurswert + Verkäufe brutto");
        r.depotWay  = QStringLiteral("Kurswert + Verkäufe netto + Dividenden netto");
        r.marketFigures = QStringLiteral("%1 + %2 = %3")
                              .arg(money(v.curValue), money(v.salePayoutMarket),
                                   money(v.completeCurValueMarket));
        r.depotFigures  = QStringLiteral("%1 + %2 + %3 = %4")
                              .arg(money(v.curValue), money(v.salePayoutFinal),
                                   money(v.totalDividend), money(v.completeCurValue));
        r.usedIn    = { cell(kBoth, kColComplete, false), footer(kRowDepot),
                        kMarketCompleteChart + QStringLiteral(" (Marktwert)") };
        rows.append(r);
    }
    {   // 12
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Komplette Entwicklung");
        r.hasMarket = true;  r.market = v.completeProfitLossMarket;
        r.hasDepot  = true;  r.depot  = v.completeProfitLoss;
        r.marketWay = QStringLiteral("Kpl. Marktwert − Kpl. Einzahlung");
        r.depotWay  = QStringLiteral("Kpl. Wert − Kpl. Einzahlung");
        r.marketFigures = minus(v.completeCurValueMarket, v.completePurchaseMarket,
                                v.completeProfitLossMarket);
        r.depotFigures  = minus(v.completeCurValue, v.completePurchase, v.completeProfitLoss);
        r.usedIn    = { cell(kBoth, kColCPerf, true),
                        footer(kRowPerf, QStringLiteral("Kpl. Wert − Kpl. Einzahlung")), kDepotChart };
        rows.append(r);
    }
    {   // 13
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Komplette Entwicklung %");
        r.hasMarket = true;  r.market = v.completeProfitPctMarket;
        r.hasDepot  = true;  r.depot  = v.completeProfitPct;
        r.percent   = true;
        r.marketWay = r.depotWay = QStringLiteral("Komplette Entwicklung / Kpl. Einzahlung");
        r.marketFigures = ratio(v.completeProfitLossMarket, v.completePurchaseMarket,
                                v.completeProfitPctMarket);
        r.depotFigures  = ratio(v.completeProfitLoss, v.completePurchase, v.completeProfitPct);
        r.usedIn    = { cell(kBoth, kColCPerf, false) + QStringLiteral(" und Pfeil davor") };
        rows.append(r);
    }
    {   // 14
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Beitrag Footer \"Aktueller Depotstand\"");
        r.hasMarket = true;  r.market = v.curValue;
        r.hasDepot  = true;  r.depot  = v.curValue;
        r.marketWay = r.depotWay = QStringLiteral("Kurswert");
        r.usedIn    = { footerCell(QStringLiteral("beide Footer"), kRowDepot, kColPurchase,
                                   QStringLiteral("(Summe)")) };
        rows.append(r);
    }
    return rows;
}

// ── priceEffect / chartDevelopment / shareTitle ───────────────────────────────

double CalculationBreakdown::priceEffect(const CalculationReportShare& s)
{
    if (s.chartExcluded || !s.chart.date.isValid())
        return 0.0;
    return ShareCalculator::roundAway(s.chart.volume * s.values.curPrice)
         - s.chart.holdingsValue;
}

double CalculationBreakdown::chartDevelopment(const PortfolioSharePoint& p)
{
    return ShareCalculator::roundAway(p.holdingsValue + p.realizedGain + p.dividends
                                      - p.costs - p.purchaseValueHeld);
}

double CalculationBreakdown::chartDevelopmentHeld(const PortfolioSharePoint& p)
{
    return ShareCalculator::roundAway(p.holdingsValue - p.purchaseValueHeldFinal);
}

QString CalculationBreakdown::shareTitle(const CalculationReportShare& s)
{
    return s.share.name().isEmpty() ? s.share.guid() : s.share.name();
}

// ── Transaktionen je Aktie ────────────────────────────────────────────────────
// Bis v1.30.0 direkt in CalculationReport::buildShareSection(); seit v1.30.1
// hier, damit der Tab "Depot- vs. Marktwert" dieselben Zahlen zeigen kann
// (Refactor 17.11.2026). Rechnungen und Summierreihenfolge sind unverändert
// übernommen — der Berichtstext muss Zeichen für Zeichen gleich bleiben.

QList<double> CalculationBreakdown::replayFifoSold(const QList<BuyObject>& buys,
                                                   const QList<SaleObject>& sales,
                                                   const QList<ShareSplitObject>& splits)
{
    // Arbeitskopien mit leerem "verkauft" — die Nachrechnung beginnt bei null,
    // unabhängig davon, was in der Datenbank steht.
    QList<BuyObject> work = buys;
    for (BuyObject& b : work)
        b.setVolumeSold(0.0);

    QList<int> buyOrder(work.size());
    std::iota(buyOrder.begin(), buyOrder.end(), 0);
    std::stable_sort(buyOrder.begin(), buyOrder.end(), [&work](int a, int b) {
        return work.at(a).date() < work.at(b).date();
    });

    QList<SaleObject> sortedSales = sales;
    std::stable_sort(sortedSales.begin(), sortedSales.end(),
                     [](const SaleObject& a, const SaleObject& b) { return a.date() < b.date(); });

    for (const SaleObject& sale : sortedSales) {
        const QString depot = sale.depotNumber().trimmed();

        QList<BuyObject> available;
        QList<int>       availableIndex;
        for (int idx : buyOrder) {
            const BuyObject& b = work.at(idx);
            if (b.date() > sale.date())
                continue;
            if (!depot.isEmpty() && b.depotNumber().trimmed() != depot)
                continue;
            if (b.volume() - b.volumeSold() <= 0.0)
                continue;
            available.append(b);
            availableIndex.append(idx);
        }

        const QList<FifoAllocationRow> rows =
            SaleFifoAllocator::allocate(sale.volume(), sale.date(), available, splits);

        for (const FifoAllocationRow& row : rows) {
            for (int i = 0; i < available.size(); ++i) {
                if (available.at(i).guid() == row.buyGuid) {
                    BuyObject& target = work[availableIndex.at(i)];
                    target.setVolumeSold(target.volumeSold() + row.volume);
                    break;
                }
            }
        }
    }

    QList<double> result;
    result.reserve(work.size());
    for (const BuyObject& b : work)
        result.append(b.volumeSold());
    return result;
}

CalculationBuyTable CalculationBreakdown::buyTable(const CalculationReportShare& s)
{
    CalculationBuyTable table;
    table.withSplits = !s.splits.isEmpty();

    const QList<double> fifoSold = replayFifoSold(s.buys, s.sales, s.splits);

    // Kosten je Kauf (Nessies Wunsch 23.10.2026): der dem Kauf zugeordnete
    // Kosteneintrag, Gebühren abzüglich Rabatt. Zuordnung über
    // BrokerageObject::buyGuid() oder BuyObject::brokerageGuid().
    const auto costsOf = [&s](const BuyObject& b) {
        double sum = 0.0;
        for (const BrokerageObject& k : s.brokerages) {
            if (k.buyGuid() == b.guid()
                || (!b.brokerageGuid().isEmpty() && k.guid() == b.brokerageGuid()))
                sum += k.brokerageReduction();
        }
        return sum;
    };

    table.rows.reserve(s.buys.size());
    for (int i = 0; i < s.buys.size(); ++i) {
        const BuyObject& b = s.buys.at(i);

        CalculationBuyRow r;
        r.date           = b.date();
        r.depotNumber    = b.depotNumber();
        r.volume         = b.volume();
        r.price          = b.price();
        r.value          = ShareCalculator::roundAway(b.volume() * b.price());
        r.costs          = costsOf(b);
        r.valueWithCosts = r.value + r.costs;
        r.soldStored     = b.volumeSold();
        r.soldFifo       = fifoSold.value(i);
        r.remainingFifo  = b.volume() - r.soldFifo;
        r.volumeToday    = ShareSplitAdjuster::adjustedVolume(b.volume(), s.splits, b.date());
        r.priceToday     = ShareSplitAdjuster::adjustedTransactionPrice(b.price(), s.splits, b.date());
        r.remainingFifoToday = ShareSplitAdjuster::adjustedVolume(r.remainingFifo, s.splits, b.date());
        table.rows.append(r);

        table.sumVolume          += r.volume;
        table.sumVolumeToday     += r.volumeToday;
        table.sumValue           += r.value;
        table.sumCosts           += r.costs;
        table.sumSoldStoredToday += ShareSplitAdjuster::adjustedVolume(r.soldStored, s.splits, b.date());
        table.sumSoldFifoToday   += ShareSplitAdjuster::adjustedVolume(r.soldFifo, s.splits, b.date());
    }
    table.sumValueWithCosts = table.sumValue + table.sumCosts;
    return table;
}

CalculationSaleTable CalculationBreakdown::saleTable(const CalculationReportShare& s)
{
    CalculationSaleTable table;
    table.rows.reserve(s.sales.size());
    for (const SaleObject& sale : s.sales) {
        CalculationSaleRow r;
        r.date        = sale.date();
        r.depotNumber = sale.depotNumber();
        r.volume      = sale.volume();
        r.price       = sale.salePrice();
        r.value       = ShareCalculator::roundAway(sale.volume() * sale.salePrice());
        r.fees        = sale.brokerage();
        r.reduction   = sale.reduction();
        r.taxes       = sale.taxSum();
        r.payout      = r.value - r.fees + r.reduction - r.taxes;
        table.rows.append(r);

        // Stückzahl in heutiger Skala — ohne Splits dieselbe Summe.
        table.sumVolumeToday += ShareSplitAdjuster::adjustedVolume(sale.volume(), s.splits, sale.date());
        table.sumValue       += r.value;
        table.sumFees        += r.fees;
        table.sumReduction   += r.reduction;
        table.sumTaxes       += r.taxes;
        table.sumPayout      += r.payout;
    }
    return table;
}

CalculationDividendTable CalculationBreakdown::dividendTable(const CalculationReportShare& s)
{
    CalculationDividendTable table;
    table.rows.reserve(s.dividends.size());
    for (const DividendObject& d : s.dividends) {
        CalculationDividendRow r;
        r.date     = d.date();
        r.volume   = d.volume();
        r.rate     = d.rate();
        // Satz je Stück in der Währung des Belegs — bei Fremdwährung z. B.
        // USD, nicht Euro (Bugfix 24.10.2026).
        r.currency = (d.enableForeignCurrency() && !d.currency().isEmpty())
                         ? d.currency() : QStringLiteral("€");
        r.gross           = d.dividendPayout();
        r.taxAtSource     = d.taxAtSource();
        r.capitalGainsTax = d.capitalGainsTax();
        r.solidarityTax   = d.solidarityTax();
        r.taxes           = d.taxSum();
        r.net             = d.dividendPayoutWithTaxes();
        table.rows.append(r);

        table.sumGross           += r.gross;
        table.sumTaxAtSource     += r.taxAtSource;
        table.sumCapitalGainsTax += r.capitalGainsTax;
        table.sumSolidarityTax   += r.solidarityTax;
        table.sumTaxes           += r.taxes;
        table.sumNet             += r.net;
    }
    return table;
}

CalculationBrokerageTable CalculationBreakdown::brokerageTable(const CalculationReportShare& s)
{
    CalculationBrokerageTable table;
    table.rows.reserve(s.brokerages.size());
    for (const BrokerageObject& b : s.brokerages) {
        CalculationBrokerageRow r;
        r.date       = b.date();
        r.assignment = !b.buyGuid().isEmpty()  ? CalculationBrokerageAssignment::Buy
                     : !b.saleGuid().isEmpty() ? CalculationBrokerageAssignment::Sale
                                               : CalculationBrokerageAssignment::Standalone;
        r.provision  = b.provision();
        r.brokerFee  = b.brokerFee();
        r.traderFee  = b.traderFee();
        r.gross      = b.brokerage();
        r.reduction  = b.reduction();
        r.net        = b.brokerageReduction();
        table.rows.append(r);

        table.sumProvision += r.provision;
        table.sumBrokerFee += r.brokerFee;
        table.sumTraderFee += r.traderFee;
        table.sumGross     += r.gross;
        table.sumReduction += r.reduction;
        table.sumNet       += r.net;
    }
    return table;
}

CalculationStockSummary CalculationBreakdown::stockSummary(const CalculationReportShare& s)
{
    const CalculationBuyTable  buys  = buyTable(s);
    const CalculationSaleTable sales = saleTable(s);

    CalculationStockSummary summary;
    summary.bought = buys.sumVolumeToday;
    summary.sold   = sales.sumVolumeToday;
    for (const CalculationBuyRow& r : buys.rows)
        summary.fifo += r.remainingFifoToday;
    summary.computed = summary.bought - summary.sold;
    summary.table    = s.values.volume;
    return summary;
}

// ── check ─────────────────────────────────────────────────────────────────────

CalculationCheck CalculationBreakdown::check(const QString& subject, const QString& label,
                                             double tableValue, double chartValue, bool isVolume,
                                             bool hintOnly, double priceExplained,
                                             double excludedExplained)
{
    // Logik und Texte unverändert aus dem Bericht v1.27.0 (dort bis
    // 27.10.2026 als compare()).
    CalculationCheck c;
    c.label      = label;
    c.tableValue = tableValue;
    c.chartValue = chartValue;
    c.diff       = tableValue - chartValue;
    c.isVolume   = isVolume;

    // hintOnly führt nur der Kursvergleich (Tabelle / Chart, siehe
    // shareChecks()); er läuft über die Stückzahl-Formatierung, braucht aber
    // die Kurs-Toleranz — Kurse haben vier Nachkommastellen, Stückzahlen
    // seit 25.12.2026 fünf.
    const double tolerance   = !isVolume ? CalculationReport::kMoneyTolerance
                             : hintOnly  ? CalculationReport::kPriceTolerance
                                         : CalculationReport::kVolumeTolerance;
    const bool   hasPrice    = std::abs(priceExplained)    >= tolerance;
    const bool   hasExcluded = std::abs(excludedExplained) >= tolerance;
    const double explained   = (hasPrice ? priceExplained : 0.0)
                             + (hasExcluded ? excludedExplained : 0.0);
    const bool   ok          = std::abs(c.diff) < tolerance;
    const bool   byKnown     = !ok && (hasPrice || hasExcluded)
                               && std::abs(c.diff - explained) < tolerance;
    const auto   fmt         = [isVolume](double v) { return isVolume ? volume(v) : money(v); };

    QString reason;
    if (hasPrice && hasExcluded)
        reason = QStringLiteral("durch Kurs und Aktien o. Kursdaten erklärt");
    else if (hasExcluded)
        reason = QStringLiteral("durch Aktien o. Kursdaten erklärt");
    else
        reason = QStringLiteral("durch Kurs erklärt");

    if (ok) {
        c.result     = CalculationCheckResult::Ok;
        c.resultText = QStringLiteral("ok");
        return c;
    }
    if (byKnown) {
        c.result     = CalculationCheckResult::Explained;
        c.resultText = reason;
    } else if (hintOnly) {
        c.result     = CalculationCheckResult::Hint;
        c.resultText = QStringLiteral("Hinweis");
    } else {
        c.result     = CalculationCheckResult::Deviation;
        c.resultText = QStringLiteral("ABWEICHUNG");
    }

    QString prefix;
    if (byKnown)
        prefix = QStringLiteral("(Hinweis, %1) ").arg(reason);
    else if (hintOnly)
        prefix = QStringLiteral("(Hinweis) ");

    QString line = QStringLiteral("%1%2: %3 — Tabelle %4, Chart %5, Differenz %6")
                       .arg(prefix, subject, label, fmt(tableValue), fmt(chartValue), fmt(c.diff));
    if (!byKnown && !hintOnly && (hasPrice || hasExcluded)) {
        if (hasPrice)
            line += QStringLiteral(", davon durch Kurs %1").arg(fmt(priceExplained));
        if (hasExcluded)
            line += QStringLiteral(", durch Aktien ohne Kursdaten %1").arg(fmt(excludedExplained));
        line += QStringLiteral(", Rest %1").arg(fmt(c.diff - explained));
    }
    c.finding = line;
    return c;
}

// ── shareChecks / shareFindings ───────────────────────────────────────────────

QList<CalculationCheck> CalculationBreakdown::shareChecks(const CalculationReportShare& s)
{
    if (s.chartExcluded || !s.chart.date.isValid())
        return {};

    const ShareValues&         v       = s.values;
    const PortfolioSharePoint& c       = s.chart;
    const QString              name    = shareTitle(s);
    const double               byPrice = priceEffect(s);

    // Ohne Bestand geht der Kurs in keinen Wert ein (Kurswert und Marktwert
    // 0, die Komplette Entwicklung hängt nur an Transaktionen). Ein
    // Kursunterschied ist dann ohne Folgen und wird nicht gemeldet —
    // Nessies Entscheidung vom 31.10.2026 (Punkt A). Die übrigen Zeilen
    // prüfen weiter.
    const auto tol = CalculationReport::kVolumeTolerance;
    CalculationCheck priceCheck;
    if (std::abs(v.volume) < tol && std::abs(c.volume) < tol) {
        priceCheck.label      = QStringLiteral("Kurs (Tabelle / Chart)");
        priceCheck.tableValue = v.curPrice;
        priceCheck.chartValue = c.price;
        priceCheck.diff       = v.curPrice - c.price;
        priceCheck.isVolume   = true;
        priceCheck.result     = CalculationCheckResult::Ok;
        priceCheck.resultText = QStringLiteral("ohne Bestand");
    } else {
        priceCheck = check(name, QStringLiteral("Kurs (Tabelle / Chart)"),
                           v.curPrice, c.price, true, /*hintOnly*/ true);
    }

    return {
        check(name, QStringLiteral("Bestand (Stück)"), v.volume, c.volume, true),
        priceCheck,
        check(name, QStringLiteral("Kaufwert gehalten (ohne Gebühren)"),
              v.purchaseValue, c.purchaseValueHeld, false),
        check(name, QStringLiteral("Marktwert / Marktwert-Chart"),
              v.curValue, c.marketValue, false, false, byPrice),
        check(name, QStringLiteral("Kompl. Entwicklung Depotwert / Depot-Chart"),
              v.completeProfitLoss, chartDevelopment(c), false, false, byPrice),
        // Zweite Linien beider Charts (ergänzt 01.11.2026).
        check(name, QStringLiteral("Akt. Entwicklung Depotwert / Depot-Chart im Depot"),
              v.profitLossFinal, chartDevelopmentHeld(c), false, false, byPrice),
        check(name, QStringLiteral("Kpl. Marktwert / Marktwert-Chart komplett"),
              v.completeCurValueMarket, c.marketValueComplete, false, false, byPrice)
    };
}

namespace {

void addFinding(CalculationFindings& findings, const CalculationCheck& c)
{
    switch (c.result) {
    case CalculationCheckResult::Ok:
        break;
    case CalculationCheckResult::Deviation:
        findings.deviations << c.finding;
        break;
    case CalculationCheckResult::Explained:
    case CalculationCheckResult::Hint:
        findings.hints << c.finding;
        break;
    }
}

} // namespace

CalculationFindings CalculationBreakdown::shareFindings(const CalculationReportShare& s)
{
    CalculationFindings findings;
    // Ersatzkurse statt Ausschluss (31.10.2026): bleibt als Hinweis sichtbar
    // (Nessies Entscheidung), die Abgleiche laufen danach normal weiter.
    if (s.substitutePrices) {
        findings.hints << QStringLiteral("%1: keine Tageswerte, in den Charts mit Kauf- und "
                                         "Verkaufskursen bewertet (Ersatzkurse)").arg(shareTitle(s));
    }
    if (s.chartExcluded) {
        findings.deviations << QStringLiteral("%1: keine Tageswerte, fehlt in beiden Charts")
                                   .arg(shareTitle(s));
        return findings;
    }
    for (const CalculationCheck& c : shareChecks(s))
        addFinding(findings, c);
    return findings;
}

// ── footerTotals / footerRows ─────────────────────────────────────────────────

CalculationFooterTotals CalculationBreakdown::footerTotals(const QList<CalculationReportShare>& shares)
{
    QList<ShareValues> values;
    values.reserve(shares.size());
    for (const CalculationReportShare& s : shares)
        values.append(s.values);

    // Exakt die Aufrufe aus MainWindow::updatePortfolioFooters().
    CalculationFooterTotals t;
    ShareCalculator::portfolioTotalsMarket(values, t.marketPurchase, t.marketCurValue,
                                           t.marketProfit, t.marketProfitPct);
    ShareCalculator::portfolioCompleteTotalsMarket(values, t.marketCompletePurchase,
                                                   t.marketCompleteValue, t.marketCompleteProfit,
                                                   t.marketCompleteProfitPct);
    double brokDividend = 0.0;
    ShareCalculator::portfolioTotalsFinal(values, brokDividend, t.depotPurchase, t.depotCurValue,
                                          t.depotProfit, t.depotProfitPct,
                                          t.depotCompletePurchase, t.depotCompleteValue,
                                          t.depotCompleteProfit, t.depotCompleteProfitPct);
    for (const ShareValues& v : values) {
        t.depotBrokerage += v.totalBrokerage;
        t.depotDividend  += v.totalDividend;
    }
    return t;
}

QList<CalculationBreakdownRow> CalculationBreakdown::footerRows(const CalculationFooterTotals& t)
{
    QList<CalculationBreakdownRow> rows;

    const auto both = [](const QString& row, const QString& column, const QString& suffix = QString()) {
        return QStringList{ footerCell(QStringLiteral("beide Footer"), row, column, suffix) };
    };

    {   // 1
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Einzahlung (gesamt)");
        r.hasMarket = true;  r.market = t.marketPurchase;
        r.hasDepot  = true;  r.depot  = t.depotPurchase;
        r.marketWay = r.depotWay = QStringLiteral("Σ Einzahlung (gehaltene Stücke) aller Aktien");
        r.usedIn    = both(kRowPurchase, kColPurchase);
        rows.append(r);
    }
    {   // 2
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Kosten (ges.)");
        r.hasDepot  = true;  r.depot = t.depotBrokerage;
        r.marketWay = QStringLiteral("nicht enthalten");
        r.depotWay  = QStringLiteral("Σ Kosten gesamt aller Aktien");
        r.usedIn    = { footerCell(QStringLiteral("Footer Depotwert"), kRowPerf, kColBrokDiv,
                                   QStringLiteral("oben")) };
        rows.append(r);
    }
    {   // 3
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Dividenden (ges.)");
        r.hasDepot  = true;  r.depot = t.depotDividend;
        r.marketWay = QStringLiteral("nicht enthalten");
        r.depotWay  = QStringLiteral("Σ Dividenden netto aller Aktien");
        r.usedIn    = { footerCell(QStringLiteral("Footer Depotwert"), kRowPerf, kColBrokDiv,
                                   QStringLiteral("unten")) };
        rows.append(r);
    }
    {   // 4
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Entwicklung (gesamt)");
        r.hasMarket = true;  r.market = t.marketProfit;
        r.hasDepot  = true;  r.depot  = t.depotProfit;
        r.marketWay = QStringLiteral("Σ Aktuelle Entwicklung aller Aktien");
        r.depotWay  = QStringLiteral("Aktueller Depotstand − Einzahlung (gesamt)");
        r.depotFigures = minus(t.depotCurValue, t.depotPurchase, t.depotProfit);
        r.usedIn    = both(kRowPerf, kColPerf, QStringLiteral("oben"));
        r.usedIn << kDepotHeldChart + QStringLiteral(" (Depotwert)");
        rows.append(r);
    }
    {   // 5
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Entwicklung (gesamt) %");
        r.hasMarket = true;  r.market = t.marketProfitPct;
        r.hasDepot  = true;  r.depot  = t.depotProfitPct;
        r.percent   = true;
        r.marketWay = r.depotWay = QStringLiteral("Entwicklung (gesamt) / Einzahlung (gesamt)");
        r.marketFigures = ratio(t.marketProfit, t.marketPurchase, t.marketProfitPct);
        r.depotFigures  = ratio(t.depotProfit, t.depotPurchase, t.depotProfitPct);
        r.usedIn    = both(kRowPerf, kColPerf, QStringLiteral("unten"));
        rows.append(r);
    }
    {   // 6
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Aktueller Depotstand");
        r.hasMarket = true;  r.market = t.marketCurValue;
        r.hasDepot  = true;  r.depot  = t.depotCurValue;
        r.marketWay = r.depotWay = QStringLiteral("Σ Kurswert gehaltener Stücke aller Aktien");
        r.usedIn    = both(kRowDepot, kColPurchase);
        r.usedIn << kMarketChart;
        rows.append(r);
    }
    {   // 7
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Kpl. Einzahlung");
        r.hasMarket = true;  r.market = t.marketCompletePurchase;
        r.hasDepot  = true;  r.depot  = t.depotCompletePurchase;
        r.marketWay = r.depotWay = QStringLiteral("Σ Kpl. Einzahlung aller Aktien");
        r.usedIn    = both(kRowPurchase, kColComplete);
        rows.append(r);
    }
    {   // 8
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Kpl. Marktwert / Kpl. Wert");
        r.hasMarket = true;  r.market = t.marketCompleteValue;
        r.hasDepot  = true;  r.depot  = t.depotCompleteValue;
        r.marketWay = QStringLiteral("Σ Kpl. Marktwert aller Aktien");
        r.depotWay  = QStringLiteral("Σ Kpl. Wert aller Aktien");
        r.usedIn    = both(kRowDepot, kColComplete);
        r.usedIn << kMarketCompleteChart + QStringLiteral(" (Marktwert)");
        rows.append(r);
    }
    {   // 9
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Komplette Entwicklung");
        r.hasMarket = true;  r.market = t.marketCompleteProfit;
        r.hasDepot  = true;  r.depot  = t.depotCompleteProfit;
        r.marketWay = QStringLiteral("Kpl. Marktwert − Kpl. Einzahlung");
        r.depotWay  = QStringLiteral("Kpl. Wert − Kpl. Einzahlung");
        r.marketFigures = minus(t.marketCompleteValue, t.marketCompletePurchase,
                                t.marketCompleteProfit);
        r.depotFigures  = minus(t.depotCompleteValue, t.depotCompletePurchase,
                                t.depotCompleteProfit);
        r.usedIn    = both(kRowPerf, kColCPerf, QStringLiteral("oben"));
        r.usedIn << kDepotChart;
        rows.append(r);
    }
    {   // 10
        CalculationBreakdownRow r;
        r.label     = QStringLiteral("Komplette Entwicklung %");
        r.hasMarket = true;  r.market = t.marketCompleteProfitPct;
        r.hasDepot  = true;  r.depot  = t.depotCompleteProfitPct;
        r.percent   = true;
        r.marketWay = r.depotWay = QStringLiteral("Komplette Entwicklung / Kpl. Einzahlung");
        r.marketFigures = ratio(t.marketCompleteProfit, t.marketCompletePurchase,
                                t.marketCompleteProfitPct);
        r.depotFigures  = ratio(t.depotCompleteProfit, t.depotCompletePurchase,
                                t.depotCompleteProfitPct);
        r.usedIn    = both(kRowPerf, kColCPerf, QStringLiteral("unten und Pfeil davor"));
        rows.append(r);
    }
    return rows;
}

// ── totalChecks / findings ────────────────────────────────────────────────────

CalculationTotalChecks CalculationBreakdown::totalChecks(const CalculationReportInput& input,
                                                         const CalculationFooterTotals& t)
{
    CalculationTotalChecks result;
    for (const CalculationReportShare& s : input.shares) {
        result.byPrice += priceEffect(s);
        // Aktien ohne Kursdaten zählen im Footer, fehlen aber im Chart
        // (Nessies Nebenbefund 26.10.2026) — ihr Footer-Beitrag gilt wie der
        // Kursunterschied als Erklärung. Seit v1.29.0 nur noch Aktien ohne
        // Tageswerte UND ohne Transaktionen (sonst Ersatzkurse).
        if (s.chartExcluded) {
            result.excludedCurValue       += s.values.curValue;
            result.excludedProfit         += s.values.completeProfitLoss;
            result.excludedHeldProfit     += s.values.profitLossFinal;
            result.excludedCompleteMarket += s.values.completeCurValueMarket;
        }
    }

    const PortfolioSeriesPoint& ct = input.chartTotal;
    if (!ct.date.isValid())
        return result;

    const QString total = QStringLiteral("GESAMT");
    result.checks = {
        check(total, QStringLiteral("Marktwert: Footer \"Aktueller Depotstand\""),
              t.marketCurValue, ct.marketValue, false, false, result.byPrice,
              result.excludedCurValue),
        check(total, QStringLiteral("Depotwert: Footer \"Komplette Entwicklung\""),
              t.depotCompleteProfit, ct.development, false, false, result.byPrice,
              result.excludedProfit),
        check(total, QStringLiteral("Depotwert: Footer \"Aktueller Depotstand\""),
              t.depotCurValue, ct.holdingsValue, false, false, result.byPrice,
              result.excludedCurValue),
        // Zweite Linien beider Charts (ergänzt 01.11.2026).
        check(total, QStringLiteral("Depotwert: Footer \"Entwicklung (gesamt)\""),
              t.depotProfit, ct.developmentHeld, false, false, result.byPrice,
              result.excludedHeldProfit),
        check(total, QStringLiteral("Marktwert: Footer \"Kpl. Marktwert\""),
              t.marketCompleteValue, ct.marketValueComplete, false, false, result.byPrice,
              result.excludedCompleteMarket)
    };
    return result;
}

CalculationFindings CalculationBreakdown::findings(const CalculationReportInput& input)
{
    CalculationFindings all;
    for (const CalculationReportShare& s : input.shares) {
        const CalculationFindings f = shareFindings(s);
        all.deviations << f.deviations;
        all.hints      << f.hints;
    }
    const CalculationTotalChecks totals = totalChecks(input, footerTotals(input.shares));
    for (const CalculationCheck& c : totals.checks)
        addFinding(all, c);
    return all;
}
