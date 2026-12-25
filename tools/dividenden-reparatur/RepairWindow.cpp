// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "RepairWindow.h"

#include "utils/PdfTextExtractor.h"
#include "utils/ValueFormatter.h"

#include <QColor>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSplitter>
#include <QStringConverter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextStream>
#include <QUrl>
#include <QVBoxLayout>

namespace {

// ── Spalten ──────────────────────────────────────────────────────────────────
enum DividendColumn { DcCheck, DcShare, DcPayday, DcExOld, DcExNew, DcDepotOld, DcDepotNew,
                      DcCategory, DcPlausibility, DcReason, DcDocument, DcCount };

enum VolumeColumn { VcCheck, VcShare, VcKind, VcDate, VcDepot, VcOrder, VcOld, VcNew, VcDiff,
                    VcCategory, VcReason, VcDocument, VcCount };

enum FollowUpColumn { FcShare, FcWhat, FcBuyDate, FcSaleDate, FcOld, FcNew, FcDiff, FcCount };

/// Rolle für den Index der Zeile in RepairSession (bleibt beim Sortieren
/// und Filtern erhalten).
constexpr int kIndexRole = Qt::UserRole + 1;
/// Rolle für die Einstufung (Filter).
constexpr int kCategoryRole = Qt::UserRole + 2;

QString dateText(const QString& dateTime)
{
    return QDate::fromString(dateTime.left(10), Qt::ISODate).toString(QStringLiteral("dd.MM.yyyy"));
}

QString isoToGerman(const QString& iso)
{
    const QDate d = QDate::fromString(iso.left(10), Qt::ISODate);
    return d.isValid() ? d.toString(QStringLiteral("dd.MM.yyyy")) : iso;
}

QString volumeCategoryText(RepairCategory c)
{
    switch (c) {
    case RepairCategory::Fill:      return QObject::tr("A – 5. Stelle fehlt");
    case RepairCategory::AlreadyOk: return QObject::tr("B – stimmt");
    case RepairCategory::Deviation: return QObject::tr("C – Abweichung");
    case RepairCategory::Manual:    return QObject::tr("D – nicht prüfbar");
    }
    return QString();
}

QColor categoryColor(RepairCategory c)
{
    switch (c) {
    case RepairCategory::Fill:      return QColor(0x1b, 0x7f, 0x3b);
    case RepairCategory::AlreadyOk: return QColor();
    case RepairCategory::Deviation: return QColor(0xb3, 0x6b, 0x00);
    case RepairCategory::Manual:    return QColor(0xb0, 0x1e, 0x1e);
    }
    return QColor();
}

QTableWidgetItem* textItem(const QString& text, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter)
{
    auto* item = new QTableWidgetItem(text);
    item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
    item->setTextAlignment(align);
    return item;
}

QTableWidgetItem* numberItem(double value)
{
    return textItem(ValueFormatter::formatVolume(value), Qt::AlignRight | Qt::AlignVCenter);
}

QTableWidgetItem* checkItem(int index, bool selectable, bool checked)
{
    auto* item = new QTableWidgetItem();
    item->setData(kIndexRole, index);
    if (selectable) {
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
        item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
    } else {
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        item->setText(QStringLiteral("–"));
        item->setTextAlignment(Qt::AlignCenter);
    }
    return item;
}

QTableWidget* makeTable(const QStringList& headers)
{
    auto* table = new QTableWidget(0, headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->setVisible(false);
    table->horizontalHeader()->setStretchLastSection(true);
    table->setAlternatingRowColors(true);
    return table;
}

QString csvField(QString value)
{
    value.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    if (value.contains(QLatin1Char(';')) || value.contains(QLatin1Char('"'))
        || value.contains(QLatin1Char('\n')))
        value = QLatin1Char('"') + value + QLatin1Char('"');
    return value;
}

} // namespace

// ── Aufbau ───────────────────────────────────────────────────────────────────

RepairWindow::RepairWindow(const QString& dbPath,
                           const QString& documentsRoot,
                           const QString& documentsXmlPath,
                           QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Dividenden-Reparatur — Ex-Tag, Depot und Stückzahlen aus den Belegen"));
    resize(1400, 850);

    auto* central = new QWidget(this);
    auto* layout  = new QVBoxLayout(central);

    m_dbBanner = new QLabel(central);
    m_dbBanner->setTextFormat(Qt::RichText);
    m_dbBanner->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_dbBanner);

    auto* form = new QFormLayout();
    form->addRow(tr("Datenbank:"),
                 buildPathRow(m_dbEdit, dbPath, false,
                              tr("SQLite-Datenbank (*.db *.sqlite);;Alle Dateien (*)")));
    form->addRow(tr("Dokumentordner:"), buildPathRow(m_docRootEdit, documentsRoot, true, QString()));
    form->addRow(tr("Documents.xml:"),
                 buildPathRow(m_xmlEdit, documentsXmlPath, false, tr("XML (*.xml)")));
    layout->addLayout(form);

    const auto updateBanner = [this]() {
        m_dbBanner->setText(tr("<b>Datenbank:</b> %1").arg(m_dbEdit->text().toHtmlEscaped()));
    };
    connect(m_dbEdit, &QLineEdit::textChanged, this, updateBanner);
    updateBanner();

    auto* buttons = new QHBoxLayout();
    m_checkButton  = new QPushButton(tr("Prüfen"), central);
    m_cancelButton = new QPushButton(tr("Abbrechen"), central);
    m_applyButton  = new QPushButton(tr("Übernehmen…"), central);
    m_progress     = new QProgressBar(central);
    m_status       = new QLabel(central);
    m_cancelButton->setEnabled(false);
    m_applyButton->setEnabled(false);
    buttons->addWidget(m_checkButton);
    buttons->addWidget(m_cancelButton);
    buttons->addWidget(m_applyButton);
    buttons->addWidget(m_progress, 1);
    layout->addLayout(buttons);
    layout->addWidget(m_status);

    connect(m_checkButton,  &QPushButton::clicked, this, &RepairWindow::onCheck);
    connect(m_cancelButton, &QPushButton::clicked, this, &RepairWindow::onCancel);
    connect(m_applyButton,  &QPushButton::clicked, this, &RepairWindow::onApply);

    m_tabs = new QTabWidget(central);
    layout->addWidget(m_tabs, 1);

    // ── Reiter Dividenden ────────────────────────────────────────────────
    {
        auto* page = new QWidget(m_tabs);
        auto* v    = new QVBoxLayout(page);
        auto* top  = new QHBoxLayout();
        m_dividendFilter = new QComboBox(page);
        m_dividendFilter->addItem(tr("Alle"), -1);
        m_dividendFilter->addItem(tr("Aus Beleg (A)"), static_cast<int>(RepairCategory::Fill));
        m_dividendFilter->addItem(tr("Von Hand nachtragen (D)"), static_cast<int>(RepairCategory::Manual));
        top->addWidget(new QLabel(tr("Anzeigen:"), page));
        top->addWidget(m_dividendFilter);
        top->addStretch(1);
        v->addLayout(top);

        m_dividendTable = makeTable({ tr("Übern."), tr("Aktie"), tr("Zahltag"),
                                      tr("Ex-Tag alt"), tr("Ex-Tag neu"),
                                      tr("Depot alt"), tr("Depot neu"), tr("Einstufung"),
                                      tr("Plausibilität"), tr("Grund"), tr("Beleg") });
        v->addWidget(m_dividendTable, 1);
        m_tabs->addTab(page, tr("Dividenden: Ex-Tag und Depot"));

        connect(m_dividendFilter, &QComboBox::currentIndexChanged,
                this, &RepairWindow::applyDividendFilter);
        connect(m_dividendTable, &QTableWidget::itemChanged,
                this, &RepairWindow::onDividendItemChanged);
        connect(m_dividendTable, &QTableWidget::cellDoubleClicked, this,
                [this](int row, int) { openDocumentOfRow(m_dividendTable, row); });
    }

    // ── Reiter Stückzahlen ───────────────────────────────────────────────
    {
        auto* page     = new QWidget(m_tabs);
        auto* v        = new QVBoxLayout(page);
        auto* top      = new QHBoxLayout();
        m_volumeFilter = new QComboBox(page);
        m_volumeFilter->addItem(tr("Alle außer \"stimmt\""), -2);
        m_volumeFilter->addItem(tr("Alle"), -1);
        m_volumeFilter->addItem(tr("A – 5. Stelle fehlt"), static_cast<int>(RepairCategory::Fill));
        m_volumeFilter->addItem(tr("B – stimmt"), static_cast<int>(RepairCategory::AlreadyOk));
        m_volumeFilter->addItem(tr("C – Abweichung"), static_cast<int>(RepairCategory::Deviation));
        m_volumeFilter->addItem(tr("D – nicht prüfbar"), static_cast<int>(RepairCategory::Manual));
        top->addWidget(new QLabel(tr("Anzeigen:"), page));
        top->addWidget(m_volumeFilter);
        top->addStretch(1);
        v->addLayout(top);

        auto* splitter = new QSplitter(Qt::Vertical, page);
        m_volumeTable = makeTable({ tr("Übern."), tr("Aktie"), tr("Art"), tr("Datum"),
                                    tr("Depot"), tr("Ordernummer"), tr("Alt"), tr("Neu"),
                                    tr("Differenz"), tr("Einstufung"), tr("Grund"), tr("Beleg") });
        splitter->addWidget(m_volumeTable);

        auto* lower  = new QWidget(splitter);
        auto* lowerV = new QVBoxLayout(lower);
        lowerV->setContentsMargins(0, 0, 0, 0);
        lowerV->addWidget(new QLabel(tr("<b>Folgeänderungen</b> (verkaufte Menge je Kauf und "
                                        "Zuordnungen Verkauf–Kauf, Mengen in der Skala des Kaufs)"),
                                     lower));
        m_followUpWarning = new QLabel(lower);
        m_followUpWarning->setWordWrap(true);
        m_followUpWarning->setStyleSheet(QStringLiteral("color: #b01e1e;"));
        m_followUpWarning->hide();
        lowerV->addWidget(m_followUpWarning);
        m_followUpTable = makeTable({ tr("Aktie"), tr("Was"), tr("Kauf vom"), tr("Verkauf vom"),
                                      tr("Alt"), tr("Neu"), tr("Differenz") });
        lowerV->addWidget(m_followUpTable, 1);
        splitter->addWidget(lower);
        splitter->setStretchFactor(0, 3);
        splitter->setStretchFactor(1, 1);
        v->addWidget(splitter, 1);
        m_tabs->addTab(page, tr("Stückzahlen"));

        connect(m_volumeFilter, &QComboBox::currentIndexChanged,
                this, &RepairWindow::applyVolumeFilter);
        connect(m_volumeTable, &QTableWidget::itemChanged,
                this, &RepairWindow::onVolumeItemChanged);
        connect(m_volumeTable, &QTableWidget::cellDoubleClicked, this,
                [this](int row, int) { openDocumentOfRow(m_volumeTable, row); });
    }

    setCentralWidget(central);

    connect(&m_runner, &ReceiptRunner::progress, this, &RepairWindow::onRunnerProgress);
    connect(&m_runner, &ReceiptRunner::finished, this, &RepairWindow::onRunnerFinished);

    m_status->setText(tr("Bereit. \"Prüfen\" liest die Datenbank nur lesend und alle Belege; "
                         "geändert wird erst mit \"Übernehmen\"."));
}

QWidget* RepairWindow::buildPathRow(QLineEdit*& edit, const QString& value, bool directory,
                                    const QString& filter)
{
    auto* row    = new QWidget(this);
    auto* h      = new QHBoxLayout(row);
    h->setContentsMargins(0, 0, 0, 0);
    edit         = new QLineEdit(value, row);
    auto* browse = new QPushButton(QStringLiteral("…"), row);
    h->addWidget(edit, 1);
    h->addWidget(browse);

    QLineEdit* target = edit;
    connect(browse, &QPushButton::clicked, this, [this, target, directory, filter]() {
        const QString start = target->text();
        const QString chosen = directory
            ? QFileDialog::getExistingDirectory(this, tr("Ordner wählen"), start)
            : QFileDialog::getOpenFileName(this, tr("Datei wählen"), start, filter);
        if (!chosen.isEmpty())
            target->setText(chosen);
    });
    return row;
}

void RepairWindow::setBusy(bool busy)
{
    m_checkButton->setEnabled(!busy);
    m_cancelButton->setEnabled(busy);
    m_dbEdit->setEnabled(!busy);
    m_docRootEdit->setEnabled(!busy);
    m_xmlEdit->setEnabled(!busy);
    if (busy)
        m_applyButton->setEnabled(false);
}

// ── Prüfen ───────────────────────────────────────────────────────────────────

void RepairWindow::onCheck()
{
    const QString dbPath  = m_dbEdit->text().trimmed();
    const QString xmlPath = m_xmlEdit->text().trimmed();

    if (!PdfTextExtractor::converterInfo().available) {
        QMessageBox::critical(this, windowTitle(), PdfTextExtractor::converterMissingMessage());
        return;
    }

    m_config = DocumentsConfig();
    if (m_config.load(xmlPath) != DocumentsConfig::LoadResult::Success) {
        QMessageBox::critical(this, windowTitle(),
                              tr("Documents.xml konnte nicht geladen werden:\n%1")
                                  .arg(m_config.lastError()));
        return;
    }

    QString error;
    if (!m_session.load(dbPath, m_docRootEdit->text().trimmed(), &m_config, error)) {
        QMessageBox::critical(this, windowTitle(), error);
        return;
    }
    m_checkedDbPath = dbPath;

    m_dividendTable->setRowCount(0);
    m_volumeTable->setRowCount(0);
    m_followUpTable->setRowCount(0);
    m_followUpWarning->hide();

    setBusy(true);
    const QStringList paths = m_session.documentPaths();
    m_progress->setRange(0, qMax(1, paths.size()));
    m_progress->setValue(0);
    m_status->setText(tr("Lese %1 Belege…").arg(paths.size()));
    m_runner.start(paths);
}

void RepairWindow::onCancel()
{
    m_runner.cancel();
    m_status->setText(tr("Wird nach dem laufenden Beleg abgebrochen…"));
}

void RepairWindow::onRunnerProgress(int done, int total, const QString& currentPath)
{
    m_progress->setRange(0, qMax(1, total));
    m_progress->setValue(done);
    if (!currentPath.isEmpty())
        m_status->setText(tr("Beleg %1 von %2: %3").arg(done + 1).arg(total)
                              .arg(QFileInfo(currentPath).fileName()));
}

void RepairWindow::onRunnerFinished(bool completed)
{
    setBusy(false);
    m_session.evaluate(m_runner.results());
    fillDividendTable();
    fillVolumeTable();
    refreshFollowUps();
    updateSummary();
    if (!completed)
        m_status->setText(m_status->text()
                          + tr(" — Lauf abgebrochen, nicht gelesene Belege stehen unter \"D\"."));
}

// ── Tabellen ─────────────────────────────────────────────────────────────────

void RepairWindow::fillDividendTable()
{
    m_filling = true;
    const QList<DividendRepairRow>& rows = m_session.dividendRows();
    m_dividendTable->setSortingEnabled(false);
    m_dividendTable->setRowCount(rows.size());

    for (int i = 0; i < rows.size(); ++i) {
        const DividendRepairRow& r = rows.at(i);
        const bool selectable = r.selectable();
        const RepairCategory category = selectable ? RepairCategory::Fill : RepairCategory::Manual;

        auto* check = checkItem(i, selectable, selectable);
        check->setData(kCategoryRole, static_cast<int>(category));
        m_dividendTable->setItem(i, DcCheck, check);
        m_dividendTable->setItem(i, DcShare, textItem(r.shareName));
        m_dividendTable->setItem(i, DcPayday, textItem(r.payday.toString(QStringLiteral("dd.MM.yyyy"))));

        m_dividendTable->setItem(i, DcExOld, textItem(r.exDateMissing
            ? (r.dividend.exDate.trimmed().isEmpty() ? QStringLiteral("—") : isoToGerman(r.dividend.exDate))
            : isoToGerman(r.dividend.exDate)));
        m_dividendTable->setItem(i, DcExNew, textItem(!r.exDateMissing
            ? tr("(vorhanden)")
            : (r.exDate.category == RepairCategory::Fill ? isoToGerman(r.exDate.newValue)
                                                          : QStringLiteral("—"))));
        m_dividendTable->setItem(i, DcDepotOld, textItem(r.depotMissing ? QStringLiteral("—")
                                                                        : r.dividend.depotNumber));
        m_dividendTable->setItem(i, DcDepotNew, textItem(!r.depotMissing
            ? tr("(vorhanden)")
            : (r.depot.category == RepairCategory::Fill ? r.depot.newValue : QStringLiteral("—"))));

        QString categoryText;
        const bool exManual    = r.exDateMissing && r.exDate.category != RepairCategory::Fill;
        const bool depotManual = r.depotMissing  && r.depot.category  != RepairCategory::Fill;
        if (!selectable)
            categoryText = tr("D – von Hand");
        else if (exManual || depotManual)
            categoryText = tr("A – teilweise, Rest von Hand");
        else
            categoryText = tr("A – aus Beleg");
        auto* categoryItem = textItem(categoryText);
        if (categoryColor(category).isValid())
            categoryItem->setForeground(categoryColor(category));
        m_dividendTable->setItem(i, DcCategory, categoryItem);

        m_dividendTable->setItem(i, DcPlausibility, textItem(r.plausibility));

        QStringList reasons;
        if (exManual)    reasons << tr("Ex-Tag: %1").arg(r.exDate.reason);
        if (depotManual) reasons << tr("Depot: %1").arg(r.depot.reason);
        m_dividendTable->setItem(i, DcReason, textItem(reasons.join(QStringLiteral("; "))));

        auto* doc = textItem(r.documentPath.isEmpty() ? QStringLiteral("—")
                                                      : QFileInfo(r.documentPath).fileName());
        doc->setData(Qt::UserRole, r.documentPath);
        doc->setToolTip(r.documentPath);
        m_dividendTable->setItem(i, DcDocument, doc);
    }

    m_dividendTable->resizeColumnsToContents();
    m_filling = false;
    applyDividendFilter();
}

void RepairWindow::fillVolumeTable()
{
    m_filling = true;
    const QList<VolumeRepairRow>& rows = m_session.volumeRows();
    m_volumeTable->setRowCount(rows.size());

    for (int i = 0; i < rows.size(); ++i) {
        const VolumeRepairRow& r = rows.at(i);
        const RepairFinding& f   = r.finding;

        auto* check = checkItem(i, f.selectable(), f.preselected());
        check->setData(kCategoryRole, static_cast<int>(f.category));
        m_volumeTable->setItem(i, VcCheck, check);
        m_volumeTable->setItem(i, VcShare, textItem(r.shareName));
        m_volumeTable->setItem(i, VcKind,  textItem(RepairSession::tableName(r.table)));
        m_volumeTable->setItem(i, VcDate,  textItem(dateText(r.dateTime)));
        m_volumeTable->setItem(i, VcDepot, textItem(r.depotNumber));
        m_volumeTable->setItem(i, VcOrder, textItem(r.orderNumber));
        m_volumeTable->setItem(i, VcOld,   numberItem(r.oldVolume));

        const bool hasNew = f.category != RepairCategory::Manual;
        m_volumeTable->setItem(i, VcNew,  hasNew ? numberItem(f.newNumber) : textItem(QStringLiteral("—")));
        m_volumeTable->setItem(i, VcDiff, hasNew ? numberItem(f.newNumber - r.oldVolume)
                                                 : textItem(QString()));

        auto* categoryItem = textItem(volumeCategoryText(f.category));
        if (categoryColor(f.category).isValid())
            categoryItem->setForeground(categoryColor(f.category));
        m_volumeTable->setItem(i, VcCategory, categoryItem);
        m_volumeTable->setItem(i, VcReason, textItem(f.reason));

        auto* doc = textItem(r.documentPath.isEmpty() ? QStringLiteral("—")
                                                      : QFileInfo(r.documentPath).fileName());
        doc->setData(Qt::UserRole, r.documentPath);
        doc->setToolTip(r.documentPath);
        m_volumeTable->setItem(i, VcDocument, doc);
    }

    m_volumeTable->resizeColumnsToContents();
    m_filling = false;
    applyVolumeFilter();
}

void RepairWindow::applyDividendFilter()
{
    const int wanted = m_dividendFilter->currentData().toInt();
    for (int row = 0; row < m_dividendTable->rowCount(); ++row) {
        const int category = m_dividendTable->item(row, DcCheck)->data(kCategoryRole).toInt();
        m_dividendTable->setRowHidden(row, wanted >= 0 && category != wanted);
    }
}

void RepairWindow::applyVolumeFilter()
{
    const int wanted = m_volumeFilter->currentData().toInt();
    const int okCategory = static_cast<int>(RepairCategory::AlreadyOk);
    for (int row = 0; row < m_volumeTable->rowCount(); ++row) {
        const int category = m_volumeTable->item(row, VcCheck)->data(kCategoryRole).toInt();
        bool hidden = false;
        if (wanted == -2)
            hidden = category == okCategory;
        else if (wanted >= 0)
            hidden = category != wanted;
        m_volumeTable->setRowHidden(row, hidden);
    }
}

QSet<int> RepairWindow::selectedRows(QTableWidget* table) const
{
    QSet<int> rows;
    for (int row = 0; row < table->rowCount(); ++row) {
        const QTableWidgetItem* item = table->item(row, 0);
        if (item && (item->flags() & Qt::ItemIsUserCheckable) && item->checkState() == Qt::Checked)
            rows.insert(item->data(kIndexRole).toInt());
    }
    return rows;
}

void RepairWindow::onVolumeItemChanged(QTableWidgetItem* item)
{
    if (m_filling || !item || item->column() != VcCheck)
        return;
    refreshFollowUps();
    updateSummary();
}

void RepairWindow::onDividendItemChanged(QTableWidgetItem* item)
{
    if (m_filling || !item || item->column() != DcCheck)
        return;
    updateSummary();
}

void RepairWindow::refreshFollowUps()
{
    QList<FollowUpRow> followUps;
    m_session.planFollowUps(selectedRows(m_volumeTable), followUps, m_inconsistent);

    m_followUpTable->setRowCount(followUps.size());
    for (int i = 0; i < followUps.size(); ++i) {
        const FollowUpRow& f = followUps.at(i);
        m_followUpTable->setItem(i, FcShare,    textItem(f.shareName));
        m_followUpTable->setItem(i, FcWhat,     textItem(f.what));
        m_followUpTable->setItem(i, FcBuyDate,  textItem(f.buyDate));
        m_followUpTable->setItem(i, FcSaleDate, textItem(f.saleDate));
        m_followUpTable->setItem(i, FcOld,      numberItem(f.oldValue));
        m_followUpTable->setItem(i, FcNew,      numberItem(f.newValue));
        m_followUpTable->setItem(i, FcDiff,     numberItem(f.newValue - f.oldValue));
    }
    m_followUpTable->resizeColumnsToContents();

    if (m_inconsistent.isEmpty()) {
        m_followUpWarning->hide();
    } else {
        QStringList lines;
        for (const InconsistentShare& s : m_inconsistent)
            lines << tr("• %1: %2").arg(s.shareName, s.reason);
        m_followUpWarning->setText(
            tr("Zuordnung nicht stimmig — die Auswahl dieser Aktien lässt sich nicht übernehmen. "
               "Bitte deren Käufe und Verkäufe abwählen oder von Hand klären:\n%1")
                .arg(lines.join(QLatin1Char('\n'))));
        m_followUpWarning->show();
    }
}

void RepairWindow::updateSummary()
{
    const QSet<int> dividends = selectedRows(m_dividendTable);
    const QSet<int> volumes   = selectedRows(m_volumeTable);

    int manualDividends = 0;
    for (const DividendRepairRow& r : m_session.dividendRows())
        if (!r.selectable())
            ++manualDividends;

    int counts[4] = { 0, 0, 0, 0 };
    for (const VolumeRepairRow& r : m_session.volumeRows())
        ++counts[static_cast<int>(r.finding.category)];

    m_tabs->setTabText(0, tr("Dividenden: Ex-Tag und Depot (%1 gewählt, %2 von Hand)")
                              .arg(dividends.size()).arg(manualDividends));
    m_tabs->setTabText(1, tr("Stückzahlen (%1 gewählt)").arg(volumes.size()));

    m_status->setText(tr("Dividenden ohne Ex-Tag/Depot: %1, davon %2 von Hand nachzutragen. "
                         "Stückzahlen: A %3, B %4, C %5, D %6.")
                          .arg(m_session.dividendRows().size()).arg(manualDividends)
                          .arg(counts[0]).arg(counts[1]).arg(counts[2]).arg(counts[3]));

    m_applyButton->setEnabled(!m_runner.isRunning() && m_inconsistent.isEmpty()
                              && (!dividends.isEmpty() || !volumes.isEmpty()));
}

void RepairWindow::openDocumentOfRow(QTableWidget* table, int row)
{
    const int column = table == m_dividendTable ? static_cast<int>(DcDocument)
                                                : static_cast<int>(VcDocument);
    const QTableWidgetItem* item = table->item(row, column);
    const QString path = item ? item->data(Qt::UserRole).toString() : QString();
    if (!path.isEmpty() && QFileInfo::exists(path))
        QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

// ── Übernehmen ───────────────────────────────────────────────────────────────

void RepairWindow::onApply()
{
    if (!m_inconsistent.isEmpty())
        return;

    if (m_dbEdit->text().trimmed() != m_checkedDbPath) {
        QMessageBox::warning(this, windowTitle(),
                             tr("Die Datenbank wurde seit dem Prüfen geändert. Bitte erneut prüfen."));
        return;
    }

    const QSet<int> dividendRows = selectedRows(m_dividendTable);
    const QSet<int> volumeRows   = selectedRows(m_volumeTable);
    const RepairChangeSet changes = m_session.changeSet(dividendRows, volumeRows);
    if (changes.isEmpty()) {
        QMessageBox::information(this, windowTitle(), tr("Nichts ausgewählt."));
        return;
    }

    const auto answer = QMessageBox::question(this, windowTitle(),
        tr("Datenbank:\n%1\n\nEs werden geändert:\n"
           "• %2 Dividenden (Ex-Tag und/oder Depot)\n"
           "• %3 Stückzahlen\n"
           "• %4 Zuordnungen Verkauf–Kauf\n"
           "• %5 verkaufte Mengen\n\n"
           "Vorher wird eine Kopie der Datenbank angelegt. Fortfahren?")
            .arg(m_checkedDbPath)
            .arg(changes.dividendFields.size())
            .arg(changes.volumes.size())
            .arg(changes.details.size())
            .arg(changes.volumeSold.size()),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;

    QString error, backupPath;
    if (!RepairDatabase::backup(m_checkedDbPath, backupPath, error)) {
        QMessageBox::critical(this, windowTitle(), error);
        return;
    }
    if (!RepairDatabase::apply(m_checkedDbPath, changes, error)) {
        QMessageBox::critical(this, windowTitle(),
                              tr("Nichts geändert, alles zurückgerollt:\n%1\n\nSicherung: %2")
                                  .arg(error, backupPath));
        return;
    }

    const QFileInfo fi(m_checkedDbPath);
    const QString protocolPath = fi.absoluteDir().filePath(
        QStringLiteral("%1_Dividenden_Reparatur_Protokoll_%2.csv")
            .arg(fi.completeBaseName(),
                 QDateTime::currentDateTime().toString(QStringLiteral("yyyy_MM_dd_HH_mm_ss"))));
    QString protocolError;
    const bool protocolOk = writeProtocol(protocolPath, dividendRows, volumeRows, protocolError);

    QMessageBox::information(this, windowTitle(),
        tr("Übernommen.\n\nSicherung: %1\nProtokoll: %2")
            .arg(backupPath,
                 protocolOk ? protocolPath : tr("konnte nicht geschrieben werden (%1)").arg(protocolError)));

    // Erneut prüfen: danach soll nur noch stehen, was offen geblieben ist.
    onCheck();
}

bool RepairWindow::writeProtocol(const QString& path, const QSet<int>& dividendRows,
                                 const QSet<int>& volumeRows, QString& error) const
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        error = file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out.setGenerateByteOrderMark(true);

    const auto line = [&out](const QStringList& fields) {
        QStringList escaped;
        for (const QString& f : fields)
            escaped << csvField(f);
        out << escaped.join(QLatin1Char(';')) << '\n';
    };

    line({ tr("Reiter"), tr("Aktie"), tr("Art"), tr("Datum"), tr("Feld"), tr("Alt"), tr("Neu"),
           tr("Einstufung"), tr("Übernommen"), tr("Grund"), tr("Beleg") });

    const QList<DividendRepairRow>& dividends = m_session.dividendRows();
    for (int i = 0; i < dividends.size(); ++i) {
        const DividendRepairRow& r = dividends.at(i);
        const bool taken = dividendRows.contains(i);
        if (r.exDateMissing)
            line({ tr("Dividenden"), r.shareName, tr("Dividende"),
                   r.payday.toString(QStringLiteral("dd.MM.yyyy")), tr("Ex-Tag"),
                   r.dividend.exDate, r.exDate.newValue,
                   r.exDate.category == RepairCategory::Fill ? QStringLiteral("A") : QStringLiteral("D"),
                   taken && r.exDate.category == RepairCategory::Fill ? tr("ja") : tr("nein"),
                   r.exDate.reason, r.documentPath });
        if (r.depotMissing)
            line({ tr("Dividenden"), r.shareName, tr("Dividende"),
                   r.payday.toString(QStringLiteral("dd.MM.yyyy")), tr("Depot"),
                   r.dividend.depotNumber, r.depot.newValue,
                   r.depot.category == RepairCategory::Fill ? QStringLiteral("A") : QStringLiteral("D"),
                   taken && r.depot.category == RepairCategory::Fill ? tr("ja") : tr("nein"),
                   r.depot.reason, r.documentPath });
    }

    static const char* const letters[] = { "A", "B", "C", "D" };
    const QList<VolumeRepairRow>& volumes = m_session.volumeRows();
    for (int i = 0; i < volumes.size(); ++i) {
        const VolumeRepairRow& r = volumes.at(i);
        line({ tr("Stückzahlen"), r.shareName, RepairSession::tableName(r.table),
               dateText(r.dateTime), tr("Stückzahl"),
               ValueFormatter::formatVolume(r.oldVolume),
               r.finding.category == RepairCategory::Manual ? QString()
                                                            : ValueFormatter::formatVolume(r.finding.newNumber),
               QString::fromLatin1(letters[static_cast<int>(r.finding.category)]),
               volumeRows.contains(i) ? tr("ja") : tr("nein"),
               r.finding.reason, r.documentPath });
    }

    QList<FollowUpRow> followUps;
    QList<InconsistentShare> inconsistent;
    m_session.planFollowUps(volumeRows, followUps, inconsistent);
    for (const FollowUpRow& f : followUps)
        line({ tr("Folgeänderungen"), f.shareName, f.what,
               f.saleDate.isEmpty() ? f.buyDate : f.buyDate + QStringLiteral(" / ") + f.saleDate,
               f.what, ValueFormatter::formatVolume(f.oldValue),
               ValueFormatter::formatVolume(f.newValue), QString(), tr("ja"), QString(), QString() });

    out.flush();
    if (file.error() != QFileDevice::NoError) {
        error = file.errorString();
        return false;
    }
    return true;
}
