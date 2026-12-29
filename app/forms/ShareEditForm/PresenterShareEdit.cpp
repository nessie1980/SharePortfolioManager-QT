// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "PresenterShareEdit.h"
#include "../../utils/ShareUpdateRules.h"
#include "../../utils/ShareApiUrl.h"
#include "../../utils/IsinValidator.h"
#include "../../utils/DailyValuesCurrency.h"

#include <QUuid>

// ── Constructor ───────────────────────────────────────────────────────────────

PresenterShareEdit::PresenterShareEdit(IViewShareEdit*  view,
                                       IModelShareEdit* model,
                                       const QString&   shareGuid,
                                       QObject*         parent)
    : QObject(parent)
    , m_view(view)
    , m_model(model)
    , m_shareGuid(shareGuid)
{
    loadAndPopulate();
}

// ── onSave ────────────────────────────────────────────────────────────────────

void PresenterShareEdit::onSave()
{
    const QString error = validateInput();
    if (!error.isEmpty()) {
        m_view->showError(error);
        return;
    }

    // Rebuild the ShareObject from the view's current field values,
    // keeping all fields that are not exposed in the edit form unchanged
    // by loading the original first and then overlaying the editable values.
    ShareObject share = m_model->loadShare(m_shareGuid);
    if (!share.isValid()) {
        m_view->showError(QObject::tr("Aktie konnte nicht geladen werden."));
        return;
    }

    share.setWkn(m_view->wkn().trimmed());
    // Nachgetragene ISIN normalisiert (v1.38.0); eine vorhandene ist im
    // Dialog nicht änderbar und kommt unverändert zurück.
    if (share.isin().trimmed().isEmpty())
        share.setIsin(IsinValidator::normalized(m_view->isin()));
    share.setName(m_view->name().trimmed());
    share.setShareType(m_view->shareType());
    share.setCurrency(QStringLiteral("EUR")); // currency kept from original for now

    // listingDate is stored in addDateTime for compatibility with the C# predecessor
    share.setAddDateTime(m_view->listingDate().toString(Qt::ISODate));

    share.setUpdateType(m_view->updateType());
    share.setMarketPriceParsingType(m_view->marketPriceParsingType());
    share.setMarketPriceUrl(m_view->marketPriceUrl().trimmed());
    share.setDailyValuesParsingType(m_view->dailyValuesParsingType());
    share.setDailyValuesUrl(m_view->dailyValuesUrl().trimmed());
    // v1.34.0: Kürzel gesetzt = Vorlage, leer = eigene URL. Die URL-Felder
    // oben bleiben dabei erhalten (Zurückstellen verliert nichts).
    share.setMarketPriceSymbol(m_view->marketPriceSymbol());
    share.setMarketPriceExtra(m_view->marketPriceExtra());
    share.setDailyValuesSymbol(m_view->dailyValuesSymbol());
    share.setDailyValuesExtra(m_view->dailyValuesExtra());
    // Währung der Tageswerte (v1.42.0): wird ein EODHD-Ticker der Liste
    // verwendet, gilt dessen Handelswährung; sonst die Auswahl im Dialog
    // (eigene URL, andere Quelle). Der Ticker selbst kommt allein aus dem Dialog.
    share.setDailyValuesCurrency(
        DailyValuesCurrency::forSavedShare(share, m_view->dailyValuesCurrency()));
    share.setDetailsWebSiteUrl(m_view->detailsWebsite().trimmed());

    if (!m_model->saveShare(share)) {
        m_view->showError(m_model->lastError());
        return;
    }

    m_view->acceptAndClose();
}

// ── onCancel ──────────────────────────────────────────────────────────────────

void PresenterShareEdit::onCancel()
{
    // Nothing to clean up — view handles the close itself.
}

// ── Sub-dialog signals ────────────────────────────────────────────────────────

void PresenterShareEdit::onEditBuys()
{
    emit openBuysRequested(m_shareGuid);
}

void PresenterShareEdit::onEditSales()
{
    emit openSalesRequested(m_shareGuid);
}

void PresenterShareEdit::onEditDividends()
{
    emit openDividendsRequested(m_shareGuid);
}

void PresenterShareEdit::onEditBrokerages()
{
    emit openBrokeragesRequested(m_shareGuid);
}

void PresenterShareEdit::onEditSplits()
{
    emit openSplitsRequested(m_shareGuid);
}

// ── loadAndPopulate ───────────────────────────────────────────────────────────

void PresenterShareEdit::loadAndPopulate()
{
    const ShareObject share = m_model->loadShare(m_shareGuid);
    if (!share.isValid()) {
        m_view->showError(QObject::tr("Aktie nicht gefunden."));
        return;
    }

    const double currentVolume = m_model->currentVolume(m_shareGuid);
    m_loadedUpdateType = share.updateType();

    m_view->loadShare(share);
    m_view->setFirstBuyDate(m_model->firstBuyDate(m_shareGuid));
    m_view->setCurrentVolume(currentVolume);

    // 06.08.2026: Muss NACH loadShare() laufen. loadShare() hakt den
    // gespeicherten Update-Typ an; würde die Sperre vorher gesetzt, hätte
    // setChecked() auf einem deaktivierten Radiobutton zwar trotzdem Wirkung,
    // die Reihenfolge wäre aber unnötig fragil.
    m_view->setDailyValuesRequired(
        ShareUpdateRules::requiresDailyValues(currentVolume));

    populateSummary();
}

// ── refreshSummary ────────────────────────────────────────────────────────────

void PresenterShareEdit::refreshSummary()
{
    populateSummary();
}

// ── populateSummary ───────────────────────────────────────────────────────────

void PresenterShareEdit::populateSummary()
{
    m_view->setTotalBuys(
        m_model->totalBuyValue(m_shareGuid),
        m_model->buyCount(m_shareGuid));

    m_view->setTotalSales(
        m_model->totalSaleValue(m_shareGuid),
        m_model->saleCount(m_shareGuid));

    m_view->setTotalProfitLoss(
        m_model->totalProfitLoss(m_shareGuid),
        m_model->saleCount(m_shareGuid));

    m_view->setTotalDividends(
        m_model->totalDividendValue(m_shareGuid),
        m_model->dividendCount(m_shareGuid));

    m_view->setTotalBrokerages(
        m_model->totalBrokerageValue(m_shareGuid),
        m_model->brokerageCount(m_shareGuid));

    // 08.08.2026 (Phase 3 der Aktiensplit-Behandlung): die Split-Zeile in
    // "Allgemein" zieht bei jedem Aufruf mit nach. Sie steht bewusst dort und
    // nicht in "Einnahmen / Ausgabe" — ein Split ist keine Geldbewegung,
    // sondern eine reine Stückelungsänderung.
    m_view->setSplitInfo(m_model->loadSplits(m_shareGuid));
}

// ── validateInput ─────────────────────────────────────────────────────────────

QString PresenterShareEdit::validateInput() const
{
    if (m_view->wkn().trimmed().isEmpty())
        return QObject::tr("WKN darf nicht leer sein.");
    if (m_view->name().trimmed().isEmpty())
        return QObject::tr("Name darf nicht leer sein.");

    // Nachgetragene ISIN (v1.38.0, Nessies Vorgabe G2): gleiche Prüfungen
    // wie in "Aktie hinzufügen". Leer bleiben darf sie — bestehende Papiere
    // ohne ISIN bleiben gültig, der Starthinweis meldet sie.
    const QString enteredIsin = m_view->isin().trimmed();
    if (!enteredIsin.isEmpty()
        && m_model->loadShare(m_shareGuid).isin().trimmed().isEmpty()) {
        if (!IsinValidator::isValid(enteredIsin))
            return IsinValidator::errorText(enteredIsin);
        if (m_model->isinUsedByOtherShare(IsinValidator::normalized(enteredIsin), m_shareGuid))
            return QObject::tr("Die ISIN \"%1\" ist bereits im Portfolio vorhanden.")
                       .arg(IsinValidator::normalized(enteredIsin));
    }

    // 06.08.2026: Zweite Verteidigungslinie hinter setDailyValuesRequired().
    // Die View sperrt die unzulässigen Radiobuttons nur — ohne diese Prüfung
    // käme ein gespeicherter, jetzt unzulässiger Wert unverändert zurück in
    // die Datenbank.
    //
    // Geprüft wird ausschliesslich die AKTIVE Änderung: ein unveränderter
    // Altbestandswert darf mitgespeichert werden. Andernfalls liesse sich an
    // einer Aktie mit Bestand und Update-Typ "Keine" gar nichts mehr ändern,
    // auch keine Namenskorrektur — und für ein delistetes Papier, das keine
    // Quelle mehr führt, gäbe es überhaupt keinen Ausweg ausser dem Verkauf.
    // Der Weg bleibt eine Einbahnstrasse: "Beide"/"Tages-Werte" sind wählbar,
    // zurück auf "Markt-Preis"/"Keine" kommt man bei Bestand nicht mehr.
    const ShareUpdateType selected = m_view->updateType();
    if (selected != m_loadedUpdateType
        && !ShareUpdateRules::isUpdateTypeAllowed(
               selected, m_model->currentVolume(m_shareGuid)))
    {
        return QObject::tr(
            "Diese Aktie hat Anteile im Bestand und muss deshalb Tageswerte "
            "abrufen. Ohne Tageswert-Historie fehlt ihr die Kurshistorie und "
            "sie wird aus dem Depotwert-Chart ausgeschlossen.\n\n"
            "Bitte \"Beide\" oder \"Tages-Werte\" wählen.");
    }

    // Datenquellen (v1.34.0): geprüft wird nur der Vorlagen-Modus. Eine
    // eigene URL wurde hier nie verlangt — eine Aktie mit leerer Altbestands-
    // URL bleibt bearbeitbar, wie bisher.
    if (!m_view->marketPriceUsesOwnUrl()) {
        const QString error = ShareApiUrl::checkTemplateInput(
            m_view->marketPriceParsingType(), ShareApiUrl::Usage::MarketPrice,
            m_view->marketPriceSymbol(), m_view->marketPriceExtra());
        if (!error.isEmpty())
            return error;
    }
    if (!m_view->dailyValuesUsesOwnUrl()) {
        const QString error = ShareApiUrl::checkTemplateInput(
            m_view->dailyValuesParsingType(), ShareApiUrl::Usage::DailyValues,
            m_view->dailyValuesSymbol(), m_view->dailyValuesExtra());
        if (!error.isEmpty())
            return error;
    }

    return QString();
}
