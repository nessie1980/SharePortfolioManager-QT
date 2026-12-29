// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/ShareObject.h"
#include "../models/ShareTicker.h"
#include "../utils/ShareApiUrl.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <memory>
#include <optional>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QPushButton;
class QWidget;
class TickerListUpdater;
namespace ParserLib { class Parser; struct ParserInfoState; }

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
 *
 * Ticker-Auswahl (v1.38.0, Schritt 3 der Ticker-Liste je ISIN): Bei den
 * Tageswerten mit Quelle EODHD und ohne "eigene URL" ersetzt eine
 * Auswahlliste das Kürzel-Feld. Sie zeigt die in share_tickers
 * gespeicherten Ticker der ISIN (TickerCatalog::sorted(): EUR zuerst,
 * XETRA vor Frankfurt). Dazu die Zeile tickerRow() mit "Ticker suchen"
 * bzw. "Liste neu laden", "Testabruf" und einer Statuszeile (Warnung bei
 * Fremdwährung, Hinweis "existiert nicht mehr" mit Vorschlag). Das
 * verborgene Kürzel-Feld bleibt der Speicher des gewählten Kürzels, so
 * dass symbol(), Vorschau und Prüfung unverändert arbeiten.
 * Im Hinzufügen-Dialog (offerSuggestion false) gilt ein Ticker nur als
 * gewählt, wenn er in der Liste steht; im Bearbeiten-Dialog darf ein
 * gespeichertes Kürzel stehen bleiben, auch wenn es nicht (mehr) in der
 * Liste ist — geändert wird nie automatisch (Nessies Vorgaben F2/G1).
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
    ~DataSourceEditor() override;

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

    // ── Ticker-Auswahl EODHD (v1.38.0) ────────────────────────────────────

    /// Zeile mit "Ticker suchen"/"Liste neu laden", "Testabruf" und Status;
    /// nur im Ticker-Modus sichtbar.
    QWidget* tickerRow() const { return m_tickerRow; }

    // ── Währung der Tageswerte (v1.42.0) ──────────────────────────────────
    //
    // Nur bei Tageswerten (sonst nullptr). Im Ticker-Modus (EODHD aus der
    // Liste) gilt die Währung des gewählten Tickers, die Auswahl ist dann
    // gesperrt und nennt sie; sonst (eigene URL, andere Quelle) wählt der
    // Benutzer, in welcher Währung die Quelle liefert. Nicht-EUR wird beim
    // Abruf umgerechnet. Siehe ARCHITECTURE.md, "Tageswerte in Fremdwährung".

    /// Zeile "Währung" fürs Raster des Dialogs; nullptr bei Kurs-Editoren.
    QWidget* currencyRow() const { return m_currencyRow; }

    /// Währung der Quelle in Speicherform (EUR = leer); im Ticker-Modus die des gewählten Tickers.
    QString dailyCurrency() const;

    /// Gespeicherte Währung übernehmen (leer = EUR).
    void setDailyCurrency(const QString& currency);

    /// true: Tageswerte, Quelle EODHD, keine eigene URL — Auswahlliste aktiv.
    bool isTickerMode() const;

    /// Text der Statuszeile unter der Auswahl (für Tests).
    QString tickerStatusText() const;

    /// QNetworkAccessManager für Suche und Testabruf (Tests); sonst eigener.
    void setNetworkAccessManager(QNetworkAccessManager* networkManager);

    /// Meldungen von Suche und Testabruf, für das Status-Log nach dem Dialog.
    QStringList activityLog() const { return m_activityLog; }

    /// Die Teilmenge von activityLog(), die einen Fehler meldet (Warnung im Log).
    QStringList activityProblems() const { return m_activityProblems; }

    /// true, wenn Suche oder Testabruf EODHD gefragt haben (Kontingent neu).
    bool usedNetwork() const { return m_usedNetwork; }

    /// Ticker-Liste der ISIN neu aus der Datenbank laden.
    void reloadTickers();

public slots:
    /// "Ticker suchen" bzw. "Liste neu laden": EODHD-Suche für die ISIN.
    void searchTickers();

    /// "Testabruf": Tageswerte der letzten 14 Tage für den gewählten Ticker.
    void testFetch();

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

    // Ticker-Auswahl (v1.38.0)
    void updateTickerUi();
    void rebuildTickerCombo();
    void onTickerChosen(int index);
    void onTestFetchUpdated(const ParserLib::ParserInfoState& state);
    void setTickerMessage(const QString& text, int colorIndex);
    QString normalizedIsin() const;   ///< leer, wenn die ISIN ungültig ist
    QString eodhdKey() const;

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

    // ── Ticker-Auswahl (v1.38.0) ──────────────────────────────────────────
    bool         m_requireListedTicker = false;  ///< Hinzufügen: nur aus der Liste
    QComboBox*   m_tickerCombo        = nullptr;
    QWidget*     m_tickerRow          = nullptr;
    QPushButton* m_tickerSearchButton = nullptr;
    QPushButton* m_tickerTestButton   = nullptr;
    QLabel*      m_tickerStatus       = nullptr;

    QList<ShareTicker>               m_tickers;        ///< sortiert
    std::optional<TickerSearchState> m_tickerState;
    QString                          m_loadedIsin;     ///< ISIN, zu der m_tickers gehört
    bool                             m_tickersLoaded = false;

    QString m_tickerMessage;          ///< Ergebnis der letzten Suche / des Testabrufs
    int     m_tickerMessageColor = 1;
    bool    m_busy = false;
    QString m_testSymbol;

    // ── Währung der Tageswerte (v1.42.0) ──────────────────────────────────
    QWidget*   m_currencyRow   = nullptr;
    QComboBox* m_currencyCombo = nullptr;
    QLabel*    m_currencyHint  = nullptr;
    /// Währung des gewählten Tickers laut Liste; leer, wenn nicht gelistet.
    QString listedCurrency() const;
    void updateCurrencyRow();

    QNetworkAccessManager*             m_networkManager = nullptr;
    TickerListUpdater*                 m_updater = nullptr;
    std::unique_ptr<ParserLib::Parser> m_testParser;
    QStringList                        m_activityLog;
    QStringList                        m_activityProblems;
    bool                               m_usedNetwork = false;
};
