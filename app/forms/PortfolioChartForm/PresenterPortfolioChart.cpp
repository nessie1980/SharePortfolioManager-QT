// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "PresenterPortfolioChart.h"
#include "../../utils/ValueFormatter.h"

#include <QLocale>
#include <QDateTime>
#include <algorithm>

// -- Constructor ---------------------------------------------------------------

PresenterPortfolioChart::PresenterPortfolioChart(IViewPortfolioChart* view,
                                                 IModelPortfolioChart* model,
                                                 PortfolioChartMode mode,
                                                 QObject* parent)
    : QObject(parent)
    , m_view(view)
    , m_model(model)
    , m_mode(mode)
{
}

// -- loadAndDisplay ------------------------------------------------------------

void PresenterPortfolioChart::loadAndDisplay()
{
    m_input = m_model->loadPortfolioInput();

    // "Daten vorhanden" heisst: mindestens eine Aktie hat Tageswerte. Aktien
    // ohne Historie werden vom Rechenkern ohnehin ausgeschlossen.
    m_hasData = std::any_of(m_input.cbegin(), m_input.cend(),
                            [](const PortfolioShareSeriesInput& share) {
                                return !share.prices.isEmpty();
                            });

    // Vorgabe laut Nessie (05.08.2026): Start-Datum = heute, Interval = Jahr,
    // Anzahl = 1. Die beiden letzten setzt die View selbst als Default.
    m_view->setDefaultStartDate(QDate::currentDate());

    if (!m_hasData) {
        m_view->setMaxIntervalCount(1);
        // Seit 31.10.2026 nur noch ohne jede Transaktion und ohne Tageswerte
        // erreichbar — Aktien ohne Tageswerte bekommen sonst Ersatzkurse.
        m_view->showEmptyChart(tr("Keine Kursdaten vorhanden."));
        m_view->setRangeInfo(QString());
        return;
    }

    refresh();
}

// -- reload --------------------------------------------------------------------

void PresenterPortfolioChart::reload()
{
    m_input.clear();
    m_hasData = false;
    loadAndDisplay();
}

// -- onControlsChanged ---------------------------------------------------------

void PresenterPortfolioChart::onControlsChanged()
{
    refresh();
}

// -- refresh -------------------------------------------------------------------

void PresenterPortfolioChart::refresh()
{
    if (!m_hasData)
        return;

    const QDate        rangeEnd = m_view->startDate();
    const IntervalUnit unit     = m_view->intervalUnit();

    // Obergrenze ZUERST setzen und die Anzahl erst danach lesen und klemmen
    // (Bugfix 20.09.2026, gleiche Reihenfolge wie PresenterChart::refresh()).
    // Vorher wurde der Zeitraum mit der ungeklemmten Anzahl berechnet und die
    // Spinbox erst danach begrenzt: nach einem Wechsel von "Monat, 24" auf
    // "Jahr" zeigte die Spinbox z. B. 3, gerechnet und in der Kopfzeile
    // angezeigt wurden aber 24 Jahre. Mit den gespeicherten
    // Zeitraum-Einstellungen, die eine grosse Anzahl beim Öffnen mitbringen
    // können, wäre das beim Start regelmässig aufgetreten. Das std::min()
    // hält die Rechnung auch dann richtig, wenn eine View (etwa die Fake-View
    // in den Tests) nicht selbst klemmt.
    const int maxCount = computeMaxIntervalCount(rangeEnd, unit,
                                                 m_model->earliestRelevantDate());
    m_view->setMaxIntervalCount(maxCount);

    const int   count      = std::min(maxCount, std::max(1, m_view->intervalCount()));
    const QDate rangeStart = computeRangeStart(rangeEnd, unit, count);

    // Sichtbare Zwischenanzeige, bevor die Aggregation läuft (Nessies Vorgabe
    // 05.08.2026). Die Berechnung selbst bleibt synchron — sie ist schnell
    // genug, und ein Worker-Thread würde die MVP-Verdrahtung ohne echten
    // Gewinn verkomplizieren.
    m_view->showCalculating(tr("Berechnung läuft…"));

    const PortfolioSeriesResult series =
        PortfolioSeriesCalculator::compute(m_input, rangeStart, rangeEnd);

    if (series.points.isEmpty()) {
        m_view->showEmptyChart(tr("Keine Tageswerte im gewählten Zeitraum."));
        m_view->setRangeInfo(buildRangeInfo(rangeStart, rangeEnd, {}, m_mode));
        return;
    }

    PortfolioChartData data;
    data.points.reserve(series.points.size());
    for (const PortfolioSeriesPoint& point : series.points)
        data.points.append(PortfolioChartPoint{ point.date, point.development,
                                                point.developmentPct,
                                                point.marketValue,
                                                point.usesCurrentPrice,
                                                point.developmentHeld,
                                                point.developmentHeldPct,
                                                point.marketValueComplete });

    m_view->setChartData(data);
    m_view->setRangeInfo(buildRangeInfo(rangeStart, rangeEnd, data.points, m_mode));
}

// -- computeRangeStart ---------------------------------------------------------

QDate PresenterPortfolioChart::computeRangeStart(const QDate& rangeEnd,
                                                 IntervalUnit unit, int count)
{
    const int steps = std::max(1, count);

    switch (unit) {
    case IntervalUnit::Day:   return rangeEnd.addDays(-steps);
    case IntervalUnit::Week:  return rangeEnd.addDays(-steps * 7);
    case IntervalUnit::Month: return rangeEnd.addMonths(-steps);
    case IntervalUnit::Year:  return rangeEnd.addYears(-steps);
    }
    return rangeEnd;
}

// -- computeMaxIntervalCount ---------------------------------------------------

int PresenterPortfolioChart::computeMaxIntervalCount(const QDate& rangeEnd,
                                                     IntervalUnit unit,
                                                     const QDate& earliestDate)
{
    if (!earliestDate.isValid() || !rangeEnd.isValid() || earliestDate >= rangeEnd)
        return 1;

    // Erste Bremse: bei Interval=Tag die exakt richtige Grenze, bei
    // Woche/Monat/Jahr grosszügig genug, da jede dieser Stufen mindestens so
    // gross ist wie ein Tag.
    const qint64 dayLimit = earliestDate.daysTo(rangeEnd);
    const int    ceiling  = static_cast<int>(std::min<qint64>(dayLimit, kAbsoluteSafetyCeiling));

    int count = 1;
    while (count < ceiling && computeRangeStart(rangeEnd, unit, count) > earliestDate)
        ++count;

    return std::max(1, count);
}

// -- buildRangeInfo ------------------------------------------------------------

QString PresenterPortfolioChart::buildRangeInfo(const QDate& from, const QDate& to,
                                                const QList<PortfolioChartPoint>& points,
                                                PortfolioChartMode mode)
{
    const QString range = tr("Zeitraum: %1 - %2")
        .arg(from.toString(QStringLiteral("dd.MM.yyyy")),
             to.toString(QStringLiteral("dd.MM.yyyy")));

    if (points.isEmpty())
        return range;

    // Seit 01.11.2026 beide Linien, in der Reihenfolge der Häkchen in der
    // View; die Endwerte unabhängig davon, welche Linie gerade sichtbar ist.
    const PortfolioChartPoint& last = points.constLast();
    if (mode == PortfolioChartMode::MarketValue)
        return range + tr(" / Marktwert: %1 / Kpl. Marktwert: %2")
            .arg(formatEuro(last.marketValue), formatEuro(last.marketValueComplete));

    return range + tr(" / Entwicklung: %1 (%2) / im Depot: %3 (%4)")
        .arg(formatEuro(last.development), formatPercent(last.developmentPct),
             formatEuro(last.developmentHeld), formatPercent(last.developmentHeldPct));
}

// -- Formatting ----------------------------------------------------------------

QString PresenterPortfolioChart::formatEuro(double value)
{
    return QLocale().toString(value, 'f', 2) + QStringLiteral(" €");
}

QString PresenterPortfolioChart::formatPercent(double value)
{
    return QLocale().toString(value, 'f', 2) + QStringLiteral(" %");
}

// -- buildDiagnosticsCsv -------------------------------------------------------

QString PresenterPortfolioChart::buildDiagnosticsCsv() const
{
    const QLocale locale;

    const QDate rangeEnd   = m_view->startDate();
    const int   count      = std::max(1, m_view->intervalCount());
    const QDate rangeStart = computeRangeStart(rangeEnd, m_view->intervalUnit(), count);

    const PortfolioSeriesResult series =
        PortfolioSeriesCalculator::compute(m_input, rangeStart, rangeEnd,
                                           /*withPerShareDetail*/ true);

    const auto dateOrDash = [](const QDate& date) {
        return date.isValid() ? date.toString(QStringLiteral("dd.MM.yyyy"))
                              : QStringLiteral("-");
    };
    const auto money = [&locale](double value) { return locale.toString(value, 'f', 2); };

    QString csv;

    // ── Kopf ──────────────────────────────────────────────────────────────
    csv += (m_mode == PortfolioChartMode::MarketValue ? tr("Marktwert-Chart Diagnose")
                                                      : tr("Depotwert-Chart Diagnose"))
         + QLatin1Char('\n');
    csv += tr("Erstellt") + QLatin1Char(';')
         + QDateTime::currentDateTime().toString(QStringLiteral("dd.MM.yyyy HH:mm:ss"))
         + QLatin1Char('\n');
    csv += tr("Zeitraum") + QLatin1Char(';') + dateOrDash(rangeStart)
         + QLatin1Char(';') + dateOrDash(rangeEnd) + QLatin1Char('\n');
    csv += tr("Aktien im Portfolio") + QLatin1Char(';')
         + QString::number(m_input.size()) + QLatin1Char('\n');
    csv += tr("Stichtage") + QLatin1Char(';')
         + QString::number(series.points.size()) + QLatin1Char('\n');
    csv += QLatin1Char('\n');

    // ── Block 1: je Aktie ─────────────────────────────────────────────────
    csv += tr("Name;Kaeufe;Verkaeufe;Dividenden;Kosten;Tageswerte;"
              "Ungueltige Datumsangaben;Erster Kauf;Erster Kurs;Letzter Kurs;"
              "Ausgeschlossen") + QLatin1Char('\n');

    // Zeilen über join() statt über arg()-Platzhalter: bei mehr als neun
    // Spalten wird die Nummerierung (%10, %11) unübersichtlich und leicht
    // fehleranfällig.
    for (const PortfolioShareDiagnostics& diag : series.diagnostics) {
        const QStringList fields = {
            diag.name,
            QString::number(diag.buys),
            QString::number(diag.sales),
            QString::number(diag.dividends),
            QString::number(diag.costs),
            QString::number(diag.prices),
            QString::number(diag.invalidDates),
            dateOrDash(diag.firstBuy),
            dateOrDash(diag.firstPrice),
            dateOrDash(diag.lastPrice),
            diag.excluded ? tr("ja") : tr("nein")
        };
        csv += fields.join(QLatin1Char(';')) + QLatin1Char('\n');
    }

    csv += QLatin1Char('\n');

    // ── Block 2: je Stichtag ──────────────────────────────────────────────
    // Seit 01.11.2026 zusätzlich die zweiten Linien beider Charts und ihre
    // Bezugsgröße (Einzahlung gehalten inklusive anteiliger Kaufkosten).
    csv += tr("Datum;Bestandswert;Realisierter Gewinn;Dividenden;Kosten;"
              "Kaufwert gehalten;Kaufwert gesamt;Entwicklung;Entwicklung %;Marktwert;"
              "Einzahlung gehalten m. Kosten;Entwicklung im Depot;Entwicklung im Depot %;"
              "Kpl. Marktwert")
         + QLatin1Char('\n');

    for (const PortfolioSeriesPoint& point : series.points) {
        const QStringList fields = {
            point.date.toString(QStringLiteral("dd.MM.yyyy")),
            money(point.holdingsValue),
            money(point.realizedGain),
            money(point.dividends),
            money(point.costs),
            money(point.purchaseValueHeld),
            money(point.purchaseValueTotal),
            money(point.development),
            money(point.developmentPct),
            money(point.marketValue),
            money(point.purchaseValueHeldFinal),
            money(point.developmentHeld),
            money(point.developmentHeldPct),
            money(point.marketValueComplete)
        };
        csv += fields.join(QLatin1Char(';')) + QLatin1Char('\n');
    }

    csv += QLatin1Char('\n');

    // ── Block 3: je Aktie und Stichtag ────────────────────────────────────
    // Der teuerste Block — Stichtage mal Aktien Zeilen. Bei einer
    // auffälligen Stelle im Kurvenverlauf lohnt es sich, den Zeitraum vorher
    // eng um das fragliche Datum zu legen (z.B. Interval "Tag", Anzahl 5).
    // Spalte "Kursart" (ergänzt 30./31.10.2026): woher "Kurs" stammt —
    // Schlusskurs aus den Tageswerten, aktueller Kurs der Aktie oder
    // Ersatzkurs aus Kauf/Verkauf bei Aktien ohne Tageswerte.
    csv += tr("Datum;Aktie;Stueck;Kurs;Bestandswert;Kaufwert gehalten;"
              "Realisierter Gewinn;Dividenden;Kosten;Marktwert;Kursart;"
              "Einzahlung gehalten m. Kosten;Verkaeufe brutto;Kpl. Marktwert") + QLatin1Char('\n');

    for (const PortfolioSharePoint& detail : series.sharePoints) {
        const QStringList fields = {
            detail.date.toString(QStringLiteral("dd.MM.yyyy")),
            detail.name,
            ValueFormatter::formatVolume(detail.volume),
            money(detail.price),
            money(detail.holdingsValue),
            money(detail.purchaseValueHeld),
            money(detail.realizedGain),
            money(detail.dividends),
            money(detail.costs),
            money(detail.marketValue),
            detail.currentPrice      ? tr("aktuell")
            : detail.substitutePrice ? tr("Ersatz")
                                     : tr("Schluss"),
            money(detail.purchaseValueHeldFinal),
            money(detail.salesGross),
            money(detail.marketValueComplete)
        };
        csv += fields.join(QLatin1Char(';')) + QLatin1Char('\n');
    }

    return csv;
}
