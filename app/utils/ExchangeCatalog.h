// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareTicker.h"

#include <QDateTime>
#include <QList>
#include <QString>

/**
 * @brief Börsenliste von EODHD als Datei der Installation (seit v1.39.0).
 *
 * Hält die Antwort von `/api/exchanges-list` (Code, voller Name, MIC, Land,
 * Währung) und liefert daraus die ausgeschriebenen Börsennamen für die
 * Tooltips der Ticker (Nessies Wunsch 16.12.2026). Gespeichert wird sie als
 * `eodhd-exchanges.json` neben der settings.ini — sie gehört wie Schlüssel
 * und Warnschwelle zur Installation, nicht zum Portfolio, und ist deshalb
 * auch ohne geöffnetes Portfolio da.
 *
 * Die Namen sind englisch, wie EODHD sie liefert; die Übersetzung ist ein
 * offener Punkt ("Börsennamen auf Deutsch"). Einige Codes bündeln mehrere
 * Handelsplätze (z. B. "US": NASDAQ, NYSE, OTC).
 *
 * Keine Netzabfrage hier (siehe EodhdExchangeListQuery); die Klasse liest und
 * schreibt nur die Datei. Ein Exemplar je Prozess (instance()), beim ersten
 * Zugriff aus der Datei geladen. Tests setzen den Pfad mit setFilePath().
 *
 * Siehe ARCHITECTURE.md, "Ticker-Liste je ISIN (EODHD)".
 */
class ExchangeCatalog
{
public:
    /// Eine Börse der Liste.
    struct Entry
    {
        QString code;           ///< Börsencode wie in den Tickern, z. B. "XETRA"
        QString name;           ///< Voller Name laut EODHD (englisch)
        QString operatingMic;   ///< MIC(s) nach ISO 10383, kommagetrennt; kann leer sein
        QString country;        ///< Land laut EODHD
        QString currency;       ///< Standardwährung der Börse
    };

    /// Dateiname neben der settings.ini.
    static QString fileName() { return QStringLiteral("eodhd-exchanges.json"); }

    /// Das Exemplar des Prozesses.
    static ExchangeCatalog& instance();

    /// Pfad neben der settings.ini (AppSettings::settingsPath()); leer ohne INI.
    static QString defaultFilePath();

    /// Pfad der Datei; setzt den geladenen Stand zurück (Tests, Wechsel der INI).
    void setFilePath(const QString& path);

    /// Aktueller Pfad (Standard: defaultFilePath()).
    QString filePath() const;

    /// true, wenn die Datei vorhanden ist (Startfrage, Nessies Vorgabe 17.12.2026).
    bool fileExists() const;

    /**
     * @brief Liste speichern und übernehmen.
     * @param entries    Börsen, z. B. aus EodhdExchangeListQuery.
     * @param fetchedAt  Zeitpunkt des Abrufs (UTC).
     * @return false, wenn die Datei nicht geschrieben werden konnte.
     */
    bool save(const QList<Entry>& entries, const QDateTime& fetchedAt);

    /// Datei neu einlesen; false, wenn sie fehlt oder kein gültiges JSON ist.
    bool reload();

    /// Anzahl der Börsen (0 = keine Liste).
    int size() const;

    /// Zeitpunkt des Abrufs der gespeicherten Liste (ungültig ohne Liste).
    QDateTime fetchedAt() const;

    /// Börse zum Code (ohne Rücksicht auf Groß-/Kleinschreibung) oder nullptr.
    const Entry* find(const QString& code) const;

    /**
     * @brief Ausgeschriebener Name der Börse für Anzeigen.
     * @return Name aus der Liste; sonst der Code mit Hinweis, dass die Liste
     *         fehlt bzw. die Börse nicht darin steht.
     */
    QString exchangeLabel(const QString& code) const;

    /**
     * @brief Tooltip eines Tickers (Nessies Vorgabe 16.12.2026):
     * @code
     * EUNL.XETRA
     * Börse: XETRA Stock Exchange
     * Währung: EUR · Art: ETF
     * Letzter Schlusskurs: 124,33 (15.12.2026)
     * @endcode
     * Die letzte Zeile nur, wenn die Suche einen Schlusskurs mit Datum lieferte.
     */
    QString tickerTooltip(const ShareTicker& ticker) const;

    /// "Börsenliste: 72 Börsen, Stand 17.12.2026" bzw. "Börsenliste: nicht geladen".
    QString statusText() const;

private:
    ExchangeCatalog() = default;
    void ensureLoaded() const;

    QString                 m_filePath;           ///< leer = defaultFilePath()
    mutable bool            m_loaded = false;
    mutable QString         m_loadedPath;         ///< Pfad, aus dem m_entries stammt
    mutable QList<Entry>    m_entries;
    mutable QDateTime       m_fetchedAt;
};
