#include "DatabaseManager.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>

static QString hashPassword(const QString &password)
{
    // For a course project, SHA-256 is enough (no salt/pepper here).
    const QByteArray h = QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256);
    return QString::fromLatin1(h.toHex());
}

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
}

bool DatabaseManager::open()
{
    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_dbPath = dataDir + "/computer_club.sqlite";

    const QString connName = "computer_club_connection";
    if (QSqlDatabase::contains(connName)) {
        m_db = QSqlDatabase::database(connName);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", connName);
        m_db.setDatabaseName(m_dbPath);
    }

    if (!m_db.open())
        return false;

    if (!ensureSchema())
        return false;

    if (!seedIfEmpty())
        return false;

    return true;
}

bool DatabaseManager::ensureSchema()
{
    QSqlQuery q(m_db);

    // Users
    if (!q.exec(
            "CREATE TABLE IF NOT EXISTS users ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  username TEXT NOT NULL UNIQUE,"
            "  password_hash TEXT NOT NULL,"
            "  role TEXT NOT NULL,"
            "  created_at TEXT NOT NULL"
            ")")) {
        return false;
    }

    // Computers
    if (!q.exec(
            "CREATE TABLE IF NOT EXISTS computers ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  number INTEGER NOT NULL UNIQUE"
            ")")) {
        return false;
    }

    // Rates
    if (!q.exec(
            "CREATE TABLE IF NOT EXISTS rates ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  name TEXT NOT NULL,"
            "  type TEXT NOT NULL,"
            "  price_per_hour REAL NOT NULL,"
            "  params_json TEXT NOT NULL DEFAULT ''"
            ")")) {
        return false;
    }

    // Sessions
    if (!q.exec(
            "CREATE TABLE IF NOT EXISTS sessions ("
            "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "  user_id INTEGER NOT NULL,"
            "  computer_id INTEGER NOT NULL,"
            "  rate_id INTEGER NOT NULL,"
            "  planned_start TEXT NOT NULL,"
            "  planned_end TEXT NOT NULL,"
            "  actual_start TEXT,"
            "  actual_end TEXT,"
            "  status TEXT NOT NULL,"
            "  final_cost REAL NOT NULL DEFAULT 0,"
            "  created_at TEXT NOT NULL,"
            "  FOREIGN KEY(user_id) REFERENCES users(id),"
            "  FOREIGN KEY(computer_id) REFERENCES computers(id),"
            "  FOREIGN KEY(rate_id) REFERENCES rates(id)"
            ")")) {
        return false;
    }

    return true;
}

bool DatabaseManager::seedIfEmpty()
{
    // admin
    {
        QSqlQuery q(m_db);
        if (!q.exec("SELECT COUNT(*) FROM users"))
            return false;
        if (q.next() && q.value(0).toInt() == 0) {
            QSqlQuery ins(m_db);
            ins.prepare("INSERT INTO users(username,password_hash,role,created_at) VALUES(?,?,?,datetime('now'))");
            ins.addBindValue("admin");
            ins.addBindValue(hashPassword("admin"));
            ins.addBindValue("admin");
            if (!ins.exec())
                return false;
        }
    }

    // computers
    {
        QSqlQuery q(m_db);
        if (!q.exec("SELECT COUNT(*) FROM computers"))
            return false;
        if (q.next() && q.value(0).toInt() == 0) {
            QSqlQuery ins(m_db);
            ins.prepare("INSERT INTO computers(number) VALUES(?)");
            for (int i = 1; i <= 10; ++i) {
                ins.addBindValue(i);
                if (!ins.exec())
                    return false;
                ins.finish();
            }
        }
    }

    // rates
    {
        QSqlQuery q(m_db);
        if (!q.exec("SELECT COUNT(*) FROM rates"))
            return false;
        if (q.next() && q.value(0).toInt() == 0) {
            // Simple
            {
                QSqlQuery ins(m_db);
                ins.prepare("INSERT INTO rates(name,type,price_per_hour,params_json) VALUES(?,?,?,?)");
                ins.addBindValue("Стандарт");
                ins.addBindValue("simple");
                ins.addBindValue(150.0);
                ins.addBindValue("{}");
                if (!ins.exec())
                    return false;
            }
            // Night discount
            {
                QSqlQuery ins(m_db);
                ins.prepare("INSERT INTO rates(name,type,price_per_hour,params_json) VALUES(?,?,?,?)");
                ins.addBindValue("Ночной (скидка)");
                ins.addBindValue("night_discount");
                ins.addBindValue(120.0);
                ins.addBindValue("{\"nightMultiplier\":0.8}");
                if (!ins.exec())
                    return false;
            }
        }
    }

    return true;
}
