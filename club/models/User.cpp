#include "User.h"

QString User::roleToString(Role r)
{
    switch (r) {
    case Role::Admin:
        return "admin";
    case Role::Client:
        return "client";
    }
    return "client";
}

User::Role User::roleFromString(const QString &s)
{
    const QString v = s.trimmed().toLower();
    if (v == "admin")
        return Role::Admin;
    return Role::Client;
}
