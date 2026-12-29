// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../../libs/parser/src/Parser.h"

#include <QDate>
#include <QMap>
#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

/**
 * @brief Fragt einmal die EODHD-Devisenkurse einer Währung ab (seit v1.42.0).
 *
 * Gleicher Aufruf wie die Tageswerte einer Aktie (`/api/eod/EURUSD.FOREX`,
 * Parser-Typ EodhdHistoryData); verwendet wird nur der Schlusskurs je Tag,
 * ungerundet aus der Rohantwort (der Parser rundet Tageswerte auf zwei
 * Nachkommastellen).
 * Die URL baut der Aufrufer mit ShareApiUrl::buildFxRatesUrl(), den
 * Schlüssel gibt er mit, damit die Klasse ohne AppSettings testbar bleibt.
 * Kein Zustand außer dem laufenden Abruf: start() je Abfrage, Ergebnis über
 * finished(). Gleiches Muster wie EodhdUserStatusQuery.
 *
 * Siehe ARCHITECTURE.md, "Tageswerte in Fremdwährung".
 */
class FxRateQuery : public QObject
{
    Q_OBJECT

public:
    /// Produktiv: eigener QNetworkAccessManager im Parser.
    explicit FxRateQuery(QObject* parent = nullptr);

    /// Test-Naht: fremder QNetworkAccessManager (z. B. FakeNetworkAccessManager).
    explicit FxRateQuery(QNetworkAccessManager* networkManager, QObject* parent = nullptr);

    /**
     * @brief Abfrage starten.
     *
     * Kommt die Abfrage über die Vorbedingungen hinaus, meldet sie sich immer
     * genau einmal über finished() — auch wenn der Parser schon beim Start
     * scheitert.
     *
     * @param url              Anfrage-URL ohne Schlüssel (ShareApiUrl::buildFxRatesUrl()).
     * @param apiKey           EODHD-Schlüssel.
     * @param apiKeyQueryName  Name des Schlüssel-Parameters ("api_token").
     * @param baseCurrency     Basiswährung, wird mit finished() zurückgegeben.
     * @return false ohne Schlüssel, mit ungültiger URL oder wenn schon eine
     *         Abfrage läuft (dann kommt kein finished()).
     */
    bool start(const QUrl& url, const QString& apiKey, const QString& apiKeyQueryName,
               const QString& baseCurrency);

    /// true, solange eine Abfrage läuft.
    bool isRunning() const { return m_running; }

signals:
    /**
     * @brief Abfrage beendet.
     * @param ok            true, wenn die Antwort gelesen werden konnte (auch ohne Kurse).
     * @param baseCurrency  Basiswährung aus start().
     * @param rates         Schlusskurs je Tag (nur Kurse > 0), leer bei Fehler.
     * @param state         Letzter Parser-Zustand, für die Fehlermeldung.
     */
    void finished(bool ok, const QString& baseCurrency, const QMap<QDate, double>& rates,
                  const ParserLib::ParserInfoState& state);

private slots:
    void onParserUpdated(const ParserLib::ParserInfoState& state);

private:
    ParserLib::Parser m_parser;
    QString           m_baseCurrency;
    bool              m_running = false;
};
