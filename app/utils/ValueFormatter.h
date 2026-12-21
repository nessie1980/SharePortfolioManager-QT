// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QLocale>
#include <QString>

/**
 * @brief Zentrale Formatierung von Kursen fuer die Anzeige.
 *
 * Ein Kurs ist kein Geldbetrag. Er steht in den Uebersichten und
 * Detail-Dialogen fast immer als Faktor in einer Gleichung -- Anteile mal
 * Kurs ergibt Kurswert -- und wird deshalb mit vier Nachkommastellen
 * angezeigt, genau wie die Stueckzahl daneben. Summen, Gebuehren, Steuern
 * und Prozentwerte bleiben davon unberuehrt und behalten ihre zwei Stellen.
 *
 * Anlass war ein sichtbar falsches Ergebnis im Details-Dialog des
 * Verkaufsformulars (siehe ARCHITECTURE.md, "Kurs-Anzeige durchgaengig mit
 * vier Nachkommastellen"): 200,0000 Stk. mal angezeigte 48,59 EUR ergibt
 * 9.718,00 EUR, in der Summenspalte stand aber korrekt 9.719,00 EUR, weil
 * der tatsaechliche Kurs 48,595 EUR betraegt. Dieselbe Gleichung mit
 * demselben Fehler stand an mehreren weiteren Stellen der Anwendung.
 *
 * @note Bewusst header-only, gleiche Bauweise wie ShareUpdateRules.h: zwei
 * zustandslose Einzeiler ohne Abhaengigkeiten. Eine eigene
 * Uebersetzungseinheit muesste in jedes Testziel aufgenommen werden, das
 * irgendeine Form anfasst -- der Aufwand stuende in keinem Verhaeltnis.
 *
 * @note Die Funktionen liefern die nackte Zahl ohne Einheit. Das Anhaengen
 * von " EUR" bleibt bei den Aufrufstellen, ebenso ein etwaiges
 * Vorzeichen-Praefix, da beides je Tabelle und Zeile unterschiedlich
 * gehandhabt wird.
 *
 * @note QLocale() ohne Argument verwendet die per QLocale::setDefault()
 * gesetzte Standard-Locale. Diese wird in main() und in jedem Test-main()
 * auf Deutsch gesetzt -- siehe ARCHITECTURE.md, "System-Locale-abhaengiges
 * Zahlenformat".
 */
class ValueFormatter
{
public:
    ValueFormatter() = delete;

    /**
     * @brief Nachkommastellen einer Stueckzahl, in Anzeige UND Eingabe.
     *
     * Fuenf, weil die Belege (Kauf, Verkauf, Dividende) die Stueckzahl mit
     * bis zu fuenf Nachkommastellen fuehren (Nessies Entscheidung,
     * 21.12.2026). Vorher stand die Anwendung auf vier Stellen, ohne dass das
     * je ausdruecklich entschieden worden waere -- die Zahl kam mit dem
     * ersten Kaufformular aus dem C#-Vorgaenger. Folge: Beim Bearbeiten
     * eines Eintrags wurde das Feld mit vier Stellen befuellt, und Speichern
     * schnitt die fuenfte Stelle stillschweigend ab. Siehe ARCHITECTURE.md,
     * "Stueckzahl mit fuenf Nachkommastellen".
     *
     * Einzige Stelle, an der die Zahl steht: Validatoren, Eingabefelder und
     * alle Anzeigen laufen ueber diese Konstante bzw. formatVolume() und
     * formatVolumeForInput(). Kurse bleiben bei vier Stellen.
     */
    static constexpr int kVolumeDecimals = 5;

    /**
     * @brief Kurs einer Aktie, vier Nachkommastellen.
     *
     * Gilt auch fuer Groessen, die auf der Kurs-Skala liegen, ohne selbst
     * ein Kurs zu sein: die Differenz zweier Kurse (Vortagsentwicklung je
     * Aktie) und die Dividende je Anteil. Beide stehen in denselben
     * Gleichungen wie ein Kurs und muessen deshalb dieselbe Genauigkeit
     * haben, sonst geht die Zeile nicht auf.
     */
    static QString formatPrice(double value)
    {
        return QLocale().toString(value, 'f', 4);
    }

    /**
     * @brief Geldbetrag fuer die ANZEIGE, zwei Nachkommastellen.
     *
     * Summen, Gebuehren, Steuern, Depot- und Kurswerte. Nicht fuer Kurse --
     * dafuer gibt es formatPrice(), siehe dort.
     *
     * Zusammengezogen am 09.09.2026 aus fuenf zeichengleichen `formatMoney()`
     * in `ViewBuyEdit`, `ViewSaleEdit`, `ViewDividendEdit`,
     * `ViewBrokerageEdit` und `ViewShareEdit`, dazu den Lambdas in
     * `ViewShareDetails` und den freien Funktionen in
     * `PresenterShareDetails`. Siehe ARCHITECTURE.md,
     * "formatMoney/formatVolume lagen je View doppelt vor".
     */
    static QString formatMoney(double value)
    {
        return QLocale().toString(value, 'f', 2);
    }

    /**
     * @brief Stueckzahl fuer die ANZEIGE, kVolumeDecimals (fuenf)
     * Nachkommastellen.
     *
     * Bruchstuecke entstehen bei Splits und bei Fondsanteilen; zwei Stellen
     * genuegen dafuer nicht. Genau dieser Fall war der Anlass fuer die
     * Zusammenlegung: `PresenterShareDetails` hatte ein eigenes
     * `formatVolume()`, das jahrelang auf ZWEI Stellen stand, waehrend alle
     * anderen vier zeigten -- in einer Box, die "Anteile mal Kurs ergibt
     * Bestandswert" rechnet.
     */
    static QString formatVolume(double value)
    {
        return QLocale().toString(value, 'f', kVolumeDecimals);
    }

    /**
     * @brief Prozentwert fuer die ANZEIGE, zwei Nachkommastellen.
     *
     * Ohne Prozentzeichen -- das haengt die Aufrufstelle an, wie bei den
     * uebrigen Funktionen dieser Klasse auch.
     */
    static QString formatPercent(double value)
    {
        return QLocale().toString(value, 'f', 2);
    }

    /**
     * @brief Zahl fuer ein EINGABEFELD, ohne Tausendertrennzeichen.
     *
     * Gegenstueck zu den uebrigen Funktionen dieser Klasse, die fuer die
     * ANZEIGE formatieren. In einer Tabelle ist das Gruppierungszeichen eine
     * Lesehilfe; in einem Feld, in das der Benutzer hineintippt, ist es ein
     * Fremdkoerper -- er selbst schreibt es nicht, und seit 1.21.6 kann er
     * es dort auch gar nicht mehr eingeben (siehe NumericFieldValidator.h,
     * RejectGroupSeparator).
     *
     * Genau daraus folgt der Zwang: was die Anwendung selbst in ein
     * Eingabefeld schreibt, muss auch das sein, was der Benutzer dort
     * eintippen koennte. Sonst waere der von ihr geschriebene Text fuer den
     * eigenen Validator ungueltig, und QLineEdit wuerde ihn beim Verlassen
     * des Feldes ueber fixup() anfassen -- dieselbe Mechanik, die aus
     * "20.02" einmal "2,00E+03" gemacht hat.
     *
     * @param value     Der Wert.
     * @param decimals  Nachkommastellen: 2 fuer Geldbetraege, 4 fuer Kurse
     *                  und Devisenkurse, kVolumeDecimals fuer Stueckzahlen
     *                  (dafuer gibt es formatVolumeForInput()).
     */
    static QString formatForInput(double value, int decimals)
    {
        QLocale loc;
        loc.setNumberOptions(QLocale::OmitGroupSeparator);
        return loc.toString(value, 'f', decimals);
    }

    /**
     * @brief Stueckzahl fuer ein Eingabefeld, kVolumeDecimals (fuenf)
     * Nachkommastellen, ohne Tausendertrennzeichen.
     *
     * Befuellt die Stueckzahlfelder von Kauf, Verkauf, Dividende und "Aktie
     * hinzufuegen" -- beim Bearbeiten ebenso wie beim Zuruecksetzen
     * (formatVolumeForInput(0.0) ergibt "0,00000"). Bis 21.12.2026 stand
     * hier formatForInput(value, 4): Wer einen Eintrag mit fuenf Stellen
     * oeffnete und speicherte, kuerzte ihn auf vier.
     */
    static QString formatVolumeForInput(double value)
    {
        return formatForInput(value, kVolumeDecimals);
    }

    /**
     * @brief Kurs fuer ein Eingabefeld, vier Nachkommastellen, ohne
     * Tausendertrennzeichen.
     *
     * Seit 1.21.6 nur noch die benannte Kurz-Schreibweise fuer
     * formatForInput(value, 4). Die Funktion entstand am 06.09.2026 als
     * Einzelfall-Umgehung fuer den Preis am Auszahlungstag; mit der
     * Umstellung ALLER editierbaren Zahlenfelder ist daraus die Regel
     * geworden.
     */
    static QString formatPriceForInput(double value)
    {
        return formatForInput(value, 4);
    }

    /**
     * @brief Devisenkurs (Umrechnungsverhaeltnis), vier Nachkommastellen.
     *
     * Bewusst eine eigene Funktion, obwohl sie heute dasselbe liefert wie
     * formatPrice(): ein Devisenkurs ist fachlich etwas anderes als ein
     * Aktienkurs (Nessies Vorgabe, 05.09.2026). Aendert sich spaeter eine
     * der beiden Konventionen, zieht die andere nicht ungewollt mit.
     */
    static QString formatExchangeRate(double value)
    {
        // Ohne Tausendertrennzeichen (08.09.2026): der einzige Aufrufer ist
        // das Eingabefeld "Devisenkurs" im Dividendenformular. Kurse
        // jenseits von 1.000 sind selten, aber es gibt sie -- der
        // indonesische Rupiah etwa.
        return formatForInput(value, 4);
    }
};
