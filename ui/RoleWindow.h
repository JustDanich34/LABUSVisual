#pragma once

#include <QMainWindow>

class ClubState;
class AppShell;

class RoleWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit RoleWindow(ClubState *state, QWidget *parent = nullptr);

signals:
    void logoutRequested();

private:
    ClubState *state;
    AppShell *shell;
};
