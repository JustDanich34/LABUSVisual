#pragma once

#include "RateStrategy.h"

class SimpleRateStrategy final : public RateStrategy
{
public:
    explicit SimpleRateStrategy(double pricePerHour)
        : pricePerHour(pricePerHour)
    {
    }

    double costForInterval(const QDateTime &start, const QDateTime &end) const override;

private:
    double pricePerHour;
};
