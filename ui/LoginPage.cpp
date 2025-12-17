#include "LoginPage.h"

#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QVBoxLayout>

LoginPage::LoginPage(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

void LoginPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(24, 24, 24, 24);

    root->addStretch(1);

    auto *card = new QFrame(this);
    card->setObjectName("Card");
    card->setMinimumWidth(520);

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(24, 24, 24, 24);
    cardLayout->setSpacing(12);

    auto *title = new QLabel("Компьютерный клуб", card);
    title->setObjectName("Title");

    auto *subtitle = new QLabel("Вход / регистрация", card);
    subtitle->setObjectName("Subtitle");

    roleCombo = new QComboBox(card);
    roleCombo->addItem("Администратор", static_cast<int>(Role::Admin));
    roleCombo->addItem("Клиент", static_cast<int>(Role::Client));

    usernameEdit = new QLineEdit(card);
    usernameEdit->setPlaceholderText("Логин (например: roman)");

    passwordEdit = new QLineEdit(card);
    passwordEdit->setPlaceholderText("Пароль");
    passwordEdit->setEchoMode(QLineEdit::Password);

    loginButton = new QPushButton("Войти", card);
    loginButton->setObjectName("PrimaryButton");
    loginButton->setMinimumHeight(46);
    loginButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    registerButton = new QPushButton("Регистрация клиента", card);
    registerButton->setMinimumHeight(46);
    registerButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    cardLayout->addWidget(title);
    cardLayout->addWidget(subtitle);
    cardLayout->addSpacing(8);

    cardLayout->addWidget(new QLabel("Роль", card));
    cardLayout->addWidget(roleCombo);

    cardLayout->addWidget(new QLabel("Логин", card));
    cardLayout->addWidget(usernameEdit);

    cardLayout->addWidget(new QLabel("Пароль", card));
    cardLayout->addWidget(passwordEdit);

    cardLayout->addSpacing(6);

    auto *btns = new QHBoxLayout();
    btns->setSpacing(10);
    btns->addWidget(loginButton);
    btns->addWidget(registerButton);
    cardLayout->addLayout(btns);

    auto *hint = new QLabel("Админ по умолчанию: admin / admin", card);
    hint->setObjectName("Subtitle");
    hint->setWordWrap(true);
    cardLayout->addWidget(hint);

    auto *cardRow = new QHBoxLayout();
    cardRow->addStretch(1);
    cardRow->addWidget(card);
    cardRow->addStretch(1);

    root->addLayout(cardRow);
    root->addStretch(2);

    connect(loginButton, &QPushButton::clicked, this, [this] {
        emit loginRequested(currentRole(), usernameEdit->text().trimmed(), passwordEdit->text());
    });

    connect(registerButton, &QPushButton::clicked, this, &LoginPage::registerRequested);

    connect(usernameEdit, &QLineEdit::returnPressed, loginButton, &QPushButton::click);
    connect(passwordEdit, &QLineEdit::returnPressed, loginButton, &QPushButton::click);
}

void LoginPage::reset()
{
    roleCombo->setCurrentIndex(1); // default: client
    usernameEdit->clear();
    passwordEdit->clear();
    usernameEdit->setFocus();
}

LoginPage::Role LoginPage::currentRole() const
{
    const QVariant v = roleCombo->currentData();
    return static_cast<Role>(v.toInt());
}
