#pragma once

#include <QString>

class Rate
{
public:
    int id = -1;
    QString name;

    // Strategy selector. Examples: "simple", "night_discount"
    QString type;

    double pricePerHour = 0.0;

    // Optional strategy parameters as JSON string (can be empty)
    QString paramsJson;

    QString displayName() const
    {
        return QString("%1 (%2 ₽/час)").arg(name).arg(pricePerHour, 0, 'f', 0);
    }
};
