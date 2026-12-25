// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
#pragma once

#include "../models/BuyObject.h"
#include "../models/SaleObject.h"
#include "../models/ShareSplitObject.h"

#include <QDate>
#include <QList>
#include <QString>
#include <QStringList>

/**
 * @brief Ergebnis der Stückzahl-Plausibilitätsprüfung einer Dividende.
 *
 * `expectedVolume` und `enteredVolume` liegen beide in der BELEG-SKALA DES
 * EX-TAGS vor — siehe `DividendVolumeChecker` für die Begründung.
 */
struct DividendVolumeCheckResult
{
    /**
     * @brief false, wenn die Prüfung mangels Daten gar nicht möglich ist.
     *
     * Drei Fälle: kein (gültiger) Ex-Tag, keine Depotnummer, oder für die
     * Aktie ist überhaupt kein Kauf erfasst. In allen dreien bleiben
     * `expectedVolume`/`matches` bedeutungslos und der Aufruf darf NICHT als
     * Abweichung gewertet werden.
     */
    bool   checkable      = false;

    /// true, wenn `enteredVolume` innerhalb der Toleranz zu `expectedVolume` passt.
    bool   matches        = true;

    /// Errechneter Bestand im gewählten Depot am Ex-Tag, Beleg-Skala des Ex-Tags.
    double expectedVolume = 0.0;

    /// Die im Formular eingetragene Stückzahl, unverändert durchgereicht.
    double enteredVolume  = 0.0;

    /// Anzahl der in die Rechnung eingegangenen Käufe bzw. Verkäufe.
    int    consideredBuys  = 0;
    int    consideredSales = 0;

    /**
     * @brief Depotnummern, unter denen Käufe dieser Aktie liegen, die NICHT
     * das gewählte Depot sind — getrimmt, ohne Dubletten, sortiert.
     *
     * Diagnose seit 18.09.2026: bei "0 Käufe berücksichtigt" sagte die
     * Meldung bisher nicht, warum. Genau das war beim Bugfix "Depotnummern im
     * alten Format (Nummer - Bank)" der Fall — die Käufe lagen alle unter
     * "8006189848 - ING diba", gewählt war "8006189848". Eine leere
     * Depotnummer erscheint als leerer String. Nur gefüllt, wenn
     * `checkable == true`.
     */
    QStringList otherDepotNumbers;

    /// Käufe des GEWÄHLTEN Depots mit Datum am oder nach dem Ex-Tag — sie
    /// zählen nach der Stichtagsregel nicht mit (Diagnose seit 18.09.2026).
    int    buysOnOrAfterExDate = 0;

    /**
     * @brief Anzahl und Stückzahl der Käufe des gewählten Depots GENAU am
     * Ex-Tag (Beleg-Skala des Ex-Tags).
     *
     * Grundlage der zweiten Stufe der Prüfung (Nessie, 23.12.2026): Manche
     * Fonds und ETFs lassen am Ex-Tag gekaufte Anteile noch an der
     * Ausschüttung teilnehmen, ebenso eine am Morgen des Ex-Tags erteilte
     * Order. Nur gefüllt, wenn `checkable == true`.
     */
    int    exDateBuys       = 0;
    double exDateBuysVolume = 0.0;

    /**
     * @brief true, wenn die Stückzahl erst MIT den Käufen am Ex-Tag passt.
     *
     * Dann ist auch `matches` true — die Käufe am Ex-Tag sind dann wohl in
     * die Ausschüttung eingeflossen. Der Aufrufer kann das als Hinweis
     * nennen.
     */
    bool   matchesWithExDateBuys = false;

    /// enteredVolume − expectedVolume (positiv = es wurde zu viel eingetragen).
    double deviation() const { return enteredVolume - expectedVolume; }
};

/**
 * @brief Prüft, ob die bei einer Dividende eingetragene Stückzahl zum
 * tatsächlich gehaltenen Bestand des jeweiligen Depots am Ex-Tag passt.
 *
 * Zustandslos und vollständig datenbankfrei — Käufe, Verkäufe und Splits
 * kommen als Parameter herein, gleicher Stil wie `ShareSplitAdjuster`,
 * `SaleFifoAllocator` und `SplitPriceJumpDetector`. Phase 3 der
 * Ex-Tag-Behandlung, siehe ARCHITECTURE.md, "Plausibilitätsprüfung der
 * Dividenden-Stückzahl".
 *
 * ### Warum der Ex-Tag und nicht der Zahltag
 *
 * Die Bank schüttet auf den Bestand aus, der am Ex-Tag bestand — nicht auf
 * den am Zahltag. Zwischen beiden liegen typischerweise Tage bis Wochen, in
 * denen zugekauft oder verkauft worden sein kann. Das Formularfeld heisst
 * zwar "Anteile am Auszahlungstag", die Zahl auf der Abrechnung ist aber die
 * Ex-Tag-Stückzahl; deshalb ist der Ex-Tag die richtige Bezugsgrösse.
 *
 * ### Stichtagsregel: ECHT VOR dem Ex-Tag
 *
 * Der Ex-Tag ist der erste Handelstag, an dem die Aktie OHNE Dividenden-
 * anspruch gehandelt wird. Wer am Ex-Tag kauft, bekommt die Dividende also
 * nicht mehr; wer am Ex-Tag verkauft, bekommt sie noch. Gezählt werden
 * deshalb Käufe und Verkäufe mit einem Datum ECHT VOR dem Ex-Tag
 * (`< exDate`), nicht `<= exDate`.
 *
 * ### Zweite Stufe: Käufe am Ex-Tag (23.12.2026)
 *
 * Passt die Stückzahl nach der Stichtagsregel nicht, prüft check() als
 * Nächstes, ob Käufe des Depots GENAU am Ex-Tag die Differenz erklären
 * (eingetragen = Bestand vor dem Ex-Tag + Käufe am Ex-Tag, innerhalb der
 * Toleranz). Dann gilt die Stückzahl als passend
 * (`matchesWithExDateBuys`). Anlass (Nessie, 23.12.2026): ein
 * Fonds-Sparplan mit Ausführungstag gleich Ex-Tag (15.12.2023), dessen
 * Anteile auf der Ausschüttung mitgezählt waren. Manche Fonds und ETFs
 * lassen am Ex-Tag gekaufte Anteile noch teilnehmen, ebenso kann eine am
 * Morgen des Ex-Tags erteilte Order einfliessen. Erklären auch die Käufe am
 * Ex-Tag die Differenz nicht, ist der Bestand fehlerhaft. Die Stichtagsregel
 * selbst bleibt unverändert der erste Massstab; holdingsAtExDate() zählt
 * weiterhin nur Käufe ECHT VOR dem Ex-Tag.
 *
 * @note Das unterscheidet sich bewusst von `ShareSplitAdjuster::volumeFactor()`,
 * wo der Stichtag selbst noch zur alten Skala zählt. Beides ist jeweils
 * fachlich richtig: dort geht es um die Stückelung eines Belegs, hier um die
 * Dividendenberechtigung.
 *
 * ### Skalen
 *
 * Käufe und Verkäufe liegen jeweils in der Beleg-Skala IHRES EIGENEN Datums
 * vor. Liegt zwischen einem Kauf und dem Ex-Tag ein Split, sind das zwei
 * verschiedene Skalen — ein direktes Aufsummieren wäre dann genau um den
 * Split-Faktor falsch (derselbe Fallstrick wie in `SaleFifoAllocator`). Die
 * Summe wird deshalb über `ShareSplitAdjuster::adjustedVolume()` auf die
 * heutige Skala gebildet und am Ende über `ShareSplitAdjuster::belegVolume()`
 * auf die Beleg-Skala DES EX-TAGS zurückgerechnet — denn genau in dieser
 * Skala steht die Stückzahl auf der Dividendenabrechnung, und genau die trägt
 * der Benutzer ins Formular ein.
 *
 * Ohne Splits liefert `ShareSplitAdjuster` überall den Faktor 1,0; die
 * Rechnung ist dann eine schlichte Summe.
 */
class DividendVolumeChecker
{
public:
    DividendVolumeChecker() = delete;

    /**
     * @brief Toleranz beim Vergleich (absolut, in Stück).
     *
     * Die Eingabefelder der Anwendung führen fünf Nachkommastellen (wie die
     * Belege); eine aus einem Reverse-Split stammende Drittel-Stückzahl ist
     * daher gerundet erfasst (33,33333 statt 33,333333…). 1e-5 fängt genau
     * diese Rundung ab und ist gleichzeitig weit unterhalb jeder Abweichung,
     * die fachlich etwas bedeutet.
     *
     * Bis v1.41.1 stand hier 1e-4 (vier Nachkommastellen). Umgestellt
     * 25.12.2026, nachdem die Reparatur aus den Belegen die Stückzahlen der
     * Datenbank auf fünf Stellen gebracht hatte — vorher hätte die engere
     * Toleranz jeden noch gekürzten Altbestand als Abweichung gemeldet.
     */
    static constexpr double kVolumeTolerance = 1e-5;

    /**
     * @brief Bestand des Depots @p depotNumber am Ex-Tag, Beleg-Skala des Ex-Tags.
     *
     * @param buys        Alle Käufe der Aktie (alle Depots).
     * @param sales       Alle Verkäufe der Aktie (alle Depots).
     * @param splits      Alle Splits der Aktie.
     * @param depotNumber Depot, auf das gefiltert wird (getrimmt verglichen).
     * @param exDate      Ex-Tag der Dividende.
     * @param outBuys     Optional: Anzahl berücksichtigter Käufe.
     * @param outSales    Optional: Anzahl berücksichtigter Verkäufe.
     * @return Bestand in Stück; kann rechnerisch negativ werden, wenn die
     *         erfasste Historie unvollständig ist (wird NICHT auf 0 gekappt,
     *         damit der Aufrufer die Unstimmigkeit sieht statt sie zu
     *         verschlucken).
     */
    static double holdingsAtExDate(const QList<BuyObject>&        buys,
                                   const QList<SaleObject>&       sales,
                                   const QList<ShareSplitObject>& splits,
                                   const QString&                 depotNumber,
                                   const QDate&                   exDate,
                                   int* outBuys  = nullptr,
                                   int* outSales = nullptr);

    /**
     * @brief Vergleicht @p enteredVolume mit dem Bestand am Ex-Tag.
     *
     * @param enteredVolume Im Formular eingetragene Stückzahl.
     * @param exDate        Ex-Tag der Dividende.
     * @param depotNumber   Gewähltes Depot.
     * @param buys          Alle Käufe der Aktie (alle Depots).
     * @param sales         Alle Verkäufe der Aktie (alle Depots).
     * @param splits        Alle Splits der Aktie.
     * @return Ergebnis; `checkable == false`, wenn die Prüfung mangels Daten
     *         nicht möglich ist (siehe `DividendVolumeCheckResult::checkable`).
     */
    static DividendVolumeCheckResult check(double                         enteredVolume,
                                           const QDate&                   exDate,
                                           const QString&                 depotNumber,
                                           const QList<BuyObject>&        buys,
                                           const QList<SaleObject>&       sales,
                                           const QList<ShareSplitObject>& splits);
};
