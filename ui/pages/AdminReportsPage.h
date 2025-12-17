#pragma once

#include <QWidget>

class ClubState;
class QDateTimeEdit;
class QLabel;

class AdminReportsPage : public QWidget
{
    Q_OBJECT
public:
    explicit AdminReportsPage(ClubState *state, QWidget *parent = nullptr);

private:
    void setupUi();
    void refresh();

    ClubState *state;
    QDateTimeEdit *fromEdit;
    QDateTimeEdit *toEdit;

    QLabel *incomeLabel;
    QLabel *utilLabel;
};
