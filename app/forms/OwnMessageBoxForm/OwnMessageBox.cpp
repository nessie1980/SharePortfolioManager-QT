// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#include "OwnMessageBox.h"
#include "../../IconProvider.h"
#include "../UiConstants.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFrame>

// ── Constructor ───────────────────────────────────────────────────────────────

OwnMessageBox::OwnMessageBox(Type           type,
                             const QString& title,
                             const QString& message,
                             QWidget*       parent)
    : QDialog(parent)
    , m_type(type)
{
    setWindowTitle(title);
    setModal(true);
    setMinimumWidth(360);
    setupUi(message);
}

// ── setupUi ───────────────────────────────────────────────────────────────────

void OwnMessageBox::setupUi(const QString& message)
{
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(12);
    mainLayout->setContentsMargins(16, 16, 16, 12);

    // ── Icon + message row ────────────────────────────────────────────────
    auto* contentRow = new QHBoxLayout();
    contentRow->setSpacing(12);

    m_iconLabel = new QLabel(this);
    m_iconLabel->setFixedSize(24, 24);

    const IconProvider::IconName iconName =
        (m_type == Type::Critical) ? IconProvider::SearchFailed
                                   : IconProvider::SearchInfo;

    const QIcon ico = IconProvider::icon(iconName);
    if (!ico.isNull())
        m_iconLabel->setPixmap(ico.pixmap(24, 24));

    m_iconLabel->setAlignment(Qt::AlignTop | Qt::AlignHCenter);

    m_msgLabel = new QLabel(message, this);
    m_msgLabel->setWordWrap(true);
    m_msgLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_msgLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    // Gruppenboxen über der Meldung (v1.39.0, setSections()).
    m_sectionsLayout = new QVBoxLayout();
    m_sectionsLayout->setSpacing(8);
    m_sectionsLayout->setContentsMargins(0, 0, 0, 0);

    auto* textColumn = new QVBoxLayout();
    textColumn->setSpacing(10);
    textColumn->addLayout(m_sectionsLayout);
    textColumn->addWidget(m_msgLabel);

    contentRow->addWidget(m_iconLabel, 0, Qt::AlignTop);
    contentRow->addLayout(textColumn);
    mainLayout->addLayout(contentRow);

    // ── Separator ─────────────────────────────────────────────────────────
    auto* separator = new QFrame(this);
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Sunken);
    mainLayout->addWidget(separator);

    // ── Button row ────────────────────────────────────────────────────────
    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(8);
    btnRow->addStretch();

    if (m_type == Type::Critical || m_type == Type::Information) {
        // Kein Icon auf dem Ok-Knopf (14.08.2026, Nessies Vorgabe): das
        // bisherige ButtonSave-Icon (Diskette) suggerierte fälschlich ein
        // Speichern — Ok schließt hier nur den Hinweis-/Fehlerdialog.
        m_btnOk = new QPushButton(tr("Ok"), this);
        m_btnOk->setFixedHeight(UiConstants::kButtonHeight);
        m_btnOk->setMinimumWidth(110);
        m_btnOk->setDefault(true);
        connect(m_btnOk, &QPushButton::clicked, this, &QDialog::accept);
        btnRow->addWidget(m_btnOk);
    } else {
        // Question
        m_btnYes = new QPushButton(tr("Ja"), this);
        m_btnYes->setIcon(IconProvider::icon(IconProvider::ButtonSave));
        m_btnYes->setFixedHeight(UiConstants::kButtonHeight);
        m_btnYes->setMinimumWidth(110);
        m_btnYes->setDefault(true);
        connect(m_btnYes, &QPushButton::clicked, this, &QDialog::accept);

        m_btnNo = new QPushButton(tr("Nein"), this);
        m_btnNo->setIcon(IconProvider::icon(IconProvider::ButtonCancel));
        m_btnNo->setFixedHeight(UiConstants::kButtonHeight);
        m_btnNo->setMinimumWidth(110);
        connect(m_btnNo, &QPushButton::clicked, this, &QDialog::reject);

        btnRow->addWidget(m_btnYes);
        btnRow->addWidget(m_btnNo);
    }

    mainLayout->addLayout(btnRow);

    adjustSize();
}

// ── Static convenience methods ────────────────────────────────────────────────

void OwnMessageBox::critical(QWidget*       parent,
                             const QString& title,
                             const QString& message)
{
    OwnMessageBox dlg(Type::Critical, title, message, parent);
    dlg.exec();
}

void OwnMessageBox::information(QWidget*       parent,
                                const QString& title,
                                const QString& message)
{
    OwnMessageBox dlg(Type::Information, title, message, parent);
    dlg.exec();
}

bool OwnMessageBox::question(QWidget*       parent,
                             const QString& title,
                             const QString& message)
{
    OwnMessageBox dlg(Type::Question, title, message, parent);
    return dlg.exec() == QDialog::Accepted;
}

bool OwnMessageBox::question(QWidget*              parent,
                             const QString&        title,
                             const QList<Section>& sections,
                             const QString&        question)
{
    OwnMessageBox dlg(Type::Question, title, question, parent);
    dlg.setSections(sections);
    return dlg.exec() == QDialog::Accepted;
}

QGroupBox* OwnMessageBox::createSectionBox(const Section& section, QWidget* parent,
                                           int textWidth)
{
    auto* box = new QGroupBox(section.title, parent);
    auto* layout = new QVBoxLayout(box);

    auto* label = new QLabel(section.text, box);
    label->setObjectName(QStringLiteral("sectionText"));
    label->setTextFormat(Qt::PlainText);
    label->setWordWrap(true);
    if (section.color.isValid())
        label->setStyleSheet(QStringLiteral("color: %1;").arg(section.color.name()));
    // Feste Breite und passende Höhe: sonst bekommt umbrechender Text in
    // verschachtelten Layouts zu wenig Höhe (abgeschnittener Text, v1.39.0).
    label->setFixedWidth(textWidth);
    label->setMinimumHeight(label->heightForWidth(textWidth));
    layout->addWidget(label);
    return box;
}

void OwnMessageBox::setSections(const QList<Section>& sections)
{
    qDeleteAll(m_sectionBoxes);
    m_sectionBoxes.clear();
    for (const Section& section : sections) {
        QGroupBox* box = createSectionBox(section, this);
        m_sectionsLayout->addWidget(box);
        m_sectionBoxes << box;
    }

    // Neben Gruppenboxen dieselbe feste Breite und Höhe für die Meldung.
    if (sections.isEmpty()) {
        m_msgLabel->setMinimumWidth(0);
        m_msgLabel->setMaximumWidth(QWIDGETSIZE_MAX);
        m_msgLabel->setMinimumHeight(0);
        m_msgLabel->setVisible(true);
    } else {
        m_msgLabel->setFixedWidth(kSectionTextWidth);
        m_msgLabel->setMinimumHeight(m_msgLabel->text().isEmpty()
                                         ? 0 : m_msgLabel->heightForWidth(kSectionTextWidth));
        m_msgLabel->setVisible(!m_msgLabel->text().isEmpty());
    }
    // Mit Gruppenboxen darf der Dialog nie kleiner als sein Inhalt werden:
    // sonst blieb er bei der Breite aus dem Aufbau ohne Boxen, und der Text
    // wurde rechts abgeschnitten (v1.39.0). Ohne Boxen wie bisher (mind. 360).
    if (sections.isEmpty()) {
        layout()->setSizeConstraint(QLayout::SetDefaultConstraint);
        setMinimumSize(360, 0);
    } else {
        layout()->setSizeConstraint(QLayout::SetMinimumSize);
    }
    layout()->invalidate();
    layout()->activate();
    adjustSize();
}
