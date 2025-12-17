#include "ClubRepository.h"

#include <QCryptographicHash>
#include <QSqlError>
#include <QSqlQuery>
#include <QVariant>

static QString hashPassword(const QString &password)
{
    const QByteArray h = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(h.toHex());
}

ClubRepository::ClubRepository(const QSqlDatabase &db)
    : m_db(db)
{
}

bool ClubRepository::createUser(const QString &username, const QString &passwordPlain, User::Role role, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO users(username,password_hash,role,created_at) VALUES(?,?,?,datetime('now'))");
    q.addBindValue(username.trimmed());
    q.addBindValue(hashPassword(passwordPlain));
    q.addBindValue(User::roleToString(role));
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool ClubRepository::authenticate(const QString &username, const QString &passwordPlain, User *outUser, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("SELECT id, username, role, password_hash FROM users WHERE username = ?");
    q.addBindValue(username.trimmed());
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    if (!q.next()) {
        if (error)
            *error = "Пользователь не найден";
        return false;
    }

    const QString storedHash = q.value("password_hash").toString();
    const QString inputHash = hashPassword(passwordPlain);
    if (storedHash != inputHash) {
        if (error)
            *error = "Неверный пароль";
        return false;
    }

    if (outUser) {
        outUser->id = q.value("id").toInt();
        outUser->username = q.value("username").toString();
        outUser->role = User::roleFromString(q.value("role").toString());
    }

    return true;
}

QList<Computer> ClubRepository::listComputers(QString *error) const
{
    QList<Computer> out;
    QSqlQuery q(m_db);
    if (!q.exec("SELECT id, number FROM computers ORDER BY number ASC")) {
        if (error)
            *error = q.lastError().text();
        return out;
    }
    while (q.next()) {
        Computer c;
        c.id = q.value("id").toInt();
        c.number = q.value("number").toInt();
        out.append(c);
    }
    return out;
}

bool ClubRepository::addComputer(int number, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO computers(number) VALUES(?)");
    q.addBindValue(number);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool ClubRepository::deleteComputer(int id, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM computers WHERE id = ?");
    q.addBindValue(id);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

QList<Rate> ClubRepository::listRates(QString *error) const
{
    QList<Rate> out;
    QSqlQuery q(m_db);
    if (!q.exec("SELECT id, name, type, price_per_hour, params_json FROM rates ORDER BY id ASC")) {
        if (error)
            *error = q.lastError().text();
        return out;
    }
    while (q.next()) {
        Rate r;
        r.id = q.value("id").toInt();
        r.name = q.value("name").toString();
        r.type = q.value("type").toString();
        r.pricePerHour = q.value("price_per_hour").toDouble();
        r.paramsJson = q.value("params_json").toString();
        out.append(r);
    }
    return out;
}

bool ClubRepository::addRate(const Rate &rate, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO rates(name,type,price_per_hour,params_json) VALUES(?,?,?,?)");
    q.addBindValue(rate.name);
    q.addBindValue(rate.type);
    q.addBindValue(rate.pricePerHour);
    q.addBindValue(rate.paramsJson);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool ClubRepository::updateRate(const Rate &rate, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE rates SET name=?, type=?, price_per_hour=?, params_json=? WHERE id=?");
    q.addBindValue(rate.name);
    q.addBindValue(rate.type);
    q.addBindValue(rate.pricePerHour);
    q.addBindValue(rate.paramsJson);
    q.addBindValue(rate.id);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool ClubRepository::deleteRate(int id, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("DELETE FROM rates WHERE id=?");
    q.addBindValue(id);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool ClubRepository::isComputerFreeForInterval(int computerId, const QDateTime &from, const QDateTime &to, QString *error) const
{
    if (!from.isValid() || !to.isValid() || to <= from)
        return false;

    // Check overlap with sessions that can occupy a PC: confirmed/active
    QSqlQuery q(m_db);
    q.prepare(
        "SELECT COUNT(*) AS cnt "
        "FROM sessions "
        "WHERE computer_id = ? "
        "  AND status IN ('confirmed','active') "
        "  AND NOT (planned_end <= ? OR planned_start >= ?)"
    );
    q.addBindValue(computerId);
    q.addBindValue(from.toString(Qt::ISODate));
    q.addBindValue(to.toString(Qt::ISODate));

    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    if (!q.next())
        return false;

    return q.value("cnt").toInt() == 0;
}

bool ClubRepository::createBooking(int userId, int computerId, int rateId, const QDateTime &plannedStart, const QDateTime &plannedEnd, QString *error)
{
    if (!plannedStart.isValid() || !plannedEnd.isValid() || plannedEnd <= plannedStart) {
        if (error)
            *error = "Некорректный интервал";
        return false;
    }

    QString overlapErr;
    if (!isComputerFreeForInterval(computerId, plannedStart, plannedEnd, &overlapErr)) {
        if (error)
            *error = overlapErr.isEmpty() ? "Этот ПК уже занят на выбранное время" : overlapErr;
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare(
        "INSERT INTO sessions(user_id, computer_id, rate_id, planned_start, planned_end, status, created_at) "
        "VALUES(?,?,?,?,?,'pending',datetime('now'))"
    );
    q.addBindValue(userId);
    q.addBindValue(computerId);
    q.addBindValue(rateId);
    q.addBindValue(plannedStart.toString(Qt::ISODate));
    q.addBindValue(plannedEnd.toString(Qt::ISODate));

    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }

    return true;
}

bool ClubRepository::setSessionStatus(int sessionId, Session::Status status, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE sessions SET status=? WHERE id=?");
    q.addBindValue(Session::statusToString(status));
    q.addBindValue(sessionId);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool ClubRepository::startSessionNow(int sessionId, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE sessions SET status='active', actual_start=? WHERE id=?");
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    q.addBindValue(sessionId);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

bool ClubRepository::endSessionNow(int sessionId, double finalCost, QString *error)
{
    QSqlQuery q(m_db);
    q.prepare("UPDATE sessions SET status='completed', actual_end=?, final_cost=? WHERE id=?");
    q.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    q.addBindValue(finalCost);
    q.addBindValue(sessionId);
    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return false;
    }
    return true;
}

static Session sessionFromQueryRow(const QSqlQuery &q)
{
    Session s;
    s.id = q.value("id").toInt();
    s.userId = q.value("user_id").toInt();
    s.username = q.value("username").toString();
    s.computerId = q.value("computer_id").toInt();
    s.computerNumber = q.value("computer_number").toInt();

    s.rateId = q.value("rate_id").toInt();
    s.rateName = q.value("rate_name").toString();
    s.rateType = q.value("rate_type").toString();
    s.ratePricePerHour = q.value("price_per_hour").toDouble();
    s.rateParamsJson = q.value("params_json").toString();

    s.plannedStart = QDateTime::fromString(q.value("planned_start").toString(), Qt::ISODate);
    s.plannedEnd = QDateTime::fromString(q.value("planned_end").toString(), Qt::ISODate);

    const QString astart = q.value("actual_start").toString();
    const QString aend = q.value("actual_end").toString();
    if (!astart.isEmpty())
        s.actualStart = QDateTime::fromString(astart, Qt::ISODate);
    if (!aend.isEmpty())
        s.actualEnd = QDateTime::fromString(aend, Qt::ISODate);

    s.status = Session::statusFromString(q.value("status").toString());
    s.finalCost = q.value("final_cost").toDouble();

    return s;
}

static QString statusesListSql(const QList<Session::Status> &statuses)
{
    QStringList parts;
    for (auto s : statuses) {
        parts << ("'" + Session::statusToString(s) + "'");
    }
    return parts.join(",");
}

QList<Session> ClubRepository::listSessionsForUser(int userId, QString *error) const
{
    QList<Session> out;
    QSqlQuery q(m_db);
    q.prepare(
        "SELECT s.id, s.user_id, u.username AS username, s.computer_id, c.number AS computer_number, "
        "       s.rate_id, r.name AS rate_name, r.type AS rate_type, r.price_per_hour, r.params_json, "
        "       s.planned_start, s.planned_end, s.actual_start, s.actual_end, s.status, s.final_cost "
        "FROM sessions s "
        "JOIN users u ON u.id = s.user_id "
        "JOIN computers c ON c.id = s.computer_id "
        "JOIN rates r ON r.id = s.rate_id "
        "WHERE s.user_id = ? "
        "ORDER BY s.id DESC"
    );
    q.addBindValue(userId);

    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return out;
    }
    while (q.next())
        out.append(sessionFromQueryRow(q));
    return out;
}

QList<Session> ClubRepository::listSessionsByStatuses(const QList<Session::Status> &statuses, QString *error) const
{
    QList<Session> out;
    if (statuses.isEmpty())
        return out;

    QSqlQuery q(m_db);
    const QString in = statusesListSql(statuses);
    const QString sql =
        "SELECT s.id, s.user_id, u.username AS username, s.computer_id, c.number AS computer_number, "
        "       s.rate_id, r.name AS rate_name, r.type AS rate_type, r.price_per_hour, r.params_json, "
        "       s.planned_start, s.planned_end, s.actual_start, s.actual_end, s.status, s.final_cost "
        "FROM sessions s "
        "JOIN users u ON u.id = s.user_id "
        "JOIN computers c ON c.id = s.computer_id "
        "JOIN rates r ON r.id = s.rate_id "
        "WHERE s.status IN (" + in + ") "
        "ORDER BY s.id DESC";

    if (!q.exec(sql)) {
        if (error)
            *error = q.lastError().text();
        return out;
    }
    while (q.next())
        out.append(sessionFromQueryRow(q));

    return out;
}

QList<Session> ClubRepository::searchSessions(const QString &clientNeedle,
                                             const QDateTime &from,
                                             const QDateTime &to,
                                             int computerNumberOrZero,
                                             QString *error) const
{
    QList<Session> out;

    QSqlQuery q(m_db);

    QString sql =
        "SELECT s.id, s.user_id, u.username AS username, s.computer_id, c.number AS computer_number, "
        "       s.rate_id, r.name AS rate_name, r.type AS rate_type, r.price_per_hour, r.params_json, "
        "       s.planned_start, s.planned_end, s.actual_start, s.actual_end, s.status, s.final_cost "
        "FROM sessions s "
        "JOIN users u ON u.id = s.user_id "
        "JOIN computers c ON c.id = s.computer_id "
        "JOIN rates r ON r.id = s.rate_id "
        "WHERE 1=1 ";

    if (!clientNeedle.trimmed().isEmpty())
        sql += " AND LOWER(u.username) LIKE ? ";

    if (from.isValid())
        sql += " AND s.planned_start >= ? ";

    if (to.isValid())
        sql += " AND s.planned_end <= ? ";

    if (computerNumberOrZero > 0)
        sql += " AND c.number = ? ";

    sql += " ORDER BY s.id DESC";

    q.prepare(sql);

    if (!clientNeedle.trimmed().isEmpty())
        q.addBindValue("%" + clientNeedle.trimmed().toLower() + "%");

    if (from.isValid())
        q.addBindValue(from.toString(Qt::ISODate));

    if (to.isValid())
        q.addBindValue(to.toString(Qt::ISODate));

    if (computerNumberOrZero > 0)
        q.addBindValue(computerNumberOrZero);

    if (!q.exec()) {
        if (error)
            *error = q.lastError().text();
        return out;
    }

    while (q.next())
        out.append(sessionFromQueryRow(q));

    return out;
}
