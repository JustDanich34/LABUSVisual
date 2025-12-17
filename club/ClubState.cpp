#include "ClubState.h"

#include "club/rates/RateStrategyFactory.h"

#include <QtMath>

ClubState::ClubState(QObject *parent)
    : QObject(parent)
    , m_db(this)
{
    m_costTimer.setInterval(1000);
    connect(&m_costTimer, &QTimer::timeout, this, &ClubState::tickCosts);
}

bool ClubState::init(QString *error)
{
    if (!m_db.open()) {
        if (error)
            *error = "Не удалось открыть SQLite базу";
        return false;
    }

    m_repo = std::make_unique<ClubRepository>(m_db.db());
    m_reports = std::make_unique<ReportManager>(m_db.db());

    // preload shared data
    QString err;
    if (!reloadComputers(&err) || !reloadRates(&err)) {
        if (error)
            *error = err;
        return false;
    }

    return true;
}

bool ClubState::registerClient(const QString &username, const QString &password, QString *error)
{
    if (!m_repo) {
        if (error)
            *error = "DB не инициализирована";
        return false;
    }

    const QString u = username.trimmed();
    if (u.size() < 3) {
        if (error)
            *error = "Имя пользователя слишком короткое";
        return false;
    }
    if (password.size() < 3) {
        if (error)
            *error = "Пароль слишком короткий";
        return false;
    }

    return m_repo->createUser(u, password, User::Role::Client, error);
}

bool ClubState::login(const QString &username, const QString &password, QString *error)
{
    if (!m_repo) {
        if (error)
            *error = "DB не инициализирована";
        return false;
    }

    User u;
    if (!m_repo->authenticate(username, password, &u, error))
        return false;

    m_currentUser = u;
    emit authChanged();

    QString err;
    reloadComputers(&err);
    reloadRates(&err);

    if (m_currentUser.role == User::Role::Client)
        reloadSessionsForCurrentUser(&err);

    if (m_currentUser.role == User::Role::Admin)
        reloadAdminQueues(&err);

    startCostTimer();
    return true;
}

void ClubState::logout()
{
    stopCostTimer();
    m_currentUser = User();
    m_sessionsForCurrentUser.clear();
    m_pendingSessions.clear();
    m_confirmedSessions.clear();
    m_activeSessions.clear();
    emit authChanged();
    emit sessionsChanged();
    emit adminQueuesChanged();
}

bool ClubState::reloadComputers(QString *error)
{
    if (!m_repo)
        return false;
    m_computers = m_repo->listComputers(error);
    emit computersChanged();
    return true;
}

bool ClubState::reloadRates(QString *error)
{
    if (!m_repo)
        return false;
    m_rates = m_repo->listRates(error);
    emit ratesChanged();
    return true;
}

bool ClubState::reloadSessionsForCurrentUser(QString *error)
{
    if (!m_repo)
        return false;
    if (m_currentUser.id < 0)
        return false;

    m_sessionsForCurrentUser = m_repo->listSessionsForUser(m_currentUser.id, error);
    emit sessionsChanged();
    return true;
}

bool ClubState::reloadAdminQueues(QString *error)
{
    if (!m_repo)
        return false;

    m_pendingSessions = m_repo->listSessionsByStatuses({Session::Status::Pending}, error);
    m_confirmedSessions = m_repo->listSessionsByStatuses({Session::Status::Confirmed}, error);
    m_activeSessions = m_repo->listSessionsByStatuses({Session::Status::Active}, error);

    emit adminQueuesChanged();
    return true;
}

bool ClubState::addComputer(int number, QString *error)
{
    if (!m_repo)
        return false;
    if (!m_repo->addComputer(number, error))
        return false;
    return reloadComputers(error);
}

bool ClubState::deleteComputer(int id, QString *error)
{
    if (!m_repo)
        return false;
    if (!m_repo->deleteComputer(id, error))
        return false;
    return reloadComputers(error);
}

bool ClubState::addRate(const Rate &rate, QString *error)
{
    if (!m_repo)
        return false;
    if (!m_repo->addRate(rate, error))
        return false;
    return reloadRates(error);
}

bool ClubState::updateRate(const Rate &rate, QString *error)
{
    if (!m_repo)
        return false;
    if (!m_repo->updateRate(rate, error))
        return false;
    return reloadRates(error);
}

bool ClubState::deleteRate(int id, QString *error)
{
    if (!m_repo)
        return false;
    if (!m_repo->deleteRate(id, error))
        return false;
    return reloadRates(error);
}

bool ClubState::createBooking(int computerId, int rateId, const QDateTime &plannedStart, const QDateTime &plannedEnd, QString *error)
{
    if (!m_repo)
        return false;
    if (m_currentUser.role != User::Role::Client) {
        if (error)
            *error = "Запись создаёт клиент";
        return false;
    }

    if (!m_repo->createBooking(m_currentUser.id, computerId, rateId, plannedStart, plannedEnd, error))
        return false;

    reloadSessionsForCurrentUser(error);
    return true;
}

bool ClubState::cancelBooking(int sessionId, QString *error)
{
    if (!m_repo)
        return false;
    if (m_currentUser.role != User::Role::Client)
        return false;

    if (!m_repo->setSessionStatus(sessionId, Session::Status::Cancelled, error))
        return false;

    return reloadSessionsForCurrentUser(error);
}

bool ClubState::confirmBooking(int sessionId, QString *error)
{
    if (!m_repo)
        return false;
    if (m_currentUser.role != User::Role::Admin)
        return false;

    if (!m_repo->setSessionStatus(sessionId, Session::Status::Confirmed, error))
        return false;

    return reloadAdminQueues(error);
}

bool ClubState::declineBooking(int sessionId, QString *error)
{
    if (!m_repo)
        return false;
    if (m_currentUser.role != User::Role::Admin)
        return false;

    if (!m_repo->setSessionStatus(sessionId, Session::Status::Declined, error))
        return false;

    return reloadAdminQueues(error);
}

bool ClubState::startSession(int sessionId, QString *error)
{
    if (!m_repo)
        return false;
    if (m_currentUser.role != User::Role::Admin)
        return false;

    if (!m_repo->startSessionNow(sessionId, error))
        return false;

    return reloadAdminQueues(error);
}

bool ClubState::endSession(int sessionId, QString *error)
{
    if (!m_repo)
        return false;
    if (m_currentUser.role != User::Role::Admin)
        return false;

    // Need current cost (computed at moment of ending)
    QList<Session> active = m_repo->listSessionsByStatuses({Session::Status::Active}, error);
    Session found;
    bool ok = false;
    for (const auto &s : active) {
        if (s.id == sessionId) {
            found = s;
            ok = true;
            break;
        }
    }
    if (!ok) {
        if (error)
            *error = "Активная сессия не найдена";
        return false;
    }

    qint64 elapsed = 0;
    const double cost = computeCurrentCost(found, QDateTime::currentDateTime(), &elapsed);

    if (!m_repo->endSessionNow(sessionId, cost, error))
        return false;

    return reloadAdminQueues(error);
}

QList<Session> ClubState::searchSessions(const QString &clientNeedle,
                                        const QDateTime &from,
                                        const QDateTime &to,
                                        int computerNumberOrZero,
                                        QString *error) const
{
    if (!m_repo)
        return {};
    return m_repo->searchSessions(clientNeedle, from, to, computerNumberOrZero, error);
}

double ClubState::reportIncome(const QDateTime &from, const QDateTime &to) const
{
    if (!m_reports)
        return 0.0;
    return m_reports->income(from, to);
}

double ClubState::reportUtilizationPercent(const QDateTime &from, const QDateTime &to) const
{
    if (!m_reports)
        return 0.0;
    return m_reports->utilizationPercent(from, to);
}

void ClubState::startCostTimer()
{
    if (!m_costTimer.isActive())
        m_costTimer.start();
}

void ClubState::stopCostTimer()
{
    if (m_costTimer.isActive())
        m_costTimer.stop();
}

double ClubState::computeCurrentCost(const Session &s, const QDateTime &now, qint64 *elapsedSecondsOut) const
{
    if (!s.actualStart.isValid()) {
        if (elapsedSecondsOut)
            *elapsedSecondsOut = 0;
        return 0.0;
    }

    const QDateTime end = now;
    qint64 elapsed = s.actualStart.secsTo(end);
    if (elapsed < 0)
        elapsed = 0;

    if (elapsedSecondsOut)
        *elapsedSecondsOut = elapsed;

    Rate r;
    r.id = s.rateId;
    r.name = s.rateName;
    r.type = s.rateType;
    r.pricePerHour = s.ratePricePerHour;
    r.paramsJson = s.rateParamsJson;

    const auto strat = RateStrategyFactory::create(r);
    return strat ? strat->costForInterval(s.actualStart, end) : 0.0;
}

void ClubState::tickCosts()
{
    if (!m_repo)
        return;

    QString err;
    const QList<Session> actives = m_repo->listSessionsByStatuses({Session::Status::Active}, &err);
    const QDateTime now = QDateTime::currentDateTime();

    for (const Session &s : actives) {
        qint64 elapsed = 0;
        const double cost = computeCurrentCost(s, now, &elapsed);
        emit sessionCostUpdated(s.id, cost, elapsed);
    }

    // Refresh lists sometimes (cheap for small DB, but not every tick)
    // We refresh admin queues and client sessions once per 5 seconds.
    static int counter = 0;
    counter = (counter + 1) % 5;
    if (counter == 0) {
        if (m_currentUser.role == User::Role::Admin)
            reloadAdminQueues(nullptr);
        if (m_currentUser.role == User::Role::Client)
            reloadSessionsForCurrentUser(nullptr);
    }
}
