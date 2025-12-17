#include "ProfilePage.h"

#include "AppState.h"

#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

ProfilePage::ProfilePage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refresh();

    connect(state, &AppState::profileUpdated, this, &ProfilePage::refresh);
}

void ProfilePage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(16);

    auto *titleLabel = new QLabel("Профиль пользователя", this);
    titleLabel->setObjectName("Title");

    auto *hintLabel = new QLabel("Здесь вы можете указать свою контактную информацию. Данные сохраняются автоматически.", this);
    hintLabel->setWordWrap(true);
    hintLabel->setObjectName("Subtitle");

    auto *card = new QFrame(this);
    card->setObjectName("Card");

    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 18, 18, 18);
    cardLayout->setSpacing(12);

    auto *emailLabel = new QLabel("Электронная почта:", card);
    emailEdit = new QLineEdit(card);
    emailEdit->setPlaceholderText("example@mail.com");

    auto *addressLabel = new QLabel("Адрес проживания:", card);
    addressEdit = new QLineEdit(card);
    addressEdit->setPlaceholderText("г. Москва, ул. Примерная, д. 1, кв. 10");

    saveButton = new QPushButton("Сохранить", card);
    saveButton->setObjectName("PrimaryButton");

    statusLabel = new QLabel("", card);
    statusLabel->setWordWrap(true);
    statusLabel->setObjectName("Subtitle");

    cardLayout->addWidget(emailLabel);
    cardLayout->addWidget(emailEdit);
    cardLayout->addSpacing(8);
    cardLayout->addWidget(addressLabel);
    cardLayout->addWidget(addressEdit);
    cardLayout->addSpacing(12);
    cardLayout->addWidget(saveButton);
    cardLayout->addWidget(statusLabel);
    cardLayout->addStretch(1);

    root->addWidget(titleLabel);
    root->addWidget(hintLabel);
    root->addWidget(card, 1);
    root->addStretch(1);

    connect(saveButton, &QPushButton::clicked, this, &ProfilePage::onSaveClicked);
}

void ProfilePage::onSaveClicked()
{
    if (!state)
        return;

    UserProfile profile;
    profile.email = emailEdit->text().trimmed();
    profile.address = addressEdit->text().trimmed();

    state->setProfile(profile);
    statusLabel->setText("✓ Профиль успешно сохранен!");
    statusLabel->setStyleSheet("color: #16a34a;");
}

void ProfilePage::refresh()
{
    if (!state)
        return;

    UserProfile profile = state->getProfile();
    emailEdit->setText(profile.email);
    addressEdit->setText(profile.address);
}

