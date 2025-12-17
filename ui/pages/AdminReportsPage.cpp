#include "AdminReportsPage.h"

#include "club/ClubState.h"

#include <QDateTimeEdit>
#include <QFrame>
#include <QLabel>
#include <QVBoxLayout>

AdminReportsPage::AdminReportsPage(ClubState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refresh();

    connect(fromEdit, &QDateTimeEdit::dateTimeChanged, this, &AdminReportsPage::refresh);
    connect(toEdit, &QDateTimeEdit::dateTimeChanged, this, &AdminReportsPage::refresh);
}

void AdminReportsPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto *title = new QLabel("Отчёты", this);
    title->setObjectName("Title");

    auto *subtitle = new QLabel("Доход и загруженность по выбранному периоду.", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    auto *card = new QFrame(this);
    card->setObjectName("Card");
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 16, 16, 16);
    cardLayout->setSpacing(10);

    fromEdit = new QDateTimeEdit(QDateTime::currentDateTime().addDays(-7), card);
    fromEdit->setCalendarPopup(true);
    fromEdit->setDisplayFormat("dd.MM.yyyy HH:mm");

    toEdit = new QDateTimeEdit(QDateTime::currentDateTime(), card);
    toEdit->setCalendarPopup(true);
    toEdit->setDisplayFormat("dd.MM.yyyy HH:mm");

    incomeLabel = new QLabel("Доход: —", card);
    incomeLabel->setObjectName("Card");

    utilLabel = new QLabel("Загруженность: —", card);
    utilLabel->setObjectName("Card");

    cardLayout->addWidget(new QLabel("Период: с", card));
    cardLayout->addWidget(fromEdit);
    cardLayout->addWidget(new QLabel("по", card));
    cardLayout->addWidget(toEdit);

    root->addWidget(title);
    root->addWidget(subtitle);
    root->addWidget(card);
    root->addWidget(incomeLabel);
    root->addWidget(utilLabel);
    root->addStretch(1);
}

void AdminReportsPage::refresh()
{
    if (!state)
        return;

    const QDateTime from = fromEdit->dateTime();
    const QDateTime to = toEdit->dateTime();

    const double income = state->reportIncome(from, to);
    const double util = state->reportUtilizationPercent(from, to);

    incomeLabel->setText(QString("Доход за период: %1 ₽").arg(income, 0, 'f', 2));
    utilLabel->setText(QString("Загруженность: %1 %").arg(util, 0, 'f', 1));
}
