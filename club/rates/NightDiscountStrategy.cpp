#include "NightDiscountStrategy.h"

#include <QtMath>

static bool isNight(const QTime &t)
{
    // Night: 22:00..23:59 and 00:00..07:59
    return (t >= QTime(22, 0)) || (t < QTime(8, 0));
}

double NightDiscountStrategy::costForInterval(const QDateTime &start, const QDateTime &end) const
{
    if (!start.isValid() || !end.isValid() || end < start)
        return 0.0;

    // Per-minute iteration (simple and reliable for course project)
    QDateTime cur = start;
    double total = 0.0;
    const double basePerMinute = pricePerHour / 60.0;

    while (cur < end) {
        QDateTime next = cur.addSecs(60);
        if (next > end)
            next = end;

        const bool night = isNight(cur.time());
        const double mult = night ? nightMultiplier : 1.0;
        total += basePerMinute * mult;

        cur = next;
    }

    // Round to kopeks
    return qRound64(total * 100.0) / 100.0;
}
