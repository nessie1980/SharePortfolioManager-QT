// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../../models/ShareObject.h"
#include "../../utils/ShareApiUrl.h"

#include <QDialog>
#include <QList>
#include <QMap>

class QGridLayout;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTabWidget;

/**
 * @brief Dialog "API-Einstellungen": Schlüssel und URL-Vorlagen je Quelle
 * (v1.35.0, 12.12.2026; bis v1.34.0 nur ein Schlüssel-Feld je Aufruf).
 *
 * Dritter Schritt der zentralen API-URL-Vorlagen (siehe ARCHITECTURE.md,
 * "Zentrale URL-Vorlagen und Kürzel je Aktie"). Ein Reiter je Quelle mit
 * Vorlagen (Yahoo, EODHD); OnVista bleibt bewusst draussen (Nessies
 * Entscheidung 12.12.2026). Jeder Reiter zeigt:
 *
 * - API-Schlüssel (Klartext, wie bisher — hier wird er gepflegt)
 * - Kurs-URL und Tageswerte-URL mit Knopf "Standard"; eine Verwendung, die
 *   die Quelle nicht kennt (EODHD-Kurs), ist gesperrt
 * - Pflicht- und weitere Platzhalter, "Standard" oder "angepasst"
 * - Fehlertext je Vorlage (ShareApiUrl::validateTemplate()); solange ein
 *   Reiter einen Fehler hat, ist "Speichern" gesperrt
 * - Vorschau mit einem Beispiel-Kürzel
 * - "Genutzt von": wie viele Aktien des geöffneten Portfolios die Quelle
 *   nutzen, davon mit eigener URL (die eine Vorlagen-Änderung nicht erreicht)
 *
 * Das Menü "API-Einstellung" behält je Quelle einen Eintrag; jeder öffnet
 * diesen Dialog direkt auf dem passenden Reiter (Menü Variante 2, Nessies
 * Entscheidung 12.12.2026).
 *
 * Gespeichert wird beim Klick auf "Speichern" über applyToSettings(): die
 * Schlüssel und je Vorlage nur eine Abweichung vom Standard
 * (ShareApiUrl::storeTemplate()).
 */
class ApiSettingsForm : public QDialog
{
    Q_OBJECT

public:
    /// Nutzung einer Quelle im geöffneten Portfolio.
    struct SourceUsage
    {
        int market      = 0;  ///< Aktien mit dieser Quelle für den Kurs
        int marketOwn   = 0;  ///< davon mit eigener URL (ohne Kürzel)
        int daily       = 0;  ///< Aktien mit dieser Quelle für die Tageswerte
        int dailyOwn    = 0;  ///< davon mit eigener URL (ohne Kürzel)
    };
    /// Schlüssel: static_cast<int>(ShareParsingType).
    using UsageMap = QMap<int, SourceUsage>;

    /**
     * @param initialSource  Reiter, auf dem der Dialog öffnet.
     * @param usageKnown     true, wenn ein Portfolio geöffnet ist.
     * @param usage          Nutzung je Quelle (nur bei @p usageKnown).
     * @param parent         Parent widget.
     */
    explicit ApiSettingsForm(ShareParsingType initialSource,
                             bool usageKnown = false,
                             const UsageMap& usage = {},
                             QWidget* parent = nullptr);

    /// Quellen mit eigenem Reiter, in Reiter-Reihenfolge.
    static QList<ShareParsingType> sources();

    /// Quelle des sichtbaren Reiters.
    ShareParsingType currentSource() const;

    /// Eingegebener Schlüssel einer Quelle.
    QString apiKey(ShareParsingType source) const;

    /// Eingegebene Vorlage; leer bei einer Verwendung, die die Quelle nicht kennt.
    QString templateText(ShareParsingType source, ShareApiUrl::Usage usage) const;

    /// Aktueller Fehlertext einer Vorlage; leer, wenn sie gültig ist.
    QString templateError(ShareParsingType source, ShareApiUrl::Usage usage) const;

    /// true, wenn alle Vorlagen aller Reiter gültig sind.
    bool isInputValid() const;

    /// Schlüssel und Vorlagen in die Einstellungen schreiben.
    void applyToSettings() const;

private slots:
    void onSave();
    void revalidate();

private:
    struct UrlRow
    {
        QLineEdit*   edit          = nullptr;
        QPushButton* defaultButton = nullptr;
        QLabel*      info          = nullptr;
        QLabel*      status        = nullptr;  ///< grün "in Ordnung" bzw. roter Fehler (14.12.2026)
        QLabel*      preview       = nullptr;
    };

    struct Page
    {
        ShareParsingType source = ShareParsingType::ApiYahoo;
        QLineEdit* keyEdit      = nullptr;
        UrlRow     market;
        UrlRow     daily;
        QLineEdit* sampleSymbol = nullptr;
        QLabel*    usageLabel   = nullptr;
    };

    QWidget* buildPage(Page& page, bool usageKnown, const SourceUsage& usage);
    QGroupBox* buildUsageGroup(QWidget* parent, Page& page, ShareApiUrl::Usage usage,
                               UrlRow& out);
    const Page* pageFor(ShareParsingType source) const;
    const UrlRow& rowFor(const Page& page, ShareApiUrl::Usage usage) const;

    QList<Page>  m_pages;
    QTabWidget*  m_tabs      = nullptr;
    QPushButton* m_btnSave   = nullptr;
    QPushButton* m_btnCancel = nullptr;
};
