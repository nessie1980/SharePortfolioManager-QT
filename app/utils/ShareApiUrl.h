// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareObject.h"

#include <QDate>
#include <QString>
#include <QUrl>
#include <QUrlQuery>

/**
 * @file ShareApiUrl.h
 * @brief Central place where the request URLs for the current price and the
 * daily values are built (Refactor v1.33.1, 12.12.2026).
 *
 * Bis v1.33.0 stand der Tageswerte-URL-Bau als
 * `MainWindow::buildDailyValuesUrl()` im Hauptfenster und die Behandlung der
 * Kurs-URL direkt in `MainWindow::startRefreshForShare()`. Beides ist hierher
 * umgezogen, damit die geplanten zentralen URL-Vorlagen (Konzept
 * "API-URL-Vorlagen", Nessies Freigabe 12.12.2026) genau eine Stelle
 * erweitern. Das Verhalten ist unverändert.
 *
 * Unterschied zur alten Methode: "heute" wird als Parameter übergeben statt
 * intern gelesen. Damit sind die Zeitfenster-Tests auf feste Daten
 * festgelegt; das frühere, hingenommene Risiko eines Fehlschlags an
 * Monatsenden entfällt.
 *
 * Header-only, bewusst ohne .cpp: zustandslose Funktionen, gleiches Muster
 * wie NumberParser.h, ValueFormatter.h und ShareApiSource.h.
 */
namespace ShareApiUrl {

/**
 * @brief Start date for the very first EODHD daily-values request of a
 * share (no daily values stored yet) — ergänzt v1.33.0, bis v1.33.0 als
 * `MainWindow::eodhdEarliestStartDate()`.
 *
 * Nessie wants the maximum the plan delivers (paid: 30+ years, free:
 * the last year). Rather than guessing a plan-specific window, the
 * request simply starts early enough to cover any listing; EODHD
 * returns what exists from there on.
 */
inline QDate eodhdEarliestStartDate() { return QDate(1900, 1, 1); }

/**
 * @brief Normalise a stored URL template.
 *
 * The templates stored in the DB may use C#-style placeholders {0}, {1}
 * instead of Qt's %1, %2, and may contain XML-escaped `&amp;` (both carried
 * over from the C# reference implementation's XML storage).
 */
inline QString normaliseTemplate(const QString& urlTemplate)
{
    return QString(urlTemplate)
        .replace(QStringLiteral("{0}"), QStringLiteral("%1"))
        .replace(QStringLiteral("{1}"), QStringLiteral("%2"))
        .replace(QStringLiteral("&amp;"), QStringLiteral("&"));
}

/**
 * @brief Build the request URL for the current price.
 *
 * The stored URL is used as-is; only XML-escaped `&amp;` is resolved to `&`
 * (unchanged behaviour of `MainWindow::startRefreshForShare()` up to
 * v1.33.0). The API key is NOT part of the result — the Parser adds it to
 * the request only.
 *
 * @param urlTemplate  Raw URL from ShareObject::marketPriceUrl().
 * @return             URL string to request.
 */
inline QString buildMarketPriceUrl(const QString& urlTemplate)
{
    return QString(urlTemplate).replace(QStringLiteral("&amp;"), QStringLiteral("&"));
}

/**
 * @brief Build the DailyValues API URL for a share based on existing data.
 *
 * Mirrors Helper.BuildDailyValuesUrl() from the C# reference implementation.
 * If no daily values exist yet, requests 5 years of history (OnVista) or
 * 20 years (Yahoo). If data exists, selects the minimal window covering the
 * gap to @p today: 1 month / 3 months / 6 months / 1 year / 3 years / 5 years.
 *
 * The urlTemplate placeholders ({0}/{1} or %1/%2):
 * - OnVista: %1 = ISO date (yyyy-MM-dd), %2 = period string (M1/M3/Y1/…)
 * - Yahoo:   %1 = period string (1mo/3mo/1y/…)
 * - EODHD:   %1 = start date (yyyy-MM-dd) only, e.g.
 *            `https://eodhd.com/api/eod/EUNL.XETRA?fmt=json&from={0}`
 *            (ergänzt v1.33.0). No period windows: with existing data the
 *            request starts AT the latest stored day (overlap is harmless,
 *            daily_values upserts by date) to spend as little of the
 *            provider's quota as possible; without data it starts at
 *            eodhdEarliestStartDate(), i.e. the maximum the plan delivers
 *            (Nessies Entscheidung 11.12.2026). A missing `fmt=json` is
 *            added, because EODHD answers CSV by default.
 *
 * Regex is not a valid strategy for daily values and yields an empty
 * string. The API key is NOT part of the result — the Parser adds it to the
 * request only.
 *
 * @param urlTemplate          Raw URL template from ShareObject::dailyValuesUrl().
 * @param latestExistingDate   Most recent date in daily_values, invalid if none.
 * @param parsingType          OnVista, Yahoo or EODHD parsing strategy.
 * @param today                Reference day for the period windows
 *                             (production: QDate::currentDate()).
 * @return                     Fully resolved URL string, empty on error.
 */
inline QString buildDailyValuesUrl(const QString&   urlTemplate,
                                   const QDate&     latestExistingDate,
                                   ShareParsingType parsingType,
                                   const QDate&     today)
{
    const QString tpl = normaliseTemplate(urlTemplate);

    // EODHD (ergänzt v1.33.0): nur ein Platzhalter = Startdatum, keine
    // Zeitraum-Fenster. Mit vorhandenen Tageswerten ab dem letzten
    // gespeicherten Tag (Überlappung schadet nicht, daily_values speichert
    // per INSERT OR REPLACE) — das schont das Abruf-Kontingent. Ohne
    // Tageswerte ab eodhdEarliestStartDate(), also so weit zurück, wie der
    // Tarif liefert (Nessies Entscheidung 11.12.2026).
    if (parsingType == ShareParsingType::ApiEodhd) {
        const QDate start = latestExistingDate.isValid()
            ? latestExistingDate
            : eodhdEarliestStartDate();
        QUrl url(tpl.contains(QStringLiteral("%1"))
                     ? tpl.arg(start.toString(QStringLiteral("yyyy-MM-dd")))
                     : tpl);
        if (!url.isValid() || url.isEmpty())
            return {};
        // EODHD antwortet ohne fmt=json mit CSV — ein vergessener Parameter
        // soll nicht zu einem rätselhaften JSON-Fehler führen.
        QUrlQuery query(url);
        if (!query.hasQueryItem(QStringLiteral("fmt"))) {
            query.addQueryItem(QStringLiteral("fmt"), QStringLiteral("json"));
            url.setQuery(query);
        }
        return url.toString();
    }

    auto monthDiff = [&](const QDate& from) -> int {
        int months = (today.year() - from.year()) * 12
                   + (today.month() - from.month());
        if (today.day() < from.day())
            --months;
        return qMax(0, months);
    };

    if (!latestExistingDate.isValid()) {
        // No data yet — fetch 5 years of history
        const QDate start = today.addYears(-5);
        switch (parsingType) {
        case ShareParsingType::ApiOnVista:
            return tpl
                .arg(start.toString(QStringLiteral("yyyy-MM-dd")),
                     QStringLiteral("Y5"));
        case ShareParsingType::ApiYahoo:
            return tpl.arg(QStringLiteral("20y"));
        default:
            return {};
        }
    }

    const int diff = monthDiff(latestExistingDate);

    // Select the minimal window that covers the gap
    struct PeriodEntry { int maxMonths; const char* onVistaCode; const char* yahooCode; };
    static const PeriodEntry kPeriods[] = {
        {  1, "M1",  "1mo" },
        {  3, "M3",  "3mo" },
        {  6, "M6",  "6mo" },
        { 12, "Y1",  "1y"  },
        { 36, "Y3",  "3y"  },
        { 60, "Y5",  "5y"  },
    };

    for (const auto& p : kPeriods) {
        if (diff < p.maxMonths) {
            switch (parsingType) {
            case ShareParsingType::ApiOnVista: {
                const QDate from = today.addMonths(-p.maxMonths);
                return tpl
                    .arg(from.toString(QStringLiteral("yyyy-MM-dd")),
                         QLatin1String(p.onVistaCode));
            }
            case ShareParsingType::ApiYahoo:
                return tpl.arg(QLatin1String(p.yahooCode));
            default:
                return {};
            }
        }
    }

    // Fallback: 5 years
    switch (parsingType) {
    case ShareParsingType::ApiOnVista: {
        const QDate from = today.addMonths(-60);
        return tpl
            .arg(from.toString(QStringLiteral("yyyy-MM-dd")),
                 QStringLiteral("Y5"));
    }
    case ShareParsingType::ApiYahoo:
        return tpl.arg(QStringLiteral("5y"));
    default:
        return {};
    }
}

} // namespace ShareApiUrl
