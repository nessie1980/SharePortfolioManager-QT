// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../../libs/parser/src/Parser.h"
#include "ExchangeCatalog.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

/**
 * @brief Lädt die Börsenliste von EODHD (`/api/exchanges-list`, seit v1.39.0)
 * und speichert sie im ExchangeCatalog.
 *
 * Gleiches Muster wie EodhdUserStatusQuery: Schlüssel vom Aufrufer, Test-Naht
 * für einen fremden QNetworkAccessManager, eine Abfrage zur Zeit. Der
 * Aufruf kostet bei EODHD einen Abruf (Nessies Test, 17.12.2026); geladen
 * wird deshalb nur auf Wunsch des Benutzers (Knopf im Reiter EODHD bzw. Startfrage).
 */
class EodhdExchangeListQuery : public QObject
{
    Q_OBJECT

public:
    explicit EodhdExchangeListQuery(QObject* parent = nullptr);
    explicit EodhdExchangeListQuery(QNetworkAccessManager* networkManager,
                                    QObject* parent = nullptr);

    /// URL ohne Schlüssel; der Parser hängt "api_token" an.
    static QUrl listUrl();

    /**
     * @brief Abfrage starten; das Ergebnis wird bei Erfolg sofort gespeichert.
     * @return false ohne Schlüssel oder wenn schon eine Abfrage läuft.
     */
    bool start(const QString& apiKey);

    bool isRunning() const { return m_running; }

    /// Meldung für Status-Log bzw. Reiter aus dem Ergebnis von finished().
    static QString describe(bool ok, int count, const QString& error);

signals:
    /**
     * @brief Abfrage beendet.
     * @param ok     true, wenn die Liste gelesen und gespeichert wurde.
     * @param count  Anzahl der Börsen (bei ok).
     * @param error  Grund bei !ok (ohne Schlüssel).
     */
    void finished(bool ok, int count, const QString& error);

private slots:
    void onParserUpdated(const ParserLib::ParserInfoState& state);

private:
    void init();

    ParserLib::Parser m_parser;
    bool              m_running = false;
};
