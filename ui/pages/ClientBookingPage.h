#pragma once

#include <QWidget>

class ClubState;
class QComboBox;
class QDateTimeEdit;
class QLabel;
class QPushButton;
class QTableWidget;

class ClientBookingPage : public QWidget
{
    Q_OBJECT
public:
    explicit ClientBookingPage(ClubState *state, QWidget *parent = nullptr);

private:
    void setupUi();
    void refreshCombos();
    void refreshTable();

    void onCreateBooking();
    void onCostUpdated(int sessionId, double cost, qint64 elapsedSeconds);

    QString fmtDuration(qint64 secs) const;

    ClubState *state;

    QComboBox *pcCombo;
    QComboBox *rateCombo;
    QDateTimeEdit *startEdit;
    QDateTimeEdit *endEdit;
    QPushButton *createBtn;
    QLabel *statusLabel;

    QTableWidget *table;
};
