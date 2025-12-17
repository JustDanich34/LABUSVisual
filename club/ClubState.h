#pragma once

#include <QObject>
#include <QTimer>

#include "club/data/ClubRepository.h"
#include "club/data/DatabaseManager.h"
#include "club/models/Computer.h"
#include "club/models/Rate.h"
#include "club/models/Session.h"
#include "club/models/User.h"
#include "club/reports/ReportManager.h"

class ClubState : public QObject
{
    Q_OBJECT
public:
    explicit ClubState(QObject *parent = nullptr);

    bool init(QString *error = nullptr);

    // Auth
    const User &currentUser() const { return m_currentUser; }
    bool isLoggedIn() const { return m_currentUser.id >= 0; }

    bool registerClient(const QString &username, const QString &password, QString *error = nullptr);
    bool login(const QString &username, const QString &password, QString *error = nullptr);
    void logout();

    // Data access
    const QList<Computer> &computers() const { return m_computers; }
    const QList<Rate> &rates() const { return m_rates; }

    // Sessions for current user (client) or all sessions (admin pages call their own loaders)
    const QList<Session> &sessionsForCurrentUser() const { return m_sessionsForCurrentUser; }

    // Load/refresh
    bool reloadComputers(QString *error = nullptr);
    bool reloadRates(QString *error = nullptr);
    bool reloadSessionsForCurrentUser(QString *error = nullptr);
    bool reloadAdminQueues(QString *error = nullptr);

    const QList<Session> &pendingSessions() const { return m_pendingSessions; }
    const QList<Session> &confirmedSessions() const { return m_confirmedSessions; }
    const QList<Session> &activeSessions() const { return m_activeSessions; }

    // Operations
    bool addComputer(int number, QString *error = nullptr);
    bool deleteComputer(int id, QString *error = nullptr);

    bool addRate(const Rate &rate, QString *error = nullptr);
    bool updateRate(const Rate &rate, QString *error = nullptr);
    bool deleteRate(int id, QString *error = nullptr);

    bool createBooking(int computerId, int rateId, const QDateTime &plannedStart, const QDateTime &plannedEnd, QString *error = nullptr);
    bool cancelBooking(int sessionId, QString *error = nullptr);

    // Admin
    bool confirmBooking(int sessionId, QString *error = nullptr);
    bool declineBooking(int sessionId, QString *error = nullptr);
    bool startSession(int sessionId, QString *error = nullptr);
    bool endSession(int sessionId, QString *error = nullptr);

    // Search/Reports
    QList<Session> searchSessions(const QString &clientNeedle,
                                 const QDateTime &from,
                                 const QDateTime &to,
                                 int computerNumberOrZero,
                                 QString *error = nullptr) const;

    double reportIncome(const QDateTime &from, const QDateTime &to) const;
    double reportUtilizationPercent(const QDateTime &from, const QDateTime &to) const;

signals:
    void authChanged();
    void computersChanged();
    void ratesChanged();

    void sessionsChanged();            // for current user
    void adminQueuesChanged();         // pending/confirmed/active

    // Observer: live cost updates for active sessions
    void sessionCostUpdated(int sessionId, double currentCost, qint64 elapsedSeconds);

private:
    void startCostTimer();
    void stopCostTimer();
    void tickCosts();

    double computeCurrentCost(const Session &s, const QDateTime &now, qint64 *elapsedSecondsOut = nullptr) const;

    DatabaseManager m_db;
    std::unique_ptr<ClubRepository> m_repo;
    std::unique_ptr<ReportManager> m_reports;

    User m_currentUser;

    QList<Computer> m_computers;
    QList<Rate> m_rates;

    QList<Session> m_sessionsForCurrentUser;

    // Admin lists
    QList<Session> m_pendingSessions;
    QList<Session> m_confirmedSessions;
    QList<Session> m_activeSessions;

    QTimer m_costTimer;
};
