// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "PresenterShareDetails.h"
#include "../../utils/BrokerageAssignment.h"
#include "../../utils/ValueFormatter.h"

#include <QLocale>
#include <QDateTime>
#include <cmath>

namespace {

// Die drei Helfer hier haengen nur noch die EINHEIT an; die Formatierung
// selbst kommt seit 09.09.2026 aus ValueFormatter. Der QLocale-Parameter
// bleibt in der Signatur, damit die rund dreissig Aufrufstellen unveraendert
// bleiben — er wird nicht mehr gebraucht, weil ValueFormatter ueber die
// Standard-Locale formatiert (dieselbe, die hier hereingereicht wurde).
// Siehe ARCHITECTURE.md, "formatMoney/formatVolume lagen je View doppelt
// vor".

QString formatMoney(const QLocale& /*locale*/, double value)
{
    return ValueFormatter::formatMoney(value) + QStringLiteral(" €");
}

/**
 * @brief Kurs je Aktie, vier Nachkommastellen (05.09.2026).
 *
 * Die Boxen dieser Form sind als Gleichungen aufgebaut (Anteile mal Kurs
 * ergibt Bestandswert). Mit zwei Stellen ging die Zeile bei krummen Kursen
 * sichtbar nicht auf — derselbe Fehler wie im Details-Dialog des
 * Verkaufsformulars, siehe ARCHITECTURE.md.
 */
QString formatPrice(const QLocale& /*locale*/, double value)
{
    return ValueFormatter::formatPrice(value) + QStringLiteral(" €");
}

QString formatVolume(const QLocale& /*locale*/, double value)
{
    // Vier Nachkommastellen wie ueberall sonst im Projekt (05.09.2026).
    // Hier standen zwei — bei einem Fondsbestand von 168,50796 Anteilen war
    // damit auch der zweite Faktor der Gleichung gerundet dargestellt. Genau
    // diese Abweichung war der Anlass, die Formatierer zusammenzuziehen: sie
    // konnte nur entstehen, weil jede Form ihre eigene Kopie hatte.
    return ValueFormatter::formatVolume(value) + QStringLiteral(" stk.");
}

QString formatPercent(const QLocale& /*locale*/, double value)
{
    return ValueFormatter::formatPercent(value) + QStringLiteral(" %");
}

/**
 * @brief Formats an ISO 8601 datetime string (as stored in ShareObject::
 * lastInternetUpdate()/lastPriceUpdate(), e.g. "2026-07-11T00:45:00") using
 * the app's configured locale — same QLocale::ShortFormat convention as
 * BuyObject::dateAsStr()/SaleObject::dateAsStr()/etc. elsewhere in the
 * project, so the display adapts to the configured Länderschema instead of
 * showing the raw ISO string verbatim (bug found 11.07.2026 — ShareObject's
 * two update-timestamp getters return the stored string unformatted, unlike
 * the transaction objects' date getters).
 *
 * Falls back to the raw string if it doesn't parse as ISO 8601, so a
 * malformed value is still visible (and debuggable) rather than silently
 * disappearing.
 */
QString formatDateTime(const QLocale& locale, const QString& isoDateTime)
{
    if (isoDateTime.isEmpty())
        return QString();

    const QDateTime dt = QDateTime::fromString(isoDateTime, Qt::ISODate);
    if (!dt.isValid())
        return isoDateTime;

    return locale.toString(dt, QLocale::ShortFormat);
}

/**
 * @brief Round-half-away-from-zero, duplicated from ShareCalculator::roundAway()
 * on purpose: several presenter-side arithmetic rows (Vortag-Box "Gewinn /
 * Verlust", Aktuelle-Box "Summe" in Depotwert mode, Gesamt-Box "Summe"/
 * "Gewinn / Verlust (gesamt)" in Marktwert mode) round values that are
 * computed here rather than in ShareCalculator — pulling in ShareCalculator.cpp
 * for just this one static utility would drag BuyRepository/SaleRepository/
 * DividendRepository/BrokerageRepository (and therefore Qt6::Sql) into
 * tst_sharedetailsform, defeating its deliberately DB-free design (see
 * ARCHITECTURE.md, "ShareDetailsForm-Details"). Keep in sync with
 * ShareCalculator::roundAway() if that ever changes.
 */
double roundAway(double value, int digits = 2)
{
    const double factor = std::pow(10.0, digits);
    const double scaled = value * factor;
    const double sign   = (scaled < 0.0) ? -1.0 : 1.0;
    return sign * std::floor(std::abs(scaled) + 0.5 + 1e-9) / factor;
}

} // namespace

// ── Constructor ─────────────────────────────────────────────────────────────

PresenterShareDetails::PresenterShareDetails(IViewShareDetails& view,
                                              IModelShareDetails& model,
                                              QString shareGuid,
                                              bool marketValueMode)
    : m_view(view)
    , m_model(model)
    , m_shareGuid(std::move(shareGuid))
    , m_marketValueMode(marketValueMode)
{
}

// ── loadAndDisplay ────────────────────────────────────────────────────────────

bool PresenterShareDetails::loadAndDisplay()
{
    const ShareObject share = m_model.loadShare(m_shareGuid);

    // Explicit error detection over silent workarounds: a missing share is
    // reported and the dialog is closed, rather than silently rendering an
    // empty/half-populated view.
    if (!share.isValid()) {
        m_view.showError(tr("Die Aktie wurde nicht gefunden."));
        m_view.closeDialog();
        return false;
    }

    buildHeader(share);
    buildUpdateWarning(share);

    const ShareValues v = m_model.computeShareValues(m_shareGuid, share.curPrice(), share.prevDayPrice());

    m_view.populateGesamtBox(buildGesamtBox(v));
    m_view.populateVortagBox(buildVortagBox(v));
    m_view.populateAktuelleBox(buildAktuelleBox(v));

    // Gewinne/Verluste-Tab existiert in der View seit 14.07.2026 in beiden
    // Modi (siehe ViewShareDetails::setupUi()) und wird daher immer befüllt —
    // im Marktwert-Modus mit brokeragefreien Werten (siehe ViewShareDetails::
    // populateGewinneVerluste()). Dividenden- und Kosten-Tab existieren
    // weiterhin nur im Depotwert-Modus.
    populateGewinneVerluste();
    // Käufe-Tab seit v1.32.0 (19.11.2026) in beiden Modi, nach
    // Gewinne/Verluste; im Marktwert-Modus ohne Gebühren (siehe
    // ViewShareDetails::populateKaeufe()).
    populateKaeufe();
    if (!m_marketValueMode) {
        populateDividenden();
        populateKosten();
    }

    return true;
}

// ── buildHeader ───────────────────────────────────────────────────────────────

void PresenterShareDetails::buildHeader(const ShareObject& share)
{
    m_view.setHeaderName(share.name());

    const QLocale locale;

    const QString updateText = share.lastInternetUpdate().isEmpty()
        ? tr("noch nicht aktualisiert")
        : formatDateTime(locale, share.lastInternetUpdate());

    m_view.setStatusLine(
        tr("Letzte Internet-Aktualisierung: %1 / Typ: %2")
            .arg(updateText, shareTypeToString(share.shareType())));

    // "Letzte Website-Aktualisierung" = Zeitpunkt der letzten Marktwert-/
    // Kurs-Aktualisierung, von Nessie bestätigt (10.07.2026) — mapped auf
    // ShareObject::lastPriceUpdate(), getrennt von lastInternetUpdate() oben.
    const QString websiteUpdateText = share.lastPriceUpdate().isEmpty()
        ? tr("noch nicht aktualisiert")
        : formatDateTime(locale, share.lastPriceUpdate());

    m_view.setWebsiteUpdateLine(tr("Letzte Website- Aktualisierung: %1").arg(websiteUpdateText));

    m_view.setBoxesTabTitle(m_marketValueMode
        ? tr("Komplette Marktbewertung")
        : tr("Komplette Depotbewertung"));
}

// ── buildUpdateWarning ─────────────────────────────────────────────────────────

void PresenterShareDetails::buildUpdateWarning(const ShareObject& share)
{
    // Wird — wie in der C#-Referenz (ShareDetailsForm_Shown()) — nur einmal
    // beim Öffnen des Dialogs ausgewertet, nicht bei jeder Chart-Zeitraum-
    // Änderung: die Meldung bewertet die tatsächliche Datenaktualität, nicht
    // den gerade im Chart angezeigten Ausschnitt.
    const QDate latestDate = m_model.latestDailyValueDate(m_shareGuid);
    const bool  warn = needsUpdateWarning(share.updateType(), latestDate, QDate::currentDate());

    m_view.setUpdateWarning(warn
        ? tr("Aktie sollte aktualisiert werden! Daten sind evtl. nicht auf dem aktuellen Stand.")
        : QString());
}

// ── buildGesamtBox ────────────────────────────────────────────────────────────

CalculationRows PresenterShareDetails::buildGesamtBox(const ShareValues& v) const
{
    const QLocale locale;

    // Label "Alle Einzahlungen:" (statt "Verkaufte Einzahlungen:" wie im
    // C#-Original) — der zugrundeliegende Wert (completePurchase/
    // completePurchaseMarket) ist die Summe ALLER Käufe (verkauft + noch
    // gehalten), bestätigt gegen ShareObjectFinalValue.cs:
    // "BuyValueBrokerageReduction => AllBuyEntries.BuyValueBrokerageReductionTotal"
    // — AllBuyEntries wird bei JEDEM Kauf befüllt (AddBuy()), unabhängig vom
    // Verkaufsstatus. Das C#-Label war irreführend benannt; von Nessie
    // bestätigt (10.07.2026, zunächst "Alle Käufe:", dann final auf
    // "Alle Einzahlungen:" korrigiert — passt besser zur ersten Zeile der Box,
    // "= Einzahlungen:").

    if (m_marketValueMode) {
        // "Rein Kurs" (Nessies Rechenregel vom 25.10.2026): Kurswert plus
        // Verkäufe brutto (Stück x Verkaufskurs, ohne Kosten und Steuern)
        // gegen alle Käufe ohne Kosten. Seit dem Bugfix liefert
        // ShareCalculator genau diese Werte in completeCurValueMarket/
        // completeProfitLossMarket/completeProfitPctMarket — Box, Tabelle und
        // Footer zeigen damit denselben Betrag.
        const QColor plColor = performanceColor(v.completeProfitLossMarket);

        CalculationRows rows;
        rows << CalculationRow{ QString(), tr("Anteile:"), formatVolume(locale, v.volume), QColor(), false }
             << CalculationRow{ QStringLiteral("×"), tr("Aktueller Kurswert:"), formatPrice(locale, v.curPrice), QColor(), false }
             << CalculationRow{ QStringLiteral("="), tr("Aktueller Bestandswert:"), formatMoney(locale, v.curValue), QColor(), true }
             << disabledRow(QStringLiteral("+"), tr("Dividenden:"))
             << CalculationRow{ QStringLiteral("+"), tr("Verkäufe:"), formatMoney(locale, v.salePayoutMarket), QColor(), false }
             << CalculationRow{ QStringLiteral("="), tr("Summe:"), formatMoney(locale, v.completeCurValueMarket), QColor(), true }
             << CalculationRow{ QStringLiteral("−"), tr("Alle Einzahlungen:"), formatMoney(locale, v.completePurchaseMarket), QColor(), false }
             << CalculationRow{ QStringLiteral("="), tr("Gewinn / Verlust (gesamt):"), formatMoney(locale, v.completeProfitLossMarket), plColor, true }
             << CalculationRow{ QString(), tr("Entwicklung:"), formatPercent(locale, v.completeProfitPctMarket), plColor, false };
        return rows;
    }

    // Depotwert mode — unchanged, uses existing ShareValues fields directly.
    const QColor plColor = performanceColor(v.completeProfitLoss);

    CalculationRows rows;
    rows << CalculationRow{ QString(), tr("Anteile:"), formatVolume(locale, v.volume), QColor(), false }
         << CalculationRow{ QStringLiteral("×"), tr("Aktueller Kurswert:"), formatPrice(locale, v.curPrice), QColor(), false }
         << CalculationRow{ QStringLiteral("="), tr("Aktueller Bestandswert:"), formatMoney(locale, v.curValue), QColor(), true }
         << CalculationRow{ QStringLiteral("+"), tr("Dividenden:"), formatMoney(locale, v.totalDividend), QColor(), false }
         << CalculationRow{ QStringLiteral("+"), tr("Verkäufe:"), formatMoney(locale, v.salePayoutFinal), QColor(), false }
         << CalculationRow{ QStringLiteral("="), tr("Summe:"), formatMoney(locale, v.completeCurValue), QColor(), true }
         << CalculationRow{ QStringLiteral("−"), tr("Alle Einzahlungen:"), formatMoney(locale, v.completePurchase), QColor(), false }
         << CalculationRow{ QStringLiteral("="), tr("Gewinn / Verlust (gesamt):"), formatMoney(locale, v.completeProfitLoss), plColor, true }
         << CalculationRow{ QString(), tr("Entwicklung:"), formatPercent(locale, v.completeProfitPct), plColor, false };

    return rows;
}

// ── buildVortagBox ────────────────────────────────────────────────────────────

CalculationRows PresenterShareDetails::buildVortagBox(const ShareValues& v) const
{
    const QLocale locale;
    const QColor  diffColor = performanceColor(v.prevDayDiff);

    // Simple arithmetic over already-computed fields (volume, prevDayDiff) —
    // no repository access involved, so kept here rather than in ShareCalculator.
    const double prevDayProfitLoss = roundAway(v.volume * v.prevDayDiff);

    CalculationRows rows;
    rows << CalculationRow{ QString(), tr("Aktueller Kurswert:"), formatPrice(locale, v.curPrice), QColor(), false }
         << CalculationRow{ QStringLiteral("−"), tr("Vortages-Kurswert:"), formatPrice(locale, v.prevDayPrice), QColor(), false }
         << CalculationRow{ QStringLiteral("="), tr("Kurswert-Entw.:"), formatPrice(locale, v.prevDayDiff), diffColor, true }
         << CalculationRow{ QString(), tr("Entwicklung:"), formatPercent(locale, v.prevDayPct), diffColor, false }
         << CalculationRow{ QString(), tr("Anteile:"), formatVolume(locale, v.volume), QColor(), false }
         << CalculationRow{ QStringLiteral("×"), tr("Kurswert-Entw.:"), formatPrice(locale, v.prevDayDiff), QColor(), false }
         << CalculationRow{ QStringLiteral("="), tr("Gewinn / Verlust:"), formatMoney(locale, prevDayProfitLoss), diffColor, true };

    return rows;
}

// ── buildAktuelleBox ──────────────────────────────────────────────────────────

CalculationRows PresenterShareDetails::buildAktuelleBox(const ShareValues& v) const
{
    const QLocale locale;

    // Entscheidung 3 (Bugfix 25.10.2026, beide Modi): die Box zeigt nur den
    // Bestand — Bestandswert gegen die Einzahlung der noch gehaltenen Stücke.
    // Realisierte Gewinne und Dividenden gehören ausschließlich in die
    // Gesamt-Box; bis 25.10.2026 wurden sie hier addiert, so dass eine
    // vollständig verkaufte Aktie einen "aktuellen" Wert ungleich 0 hatte.
    // Die Werte sind exakt die der Tabellenspalten "Einzahlung" und
    // "Aktuelle Entwicklung" (purchaseValue/profitLoss bzw. *Final).
    const double purchase   = m_marketValueMode ? v.purchaseValue : v.purchaseValueFinal;
    const double profitLoss = m_marketValueMode ? v.profitLoss    : v.profitLossFinal;
    const double profitPct  = m_marketValueMode ? v.profitLossPct : v.profitLossPctFinal;
    const QColor plColor    = performanceColor(profitLoss);

    CalculationRows rows;
    rows << CalculationRow{ QString(), tr("Anteile:"), formatVolume(locale, v.volume), QColor(), false }
         << CalculationRow{ QStringLiteral("×"), tr("Aktueller Kurswert:"), formatPrice(locale, v.curPrice), QColor(), false }
         << CalculationRow{ QStringLiteral("="), tr("Aktueller Bestandswert:"), formatMoney(locale, v.curValue), QColor(), true }
         << CalculationRow{ QStringLiteral("−"), tr("Einzahlungen (Bestand):"), formatMoney(locale, purchase), QColor(), false }
         << CalculationRow{ QStringLiteral("="), tr("Gewinn / Verlust (aktuell):"), formatMoney(locale, profitLoss), plColor, true }
         << CalculationRow{ QString(), tr("Entwicklung:"), formatPercent(locale, profitPct), plColor, false };

    return rows;
}

// ── disabledRow ───────────────────────────────────────────────────────────────

CalculationRow PresenterShareDetails::disabledRow(const QString& operatorSymbol, const QString& label)
{
    // Marktwert mode has no dividend figures at all (dividends are a
    // Depotwert-only concept) — shown as a greyed-out "-" placeholder,
    // matching the disabled label in the C# reference screenshot.
    return CalculationRow{ operatorSymbol, label, QStringLiteral("-"), QColor(Qt::gray), false };
}

// ── previousBusinessDay ────────────────────────────────────────────────────────

QDate PresenterShareDetails::previousBusinessDay(const QDate& from)
{
    QDate d = from.addDays(-1);
    while (d.dayOfWeek() == Qt::Saturday || d.dayOfWeek() == Qt::Sunday)
        d = d.addDays(-1);
    return d;
}

// ── needsUpdateWarning ─────────────────────────────────────────────────────────

bool PresenterShareDetails::needsUpdateWarning(ShareUpdateType updateType,
                                               const QDate& latestDataDate,
                                               const QDate& today)
{
    // Bewusste Einstellung, kein Datenproblem — es werden für diese Aktie
    // ohnehin keine Tageswerte abgerufen, also auch kein Warnhinweis, egal
    // wie alt (oder nicht vorhanden) die Tageswerte sind.
    if (updateType == ShareUpdateType::MarketPrice || updateType == ShareUpdateType::None)
        return false;

    if (!latestDataDate.isValid())
        return true;

    return latestDataDate < previousBusinessDay(today);
}

// ── shareTypeToString ─────────────────────────────────────────────────────────

QString PresenterShareDetails::shareTypeToString(ShareType type)
{
    switch (type) {
    case ShareType::Share: return tr("Aktie");
    case ShareType::Fond:  return tr("Fonds");
    case ShareType::Etf:   return tr("ETF");
    default:                return tr("Unbekannt");
    }
}

// ── performanceColor ──────────────────────────────────────────────────────────

QColor PresenterShareDetails::performanceColor(double value)
{
    return value >= 0.0 ? QColor(QStringLiteral("green")) : QColor(QStringLiteral("red"));
}

// ── Gewinne/Verluste- (beide Modi), Dividenden-, Kosten-Tabs (Depotwert-only) ─

void PresenterShareDetails::populateGewinneVerluste()
{
    // Splits als Parameter — siehe IViewShareDetails::populateGewinneVerluste().
    m_view.populateGewinneVerluste(m_model.loadSales(m_shareGuid),
                                   m_model.loadSplits(m_shareGuid));
}

void PresenterShareDetails::populateKaeufe()
{
    // Kosten je Kauf als parallele Liste wie im Editier-Dialog; ein Kauf
    // ohne Kosten bekommt einen ungültigen Eintrag. Zuordnung seit
    // 30.12.2026 über BrokerageAssignment, damit der Tab dieselben Kosten
    // zeigt, mit denen ShareCalculator rechnet.
    const QList<BuyObject> buys = m_model.loadBuys(m_shareGuid);
    const BrokerageAssignment costs(m_model.loadBrokerages(m_shareGuid));
    QList<BrokerageObject> brokerages;
    brokerages.reserve(buys.size());
    for (const BuyObject& b : buys)
        brokerages.append(costs.forBuy(b.guid()));

    m_view.populateKaeufe(buys, brokerages, m_model.loadSplits(m_shareGuid));
}

void PresenterShareDetails::populateDividenden()
{
    m_view.populateDividenden(m_model.loadDividends(m_shareGuid),
                              m_model.loadSplits(m_shareGuid));
}

void PresenterShareDetails::populateKosten()
{
    m_view.populateKosten(m_model.loadBrokerages(m_shareGuid));
}
