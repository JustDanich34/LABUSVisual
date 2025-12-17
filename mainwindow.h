#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "ui/LoginPage.h"

class ClubState;
class RoleWindow;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(ClubState *state, QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void setupUi();
    void openRoleWindow();

    ClubState *state;
    LoginPage *loginPage;
    RoleWindow *roleWindow;
};

#endif // MAINWINDOW_H
