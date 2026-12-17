// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "ApiSettingsForm.h"
#include "TickerListPanel.h"
#include "../../IconProvider.h"
#include "../../config/AppSettings.h"
#include "../../utils/ShareApiSource.h"
#include "../OwnMessageBoxForm/OwnMessageBox.h"

#include <utility>

#include <QDate>
#include <QDebug>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {

QString tabTitle(ShareParsingType source)
{
    return source == ShareParsingType::ApiYahoo ? QStringLiteral("Yahoo")
                                                : ShareApiUrl::sourceName(source);
}

/// Name-Suffix für objectName (Tests): "Yahoo", "Eodhd".
QString objectSuffix(ShareParsingType source)
{
    return ShareApiUrl::settingsSourceKey(source);
}

QString usageSuffix(ShareApiUrl::Usage usage)
{
    return usage == ShareApiUrl::Usage::MarketPrice ? QStringLiteral("Market")
                                                    : QStringLiteral("Daily");
}

QString storedKey(ShareParsingType source)
{
    switch (source) {
    case ShareParsingType::ApiYahoo: return AppSettings::instance().apiKeyYahoo();
    case ShareParsingType::ApiEodhd: return AppSettings::instance().apiKeyEodhd();
    case ShareParsingType::Regex:
    case ShareParsingType::ApiOnVista:
        return {};
    }
    return {};
}

QString sampleSymbolFor(ShareParsingType source)
{
    return source == ShareParsingType::ApiEodhd ? QStringLiteral("EUNL.XETRA")
                                                : QStringLiteral("AZHB.F");
}

} // namespace

// ── Constructor ───────────────────────────────────────────────────────────────

ApiSettingsForm::ApiSettingsForm(ShareParsingType initialSource,
                                 bool usageKnown,
                                 const UsageMap& usage,
                                 QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle(tr("API-Einstellungen"));
    // Breiter als früher (720), damit die langen Vorlagen und Vorschauen
    // ohne Scrollen im Feld lesbar sind (Nessies Wunsch 14.12.2026).
    setMinimumWidth(900);
    setModal(true);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(8);

    m_tabs = new QTabWidget(this);
    m_tabs->setObjectName(QStringLiteral("tabs"));
    mainLayout->addWidget(m_tabs);

    for (ShareParsingType source : sources()) {
        Page page;
        page.source = source;
        QWidget* widget = buildPage(page, usageKnown,
                                    usage.value(static_cast<int>(source)));
        m_pages.append(page);
        m_tabs->addTab(widget, tabTitle(source));
    }

    // ── Buttons ───────────────────────────────────────────────────────────
    auto* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    m_btnSave = new QPushButton(
        IconProvider::icon(IconProvider::ButtonSave), tr("Speichern"), this);
    m_btnSave->setObjectName(QStringLiteral("btnSave"));
    m_btnCancel = new QPushButton(
        IconProvider::icon(IconProvider::ButtonCancel), tr("Abbrechen"), this);
    m_btnCancel->setObjectName(QStringLiteral("btnCancel"));
    m_btnSave->setDefault(true);
    btnLayout->addWidget(m_btnSave);
    btnLayout->addWidget(m_btnCancel);
    mainLayout->addLayout(btnLayout);

    connect(m_btnSave,   &QPushButton::clicked, this, &ApiSettingsForm::onSave);
    connect(m_btnCancel, &QPushButton::clicked, this, &QDialog::reject);

    const int index = sources().indexOf(initialSource);
    m_tabs->setCurrentIndex(index >= 0 ? index : 0);

    revalidate();

    // Startbreite 1200 (Nessies Wunsch 14.12.2026), Höhe nach dem Inhalt.
    // Die Vorschau- und Nutzungszeilen brechen um; sizeHint() rechnet sie
    // für eine schmale Breite und wird dadurch zu hoch — unter "Genutzt von"
    // blieb viel Platz (Nessies Rückmeldung 14.12.2026). Deshalb die Höhe
    // für die tatsächliche Breite.
    constexpr int kStartWidth = 1200;
    const int fittedHeight = heightForWidth(kStartWidth);
    resize(kStartWidth, fittedHeight > 0 ? fittedHeight : sizeHint().height());
}

QList<ShareParsingType> ApiSettingsForm::sources()
{
    return { ShareParsingType::ApiYahoo, ShareParsingType::ApiEodhd };
}

// ── Aufbau ────────────────────────────────────────────────────────────────────

QWidget* ApiSettingsForm::buildPage(Page& page, bool usageKnown, const SourceUsage& usage)
{
    // Aufbau seit 14.12.2026 (Nessies Wunsch): oben Schlüssel und
    // Beispiel-Kürzel (gelten für beide Verwendungen), darunter je eine
    // GroupBox für Markt-Werte und Tages-Werte mit Vorlage, Hinweis, Fehler
    // und — vorher ganz unten — der Vorschau. "Genutzt von" bleibt unten.
    auto* widget = new QWidget(m_tabs);
    auto* pageLayout = new QVBoxLayout(widget);
    pageLayout->setSpacing(6);

    auto* top  = new QGridLayout;
    top->setColumnStretch(1, 1);
    int row = 0;
    auto addLabel = [&](const QString& text) {
        auto* label = new QLabel(text, widget);
        label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        top->addWidget(label, row, 0);
    };

    const QString suffix = objectSuffix(page.source);

    // ── Schlüssel ───────────────────────────────────────────────
    addLabel(tr("API-Schlüssel:"));
    page.keyEdit = new QLineEdit(storedKey(page.source), widget);
    page.keyEdit->setObjectName(QStringLiteral("keyEdit_") + suffix);
    page.keyEdit->setPlaceholderText(
        tr("API-Schlüssel für %1 eingeben...").arg(ShareApiUrl::sourceName(page.source)));
    // Klartext wie bisher — der Schlüssel wird hier gepflegt und kopiert.
    page.keyEdit->setEchoMode(QLineEdit::Normal);
    top->addWidget(page.keyEdit, row++, 1);
    connect(page.keyEdit, &QLineEdit::textChanged, this, &ApiSettingsForm::revalidate);

    // ── Beispiel-Kürzel für beide Vorschauen ─────────────────────────────
    addLabel(tr("Beispiel-Kürzel:"));
    page.sampleSymbol = new QLineEdit(sampleSymbolFor(page.source), widget);
    page.sampleSymbol->setObjectName(QStringLiteral("sampleSymbol_") + suffix);
    page.sampleSymbol->setToolTip(tr("Nur für die Vorschau — wird nicht gespeichert."));
    top->addWidget(page.sampleSymbol, row++, 1);
    pageLayout->addLayout(top);

    // ── Vorlagen je Verwendung ───────────────────────────────────────────
    pageLayout->addWidget(buildUsageGroup(widget, page, ShareApiUrl::Usage::MarketPrice,
                                          page.market));
    pageLayout->addWidget(buildUsageGroup(widget, page, ShareApiUrl::Usage::DailyValues,
                                          page.daily));

    // ── Ticker-Liste (nur EODHD, v1.37.0) ────────────────────────────────
    if (page.source == ShareParsingType::ApiEodhd) {
        m_tickerPanel = new TickerListPanel(usageKnown, widget);
        m_tickerPanel->setApiKey(page.keyEdit->text());
        connect(page.keyEdit, &QLineEdit::textChanged,
                m_tickerPanel, &TickerListPanel::setApiKey);
        connect(m_tickerPanel, &TickerListPanel::runningChanged, this, [this](bool running) {
            m_btnCancel->setEnabled(!running);
            revalidate();   // setzt "Speichern" passend
        });
        pageLayout->addWidget(m_tickerPanel, 1);
    }
    // Erst nach beiden Boxen verbinden: revalidate() braucht alle Vorschau-Felder.
    connect(page.sampleSymbol, &QLineEdit::textChanged, this, &ApiSettingsForm::revalidate);

    // ── Nutzung im geöffneten Portfolio ───────────────────────────────────
    page.usageLabel = new QLabel(widget);
    page.usageLabel->setObjectName(QStringLiteral("usageLabel_") + suffix);
    page.usageLabel->setWordWrap(true);
    if (!usageKnown) {
        page.usageLabel->setText(tr("Kein Portfolio geöffnet – Nutzung unbekannt."));
    } else {
        QStringList parts;
        if (ShareApiUrl::supportsTemplate(page.source, ShareApiUrl::Usage::MarketPrice))
            parts << tr("Kurs %1 Aktien (davon %2 mit eigener URL)")
                         .arg(usage.market).arg(usage.marketOwn);
        if (ShareApiUrl::supportsTemplate(page.source, ShareApiUrl::Usage::DailyValues))
            parts << tr("Tageswerte %1 Aktien (davon %2 mit eigener URL)")
                         .arg(usage.daily).arg(usage.dailyOwn);
        page.usageLabel->setText(tr("Genutzt von: %1").arg(parts.join(QStringLiteral(", "))));
        page.usageLabel->setToolTip(
            tr("Aktien mit eigener URL erreicht eine geänderte Vorlage nicht. Sie lassen "
               "sich im Dialog \"Aktie bearbeiten\" auf ein Kürzel umstellen."));
    }
    pageLayout->addWidget(page.usageLabel);
    // Die Ticker-Liste nimmt den freien Platz selbst (Tabelle), sonst Stretch.
    if (page.source != ShareParsingType::ApiEodhd)
        pageLayout->addStretch(1);
    return widget;
}

QGroupBox* ApiSettingsForm::buildUsageGroup(QWidget* parent, Page& page,
                                            ShareApiUrl::Usage usage, UrlRow& out)
{
    const bool    market    = (usage == ShareApiUrl::Usage::MarketPrice);
    const bool    supported = ShareApiUrl::supportsTemplate(page.source, usage);
    const QString name      = usageSuffix(usage) + QLatin1Char('_') + objectSuffix(page.source);

    // Titel wie in den Aktien-Dialogen ("Datenquelle Markt-Werte" usw.); die
    // Beschriftungen sind kurz, die Verwendung steht im Titel.
    auto* box = new QGroupBox(market ? tr("  Markt-Werte") : tr("  Tages-Werte"), parent);
    box->setObjectName(QStringLiteral("group") + name);
    auto* grid = new QGridLayout(box);
    grid->setColumnStretch(1, 1);
    int row = 0;
    auto addLabel = [&](const QString& text) {
        auto* label = new QLabel(text, box);
        label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        grid->addWidget(label, row, 0);
    };

    addLabel(tr("URL-Vorlage:"));
    out.edit = new QLineEdit(box);
    out.edit->setObjectName(QStringLiteral("urlEdit") + name);
    out.defaultButton = new QPushButton(tr("Standard"), box);
    out.defaultButton->setObjectName(QStringLiteral("defaultButton") + name);
    out.defaultButton->setToolTip(tr("Vorlage auf den eingebauten Standard zurücksetzen"));
    grid->addWidget(out.edit,          row,   1);
    grid->addWidget(out.defaultButton, row++, 2);

    out.info = new QLabel(box);
    out.info->setObjectName(QStringLiteral("info") + name);
    out.info->setStyleSheet(QStringLiteral("color: gray;"));
    grid->addWidget(out.info, row++, 1, 1, 2);

    addLabel(tr("Vorschau:"));
    out.preview = new QLabel(box);
    out.preview->setObjectName(QStringLiteral("preview") +
                               (market ? QStringLiteral("Market_") : QStringLiteral("Daily_")) +
                               objectSuffix(page.source));
    out.preview->setTextInteractionFlags(Qt::TextSelectableByMouse);
    out.preview->setWordWrap(true);
    grid->addWidget(out.preview, row++, 1, 1, 2);

    // Statuszeile (Nessies Wunsch 14.12.2026): immer belegt, unter der
    // Vorschau — grün, wenn die Vorlage in Ordnung ist, sonst der Fehler in
    // Rot. Text und Farbe setzt revalidate(). Ein Icon hinter der Vorschau
    // war kurz eingebaut und wurde wieder verworfen, weil die Statuszeile
    // dasselbe sagt.
    out.status = new QLabel(box);
    out.status->setObjectName(QStringLiteral("status") + name);
    out.status->setWordWrap(true);
    grid->addWidget(out.status, row++, 1, 1, 2);

    if (!supported) {
        // Z. B. EODHD-Kurs: kommt erst mit EodhdRealTime (eigener Block).
        // Seit 14.12.2026 bleiben alle Zeilen sichtbar, damit beide Reiter
        // gleich aussehen (Nessies Vorgabe); nur Inhalt und Sperre ändern
        // sich. Texte und Icon setzt revalidate().
        out.edit->setEnabled(false);
        out.edit->setPlaceholderText(
            tr("(von %1 noch nicht unterstützt)").arg(ShareApiUrl::sourceName(page.source)));
        out.defaultButton->setEnabled(false);
        return box;
    }

    out.edit->setText(ShareApiUrl::effectiveTemplate(page.source, usage));
    connect(out.edit, &QLineEdit::textChanged, this, &ApiSettingsForm::revalidate);

    const ShareParsingType source = page.source;
    connect(out.defaultButton, &QPushButton::clicked, this, [this, source, usage]() {
        const Page* p = pageFor(source);
        if (p)
            rowFor(*p, usage).edit->setText(ShareApiUrl::defaultTemplate(source, usage));
    });
    return box;
}

// ── Zugriff ───────────────────────────────────────────────────────────────────

const ApiSettingsForm::Page* ApiSettingsForm::pageFor(ShareParsingType source) const
{
    for (const Page& page : m_pages) {
        if (page.source == source)
            return &page;
    }
    return nullptr;
}

const ApiSettingsForm::UrlRow& ApiSettingsForm::rowFor(const Page& page,
                                                       ShareApiUrl::Usage usage) const
{
    return usage == ShareApiUrl::Usage::MarketPrice ? page.market : page.daily;
}

ShareParsingType ApiSettingsForm::currentSource() const
{
    const int index = m_tabs->currentIndex();
    return (index >= 0 && index < m_pages.size()) ? m_pages.at(index).source
                                                  : ShareParsingType::ApiYahoo;
}

QString ApiSettingsForm::apiKey(ShareParsingType source) const
{
    const Page* page = pageFor(source);
    return page ? page->keyEdit->text().trimmed() : QString();
}

QString ApiSettingsForm::templateText(ShareParsingType source, ShareApiUrl::Usage usage) const
{
    const Page* page = pageFor(source);
    if (!page || !ShareApiUrl::supportsTemplate(source, usage))
        return {};
    return rowFor(*page, usage).edit->text().trimmed();
}

QString ApiSettingsForm::templateError(ShareParsingType source, ShareApiUrl::Usage usage) const
{
    if (!ShareApiUrl::supportsTemplate(source, usage))
        return {};
    return ShareApiUrl::validateTemplate(source, usage, templateText(source, usage),
                                         apiKey(source));
}

bool ApiSettingsForm::isInputValid() const
{
    for (const Page& page : m_pages) {
        for (ShareApiUrl::Usage usage : { ShareApiUrl::Usage::MarketPrice,
                                          ShareApiUrl::Usage::DailyValues }) {
            if (!templateError(page.source, usage).isEmpty())
                return false;
        }
    }
    return true;
}

// ── Prüfung und Vorschau ──────────────────────────────────────────────────────

void ApiSettingsForm::revalidate()
{
    const QDate today = QDate::currentDate();

    for (const Page& page : m_pages) {
        for (ShareApiUrl::Usage usage : { ShareApiUrl::Usage::MarketPrice,
                                          ShareApiUrl::Usage::DailyValues }) {
            const UrlRow& row = rowFor(page, usage);
            if (!row.edit)
                continue;

            if (!ShareApiUrl::supportsTemplate(page.source, usage)) {
                // Gleicher Aufbau wie bei unterstützten Verwendungen, nur
                // angepasste Ausgabe (14.12.2026).
                const QString notSupported =
                    tr("Von %1 noch nicht unterstützt.").arg(ShareApiUrl::sourceName(page.source));
                row.info->setText(tr("Keine Vorlage für diese Verwendung."));
                row.preview->setText(QStringLiteral("—"));
                row.preview->setToolTip(QString());
                row.status->setText(notSupported);
                row.status->setStyleSheet(QStringLiteral("color: gray;"));
                continue;
            }

            const QString text  = row.edit->text().trimmed();
            const QString error = templateError(page.source, usage);
            const bool    isDefault = (text == ShareApiUrl::defaultTemplate(page.source, usage));

            const QStringList required = ShareApiUrl::requiredPlaceholders(page.source, usage);
            QStringList optional;
            for (const QString& name : ShareApiUrl::knownPlaceholders()) {
                if (required.contains(name))
                    continue;
                // {VON}/{ZEITRAUM} nur bei Tageswerten, {ZEITRAUM} nicht bei EODHD.
                if (usage == ShareApiUrl::Usage::MarketPrice
                    && (name == QStringLiteral("VON") || name == QStringLiteral("ZEITRAUM")))
                    continue;
                if (page.source == ShareParsingType::ApiEodhd && name == QStringLiteral("ZEITRAUM"))
                    continue;
                optional << name;
            }
            const auto braces = [](const QStringList& names) {
                QStringList out;
                for (const QString& n : names)
                    out << QLatin1Char('{') + n + QLatin1Char('}');
                return out.join(QLatin1Char(' '));
            };
            row.info->setText(tr("Pflicht: %1 · Weitere: %2 · %3")
                                  .arg(braces(required), braces(optional),
                                       isDefault ? tr("Standard") : tr("angepasst")));
            row.defaultButton->setEnabled(!isDefault);

            // Farben wie positive/negative Zahlen im Übersichts-Grid
            // (AppSettings::logColorAt(5) bzw. (3), Nessies Vorgabe
            // 14.12.2026) statt der grellen festen "green"/"red" — für
            // Statuszeile und Feldrahmen.
            const QString okColor  = AppSettings::instance().logColorAt(5).name();
            const QString errColor = AppSettings::instance().logColorAt(3).name();
            row.status->setText(error.isEmpty() ? tr("Vorlage in Ordnung.") : error);
            row.status->setStyleSheet(QStringLiteral("color: %1;")
                                          .arg(error.isEmpty() ? okColor : errColor));
            row.edit->setStyleSheet(error.isEmpty()
                                        ? QString()
                                        : QStringLiteral("border: 1px solid %1;").arg(errColor));

            // Vorschau mit Beispiel-Kürzel (letzter Tageswert vor einem Jahr).
            if (!error.isEmpty()) {
                row.preview->setText(QStringLiteral("—"));
                row.preview->setToolTip(QString());
                continue;
            }
            ShareObject share;
            share.setIsin(QStringLiteral("LU1508476725"));
            share.setWkn(QStringLiteral("A2DR2M"));
            const QString symbol = page.sampleSymbol->text().trimmed();
            if (usage == ShareApiUrl::Usage::MarketPrice) {
                share.setMarketPriceSymbol(symbol);
                share.setMarketPriceExtra(QStringLiteral("ZUSATZ"));
            } else {
                share.setDailyValuesSymbol(symbol);
                share.setDailyValuesExtra(QStringLiteral("ZUSATZ"));
            }
            const ShareApiUrl::Result r = ShareApiUrl::fillTemplate(
                page.source, usage, text, share, today.addYears(-1), today);
            // Schlüssel als "***" wie in den Aktien-Dialogen (13.12.2026).
            row.preview->setText(r.ok() ? ShareApiSource::maskedPreviewUrl(page.source, r.url)
                                        : r.error);
            row.preview->setToolTip(r.ok() ? ShareApiSource::previewKeyHint(page.source)
                                           : QString());
        }
    }

    const bool running = m_tickerPanel && m_tickerPanel->isRunning();
    m_btnSave->setEnabled(isInputValid() && !running);
}

// ── Speichern ─────────────────────────────────────────────────────────────────

void ApiSettingsForm::applyToSettings() const
{
    for (const Page& page : m_pages) {
        const QString key = apiKey(page.source);
        if (page.source == ShareParsingType::ApiYahoo)
            AppSettings::instance().setApiKeyYahoo(key);
        else if (page.source == ShareParsingType::ApiEodhd)
            AppSettings::instance().setApiKeyEodhd(key);

        for (ShareApiUrl::Usage usage : { ShareApiUrl::Usage::MarketPrice,
                                          ShareApiUrl::Usage::DailyValues }) {
            if (ShareApiUrl::supportsTemplate(page.source, usage))
                ShareApiUrl::storeTemplate(page.source, usage, templateText(page.source, usage));
        }
    }

    // Warnschwelle Zusatz-Kontingent (v1.37.0); AppSettings speichert nur
    // eine Abweichung vom Standard.
    if (m_tickerPanel)
        AppSettings::instance().setEodhdExtraLimitWarning(m_tickerPanel->extraLimitWarning());
}

// ── Ticker-Liste EODHD (v1.37.0) ──────────────────────────────────────────────

void ApiSettingsForm::startEodhdServices(QNetworkAccessManager* networkManager)
{
    if (m_tickerPanel)
        m_tickerPanel->startServices(networkManager);
}

bool ApiSettingsForm::startTickerRun(TickerCatalog::SearchScope scope)
{
    return m_tickerPanel && m_tickerPanel->startRun(scope);
}

QStringList ApiSettingsForm::tickerRunSummaries() const
{
    return m_tickerPanel ? m_tickerPanel->runSummaries() : QStringList();
}

void ApiSettingsForm::setConfirmHandler(std::function<bool(const QString&)> handler)
{
    m_confirm = std::move(handler);
}

void ApiSettingsForm::reject()
{
    if (m_tickerPanel && m_tickerPanel->isRunning())
        return;   // erst "Lauf abbrechen", dann schließen
    QDialog::reject();
}

void ApiSettingsForm::onSave()
{
    if (!isInputValid())
        return;

    // Im Grid gewählte Ticker (v1.39.0): immer erst bestätigen lassen
    // (Nessies Vorgabe 17.12.2026). "Nein" speichert gar nichts, der Dialog
    // bleibt offen.
    if (m_tickerPanel) {
        const QList<TickerListPanel::PendingChange> changes = m_tickerPanel->pendingChanges();
        if (!changes.isEmpty()) {
            const QString text =
                tr("Folgende Papiere werden auf einen anderen Ticker umgestellt:\n\n%1\n\n"
                   "Fortfahren?").arg(TickerListPanel::describeChanges(changes));
            const bool yes = m_confirm
                ? m_confirm(text)
                : OwnMessageBox::question(this, tr("Ticker umstellen"), text);
            if (!yes)
                return;
            m_changedShares = m_tickerPanel->applyPendingChanges();
            if (m_changedShares < 0) {
                OwnMessageBox::critical(this, tr("Ticker umstellen"),
                                        tr("Die Ticker konnten nicht gespeichert werden."));
                return;
            }
        }
    }

    applyToSettings();
    accept();
    qInfo() << "[ApiSettingsForm] API-Einstellungen gespeichert.";
}
