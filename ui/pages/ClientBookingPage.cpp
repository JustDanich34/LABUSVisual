#include "ClientBookingPage.h"

#include "club/ClubState.h"

#include <QComboBox>
#include <QDateTimeEdit>
#include <QFrame>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ClientBookingPage::ClientBookingPage(ClubState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refreshCombos();
    refreshTable();

    connect(state, &ClubState::computersChanged, this, &ClientBookingPage::refreshCombos);
    connect(state, &ClubState::ratesChanged, this, &ClientBookingPage::refreshCombos);
    connect(state, &ClubState::sessionsChanged, this, &ClientBookingPage::refreshTable);
    connect(state, &ClubState::sessionCostUpdated, this, &ClientBookingPage::onCostUpdated);
}

void ClientBookingPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto *title = new QLabel("Запись клиента", this);
    title->setObjectName("Title");

    auto *subtitle = new QLabel(
        "1) Выберите время и ПК\n"
        "2) Отправьте заявку\n"
        "3) Администратор подтвердит запись\n"
        "4) Во время сессии стоимость будет обновляться в реальном времени",
        this);
    subtitle->setWordWrap(true);
    subtitle->setObjectName("Subtitle");

    root->addWidget(title);
    root->addWidget(subtitle);

    auto *card = new QFrame(this);
    card->setObjectName("Card");
    auto *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 16, 16, 16);
    cardLayout->setSpacing(10);

    pcCombo = new QComboBox(card);
    rateCombo = new QComboBox(card);

    startEdit = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(60 * 10), card);
    startEdit->setCalendarPopup(true);
    startEdit->setDisplayFormat("dd.MM.yyyy HH:mm");

    endEdit = new QDateTimeEdit(QDateTime::currentDateTime().addSecs(60 * 70), card);
    endEdit->setCalendarPopup(true);
    endEdit->setDisplayFormat("dd.MM.yyyy HH:mm");

    createBtn = new QPushButton("Записаться", card);
    createBtn->setObjectName("PrimaryButton");

    statusLabel = new QLabel("", card);
    statusLabel->setObjectName("Subtitle");
    statusLabel->setWordWrap(true);

    cardLayout->addWidget(new QLabel("ПК", card));
    cardLayout->addWidget(pcCombo);
    cardLayout->addWidget(new QLabel("Тариф", card));
    cardLayout->addWidget(rateCombo);
    cardLayout->addWidget(new QLabel("Начало", card));
    cardLayout->addWidget(startEdit);
    cardLayout->addWidget(new QLabel("Окончание", card));
    cardLayout->addWidget(endEdit);
    cardLayout->addWidget(createBtn);
    cardLayout->addWidget(statusLabel);

    root->addWidget(card);

    table = new QTableWidget(this);
    table->setColumnCount(9);
    table->setHorizontalHeaderLabels({"ID", "ПК", "Тариф", "План старт", "План конец", "Статус", "Стоимость", "Прошло", "Действие"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(52);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    root->addWidget(new QLabel("Мои заявки и история", this));
    root->addWidget(table, 1);

    connect(createBtn, &QPushButton::clicked, this, &ClientBookingPage::onCreateBooking);
}

void ClientBookingPage::refreshCombos()
{
    if (!state)
        return;

    pcCombo->blockSignals(true);
    pcCombo->clear();
    for (const auto &c : state->computers())
        pcCombo->addItem(QString("ПК #%1").arg(c.number), c.id);
    pcCombo->blockSignals(false);

    rateCombo->blockSignals(true);
    rateCombo->clear();
    for (const auto &r : state->rates())
        rateCombo->addItem(r.displayName(), r.id);
    rateCombo->blockSignals(false);
}

QString ClientBookingPage::fmtDuration(qint64 secs) const
{
    const qint64 h = secs / 3600;
    const qint64 m = (secs % 3600) / 60;
    const qint64 s = secs % 60;
    return QString("%1:%2:%3")
        .arg(h, 2, 10, QChar('0'))
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}

void ClientBookingPage::refreshTable()
{
    if (!state)
        return;

    const auto list = state->sessionsForCurrentUser();
    table->setRowCount(list.size());

    for (int i = 0; i < list.size(); ++i) {
        const auto &s = list[i];

        table->setItem(i, 0, new QTableWidgetItem(QString::number(s.id)));
        table->setItem(i, 1, new QTableWidgetItem(QString::number(s.computerNumber)));
        table->setItem(i, 2, new QTableWidgetItem(s.rateName));
        table->setItem(i, 3, new QTableWidgetItem(s.plannedStart.toString("dd.MM.yyyy HH:mm")));
        table->setItem(i, 4, new QTableWidgetItem(s.plannedEnd.toString("dd.MM.yyyy HH:mm")));
        table->setItem(i, 5, new QTableWidgetItem(s.statusLabelRu()));

        // Cost + duration
        if (s.status == Session::Status::Active) {
            table->setItem(i, 6, new QTableWidgetItem("(обновляется)"));
            table->setItem(i, 7, new QTableWidgetItem("(обновляется)"));
        } else {
            table->setItem(i, 6, new QTableWidgetItem(QString::number(s.finalCost, 'f', 2)));
            table->setItem(i, 7, new QTableWidgetItem("—"));
        }

        // Action
        QWidget *cell = nullptr;
        if (s.status == Session::Status::Pending) {
            auto *btn = new QPushButton("Отменить");
            btn->setObjectName("DangerButton");
            connect(btn, &QPushButton::clicked, this, [this, id = s.id]() {
                QString err;
                if (!state->cancelBooking(id, &err)) {
                    statusLabel->setText("Ошибка: " + err);
                    statusLabel->setStyleSheet("color:#dc2626;");
                }
            });
            cell = btn;
        } else {
            cell = new QLabel("—");
        }
        table->setCellWidget(i, 8, cell);
    }
}

void ClientBookingPage::onCreateBooking()
{
    if (!state)
        return;

    const int computerId = pcCombo->currentData().toInt();
    const int rateId = rateCombo->currentData().toInt();

    const QDateTime start = startEdit->dateTime();
    const QDateTime end = endEdit->dateTime();

    QString err;
    if (!state->createBooking(computerId, rateId, start, end, &err)) {
        statusLabel->setText("Ошибка: " + err);
        statusLabel->setStyleSheet("color:#dc2626;");
        return;
    }

    statusLabel->setText("Заявка отправлена администратору.");
    statusLabel->setStyleSheet("color:#16a34a;");
}

void ClientBookingPage::onCostUpdated(int sessionId, double cost, qint64 elapsedSeconds)
{
    // Update rows that match sessionId
    for (int row = 0; row < table->rowCount(); ++row) {
        auto *idItem = table->item(row, 0);
        if (!idItem)
            continue;
        if (idItem->text().toInt() != sessionId)
            continue;

        table->setItem(row, 6, new QTableWidgetItem(QString::number(cost, 'f', 2)));
        table->setItem(row, 7, new QTableWidgetItem(fmtDuration(elapsedSeconds)));
        break;
    }
}
