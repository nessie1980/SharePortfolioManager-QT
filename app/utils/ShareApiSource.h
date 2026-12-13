// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareObject.h"
#include "../config/AppSettings.h"

// Relativ eingebunden wie in MainWindow.h: die Dialog-Testziele in
// tests/forms linken die Parser-Bibliothek nicht, brauchen hier aber nur
// den Aufzählungstyp ParserLib::ParsingType aus dem reinen Header.
#include "../../libs/parser/src/DataTypes.h"

#include <QCoreApplication>
#include <QString>

/**
 * @file ShareApiSource.h
 * @brief Central table "which data source needs which key, key placement and
 * parser" — ergänzt mit EODHD (v1.33.0).
 *
 * Bis v1.32.0 stand diese Zuordnung viermal als Zwei-Wege-Weiche
 * ("Yahoo, sonst OnVista") im Code: je einmal für Kurs und Tageswerte in
 * MainWindow::startRefreshForShare() und noch einmal in den Key-Feldern der
 * Dialoge. Mit einer dritten API-Quelle wäre jede dieser Weichen still
 * falsch geworden (EODHD wäre als OnVista abgerufen worden). Jetzt gibt es
 * genau eine Stelle; die switch-Anweisungen kommen bewusst ohne `default:`
 * aus, damit der Compiler bei einer künftigen fünften Quelle an jeder
 * fehlenden Stelle warnt.
 *
 * Header-only, bewusst ohne .cpp: zustandslose Zuordnung, gleiches Muster
 * wie NumberParser.h und ValueFormatter.h.
 */
namespace ShareApiSource {

/**
 * @brief Everything the refresh flow needs to know about one data source.
 */
struct Source
{
    QString                apiKey;               ///< Key from settings.ini, empty if none/not needed
    QString                apiKeyQueryName;      ///< Query parameter for the key; empty = X-API-KEY header
    QString                displayName;          ///< Name for messages ("EODHD", "Yahoo", …)
    bool                   requiresApiKey = false; ///< true: refresh is refused without a key
    bool                   supportsMarketPrice = false; ///< Source can deliver the current price
    bool                   supportsDailyValues = false; ///< Source can deliver daily values
    ParserLib::ParsingType marketPriceParsingType = ParserLib::ParsingType::OnVistaRealTime;
    ParserLib::ParsingType dailyValuesParsingType = ParserLib::ParsingType::OnVistaHistoryData;
};

/**
 * @brief Look up the data source for a share's parsing type.
 *
 * Regex keeps its pre-1.33.0 behaviour on purpose: for the current price it
 * was always fetched as OnVista real-time JSON (the old two-way switch fell
 * through to OnVista), and ShareApiUrl::buildDailyValuesUrl() rejects Regex
 * for daily values before any key is needed. Changing that is not part of
 * the EODHD block.
 *
 * EODHD only delivers daily values for now; the current price follows in a
 * later block (Nessies Entscheidung 11.12.2026).
 */
inline Source sourceFor(ShareParsingType type)
{
    const AppSettings& settings = AppSettings::instance();
    Source source;

    switch (type) {
    case ShareParsingType::Regex:
    case ShareParsingType::ApiOnVista:
        source.apiKey              = settings.apiKeyOnVista();
        source.displayName         = QStringLiteral("OnVista");
        source.supportsMarketPrice = true;
        source.supportsDailyValues = (type == ShareParsingType::ApiOnVista);
        source.marketPriceParsingType = ParserLib::ParsingType::OnVistaRealTime;
        source.dailyValuesParsingType = ParserLib::ParsingType::OnVistaHistoryData;
        return source;

    case ShareParsingType::ApiYahoo:
        source.apiKey              = settings.apiKeyYahoo();
        source.displayName         = QStringLiteral("Yahoo");
        source.supportsMarketPrice = true;
        source.supportsDailyValues = true;
        source.marketPriceParsingType = ParserLib::ParsingType::YahooRealTime;
        source.dailyValuesParsingType = ParserLib::ParsingType::YahooHistoryData;
        return source;

    case ShareParsingType::ApiEodhd:
        source.apiKey              = settings.apiKeyEodhd();
        source.apiKeyQueryName     = QStringLiteral("api_token");
        source.displayName         = QStringLiteral("EODHD");
        source.requiresApiKey      = true;
        source.supportsMarketPrice = false;
        source.supportsDailyValues = true;
        source.dailyValuesParsingType = ParserLib::ParsingType::EodhdHistoryData;
        return source;
    }
    return source;
}

// apiKeyFor() (bis v1.33.1: Schlüssel im Klartext für die Aktien-Dialoge)
// ist mit v1.34.0 entfallen. Die Dialoge zeigen nur noch "hinterlegt" /
// "fehlt" (DataSourceEditor::keyStateText(), Nessies Entscheidung
// 12.12.2026).

/// Platzhalter für den Schlüssel in Vorschau-URLs.
inline QString maskedKey() { return QStringLiteral("***"); }

/**
 * @brief Abruf-URL für Vorschauen, mit dem Schlüssel als "***" an der Stelle,
 * an die der Parser ihn setzt (v1.35.0, Nessies Wunsch 13.12.2026).
 *
 * Quellen mit Schlüssel als Abfrage-Parameter (EODHD: `api_token`) bekommen
 * ihn wie im Parser (`QUrlQuery::addQueryItem()`) hinten angehängt, z. B.
 * `…/eod/EUNL.XETRA?fmt=json&from=2025-12-13&api_token=***` — kopieren, `***`
 * durch den Schlüssel ersetzen, fertig (z. B. für curl). Quellen, die ihn als
 * Header `X-API-KEY` senden (Yahoo, OnVista), bekommen die URL unverändert;
 * den Hinweis dazu liefert previewKeyHint(). Der echte Schlüssel erscheint
 * nie.
 *
 * @param type  Quelle (Regex läuft beim Kurs über OnVista, siehe sourceFor()).
 * @param url   Abruf-URL ohne Schlüssel; leer bleibt leer.
 */
inline QString maskedPreviewUrl(ShareParsingType type, const QString& url)
{
    if (url.isEmpty())
        return url;
    const QString queryName = sourceFor(type).apiKeyQueryName;
    if (queryName.isEmpty())
        return url;
    const QChar separator = url.contains(QLatin1Char('?')) ? QLatin1Char('&') : QLatin1Char('?');
    return url + separator + queryName + QLatin1Char('=') + maskedKey();
}

/// Tooltip zur Vorschau: wo der Schlüssel beim Abruf steht.
inline QString previewKeyHint(ShareParsingType type)
{
    const QString queryName = sourceFor(type).apiKeyQueryName;
    if (!queryName.isEmpty())
        return QCoreApplication::translate("ShareApiSource",
            "Der API-Schlüssel steht beim Abruf als %1=%2 in der URL — zum Testen "
            "(z. B. mit curl) %2 durch den Schlüssel ersetzen.").arg(queryName, maskedKey());
    return QCoreApplication::translate("ShareApiSource",
        "Der API-Schlüssel wird nicht in der URL, sondern als Header gesendet — "
        "zum Testen: curl -H \"X-API-KEY: <Schlüssel>\" \"<URL>\"");
}

} // namespace ShareApiSource
