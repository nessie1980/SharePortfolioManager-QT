// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareObject.h"
#include "../utils/ShareApiUrl.h"

#include <QList>
#include <QObject>
#include <QString>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QWidget;

/**
 * @brief Eingabe einer Datenquelle (Kurs ODER Tageswerte) in den Dialogen
 * "Aktie hinzufügen" und "Aktie bearbeiten" — v1.34.0, 12.12.2026.
 *
 * Teil der zentralen API-URL-Vorlagen (siehe ARCHITECTURE.md, "Zentrale
 * API-URL-Vorlagen und Kürzel je Aktie"). Beide Dialoge brauchen dieselbe
 * Logik zweimal (Kurs, Tageswerte): Quelle wählen, Kürzel oder eigene URL,
 * Vorschau der entstehenden URL, Stand des API-Schlüssels. Damit sie nicht
 * viermal im Code steht, liegt sie hier (Lehre aus den verstreuten Kopien
 * von parseDouble() und den URL-Weichen bis v1.33.0).
 *
 * Bewusst ein QObject und kein QWidget: die Zeilen werden vom jeweiligen
 * Dialog mit seinem eigenen addRow() in sein Raster gesetzt, damit Beschriftung,
 * Feldhöhe und Statussymbol (Pflichtfeld im Hinzufügen-Dialog) wie bei allen
 * anderen Feldern aussehen.
 *
 * Zeilen:
 * - sourceRow(): Quelle, Kürzel, Zusatz (nur wenn die Vorlage {ZUSATZ}
 *   enthält), Häkchen "eigene URL"
 * - urlEdit(): bei eigener URL bzw. Quellen ohne Vorlage (Regex, OnVista)
 *   editierbar; sonst nur lesend mit der Vorschau der Vorlage
 * - keyStateLabel(): "hinterlegt" / "fehlt" / "nicht nötig" statt des
 *   Schlüssels selbst (Nessies Entscheidung 12.12.2026)
 * - suggestionRow(): nur im Bearbeiten-Dialog; erscheint, wenn eine eigene
 *   URL zur Vorlage passt, mit Knopf "Auf Kürzel ... umstellen". Gespeichert
 *   wird erst mit "Speichern" (keine automatische Umstellung).
 *
 * Regel ohne Flag-Spalte: Kürzel gesetzt = Vorlage, Kürzel leer = eigene
 * URL. Die eigene URL bleibt beim Umstellen auf das Kürzel erhalten
 * (url() liefert sie weiter), so dass das Zurückstellen nichts verliert.
 */
class DataSourceEditor : public QObject
{
    Q_OBJECT

public:
    /**
     * @param usage            Kurs oder Tageswerte.
     * @param offeredSources   Einträge der Quellen-Liste, in dieser Reihenfolge.
     * @param offerSuggestion  true im Bearbeiten-Dialog: Umstell-Hinweis anbieten.
     * @param parentWidget     Besitzer der Widgets (der Dialog).
     */
    DataSourceEditor(ShareApiUrl::Usage usage,
                     const QList<ShareParsingType>& offeredSources,
                     bool offerSuggestion,
                     QWidget* parentWidget);

    // ── Zeilen für das Raster des Dialogs ─────────────────────────────────
    QWidget*   sourceRow()     const { return m_sourceRow; }
    QLineEdit* urlEdit()       const { return m_urlEdit; }
    QLabel*    keyStateLabel() const { return m_keyState; }
    QWidget*   suggestionRow() const { return m_suggestionRow; }

    // ── Laden (Bearbeiten-Dialog) ─────────────────────────────────────────

    /// Stand aus der Datenbank übernehmen; leeres Kürzel hakt "eigene URL" an.
    void load(ShareParsingType source, const QString& symbol,
              const QString& extra, const QString& url);

    /// ISIN, WKN und Art der Aktie — für Vorschau, Vorbelegung und Umstell-Hinweis.
    void setShareIdentity(const QString& isin, const QString& wkn, ShareType type);

    // ── Lesen ─────────────────────────────────────────────────────────────
    ShareParsingType source() const;
    void setSource(ShareParsingType source);

    /// true, wenn die gespeicherte URL gilt (Häkchen oder Quelle ohne Vorlage).
    bool usesOwnUrl() const;
    void setUsesOwnUrl(bool own);

    /// Kürzel zum Speichern; leer bei eigener URL.
    QString symbol() const;
    /// Zusatz zum Speichern; leer bei eigener URL oder wenn die Vorlage keinen verlangt.
    QString extra() const;
    /// Gespeicherte (eigene) URL — bleibt auch im Vorlagen-Modus erhalten.
    QString url() const;

    /// Pflichtangaben vorhanden (eigene URL nicht leer bzw. Kürzel/Zusatz gesetzt).
    bool isComplete() const;

    /// Text des Schlüssel-Status (für Tests und Tooltips).
    QString keyStateText() const;

    /// Im Umstell-Hinweis angebotenes Kürzel; leer, wenn kein Hinweis sichtbar ist.
    QString suggestedSymbol() const { return m_suggestedSymbol; }

    // ── Zusammenspiel Kurs/Tageswerte ─────────────────────────────────────

    /**
     * @brief Kürzel von @p other übernehmen, wenn beide dieselbe Quelle haben,
     * hier die Vorlage gilt und das eigene Kürzel noch leer ist.
     */
    void adoptSymbolFrom(const DataSourceEditor& other);

public slots:
    /// Umstell-Hinweis annehmen: Kürzel eintragen, Häkchen entfernen.
    void applySuggestion();

signals:
    /// Irgendeine Eingabe hat sich geändert.
    void changed();
    /// Das Kürzel-Feld wurde verlassen (für adoptSymbolFrom() im Dialog).
    void symbolEditingFinished();

private:
    /// Sichtbarkeit, Vorschau, Schlüssel-Status und Hinweis neu setzen;
    /// @p prefill erlaubt die EODHD-Fonds-Vorbelegung des Kürzels.
    void refresh(bool prefill);
    QString previewUrl() const;

    ShareApiUrl::Usage m_usage;
    bool               m_offerSuggestion = false;

    QWidget*     m_sourceRow     = nullptr;
    QComboBox*   m_sourceCombo   = nullptr;
    QLabel*      m_symbolLabel   = nullptr;
    QLineEdit*   m_symbolEdit    = nullptr;
    QLabel*      m_extraLabel    = nullptr;
    QLineEdit*   m_extraEdit     = nullptr;
    QCheckBox*   m_ownUrlCheck   = nullptr;
    QLineEdit*   m_urlEdit       = nullptr;
    QLabel*      m_keyState      = nullptr;
    QWidget*     m_suggestionRow = nullptr;
    QLabel*      m_suggestionText = nullptr;
    QPushButton* m_suggestionButton = nullptr;

    QString   m_ownUrl;          ///< eigene URL, solange das Feld die Vorschau zeigt
    bool      m_showsPreview = false;
    bool      m_refreshing   = false;
    QString   m_suggestedSymbol;

    QString   m_isin;
    QString   m_wkn;
    ShareType m_shareType = ShareType::Share;
};
