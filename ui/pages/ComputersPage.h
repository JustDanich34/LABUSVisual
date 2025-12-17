#pragma once

#include <QWidget>

class ClubState;
class QLabel;
class QTableWidget;

class ComputersPage : public QWidget
{
    Q_OBJECT
public:
    explicit ComputersPage(ClubState *state, QWidget *parent = nullptr);

private:
    void setupUi();
    void refresh();

    void onAdd();
    void onDelete();

    ClubState *state;
    QTableWidget *table;
    QLabel *statusLabel;
};
