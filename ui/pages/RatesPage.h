#pragma once

#include <QWidget>

class ClubState;
class QLabel;
class QTableWidget;

class RatesPage : public QWidget
{
    Q_OBJECT
public:
    explicit RatesPage(ClubState *state, QWidget *parent = nullptr);

private:
    void setupUi();
    void refresh();

    void onAdd();
    void onEdit();
    void onDelete();

    ClubState *state;
    QTableWidget *table;
    QLabel *statusLabel;
};
