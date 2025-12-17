#pragma once

#include <QWidget>

class ClubState;
class QLabel;
class QTableWidget;

class AdminSessionsPage : public QWidget
{
    Q_OBJECT
public:
    explicit AdminSessionsPage(ClubState *state, QWidget *parent = nullptr);

private:
    void setupUi();
    void refresh();

    void refreshPending();
    void refreshConfirmed();
    void refreshActive();

    void onCostUpdated(int sessionId, double cost, qint64 elapsedSeconds);
    QString fmtDuration(qint64 secs) const;

    ClubState *state;

    QTableWidget *pendingTable;
    QTableWidget *confirmedTable;
    QTableWidget *activeTable;

    QLabel *statusLabel;
};
