#pragma once

#include <QDialog>

class QLineEdit;
class QLabel;
class QPushButton;

class ClubState;

class RegisterDialog : public QDialog
{
    Q_OBJECT
public:
    explicit RegisterDialog(ClubState *state, QWidget *parent = nullptr);

private:
    void setupUi();
    void onRegisterClicked();

    ClubState *state;

    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QLineEdit *password2Edit;
    QLabel *statusLabel;
    QPushButton *registerBtn;
};
