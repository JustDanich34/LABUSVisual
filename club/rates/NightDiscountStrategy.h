#pragma once

#include "RateStrategy.h"

class NightDiscountStrategy final : public RateStrategy
{
public:
    NightDiscountStrategy(double pricePerHour, double nightMultiplier = 0.8)
        : pricePerHour(pricePerHour)
        , nightMultiplier(nightMultiplier)
    {
    }

    double costForInterval(const QDateTime &start, const QDateTime &end) const override;

private:
    double pricePerHour;
    double nightMultiplier;
};
