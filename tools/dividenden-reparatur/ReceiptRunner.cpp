// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "ReceiptRunner.h"

#include "utils/PdfTextExtractor.h"

#include <QFileInfo>
#include <QTimer>

ReceiptRunner::ReceiptRunner(QObject* parent)
    : QObject(parent)
    , m_extractor(new PdfTextExtractor(this))
{
    connect(m_extractor, &PdfTextExtractor::finished,
            this, &ReceiptRunner::onExtracted);
}

void ReceiptRunner::start(const QStringList& absolutePaths)
{
    m_results.clear();
    m_queue.clear();
    for (const QString& path : absolutePaths)
        if (!path.isEmpty() && !m_queue.contains(path))
            m_queue.append(path);

    m_total     = m_queue.size();
    m_running   = true;
    m_cancelled = false;
    m_current.clear();

    // Über die Ereignisschleife, damit der Aufrufer seine Verbindungen und
    // die Oberfläche fertig hat, bevor das erste Signal kommt.
    QTimer::singleShot(0, this, &ReceiptRunner::next);
}

void ReceiptRunner::cancel()
{
    m_cancelled = true;
}

void ReceiptRunner::next()
{
    if (m_cancelled) {
        m_extractor->cancel();
        m_running = false;
        emit finished(false);
        return;
    }

    while (!m_queue.isEmpty()) {
        m_current = m_queue.takeFirst();
        emit progress(m_total - m_queue.size() - 1, m_total, m_current);

        if (!QFileInfo::exists(m_current)) {
            m_results.insert(m_current, ReceiptText{ false, QString(),
                tr("Belegdatei nicht gefunden: %1").arg(m_current) });
            continue;
        }

        m_extractor->extract(m_current);
        return; // weiter in onExtracted()
    }

    m_running = false;
    emit progress(m_total, m_total, QString());
    emit finished(true);
}

void ReceiptRunner::onExtracted(bool success, const QString& text)
{
    if (success)
        m_results.insert(m_current, ReceiptText{ true, text, QString() });
    else
        m_results.insert(m_current, ReceiptText{ false, QString(),
            tr("Beleg konnte nicht gelesen werden (pdftotext): %1").arg(m_current) });

    // Nicht direkt next(): schlägt der Start von pdftotext fehl, meldet
    // PdfTextExtractor noch innerhalb von extract() — ein direkter Aufruf
    // würde sich dann über die ganze Liste hinweg verschachteln.
    QTimer::singleShot(0, this, &ReceiptRunner::next);
}
