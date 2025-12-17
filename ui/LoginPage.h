#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

class QComboBox;
class QLineEdit;
class QPushButton;

class LoginPage : public QWidget
{
    Q_OBJECT
public:
    enum class Role {
        Admin,
        Client
    };

    explicit LoginPage(QWidget *parent = nullptr);

    void reset();

signals:
    void loginRequested(Role role, const QString &username, const QString &password);
    void registerRequested();

private:
    void setupUi();
    Role currentRole() const;

    QComboBox *roleCombo;
    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QPushButton *loginButton;
    QPushButton *registerButton;
};

#endif // LOGINPAGE_H
