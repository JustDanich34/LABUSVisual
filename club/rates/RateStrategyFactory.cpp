#include "RateStrategyFactory.h"

#include <QJsonDocument>
#include <QJsonObject>

#include "NightDiscountStrategy.h"
#include "SimpleRateStrategy.h"

std::unique_ptr<RateStrategy> RateStrategyFactory::create(const Rate &rate)
{
    const QString t = rate.type.trimmed().toLower();

    if (t == "night_discount") {
        double mult = 0.8;
        const QByteArray raw = rate.paramsJson.toUtf8();
        const QJsonDocument doc = QJsonDocument::fromJson(raw);
        if (doc.isObject()) {
            const QJsonObject o = doc.object();
            if (o.contains("nightMultiplier"))
                mult = o.value("nightMultiplier").toDouble(0.8);
        }
        return std::make_unique<NightDiscountStrategy>(rate.pricePerHour, mult);
    }

    // default
    return std::make_unique<SimpleRateStrategy>(rate.pricePerHour);
}
