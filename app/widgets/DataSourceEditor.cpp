// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "DataSourceEditor.h"

#include "../utils/ShareApiSource.h"
#include "../utils/IsinValidator.h"
#include "../utils/ExchangeCatalog.h"
#include "../utils/TickerCatalog.h"
#include "../utils/TickerListUpdater.h"
#include "../utils/CurrencyConverter.h"
#include "../repositories/ShareTickerRepository.h"
#include "../config/AppSettings.h"
#include "../IconProvider.h"
#include "../../libs/parser/src/Parser.h"

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QLocale>
#include <QUrl>
#include <QDate>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPushButton>
#include <QSignalBlocker>
#include <QWidget>

#include <algorithm>

namespace {

QString tickerProvider()
{
    return QString::fromLatin1(TickerListUpdater::kProvider);
}

/// Eintrag der Auswahlliste: "EUNL.XETRA — XETRA · EUR · ETF (Hauptbörse)".
QString tickerItemText(const ShareTicker& ticker)
{
    QStringList parts;
    parts << ticker.exchange;
    if (!ticker.currency.isEmpty())
        parts << ticker.currency;
    if (!ticker.type.isEmpty())
        parts << ticker.type;
    QString text = QStringLiteral("%1 — %2").arg(ticker.symbol(), parts.join(QStringLiteral(" · ")));
    if (ticker.isPrimary)
        text += QCoreApplication::translate("DataSourceEditor", " (Hauptbörse)");
    return text;
}

/// Zeitraum des Testabrufs (Nessies Konzept: die letzten 14 Tage).
constexpr int kTestFetchDays = 14;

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
    , m_requireListedTicker(!offerSuggestion)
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

    // Auswahlliste der EODHD-Ticker (v1.38.0), nur im Ticker-Modus sichtbar.
    m_tickerCombo = new QComboBox(m_sourceRow);
    m_tickerCombo->setObjectName(QStringLiteral("tickerCombo"));
    m_tickerCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_tickerCombo->setMinimumContentsLength(24);
    m_tickerCombo->setVisible(false);

    rowLayout->addWidget(m_sourceCombo, 0);
    rowLayout->addWidget(m_symbolLabel, 0);
    rowLayout->addWidget(m_symbolEdit,  2);
    rowLayout->addWidget(m_tickerCombo, 2);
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

    // ── Zeile 5: Ticker-Liste (nur Tageswerte EODHD, v1.38.0) ─────────────
    m_tickerRow = new QWidget(parentWidget);
    m_tickerRow->setObjectName(QStringLiteral("tickerRow"));
    auto* tickerLayout = new QHBoxLayout(m_tickerRow);
    tickerLayout->setContentsMargins(0, 0, 0, 0);
    tickerLayout->setSpacing(6);
    m_tickerSearchButton = new QPushButton(tr("Ticker suchen"), m_tickerRow);
    m_tickerSearchButton->setObjectName(QStringLiteral("tickerSearchButton"));
    m_tickerSearchButton->setToolTip(tr("Fragt EODHD nach allen Tickern zur ISIN (1 Abruf) "
                                        "und speichert die Liste im Portfolio."));
    m_tickerTestButton = new QPushButton(tr("Testabruf"), m_tickerRow);
    m_tickerTestButton->setObjectName(QStringLiteral("tickerTestButton"));
    m_tickerTestButton->setToolTip(tr("Holt die Tageswerte der letzten %1 Tage für den "
                                      "gewählten Ticker (1 Abruf). Speichert nichts.")
                                       .arg(kTestFetchDays));
    m_tickerStatus = new QLabel(m_tickerRow);
    m_tickerStatus->setObjectName(QStringLiteral("tickerStatusLabel"));
    m_tickerStatus->setWordWrap(true);
    tickerLayout->addWidget(m_tickerSearchButton, 0);
    tickerLayout->addWidget(m_tickerTestButton, 0);
    tickerLayout->addWidget(m_tickerStatus, 1);
    m_tickerRow->setVisible(false);

    // ── Zeile 6: Währung der Tageswerte (v1.42.0) ─────────────────────────
    if (m_usage == ShareApiUrl::Usage::DailyValues) {
        m_currencyRow = new QWidget(parentWidget);
        m_currencyRow->setObjectName(QStringLiteral("currencyRow"));
        auto* currencyLayout = new QHBoxLayout(m_currencyRow);
        currencyLayout->setContentsMargins(0, 0, 0, 0);
        currencyLayout->setSpacing(6);
        m_currencyCombo = new QComboBox(m_currencyRow);
        m_currencyCombo->setObjectName(QStringLiteral("currencyCombo"));
        m_currencyCombo->setEditable(true);
        m_currencyCombo->setInsertPolicy(QComboBox::NoInsert);
        m_currencyCombo->addItems({ QStringLiteral("EUR"), QStringLiteral("USD"),
                                    QStringLiteral("GBP"), QStringLiteral("GBX"),
                                    QStringLiteral("CHF"), QStringLiteral("JPY"),
                                    QStringLiteral("CAD"), QStringLiteral("AUD"),
                                    QStringLiteral("DKK"), QStringLiteral("NOK"),
                                    QStringLiteral("SEK") });
        m_currencyCombo->setToolTip(tr("Währung, in der die Quelle die Tageswerte liefert. "
                                       "Alles außer EUR wird beim Abruf mit dem Devisenkurs "
                                       "des Tages in EUR umgerechnet."));
        m_currencyHint = new QLabel(m_currencyRow);
        m_currencyHint->setObjectName(QStringLiteral("currencyHint"));
        m_currencyHint->setWordWrap(true);
        currencyLayout->addWidget(m_currencyCombo, 0);
        currencyLayout->addWidget(m_currencyHint, 1);
        connect(m_currencyCombo, &QComboBox::currentTextChanged,
                this, [this](const QString&) { updateCurrencyRow(); emit changed(); });
    }

    connect(m_tickerCombo, QOverload<int>::of(&QComboBox::activated),
            this, &DataSourceEditor::onTickerChosen);
    connect(m_tickerSearchButton, &QPushButton::clicked, this, &DataSourceEditor::searchTickers);
    connect(m_tickerTestButton,   &QPushButton::clicked, this, &DataSourceEditor::testFetch);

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

DataSourceEditor::~DataSourceEditor() = default;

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
    // Hinzufügen: nur ein Ticker aus der Liste gilt als gewählt (v1.38.0).
    if (isTickerMode() && m_requireListedTicker)
        return TickerCatalog::indexOfSymbol(m_tickers, symbol()) >= 0;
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
    // Im Ticker-Modus wird nur aus der Liste gewählt (v1.38.0).
    if (other.source() != source() || usesOwnUrl() || isTickerMode())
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

    updateTickerUi();
    updateCurrencyRow();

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

// ── Ticker-Auswahl EODHD (v1.38.0) ────────────────────────────────────────────

// ── Währung der Tageswerte (v1.42.0) ──────────────────────────────────────────

namespace {

// Speicherform wie DailyValuesCurrency::storedForm() (EUR = leer) — hier
// ohne dessen .cpp, damit die Dialog-Tests keine Repositorys mehr brauchen.
QString storedCurrency(const QString& currency)
{
    const QString code = currency.trimmed();
    return CurrencyConverter::isEuro(code) ? QString() : code;
}

} // namespace

QString DataSourceEditor::listedCurrency() const
{
    return TickerCatalog::currencyOf(m_tickers, m_symbolEdit->text().trimmed());
}

QString DataSourceEditor::dailyCurrency() const
{
    if (!m_currencyCombo)
        return {};
    if (isTickerMode()) {
        const QString listed = listedCurrency();
        if (!listed.isEmpty())
            return storedCurrency(listed);
    }
    return storedCurrency(m_currencyCombo->currentText());
}

void DataSourceEditor::setDailyCurrency(const QString& currency)
{
    if (!m_currencyCombo)
        return;
    const QString code = currency.trimmed().isEmpty() ? QStringLiteral("EUR") : currency.trimmed();
    const int index = m_currencyCombo->findText(code);
    if (index >= 0)
        m_currencyCombo->setCurrentIndex(index);
    else
        m_currencyCombo->setEditText(code);
    updateCurrencyRow();
}

void DataSourceEditor::updateCurrencyRow()
{
    if (!m_currencyCombo)
        return;

    const bool    fromList = isTickerMode();
    const QString listed   = fromList ? listedCurrency() : QString();
    m_currencyCombo->setEnabled(!fromList || listed.isEmpty());

    QString hint;
    int     color = 1;
    if (fromList && !listed.isEmpty()) {
        hint = tr("aus der Ticker-Liste: %1").arg(listed);
    } else {
        const QString code = m_currencyCombo->currentText().trimmed();
        if (CurrencyConverter::isEuro(code)) {
            hint = tr("keine Umrechnung");
        } else if (CurrencyConverter::unitOf(code).isValid()) {
            hint = tr("wird beim Abruf in EUR umgerechnet");
        } else {
            hint = tr("unbekannte Währung — bitte einen dreistelligen Code wie USD angeben");
            color = 3;
        }
    }
    m_currencyHint->setText(hint);
    m_currencyHint->setStyleSheet(QStringLiteral("color: %1;")
                                      .arg(AppSettings::instance().logColorAt(color).name()));
}

bool DataSourceEditor::isTickerMode() const
{
    return m_usage == ShareApiUrl::Usage::DailyValues
        && source() == ShareParsingType::ApiEodhd
        && !usesOwnUrl();
}

QString DataSourceEditor::normalizedIsin() const
{
    return IsinValidator::isValid(m_isin) ? IsinValidator::normalized(m_isin) : QString();
}

QString DataSourceEditor::eodhdKey() const
{
    return ShareApiSource::sourceFor(ShareParsingType::ApiEodhd).apiKey.trimmed();
}

void DataSourceEditor::setNetworkAccessManager(QNetworkAccessManager* networkManager)
{
    // Nur vor der ersten Suche bzw. dem ersten Testabruf wirksam.
    if (!m_updater && !m_testParser)
        m_networkManager = networkManager;
}

QString DataSourceEditor::tickerStatusText() const
{
    return m_tickerStatus->text();
}

void DataSourceEditor::reloadTickers()
{
    const QString isin = normalizedIsin();
    m_loadedIsin    = isin;
    m_tickersLoaded = true;
    m_tickers.clear();
    m_tickerState.reset();
    if (isin.isEmpty())
        return;
    ShareTickerRepository repo;
    m_tickers     = TickerCatalog::sorted(repo.findByIsin(tickerProvider(), isin));
    m_tickerState = repo.searchState(tickerProvider(), isin);
}

void DataSourceEditor::updateTickerUi()
{
    const bool tickerMode = isTickerMode();
    m_tickerRow->setVisible(tickerMode);
    m_tickerCombo->setVisible(tickerMode);
    if (!tickerMode) {
        m_symbolLabel->setText(tr("Kürzel:"));
        return;
    }

    // Kürzel-Feld bleibt Speicher, sichtbar ist die Auswahl.
    m_symbolEdit->setVisible(false);
    m_symbolLabel->setText(tr("Ticker:"));

    if (!m_tickersLoaded || m_loadedIsin != normalizedIsin())
        reloadTickers();

    rebuildTickerCombo();

    const QString isin     = normalizedIsin();
    const bool    hasKey   = !eodhdKey().isEmpty();
    const bool    searched = m_tickerState && m_tickerState->searchedAt.isValid();
    const QString symbol   = m_symbolEdit->text().trimmed();

    m_tickerSearchButton->setText(searched ? tr("Liste neu laden") : tr("Ticker suchen"));
    m_tickerSearchButton->setEnabled(!m_busy && hasKey && !isin.isEmpty());
    m_tickerTestButton->setEnabled(!m_busy && hasKey && !symbol.isEmpty());

    // ── Statuszeile: Zustand der Auswahl, darunter das letzte Ergebnis ────
    QString state;
    int     color = 1;
    const TickerCatalog::SymbolState symbolState =
        TickerCatalog::symbolState(m_tickers, symbol, searched);
    if (m_busy) {
        state = tr("Läuft …");
    } else if (isin.isEmpty()) {
        state = tr("Erst eine gültige ISIN eintragen — die Ticker werden über die ISIN gesucht.");
        color = 2;
    } else if (!hasKey && (!searched || (m_tickerState && m_tickerState->needsSearch))) {
        // Der Schlüssel fehlt nur dann als Hauptmeldung, wenn gesucht werden
        // muss. Eine gespeicherte Liste ist auch ohne Schlüssel lesbar; die
        // Hinweise dazu (Fremdwährung, existiert nicht mehr) gelten weiter.
        state = tr("Kein EODHD-Schlüssel — bitte unter \"API-Einstellungen\" eintragen.");
        color = 3;
    } else if (m_tickerState && m_tickerState->needsSearch) {
        state = tr("Der Anbieter kennt das Kürzel nicht mehr — bitte \"Liste neu laden\".");
        color = 2;
    } else if (!searched) {
        state = tr("Noch keine Ticker-Liste — bitte \"Ticker suchen\".");
        color = 2;
    } else if (m_tickers.isEmpty()) {
        state = tr("EODHD kennt zu dieser ISIN keine Ticker — ggf. \"eigene URL\" verwenden.");
        color = 2;
    } else if (symbolState == TickerCatalog::SymbolState::NotInList) {
        const QString suggestion = TickerCatalog::suggestionFor(m_tickers, symbol);
        state = suggestion.isEmpty()
            ? tr("Ticker %1 existiert nicht mehr — bitte einen anderen wählen.").arg(symbol)
            : tr("Ticker %1 existiert nicht mehr — vermutlich jetzt %2, bitte wählen.")
                  .arg(symbol, suggestion);
        color = 3;
    } else if (symbolState == TickerCatalog::SymbolState::InList) {
        const ShareTicker& chosen = m_tickers.at(TickerCatalog::indexOfSymbol(m_tickers, symbol));
        if (!chosen.isEuro()) {
            // v1.42.0: bekannte Fremdwährung wird beim Abruf umgerechnet —
            // nur noch ein Hinweis; unbekannt bleibt eine Warnung.
            if (CurrencyConverter::unitOf(chosen.currency).isValid()) {
                state = tr("Ticker liefert %1 — die Tageswerte werden beim Abruf in EUR "
                           "umgerechnet.").arg(chosen.currency.trimmed());
            } else {
                state = tr("Achtung: Ticker liefert %1 — keine Umrechnung in EUR möglich.")
                            .arg(chosen.currency.isEmpty() ? tr("keine bekannte Währung")
                                                           : chosen.currency);
                color = 3;
            }
        }
    } else if (symbol.isEmpty()) {
        state = tr("Bitte einen Ticker wählen.");
        color = 2;
    }

    QStringList lines;
    if (!state.isEmpty())
        lines << state;
    if (!m_tickerMessage.isEmpty() && !m_busy)
        lines << m_tickerMessage;
    m_tickerStatus->setText(lines.join(QLatin1Char('\n')));
    // Farbe der wichtigeren Zeile: Warnung zur Auswahl vor dem Ergebnis.
    const int shownColor = !state.isEmpty() ? color : m_tickerMessageColor;
    m_tickerStatus->setStyleSheet(QStringLiteral("color: %1;")
                                      .arg(AppSettings::instance().logColorAt(shownColor).name()));
}

void DataSourceEditor::rebuildTickerCombo()
{
    const QSignalBlocker block(m_tickerCombo);
    m_tickerCombo->clear();

    const QString symbol   = m_symbolEdit->text().trimmed();
    const bool    searched = m_tickerState && m_tickerState->searchedAt.isValid();
    const bool    listed   = TickerCatalog::indexOfSymbol(m_tickers, symbol) >= 0;

    // Gespeichertes Kürzel, das nicht (mehr) in der Liste steht, oben und
    // vorausgewählt — geändert wird nur durch den Benutzer (R5/G1).
    if (!symbol.isEmpty() && !listed) {
        m_tickerCombo->addItem(IconProvider::icon(IconProvider::SearchFailed),
                               searched ? tr("%1 (existiert nicht mehr)").arg(symbol)
                                        : tr("%1 (noch keine Ticker-Liste)").arg(symbol),
                               symbol);
    } else if (symbol.isEmpty()) {
        m_tickerCombo->addItem(m_tickers.isEmpty() ? tr("— erst suchen —")
                                                   : tr("— bitte wählen —"),
                               QString());
    }

    const ExchangeCatalog& exchanges = ExchangeCatalog::instance();
    for (const ShareTicker& ticker : std::as_const(m_tickers)) {
        if (ticker.isEuro())
            m_tickerCombo->addItem(tickerItemText(ticker), ticker.symbol());
        else
            m_tickerCombo->addItem(IconProvider::icon(IconProvider::SearchInfo),
                                   tickerItemText(ticker), ticker.symbol());
        // Börse ausgeschrieben, Währung, Art, letzter Schlusskurs (v1.39.0).
        m_tickerCombo->setItemData(m_tickerCombo->count() - 1,
                                   exchanges.tickerTooltip(ticker), Qt::ToolTipRole);
    }

    int index = 0;
    for (int i = 0; i < m_tickerCombo->count(); ++i) {
        if (m_tickerCombo->itemData(i).toString().compare(symbol, Qt::CaseInsensitive) == 0) {
            index = i;
            break;
        }
    }
    m_tickerCombo->setCurrentIndex(index);
    m_tickerCombo->setToolTip(m_tickerCombo->itemData(index, Qt::ToolTipRole).toString());
    m_tickerCombo->setEnabled(!m_tickers.isEmpty() && !m_busy);
}

void DataSourceEditor::onTickerChosen(int index)
{
    const QString chosen = m_tickerCombo->itemData(index).toString();
    m_tickerMessage.clear();
    m_symbolEdit->setText(chosen);   // löst refresh() aus
}

void DataSourceEditor::setTickerMessage(const QString& text, int colorIndex)
{
    m_tickerMessage      = text;
    m_tickerMessageColor = colorIndex;
}

void DataSourceEditor::searchTickers()
{
    const QString isin = normalizedIsin();
    const QString key  = eodhdKey();
    if (m_busy || isin.isEmpty() || key.isEmpty())
        return;

    if (!m_updater) {
        m_updater = m_networkManager ? new TickerListUpdater(m_networkManager, this)
                                     : new TickerListUpdater(this);
        connect(m_updater, &TickerListUpdater::finished, this,
                [this](const TickerListUpdater::Result& result) {
            m_busy = false;
            m_usedNetwork = true;
            reloadTickers();
            const QString isinNow = m_loadedIsin;
            if (result.reason == TickerListUpdater::StopReason::Completed) {
                const QString text = result.found > 0
                    ? tr("Ticker-Liste %1: %2 Ticker geladen.").arg(isinNow).arg(m_tickers.size())
                    : tr("Ticker-Liste %1: EODHD kennt keine Ticker zu dieser ISIN.").arg(isinNow);
                setTickerMessage(text, result.found > 0 ? 5 : 2);
                m_activityLog << text;
                // Ohne gewähltes Kürzel den ersten Eintrag vorwählen (EUR,
                // XETRA bevorzugt — Nessies Konzept, Abschnitt 6). setText()
                // frischt Vorschau und Anzeige über refresh() auf.
                if (m_symbolEdit->text().trimmed().isEmpty() && !m_tickers.isEmpty()) {
                    m_symbolEdit->setText(m_tickers.first().symbol());
                    return;
                }
            } else {
                const QString text = TickerListUpdater::describe(result);
                setTickerMessage(text, 3);
                m_activityLog << text;
                m_activityProblems << text;
            }
            refresh(false);
        });
    }

    if (m_updater->start({ isin }, key)) {
        m_busy = true;
        m_tickerMessage.clear();
        refresh(false);
    }
}

void DataSourceEditor::testFetch()
{
    const QString key    = eodhdKey();
    const QString symbol = m_symbolEdit->text().trimmed();
    if (m_busy || key.isEmpty() || symbol.isEmpty())
        return;

    ShareObject share;
    share.setIsin(m_isin);
    share.setDailyValuesParsingType(ShareParsingType::ApiEodhd);
    share.setDailyValuesSymbol(symbol);
    const QDate today = QDate::currentDate();
    const ShareApiUrl::Result url =
        ShareApiUrl::buildDailyValuesUrl(share, today.addDays(-kTestFetchDays), today);
    if (!url.ok()) {
        setTickerMessage(tr("Testabruf nicht möglich: %1").arg(url.error), 3);
        refresh(false);
        return;
    }

    if (!m_testParser) {
        m_testParser = m_networkManager ? std::make_unique<ParserLib::Parser>(m_networkManager)
                                        : std::make_unique<ParserLib::Parser>();
        connect(m_testParser.get(), &ParserLib::Parser::parserUpdated,
                this, &DataSourceEditor::onTestFetchUpdated);
    }
    m_testParser->setParsingValues(ParserLib::ParsingValues(
        QUrl(url.url), key, QStringLiteral("UTF-8"),
        ParserLib::ParsingType::EodhdHistoryData, QStringLiteral("api_token")));

    m_testSymbol = symbol;
    m_busy = true;
    m_tickerMessage.clear();
    refresh(false);
    if (!m_testParser->startParsing() && m_busy) {
        m_busy = false;
        setTickerMessage(tr("Testabruf konnte nicht gestartet werden."), 3);
        refresh(false);
    }
}

void DataSourceEditor::onTestFetchUpdated(const ParserLib::ParserInfoState& state)
{
    using EC = ParserLib::ParserErrorCode;
    if (!m_busy)
        return;
    if (state.lastErrorCode != EC::Finished && state.lastErrorCode >= EC::NoError)
        return;   // Zwischenstand

    m_busy = false;
    m_usedNetwork = true;
    const QLocale german(QLocale::German, QLocale::Germany);
    QString text;
    int color = 5;

    if (state.lastErrorCode == EC::Finished) {
        const QList<ParserLib::DailyValues>& values = state.dailyValuesList;
        if (values.isEmpty()) {
            text  = tr("Testabruf %1: keine Tageswerte in den letzten %2 Tagen.")
                        .arg(m_testSymbol).arg(kTestFetchDays);
            color = 2;
        } else {
            const auto last = std::max_element(values.cbegin(), values.cend(),
                [](const ParserLib::DailyValues& a, const ParserLib::DailyValues& b) {
                    return a.date < b.date;
                });
            text = tr("Testabruf %1: %2 Tageswerte, letzter %3 (%4).")
                       .arg(m_testSymbol)
                       .arg(values.size())
                       .arg(german.toString(last->date, QStringLiteral("dd.MM.yyyy")),
                            german.toString(last->closingPrice, 'f', 2));
        }
    } else if (state.symbolNotFound) {
        // Wie beim Abruf im Hauptfenster: ISIN für eine neue Suche vormerken,
        // nichts ändern (F2).
        const QString isin = normalizedIsin();
        if (!isin.isEmpty())
            ShareTickerRepository().markNeedsSearch(tickerProvider(), isin);
        m_tickersLoaded = false;
        text  = tr("Testabruf %1: EODHD kennt das Kürzel nicht — ISIN zur neuen Suche vorgemerkt.")
                    .arg(m_testSymbol);
        color = 3;
    } else {
        QString reason;
        if (state.httpStatusCode == 401)
            reason = tr("API-Schlüssel ungültig oder abgelaufen (HTTP 401)");
        else if (state.httpStatusCode == 402 || state.httpStatusCode == 429)
            reason = tr("Kontingent für heute erschöpft (HTTP %1)").arg(state.httpStatusCode);
        else if (state.httpStatusCode > 0)
            reason = tr("HTTP %1").arg(state.httpStatusCode);
        else if (!state.providerMessage.isEmpty())
            reason = state.providerMessage;
        else
            reason = tr("Fehler %1").arg(static_cast<int>(state.lastErrorCode));
        text  = tr("Testabruf %1 fehlgeschlagen: %2.").arg(m_testSymbol, reason);
        color = 3;
    }

    setTickerMessage(text, color);
    m_activityLog << text;
    if (color == 3)
        m_activityProblems << text;
    refresh(false);
}
