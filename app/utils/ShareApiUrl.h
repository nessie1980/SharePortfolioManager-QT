// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../config/AppSettings.h"
#include "../models/ShareObject.h"

#include <QCoreApplication>
#include <QDate>
#include <QList>
#include <QPair>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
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
 * Seit v1.34.0 zusätzlich die zentralen URL-Vorlagen: Kürzel je Aktie,
 * Platzhalter, Prüfung der Vorlagen und das Herauslösen eines Kürzels aus
 * einer gespeicherten eigenen URL (zweite Hälfte dieser Datei).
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
 * @brief Add `fmt=json` to an EODHD URL that lacks an `fmt` parameter.
 *
 * EODHD antwortet ohne fmt=json mit CSV — ein vergessener Parameter soll
 * nicht zu einem rätselhaften JSON-Fehler führen (v1.33.0). Seit v1.34.0
 * gemeinsam für eigene URLs und Vorlagen.
 *
 * @return The URL as string, empty if it is not a valid URL.
 */
inline QString withEodhdJsonFormat(const QString& urlText)
{
    QUrl url(urlText);
    if (!url.isValid() || url.isEmpty())
        return {};
    QUrlQuery query(url);
    if (!query.hasQueryItem(QStringLiteral("fmt"))) {
        query.addQueryItem(QStringLiteral("fmt"), QStringLiteral("json"));
        url.setQuery(query);
    }
    return url.toString();
}

/**
 * @brief Time window for a daily-values request with period codes
 * (OnVista, Yahoo) — herausgezogen v1.34.0, Rechnung unverändert.
 */
struct PeriodWindow
{
    QDate   from;         ///< Start of the window (OnVista "from" parameter)
    QString onVistaCode;  ///< M1, M3, M6, Y1, Y3, Y5
    QString yahooCode;    ///< 1mo, 3mo, 6mo, 1y, 3y, 5y, 20y
};

/**
 * @brief Minimal window covering the gap from @p latestExistingDate to
 * @p today.
 *
 * No data yet: 5 years for OnVista, 20 years for Yahoo. Otherwise the
 * smallest of 1 month / 3 months / 6 months / 1 year / 3 years / 5 years
 * that covers the month difference; from 60 months on the explicit 5-year
 * fallback. Mirrors Helper.BuildDailyValuesUrl() from the C# reference
 * implementation.
 */
inline PeriodWindow periodWindow(const QDate& latestExistingDate, const QDate& today)
{
    if (!latestExistingDate.isValid())
        return { today.addYears(-5), QStringLiteral("Y5"), QStringLiteral("20y") };

    int months = (today.year() - latestExistingDate.year()) * 12
               + (today.month() - latestExistingDate.month());
    if (today.day() < latestExistingDate.day())
        --months;
    const int diff = qMax(0, months);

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
        if (diff < p.maxMonths)
            return { today.addMonths(-p.maxMonths),
                     QString::fromLatin1(p.onVistaCode),
                     QString::fromLatin1(p.yahooCode) };
    }

    // Fallback: 5 years
    return { today.addMonths(-60), QStringLiteral("Y5"), QStringLiteral("5y") };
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
        return withEodhdJsonFormat(tpl.contains(QStringLiteral("%1"))
                                       ? tpl.arg(start.toString(QStringLiteral("yyyy-MM-dd")))
                                       : tpl);
    }

    const PeriodWindow window = periodWindow(latestExistingDate, today);
    switch (parsingType) {
    case ShareParsingType::ApiOnVista:
        return tpl.arg(window.from.toString(QStringLiteral("yyyy-MM-dd")),
                       window.onVistaCode);
    case ShareParsingType::ApiYahoo:
        return tpl.arg(window.yahooCode);
    default:
        return {};
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Zentrale URL-Vorlagen und Kürzel je Aktie (v1.34.0, 12.12.2026)
// ─────────────────────────────────────────────────────────────────────────────
//
// Eine Aktie mit Kürzel holt ihre URL aus der Vorlage ihrer Quelle; ohne
// Kürzel gilt wie bisher die gespeicherte URL ("eigene URL"). Siehe
// ARCHITECTURE.md, "Zentrale API-URL-Vorlagen und Kürzel je Aktie".
// Die Vorlagen sind Standardwerte aus dem Code; seit v1.35.0 lässt sich
// jede im Dialog "API-Einstellungen" ändern. Gespeichert wird nur eine
// Abweichung (settings.ini, "API/<Quelle>/<Verwendung>"), gelesen an genau
// einer Stelle: effectiveTemplate().

/// What a URL is used for.
enum class Usage { MarketPrice, DailyValues };

/// Display name of a usage in messages ("Kurs", "Tageswerte").
inline QString usageName(Usage usage)
{
    return usage == Usage::MarketPrice
        ? QCoreApplication::translate("ShareApiUrl", "Kurs")
        : QCoreApplication::translate("ShareApiUrl", "Tageswerte");
}

/// Display name of a data source in messages. Also used by ShareApiSource.
inline QString sourceName(ShareParsingType type)
{
    switch (type) {
    case ShareParsingType::Regex:      return QStringLiteral("Regex");
    case ShareParsingType::ApiOnVista: return QStringLiteral("OnVista");
    case ShareParsingType::ApiYahoo:   return QStringLiteral("Yahoo");
    case ShareParsingType::ApiEodhd:   return QStringLiteral("EODHD");
    }
    return {};
}

/// All placeholders a template may contain (names without braces).
inline QStringList knownPlaceholders()
{
    return { QStringLiteral("KUERZEL"), QStringLiteral("ZUSATZ"),
             QStringLiteral("ISIN"),    QStringLiteral("WKN"),
             QStringLiteral("VON"),     QStringLiteral("BIS"),
             QStringLiteral("ZEITRAUM") };
}

/**
 * @brief Built-in template of a source for a usage; empty if the source does
 * not work with templates for that usage.
 *
 * OnVista and Regex never have templates (Nessies Entscheidung 12.12.2026),
 * EODHD only for daily values until the current price follows. The Yahoo
 * daily-values template is derived from the Yahoo documentation and not yet
 * checked against real responses.
 */
inline QString defaultTemplate(ShareParsingType type, Usage usage)
{
    switch (type) {
    case ShareParsingType::Regex:
    case ShareParsingType::ApiOnVista:
        return {};
    case ShareParsingType::ApiYahoo:
        return usage == Usage::MarketPrice
            ? QStringLiteral("https://yfapi.net/v6/finance/quote?region=DE&lang=de&symbols={KUERZEL}")
            : QStringLiteral("https://yfapi.net/v8/finance/chart/{KUERZEL}?range={ZEITRAUM}"
                             "&region=DE&interval=1d&lang=de&events=div%2Csplit");
    case ShareParsingType::ApiEodhd:
        return usage == Usage::MarketPrice
            ? QString()
            : QStringLiteral("https://eodhd.com/api/eod/{KUERZEL}?fmt=json&from={VON}");
    }
    return {};
}

/// True if @p type works with a template for @p usage.
inline bool supportsTemplate(ShareParsingType type, Usage usage)
{
    return !defaultTemplate(type, usage).isEmpty();
}

/// Key of a source in settings.ini ("Yahoo", "Eodhd"); empty without templates.
inline QString settingsSourceKey(ShareParsingType type)
{
    switch (type) {
    case ShareParsingType::ApiYahoo: return QStringLiteral("Yahoo");
    case ShareParsingType::ApiEodhd: return QStringLiteral("Eodhd");
    case ShareParsingType::Regex:
    case ShareParsingType::ApiOnVista:
        return {};
    }
    return {};
}

/// Key of a usage in settings.ini ("MarketPriceUrl", "DailyValuesUrl").
inline QString settingsUsageKey(Usage usage)
{
    return usage == Usage::MarketPrice ? QStringLiteral("MarketPriceUrl")
                                       : QStringLiteral("DailyValuesUrl");
}

/// Deviation stored in settings.ini; empty if the built-in template applies.
inline QString storedTemplate(ShareParsingType type, Usage usage)
{
    if (!supportsTemplate(type, usage))
        return {};
    return AppSettings::instance()
        .apiUrlTemplate(settingsSourceKey(type), settingsUsageKey(usage)).trimmed();
}

/// True if the user changed the template of @p type for @p usage.
inline bool isCustomTemplate(ShareParsingType type, Usage usage)
{
    return !storedTemplate(type, usage).isEmpty();
}

/**
 * @brief The template actually used for @p type and @p usage: the stored
 * deviation (v1.35.0) or the built-in template.
 *
 * A stored template that is invalid (e.g. edited by hand in settings.ini) is
 * still returned; fillTemplate() reports it before any request.
 */
inline QString effectiveTemplate(ShareParsingType type, Usage usage)
{
    if (!supportsTemplate(type, usage))
        return {};
    const QString stored = storedTemplate(type, usage);
    return stored.isEmpty() ? defaultTemplate(type, usage) : stored;
}

/**
 * @brief Store @p tmpl as template of @p type for @p usage.
 *
 * Only a deviation from the built-in template is written; an empty text or
 * the built-in template itself removes the entry, so an improved built-in
 * template of a later version reaches everyone who never changed it
 * (Nessies Entscheidung 12.12.2026).
 */
inline void storeTemplate(ShareParsingType type, Usage usage, const QString& tmpl)
{
    if (!supportsTemplate(type, usage))
        return;
    const QString t = tmpl.trimmed();
    AppSettings::instance().setApiUrlTemplate(
        settingsSourceKey(type), settingsUsageKey(usage),
        (t.isEmpty() || t == defaultTemplate(type, usage)) ? QString() : t);
}

/// Hint for the "Kürzel" field of the share dialogs.
inline QString symbolHint(ShareParsingType type)
{
    switch (type) {
    case ShareParsingType::ApiYahoo:
        return QCoreApplication::translate("ShareApiUrl", "z. B. AZHB.F");
    case ShareParsingType::ApiEodhd:
        return QCoreApplication::translate("ShareApiUrl", "Kürzel.Börse, Fonds: ISIN.EUFUND");
    case ShareParsingType::Regex:
    case ShareParsingType::ApiOnVista:
        return {};
    }
    return {};
}

/// Placeholders a template for @p type and @p usage must contain.
inline QStringList requiredPlaceholders(ShareParsingType type, Usage usage)
{
    if (!supportsTemplate(type, usage))
        return {};
    if (usage == Usage::MarketPrice)
        return { QStringLiteral("KUERZEL") };
    if (type == ShareParsingType::ApiEodhd)
        return { QStringLiteral("KUERZEL"), QStringLiteral("VON") };
    return { QStringLiteral("KUERZEL"), QStringLiteral("ZEITRAUM") };
}

/// Names of all `{…}` placeholders in @p tmpl, in order of appearance.
inline QStringList placeholdersIn(const QString& tmpl)
{
    static const QRegularExpression re(QStringLiteral("\\{([^{}]*)\\}"));
    QStringList names;
    auto it = re.globalMatch(tmpl);
    while (it.hasNext())
        names << it.next().captured(1);
    return names;
}

/// True if @p tmpl contains `{ZUSATZ}` — the share then needs a "Zusatz".
inline bool templateUsesExtra(const QString& tmpl)
{
    return placeholdersIn(tmpl).contains(QStringLiteral("ZUSATZ"));
}

/**
 * @brief Check a template; returns an error text, empty if it is valid.
 *
 * Rules (Konzept 12.12.2026): http(s) URL, only known placeholders, the
 * required ones present, {VON}/{ZEITRAUM} only for daily values, no
 * {ZEITRAUM} for EODHD (EODHD has no period codes) and no API key — the key
 * is added to the request by the Parser. With @p apiKey (v1.35.0, dialog
 * "API-Einstellungen") the key text itself is refused as well.
 */
inline QString validateTemplate(ShareParsingType type, Usage usage, const QString& tmpl,
                                const QString& apiKey = QString())
{
    const auto tr = [](const char* text) {
        return QCoreApplication::translate("ShareApiUrl", text);
    };

    const QString t = tmpl.trimmed();
    if (t.isEmpty())
        return tr("Die Vorlage ist leer.");
    if (!supportsTemplate(type, usage))
        return tr("Die Quelle %1 arbeitet für %2 nicht mit Vorlagen.")
                   .arg(sourceName(type), usageName(usage));
    if (!t.startsWith(QStringLiteral("http://")) && !t.startsWith(QStringLiteral("https://")))
        return tr("Die Vorlage muss mit http:// oder https:// beginnen.");

    const QStringList used  = placeholdersIn(t);
    const QStringList known = knownPlaceholders();
    for (const QString& name : used) {
        if (!known.contains(name))
            return tr("Unbekannter Platzhalter {%1}.").arg(name);
    }
    if (usage == Usage::MarketPrice
        && (used.contains(QStringLiteral("VON")) || used.contains(QStringLiteral("ZEITRAUM"))))
        return tr("{VON} und {ZEITRAUM} gibt es nur bei Tageswerten.");
    if (type == ShareParsingType::ApiEodhd && used.contains(QStringLiteral("ZEITRAUM")))
        return tr("EODHD kennt keinen {ZEITRAUM}, bitte {VON} verwenden.");
    for (const QString& name : requiredPlaceholders(type, usage)) {
        if (!used.contains(name))
            return tr("Pflicht-Platzhalter fehlt: {%1}.").arg(name);
    }

    const int q = t.indexOf(QLatin1Char('?'));
    if (q >= 0) {
        static const QStringList keyNames = {
            QStringLiteral("api_token"), QStringLiteral("apikey"),
            QStringLiteral("api_key"),   QStringLiteral("access_key"),
            QStringLiteral("token") };
        const QStringList pairs = t.mid(q + 1).split(QLatin1Char('&'), Qt::SkipEmptyParts);
        for (const QString& pair : pairs) {
            const QString key = pair.section(QLatin1Char('='), 0, 0).toLower();
            if (keyNames.contains(key))
                return tr("Die Vorlage darf keinen API-Schlüssel enthalten; "
                          "er wird beim Abruf angehängt.");
        }
    }
    // Der hinterlegte Schlüssel selbst (Dialog "API-Einstellungen", v1.35.0).
    if (!apiKey.trimmed().isEmpty() && t.contains(apiKey.trimmed()))
        return tr("Die Vorlage darf keinen API-Schlüssel enthalten; "
                  "er wird beim Abruf angehängt.");
    return {};
}

/// Result of building a request URL: the URL or an error text.
struct Result
{
    QString url;    ///< Request URL (without API key), empty on error
    QString error;  ///< Error text, empty on success
    bool ok() const { return error.isEmpty(); }
};

/// Percent-encode a value from the share for insertion into a template.
inline QString encodeValue(const QString& value)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(value));
}

/**
 * @brief Fill a template for @p share; low-level, used by the two
 * build functions below.
 *
 * {VON} = latest stored daily value, without one eodhdEarliestStartDate()
 * (maximum history, as for EODHD since v1.33.0); {BIS} = @p today;
 * {ZEITRAUM} = period code of periodWindow().
 */
inline Result fillTemplate(ShareParsingType type, Usage usage, const QString& tmpl,
                           const ShareObject& share,
                           const QDate& latestExistingDate, const QDate& today)
{
    const auto tr = [](const char* text) {
        return QCoreApplication::translate("ShareApiUrl", text);
    };

    const QString invalid = validateTemplate(type, usage, tmpl);
    if (!invalid.isEmpty())
        return { {}, tr("Die Vorlage für %1 (%2) ist ungültig: %3")
                         .arg(sourceName(type), usageName(usage), invalid) };

    const bool    market = (usage == Usage::MarketPrice);
    const QString symbol = market ? share.marketPriceSymbol() : share.dailyValuesSymbol();
    const QString extra  = market ? share.marketPriceExtra()  : share.dailyValuesExtra();
    const QStringList used = placeholdersIn(tmpl);

    if (used.contains(QStringLiteral("ZUSATZ")) && extra.trimmed().isEmpty())
        return { {}, tr("Die Vorlage für %1 (%2) verlangt einen Zusatz, die Aktie hat keinen.")
                         .arg(sourceName(type), usageName(usage)) };
    if (used.contains(QStringLiteral("ISIN")) && share.isin().trimmed().isEmpty())
        return { {}, tr("Die Vorlage für %1 (%2) verlangt die ISIN, die Aktie hat keine.")
                         .arg(sourceName(type), usageName(usage)) };
    if (used.contains(QStringLiteral("WKN")) && share.wkn().trimmed().isEmpty())
        return { {}, tr("Die Vorlage für %1 (%2) verlangt die WKN, die Aktie hat keine.")
                         .arg(sourceName(type), usageName(usage)) };

    const QDate from = latestExistingDate.isValid() ? latestExistingDate
                                                    : eodhdEarliestStartDate();
    const PeriodWindow window = periodWindow(latestExistingDate, today);

    QString url = tmpl.trimmed();
    url.replace(QStringLiteral("{KUERZEL}"),  encodeValue(symbol.trimmed()));
    url.replace(QStringLiteral("{ZUSATZ}"),   encodeValue(extra.trimmed()));
    url.replace(QStringLiteral("{ISIN}"),     encodeValue(share.isin().trimmed()));
    url.replace(QStringLiteral("{WKN}"),      encodeValue(share.wkn().trimmed()));
    url.replace(QStringLiteral("{VON}"),      from.toString(QStringLiteral("yyyy-MM-dd")));
    url.replace(QStringLiteral("{BIS}"),      today.toString(QStringLiteral("yyyy-MM-dd")));
    url.replace(QStringLiteral("{ZEITRAUM}"), type == ShareParsingType::ApiOnVista
                                                  ? window.onVistaCode : window.yahooCode);

    if (type == ShareParsingType::ApiEodhd)
        url = withEodhdJsonFormat(url);
    if (url.isEmpty() || !QUrl(url).isValid())
        return { {}, tr("Aus der Vorlage für %1 (%2) entsteht keine gültige URL.")
                         .arg(sourceName(type), usageName(usage)) };
    return { url, {} };
}

/**
 * @brief Request URL for the current price of @p share.
 *
 * Without a "Kürzel" the stored URL is used as before (eigene URL,
 * buildMarketPriceUrl(const QString&)), even if it is empty — unchanged
 * behaviour. With a "Kürzel" the template of the source is filled.
 */
inline Result buildMarketPriceUrl(const ShareObject& share, const QDate& today)
{
    const ShareParsingType type = share.marketPriceParsingType();
    if (share.marketPriceSymbol().trimmed().isEmpty())
        return { buildMarketPriceUrl(share.marketPriceUrl()), {} };
    if (!supportsTemplate(type, Usage::MarketPrice))
        return { {}, QCoreApplication::translate("ShareApiUrl",
                         "Die Quelle %1 arbeitet beim Kurs nicht mit Vorlagen — "
                         "bitte \"eigene URL\" verwenden.").arg(sourceName(type)) };
    return fillTemplate(type, Usage::MarketPrice,
                        effectiveTemplate(type, Usage::MarketPrice),
                        share, QDate(), today);
}

/**
 * @brief Request URL for the daily values of @p share.
 *
 * Without a "Kürzel" the stored URL is used as before (eigene URL, with
 * {0}/{1} and period windows); an empty result is reported as
 * "Ungültige Tageswerte-URL". With a "Kürzel" the template is filled.
 */
inline Result buildDailyValuesUrl(const ShareObject& share,
                                  const QDate& latestExistingDate, const QDate& today)
{
    const ShareParsingType type = share.dailyValuesParsingType();
    if (share.dailyValuesSymbol().trimmed().isEmpty()) {
        const QString url = buildDailyValuesUrl(share.dailyValuesUrl(), latestExistingDate,
                                                type, today);
        if (url.isEmpty())
            return { {}, QCoreApplication::translate("ShareApiUrl", "Ungültige Tageswerte-URL") };
        return { url, {} };
    }
    if (!supportsTemplate(type, Usage::DailyValues))
        return { {}, QCoreApplication::translate("ShareApiUrl",
                         "Die Quelle %1 arbeitet bei den Tageswerten nicht mit Vorlagen — "
                         "bitte \"eigene URL\" verwenden.").arg(sourceName(type)) };
    return fillTemplate(type, Usage::DailyValues,
                        effectiveTemplate(type, Usage::DailyValues),
                        share, latestExistingDate, today);
}

/**
 * @brief EODHD symbol of the exchange rate EUR → @p baseCurrency (v1.42.0),
 * e.g. "EURUSD.FOREX". The rate is units of @p baseCurrency per 1 EUR.
 */
inline QString fxRateSymbol(const QString& baseCurrency)
{
    return QStringLiteral("EUR%1.FOREX").arg(baseCurrency.trimmed().toUpper());
}

/**
 * @brief Request URL for the EODHD exchange rates EUR → @p baseCurrency
 * from @p from on (v1.42.0, Tageswerte in Fremdwährung).
 *
 * Uses the EODHD daily-values template of "API-Einstellungen", so a changed
 * host or parameter applies to the exchange rates as well; an exchange rate
 * answers exactly like a share's daily values (same endpoint, same JSON).
 * If the template asks for something an exchange rate does not have
 * ({ZUSATZ}, {ISIN}, {WKN}), the built-in template is used instead.
 *
 * @param baseCurrency  Base currency (USD, GBP; never a sub-unit like GBX).
 * @param from          First day wanted ({VON}).
 * @param today         Reference day ({BIS}).
 */
inline Result buildFxRatesUrl(const QString& baseCurrency, const QDate& from,
                              const QDate& today)
{
    constexpr ShareParsingType type = ShareParsingType::ApiEodhd;

    QString tmpl = effectiveTemplate(type, Usage::DailyValues);
    const QStringList used = placeholdersIn(tmpl);
    if (used.contains(QStringLiteral("ZUSATZ")) || used.contains(QStringLiteral("ISIN"))
        || used.contains(QStringLiteral("WKN")))
        tmpl = defaultTemplate(type, Usage::DailyValues);

    ShareObject rate;
    rate.setDailyValuesParsingType(type);
    rate.setDailyValuesSymbol(fxRateSymbol(baseCurrency));
    return fillTemplate(type, Usage::DailyValues, tmpl, rate, from, today);
}

/**
 * @brief Check the "Kürzel"/"Zusatz" input of a share dialog in template
 * mode; returns an error text, empty if fine.
 *
 * Only called when the user did NOT tick "eigene URL". The message starts
 * with the usage ("Kurs: …", "Tageswerte: …"), so it is clear which of the
 * two blocks is meant.
 */
inline QString checkTemplateInput(ShareParsingType type, Usage usage,
                                  const QString& symbol, const QString& extra)
{
    const auto tr = [](const char* text) {
        return QCoreApplication::translate("ShareApiUrl", text);
    };
    const QString prefix = usageName(usage);

    if (!supportsTemplate(type, usage))
        return tr("%1: Die Quelle %2 arbeitet nicht mit Vorlagen — bitte \"eigene URL\" anhaken.")
                   .arg(prefix, sourceName(type));

    const QString tmpl    = effectiveTemplate(type, usage);
    const QString invalid = validateTemplate(type, usage, tmpl);
    if (!invalid.isEmpty())
        return tr("%1: Die Vorlage für %2 ist ungültig: %3").arg(prefix, sourceName(type), invalid);

    const QString s = symbol.trimmed();
    if (s.isEmpty())
        return tr("%1: Bitte das Kürzel eintragen.").arg(prefix);
    if (s.contains(QStringLiteral("://")))
        return tr("%1: Das Kürzel sieht aus wie eine URL — bitte \"eigene URL\" anhaken "
                  "und die URL dort eintragen.").arg(prefix);
    static const QRegularExpression whitespace(QStringLiteral("\\s"));
    if (s.contains(whitespace))
        return tr("%1: Das Kürzel darf keine Leerzeichen enthalten.").arg(prefix);
    if (templateUsesExtra(tmpl) && extra.trimmed().isEmpty())
        return tr("%1: Die Vorlage für %2 verlangt einen Zusatz — bitte das Feld \"Zusatz\" "
                  "ausfüllen.").arg(prefix, sourceName(type));
    return {};
}

namespace detail {

/// Pattern from a template part: {KUERZEL} captures, other placeholders match anything.
inline QRegularExpression partPattern(const QString& templatePart)
{
    QString pattern = QRegularExpression::escape(templatePart);
    pattern.replace(QRegularExpression::escape(QStringLiteral("{KUERZEL}")),
                    QStringLiteral("([^/?#&]+)"));
    for (const QString& name : { QStringLiteral("VON"), QStringLiteral("BIS"),
                                 QStringLiteral("ZEITRAUM") }) {
        pattern.replace(QRegularExpression::escape(QStringLiteral("{%1}").arg(name)),
                        QStringLiteral("(?:.*?)"));
    }
    return QRegularExpression(QRegularExpression::anchoredPattern(pattern));
}

/// Match @p value against @p templatePart; appends captured "Kürzel" values.
inline bool matchPart(const QString& templatePart, const QString& value, QStringList& captures)
{
    const QRegularExpressionMatch m = partPattern(templatePart).match(value);
    if (!m.hasMatch())
        return false;
    for (int i = 1; i <= m.lastCapturedIndex(); ++i)
        captures << m.captured(i);
    return true;
}

/// Split "a=1&b=2" into (key, value) pairs; a key without "=" gets an empty value.
inline QList<QPair<QString, QString>> queryPairs(const QString& query)
{
    QList<QPair<QString, QString>> pairs;
    for (const QString& part : query.split(QLatin1Char('&'), Qt::SkipEmptyParts)) {
        const int eq = part.indexOf(QLatin1Char('='));
        pairs.append(eq < 0 ? qMakePair(part, QString())
                            : qMakePair(part.left(eq), part.mid(eq + 1)));
    }
    return pairs;
}

} // namespace detail

/**
 * @brief The "Kürzel" contained in a stored full URL, if the URL fits the
 * template of @p type for @p usage; empty otherwise.
 *
 * Used by the "Aktie bearbeiten" dialog to offer switching a share from its
 * own URL to the template (Nessies Entscheidung 12.12.2026: no automatic
 * conversion). Both sides are normalised first (`&amp;`, the old {0}/{1}
 * placeholders translated per source into {VON}/{ZEITRAUM}). Host and path
 * must agree except for {KUERZEL}; query parameters are compared as a set
 * (order does not matter, a missing `fmt` counts as `fmt=json` for EODHD).
 * Any extra or missing parameter means "does not fit", so nothing the user
 * configured gets lost. Templates with {ZUSATZ} are never offered.
 */
inline QString extractSymbol(ShareParsingType type, Usage usage, const QString& storedUrl,
                             const QString& isin = QString(), const QString& wkn = QString())
{
    QString tmpl = effectiveTemplate(type, usage);
    if (tmpl.isEmpty() || templateUsesExtra(tmpl))
        return {};
    const QStringList used = placeholdersIn(tmpl);
    if ((used.contains(QStringLiteral("ISIN")) && isin.trimmed().isEmpty())
        || (used.contains(QStringLiteral("WKN")) && wkn.trimmed().isEmpty()))
        return {};
    tmpl.replace(QStringLiteral("{ISIN}"), isin.trimmed());
    tmpl.replace(QStringLiteral("{WKN}"),  wkn.trimmed());

    QString url = storedUrl.trimmed();
    url.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
    if (usage == Usage::DailyValues) {
        // Bedeutung der alten Platzhalter je Quelle, siehe buildDailyValuesUrl().
        const QString first = (type == ShareParsingType::ApiYahoo)
            ? QStringLiteral("{ZEITRAUM}") : QStringLiteral("{VON}");
        // %1/%2 nur, wenn keine Prozent-Kodierung folgt ("%2C" in
        // "div%2Csplit" ist ein Komma, kein Platzhalter).
        static const QRegularExpression qt1(QStringLiteral("%1(?![0-9A-Fa-f])"));
        static const QRegularExpression qt2(QStringLiteral("%2(?![0-9A-Fa-f])"));
        url.replace(QStringLiteral("{0}"), first).replace(qt1, first);
        url.replace(QStringLiteral("{1}"), QStringLiteral("{ZEITRAUM}"))
           .replace(qt2, QStringLiteral("{ZEITRAUM}"));
    }
    if (url.isEmpty())
        return {};

    const auto splitUrl = [](const QString& text, QString& base, QString& query) {
        const QString noFragment = text.section(QLatin1Char('#'), 0, 0);
        const int q = noFragment.indexOf(QLatin1Char('?'));
        base  = q < 0 ? noFragment : noFragment.left(q);
        query = q < 0 ? QString()  : noFragment.mid(q + 1);
    };
    QString tBase, tQuery, uBase, uQuery;
    splitUrl(tmpl, tBase, tQuery);
    splitUrl(url,  uBase, uQuery);

    QStringList captures;
    if (!detail::matchPart(tBase, uBase, captures))
        return {};

    const auto tPairs = detail::queryPairs(tQuery);
    auto       uPairs = detail::queryPairs(uQuery);
    if (type == ShareParsingType::ApiEodhd) {
        bool hasFmt = false;
        for (const auto& p : uPairs)
            hasFmt = hasFmt || p.first == QStringLiteral("fmt");
        if (!hasFmt)
            uPairs.append(qMakePair(QStringLiteral("fmt"), QStringLiteral("json")));
    }
    if (tPairs.size() != uPairs.size())
        return {};
    for (const auto& tp : tPairs) {
        bool found = false;
        for (const auto& up : uPairs) {
            if (up.first == tp.first) {
                if (!detail::matchPart(tp.second, up.second, captures))
                    return {};
                found = true;
                break;
            }
        }
        if (!found)
            return {};
    }

    if (captures.isEmpty())
        return {};
    for (const QString& c : captures) {
        if (c != captures.first())
            return {};
    }
    return QUrl::fromPercentEncoding(captures.first().toUtf8());
}

} // namespace ShareApiUrl
