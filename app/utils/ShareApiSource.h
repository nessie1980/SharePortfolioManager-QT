// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareObject.h"
#include "../config/AppSettings.h"

// Relativ eingebunden wie in MainWindow.h: die Dialog-Testziele in
// tests/forms linken die Parser-Bibliothek nicht, brauchen hier aber nur
// den Aufzählungstyp ParserLib::ParsingType aus dem reinen Header.
#include "../../libs/parser/src/DataTypes.h"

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

/**
 * @brief API key shown (read-only) in the share dialogs for @p type.
 *
 * Empty for Regex — there is no key for web scraping, the field is cleared.
 */
inline QString apiKeyFor(ShareParsingType type)
{
    return type == ShareParsingType::Regex ? QString() : sourceFor(type).apiKey;
}

} // namespace ShareApiSource
