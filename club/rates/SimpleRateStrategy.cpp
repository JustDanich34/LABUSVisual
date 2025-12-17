#include "SimpleRateStrategy.h"

#include <QtMath>

static qint64 ceilDiv(qint64 a, qint64 b)
{
    return (a + b - 1) / b;
}

double SimpleRateStrategy::costForInterval(const QDateTime &start, const QDateTime &end) const
{
    if (!start.isValid() || !end.isValid() || end < start)
        return 0.0;

    const qint64 secs = start.secsTo(end);
    const qint64 minutes = qMax<qint64>(1, ceilDiv(secs, 60));

    const double perMinute = pricePerHour / 60.0;
    return perMinute * static_cast<double>(minutes);
}
