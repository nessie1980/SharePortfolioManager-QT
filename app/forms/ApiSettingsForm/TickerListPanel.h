// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../../utils/TickerCatalog.h"
#include "../../../libs/parser/src/DataTypes.h"

#include <QGroupBox>
#include <QString>
#include <QStringList>

class EodhdUserStatusQuery;
class QLabel;
class QNetworkAccessManager;
class QPushButton;
class QSpinBox;
class QTableWidget;
class TickerListUpdater;

/**
 * @brief Gruppe "Ticker-Liste" im Reiter EODHD des Dialogs "API-Einstellungen"
 * (seit v1.37.0).
 *
 * Zeigt das EODHD-Kontingent, die Warnschwelle für das Zusatz-Kontingent,
 * eine Übersicht aller Papiere des geöffneten Portfolios mit ihrem
 * Suchstand und startet die Ticker-Suche in Etappen ("Offene aktualisieren",
 * "Alle neu abfragen"). Gewählt wird hier nichts — das geschieht in den
 * Aktien-Dialogen (Schritt 3); die Übersicht hat deshalb keinen Doppelklick
 * (Nessies Vorgabe F4, 15.12.2026).
 *
 * Ohne geöffnetes Portfolio sind Übersicht und Lauf-Knöpfe gesperrt;
 * Kontingent und Warnschwelle bleiben nutzbar, weil sie zur Installation
 * gehören (H3, 16.12.2026).
 *
 * Netzwerk: Abfragen laufen erst nach startServices(). Der Dialog ruft es
 * nicht selbst auf — MainWindow tut es (nur wenn die EODHD-Abfragen
 * freigeschaltet sind, siehe MainWindow::setEodhdStatusQueryEnabled()),
 * Tests mit einem FakeNetworkAccessManager. So geht kein Test ungewollt ins
 * echte Netz.
 *
 * Siehe ARCHITECTURE.md, "Ticker-Liste je ISIN (EODHD)".
 */
class TickerListPanel : public QGroupBox
{
    Q_OBJECT

public:
    /**
     * @param portfolioOpen  true, wenn ein Portfolio geöffnet ist.
     * @param parent         Parent widget.
     */
    explicit TickerListPanel(bool portfolioOpen, QWidget* parent = nullptr);

    /**
     * @brief Abfragen freischalten und das Kontingent einmal abfragen.
     * @param networkManager  Fremder QNetworkAccessManager (Tests) oder
     *                        nullptr für eigene (Produktiv).
     */
    void startServices(QNetworkAccessManager* networkManager = nullptr);

    /// true nach startServices().
    bool servicesStarted() const { return m_servicesStarted; }

    /// Schlüssel, mit dem abgefragt wird (Feld im Reiter, ggf. ungespeichert).
    void setApiKey(const QString& apiKey);

    /**
     * @brief Lauf starten.
     * @param scope  Offene oder alle ISINs.
     * @return false, wenn nichts zu tun ist oder ein Lauf nicht möglich ist
     *         (kein Portfolio, keine Abfragen, kein Schlüssel, Lauf läuft);
     *         die Ergebniszeile sagt dann, warum.
     */
    bool startRun(TickerCatalog::SearchScope scope);

    /// Laufenden Lauf nach der aktuellen ISIN beenden.
    void cancelRun();

    /// true, solange ein Lauf läuft.
    bool isRunning() const;

    /// Eingestellte Warnschwelle (gespeichert wird mit "Speichern" des Dialogs).
    qint64 extraLimitWarning() const;

    /// Ergebniszeilen der beendeten Läufe, für das Status-Log nach dem Dialog.
    QStringList runSummaries() const { return m_runSummaries; }

    /// Übersicht neu aus der Datenbank laden.
    void reloadOverview();

    /**
     * @brief Übersicht des geöffneten Portfolios aus der Datenbank (EODHD).
     *
     * Gemeinsam für diese Gruppe und den Starthinweis in MainWindow
     * (v1.37.0). Liest alle Aktien, den Suchstand und die gespeicherten
     * Ticker-Listen; Logik in TickerCatalog::overview().
     */
    static TickerCatalog::Overview loadOverview();

    /// Zuletzt geladene Übersicht (für Tests und den Dialog).
    const TickerCatalog::Overview& overview() const { return m_overview; }

signals:
    /// Ein Lauf hat begonnen (true) bzw. ist beendet (false).
    void runningChanged(bool running);

private:
    void queryQuota();
    void onQuotaQueried(bool ok, const ParserLib::ApiUserStatus& status);
    void showQuota();
    void updateButtons();
    void setRunText(const QString& text, int colorIndex = 1);

    bool m_portfolioOpen   = false;
    bool m_servicesStarted = false;
    QString m_apiKey;

    // Letzter bekannter Kontingent-Stand (für Anzeige und Vorab-Warnung).
    bool m_quotaKnown  = false;
    bool m_quotaOk     = false;
    int  m_quotaUsed   = 0;
    int  m_quotaDaily  = 0;
    qint64 m_quotaExtra = 0;

    TickerCatalog::Overview m_overview;
    QStringList             m_runSummaries;
    QString                 m_runNote;   ///< Vorab-Hinweis zum Kontingent während eines Laufs

    EodhdUserStatusQuery* m_quotaQuery = nullptr;
    TickerListUpdater*    m_updater    = nullptr;

    QLabel*       m_quotaLabel     = nullptr;
    QSpinBox*     m_thresholdSpin  = nullptr;
    QLabel*       m_summaryLabel   = nullptr;
    QTableWidget* m_table          = nullptr;
    QPushButton*  m_btnUpdateOpen  = nullptr;
    QPushButton*  m_btnUpdateAll   = nullptr;
    QPushButton*  m_btnCancelRun   = nullptr;
    QLabel*       m_runLabel       = nullptr;
};
