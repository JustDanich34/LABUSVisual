#include "ReportManager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QtMath>

ReportManager::ReportManager(const QSqlDatabase &db)
    : m_db(db)
{
}

double ReportManager::income(const QDateTime &from, const QDateTime &to) const
{
    if (!from.isValid() || !to.isValid() || to <= from)
        return 0.0;

    QSqlQuery q(m_db);
    q.prepare(
        "SELECT COALESCE(SUM(final_cost),0) AS total "
        "FROM sessions "
        "WHERE status='completed' "
        "  AND actual_end IS NOT NULL "
        "  AND actual_end >= ? AND actual_end <= ?"
    );
    q.addBindValue(from.toString(Qt::ISODate));
    q.addBindValue(to.toString(Qt::ISODate));

    if (!q.exec() || !q.next())
        return 0.0;

    return q.value("total").toDouble();
}

static qint64 overlapSeconds(const QDateTime &aStart, const QDateTime &aEnd, const QDateTime &bStart, const QDateTime &bEnd)
{
    const QDateTime start = (aStart > bStart) ? aStart : bStart;
    const QDateTime end = (aEnd < bEnd) ? aEnd : bEnd;
    if (!start.isValid() || !end.isValid() || end <= start)
        return 0;
    return start.secsTo(end);
}

double ReportManager::utilizationPercent(const QDateTime &from, const QDateTime &to) const
{
    if (!from.isValid() || !to.isValid() || to <= from)
        return 0.0;

    // Fleet size
    int computersCount = 0;
    {
        QSqlQuery q(m_db);
        if (q.exec("SELECT COUNT(*) AS cnt FROM computers") && q.next())
            computersCount = q.value("cnt").toInt();
    }
    if (computersCount <= 0)
        return 0.0;

    const qint64 periodSecs = from.secsTo(to);
    if (periodSecs <= 0)
        return 0.0;

    // Sessions that started and occupy time (active/completed)
    QSqlQuery q(m_db);
    q.prepare(
        "SELECT actual_start, actual_end, status "
        "FROM sessions "
        "WHERE actual_start IS NOT NULL "
        "  AND status IN ('active','completed') "
        "  AND actual_start < ? "
        "  AND (actual_end IS NULL OR actual_end > ?)"
    );
    q.addBindValue(to.toString(Qt::ISODate));
    q.addBindValue(from.toString(Qt::ISODate));

    if (!q.exec())
        return 0.0;

    qint64 occupiedSecs = 0;
    const QDateTime now = QDateTime::currentDateTime();

    while (q.next()) {
        QDateTime s = QDateTime::fromString(q.value("actual_start").toString(), Qt::ISODate);
        QString endStr = q.value("actual_end").toString();
        QDateTime e;
        if (endStr.isEmpty())
            e = now;
        else
            e = QDateTime::fromString(endStr, Qt::ISODate);

        if (!s.isValid() || !e.isValid())
            continue;
        occupiedSecs += overlapSeconds(s, e, from, to);
    }

    const double capacity = static_cast<double>(computersCount) * static_cast<double>(periodSecs);
    const double util = (capacity <= 0.0) ? 0.0 : (static_cast<double>(occupiedSecs) / capacity) * 100.0;

    return qBound(0.0, util, 100.0);
}
