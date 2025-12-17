#pragma once

#include <QWidget>

class ClubState;
class QLabel;
class QLineEdit;
class QDateTimeEdit;
class QTableWidget;

class AdminSearchPage : public QWidget
{
    Q_OBJECT
public:
    explicit AdminSearchPage(ClubState *state, QWidget *parent = nullptr);

private:
    void setupUi();
    void runSearch();

    ClubState *state;

    QLineEdit *clientEdit;
    QLineEdit *pcEdit;
    QDateTimeEdit *fromEdit;
    QDateTimeEdit *toEdit;

    QLabel *statusLabel;
    QTableWidget *table;
};
