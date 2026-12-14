// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "DataSourceEditor.h"

#include "../utils/ShareApiSource.h"
#include "../IconProvider.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QSignalBlocker>
#include <QWidget>

namespace {

QString parsingTypeText(ShareParsingType type)
{
    // Gleiche Texte wie bis v1.33.0 in beiden Dialogen — Tests und Nutzer
    // finden die Einträge daran wieder.
    switch (type) {
    case ShareParsingType::Regex:      return QStringLiteral("Regex");
    case ShareParsingType::ApiOnVista: return QStringLiteral("ApiOnVista");
    case ShareParsingType::ApiYahoo:   return QStringLiteral("ApiYahoo");
    case ShareParsingType::ApiEodhd:   return QStringLiteral("ApiEodhd");
    }
    return {};
}

} // namespace

// ── Constructor ───────────────────────────────────────────────────────────────

DataSourceEditor::DataSourceEditor(ShareApiUrl::Usage usage,
                                   const QList<ShareParsingType>& offeredSources,
                                   bool offerSuggestion,
                                   QWidget* parentWidget)
    : QObject(parentWidget)
    , m_usage(usage)
    , m_offerSuggestion(offerSuggestion)
{
    // ── Zeile 1: Quelle, Kürzel, Zusatz, eigene URL ───────────────────────
    m_sourceRow = new QWidget(parentWidget);
    auto* rowLayout = new QHBoxLayout(m_sourceRow);
    rowLayout->setContentsMargins(0, 0, 0, 0);
    rowLayout->setSpacing(4);

    m_sourceCombo = new QComboBox(m_sourceRow);
    for (ShareParsingType type : offeredSources)
        m_sourceCombo->addItem(parsingTypeText(type), static_cast<int>(type));

    m_symbolLabel = new QLabel(tr("Kürzel:"), m_sourceRow);
    m_symbolEdit  = new QLineEdit(m_sourceRow);
    m_symbolEdit->setObjectName(QStringLiteral("symbolEdit"));
    m_extraLabel  = new QLabel(tr("Zusatz:"), m_sourceRow);
    m_extraEdit   = new QLineEdit(m_sourceRow);
    m_extraEdit->setObjectName(QStringLiteral("extraEdit"));
    m_ownUrlCheck = new QCheckBox(tr("eigene URL"), m_sourceRow);
    m_ownUrlCheck->setObjectName(QStringLiteral("ownUrlCheck"));
    m_ownUrlCheck->setToolTip(tr("Angehakt: die URL unten gilt so, wie sie dort steht.\n"
                                 "Nicht angehakt: die URL entsteht beim Abruf aus der Vorlage "
                                 "der Quelle und dem Kürzel."));

    rowLayout->addWidget(m_sourceCombo, 0);
    rowLayout->addWidget(m_symbolLabel, 0);
    rowLayout->addWidget(m_symbolEdit,  2);
    rowLayout->addWidget(m_extraLabel,  0);
    rowLayout->addWidget(m_extraEdit,   1);
    rowLayout->addStretch(0);
    rowLayout->addWidget(m_ownUrlCheck, 0);

    // ── Zeile 2: URL (eigene URL oder Vorschau) ───────────────────────────
    m_urlEdit = new QLineEdit(parentWidget);
    m_urlEdit->setObjectName(QStringLiteral("urlEdit"));
    m_urlEdit->setPlaceholderText(tr("https://…"));

    // ── Zeile 3: Stand des API-Schlüssels ─────────────────────────────────
    m_keyState = new QLabel(parentWidget);
    m_keyState->setObjectName(QStringLiteral("keyStateLabel"));

    // ── Zeile 4: Umstell-Hinweis (nur Bearbeiten) ─────────────────────────
    m_suggestionRow = new QWidget(parentWidget);
    auto* hintLayout = new QHBoxLayout(m_suggestionRow);
    hintLayout->setContentsMargins(0, 0, 0, 0);
    hintLayout->setSpacing(6);
    // Info-Icon edit_info_24.png (14.12.2026, vorher search_info) hinter dem
    // Knopf (13.12.2026, Nessies Wahl) statt des
    // früheren Unicode-Zeichens "ℹ" vor dem Text, das je nach Schrift nur
    // als "i" erschien. Position und Größe (16 px) wie die Status-Icons
    // hinter den Feldern in den Dialogen mit Beleg-Einlesen.
    auto* hintIcon = new QLabel(m_suggestionRow);
    hintIcon->setObjectName(QStringLiteral("suggestionIcon"));
    hintIcon->setPixmap(IconProvider::icon(IconProvider::EditInfo).pixmap(16, 16));
    hintIcon->setFixedSize(16, 16);
    m_suggestionText   = new QLabel(m_suggestionRow);
    m_suggestionButton = new QPushButton(m_suggestionRow);
    m_suggestionButton->setObjectName(QStringLiteral("suggestionButton"));
    hintLayout->addWidget(m_suggestionText, 0);
    hintLayout->addWidget(m_suggestionButton, 0);
    hintLayout->addWidget(hintIcon, 0);
    hintLayout->addStretch(1);
    m_suggestionRow->setVisible(false);

    connect(m_sourceCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int) { refresh(true); });
    connect(m_ownUrlCheck, &QCheckBox::toggled, this, [this](bool) { refresh(true); });
    connect(m_symbolEdit, &QLineEdit::textChanged, this, [this](const QString&) { refresh(false); });
    connect(m_extraEdit,  &QLineEdit::textChanged, this, [this](const QString&) { refresh(false); });
    connect(m_urlEdit,    &QLineEdit::textChanged, this, [this](const QString&) {
        if (!m_showsPreview)
            refresh(false);
    });
    connect(m_symbolEdit, &QLineEdit::editingFinished,
            this, &DataSourceEditor::symbolEditingFinished);
    connect(m_suggestionButton, &QPushButton::clicked, this, &DataSourceEditor::applySuggestion);

    refresh(true);
}

// ── Laden ─────────────────────────────────────────────────────────────────────

void DataSourceEditor::load(ShareParsingType source, const QString& symbol,
                            const QString& extra, const QString& url)
{
    {
        const QSignalBlocker b1(m_sourceCombo);
        const QSignalBlocker b2(m_symbolEdit);
        const QSignalBlocker b3(m_extraEdit);
        const QSignalBlocker b4(m_urlEdit);
        const QSignalBlocker b5(m_ownUrlCheck);

        const int index = m_sourceCombo->findData(static_cast<int>(source));
        if (index >= 0)
            m_sourceCombo->setCurrentIndex(index);
        m_symbolEdit->setText(symbol.trimmed());
        m_extraEdit->setText(extra.trimmed());
        m_showsPreview = false;
        m_ownUrl.clear();
        m_urlEdit->setText(url);
        m_ownUrlCheck->setChecked(symbol.trimmed().isEmpty());
    }
    // Keine Vorbelegung beim Laden: was gespeichert ist, wird gezeigt.
    refresh(false);
}

void DataSourceEditor::setShareIdentity(const QString& isin, const QString& wkn, ShareType type)
{
    m_isin      = isin.trimmed();
    m_wkn       = wkn.trimmed();
    m_shareType = type;
    refresh(true);
}

// ── Lesen ─────────────────────────────────────────────────────────────────────

ShareParsingType DataSourceEditor::source() const
{
    return static_cast<ShareParsingType>(m_sourceCombo->currentData().toInt());
}

void DataSourceEditor::setSource(ShareParsingType source)
{
    const int index = m_sourceCombo->findData(static_cast<int>(source));
    if (index >= 0)
        m_sourceCombo->setCurrentIndex(index);
}

bool DataSourceEditor::usesOwnUrl() const
{
    return !ShareApiUrl::supportsTemplate(source(), m_usage) || m_ownUrlCheck->isChecked();
}

void DataSourceEditor::setUsesOwnUrl(bool own)
{
    m_ownUrlCheck->setChecked(own);
}

QString DataSourceEditor::symbol() const
{
    return usesOwnUrl() ? QString() : m_symbolEdit->text().trimmed();
}

QString DataSourceEditor::extra() const
{
    if (usesOwnUrl()
        || !ShareApiUrl::templateUsesExtra(ShareApiUrl::effectiveTemplate(source(), m_usage)))
        return {};
    return m_extraEdit->text().trimmed();
}

QString DataSourceEditor::url() const
{
    return m_showsPreview ? m_ownUrl : m_urlEdit->text();
}

bool DataSourceEditor::isComplete() const
{
    if (usesOwnUrl())
        return !url().trimmed().isEmpty();
    if (symbol().isEmpty())
        return false;
    const bool needsExtra =
        ShareApiUrl::templateUsesExtra(ShareApiUrl::effectiveTemplate(source(), m_usage));
    return !needsExtra || !extra().isEmpty();
}

QString DataSourceEditor::keyStateText() const
{
    const ShareParsingType type = source();
    if (type == ShareParsingType::Regex)
        return tr("nicht nötig");

    const ShareApiSource::Source src = ShareApiSource::sourceFor(type);
    if (!src.apiKey.isEmpty())
        return tr("hinterlegt");
    if (src.requiresApiKey)
        return tr("fehlt – bitte unter \"API-Einstellung\" eintragen");
    return tr("nicht hinterlegt");
}

// ── Zusammenspiel ─────────────────────────────────────────────────────────────

void DataSourceEditor::adoptSymbolFrom(const DataSourceEditor& other)
{
    if (other.source() != source() || usesOwnUrl())
        return;
    if (!m_symbolEdit->text().trimmed().isEmpty() || other.symbol().isEmpty())
        return;
    m_symbolEdit->setText(other.symbol());
}

void DataSourceEditor::applySuggestion()
{
    const QString suggestion = m_suggestedSymbol;
    if (suggestion.isEmpty())
        return;
    {
        const QSignalBlocker block(m_symbolEdit);
        m_symbolEdit->setText(suggestion);
    }
    // Das Abhaken schiebt die eigene URL in m_ownUrl (refresh), sie bleibt
    // also erhalten und kommt beim erneuten Anhaken zurück.
    m_ownUrlCheck->setChecked(false);
    refresh(false);
}

// ── refresh ───────────────────────────────────────────────────────────────────

void DataSourceEditor::refresh(bool prefill)
{
    if (m_refreshing)
        return;
    m_refreshing = true;

    const ShareParsingType type     = source();
    const bool             template_ = ShareApiUrl::supportsTemplate(type, m_usage);
    const QString          tmpl     = ShareApiUrl::effectiveTemplate(type, m_usage);
    const bool             own      = usesOwnUrl();
    const bool             showSymbol = template_ && !own;

    m_ownUrlCheck->setVisible(template_);
    m_symbolLabel->setVisible(showSymbol);
    m_symbolEdit->setVisible(showSymbol);
    m_symbolEdit->setPlaceholderText(ShareApiUrl::symbolHint(type));

    const bool showExtra = showSymbol && ShareApiUrl::templateUsesExtra(tmpl);
    m_extraLabel->setVisible(showExtra);
    m_extraEdit->setVisible(showExtra);

    // Vorbelegung (Konzept 12.12.2026): EODHD führt Fonds unter der ISIN an
    // der Pseudo-Börse EUFUND. Nur beim Wechsel von Quelle, Häkchen oder
    // Stammdaten — ein bewusst geleertes Feld füllt sich nicht von selbst neu.
    if (prefill && showSymbol && type == ShareParsingType::ApiEodhd
        && m_shareType == ShareType::Fond && !m_isin.isEmpty()
        && m_symbolEdit->text().trimmed().isEmpty())
    {
        const QSignalBlocker block(m_symbolEdit);
        m_symbolEdit->setText(m_isin + QStringLiteral(".EUFUND"));
    }

    // URL-Feld: eigene URL editierbar, sonst Vorschau der Vorlage.
    if (!own) {
        if (!m_showsPreview) {
            m_ownUrl       = m_urlEdit->text();
            m_showsPreview = true;
        }
        const QSignalBlocker block(m_urlEdit);
        m_urlEdit->setReadOnly(true);
        if (m_symbolEdit->text().trimmed().isEmpty()) {
            m_urlEdit->clear();
            m_urlEdit->setPlaceholderText(tr("Kürzel eintragen — die URL entsteht aus der Vorlage"));
        } else {
            // Schlüssel als "***" dort, wo der Parser ihn anhängt (v1.35.0) —
            // die URL lässt sich so kopieren und z. B. mit curl testen.
            const QString preview = ShareApiSource::maskedPreviewUrl(type, previewUrl());
            m_urlEdit->setText(preview);
            m_urlEdit->setPlaceholderText(preview.isEmpty()
                                              ? tr("Aus Vorlage und Kürzel entsteht keine gültige URL")
                                              : QString());
        }
        m_urlEdit->setToolTip(tr("Vorschau: so entsteht die URL beim Abruf aus der Vorlage "
                                 "der Quelle.") + QLatin1Char('\n')
                              + ShareApiSource::previewKeyHint(type));
    } else {
        if (m_showsPreview) {
            const QSignalBlocker block(m_urlEdit);
            m_urlEdit->setText(m_ownUrl);
            m_showsPreview = false;
        }
        m_urlEdit->setReadOnly(false);
        m_urlEdit->setPlaceholderText(tr("https://…"));
        m_urlEdit->setToolTip(QString());
    }

    // Schlüssel-Status statt Schlüssel (Nessies Entscheidung 12.12.2026).
    const QString keyText = keyStateText();
    m_keyState->setText(keyText);
    QPalette keyPalette = m_keyState->palette();
    keyPalette.setColor(QPalette::WindowText,
                        type != ShareParsingType::Regex
                                && ShareApiSource::sourceFor(type).requiresApiKey
                                && ShareApiSource::sourceFor(type).apiKey.isEmpty()
                            ? QColor(Qt::red)
                            : m_sourceRow->palette().color(QPalette::WindowText));
    m_keyState->setPalette(keyPalette);

    // Umstell-Hinweis: eigene URL, die zur Vorlage passt.
    m_suggestedSymbol.clear();
    if (m_offerSuggestion && template_ && own) {
        m_suggestedSymbol = ShareApiUrl::extractSymbol(type, m_usage, m_urlEdit->text(),
                                                       m_isin, m_wkn);
    }
    const bool showSuggestion = !m_suggestedSymbol.isEmpty();
    if (showSuggestion) {
        m_suggestionText->setText(tr("Diese URL passt zur Vorlage."));
        m_suggestionButton->setText(tr("Auf Kürzel „%1“ umstellen").arg(m_suggestedSymbol));
    }
    m_suggestionRow->setVisible(showSuggestion);

    m_refreshing = false;
    emit changed();
}

QString DataSourceEditor::previewUrl() const
{
    ShareObject share;
    share.setIsin(m_isin);
    share.setWkn(m_wkn);

    const QDate today = QDate::currentDate();
    if (m_usage == ShareApiUrl::Usage::MarketPrice) {
        share.setMarketPriceParsingType(source());
        share.setMarketPriceSymbol(m_symbolEdit->text().trimmed());
        share.setMarketPriceExtra(m_extraEdit->text().trimmed());
        const ShareApiUrl::Result r = ShareApiUrl::buildMarketPriceUrl(share, today);
        return r.ok() ? r.url : QString();
    }

    share.setDailyValuesParsingType(source());
    share.setDailyValuesSymbol(m_symbolEdit->text().trimmed());
    share.setDailyValuesExtra(m_extraEdit->text().trimmed());
    // Beispiel wie im Konzept: letzter Tageswert vor einem Jahr.
    const ShareApiUrl::Result r =
        ShareApiUrl::buildDailyValuesUrl(share, today.addYears(-1), today);
    return r.ok() ? r.url : QString();
}
