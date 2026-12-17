// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QColor>
#include <QDialog>
#include <QGroupBox>
#include <QLabel>
#include <QList>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>

/**
 * @brief A platform-independent message dialog replacing QMessageBox.
 *
 * Renders consistently on Windows and Linux using the application's own
 * style — no system-theme dependency. Icons come from IconProvider.
 *
 * Three dialog types:
 *  - Critical     : error icon  + OK button
 *  - Information  : info icon   + OK button
 *  - Question     : info icon   + Yes/No buttons
 *
 * Static convenience methods mirror the QMessageBox API:
 * @code
 *   OwnMessageBox::critical(parent, tr("Fehler"), tr("Etwas lief schief."));
 *
 *   bool yes = OwnMessageBox::question(
 *       parent,
 *       tr("Bestätigung"),
 *       tr("Wirklich löschen?"));
 * @endcode
 */
class OwnMessageBox : public QDialog
{
    Q_OBJECT

public:
    /**
     * @brief One group box of the dialog (v1.39.0, Nessie 17.12.2026).
     *
     * Shown above the message, one QGroupBox per section in list order,
     * e.g. "Hinweis" and "EODHD-Status".
     */
    struct Section {
        QString title;   ///< Group box title.
        QString text;    ///< Content, plain text, may contain newlines.
        QColor  color;   ///< Text colour; invalid = default text colour.
    };

    /// Width of the text in the sections (and of the message beside them).
    static constexpr int kSectionTextWidth = 520;

    /** Dialog type — controls icon and available buttons. */
    enum class Type {
        Critical,     ///< Error icon, single OK button
        Information,  ///< Info  icon, single OK button
        Question      ///< Info  icon, Yes / No buttons
    };

    /**
     * @brief Construct the dialog explicitly.
     *
     * Prefer the static convenience methods for typical use.
     *
     * @param type    Dialog type (Critical / Information / Question).
     * @param title   Window title.
     * @param message Message text (may contain newlines).
     * @param parent  Parent widget.
     */
    explicit OwnMessageBox(Type           type,
                           const QString& title,
                           const QString& message,
                           QWidget*       parent = nullptr);

    // ── Static convenience methods ────────────────────────────────────────

    /**
     * @brief Show a critical error dialog with a single OK button.
     * @param parent  Parent widget.
     * @param title   Window title.
     * @param message Error message.
     */
    static void critical(QWidget*       parent,
                         const QString& title,
                         const QString& message);

    /**
     * @brief Show an information dialog with a single OK button.
     * @param parent  Parent widget.
     * @param title   Window title.
     * @param message Informational message.
     */
    static void information(QWidget*       parent,
                            const QString& title,
                            const QString& message);

    /**
     * @brief Show a question dialog with Yes / No buttons.
     * @param parent  Parent widget.
     * @param title   Window title.
     * @param message Question text.
     * @return @c true if the user clicked Yes, @c false for No / close.
     */
    static bool question(QWidget*       parent,
                         const QString& title,
                         const QString& message);

    /**
     * @brief Question dialog with group boxes above the question (v1.39.0).
     *
     * @param parent    Parent widget.
     * @param title     Window title.
     * @param sections  Group boxes, top to bottom (title, text, colour).
     * @param question  Question under the group boxes; empty = none.
     * @return @c true if the user clicked Yes, @c false for No / close.
     */
    static bool question(QWidget*              parent,
                         const QString&        title,
                         const QList<Section>& sections,
                         const QString&        question);

    /**
     * @brief Replaces the group boxes above the message (v1.39.0).
     *
     * An empty list removes them. With sections, the message label is hidden
     * when the message is empty.
     */
    void setSections(const QList<Section>& sections);

    /// Group boxes currently shown, for tests.
    QList<QGroupBox*> sectionBoxes() const { return m_sectionBoxes; }

    /**
     * @brief Builds one group box with a word-wrapped text label.
     *
     * The label gets a fixed width and the height for that width, so the
     * dialog height always fits the text (a word-wrapped label in nested
     * layouts otherwise gets too little height). Also used by dialogs that
     * are no OwnMessageBox, e.g. "Datenquellen prüfen" in MainWindow.
     *
     * @param section    Title, text and colour.
     * @param parent     Parent widget.
     * @param textWidth  Width of the text label.
     */
    static QGroupBox* createSectionBox(const Section& section, QWidget* parent,
                                       int textWidth = kSectionTextWidth);

    /// Label with the message, for tests.
    QLabel* messageLabel() const { return m_msgLabel; }

private:
    void setupUi(const QString& message);

    Type          m_type;
    QLabel*       m_iconLabel = nullptr;
    QLabel*       m_msgLabel  = nullptr;
    QVBoxLayout*  m_sectionsLayout = nullptr;   ///< group boxes, see setSections()
    QList<QGroupBox*> m_sectionBoxes;
    QPushButton*  m_btnOk     = nullptr;   ///< Critical / Information
    QPushButton*  m_btnYes    = nullptr;   ///< Question
    QPushButton*  m_btnNo     = nullptr;   ///< Question
};
