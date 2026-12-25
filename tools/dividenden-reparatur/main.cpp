// MIT License
// Copyright (c) 2017 nessie1980 (nessie1980@gmx.de)
//
// spm-dividenden-reparatur — einmalige Reparatur aus den Belegen
// (21.12.2026, siehe ARCHITECTURE.md, offener Punkt "Reparatur aus den
// Belegen"):
//
//   - Ex-Tag und Depotnummer der Dividenden nachtragen, die vor dem
//     21.08.2026 erfasst wurden (nur leere Felder, nur aus dem Beleg),
//   - Stückzahlen von Kauf, Verkauf und Dividende gegen den Beleg prüfen
//     (fünfte Nachkommastelle) samt Folgeänderungen an volume_sold und
//     sale_buy_details.
//
// Eigenständiges Programm, kein Teil der Auslieferung. Wird nach der
// Reparatur wieder aus dem Repository entfernt.

#include "RepairWindow.h"

#include "core/SingleInstanceGuard.h"

#include <QApplication>
#include <QDir>
#include <QLocale>
#include <QMessageBox>
#include <QSettings>
#include <QStandardPaths>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    // Dieselben Namen wie die Hauptanwendung (app/main.cpp): Damit zeigt
    // QStandardPaths::AppConfigLocation auf denselben Ordner — dort liegen
    // settings.ini und die Sperrdatei des SingleInstanceGuard.
    app.setApplicationName(QStringLiteral("SharePortfolioManager"));
    app.setOrganizationName(QStringLiteral("BT"));

    // NumberParser und ValueFormatter arbeiten über QLocale(), wie in der
    // Hauptanwendung immer deutsch.
    QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));

    // Dieselbe Sperre wie die Hauptanwendung: Läuft sie, darf die Reparatur
    // nicht schreiben — und solange die Reparatur läuft, startet die
    // Hauptanwendung nicht.
    SingleInstanceGuard guard(
        SingleInstanceGuard::buildServerName(app.organizationName(), app.applicationName()));
    if (!guard.tryAcquire()) {
        QMessageBox::warning(nullptr, QObject::tr("Dividenden-Reparatur"),
            QObject::tr("Share Portfolio Manager läuft noch.\n"
                        "Bitte die Anwendung zuerst beenden und die Reparatur dann erneut starten."));
        return 1;
    }

    const QString configDir =
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    const QSettings settings(configDir + QStringLiteral("/settings.ini"), QSettings::IniFormat);

    const QString dbPath   = settings.value(QStringLiteral("General/PortfolioPath")).toString();
    const QString docRoot  = settings.value(QStringLiteral("Documents/RootPath")).toString();
    const QString xmlPath  = QDir(QCoreApplication::applicationDirPath())
                                 .filePath(QStringLiteral("Documents.xml"));

    RepairWindow window(dbPath, docRoot, xmlPath);
    window.setWindowTitle(window.windowTitle()
                          + QStringLiteral(" (%1)").arg(QStringLiteral(SPM_REPAIR_VERSION_STRING)));
    window.show();
    return app.exec();
}
