#include "AdminSearchPage.h"

#include "club/ClubState.h"

#include <QDateTimeEdit>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

AdminSearchPage::AdminSearchPage(ClubState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
}

void AdminSearchPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto *title = new QLabel("Поиск", this);
    title->setObjectName("Title");

    auto *subtitle = new QLabel("Поиск по клиенту, дате и ПК.", this);
    subtitle->setObjectName("Subtitle");

    auto *card = new QFrame(this);
    card->setObjectName("Card");
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 16, 16, 16);
    cardLayout->setSpacing(10);

    clientEdit = new QLineEdit(card);
    clientEdit->setPlaceholderText("Клиент (часть логина)");

    pcEdit = new QLineEdit(card);
    pcEdit->setPlaceholderText("Номер ПК (например 3) или пусто");

    fromEdit = new QDateTimeEdit(QDateTime::currentDateTime().addDays(-7), card);
    fromEdit->setCalendarPopup(true);
    fromEdit->setDisplayFormat("dd.MM.yyyy HH:mm");

    toEdit = new QDateTimeEdit(QDateTime::currentDateTime().addDays(7), card);
    toEdit->setCalendarPopup(true);
    toEdit->setDisplayFormat("dd.MM.yyyy HH:mm");

    auto *btn = new QPushButton("Найти", card);
    btn->setObjectName("PrimaryButton");

    statusLabel = new QLabel("", card);
    statusLabel->setObjectName("Subtitle");
    statusLabel->setWordWrap(true);

    cardLayout->addWidget(new QLabel("Клиент", card));
    cardLayout->addWidget(clientEdit);
    cardLayout->addWidget(new QLabel("ПК", card));
    cardLayout->addWidget(pcEdit);
    cardLayout->addWidget(new QLabel("Период: с", card));
    cardLayout->addWidget(fromEdit);
    cardLayout->addWidget(new QLabel("по", card));
    cardLayout->addWidget(toEdit);
    cardLayout->addWidget(btn);
    cardLayout->addWidget(statusLabel);

    table = new QTableWidget(this);
    table->setColumnCount(10);
    table->setHorizontalHeaderLabels({"ID", "Клиент", "ПК", "Тариф", "План старт", "План конец", "Статус", "Старт", "Конец", "Итого"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    root->addWidget(title);
    root->addWidget(subtitle);
    root->addWidget(card);
    root->addWidget(table, 1);

    connect(btn, &QPushButton::clicked, this, &AdminSearchPage::runSearch);
    connect(clientEdit, &QLineEdit::returnPressed, btn, &QPushButton::click);
}

void AdminSearchPage::runSearch()
{
    if (!state)
        return;

    bool ok = false;
    int pc = pcEdit->text().trimmed().toInt(&ok);
    if (!ok)
        pc = 0;

    QString err;
    const auto res = state->searchSessions(clientEdit->text().trimmed(), fromEdit->dateTime(), toEdit->dateTime(), pc, &err);
    if (!err.isEmpty()) {
        statusLabel->setText("Ошибка: " + err);
        statusLabel->setStyleSheet("color:#dc2626;");
    }

    table->setRowCount(res.size());
    for (int i = 0; i < res.size(); ++i) {
        const auto &s = res[i];
        table->setItem(i, 0, new QTableWidgetItem(QString::number(s.id)));
        table->setItem(i, 1, new QTableWidgetItem(s.username));
        table->setItem(i, 2, new QTableWidgetItem(QString::number(s.computerNumber)));
        table->setItem(i, 3, new QTableWidgetItem(s.rateName));
        table->setItem(i, 4, new QTableWidgetItem(s.plannedStart.toString("dd.MM.yyyy HH:mm")));
        table->setItem(i, 5, new QTableWidgetItem(s.plannedEnd.toString("dd.MM.yyyy HH:mm")));
        table->setItem(i, 6, new QTableWidgetItem(s.statusLabelRu()));
        table->setItem(i, 7, new QTableWidgetItem(s.actualStart.isValid() ? s.actualStart.toString("dd.MM.yyyy HH:mm") : "—"));
        table->setItem(i, 8, new QTableWidgetItem(s.actualEnd.isValid() ? s.actualEnd.toString("dd.MM.yyyy HH:mm") : "—"));
        table->setItem(i, 9, new QTableWidgetItem(QString::number(s.finalCost, 'f', 2)));
    }

    statusLabel->setText(QString("Найдено: %1").arg(res.size()));
    statusLabel->setStyleSheet("color:#6b7280;");
}
