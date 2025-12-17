#pragma once

#include <QDateTime>
#include <QSqlDatabase>

class ReportManager
{
public:
    explicit ReportManager(const QSqlDatabase &db);

    double income(const QDateTime &from, const QDateTime &to) const;
    double utilizationPercent(const QDateTime &from, const QDateTime &to) const;

private:
    QSqlDatabase m_db;
};
