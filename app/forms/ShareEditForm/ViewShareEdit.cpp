// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "ViewShareEdit.h"
#include "../../utils/ValueFormatter.h"
#include "PresenterShareEdit.h"
#include "ModelShareEdit.h"
#include "../../IconProvider.h"
#include "../../config/AppSettings.h"
#include "../../widgets/DataSourceEditor.h"
#include "../UiConstants.h"

// ── BuysForm ──────────────────────────────────────────────────────────────────
#include "../BuysForm/ViewBuyEdit.h"
#include "../BuysForm/PresenterBuyEdit.h"

// ── SalesForm ─────────────────────────────────────────────────────────────────
#include "../SalesForm/ViewSaleEdit.h"
#include "../SalesForm/PresenterSaleEdit.h"

// ── DividendForm ──────────────────────────────────────────────────────────────
#include "../DividendForm/ViewDividendEdit.h"
#include "../DividendForm/PresenterDividendEdit.h"

// ── BrokeragesForm ────────────────────────────────────────────────────────────
#include "../BrokeragesForm/ViewBrokerageEdit.h"
#include "../BrokeragesForm/PresenterBrokerageEdit.h"

// ── ShareSplitsForm ───────────────────────────────────────────────────────────
#include "../ShareSplitsForm/ViewShareSplitEdit.h"
#include "../ShareSplitsForm/PresenterShareSplitEdit.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QRadioButton>
#include "../OwnMessageBoxForm/OwnMessageBox.h"
#include <QLocale>
#include <QSizePolicy>
#include <QStringList>
#include <QTimer>
#include <QClipboard>
#include <QGuiApplication>

// ── Constructor ───────────────────────────────────────────────────────────────

ViewShareEdit::ViewShareEdit(const QString& shareGuid,
                             DocumentsConfig* config,
                             QWidget* parent)
    : QDialog(parent)
    , m_shareGuid(shareGuid)
    , m_config(config)
{
    setWindowTitle(tr("Aktie editieren"));
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Minimum);

    // Build all widgets first — presenter calls loadAndPopulate() in its
    // constructor and writes into the widgets via IViewShareEdit, so they
    // must already exist before the presenter is created.
    setupUi();

    auto* model = new ModelShareEdit();
    m_presenter = new PresenterShareEdit(this, model, shareGuid, this);

    connect(m_btnSave,  &QPushButton::clicked, m_presenter, &PresenterShareEdit::onSave);
    connect(m_btnClose, &QPushButton::clicked, m_presenter, &PresenterShareEdit::onCancel);
    connect(m_btnClose, &QPushButton::clicked, this,         &QDialog::reject);

    // The pencil buttons for Sales, Dividends and Brokerages still route
    // through the presenter (which will emit the corresponding signals once
    // those sub-dialogs are implemented).
    connect(m_btnEditSales,      &QPushButton::clicked,
            this, &ViewShareEdit::onEditSales);
    connect(m_btnEditDividends,  &QPushButton::clicked,
            this, &ViewShareEdit::onEditDividends);
    connect(m_btnEditBrokerages, &QPushButton::clicked,
            this, &ViewShareEdit::onEditBrokerages);

    // Käufe pencil — handled locally so we can open ViewBuyEdit and refresh
    // the summary after the sub-dialog closes.
    connect(m_btnEditBuys, &QPushButton::clicked,
            this, &ViewShareEdit::onEditBuys);

    // Splits pencil (08.08.2026) — sitzt als einziger Stift-Button in
    // "Allgemein" statt in "Einnahmen / Ausgabe", weil ein Split keinen
    // Geldbetrag hat. Siehe createGeneralGroup() und ARCHITECTURE.md.
    connect(m_btnEditSplits, &QPushButton::clicked,
            this, &ViewShareEdit::onEditSplits);
}

// ── setupUi ───────────────────────────────────────────────────────────────────

void ViewShareEdit::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(6);

    // Alle GroupBoxen so breit wie in "Aktie hinzufügen" (dort steckt das
    // Formular in einer 700 px breiten Spalte) — beide Dialoge sollen gleich
    // aussehen (Nessies Vorgabe 13.12.2026; vorher nur Mindestbreite 640).
    constexpr int kGroupWidth = 700;
    auto* groups = new QWidget;
    groups->setFixedWidth(kGroupWidth);
    auto* groupsLayout = new QVBoxLayout(groups);
    groupsLayout->setContentsMargins(0, 0, 0, 0);
    groupsLayout->setSpacing(6);

    groupsLayout->addWidget(createGeneralGroup());
    // Datenquellen seit 13.12.2026 wie in "Aktie hinzufügen" je Verwendung
    // in einer eigenen GroupBox (vorher mitten in "Allgemein").
    createDataSourceEditors();
    groupsLayout->addWidget(createDataSourceGroup(tr("  Datenquelle Markt-Werte"),
                                                  m_marketSource));
    groupsLayout->addWidget(createDataSourceGroup(tr("  Datenquelle Tages-Werte"),
                                                  m_dailySource));
    groupsLayout->addWidget(createSummaryGroup());

    mainLayout->addWidget(groups);
    mainLayout->addStretch(1);
    // Knöpfe unter allen GroupBoxen wie in "Aktie hinzufügen" (vorher die
    // letzte Zeile von "Allgemein", jetzt stünden sie sonst mitten im Dialog).
    mainLayout->addWidget(createButtonBar());

    // Art der Aktie fliesst in Vorschau und Vorbelegung der Datenquellen ein
    // (EODHD-Fonds: <ISIN>.EUFUND). WKN und ISIN sind hier nicht editierbar.
    connect(m_shareType, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { updateDataSourceIdentity(); });

    // Erscheint oder verschwindet eine Zeile (z. B. nach "Auf Kürzel …
    // umstellen" der Umstell-Hinweis), passt sich der Dialog in der Höhe an
    // — vorher rückte nur der Inhalt nach oben und unten blieb eine Lücke
    // (Nessies Rückmeldung 13.12.2026). DataSourceEditor::changed() kommt
    // nach jeder Sichtbarkeits-Änderung.
    for (DataSourceEditor* editor : { m_marketSource, m_dailySource })
        connect(editor, &DataSourceEditor::changed, this, &ViewShareEdit::fitHeightToContent);
}

// ── fitHeightToContent ────────────────────────────────────────────────────────

void ViewShareEdit::fitHeightToContent()
{
    // Erst nach dem Durchlauf der Ereignisschleife messen, damit das Layout
    // die geänderte Sichtbarkeit schon kennt. Nur bei geänderter Inhaltshöhe
    // anpassen: eine Eingabe ins Kürzel-Feld soll eine von Hand vergrößerte
    // Höhe nicht jedes Mal zurücksetzen.
    QTimer::singleShot(0, this, [this]() {
        const int contentHeight = sizeHint().height();
        if (contentHeight == m_lastContentHeight)
            return;
        const bool first = (m_lastContentHeight < 0);
        m_lastContentHeight = contentHeight;
        if (!first && isVisible())
            resize(width(), contentHeight);
    });
}

// ── createGeneralGroup ────────────────────────────────────────────────────────

QGroupBox* ViewShareEdit::createGeneralGroup()
{
    auto* gb   = new QGroupBox(tr("  Allgemein"));
    gb->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    auto* grid = new QGridLayout(gb);
    grid->setColumnStretch(1, 1);
    grid->setVerticalSpacing(4);
    grid->setHorizontalSpacing(8);
    grid->setContentsMargins(8, 8, 8, 10);
    int row = 0;

    // WKN (ISIN)
    m_wkn = new QLineEdit;
    m_wkn->setMaxLength(6);
    m_wkn->setReadOnly(true);
    m_wkn->setEnabled(false);
    m_isin = new QLineEdit;
    m_isin->setObjectName(QStringLiteral("isinEdit"));
    m_isin->setMaxLength(12);
    m_isin->setReadOnly(true);
    m_isin->setEnabled(false);
    auto* wknIsinWidget = new QWidget;
    auto* wknIsinLayout = new QHBoxLayout(wknIsinWidget);
    wknIsinLayout->setContentsMargins(0, 0, 0, 0);
    wknIsinLayout->setSpacing(4);
    // Je ein Kopier-Knopf hinter WKN und ISIN (13.12.2026).
    wknIsinLayout->addWidget(m_wkn, 1);
    wknIsinLayout->addWidget(createCopyButton(m_wkn, QStringLiteral("wkn")));
    wknIsinLayout->addWidget(new QLabel(QStringLiteral("(")));
    wknIsinLayout->addWidget(m_isin, 2);
    wknIsinLayout->addWidget(new QLabel(QStringLiteral(")")));
    wknIsinLayout->addWidget(createCopyButton(m_isin, QStringLiteral("isin")));
    addRow(grid, row, tr("WKN (ISIN):"), wknIsinWidget);

    // Datum (read-only — date of first buy, set later via setFirstBuyDate)
    m_datumField = new QLineEdit;
    m_datumField->setReadOnly(true);
    m_datumField->setEnabled(false);
    m_datumField->setAlignment(Qt::AlignRight);
    addRow(grid, row, tr("Datum:"), m_datumField);

    // Name
    m_name = new QLineEdit;
    addRow(grid, row, tr("Name:"), m_name);

    // Börsennotierung (editable)
    m_listingDate = new QDateEdit(QDate::currentDate());
    m_listingDate->setCalendarPopup(true);
    m_listingDate->setDisplayFormat(tr("dd.MM.yyyy"));
    m_listingDate->setMinimumDate(QDate(1, 1, 1));
    m_listingDate->setMaximumDate(QDate(9999, 12, 31));
    addRow(grid, row, tr("Börsennotierung:"), m_listingDate);

    // Einzahlung (read-only — total buy value)
    m_einzahlung = new QLineEdit;
    m_einzahlung->setReadOnly(true);
    m_einzahlung->setEnabled(false);
    m_einzahlung->setAlignment(Qt::AlignRight);
    addRow(grid, row, tr("Einzahlung:"), m_einzahlung, tr("€"));

    // Anteile (read-only — total volume)
    m_anteile = new QLineEdit;
    m_anteile->setReadOnly(true);
    m_anteile->setEnabled(false);
    m_anteile->setAlignment(Qt::AlignRight);
    addRow(grid, row, tr("Anteile:"), m_anteile, tr("Stk."));

    // Splits (08.08.2026, Phase 3 der Aktiensplit-Behandlung).
    //
    // Bewusst hier und nicht in "Einnahmen / Ausgabe": dort ist jede Zeile
    // geldwertig und endet auf "€", ein Split hat aber keinen Betrag — er
    // ändert nur die Stückelung. Die Zeile steht deshalb direkt unter
    // "Anteile:", auf die sie sich fachlich bezieht.
    //
    // Der Hinweistext sitzt unmittelbar neben dem Button, über den ein Split
    // erfasst wird (Nessies Entscheidung 08.08.2026) — nicht in einer
    // Fusszeile, die vom eigentlichen Geschehen zu weit weg wäre.
    m_splitsField = new QLineEdit;
    m_splitsField->setObjectName(QStringLiteral("splitsField"));
    m_splitsField->setReadOnly(true);
    m_splitsField->setEnabled(false);

    m_btnEditSplits = new QPushButton(IconProvider::icon(IconProvider::ButtonEdit),
                                      QString());
    m_btnEditSplits->setObjectName(QStringLiteral("btnEditSplits"));
    m_btnEditSplits->setFixedSize(28, UiConstants::kButtonHeight);
    m_btnEditSplits->setToolTip(tr("Aktiensplits erfassen / bearbeiten"));

    auto* splitsWidget = new QWidget;
    auto* splitsLayout = new QHBoxLayout(splitsWidget);
    splitsLayout->setContentsMargins(0, 0, 0, 0);
    splitsLayout->setSpacing(4);
    splitsLayout->addWidget(m_splitsField, 1);
    splitsLayout->addWidget(m_btnEditSplits, 0);
    addRow(grid, row, tr("Splits:"), splitsWidget);

    // Update via Internet — radio buttons
    auto* updateWidget = new QWidget;
    auto* updateLayout = new QHBoxLayout(updateWidget);
    updateLayout->setContentsMargins(0, 0, 0, 0);
    updateLayout->setSpacing(12);

    m_updateGroup = new QButtonGroup(this);
    const struct { const char* label; int id; IconProvider::IconName icon; } radios[] = {
        { QT_TR_NOOP("Beide"),       static_cast<int>(ShareUpdateType::Both),        IconProvider::StateUpdateBoth   },
        { QT_TR_NOOP("Markt-Preis"), static_cast<int>(ShareUpdateType::MarketPrice), IconProvider::StateUpdateMarket },
        { QT_TR_NOOP("Tages-Werte"), static_cast<int>(ShareUpdateType::DailyValues), IconProvider::StateUpdateDaily  },
        { QT_TR_NOOP("Keine"),       static_cast<int>(ShareUpdateType::None),        IconProvider::StateNoUpdate     },
    };
    for (const auto& r : radios) {
        auto* rb = new QRadioButton(tr(r.label));
        rb->setIcon(IconProvider::icon(r.icon));
        m_updateGroup->addButton(rb, r.id);
        updateLayout->addWidget(rb);
    }
    updateLayout->addStretch(1);
    addRow(grid, row, tr("Update via Internet durchführen:"), updateWidget);

    // Hinweiszeile unter den Radios — sichtbar nur, wenn Anteile im Bestand
    // sind (06.08.2026, siehe setDailyValuesRequired()). Bewusst NICHT über
    // addRow() eingehängt: der Helfer setzt jedem Feld kFieldHeight als feste
    // Höhe, was den umbrechenden Text abschneiden würde.
    m_updateHint = new QLabel;
    m_updateHint->setObjectName(QStringLiteral("updateHint"));
    m_updateHint->setWordWrap(true);
    m_updateHint->setVisible(false);
    {
        // Gleiche Konvention wie die Warnzeile in ViewShareDetails: roter Text
        // über die Palette statt per Stylesheet, damit die Farbe unabhängig
        // vom Systemtheme greift.
        QPalette hintPalette = m_updateHint->palette();
        hintPalette.setColor(QPalette::WindowText, Qt::red);
        m_updateHint->setPalette(hintPalette);
    }
    grid->addWidget(m_updateHint, row++, 1, 1, 2);

    // Details-Webseite
    m_detailsWebsite = new QLineEdit;
    m_detailsWebsite->setPlaceholderText(tr("https://…"));
    addRow(grid, row, tr("Details-Webseite:"),
           withCopyButton(m_detailsWebsite, QStringLiteral("detailsWebsite")));

    // Länder-Info
    m_countryInfo = new QComboBox;
    m_countryInfo->addItems({ "de-DE","en-US","en-GB","fr-FR","ja-JP",
                               "de-AT","de-CH","nl-NL","lu-LU","es-ES","it-IT" });
    addRow(grid, row, tr("Länder-Info:"), m_countryInfo);

    // Dividendenausschüttungs-Intervall
    m_divInterval = new QComboBox;
    m_divInterval->addItems({ tr("keine"), tr("jährlich"), tr("halbjährlich"),
                               tr("vierteljährlich"), tr("monatlich") });
    addRow(grid, row, tr("Dividendenauszahlungs-Intervall:"), m_divInterval);

    // Typ
    m_shareType = new QComboBox;
    m_shareType->addItem(tr("Aktie"), static_cast<int>(ShareType::Share));
    m_shareType->addItem(tr("Fond"),  static_cast<int>(ShareType::Fond));
    m_shareType->addItem(tr("ETF"),   static_cast<int>(ShareType::Etf));
    addRow(grid, row, tr("Typ:"), m_shareType);

    return gb;
}

// ── Datenquellen ──────────────────────────────────────────────────────────────

void ViewShareEdit::createDataSourceEditors()
{
    // Datenquellen (v1.34.0): Quelle, Kürzel/eigene URL, Vorschau,
    // Schlüssel-Stand und — nur hier — der Hinweis "Auf Kürzel umstellen",
    // wenn eine gespeicherte eigene URL zur Vorlage passt. Umgestellt wird
    // nur von Hand und erst mit "Speichern" (Nessies Entscheidung
    // 12.12.2026). EODHD vorerst nur bei den Tageswerten.
    m_marketSource = new DataSourceEditor(
        ShareApiUrl::Usage::MarketPrice,
        { ShareParsingType::Regex, ShareParsingType::ApiYahoo, ShareParsingType::ApiOnVista },
        /*offerSuggestion=*/true, this);
    m_marketSource->setObjectName(QStringLiteral("marketPriceSource"));
    m_dailySource = new DataSourceEditor(
        ShareApiUrl::Usage::DailyValues,
        { ShareParsingType::Regex, ShareParsingType::ApiYahoo, ShareParsingType::ApiOnVista,
          ShareParsingType::ApiEodhd },
        /*offerSuggestion=*/true, this);
    m_dailySource->setObjectName(QStringLiteral("dailyValuesSource"));

    connect(m_marketSource, &DataSourceEditor::symbolEditingFinished, this,
            [this]() { m_dailySource->adoptSymbolFrom(*m_marketSource); });
    connect(m_dailySource, &DataSourceEditor::symbolEditingFinished, this,
            [this]() { m_marketSource->adoptSymbolFrom(*m_dailySource); });
}

QGroupBox* ViewShareEdit::createDataSourceGroup(const QString& title,
                                                DataSourceEditor* editor)
{
    auto* gb   = new QGroupBox(title);
    gb->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    auto* grid = new QGridLayout(gb);
    grid->setColumnStretch(1, 1);
    grid->setVerticalSpacing(4);
    grid->setHorizontalSpacing(8);
    grid->setContentsMargins(8, 8, 8, 10);
    int row = 0;

    // Kurze Beschriftungen wie in "Aktie hinzufügen" — die Verwendung steht
    // im Titel der Box (13.12.2026).
    addRow(grid, row, tr("Quelle:"), editor->sourceRow());
    // Ticker-Liste EODHD (v1.38.0): Suche, Testabruf und Status unter der
    // Auswahl; nur bei Tageswerten über EODHD sichtbar. Nicht über addRow(),
    // weil die Statuszeile mehrzeilig werden darf.
    grid->addWidget(editor->tickerRow(), row++, 1);
    addRow(grid, row, tr("Webseite:"),
           withCopyButton(editor->urlEdit(),
                          editor == m_marketSource ? QStringLiteral("marketUrl")
                                                   : QStringLiteral("dailyUrl")));
    grid->addWidget(editor->suggestionRow(), row++, 1);

    // Währung der Tageswerte (v1.42.0), nur in der Tageswerte-Box; grau
    // beschriftet wie der Schlüssel-Stand, nicht über addRow() (feste Höhe).
    if (QWidget* currencyRow = editor->currencyRow()) {
        auto* currencyLabel = new QLabel(tr("Währung:"));
        currencyLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        currencyLabel->setStyleSheet("color: gray;");
        grid->addWidget(currencyLabel, row, 0);
        grid->addWidget(currencyRow,   row, 1);
        ++row;

        // W5 (Nessie, 29.12.2026): ganze Historie neu abrufen und die
        // gelieferten Tage überschreiben, z. B. nach dem Umstellen der
        // Währung. Ältere Tage liefert der Anbieter ggf. nicht mehr.
        m_refetchDailyCheck = new QCheckBox(tr("Tageswerte beim Speichern neu abrufen"));
        m_refetchDailyCheck->setObjectName(QStringLiteral("refetchDailyCheck"));
        m_refetchDailyCheck->setToolTip(
            tr("Holt nach dem Speichern alle Tageswerte, die die Quelle liefert, neu "
               "(1 Abruf, bei Fremdwährung 1 weiterer für die Devisenkurse) und "
               "überschreibt diese Tage — umgerechnet, wenn die Währung nicht EUR ist.\n"
               "Ältere Tage, die die Quelle nicht mehr liefert (EODHD-Free-Tarif: ein "
               "Jahr), bleiben unverändert; das Status-Log meldet sie."));
        grid->addWidget(m_refetchDailyCheck, row++, 1);
    }

    // Schlüssel-Stand grau beschriftet wie in "Aktie hinzufügen"; nicht über
    // addRow(), weil der Helfer dem Feld kFieldHeight als feste Höhe gibt.
    auto* keyLabel = new QLabel(tr("API-Schlüssel:"));
    keyLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    keyLabel->setStyleSheet("color: gray;");
    grid->addWidget(keyLabel,                row, 0);
    grid->addWidget(editor->keyStateLabel(), row, 1);
    ++row;

    return gb;
}

// ── createButtonBar ───────────────────────────────────────────────────────────

QWidget* ViewShareEdit::createButtonBar()
{
    m_btnSave  = new QPushButton(IconProvider::icon(IconProvider::ButtonSave),
                                 tr("Speichern"));
    m_btnSave->setFixedHeight(UiConstants::kButtonHeight);
    m_btnClose = new QPushButton(IconProvider::icon(IconProvider::ButtonCancel),
                                 tr("Schließen"));
    m_btnClose->setFixedHeight(UiConstants::kButtonHeight);

    auto* btnRow = new QWidget;
    auto* btnLayout = new QHBoxLayout(btnRow);
    btnLayout->setContentsMargins(0, 4, 0, 0);
    btnLayout->addStretch(1);
    btnLayout->addWidget(m_btnSave);
    btnLayout->addWidget(m_btnClose);
    return btnRow;
}

// ── Kopier-Knöpfe ─────────────────────────────────────────────────────────────

QPushButton* ViewShareEdit::createCopyButton(QLineEdit* field, const QString& name)
{
    // Offener Punkt "Kopier-Knöpfe" (Nessies Vorgaben 13.12.2026): nur in
    // diesem Dialog, kopiert wird der Text wie angezeigt — bei Vorlagen also
    // die Vorschau mit api_token=***, der Schlüssel landet nie in der
    // Zwischenablage. Größe wie die Stift-Knöpfe.
    auto* button = new QPushButton;
    button->setObjectName(QStringLiteral("copyButton_") + name);
    button->setIcon(IconProvider::icon(IconProvider::ButtonClipboard));
    button->setToolTip(tr("In die Zwischenablage kopieren"));
    button->setFixedSize(28, UiConstants::kButtonHeight);
    button->setFocusPolicy(Qt::NoFocus);
    connect(button, &QPushButton::clicked, this, [this, field]() {
        const QString value = field->text();
        if (value.isEmpty())
            return;
        QGuiApplication::clipboard()->setText(value);
        emit valueCopied(value);
    });
    return button;
}

QWidget* ViewShareEdit::withCopyButton(QLineEdit* field, const QString& name)
{
    // addRow() setzt dem Zeilen-Widget kFieldHeight; das Feld selbst
    // braucht sie hier ausdrücklich, weil es nicht mehr direkt im Raster steht.
    field->setFixedHeight(UiConstants::kFieldHeight);
    auto* rowWidget = new QWidget;
    auto* layout    = new QHBoxLayout(rowWidget);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addWidget(field, 1);
    layout->addWidget(createCopyButton(field, name));
    return rowWidget;
}

// ── createSummaryGroup ────────────────────────────────────────────────────────

QGroupBox* ViewShareEdit::createSummaryGroup()
{
    auto* gb   = new QGroupBox(tr("  Einnahmen / Ausgabe"));
    gb->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    auto* grid = new QGridLayout(gb);
    grid->setColumnStretch(2, 1);
    grid->setVerticalSpacing(4);
    grid->setHorizontalSpacing(8);
    grid->setContentsMargins(8, 8, 8, 10);

    const QIcon pencilIcon = IconProvider::icon(IconProvider::ButtonEdit);

    auto makeRow = [&](int gridRow,
                       const QString& labelText,
                       QLineEdit*& valueField,
                       QPushButton*& btn) {
        auto* lbl = new QLabel(labelText);
        lbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        btn = new QPushButton(pencilIcon, QString());
        btn->setFixedSize(28, UiConstants::kButtonHeight);
        btn->setToolTip(tr("Einträge erfassen / bearbeiten"));

        valueField = new QLineEdit;
        valueField->setReadOnly(true);
        valueField->setEnabled(false);
        valueField->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        valueField->setFixedHeight(UiConstants::kFieldHeight);

        auto* euroLabel = new QLabel(QStringLiteral("€"));

        grid->addWidget(lbl,        gridRow, 0);
        grid->addWidget(btn,        gridRow, 1);
        grid->addWidget(valueField, gridRow, 2);
        grid->addWidget(euroLabel,  gridRow, 3);
    };

    int r = 0;
    makeRow(r++, tr("Käufe:"),               m_totalBuys,       m_btnEditBuys);
    makeRow(r++, tr("Verkäufe:"),             m_totalSales,      m_btnEditSales);

    // Verlust aus Verkäufen — no pencil button (shares the Sales row)
    {
        auto* lbl = new QLabel(tr("Verlust aus Verkäufen:"));
        lbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        auto* spacer = new QWidget; spacer->setFixedSize(28, 24);
        auto* plField = new QLineEdit;
        plField->setReadOnly(true);
        plField->setEnabled(false);
        plField->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_totalProfitLoss = plField;
        grid->addWidget(lbl,     r,   0);
        grid->addWidget(spacer,  r,   1);
        grid->addWidget(plField, r,   2);
        grid->addWidget(new QLabel(QStringLiteral("€")), r, 3);
        ++r;
    }

    makeRow(r++, tr("Dividenden:"), m_totalDividends,   m_btnEditDividends);
    makeRow(r++, tr("Kosten:"),     m_totalBrokerages,  m_btnEditBrokerages);

    return gb;
}

// ── onEditBuys ────────────────────────────────────────────────────────────────

void ViewShareEdit::onEditBuys()
{
    ViewBuyEdit dlg(m_shareGuid, m_config, this);

    // dataChanged is a signal of PresenterBuyEdit, not ViewBuyEdit.
    // We access it via the presenter() getter on the dialog.
    connect(dlg.presenter(), &PresenterBuyEdit::dataChanged,
            this,            &ViewShareEdit::refreshSummary);

    dlg.exec();

    // Refresh once on close in case the user only browsed without mutating.
    refreshSummary();
}

// ── onEditSales ───────────────────────────────────────────────────────────────

void ViewShareEdit::onEditSales()
{
    ViewSaleEdit dlg(m_shareGuid, m_config, this);

    connect(dlg.presenter(), &PresenterSaleEdit::dataChanged,
            this,            &ViewShareEdit::refreshSummary);

    dlg.exec();

    refreshSummary();
}

// ── onEditDividends ───────────────────────────────────────────────────────────

void ViewShareEdit::onEditDividends()
{
    ViewDividendEdit dlg(m_shareGuid, m_config, this);

    connect(dlg.presenter(), &PresenterDividendEdit::dataChanged,
            this,            &ViewShareEdit::refreshSummary);

    dlg.exec();

    refreshSummary();
}
// ── onEditBrokerages ──────────────────────────────────────────────────────────

void ViewShareEdit::onEditBrokerages()
{
    ViewBrokerageEdit dlg(m_shareGuid, this);

    connect(dlg.presenter(), &PresenterBrokerageEdit::dataChanged,
            this,            &ViewShareEdit::refreshSummary);

    dlg.exec();

    refreshSummary();
}

// ── onEditSplits ──────────────────────────────────────────────────────────────

void ViewShareEdit::onEditSplits()
{
    ViewShareSplitEdit dlg(m_shareGuid, this);

    connect(dlg.presenter(), &PresenterShareSplitEdit::dataChanged,
            this,            &ViewShareEdit::refreshSummary);

    dlg.exec();

    refreshSummary();
}

// ── refreshSummary ────────────────────────────────────────────────────────────

void ViewShareEdit::refreshSummary()
{
    // Delegate to the presenter which already knows how to compute the aggregates.
    // We call populateSummary() indirectly via the public onSave guard — but
    // populateSummary is private. The cleanest solution that avoids touching
    // PresenterShareEdit is to expose a dedicated public refresh slot there.
    // For now we call the presenter's loadAndPopulate path via a light wrapper
    // that only reloads aggregate numbers (not the share fields).
    //
    // NOTE: PresenterShareEdit must add a public slot "refreshSummary()" that
    //       calls populateSummary(). See the accompanying PresenterShareEdit changes.
    if (m_presenter)
        m_presenter->refreshSummary();
}

// ── IViewShareEdit: loadShare ─────────────────────────────────────────────────

void ViewShareEdit::loadShare(const ShareObject& share)
{
    m_wkn->setText(share.wkn());
    m_isin->setText(share.isin());
    // v1.38.0 (Nessies Vorgabe G2, 15.12.2026): Die ISIN ist nur editierbar,
    // solange sie leer ist — nachtragen ja, ändern nein. Geprüft werden
    // Format, Prüfziffer und Doppelte beim Speichern (PresenterShareEdit).
    const bool isinMissing = share.isin().trimmed().isEmpty();
    m_isin->setReadOnly(!isinMissing);
    m_isin->setEnabled(isinMissing);
    m_isin->setPlaceholderText(isinMissing ? tr("ISIN nachtragen (Pflicht für die Ticker-Suche)")
                                           : QString());
    m_name->setText(share.name());

    const QDate d = QDate::fromString(share.addDateTime().left(10), Qt::ISODate);
    if (d.isValid())
        m_listingDate->setDate(d);

    if (auto* rb = m_updateGroup->button(static_cast<int>(share.updateType())))
        rb->setChecked(true);

    m_detailsWebsite->setText(share.detailsWebSiteUrl());

    // v1.34.0: leeres Kürzel = eigene URL (Häkchen gesetzt), sonst Vorlage.
    m_marketSource->load(share.marketPriceParsingType(), share.marketPriceSymbol(),
                         share.marketPriceExtra(), share.marketPriceUrl());
    m_dailySource->load(share.dailyValuesParsingType(), share.dailyValuesSymbol(),
                        share.dailyValuesExtra(), share.dailyValuesUrl());
    m_dailySource->setDailyCurrency(share.dailyValuesCurrency());

    const int ciIdx = m_countryInfo->findText(share.marketPriceEncoding().isEmpty()
                                              ? QStringLiteral("de-DE")
                                              : share.marketPriceEncoding());
    if (ciIdx >= 0) m_countryInfo->setCurrentIndex(ciIdx);

    const int stIdx = m_shareType->findData(static_cast<int>(share.shareType()));
    if (stIdx >= 0) m_shareType->setCurrentIndex(stIdx);

    updateDataSourceIdentity();
}

void ViewShareEdit::updateDataSourceIdentity()
{
    for (DataSourceEditor* editor : { m_marketSource, m_dailySource })
        editor->setShareIdentity(m_isin->text(), m_wkn->text(), shareType());
}

// ── IViewShareEdit: aggregate setters ────────────────────────────────────────

void ViewShareEdit::setFirstBuyDate(const QString& dateStr)
{
    m_datumField->setText(dateStr.isEmpty() ? tr("-") : dateStr);
}

void ViewShareEdit::setCurrentVolume(double volume)
{
    m_anteile->setText(ValueFormatter::formatVolume(volume));
}

void ViewShareEdit::setSplitInfo(const QList<ShareSplitObject>& splits)
{
    if (splits.isEmpty()) {
        m_splitsField->setText(tr("keine"));
        m_splitsField->setToolTip(tr("Für diese Aktie ist kein Split erfasst."));
        return;
    }

    // findByShare() sortiert aufsteigend nach Datum — der letzte Eintrag ist
    // damit der jüngste Split.
    const QString latest = formatSplit(splits.constLast());

    m_splitsField->setText(splits.size() == 1
        ? latest
        : tr("%1 Splits, zuletzt %2").arg(splits.size()).arg(latest));

    // Vollständige Liste im Tooltip — das Feld selbst ist zu schmal für
    // mehrere Splits, die Information soll aber erreichbar bleiben.
    QStringList lines;
    lines.reserve(splits.size());
    for (const ShareSplitObject& s : splits)
        lines << formatSplit(s);
    m_splitsField->setToolTip(lines.join(QLatin1Char('\n')));
}

void ViewShareEdit::setDailyValuesRequired(bool required)
{
    // Feature 06.08.2026: Solange Anteile im Bestand sind, braucht die Aktie
    // eine Tageswert-Historie — ohne sie fällt sie komplett aus dem
    // Depotwert-Chart. "Markt-Preis" und "Keine" werden deshalb gesperrt.
    //
    // Eine bereits gespeicherte, jetzt unzulässige Auswahl bleibt sichtbar
    // angehakt: Qt lässt einen deaktivierten QRadioButton weiterhin gesetzt
    // darstellen. Der Dialog verändert also nichts von selbst, er macht nur
    // sichtbar, was nicht mehr gilt — die eigentliche Blockade sitzt in
    // PresenterShareEdit::onSave().
    for (const int forbidden : { static_cast<int>(ShareUpdateType::MarketPrice),
                                 static_cast<int>(ShareUpdateType::None) })
    {
        if (auto* rb = m_updateGroup->button(forbidden))
            rb->setEnabled(!required);
    }

    m_updateHint->setText(required
        ? tr("Anteile im Bestand: Tageswerte müssen abgerufen werden, "
             "sonst fehlt der Aktie die Kurshistorie und sie wird aus dem "
             "Depotwert-Chart ausgeschlossen.")
        : QString());
    m_updateHint->setVisible(required);
}

void ViewShareEdit::setTotalBuys(double value, int /*count*/)
{
    m_totalBuys->setText(ValueFormatter::formatMoney(value));
    m_einzahlung->setText(ValueFormatter::formatMoney(value));
}

void ViewShareEdit::setTotalSales(double value, int /*count*/)
{
    m_totalSales->setText(ValueFormatter::formatMoney(value));
}

void ViewShareEdit::setTotalProfitLoss(double value, int /*count*/)
{
    m_totalProfitLoss->setText(ValueFormatter::formatMoney(value));
    if (value < 0.0)
        m_totalProfitLoss->setStyleSheet(QStringLiteral("color: red;"));
    else if (value > 0.0)
        m_totalProfitLoss->setStyleSheet(QStringLiteral("color: green;"));
    else
        m_totalProfitLoss->setStyleSheet(QString());
}

void ViewShareEdit::setTotalDividends(double value, int /*count*/)
{
    m_totalDividends->setText(ValueFormatter::formatMoney(value));
}

void ViewShareEdit::setTotalBrokerages(double value, int /*count*/)
{
    m_totalBrokerages->setText(ValueFormatter::formatMoney(value));
}

// ── IViewShareEdit: feedback ──────────────────────────────────────────────────

void ViewShareEdit::showError(const QString& message)
{
    OwnMessageBox::critical(this, tr("Fehler"), message);
}

void ViewShareEdit::acceptAndClose()
{
    accept();
}

// ── IViewShareEdit: read accessors ────────────────────────────────────────────

QString ViewShareEdit::wkn()  const { return m_wkn->text(); }
QString ViewShareEdit::isin() const { return m_isin->text(); }
QString ViewShareEdit::name() const { return m_name->text(); }

QDate ViewShareEdit::listingDate() const
{
    return m_listingDate->date();
}

ShareType ViewShareEdit::shareType() const
{
    return static_cast<ShareType>(m_shareType->currentData().toInt());
}

QString ViewShareEdit::dividendInterval() const
{
    return m_divInterval->currentText();
}

QString ViewShareEdit::countryInfo() const
{
    return m_countryInfo->currentText();
}

QString ViewShareEdit::detailsWebsite()    const { return m_detailsWebsite->text(); }
QString ViewShareEdit::marketPriceUrl()        const { return m_marketSource->url(); }
bool    ViewShareEdit::marketPriceUsesOwnUrl() const { return m_marketSource->usesOwnUrl(); }
QString ViewShareEdit::marketPriceSymbol()     const { return m_marketSource->symbol(); }
QString ViewShareEdit::marketPriceExtra()      const { return m_marketSource->extra(); }
QString ViewShareEdit::dailyValuesUrl()        const { return m_dailySource->url(); }
bool    ViewShareEdit::dailyValuesUsesOwnUrl() const { return m_dailySource->usesOwnUrl(); }
QString ViewShareEdit::dailyValuesSymbol()     const { return m_dailySource->symbol(); }
QString ViewShareEdit::dailyValuesExtra()      const { return m_dailySource->extra(); }
QString ViewShareEdit::dailyValuesCurrency()   const { return m_dailySource->dailyCurrency(); }

bool ViewShareEdit::refetchDailyValuesRequested() const
{
    return m_refetchDailyCheck && m_refetchDailyCheck->isChecked();
}

ShareParsingType ViewShareEdit::marketPriceParsingType() const
{
    return m_marketSource->source();
}

ShareParsingType ViewShareEdit::dailyValuesParsingType() const
{
    return m_dailySource->source();
}

ShareUpdateType ViewShareEdit::updateType() const
{
    return static_cast<ShareUpdateType>(m_updateGroup->checkedId());
}

// ── Slots ─────────────────────────────────────────────────────────────────────

// ── Helpers ───────────────────────────────────────────────────────────────────

QLabel* ViewShareEdit::addRow(QGridLayout* grid, int& row,
                              const QString& labelText,
                              QWidget* field,
                              const QString& unitText)
{
    field->setFixedHeight(UiConstants::kFieldHeight);

    auto* lbl = new QLabel(labelText);
    lbl->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    grid->addWidget(lbl,   row, 0);
    grid->addWidget(field, row, 1);
    if (!unitText.isEmpty()) {
        auto* unit = new QLabel(unitText);
        grid->addWidget(unit, row, 2);
    }
    ++row;
    return lbl;
}

QString ViewShareEdit::formatSplit(const ShareSplitObject& split)
{
    return tr("%1:%2 am %3").arg(formatRatioPart(split.ratioNew()),
                                 formatRatioPart(split.ratioOld()),
                                 QLocale().toString(split.date(), QLocale::ShortFormat));
}

QString ViewShareEdit::formatRatioPart(double value)
{
    // Ganze Verhältnisse ohne Nachkommastellen ("20:1" statt "20,00:1,00").
    // Gebrochene Verhältnisse gibt es aber (z. B. 3:2), deshalb kein
    // pauschales Abschneiden.
    const QLocale loc;
    const double rounded = static_cast<double>(qRound(value));
    if (qAbs(value - rounded) < 1e-9)
        return loc.toString(qRound(value));
    return loc.toString(value, 'f', 2);
}

// ── Ticker-Liste EODHD (v1.38.0) ──────────────────────────────────────────────

void ViewShareEdit::setNetworkAccessManager(QNetworkAccessManager* networkManager)
{
    m_dailySource->setNetworkAccessManager(networkManager);
}

QStringList ViewShareEdit::dataSourceActivityLog() const
{
    return m_dailySource->activityLog();
}

QStringList ViewShareEdit::dataSourceActivityProblems() const
{
    return m_dailySource->activityProblems();
}

bool ViewShareEdit::dataSourceUsedNetwork() const
{
    return m_dailySource->usedNetwork();
}
