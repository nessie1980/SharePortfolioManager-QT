// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "ReceiptFieldExtractor.h"

#include <QDate>
#include <QString>

/**
 * @brief Einstufung eines Eintrags bzw. Feldes für die Reparatur.
 *
 * Siehe ARCHITECTURE.md, offener Punkt "Reparatur aus den Belegen".
 */
enum class RepairCategory
{
    Fill,         ///< A: aus dem Beleg ermittelt bzw. nur die 5. Stelle fehlt — vorausgewählt
    AlreadyOk,    ///< B: stimmt bereits — nichts zu tun
    Deviation,    ///< C: echte Abweichung — einzeln wählbar, nicht vorausgewählt
    Manual        ///< D: nicht prüfbar bzw. von Hand nachtragen — nicht wählbar
};

/// Ergebnis der Einstufung eines Wertes.
struct RepairFinding
{
    RepairCategory category = RepairCategory::Manual;
    QString        newValue;   ///< Neuer Wert als Text (Stückzahl, ISO-Datum, Depotnummer)
    double         newNumber = 0.0; ///< Neue Stückzahl (nur Stückzahl-Einstufung)
    QString        reason;     ///< Grund bzw. Hinweis für die Spalte "Grund"

    bool selectable()   const { return category == RepairCategory::Fill
                                    || category == RepairCategory::Deviation; }
    bool preselected()  const { return category == RepairCategory::Fill; }
};

/**
 * @brief Stuft Stückzahl, Ex-Tag und Depotnummer eines Eintrags gegen den
 * Beleg ein.
 *
 * Zustandslos und datenbankfrei. Es gelten Nessies Vorgaben vom 21.12.2026:
 *
 * - Ex-Tag und Depotnummer werden nur gefüllt, wenn das Feld leer ist, und
 *   nur mit einem Wert aus dem Beleg. Es wird nichts abgeleitet — keine
 *   Depotnummer aus den Käufen, kein Ex-Tag aus dem Schlusstag. Was sich
 *   nicht ermitteln lässt, ist RepairCategory::Manual mit dem Hinweis "von
 *   Hand nachtragen".
 * - Stückzahlen: A, wenn nur die fünfte Nachkommastelle fehlt; B, wenn der
 *   Wert stimmt; C bei jeder anderen Abweichung.
 */
class RepairClassifier
{
public:
    RepairClassifier() = delete;

    /// Toleranz für "gleich" zweier Stückzahlen. Weit unter der fünften
    /// Nachkommastelle, weit über dem Rundungsrauschen eines double.
    static constexpr double kEqualTolerance = 1e-7;

    /**
     * @brief true, wenn ein gespeicherter Ex-Tag als leer gilt.
     *
     * Leer, ungültig oder nicht nach dem 1.1.2000 — dieselbe Grenze, die der
     * Dividendendialog als "kein Ex-Tag" behandelt
     * (`PresenterDividendEdit::onExDateEdited()`).
     */
    static bool isExDateMissing(const QString& storedExDate);

    /// true, wenn eine gespeicherte Depotnummer als leer gilt.
    static bool isDepotMissing(const QString& storedDepotNumber);

    /**
     * @brief Stuft die Stückzahl ein.
     * @param storedVolume Wert aus der Datenbank.
     * @param receipt      Felder des Belegs (bzw. recognized == false).
     * @param noReceiptReason Grund, falls gar kein Beleg gelesen werden
     *                     konnte (leer, wenn @p receipt gilt).
     */
    static RepairFinding classifyVolume(double               storedVolume,
                                        const ReceiptFields& receipt,
                                        const QString&       noReceiptReason = QString());

    /**
     * @brief Stuft den Ex-Tag einer Dividende ein (nur für leere Felder
     * aufrufen, siehe isExDateMissing()).
     * @param payday Zahltag der Dividende; ein Ex-Tag danach ist unplausibel.
     */
    static RepairFinding classifyExDate(const ReceiptFields& receipt,
                                        const QDate&         payday,
                                        const QString&       noReceiptReason = QString());

    /**
     * @brief Stuft die Depotnummer einer Dividende ein (nur für leere
     * Felder aufrufen, siehe isDepotMissing()).
     */
    static RepairFinding classifyDepot(const ReceiptFields& receipt,
                                       const QString&       noReceiptReason = QString());

    /// Stückzahl als Text mit fünf Nachkommastellen (ValueFormatter).
    static QString formatVolume(double value);
};
