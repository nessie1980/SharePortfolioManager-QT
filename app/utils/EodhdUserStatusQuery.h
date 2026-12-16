// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../../libs/parser/src/Parser.h"

#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

/**
 * @brief Fragt einmal den EODHD-Nutzerstatus ab (`/api/user`, seit v1.37.0).
 *
 * Liefert die Zähler für die Zeile "EODHD-Status: ..." im Status-Log und die
 * Kontingent-Anzeige im Reiter EODHD. Der Aufruf kostet laut Nessies Test
 * (15.12.2026) keinen Abruf. Name und E-Mail des Kontos liest schon der
 * Parser nicht (ParserLib::ApiUserStatus).
 *
 * Kein Zustand außer dem laufenden Abruf: start() je Abfrage, Ergebnis über
 * finished(). Der Schlüssel kommt vom Aufrufer, damit die Klasse ohne
 * AppSettings testbar bleibt.
 *
 * Siehe ARCHITECTURE.md, "Ticker-Liste je ISIN (EODHD)".
 */
class EodhdUserStatusQuery : public QObject
{
    Q_OBJECT

public:
    /// Produktiv: eigener QNetworkAccessManager im Parser.
    explicit EodhdUserStatusQuery(QObject* parent = nullptr);

    /// Test-Naht: fremder QNetworkAccessManager (z. B. FakeNetworkAccessManager).
    explicit EodhdUserStatusQuery(QNetworkAccessManager* networkManager,
                                  QObject* parent = nullptr);

    /// URL ohne Schlüssel; der Parser hängt "api_token" an.
    static QUrl statusUrl();

    /**
     * @brief Abfrage starten.
     * @param apiKey  EODHD-Schlüssel; leer = keine Abfrage.
     * @return false ohne Schlüssel oder wenn schon eine Abfrage läuft.
     */
    bool start(const QString& apiKey);

    /// true, solange eine Abfrage läuft.
    bool isRunning() const { return m_running; }

signals:
    /**
     * @brief Abfrage beendet.
     * @param ok      true, wenn die Zähler gelesen werden konnten.
     * @param status  Zähler (nur bei @p ok gültig).
     */
    void finished(bool ok, const ParserLib::ApiUserStatus& status);

private slots:
    void onParserUpdated(const ParserLib::ParserInfoState& state);

private:
    ParserLib::Parser m_parser;
    bool              m_running = false;
};
