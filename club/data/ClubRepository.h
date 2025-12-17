#pragma once

#include <QDateTime>
#include <QList>
#include <QSqlDatabase>
#include <QString>

#include "club/models/Computer.h"
#include "club/models/Rate.h"
#include "club/models/Session.h"
#include "club/models/User.h"

class ClubRepository
{
public:
    explicit ClubRepository(const QSqlDatabase &db);

    // Users
    bool createUser(const QString &username, const QString &passwordPlain, User::Role role, QString *error = nullptr);
    bool authenticate(const QString &username, const QString &passwordPlain, User *outUser, QString *error = nullptr);

    // Computers
    QList<Computer> listComputers(QString *error = nullptr) const;
    bool addComputer(int number, QString *error = nullptr);
    bool deleteComputer(int id, QString *error = nullptr);

    // Rates
    QList<Rate> listRates(QString *error = nullptr) const;
    bool addRate(const Rate &rate, QString *error = nullptr);
    bool updateRate(const Rate &rate, QString *error = nullptr);
    bool deleteRate(int id, QString *error = nullptr);

    // Sessions
    bool createBooking(int userId, int computerId, int rateId, const QDateTime &plannedStart, const QDateTime &plannedEnd, QString *error = nullptr);
    bool setSessionStatus(int sessionId, Session::Status status, QString *error = nullptr);
    bool startSessionNow(int sessionId, QString *error = nullptr);
    bool endSessionNow(int sessionId, double finalCost, QString *error = nullptr);

    QList<Session> listSessionsForUser(int userId, QString *error = nullptr) const;
    QList<Session> listSessionsByStatuses(const QList<Session::Status> &statuses, QString *error = nullptr) const;

    // Search
    QList<Session> searchSessions(const QString &clientNeedle,
                                 const QDateTime &from,
                                 const QDateTime &to,
                                 int computerNumberOrZero,
                                 QString *error = nullptr) const;

    // Helpers
    bool isComputerFreeForInterval(int computerId, const QDateTime &from, const QDateTime &to, QString *error = nullptr) const;

private:
    QSqlDatabase m_db;
};
