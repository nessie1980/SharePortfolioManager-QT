// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../../libs/parser/src/Parser.h"
#include "../repositories/ShareTickerRepository.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

class QNetworkAccessManager;

/**
 * @brief Lauf der EODHD-Ticker-Suche über mehrere ISINs (seit v1.37.0).
 *
 * Fragt `/api/search/{ISIN}` für eine ISIN nach der anderen ab und speichert
 * jedes Ergebnis sofort über ShareTickerRepository::replaceForIsin() — ein
 * abgebrochener Lauf verliert nichts. Welche ISINs in welcher Reihenfolge
 * dran sind, entscheidet der Aufrufer (TickerCatalog::isinsToSearch()).
 *
 * Ende eines Laufs (Nessies Festlegungen 15.12.2026):
 * - alle ISINs abgefragt: StopReason::Completed;
 * - "Abbrechen": die laufende Anfrage wird noch fertig und gespeichert,
 *   danach Cancelled;
 * - HTTP 402 oder 429: Kontingent erschöpft, QuotaExhausted. Die offenen
 *   ISINs bleiben ungesucht und sind beim nächsten Lauf wieder dran;
 * - jeder andere Fehler beendet den Lauf mit Error (wie "Alle
 *   aktualisieren": wann immer eine Anfrage fehlschlägt, wird abgebrochen).
 *
 * Kein gespeichertes Kürzel wird geändert; das bleibt dem Benutzer.
 * Der Schlüssel kommt vom Aufrufer, damit die Klasse ohne AppSettings
 * testbar bleibt. Siehe ARCHITECTURE.md, "Ticker-Liste je ISIN (EODHD)".
 */
class TickerListUpdater : public QObject
{
    Q_OBJECT

public:
    /// Anbieter-Kennung in share_tickers / share_ticker_searches.
    static constexpr const char* kProvider = "EODHD";

    /// Warum ein Lauf endete.
    enum class StopReason {
        Completed,       ///< alle ISINs abgefragt
        Cancelled,       ///< vom Benutzer abgebrochen
        QuotaExhausted,  ///< EODHD lehnt ab: Kontingent erschöpft (HTTP 402/429)
        Error            ///< anderer Fehler (Netz, Schlüssel, Antwort, Speichern)
    };

    /// Ergebnis eines Laufs.
    struct Result
    {
        int        total = 0;   ///< ISINs im Lauf
        int        done  = 0;   ///< davon abgefragt und gespeichert
        int        found = 0;   ///< davon mit mindestens einem Ticker
        int        none  = 0;   ///< davon ohne Treffer
        StopReason reason = StopReason::Completed;
        QString    errorText;   ///< Grund bei Error (ohne Schlüssel)
        QString    failedIsin;  ///< ISIN, bei der der Lauf endete (Error/QuotaExhausted)

        int open() const { return total - done; }   ///< noch nicht abgefragt
    };

    /// Produktiv: eigener QNetworkAccessManager im Parser.
    explicit TickerListUpdater(QObject* parent = nullptr);

    /// Test-Naht: fremder QNetworkAccessManager (z. B. FakeNetworkAccessManager).
    explicit TickerListUpdater(QNetworkAccessManager* networkManager,
                               QObject* parent = nullptr);

    /// Such-URL einer ISIN ohne Schlüssel; der Parser hängt "api_token" an.
    static QUrl searchUrl(const QString& isin);

    /**
     * @brief Lauf starten.
     * @param isins   ISINs in Abfrage-Reihenfolge (leere werden übersprungen).
     * @param apiKey  EODHD-Schlüssel.
     * @return false, wenn schon ein Lauf läuft, kein Schlüssel da ist oder
     *         die Liste leer ist. Dann kommt kein finished().
     */
    bool start(const QStringList& isins, const QString& apiKey);

    /// Lauf nach der laufenden Anfrage beenden (StopReason::Cancelled).
    void cancel();

    /// true, solange ein Lauf läuft.
    bool isRunning() const { return m_running; }

    /// Fortschritts- bzw. Ergebnistext für Reiter und Status-Log.
    static QString describe(const Result& result);

signals:
    /// Vor jeder Anfrage: @p done bereits erledigt von @p total, jetzt @p isin.
    void progress(int done, int total, const QString& isin);

    /// Nach jeder gespeicherten ISIN (@p hits = Anzahl Ticker, 0 = keine Treffer).
    void isinSearched(const QString& isin, int hits);

    /// Lauf beendet.
    void finished(const TickerListUpdater::Result& result);

private slots:
    void onParserUpdated(const ParserLib::ParserInfoState& state);

private:
    void init();
    void startNext();
    void stop(StopReason reason, const QString& errorText = {});

    ParserLib::Parser     m_parser;
    ShareTickerRepository m_repository;
    QStringList           m_queue;
    QString               m_apiKey;
    QString               m_currentIsin;
    Result                m_result;
    bool                  m_running         = false;
    bool                  m_cancelRequested = false;
};
