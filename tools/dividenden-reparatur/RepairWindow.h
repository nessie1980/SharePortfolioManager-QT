// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "ReceiptRunner.h"
#include "RepairSession.h"

#include "config/DocumentsConfig.h"

#include <QMainWindow>
#include <QSet>

class QComboBox;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QTableWidget;
class QTableWidgetItem;
class QTabWidget;

/**
 * @brief Hauptfenster der einmaligen Reparatur aus den Belegen.
 *
 * Zwei Reiter: "Dividenden: Ex-Tag und Depot" und "Stückzahlen" (mit der
 * Tabelle der Folgeänderungen). Ablauf: Prüfen (Datenbank nur lesend,
 * Belege über pdftotext) → Auswahl → Übernehmen (Sicherung, eine
 * Transaktion, CSV-Protokoll) → erneut prüfen.
 *
 * Siehe ARCHITECTURE.md, offener Punkt "Reparatur aus den Belegen".
 */
class RepairWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit RepairWindow(const QString& dbPath,
                          const QString& documentsRoot,
                          const QString& documentsXmlPath,
                          QWidget* parent = nullptr);

private slots:
    void onCheck();
    void onCancel();
    void onApply();
    void onRunnerProgress(int done, int total, const QString& currentPath);
    void onRunnerFinished(bool completed);
    void onVolumeItemChanged(QTableWidgetItem* item);
    void onDividendItemChanged(QTableWidgetItem* item);
    void applyDividendFilter();
    void applyVolumeFilter();

private:
    QWidget* buildPathRow(QLineEdit*& edit, const QString& value, bool directory,
                          const QString& filter);
    void setBusy(bool busy);
    void fillDividendTable();
    void fillVolumeTable();
    void refreshFollowUps();
    void updateSummary();
    QSet<int> selectedRows(QTableWidget* table) const;
    bool writeProtocol(const QString& path, const QSet<int>& dividendRows,
                       const QSet<int>& volumeRows, QString& error) const;
    void openDocumentOfRow(QTableWidget* table, int row);

    QLineEdit*    m_dbEdit        = nullptr;
    QLineEdit*    m_docRootEdit   = nullptr;
    QLineEdit*    m_xmlEdit       = nullptr;
    QLabel*       m_dbBanner      = nullptr;
    QPushButton*  m_checkButton   = nullptr;
    QPushButton*  m_cancelButton  = nullptr;
    QPushButton*  m_applyButton   = nullptr;
    QProgressBar* m_progress      = nullptr;
    QLabel*       m_status        = nullptr;
    QTabWidget*   m_tabs          = nullptr;

    QComboBox*    m_dividendFilter = nullptr;
    QTableWidget* m_dividendTable  = nullptr;

    QComboBox*    m_volumeFilter   = nullptr;
    QTableWidget* m_volumeTable    = nullptr;
    QLabel*       m_followUpWarning = nullptr;
    QTableWidget* m_followUpTable  = nullptr;

    DocumentsConfig m_config;
    ReceiptRunner   m_runner;
    RepairSession   m_session;
    QString         m_checkedDbPath;   ///< Datenbank des letzten Prüflaufs
    QList<InconsistentShare> m_inconsistent;
    bool            m_filling = false; ///< unterdrückt itemChanged beim Füllen
};
