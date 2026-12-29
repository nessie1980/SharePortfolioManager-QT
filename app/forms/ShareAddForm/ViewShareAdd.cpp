// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "ViewShareAdd.h"
#include "PresenterShareAdd.h"
#include "ModelShareAdd.h"
#include "../../IconProvider.h"
#include "../../utils/NumberParser.h"
#include "../../utils/IsinValidator.h"
#include "../../utils/ValueFormatter.h"
#include "../../utils/NumericFieldValidator.h"
#include "../../config/AppSettings.h"
#include "../../widgets/DataSourceEditor.h"
#include "../../core/DocumentRootMigrator.h"
#include "../../utils/DocumentFieldValue.h"
#include "../UiConstants.h"

#include <QHBoxLayout>
#include <QPair>
#include <QVBoxLayout>
#include <QFileDialog>
#include "../OwnMessageBoxForm/OwnMessageBox.h"
#include <QSizePolicy>
#include <QLocale>
#include <QApplication>
#include <QFileInfo>
#include <QDoubleValidator>
#include <QScreen>
#include <QDebug>          // qWarning() in setFieldOk()/setFieldError()

// ─────────────────────────────────────────────────────────────────────────────
ViewShareAdd::ViewShareAdd(DocumentsConfig* config, QWidget* parent)
    : QDialog(parent)
    , m_config(config)
{
    setWindowTitle(tr("Aktie hinzufügen"));
    setMinimumWidth(1100);

    auto* model = new ModelShareAdd();
    m_presenter = new PresenterShareAdd(this, model, config, this);

    setupUi();

    connect(m_btnSave,   &QPushButton::clicked, m_presenter, &PresenterShareAdd::onSave);
    connect(m_btnCancel, &QPushButton::clicked, m_presenter, &PresenterShareAdd::onCancel);
    connect(m_btnCancel, &QPushButton::clicked, this,         &QDialog::reject);
}

// ─────────────────────────────────────────────────────────────────────────────
void ViewShareAdd::setupUi()
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(6, 6, 6, 6);
    mainLayout->setSpacing(4);

    auto* contentRow = new QHBoxLayout;
    contentRow->setSpacing(8);
    m_formPanel = createFormPanel();
    contentRow->addWidget(m_formPanel,          0);
    contentRow->addWidget(createPreviewPanel(), 1);

    mainLayout->addLayout(contentRow, 1);
    QWidget* buttonBar = createButtonBar();
    mainLayout->addWidget(buttonBar);

    // Starthöhe nach dem Inhalt des Formulars (13.12.2026): vorher fest
    // 1400×946 — seit den Datenquellen-Zeilen aus v1.34.0 reichte das nicht
    // mehr und die Scrollbar erschien. Jetzt so hoch, dass das ganze
    // Formular ohne Scrollen passt, begrenzt auf den freien Platz des
    // Bildschirms (abzüglich Fensterrahmen). Die QScrollArea bleibt nur als
    // Absicherung für kleine Bildschirme.
    int height = 946;
    if (auto* scroll = qobject_cast<QScrollArea*>(m_formPanel); scroll && scroll->widget()) {
        scroll->widget()->ensurePolished();
        const QMargins m = mainLayout->contentsMargins();
        height = scroll->widget()->sizeHint().height()
               + buttonBar->sizeHint().height()
               + mainLayout->spacing() + m.top() + m.bottom();
    }
    if (const QScreen* s = screen()) {
        constexpr int kFrameAllowance = 40;   // Titelleiste und Rahmen
        height = qMin(height, s->availableGeometry().height() - kFrameAllowance);
    }
    resize(1400, height);

    // ISIN, WKN und Art der Aktie fliessen in Vorschau und Vorbelegung der
    // Datenquellen ein (v1.34.0, z. B. EODHD-Fonds: <ISIN>.EUFUND).
    const auto updateIdentity = [this]() {
        for (DataSourceEditor* editor : { m_marketSource, m_dailySource })
            editor->setShareIdentity(m_isin->text(), m_wkn->text(), shareType());
    };
    connect(m_isin, &QLineEdit::textChanged, this, updateIdentity);

    // ISIN sofort beim Verlassen prüfen (v1.38.0): Format und Prüfziffer.
    // Leer bleibt ohne Symbol — das meldet wie bei allen Pflichtfeldern
    // erst "Speichern".
    connect(m_isin, &QLineEdit::editingFinished, this, [this]() {
        const QString text = m_isin->text();
        if (text.trimmed().isEmpty())
            return;
        if (IsinValidator::isValid(text)) {
            setFieldOk(QStringLiteral("isin"), QString(), tr("ISIN gültig"));
        } else {
            setFieldError(QStringLiteral("isin"));
            if (QLabel* label = m_statusLabels.value(QStringLiteral("isin")))
                label->setToolTip(IsinValidator::errorText(text));
        }
    });
    connect(m_wkn,  &QLineEdit::textChanged, this, updateIdentity);
    connect(m_shareType, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, updateIdentity);
    updateIdentity();
}

// ─────────────────────────────────────────────────────────────────────────────
QWidget* ViewShareAdd::createFormPanel()
{
    auto* panel  = new QWidget;
    auto* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    layout->addWidget(createGeneralGroup());
    // Seit 13.12.2026 je Verwendung eine eigene GroupBox (Nessies Vorgabe;
    // vorher eine Box "Datenquellen" für beide).
    createDataSourceEditors();
    layout->addWidget(createDataSourceGroup(tr("  Datenquelle Markt-Werte"),
                                            m_marketSource, QStringLiteral("marketUrl")));
    layout->addWidget(createDataSourceGroup(tr("  Datenquelle Tages-Werte"),
                                            m_dailySource, QStringLiteral("dailyUrl")));
    layout->addWidget(createBuyDataGroup());
    layout->addWidget(createDocumentGroup());

    panel->setFixedWidth(700);

    // Wrap in a scroll area so all GroupBoxes are fully visible regardless
    // of dialog height — nothing gets clipped anymore.
    auto* scroll = new QScrollArea;
    scroll->setWidget(panel);
    scroll->setWidgetResizable(true);
    scroll->setFixedWidth(700);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    return scroll;
}

// ─────────────────────────────────────────────────────────────────────────────
QGroupBox* ViewShareAdd::createGeneralGroup()
{
    auto* gb   = new QGroupBox(tr("  Allgemein"));
    gb->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    auto* grid = new QGridLayout(gb);
    grid->setColumnStretch(1, 1);
    grid->setVerticalSpacing(4);
    grid->setHorizontalSpacing(8);
    grid->setContentsMargins(8, 8, 8, 10);
    int row = 0;

    m_wkn = new QLineEdit; m_wkn->setMaxLength(6);
    m_wkn->setPlaceholderText(tr("z.B. 840400"));
    m_statusLabels["wkn"] = addRow(grid, row, tr("WKN:"), m_wkn);
    m_inputWidgets["wkn"] = m_wkn;

    m_isin = new QLineEdit; m_isin->setMaxLength(12);
    m_isin->setObjectName(QStringLiteral("isinEdit"));
    m_isin->setPlaceholderText(tr("z.B. DE0008404005"));
    m_statusLabels["isin"] = addRow(grid, row, tr("ISIN:"), m_isin);
    m_inputWidgets["isin"] = m_isin;

    m_name = new QLineEdit;
    m_name->setPlaceholderText(tr("z.B. Allianz SE"));
    m_statusLabels["name"] = addRow(grid, row, tr("Name:"), m_name);
    m_inputWidgets["name"] = m_name;

    // Default = tomorrow — a future date is impossible as a listing date and
    // serves as a clear sentinel that the user has not entered a value yet.
    m_listingDate = new QDateEdit(QDate::currentDate().addDays(1));
    m_listingDate->setCalendarPopup(true);
    m_listingDate->setDisplayFormat(tr("d . M . yyyy"));
    m_listingDate->setMinimumDate(QDate(1, 1, 1));
    m_listingDate->setMaximumDate(QDate(9999, 12, 31));
    m_listingDate->setFixedHeight(UiConstants::kFieldHeight);
    m_statusLabels["listingDate"] = addRow(grid, row, tr("Börsennotierung:"), m_listingDate);
    m_inputWidgets["listingDate"] = m_listingDate;

    m_shareType = new QComboBox;
    m_shareType->addItem(tr("Aktie"),  static_cast<int>(ShareType::Share));
    m_shareType->addItem(tr("Fond"),   static_cast<int>(ShareType::Fond));
    m_shareType->addItem(tr("ETF"),    static_cast<int>(ShareType::Etf));
    m_statusLabels["shareType"] = addRow(grid, row, tr("Typ:"), m_shareType);

    m_divInterval = new QComboBox;
    m_divInterval->addItems({ tr("keine"), tr("jährlich"), tr("halbjährlich"),
                               tr("vierteljährlich"), tr("monatlich") });
    m_statusLabels["divInterval"] = addRow(grid, row, tr("Dividendenausschüttungs-Intervall:"), m_divInterval);

    m_countryInfo = new QComboBox;
    m_countryInfo->addItems({ "de-DE","en-US","en-GB","fr-FR","ja-JP",
                               "de-AT","de-CH","nl-NL","lu-LU","es-ES","it-IT" });
    m_statusLabels["countryInfo"] = addRow(grid, row, tr("Länder-Info:"), m_countryInfo);

    m_detailsWebsite = new QLineEdit;
    m_detailsWebsite->setPlaceholderText(tr("https://…"));
    m_statusLabels["detailsWebsite"] = addRow(grid, row, tr("Details-Webseite:"), m_detailsWebsite);
    m_inputWidgets["detailsWebsite"] = m_detailsWebsite;

    return gb;
}

// ─────────────────────────────────────────────────────────────────────────────
void ViewShareAdd::createDataSourceEditors()
{
    // v1.34.0: Quelle, Kürzel/eigene URL, Vorschau und Schlüssel-Stand je
    // Verwendung über DataSourceEditor — dieselbe Logik wie in ViewShareEdit.
    // Seit v1.33.0 tragen die Listen-Einträge ihren ShareParsingType-Wert;
    // EODHD vorerst nur bei den Tageswerten (siehe ShareApiSource.h).
    m_marketSource = new DataSourceEditor(
        ShareApiUrl::Usage::MarketPrice,
        { ShareParsingType::Regex, ShareParsingType::ApiYahoo, ShareParsingType::ApiOnVista },
        /*offerSuggestion=*/false, this);
    m_marketSource->setObjectName(QStringLiteral("marketPriceSource"));
    m_dailySource = new DataSourceEditor(
        ShareApiUrl::Usage::DailyValues,
        { ShareParsingType::Regex, ShareParsingType::ApiYahoo, ShareParsingType::ApiOnVista,
          ShareParsingType::ApiEodhd },
        /*offerSuggestion=*/false, this);
    m_dailySource->setObjectName(QStringLiteral("dailyValuesSource"));

    // Gleiche Quelle für Kurs und Tageswerte: ein eingetragenes Kürzel wird
    // in das noch leere andere Feld übernommen (Konzept 12.12.2026).
    connect(m_marketSource, &DataSourceEditor::symbolEditingFinished, this,
            [this]() { m_dailySource->adoptSymbolFrom(*m_marketSource); });
    connect(m_dailySource, &DataSourceEditor::symbolEditingFinished, this,
            [this]() { m_marketSource->adoptSymbolFrom(*m_dailySource); });
}

// ─────────────────────────────────────────────────────────────────────────────
QGroupBox* ViewShareAdd::createDataSourceGroup(const QString& title,
                                               DataSourceEditor* editor,
                                               const QString& urlKey)
{
    auto* gb   = new QGroupBox(title);
    gb->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    auto* grid = new QGridLayout(gb);
    grid->setColumnStretch(1, 1);
    grid->setVerticalSpacing(4);
    grid->setHorizontalSpacing(8);
    grid->setContentsMargins(8, 8, 8, 10);
    int row = 0;

    // Kurze Beschriftungen — die Verwendung steht im Titel der Box
    // (Nessies Vorgabe 13.12.2026).
    addRow(grid, row, tr("Quelle:"), editor->sourceRow());
    // Ticker-Liste EODHD (v1.38.0), nur bei Tageswerten über EODHD sichtbar.
    grid->addWidget(editor->tickerRow(), row++, 1, 1, 2);
    m_statusLabels[urlKey] = addRow(grid, row, tr("Webseite:"), editor->urlEdit());
    m_inputWidgets[urlKey] = editor->urlEdit();

    // Währung der Tageswerte (v1.42.0), nur in der Tageswerte-Box; grau
    // beschriftet wie der Schlüssel-Stand.
    if (QWidget* currencyRow = editor->currencyRow()) {
        auto* currencyLabel = new QLabel(tr("Währung:"));
        currencyLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        currencyLabel->setStyleSheet("color: gray;");
        grid->addWidget(currencyLabel, row, 0);
        grid->addWidget(currencyRow,   row, 1, 1, 2);
        ++row;
    }

    // Nur Anzeige: hinterlegt / fehlt / nicht nötig (Nessies Entscheidung
    // 12.12.2026) — der Schlüssel selbst wird unter "API-Einstellung" gepflegt.
    auto* keyLabel = new QLabel(tr("API-Schlüssel:"));
    keyLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    keyLabel->setStyleSheet("color: gray;");
    grid->addWidget(keyLabel,                row, 0);
    grid->addWidget(editor->keyStateLabel(), row, 1, 1, 2);
    ++row;

    return gb;
}

// ─────────────────────────────────────────────────────────────────────────────
QGroupBox* ViewShareAdd::createBuyDataGroup()
{
    auto* gb   = new QGroupBox(tr("  Kaufdaten"));
    gb->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    auto* grid = new QGridLayout(gb);
    grid->setColumnStretch(1, 1);
    grid->setVerticalSpacing(4);
    grid->setHorizontalSpacing(8);
    grid->setContentsMargins(8, 8, 8, 10);
    int row = 0;

    m_buyDate = new QDateEdit(QDate::currentDate());
    m_buyDate->setCalendarPopup(true);
    m_buyDate->setDisplayFormat(tr("d . M . yyyy"));
    m_buyDate->setFixedHeight(UiConstants::kFieldHeight);
    m_buyTime = new QTimeEdit(QTime::currentTime());
    m_buyTime->setDisplayFormat(tr("HH:mm:ss"));
    m_buyTime->setButtonSymbols(QAbstractSpinBox::NoButtons);
    m_buyTime->setFixedHeight(UiConstants::kFieldHeight);
    auto* dtRow = new QWidget;
    auto* dtL   = new QHBoxLayout(dtRow);
    dtL->setContentsMargins(0,0,0,0); dtL->setSpacing(4);
    dtL->addWidget(m_buyDate); dtL->addWidget(m_buyTime);
    m_statusLabels["date"] = addRow(grid, row, tr("Datum:"), dtRow);
    m_inputWidgets["date"] = m_buyDate;
    m_inputWidgets["time"] = m_buyTime;

    m_depotNumber = new QComboBox;
    m_depotNumber->setEditable(false);  // Only known depot numbers from Documents.xml allowed
    m_depotNumber->addItem(tr("— bitte wählen —"));
    // Ein Eintrag JE DEPOT aus Documents.xml. Der Bankname allein ist nicht
    // eindeutig (zwei Depots bei derselben Bank tragen ihn beide), deshalb
    // steht die Depotnummer im Anzeigetext und dient zugleich als item data.
    if (m_config) {
        for (const auto& depot : m_config->entries()) {
            if (!depot.depotNumber.isEmpty())
                // Show "BankName (DepotNr)" so the user knows which bank it belongs to
                m_depotNumber->addItem(
                    QStringLiteral("%1 (%2)").arg(depot.bankName, depot.depotNumber),
                    depot.depotNumber);  // store raw depot number as item data
        }
    }
    m_statusLabels["depotNumber"] = addRow(grid, row, tr("Depot number:"), m_depotNumber);

    m_orderNumber = new QLineEdit;
    m_statusLabels["orderNumber"] = addRow(grid, row, tr("Ordernummer:"), m_orderNumber);
    m_inputWidgets["orderNumber"]  = m_orderNumber;

    m_volume = new QLineEdit(ValueFormatter::formatVolumeForInput(0.0));
    m_volume->setAlignment(Qt::AlignRight);
    m_volume->setValidator(makeNumericValidator(0.0, 1e9, ValueFormatter::kVolumeDecimals, m_volume));
    m_statusLabels["volume"] = addRow(grid, row, tr("Anteile:"), m_volume, tr("Stk."));
    m_inputWidgets["volume"]  = m_volume;
    connect(m_volume, &QLineEdit::textChanged,
            this, &ViewShareAdd::recalcDerivedValues);

    m_price = new QLineEdit(QStringLiteral("0,0000"));
    m_price->setAlignment(Qt::AlignRight);
    m_price->setValidator(makeNumericValidator(0.0, 1e9, 4, m_price));
    m_statusLabels["price"] = addRow(grid, row, tr("Kurs:"), m_price, tr("€"));
    m_inputWidgets["price"]  = m_price;
    connect(m_price, &QLineEdit::textChanged,
            this, &ViewShareAdd::recalcDerivedValues);

    m_kurswert = new QLineEdit(QStringLiteral("0,00"));
    m_kurswert->setReadOnly(true);
    m_kurswert->setAlignment(Qt::AlignRight);
    m_kurswert->setStyleSheet("background: palette(midlight);");
    addRow(grid, row, tr("Kurswert:"), m_kurswert, tr("€"));

    m_provision = new QLineEdit(QStringLiteral("0,00"));
    m_provision->setAlignment(Qt::AlignRight);
    m_provision->setValidator(makeNumericValidator(0.0, 1e6, 2, m_provision));
    m_statusLabels["provision"] = addRow(grid, row, tr("Provision:"), m_provision, tr("€"));
    m_inputWidgets["provision"]  = m_provision;
    connect(m_provision, &QLineEdit::textChanged,
            this, &ViewShareAdd::recalcDerivedValues);

    m_brokerFee = new QLineEdit(QStringLiteral("0,00"));
    m_brokerFee->setAlignment(Qt::AlignRight);
    m_brokerFee->setValidator(makeNumericValidator(0.0, 1e6, 2, m_brokerFee));
    m_statusLabels["brokerFee"] = addRow(grid, row, tr("Courtage:"), m_brokerFee, tr("€"));
    m_inputWidgets["brokerFee"]  = m_brokerFee;
    connect(m_brokerFee, &QLineEdit::textChanged,
            this, &ViewShareAdd::recalcDerivedValues);

    m_traderFee = new QLineEdit(QStringLiteral("0,00"));
    m_traderFee->setAlignment(Qt::AlignRight);
    m_traderFee->setValidator(makeNumericValidator(0.0, 1e6, 2, m_traderFee));
    m_statusLabels["traderFee"] = addRow(grid, row, tr("Handelsplatzgebühr:"), m_traderFee, tr("€"));
    m_inputWidgets["traderFee"]  = m_traderFee;
    connect(m_traderFee, &QLineEdit::textChanged,
            this, &ViewShareAdd::recalcDerivedValues);

    m_gesGebuehren = new QLineEdit(QStringLiteral("0,00"));
    m_gesGebuehren->setReadOnly(true);
    m_gesGebuehren->setAlignment(Qt::AlignRight);
    m_gesGebuehren->setStyleSheet("background: palette(midlight);");
    addRow(grid, row, tr("Ges. Gebühren:"), m_gesGebuehren, tr("€"));

    m_reduction = new QLineEdit(QStringLiteral("0,00"));
    m_reduction->setAlignment(Qt::AlignRight);
    m_reduction->setValidator(makeNumericValidator(0.0, 1e6, 2, m_reduction));
    m_statusLabels["reduction"] = addRow(grid, row, tr("Rabatt:"), m_reduction, tr("€"));
    m_inputWidgets["reduction"]  = m_reduction;
    connect(m_reduction, &QLineEdit::textChanged,
            this, &ViewShareAdd::recalcDerivedValues);

    m_endbetrag = new QLineEdit(QStringLiteral("0,00"));
    m_endbetrag->setReadOnly(true);
    m_endbetrag->setAlignment(Qt::AlignRight);
    m_endbetrag->setStyleSheet("background: #d4edda; color: #155724; font-weight: bold;");
    addRow(grid, row, tr("Endbetrag:"), m_endbetrag, tr("€"));

    return gb;
}

// ─────────────────────────────────────────────────────────────────────────────
QGroupBox* ViewShareAdd::createDocumentGroup()
{
    auto* gb   = new QGroupBox(tr("  Dokument"));
    gb->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::MinimumExpanding);
    auto* grid = new QGridLayout(gb);
    grid->setColumnStretch(1, 1);
    grid->setContentsMargins(8, 8, 8, 10);
    int row = 0;

    m_documentPath = new QLineEdit;
    m_documentPath->setReadOnly(true);
    m_documentPath->setPlaceholderText(tr("Kein Dokument ausgewählt …"));

    // Reine Fallback-Anzeige, kein aktiver Auswahlweg — Icon je nach
    // Dateiendung, analog ViewBrokerageEdit::makeDocIconWidget() (20.07.2026,
    // siehe ARCHITECTURE.md "Offene Punkte / TODO"). Aktuell kann hier nur
    // PDF ausgewählt werden; die Logik bleibt für eine mögliche spätere
    // Erweiterung bewusst erhalten.
    m_docTypeIcon = new QLabel;
    m_docTypeIcon->setObjectName(QStringLiteral("docTypeIcon"));
    m_docTypeIcon->setFixedSize(16, 16);
    m_docTypeIcon->setAlignment(Qt::AlignCenter);

    m_btnBrowse = new QPushButton(IconProvider::icon(IconProvider::MenuFolderOpen16), QString());
    m_btnBrowse->setFixedWidth(36);
    m_btnBrowse->setToolTip(tr("PDF-Dokument auswählen"));
    connect(m_btnBrowse, &QPushButton::clicked, this, &ViewShareAdd::onBrowseDocument);

    auto* docRow = new QWidget;
    auto* docL   = new QHBoxLayout(docRow);
    docL->setContentsMargins(0,0,0,0); docL->setSpacing(4);
    docL->addWidget(m_documentPath, 1); docL->addWidget(m_docTypeIcon); docL->addWidget(m_btnBrowse);

    auto* label = new QLabel(tr("Dokument:"));
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    grid->addWidget(label,  row, 0);
    grid->addWidget(docRow, row, 1);
    ++row;

    // ── Parse status bar (hidden until a document is parsed) ──────────────
    m_parseProgress = new QProgressBar;
    m_parseProgress->setRange(0, 100);
    m_parseProgress->setValue(0);
    m_parseProgress->setFixedHeight(14);
    m_parseProgress->setFixedWidth(200);
    m_parseProgress->setTextVisible(false);
    m_parseProgress->setVisible(false);

    m_parseStatusIcon = new QLabel;
    m_parseStatusIcon->setFixedSize(18, 18);
    m_parseStatusIcon->setAlignment(Qt::AlignCenter);
    m_parseStatusIcon->setVisible(false);

    m_parseStatus = new QLabel;
    m_parseStatus->setVisible(false);
    m_parseStatus->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto* statusRow = new QWidget;
    // Platz für die Statuszeile von Anfang an freihalten (13.12.2026): sonst
    // wächst das Formular beim Einlesen eines Dokuments um diese Zeile, und
    // die Scrollbar erschiene trotz passender Starthöhe doch wieder.
    statusRow->setMinimumHeight(20);
    auto* statusLayout = new QHBoxLayout(statusRow);
    statusLayout->setContentsMargins(0, 2, 0, 0);
    statusLayout->setSpacing(6);
    statusLayout->addWidget(m_parseProgress);
    statusLayout->addWidget(m_parseStatusIcon);
    statusLayout->addWidget(m_parseStatus, 1);

    grid->addWidget(statusRow, row, 0, 1, 4);

    return gb;
}

// ─────────────────────────────────────────────────────────────────────────────
QWidget* ViewShareAdd::createPreviewPanel()
{
    // Auf DocumentPreviewPanel umgestellt (19.07.2026) — vorher eine
    // eigenständige Kopie desselben QPdfView-/pdftoppm-Codes ohne
    // Existenzprüfung der Datei (siehe ARCHITECTURE.md, "Offene Punkte /
    // TODO"). DocumentPreviewPanel bringt bereits ein eigenes GroupBox
    // ("Dokumenten-Vorschau") mit, kein zusätzlicher Wrapper nötig — analog
    // zu ViewBuyEdit/ViewSaleEdit/ViewDividendEdit/ViewBrokerageEdit.
    m_previewPanel = new DocumentPreviewPanel(this);
    return m_previewPanel;
}

// ─────────────────────────────────────────────────────────────────────────────
QWidget* ViewShareAdd::createButtonBar()
{
    auto* bar    = new QWidget;
    auto* layout = new QHBoxLayout(bar);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->addStretch(1);

    m_btnSave = new QPushButton(tr("Speichern"));
    m_btnSave->setDefault(true);
    m_btnSave->setIcon(IconProvider::icon(IconProvider::ButtonSave));
    m_btnSave->setMinimumWidth(110);
    m_btnSave->setFixedHeight(UiConstants::kButtonHeight);

    m_btnCancel = new QPushButton(tr("Abbrechen"));
    m_btnCancel->setIcon(IconProvider::icon(IconProvider::ButtonCancel));
    m_btnCancel->setMinimumWidth(110);
    m_btnCancel->setFixedHeight(UiConstants::kButtonHeight);

    layout->addWidget(m_btnSave);
    layout->addWidget(m_btnCancel);
    return bar;
}

// ─────────────────────────────────────────────────────────────────────────────
QLabel* ViewShareAdd::addRow(QGridLayout* grid, int& row,
                              const QString& labelText, QWidget* field,
                              const QString& unitText)
{
    field->setFixedHeight(UiConstants::kFieldHeight);

    auto* label = new QLabel(labelText);
    label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    grid->addWidget(label, row, 0);

    if (unitText.isEmpty()) {
        grid->addWidget(field, row, 1, 1, 2);
    } else {
        auto* unit = new QLabel(unitText);
        unit->setFixedWidth(26);
        unit->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        grid->addWidget(field, row, 1);
        grid->addWidget(unit,  row, 2);
    }

    auto* status = new QLabel;
    status->setFixedSize(20, 20);
    status->setAlignment(Qt::AlignCenter);
    grid->addWidget(status, row, 3);
    ++row;
    return status;
}

// ─────────────────────────────────────────────────────────────────────────────
// ── Slots ─────────────────────────────────────────────────────────────────────

void ViewShareAdd::onBrowseDocument()
{
    const QString root = AppSettings::instance().documentsRootPath();
    const QString startDir = !root.isEmpty() ? root : QString();

    const QString path = QFileDialog::getOpenFileName(
        this, tr("PDF-Dokument auswählen"), startDir,
        tr("PDF-Dokumente (*.pdf)"));

    if (path.isEmpty())
        return;

    if (!DocumentRootMigrator::isPathWithinRoot(path, root)) {
        OwnMessageBox::critical(this, tr("Fehler"),
            tr("Die gewählte Datei muss innerhalb des Dokument-Root-Verzeichnisses "
               "liegen:\n%1").arg(root));
        return;
    }

    // onDocumentSelected() now writes the path (+ type icon + preview) into
    // the view itself (same as PresenterShareSplitEdit::onDocumentSelected()),
    // so both this manual browse path and a document dropped onto "Direkte
    // Dokumentenerfassung" go through the identical single code path.
    m_presenter->onDocumentSelected(path);
}

void ViewShareAdd::recalcDerivedValues()
{
    // 06.09.2026: hier stand eine eigene Umwandlung, wortgleich zu
    // saParseDouble() weiter unten. Zwei Kopien in einer Datei bedeuteten
    // zwangslaeufig, dass die abgeleiteten Felder und die Lese-Zugriffe
    // denselben Fehler unabhaengig voneinander hatten.
    const auto parse = [](const QString& t) { return NumberParser::parse(t); };
    const double kw  = parse(m_volume->text()) * parse(m_price->text());
    const double ges = parse(m_provision->text()) + parse(m_brokerFee->text())
                       + parse(m_traderFee->text());
    const double end = kw + ges - parse(m_reduction->text());
    m_kurswert->setText(ValueFormatter::formatMoney(kw));
    m_gesGebuehren->setText(ValueFormatter::formatMoney(ges));
    m_endbetrag->setText(ValueFormatter::formatMoney(end));
}

// ─────────────────────────────────────────────────────────────────────────────
// ── IViewShareAdd read accessors ──────────────────────────────────────────────

QString  ViewShareAdd::wkn()              const { return m_wkn->text(); }
QString  ViewShareAdd::isin()             const { return m_isin->text(); }
QString  ViewShareAdd::name()             const { return m_name->text(); }
QDate    ViewShareAdd::listingDate()      const { return m_listingDate->date(); }
QString  ViewShareAdd::detailsWebsite()   const { return m_detailsWebsite->text(); }
QString  ViewShareAdd::marketPriceUrl()   const { return m_marketSource->url(); }
bool     ViewShareAdd::marketPriceUsesOwnUrl() const { return m_marketSource->usesOwnUrl(); }
QString  ViewShareAdd::marketPriceSymbol()const { return m_marketSource->symbol(); }
QString  ViewShareAdd::marketPriceExtra() const { return m_marketSource->extra(); }
QString  ViewShareAdd::dailyValuesUrl()   const { return m_dailySource->url(); }
bool     ViewShareAdd::dailyValuesUsesOwnUrl() const { return m_dailySource->usesOwnUrl(); }
QString  ViewShareAdd::dailyValuesSymbol()const { return m_dailySource->symbol(); }
QString  ViewShareAdd::dailyValuesExtra() const { return m_dailySource->extra(); }
QString  ViewShareAdd::dailyValuesCurrency() const { return m_dailySource->dailyCurrency(); }
QString  ViewShareAdd::orderNumber()      const { return m_orderNumber->text(); }
QString  ViewShareAdd::documentPath()     const { return m_documentPath->text(); }
QString  ViewShareAdd::dividendInterval() const { return m_divInterval->currentText(); }
QString  ViewShareAdd::countryInfo()      const { return m_countryInfo->currentText(); }

/**
 * @brief Liest ein Zahlenfeld dieses Dialogs.
 *
 * Delegiert seit 06.09.2026 an NumberParser. Vorher stand hier die sechste
 * zeichengleiche Kopie derselben Umwandlung -- und im Dialog sogar noch eine
 * siebte als Lambda in recalcDerivedValues(), die denselben Fehler ein
 * zweites Mal enthielt. Siehe ARCHITECTURE.md, "Zahlenfelder verlieren Werte
 * ab 1.000 beim Zuruecklesen".
 */
static double saParseDouble(const QString& text, bool* ok = nullptr)
{
    return NumberParser::parse(text, ok);
}

double   ViewShareAdd::volume()           const { return saParseDouble(m_volume->text());    }
double   ViewShareAdd::price()            const { return saParseDouble(m_price->text());     }
double   ViewShareAdd::provision()        const { return saParseDouble(m_provision->text()); }
double   ViewShareAdd::brokerFee()        const { return saParseDouble(m_brokerFee->text()); }
double   ViewShareAdd::traderFee()        const { return saParseDouble(m_traderFee->text()); }
double   ViewShareAdd::reduction()        const { return saParseDouble(m_reduction->text()); }
QString ViewShareAdd::depotNumber() const
{
    // Return the raw BankIdentifierValue stored as item data, not the display text
    const QVariant value = m_depotNumber->currentData();
    return value.isValid() ? value.toString() : QString();
}

ShareType ViewShareAdd::shareType() const
{
    return static_cast<ShareType>(m_shareType->currentData().toInt());
}

ShareParsingType ViewShareAdd::marketPriceParsingType() const
{
    return m_marketSource->source();
}

ShareParsingType ViewShareAdd::dailyValuesParsingType() const
{
    return m_dailySource->source();
}

QDateTime ViewShareAdd::buyDateTime() const
{
    return QDateTime(m_buyDate->date(), m_buyTime->time());
}

// ─────────────────────────────────────────────────────────────────────────────
// ── IViewShareAdd write methods ───────────────────────────────────────────────

bool ViewShareAdd::setFieldOk(const QString& field, const QString& value,
                              const QString& tooltip)
{
    // Waechter (02.09.2026): ein Feldschluessel, den dieser Dialog gar nicht
    // kennt, kam bis hierher als Erfolg zurueck. Keiner der drei
    // qobject_cast-Zweige greift, der depotNumber-Zweig auch nicht, also
    // blieb converted auf true — return true, obwohl der Wert nirgends
    // gelandet ist. Der Presenter zaehlte ihn als Treffer und die Statuszeile
    // meldete "Analyse OK — 8/8 Pflicht", waehrend an der Maske nicht einmal
    // ein Symbol stand. Ein Tippfehler auf der rechten Seite von
    // xmlNameToViewField() war damit vollstaendig unsichtbar. Siehe
    // ARCHITECTURE.md, "Feldschluessel-Tabellen sind an keiner Stelle
    // geprueft".
    if (!m_inputWidgets.contains(field) && !m_statusLabels.contains(field)) {
        qWarning() << "[ViewShareAdd] setFieldOk: unbekannter Feldschluessel" << field;
        return false;
    }

    // Einheitliche Bauweise seit 27.08.2026: der Feldzustand wird ERST AM
    // SCHLUSS gesetzt, ein Merker traegt das Ergebnis dorthin. Vorher setzten
    // die drei Editier-Dialoge das gruene Symbol ZUERST und riefen bei
    // misslungener Umwandlung mittendrin setFieldError() — das funktionierte
    // nur, weil dieses das Symbol wieder ueberschrieb, und liess sich nicht
    // als Rueckgabewert ausdruecken. Siehe ARCHITECTURE.md,
    // "Analyse-Statuszeile und Feldsymbole".
    bool    converted = true;
    QString rejected;   ///< Rohwert, an dem die Uebernahme gescheitert ist

    if (auto* le = qobject_cast<QLineEdit*>(m_inputWidgets.value(field))) {
        // Ein einziger QLineEdit-Zweig, nicht mehr zwei. Der zweite (weiter
        // unten, "Numeric QLineEdit") war toter Code: der erste fing bereits
        // JEDES QLineEdit ab, die Zahlenfelder kamen dort nie an. Aufgefallen
        // beim Beheben der Ordernummer-Umschreibung (22.08.2026) — siehe
        // ARCHITECTURE.md, "Rohwerte aus Belegen: eine Regel je Zieltyp".
        //
        // Zahlenfelder tragen einen QDoubleValidator; nur bei ihnen ist der
        // Punkt ein Dezimal- oder Tausendertrenner. WKN, ISIN, Name, die drei
        // URL-Felder und die Ordernummer bleiben zeichengetreu — bei einer
        // URL waere die Umschreibung besonders zerstoererisch.
        const bool numeric =
            qobject_cast<const QDoubleValidator*>(le->validator()) != nullptr;
        le->setText(numeric ? DocumentFieldValue::forNumericField(value)
                            : DocumentFieldValue::forTextField(value));
        // recalcDerivedValues() braucht es hier nicht: die Zahlenfelder sind
        // ueber textChanged bereits damit verbunden.
    } else if (auto* de = qobject_cast<QDateEdit*>(m_inputWidgets.value(field))) {
        const QDate d = DocumentFieldValue::toDate(value);
        if (d.isValid())
            de->setDate(d);
        else if (!value.isEmpty()) {
            converted = false;   // sonst bliebe still das heutige Datum stehen
            rejected  = value;
        }
    } else if (auto* te = qobject_cast<QTimeEdit*>(m_inputWidgets.value(field))) {
        const QTime t = DocumentFieldValue::toTime(value);
        if (t.isValid())
            te->setTime(t);
        else if (!value.isEmpty()) {
            converted = false;
            rejected  = value;
        }
    } else if (field == QStringLiteral("depotNumber")) {
        // Die Depotnummer wird NICHT dynamisch der Liste hinzugefuegt.
        // Steht sie nicht in Documents.xml, ist das ein Konfigurationsfehler,
        // den der Benutzer dort beheben muss: die Bestandspruefung pro Depot
        // (Dividenden-Stueckzahl am Ex-Tag) braucht eine eindeutige,
        // gepflegte Zuordnung. Bis 27.08.2026 blieb die Auswahl still auf dem Platzhalter
        // — der gruene Haken stand trotzdem, und das Speichern scheiterte
        // spaeter mit "Depotnummer fehlt".
        if (!value.isEmpty()) {
            QSignalBlocker block(m_depotNumber);
            bool matched = false;
            for (int i = 0; i < m_depotNumber->count(); ++i) {
                if (m_depotNumber->itemData(i).toString() == value.trimmed()) {
                    m_depotNumber->setCurrentIndex(i);
                    matched = true;
                    break;
                }
            }
            if (!matched) {
                converted = false;
                rejected  = value.trimmed();
            }
        }
    }

    if (!converted) {
        setFieldError(field, rejected);
        return false;
    }

    m_fieldStates[field] = FieldState::Ok;
    if (auto* lbl = m_statusLabels.value(field)) {
        lbl->setPixmap(IconProvider::icon(IconProvider::SearchOk).pixmap(16, 16));
        lbl->setToolTip(tooltip.isEmpty() ? tr("Aus PDF übernommen") : tooltip);
        lbl->setVisible(true);
    }
    return true;
}

void ViewShareAdd::setFieldError(const QString& field,
                                 const QString& rawValue)
{
    // Derselbe Waechter wie in setFieldOk(). Die Methode ist void und kann
    // nichts zurueckmelden, deshalb ist die Warnung hier die einzige Spur.
    if (!m_inputWidgets.contains(field) && !m_statusLabels.contains(field)) {
        qWarning() << "[ViewShareAdd] setFieldError: unbekannter Feldschluessel" << field;
        return;
    }

    // Bekannt, aber ohne Symbol — "time" teilt sich das Symbol mit "date".
    // Kein Fehler, hier ist nur nichts zu faerben.
    auto* lbl = m_statusLabels.value(field);
    if (!lbl) return;
    m_fieldStates[field] = FieldState::Error;
    lbl->setPixmap(IconProvider::icon(IconProvider::SearchFailed).pixmap(16, 16));
    // Der Rohwert im Tooltip (seit 27.08.2026) beantwortet beim Schreiben von
    // Regeln fuer Documents.xml die Frage, die die Statuszeile seit der
    // Umstellung auf "uebernommen statt gefunden" nicht mehr beantwortet:
    // hat die Regel gar nicht gegriffen, oder hat sie etwas Unbrauchbares
    // gefangen? Leer bei den Aufrufen aus der Live-Validierung.
    lbl->setToolTip(rawValue.isEmpty()
                        ? tr("Nicht im PDF gefunden — bitte manuell eingeben")
                        : tr("Nicht verwertbar: „%1“").arg(rawValue));
    lbl->setVisible(true);
}

void ViewShareAdd::setParseProgress(int percent, const QString& status)
{
    m_parseProgress->setVisible(true);
    m_parseStatusIcon->setVisible(true);
    m_parseStatus->setVisible(true);
    m_parseProgress->setValue(percent);
    m_parseStatus->setText(status);

    // During progress: SearchInfo; set to Ok/Failed/Warning by presenter at end
    if (percent < 100)
        m_parseStatusIcon->setPixmap(
            IconProvider::icon(IconProvider::SearchInfo).pixmap(16, 16));
}

void ViewShareAdd::setParseStatusIcon(int iconType)
{
    if (!m_parseStatusIcon) return;
    IconProvider::IconName name;
    switch (iconType) {
    case 0:  name = IconProvider::SearchOk;     break;
    case 1:  name = IconProvider::SearchFailed; break;
    default: name = IconProvider::SearchInfo;   break;
    }
    m_parseStatusIcon->setPixmap(IconProvider::icon(name).pixmap(16, 16));
    m_parseStatusIcon->setVisible(true);
}

void ViewShareAdd::setUiBusy(bool busy)
{
    if (m_formPanel)
        m_formPanel->setDisabled(busy);

    m_btnSave->setDisabled(busy);
    m_btnCancel->setDisabled(busy);

    if (busy) {
        QApplication::setOverrideCursor(Qt::WaitCursor);
        m_parseProgress->setVisible(true);
        m_parseStatusIcon->setVisible(true);
        m_parseStatus->setVisible(true);
        m_parseStatusIcon->setPixmap(
            IconProvider::icon(IconProvider::SearchInfo).pixmap(16, 16));
    } else {
        QApplication::restoreOverrideCursor();
        m_parseProgress->setValue(100);
        if (m_formPanel) m_formPanel->update();
        update();
    }
}

void ViewShareAdd::setDocumentPath(const QString& path)
{
    m_documentPath->setText(path);

    // Fallback-Icon je nach Dateiendung — siehe createDocumentGroup()/onBrowseDocument().
    const QString ext = QFileInfo(path).suffix().toLower();
    IconProvider::IconName iconName;
    if (ext == QStringLiteral("pdf"))
        iconName = IconProvider::DocPdfImage16;
    else if (ext == QStringLiteral("doc") || ext == QStringLiteral("docx"))
        iconName = IconProvider::DocWordImage16;
    else if (ext == QStringLiteral("xls") || ext == QStringLiteral("xlsx"))
        iconName = IconProvider::DocExcelImage16;
    else
        iconName = IconProvider::SearchFailed2;
    m_docTypeIcon->setPixmap(IconProvider::icon(iconName).pixmap(16, 16));
    m_docTypeIcon->setToolTip(path);

    m_previewPanel->showDocument(path);
}

void ViewShareAdd::setDocumentPreview(const QString& /*text*/)
{
    // Plain text is only used internally by the parser.
    // Visual preview is handled by m_previewPanel->showDocument() via onBrowseDocument().
}

void ViewShareAdd::showError(const QString& message)
{
    OwnMessageBox::critical(this, tr("Fehler"), message);
}

void ViewShareAdd::markMissingFieldsAsFailed()
{
    // Evaluate every required field based on current widget content — not on
    // the stored FieldState. This ensures that fields the user filled manually
    // after parsing show Ok, and fields cleared again show Failed.

    // Helper: is a QLineEdit non-empty?
    auto lineOk = [](QLineEdit* le) {
        return le && !le->text().trimmed().isEmpty();
    };

    // Evaluate each required field against its widget value
    struct FieldCheck {
        QString   key;
        bool      ok;
    };

    const QList<FieldCheck> checks = {
        { QStringLiteral("wkn"),          lineOk(m_wkn)                                      },
        // v1.38.0: nicht nur ausgefüllt, sondern mit gültiger Prüfziffer.
        { QStringLiteral("isin"),         IsinValidator::isValid(m_isin->text())             },
        { QStringLiteral("name"),         lineOk(m_name)                                     },
        { QStringLiteral("listingDate"),  m_listingDate->date() < QDate::currentDate()       },
        { QStringLiteral("detailsWebsite"), lineOk(m_detailsWebsite)                         },
        // v1.34.0: eigene URL nicht leer bzw. Kürzel (und ggf. Zusatz) gesetzt.
        { QStringLiteral("marketUrl"),    m_marketSource->isComplete()                       },
        { QStringLiteral("dailyUrl"),     m_dailySource->isComplete()                        },
        { QStringLiteral("date"),         m_buyDate->date().isValid()                        },
        { QStringLiteral("depotNumber"),  !m_depotNumber->currentData().toString().isEmpty() },
        { QStringLiteral("orderNumber"),  lineOk(m_orderNumber)                              },
        { QStringLiteral("volume"),       saParseDouble(m_volume->text()) > 0.0              },
        { QStringLiteral("price"),        saParseDouble(m_price->text())  > 0.0              },
    };

    for (const auto& check : checks) {
        auto* lbl = m_statusLabels.value(check.key);
        if (!lbl) continue;

        if (check.ok) {
            // Field is filled — show Ok only if it was previously marked
            // (i.e. has a status label). Don't override Ok from the parser.
            if (m_fieldStates.value(check.key, FieldState::Untouched) != FieldState::Ok) {
                m_fieldStates[check.key] = FieldState::Ok;
                lbl->setPixmap(
                    IconProvider::icon(IconProvider::SearchOk).pixmap(16, 16));
                lbl->setToolTip(tr("Feld ausgefüllt"));
            }
        } else {
            // Field is empty/invalid — mark as failed
            m_fieldStates[check.key] = FieldState::Error;
            lbl->setPixmap(
                IconProvider::icon(IconProvider::SearchFailed).pixmap(16, 16));
            lbl->setToolTip(tr("Pflichtfeld — bitte ausfüllen"));
        }
    }
}

bool ViewShareAdd::hasMissingRequiredFields(QStringList& missingFields) const
{
    // Use the same widget-content checks as markMissingFieldsAsFailed()
    // so both methods are always consistent with each other.
    missingFields.clear();

    auto lineEmpty = [](QLineEdit* le) {
        return !le || le->text().trimmed().isEmpty();
    };

    if (lineEmpty(m_wkn))            missingFields.append(tr("WKN"));
    if (lineEmpty(m_isin))           missingFields.append(tr("ISIN"));
    if (lineEmpty(m_name))           missingFields.append(tr("Name"));
    if (m_listingDate->date() >= QDate::currentDate())
                                     missingFields.append(tr("Börsennotierung"));
    if (lineEmpty(m_detailsWebsite)) missingFields.append(tr("Details-Webseite"));
    if (!m_marketSource->isComplete()) missingFields.append(tr("Markt-Werte-Webseite"));
    if (!m_dailySource->isComplete())  missingFields.append(tr("Tages-Werte-Webseite"));
    if (!m_buyDate->date().isValid())missingFields.append(tr("Datum"));
    if (m_depotNumber->currentData().toString().isEmpty())
                                     missingFields.append(tr("Depotnummer"));
    if (lineEmpty(m_orderNumber))    missingFields.append(tr("Ordernummer"));
    if (saParseDouble(m_volume->text()) <= 0.0) missingFields.append(tr("Anteile"));
    if (saParseDouble(m_price->text())  <= 0.0) missingFields.append(tr("Kurs"));

    return !missingFields.isEmpty();
}

void ViewShareAdd::onParseFinished()
{
    // Only required fields that were not touched by the parser get SearchInfo.
    // Optional fields (provision, brokerFee, traderFee, reduction, document)
    // never get a status icon — they stay empty by default.
    static const QStringList requiredFieldKeys = {
        QStringLiteral("wkn"),
        QStringLiteral("isin"),
        QStringLiteral("name"),
        QStringLiteral("listingDate"),
        QStringLiteral("detailsWebsite"),
        QStringLiteral("marketUrl"),
        QStringLiteral("dailyUrl"),
        QStringLiteral("date"),
        QStringLiteral("depotNumber"),
        QStringLiteral("orderNumber"),
        QStringLiteral("volume"),
        QStringLiteral("price"),
    };

    for (const QString& field : requiredFieldKeys) {
        bool shouldShowInfo = false;

        if (field == QStringLiteral("listingDate")) {
            // Show info icon if still on the future-date sentinel
            shouldShowInfo = (m_listingDate->date() >= QDate::currentDate());
        } else {
            shouldShowInfo = (m_fieldStates.value(field, FieldState::Untouched)
                              == FieldState::Untouched);
        }

        if (shouldShowInfo) {
            m_fieldStates[field] = FieldState::Info;
            if (auto* lbl = m_statusLabels.value(field)) {
                lbl->setPixmap(
                    IconProvider::icon(IconProvider::SearchInfo).pixmap(16, 16));
                lbl->setToolTip(tr("Wert fehlt noch — bitte manuell eingeben"));
            }
        }
    }
}

void ViewShareAdd::acceptAndClose()
{
    QDialog::accept();
}

// ── hasUnreadableFields ───────────────────────────────────────────────────────

bool ViewShareAdd::hasUnreadableFields(QStringList& fieldKeys) const
{
    fieldKeys.clear();

    // Bewusst ueber die Member-Zeiger und nicht ueber m_inputWidgets: nicht
    // jedes Zahlenfeld ist dort registriert — in ViewDividendEdit fehlen die
    // drei Steuerfelder —, und eine Liste, die stillschweigend Felder
    // auslaesst, waere hier besonders unangenehm: sie wuerde melden, es sei
    // alles in Ordnung. Siehe ARCHITECTURE.md, "Unlesbare Zahleneingaben
    // werden nicht gemeldet" (07.09.2026).
    const QList<QPair<QString, const QLineEdit*>> numericFields = {
        { QStringLiteral("volume"), m_volume },
        { QStringLiteral("price"), m_price },
        { QStringLiteral("provision"), m_provision },
        { QStringLiteral("brokerFee"), m_brokerFee },
        { QStringLiteral("traderFee"), m_traderFee },
        { QStringLiteral("reduction"), m_reduction },
    };

    for (const auto& [key, edit] : numericFields) {
        if (!edit)
            continue;
        bool ok = false;
        saParseDouble(edit->text(), &ok);
        if (!ok)
            fieldKeys.append(key);
    }

    return !fieldKeys.isEmpty();
}

// ── Ticker-Liste EODHD (v1.38.0) ──────────────────────────────────────────────

void ViewShareAdd::setNetworkAccessManager(QNetworkAccessManager* networkManager)
{
    m_dailySource->setNetworkAccessManager(networkManager);
}

QStringList ViewShareAdd::dataSourceActivityLog() const
{
    return m_dailySource->activityLog();
}

QStringList ViewShareAdd::dataSourceActivityProblems() const
{
    return m_dailySource->activityProblems();
}

bool ViewShareAdd::dataSourceUsedNetwork() const
{
    return m_dailySource->usedNetwork();
}
