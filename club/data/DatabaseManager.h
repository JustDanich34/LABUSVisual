#pragma once

#include <QObject>
#include <QSqlDatabase>

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    explicit DatabaseManager(QObject *parent = nullptr);

    bool open();
    QSqlDatabase db() const { return m_db; }

    QString databasePath() const { return m_dbPath; }

private:
    bool ensureSchema();
    bool seedIfEmpty();

    QString m_dbPath;
    QSqlDatabase m_db;
};
