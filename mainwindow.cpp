#include "mainwindow.h"

#include "club/ClubState.h"
#include "ui/RegisterDialog.h"
#include "ui/RoleWindow.h"

#include <QMessageBox>

MainWindow::MainWindow(ClubState *state, QWidget *parent)
    : QMainWindow(parent)
    , state(state)
    , loginPage(nullptr)
    , roleWindow(nullptr)
{
    setupUi();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUi()
{
    resize(640, 480);

    loginPage = new LoginPage(this);
    setCentralWidget(loginPage);

    connect(loginPage, &LoginPage::registerRequested, this, [this] {
        RegisterDialog dlg(state, this);
        dlg.exec();
    });

    connect(loginPage, &LoginPage::loginRequested, this, [this](LoginPage::Role expectedRole, const QString &username, const QString &password) {
        QString err;
        if (!state->login(username, password, &err)) {
            QMessageBox::warning(this, "Вход", "Ошибка входа: " + err);
            return;
        }

        // Enforce role selection (client/admin have different UI)
        const bool wantAdmin = expectedRole == LoginPage::Role::Admin;
        const bool isAdmin = state->currentUser().role == User::Role::Admin;
        if (wantAdmin != isAdmin) {
            state->logout();
            QMessageBox::warning(this, "Вход", "Роль не совпадает с выбранной. Проверьте логин/пароль и роль.");
            return;
        }

        openRoleWindow();
    });

    loginPage->reset();
}

void MainWindow::openRoleWindow()
{
    if (roleWindow) {
        roleWindow->close();
        roleWindow->deleteLater();
        roleWindow = nullptr;
    }

    roleWindow = new RoleWindow(state);
    roleWindow->setAttribute(Qt::WA_DeleteOnClose);
    roleWindow->show();

    this->hide();

    connect(roleWindow, &RoleWindow::logoutRequested, this, [this] {
        state->logout();
        if (roleWindow) {
            roleWindow->close();
            roleWindow = nullptr;
        }
        loginPage->reset();
        this->show();
    });
}
