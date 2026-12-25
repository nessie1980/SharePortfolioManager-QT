// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "config/DocumentsConfig.h"

#include <QDate>
#include <QString>

/**
 * @brief Die Felder eines Belegs, die die Reparatur braucht.
 *
 * Ergebnis von ReceiptFieldExtractor::extract(). Rohwerte UND gelesene
 * Werte, damit die Oberfläche bei einem Fehlschlag zeigen kann, was im Beleg
 * stand.
 */
struct ReceiptFields
{
    /// true, wenn Depot und Belegart erkannt wurden und Regeln vorliegen.
    bool    recognized = false;

    /// Grund, wenn recognized == false (für die Spalte "Grund").
    QString failReason;

    /// Depotnummer des erkannten Depots (`BankIdentifierValue` aus
    /// Documents.xml). Damit ist sie per Konstruktion ein eingerichtetes
    /// Depot.
    QString depotNumber;

    /// Feld "DepotNumber" aus dem Beleg, falls die Regeln es kennen. Dient
    /// nur der Gegenprobe gegen depotNumber.
    QString depotNumberInReceipt;

    QString volumeRaw;            ///< Feld "Volume", roh
    bool    volumeValid = false;  ///< volumeRaw ließ sich als Zahl > 0 lesen
    double  volume      = 0.0;    ///< gelesene Stückzahl

    QString exDateRaw;            ///< Feld "ExDate", roh (nur Dividenden)
    QDate   exDate;               ///< gelesener Ex-Tag, ungültig wenn keiner
    QString recordDateRaw;        ///< Feld "RecordDate" (Schlusstag), roh
};

/**
 * @brief Liest aus dem Text eines Belegs die Felder, die die Reparatur
 * braucht — auf demselben Weg wie die Dialoge der Hauptanwendung.
 *
 * Zustandslos und datenbankfrei. Der PDF-Text kommt als Parameter herein
 * (gelesen von PdfTextExtractor), die Regeln aus Documents.xml als
 * DocumentsConfig. Dadurch gilt für die Reparatur keine eigene Regel:
 * Depot über DocumentClassifier::matchDepotIndex(), Belegart über
 * DocumentClassifier::detectDocumentType() mit der erwarteten Art als
 * Rückfall (wie im Dialog), Felder über
 * DocumentClassifier::extractFieldValue(), Zahlen über
 * DocumentFieldValue::forNumericField() und NumberParser, Daten über
 * DocumentFieldValue::toDate().
 *
 * Siehe ARCHITECTURE.md, offener Punkt "Reparatur aus den Belegen".
 */
class ReceiptFieldExtractor
{
public:
    ReceiptFieldExtractor() = delete;

    /**
     * @brief Liest die Felder aus @p pdfText.
     *
     * @param pdfText      Text des Belegs (pdftotext).
     * @param config       Geladene Documents.xml.
     * @param expectedType Belegart, die zur Tabelle des Eintrags passt
     *                     (Kauf, Verkauf, Dividende).
     * @return Felder; bei recognized == false steht der Grund in failReason.
     *         Eine positiv als andere Art erkannte Belegart gilt als nicht
     *         erkannt ("Belegart passt nicht").
     */
    static ReceiptFields extract(const QString&         pdfText,
                                 const DocumentsConfig& config,
                                 DocumentType           expectedType);

    /// Anzeigename einer Belegart ("Kauf", "Verkauf", ...).
    static QString typeName(DocumentType type);
};
