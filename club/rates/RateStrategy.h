#pragma once

#include <QDateTime>

class RateStrategy
{
public:
    virtual ~RateStrategy() = default;

    // Returns cost for interval [start, end].
    // start/end must be valid and end >= start.
    virtual double costForInterval(const QDateTime &start, const QDateTime &end) const = 0;
};
