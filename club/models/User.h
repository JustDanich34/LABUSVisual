#pragma once

#include <QString>

class User
{
public:
    enum class Role {
        Admin,
        Client
    };

    int id = -1;
    QString username;
    Role role = Role::Client;

    static QString roleToString(Role r);
    static Role roleFromString(const QString &s);
};
