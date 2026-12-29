// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#include "DailyValuesCurrency.h"

#include "CurrencyConverter.h"
#include "IsinValidator.h"
#include "TickerCatalog.h"
#include "../repositories/ShareRepository.h"
#include "../repositories/ShareTickerRepository.h"

namespace {

// Anbieter der Ticker-Liste, derselbe Wert wie TickerListUpdater::kProvider.
// Bewusst nicht über dessen Header: der zieht den Parser nach, den diese
// Klasse sonst nicht braucht.
QString tickerProvider() { return QStringLiteral("EODHD"); }

} // namespace

QString DailyValuesCurrency::storedForm(const QString& currency)
{
    const QString code = currency.trimmed();
    return CurrencyConverter::isEuro(code) ? QString() : code;
}

bool DailyValuesCurrency::usesEodhdTicker(const ShareObject& share)
{
    return share.dailyValuesParsingType() == ShareParsingType::ApiEodhd
        && !share.dailyValuesSymbol().trimmed().isEmpty();
}

QString DailyValuesCurrency::fromTickerList(const ShareObject& share, bool* known)
{
    if (known)
        *known = false;
    if (!usesEodhdTicker(share) || !IsinValidator::isValid(share.isin()))
        return {};

    const QList<ShareTicker> tickers = ShareTickerRepository().findByIsin(
        tickerProvider(), IsinValidator::normalized(share.isin()));
    const QString listed = TickerCatalog::currencyOf(tickers, share.dailyValuesSymbol());
    if (listed.isEmpty())
        return {};
    if (known)
        *known = true;
    return storedForm(listed);
}

QString DailyValuesCurrency::forSavedShare(const ShareObject& share, const QString& fallback)
{
    bool known = false;
    const QString listed = fromTickerList(share, &known);
    return known ? listed : storedForm(fallback);
}

DailyValuesCurrency::AssignResult DailyValuesCurrency::assignMissing()
{
    AssignResult result;
    ShareRepository repo;
    const QList<ShareObject> shares = repo.findAll();
    for (const ShareObject& share : shares) {
        if (!usesEodhdTicker(share) || !share.dailyValuesCurrency().trimmed().isEmpty())
            continue;

        bool known = false;
        const QString currency = fromTickerList(share, &known);
        if (!known) {
            result.unknown << share.name();
            continue;
        }
        if (currency.isEmpty())
            continue;   // EUR: nichts umzurechnen, Spalte bleibt leer

        ShareObject changed = share;
        changed.setDailyValuesCurrency(currency);
        if (!repo.update(changed)) {
            result.ok = false;
            continue;
        }
        result.assigned << QStringLiteral("%1 (%2)").arg(share.name(), currency);
    }
    return result;
}
