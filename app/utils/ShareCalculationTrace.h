// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "BrokerageAssignment.h"

#include <QDate>
#include <QList>
#include <QString>

/**
 * @brief Ein Kauf, wie ShareCalculator::compute() ihn verrechnet hat.
 *
 * Stückzahlen und Kurs in heutiger Skala (nach allen bekannten Splits),
 * Geldbeträge in Euro. Marktwert-Sicht: value bzw. heldValue, Depotwert-Sicht:
 * deposit bzw. heldDeposit.
 */
struct ShareTraceBuy
{
    QString guid;                 ///< GUID des Kaufs
    QDate   date;
    double  volume     = 0.0;     ///< gekaufte Stücke
    double  volumeSold = 0.0;     ///< davon verkauft (gespeicherte Menge)
    double  volumeHeld = 0.0;     ///< Rest
    double  price      = 0.0;     ///< Kaufkurs je Stück

    double  value     = 0.0;      ///< Stück x Kurs, gerundet
    double  fees      = 0.0;      ///< Gebühren des Kaufs
    double  reduction = 0.0;      ///< Rabatt des Kaufs
    double  deposit   = 0.0;      ///< Einzahlung: value + fees - reduction

    double  heldValue     = 0.0;  ///< Rest x Kurs, gerundet
    double  heldFees      = 0.0;  ///< Gebühren anteilig nach Rest, gerundet
    double  heldReduction = 0.0;  ///< Rabatt anteilig nach Rest, gerundet
    double  heldDeposit   = 0.0;  ///< Einzahlung (Bestand)
};

/// Ein Verkauf; Stückzahl und Kurs in heutiger Skala.
struct ShareTraceSale
{
    QString guid;                 ///< GUID des Verkaufs
    QDate   date;
    double  volume    = 0.0;
    double  price     = 0.0;      ///< Verkaufskurs je Stück
    double  value     = 0.0;      ///< Stück x Kurs, gerundet (Marktwert-Sicht)
    double  fees      = 0.0;
    double  reduction = 0.0;
    double  taxes     = 0.0;
    double  payout    = 0.0;      ///< value - fees + reduction - taxes, gerundet (Depotwert-Sicht)
};

/// Eine Dividendenzahlung in Euro.
struct ShareTraceDividend
{
    QString guid;                 ///< GUID der Dividende
    QDate   date;                 ///< Zahltag
    double  gross = 0.0;
    double  taxes = 0.0;
    double  net   = 0.0;
};

/// Ein Kosteneintrag, gleich welcher Art.
struct ShareTraceCost
{
    QString       guid;           ///< GUID des Kosteneintrags
    QDate         date;
    BrokerageKind kind      = BrokerageKind::Standalone;
    double        fees      = 0.0;
    double        reduction = 0.0;
    double        net       = 0.0; ///< fees - reduction
};

/**
 * @brief Protokoll einer Rechnung von ShareCalculator::compute()
 * (30.12.2026, v1.42.4).
 *
 * compute() trägt hier je Beleg genau die Beträge ein, die es addiert, in
 * derselben Schleife. Wer daraus eine Herleitung anzeigt, muss nichts
 * nachrechnen, und die Summe der Zeilen ist der Wert in ShareValues:
 *
 * | Summe | ergibt |
 * |-------|--------|
 * | buys.volumeHeld | volume |
 * | buys.value | completePurchaseMarket |
 * | buys.deposit + freistehende costs.net | completePurchase |
 * | buys.heldValue | purchaseValue |
 * | buys.heldDeposit | purchaseValueFinal |
 * | sales.value | salePayoutMarket |
 * | sales.payout | salePayoutFinal |
 * | dividends.net | totalDividend |
 * | costs.net | totalBrokerage |
 *
 * Reihenfolge der Zeilen wie aus den Repositories, also nach Datum. Kurs,
 * Vortageskurs und alle abgeleiteten Werte stehen in ShareValues.
 *
 * Reine Daten ohne Abhängigkeit zur Datenbank, damit auch Presenter und ihre
 * Tests die Struktur verwenden können.
 */
struct ShareCalculationTrace
{
    QList<ShareTraceBuy>      buys;
    QList<ShareTraceSale>     sales;
    QList<ShareTraceDividend> dividends;
    QList<ShareTraceCost>     costs;
};
