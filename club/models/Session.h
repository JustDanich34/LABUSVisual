#pragma once

#include <QString>
#include <QDateTime>

class Session
{
public:
    enum class Status {
        Pending,    // заявка создана клиентом
        Confirmed,  // подтверждена администратором
        Active,     // сессия началась
        Completed,  // сессия завершена
        Declined,   // отклонена администратором
        Cancelled   // отменена клиентом
    };

    int id = -1;

    int userId = -1;
    QString username; // удобно для таблиц/поиска

    int computerId = -1;
    int computerNumber = 0;

    int rateId = -1;
    QString rateName;
    QString rateType;
    double ratePricePerHour = 0.0;
    QString rateParamsJson;

    QDateTime plannedStart;
    QDateTime plannedEnd;

    QDateTime actualStart;
    QDateTime actualEnd;

    Status status = Status::Pending;
    double finalCost = 0.0;

    static QString statusToString(Status s);
    static Status statusFromString(const QString &s);

    QString statusLabelRu() const;
};
