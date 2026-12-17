// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "ExchangeCatalog.h"

#include "../config/AppSettings.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QSaveFile>
#include <QStringList>

namespace {

QString trCatalog(const char* text)
{
    return QCoreApplication::translate("ExchangeCatalog", text);
}

} // namespace

ExchangeCatalog& ExchangeCatalog::instance()
{
    static ExchangeCatalog catalog;
    return catalog;
}

QString ExchangeCatalog::defaultFilePath()
{
    const QString settings = AppSettings::instance().settingsPath();
    if (settings.isEmpty())
        return {};
    return QFileInfo(settings).absoluteDir().filePath(fileName());
}

void ExchangeCatalog::setFilePath(const QString& path)
{
    m_filePath = path;
    m_loaded   = false;
    m_entries.clear();
    m_fetchedAt = QDateTime();
}

QString ExchangeCatalog::filePath() const
{
    return m_filePath.isEmpty() ? defaultFilePath() : m_filePath;
}

bool ExchangeCatalog::fileExists() const
{
    const QString path = filePath();
    return !path.isEmpty() && QFileInfo::exists(path);
}

bool ExchangeCatalog::save(const QList<Entry>& entries, const QDateTime& fetchedAt)
{
    const QString path = filePath();
    if (path.isEmpty())
        return false;

    QJsonArray array;
    for (const Entry& entry : entries) {
        QJsonObject obj;
        obj.insert(QStringLiteral("Code"),         entry.code);
        obj.insert(QStringLiteral("Name"),         entry.name);
        obj.insert(QStringLiteral("OperatingMIC"), entry.operatingMic);
        obj.insert(QStringLiteral("Country"),      entry.country);
        obj.insert(QStringLiteral("Currency"),     entry.currency);
        array.append(obj);
    }
    QJsonObject root;
    root.insert(QStringLiteral("fetchedAt"),
                fetchedAt.toUTC().toString(Qt::ISODateWithMs));
    root.insert(QStringLiteral("exchanges"), array);

    // QSaveFile: eine halb geschriebene Datei ersetzt nie die alte.
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        qWarning() << "[ExchangeCatalog] Kann nicht schreiben:" << path << file.errorString();
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        qWarning() << "[ExchangeCatalog] Speichern fehlgeschlagen:" << path << file.errorString();
        return false;
    }

    m_entries    = entries;
    m_fetchedAt  = fetchedAt.toUTC();
    m_loaded     = true;
    m_loadedPath = path;
    return true;
}

bool ExchangeCatalog::reload()
{
    m_loaded     = true;
    m_loadedPath = filePath();
    m_entries.clear();
    m_fetchedAt = QDateTime();

    QFile file(filePath());
    if (filePath().isEmpty() || !file.open(QIODevice::ReadOnly))
        return false;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return false;

    const QJsonObject root = doc.object();
    m_fetchedAt = QDateTime::fromString(root.value(QStringLiteral("fetchedAt")).toString(),
                                        Qt::ISODateWithMs);
    const QJsonArray array = root.value(QStringLiteral("exchanges")).toArray();
    for (const QJsonValue& value : array) {
        const QJsonObject obj = value.toObject();
        Entry entry;
        entry.code         = obj.value(QStringLiteral("Code")).toString();
        entry.name         = obj.value(QStringLiteral("Name")).toString();
        entry.operatingMic = obj.value(QStringLiteral("OperatingMIC")).toString();
        entry.country      = obj.value(QStringLiteral("Country")).toString();
        entry.currency     = obj.value(QStringLiteral("Currency")).toString();
        if (!entry.code.isEmpty())
            m_entries.append(entry);
    }
    return true;
}

void ExchangeCatalog::ensureLoaded() const
{
    // Auch nach einem Wechsel der INI (anderer Ordner) neu lesen.
    if (!m_loaded || m_loadedPath != filePath())
        const_cast<ExchangeCatalog*>(this)->reload();
}

int ExchangeCatalog::size() const
{
    ensureLoaded();
    return m_entries.size();
}

QDateTime ExchangeCatalog::fetchedAt() const
{
    ensureLoaded();
    return m_fetchedAt;
}

const ExchangeCatalog::Entry* ExchangeCatalog::find(const QString& code) const
{
    ensureLoaded();
    const QString wanted = code.trimmed();
    for (const Entry& entry : m_entries) {
        if (entry.code.compare(wanted, Qt::CaseInsensitive) == 0)
            return &entry;
    }
    return nullptr;
}

QString ExchangeCatalog::exchangeLabel(const QString& code) const
{
    if (const Entry* entry = find(code)) {
        if (!entry->name.isEmpty())
            return entry->name;
    }
    if (size() == 0)
        return trCatalog("%1 (Börsenliste nicht geladen)").arg(code);
    return trCatalog("%1 (nicht in der Börsenliste)").arg(code);
}

QString ExchangeCatalog::tickerTooltip(const ShareTicker& ticker) const
{
    QStringList lines;
    lines << ticker.symbol();
    lines << trCatalog("Börse: %1").arg(exchangeLabel(ticker.exchange));

    QStringList details;
    if (!ticker.currency.isEmpty())
        details << trCatalog("Währung: %1").arg(ticker.currency);
    if (!ticker.type.isEmpty())
        details << trCatalog("Art: %1").arg(ticker.type);
    if (!details.isEmpty())
        lines << details.join(QStringLiteral(" · "));

    if (ticker.previousCloseDate.isValid()) {
        const QLocale german(QLocale::German, QLocale::Germany);
        lines << trCatalog("Letzter Schlusskurs: %1 (%2)")
                     .arg(german.toString(ticker.previousClose, 'f', 2),
                          german.toString(ticker.previousCloseDate, QStringLiteral("dd.MM.yyyy")));
    }
    return lines.join(QLatin1Char('\n'));
}

QString ExchangeCatalog::statusText() const
{
    if (size() == 0)
        return trCatalog("Börsenliste: nicht geladen — die Tooltips zeigen nur die Börsencodes.");
    const QString stand = m_fetchedAt.isValid()
        ? m_fetchedAt.toLocalTime().toString(QStringLiteral("dd.MM.yyyy"))
        : trCatalog("unbekannt");
    return trCatalog("Börsenliste: %1 Börsen, Stand %2").arg(size()).arg(stand);
}
