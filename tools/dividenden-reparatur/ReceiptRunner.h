// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

class PdfTextExtractor;

/// Ergebnis für eine Belegdatei.
struct ReceiptText
{
    bool    ok = false;
    QString text;
    QString error;   ///< Grund, wenn ok == false
};

/**
 * @brief Liest eine Liste von Belegen nacheinander über PdfTextExtractor
 * (pdftotext).
 *
 * Nacheinander, weil PdfTextExtractor einen laufenden Aufruf abbricht, wenn
 * ein neuer kommt (für die Dialoge gewollt). Jede Datei wird genau einmal
 * gelesen, auch wenn mehrere Einträge auf sie verweisen. Abbrechbar.
 */
class ReceiptRunner : public QObject
{
    Q_OBJECT

public:
    explicit ReceiptRunner(QObject* parent = nullptr);

    /// Startet den Lauf über @p absolutePaths (Dubletten werden entfernt).
    void start(const QStringList& absolutePaths);

    /// Bricht nach dem laufenden Beleg ab; finished(false) folgt.
    void cancel();

    bool isRunning() const { return m_running; }

    /// Ergebnisse, Schlüssel ist der absolute Pfad.
    const QHash<QString, ReceiptText>& results() const { return m_results; }

signals:
    void progress(int done, int total, const QString& currentPath);
    void finished(bool completed);

private slots:
    void onExtracted(bool success, const QString& text);

private:
    void next();

    PdfTextExtractor*           m_extractor = nullptr;
    QStringList                 m_queue;
    QString                     m_current;
    int                         m_total     = 0;
    bool                        m_running   = false;
    bool                        m_cancelled = false;
    QHash<QString, ReceiptText> m_results;
};
