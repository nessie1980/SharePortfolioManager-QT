// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "ReceiptFieldExtractor.h"

#include "core/DepotNumberNormalizer.h"
#include "utils/DocumentClassifier.h"
#include "utils/DocumentFieldValue.h"
#include "utils/NumberParser.h"

#include <QCoreApplication>

namespace {

QString tr(const char* text)
{
    return QCoreApplication::translate("ReceiptFieldExtractor", text);
}

} // namespace

QString ReceiptFieldExtractor::typeName(DocumentType type)
{
    switch (type) {
    case DocumentType::Buy:       return tr("Kauf");
    case DocumentType::Sale:      return tr("Verkauf");
    case DocumentType::Dividend:  return tr("Dividende");
    case DocumentType::Brokerage: return tr("Kosten");
    }
    return QString();
}

ReceiptFields ReceiptFieldExtractor::extract(const QString&         pdfText,
                                             const DocumentsConfig& config,
                                             DocumentType           expectedType)
{
    ReceiptFields fields;

    if (pdfText.trimmed().isEmpty()) {
        fields.failReason = tr("Beleg enthält keinen Text");
        return fields;
    }

    int depotIndex = -1;
    if (!DocumentClassifier::matchDepotIndex(pdfText, config, depotIndex)) {
        fields.failReason = tr("Bank/Depot im Beleg nicht erkannt");
        return fields;
    }

    const DepotEntry depot = config.entries().at(depotIndex);

    // Rückfall auf die erwartete Art wie in den Dialogen: nennt der Beleg
    // keine Kennung, gilt er als Beleg der Tabelle, aus der er kommt. Nur
    // eine POSITIV erkannte andere Art ist ein Widerspruch.
    const DocumentType type =
        DocumentClassifier::detectDocumentType(pdfText, depot, expectedType);
    if (type != expectedType) {
        fields.failReason = tr("Belegart passt nicht (Beleg ist %1, Eintrag ist %2)")
                                .arg(typeName(type), typeName(expectedType));
        return fields;
    }

    const DocumentEntry* docEntry = DocumentsConfig::findDocument(depot, type);
    if (!docEntry) {
        fields.failReason = tr("Keine Regeln für %1-Belege der Bank %2 in Documents.xml")
                                .arg(typeName(type), depot.bankName);
        return fields;
    }

    fields.recognized  = true;
    fields.depotNumber = DepotNumberNormalizer::normalize(depot.depotNumber.trimmed());

    const auto field = [&](const char* name) {
        return DocumentClassifier::extractFieldValue(
            pdfText, docEntry->regexList, QString::fromLatin1(name));
    };

    fields.depotNumberInReceipt =
        DepotNumberNormalizer::normalize(DocumentFieldValue::forTextField(field("DepotNumber")));

    fields.volumeRaw = field("Volume");
    if (!fields.volumeRaw.isEmpty()) {
        // Leerzeichen zusätzlich entfernen: einige Regeln fangen
        // "[0-9., ]" und damit gelegentlich ein Leerzeichen mit.
        QString numeric = DocumentFieldValue::forNumericField(fields.volumeRaw);
        numeric.remove(QLatin1Char(' '));
        bool ok = false;
        const double value = NumberParser::parse(numeric, &ok);
        fields.volumeValid = ok && value > 0.0;
        fields.volume      = fields.volumeValid ? value : 0.0;
    }

    fields.exDateRaw     = field("ExDate");
    fields.exDate        = DocumentFieldValue::toDate(fields.exDateRaw);
    fields.recordDateRaw = DocumentFieldValue::forTextField(field("RecordDate"));

    return fields;
}
