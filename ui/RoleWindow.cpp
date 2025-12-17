#include "RoleWindow.h"

#include "club/ClubState.h"
#include "ui/AppShell.h"

RoleWindow::RoleWindow(ClubState *state, QWidget *parent)
    : QMainWindow(parent)
    , state(state)
    , shell(nullptr)
{
    resize(1200, 760);
    shell = new AppShell(state, this);
    setCentralWidget(shell);

    connect(shell, &AppShell::logoutRequested, this, &RoleWindow::logoutRequested);
}
