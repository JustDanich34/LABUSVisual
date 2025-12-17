#pragma once

#include <QString>

class Computer
{
public:
    int id = -1;
    int number = 0; // номер ПК

    // Convenience
    QString displayName() const { return QString("ПК #%1").arg(number); }
};
