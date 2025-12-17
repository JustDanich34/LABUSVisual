#include "Session.h"

QString Session::statusToString(Status s)
{
    switch (s) {
    case Status::Pending:
        return "pending";
    case Status::Confirmed:
        return "confirmed";
    case Status::Active:
        return "active";
    case Status::Completed:
        return "completed";
    case Status::Declined:
        return "declined";
    case Status::Cancelled:
        return "cancelled";
    }
    return "pending";
}

Session::Status Session::statusFromString(const QString &s)
{
    const QString v = s.trimmed().toLower();
    if (v == "pending")
        return Status::Pending;
    if (v == "confirmed")
        return Status::Confirmed;
    if (v == "active")
        return Status::Active;
    if (v == "completed")
        return Status::Completed;
    if (v == "declined")
        return Status::Declined;
    if (v == "cancelled")
        return Status::Cancelled;
    return Status::Pending;
}

QString Session::statusLabelRu() const
{
    switch (status) {
    case Status::Pending:
        return "На подтверждении";
    case Status::Confirmed:
        return "Подтверждена";
    case Status::Active:
        return "Активна";
    case Status::Completed:
        return "Завершена";
    case Status::Declined:
        return "Отклонена";
    case Status::Cancelled:
        return "Отменена";
    }
    return "—";
}
