// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareObject.h"

#include <QString>
#include <QStringList>

/**
 * @brief Währung der Tageswerte-Quelle eines Papiers aus der Ticker-Liste
 * (seit v1.42.0).
 *
 * Die EODHD-Antwort für Tageswerte nennt keine Währung; die Ticker-Liste
 * (`share_tickers.currency`) kennt sie für jeden gefundenen Ticker. Diese
 * Klasse überträgt sie in `shares.daily_values_currency`:
 *
 * - beim Speichern eines Papiers in "Aktie hinzufügen" / "Aktie editieren"
 *   (forSavedShare()),
 * - beim Umstellen eines Tickers im Reiter EODHD (TickerListPanel),
 * - einmalig für bestehende Papiere, deren Spalte noch leer ist
 *   (assignMissing(), Nessies Entscheidung W8 vom 29.12.2026).
 *
 * Der Ticker selbst wird nie angefasst. Ist die Währung in der Liste
 * unbekannt, wird nichts geraten. Gespeichert wird EUR als leerer Wert
 * (NULL), wie in Portfolios, die die Spalte erst per Migration bekommen
 * haben. Siehe ARCHITECTURE.md, "Tageswerte in Fremdwährung".
 */
class DailyValuesCurrency
{
public:
    /// Ergebnis von assignMissing().
    struct AssignResult
    {
        QStringList assigned;  ///< "Name (USD)" je Papier, dessen Währung gesetzt wurde
        QStringList unknown;   ///< Namen der Papiere, deren Währung die Liste nicht kennt
        bool        ok = true; ///< false, wenn ein Papier nicht gespeichert werden konnte
    };

    /// Form für `shares.daily_values_currency`: EUR und leer werden leer, sonst wie gelistet.
    static QString storedForm(const QString& currency);

    /// true, wenn die Tageswerte des Papiers über EODHD mit Kürzel (aus der Ticker-Liste) kommen.
    static bool usesEodhdTicker(const ShareObject& share);

    /**
     * @brief Währung des gespeicherten EODHD-Kürzels laut Ticker-Liste.
     * @param share  Papier (ISIN und Tageswerte-Kürzel).
     * @param known  Wird true, wenn die Liste den Ticker mit einer Währung kennt.
     * @return storedForm() der gelisteten Währung; leer, wenn unbekannt oder EUR.
     */
    static QString fromTickerList(const ShareObject& share, bool* known);

    /**
     * @brief Währung, die beim Speichern von @p share gilt.
     *
     * Kommen die Tageswerte über EODHD mit einem Ticker der Liste, gilt dessen
     * Währung. Sonst (eigene URL, andere Quelle, Ticker nicht in der Liste)
     * gilt @p fallback — in den Dialogen die Auswahl "Währung", im Reiter
     * EODHD die bisherige Angabe.
     */
    static QString forSavedShare(const ShareObject& share, const QString& fallback);

    /**
     * @brief Leere Währung bestehender EODHD-Papiere aus der Ticker-Liste
     * setzen (W8). Ändert nur Papiere ohne Angabe und nur auf eine
     * Fremdwährung; EUR bleibt leer.
     */
    static AssignResult assignMissing();
};
