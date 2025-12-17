#include "RegisterDialog.h"

#include "club/ClubState.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

RegisterDialog::RegisterDialog(ClubState *state, QWidget *parent)
    : QDialog(parent)
    , state(state)
{
    setupUi();
}

void RegisterDialog::setupUi()
{
    setWindowTitle("Регистрация клиента");
    setModal(true);
    resize(520, 260);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto *title = new QLabel("Регистрация клиента", this);
    title->setObjectName("Title");

    auto *card = new QFrame(this);
    card->setObjectName("Card");
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 16, 16, 16);
    cardLayout->setSpacing(10);

    usernameEdit = new QLineEdit(card);
    usernameEdit->setPlaceholderText("Логин (мин. 3 символа)");

    passwordEdit = new QLineEdit(card);
    passwordEdit->setPlaceholderText("Пароль (мин. 3 символа)");
    passwordEdit->setEchoMode(QLineEdit::Password);

    password2Edit = new QLineEdit(card);
    password2Edit->setPlaceholderText("Повторите пароль");
    password2Edit->setEchoMode(QLineEdit::Password);

    registerBtn = new QPushButton("Зарегистрировать", card);
    registerBtn->setObjectName("PrimaryButton");

    statusLabel = new QLabel("", card);
    statusLabel->setWordWrap(true);
    statusLabel->setObjectName("Subtitle");

    cardLayout->addWidget(new QLabel("Логин", card));
    cardLayout->addWidget(usernameEdit);
    cardLayout->addWidget(new QLabel("Пароль", card));
    cardLayout->addWidget(passwordEdit);
    cardLayout->addWidget(new QLabel("Повтор пароля", card));
    cardLayout->addWidget(password2Edit);
    cardLayout->addSpacing(6);
    cardLayout->addWidget(registerBtn);
    cardLayout->addWidget(statusLabel);

    root->addWidget(title);
    root->addWidget(card);

    connect(registerBtn, &QPushButton::clicked, this, &RegisterDialog::onRegisterClicked);
    connect(password2Edit, &QLineEdit::returnPressed, registerBtn, &QPushButton::click);
}

void RegisterDialog::onRegisterClicked()
{
    if (!state)
        return;

    const QString u = usernameEdit->text().trimmed();
    const QString p1 = passwordEdit->text();
    const QString p2 = password2Edit->text();

    if (p1 != p2) {
        statusLabel->setText("Пароли не совпадают");
        statusLabel->setStyleSheet("color:#dc2626;");
        return;
    }

    QString err;
    if (!state->registerClient(u, p1, &err)) {
        statusLabel->setText("Ошибка: " + err);
        statusLabel->setStyleSheet("color:#dc2626;");
        return;
    }

    statusLabel->setText("Клиент успешно зарегистрирован. Теперь можно войти.");
    statusLabel->setStyleSheet("color:#16a34a;");
    accept();
}
