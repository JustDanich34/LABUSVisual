#include "AdminSessionsPage.h"

#include "club/ClubState.h"

#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

static QTableWidget *makeTable(QWidget *parent, const QStringList &headers)
{
    auto *t = new QTableWidget(parent);
    t->setColumnCount(headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->horizontalHeader()->setMinimumSectionSize(110);
    t->verticalHeader()->setDefaultSectionSize(52);
    t->verticalHeader()->setVisible(false);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    return t;
}

AdminSessionsPage::AdminSessionsPage(ClubState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refresh();

    connect(state, &ClubState::adminQueuesChanged, this, &AdminSessionsPage::refresh);
    connect(state, &ClubState::sessionCostUpdated, this, &AdminSessionsPage::onCostUpdated);
}

void AdminSessionsPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto *title = new QLabel("Заявки и сессии", this);
    title->setObjectName("Title");
    auto *subtitle = new QLabel(
        "Подтверждение записей клиентов, запуск/завершение сессий и учет стоимости по тарифу.",
        this);
    subtitle->setWordWrap(true);
    subtitle->setObjectName("Subtitle");

    statusLabel = new QLabel("", this);
    statusLabel->setObjectName("Subtitle");
    statusLabel->setWordWrap(true);

    root->addWidget(title);
    root->addWidget(subtitle);
    root->addWidget(statusLabel);

    root->addWidget(new QLabel("На подтверждении", this));
    pendingTable = makeTable(this, {"ID", "Клиент", "ПК", "План старт", "План конец", "Тариф", "Действие"});
    pendingTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    pendingTable->horizontalHeader()->resizeSection(6, 220);
    root->addWidget(pendingTable, 1);

    root->addWidget(new QLabel("Подтвержденные (можно начать)", this));
    confirmedTable = makeTable(this, {"ID", "Клиент", "ПК", "План старт", "План конец", "Тариф", "Действие"});
    confirmedTable->horizontalHeader()->setSectionResizeMode(6, QHeaderView::ResizeToContents);
    confirmedTable->horizontalHeader()->resizeSection(6, 220);
    root->addWidget(confirmedTable, 1);

    root->addWidget(new QLabel("Активные (стоимость в реальном времени)", this));
    activeTable = makeTable(this, {"ID", "Клиент", "ПК", "Старт", "Тариф", "Стоимость", "Прошло", "Действие"});
    activeTable->horizontalHeader()->setSectionResizeMode(7, QHeaderView::ResizeToContents);
    activeTable->horizontalHeader()->resizeSection(7, 200);
    root->addWidget(activeTable, 1);
}

QString AdminSessionsPage::fmtDuration(qint64 secs) const
{
    const qint64 h = secs / 3600;
    const qint64 m = (secs % 3600) / 60;
    const qint64 s = secs % 60;
    return QString("%1:%2:%3")
        .arg(h, 2, 10, QChar('0'))
        .arg(m, 2, 10, QChar('0'))
        .arg(s, 2, 10, QChar('0'));
}

void AdminSessionsPage::refresh()
{
    if (!state)
        return;

    refreshPending();
    refreshConfirmed();
    refreshActive();
}

void AdminSessionsPage::refreshPending()
{
    const auto list = state->pendingSessions();
    pendingTable->setRowCount(list.size());

    for (int i = 0; i < list.size(); ++i) {
        const auto &s = list[i];
        pendingTable->setItem(i, 0, new QTableWidgetItem(QString::number(s.id)));
        pendingTable->setItem(i, 1, new QTableWidgetItem(s.username));
        pendingTable->setItem(i, 2, new QTableWidgetItem(QString::number(s.computerNumber)));
        pendingTable->setItem(i, 3, new QTableWidgetItem(s.plannedStart.toString("dd.MM.yyyy HH:mm")));
        pendingTable->setItem(i, 4, new QTableWidgetItem(s.plannedEnd.toString("dd.MM.yyyy HH:mm")));
        pendingTable->setItem(i, 5, new QTableWidgetItem(s.rateName));

        auto *cell = new QWidget();
        auto *row = new QHBoxLayout(cell);
        row->setContentsMargins(6, 2, 6, 2);
        row->setSpacing(10);

        auto *decl = new QPushButton("Отклонить");
        decl->setObjectName("DangerButton");
        decl->setMinimumWidth(110);
        decl->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        auto *conf = new QPushButton("Подтвердить");
        conf->setObjectName("PrimaryButton");
        conf->setMinimumWidth(120);
        conf->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        connect(decl, &QPushButton::clicked, this, [this, id = s.id]() {
            QString err;
            if (!state->declineBooking(id, &err)) {
                statusLabel->setText("Ошибка: " + err);
                statusLabel->setStyleSheet("color:#dc2626;");
            }
        });
        connect(conf, &QPushButton::clicked, this, [this, id = s.id]() {
            QString err;
            if (!state->confirmBooking(id, &err)) {
                statusLabel->setText("Ошибка: " + err);
                statusLabel->setStyleSheet("color:#dc2626;");
            }
        });

        row->addWidget(decl);
        row->addWidget(conf);
        row->addStretch();
        cell->setMinimumWidth(200);
        pendingTable->setCellWidget(i, 6, cell);
    }
}

void AdminSessionsPage::refreshConfirmed()
{
    const auto list = state->confirmedSessions();
    confirmedTable->setRowCount(list.size());

    for (int i = 0; i < list.size(); ++i) {
        const auto &s = list[i];
        confirmedTable->setItem(i, 0, new QTableWidgetItem(QString::number(s.id)));
        confirmedTable->setItem(i, 1, new QTableWidgetItem(s.username));
        confirmedTable->setItem(i, 2, new QTableWidgetItem(QString::number(s.computerNumber)));
        confirmedTable->setItem(i, 3, new QTableWidgetItem(s.plannedStart.toString("dd.MM.yyyy HH:mm")));
        confirmedTable->setItem(i, 4, new QTableWidgetItem(s.plannedEnd.toString("dd.MM.yyyy HH:mm")));
        confirmedTable->setItem(i, 5, new QTableWidgetItem(s.rateName));

        auto *start = new QPushButton("Начать сессию");
        start->setObjectName("PrimaryButton");
        start->setMinimumWidth(130);
        start->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        connect(start, &QPushButton::clicked, this, [this, id = s.id]() {
            QString err;
            if (!state->startSession(id, &err)) {
                statusLabel->setText("Ошибка: " + err);
                statusLabel->setStyleSheet("color:#dc2626;");
            }
        });
        auto *wrap = new QWidget();
        auto *row = new QHBoxLayout(wrap);
        row->setContentsMargins(6, 2, 6, 2);
        row->addWidget(start);
        wrap->setMinimumWidth(180);
        confirmedTable->setCellWidget(i, 6, wrap);
    }
}

void AdminSessionsPage::refreshActive()
{
    const auto list = state->activeSessions();
    activeTable->setRowCount(list.size());

    for (int i = 0; i < list.size(); ++i) {
        const auto &s = list[i];
        activeTable->setItem(i, 0, new QTableWidgetItem(QString::number(s.id)));
        activeTable->setItem(i, 1, new QTableWidgetItem(s.username));
        activeTable->setItem(i, 2, new QTableWidgetItem(QString::number(s.computerNumber)));
        activeTable->setItem(i, 3, new QTableWidgetItem(s.actualStart.toString("dd.MM.yyyy HH:mm")));
        activeTable->setItem(i, 4, new QTableWidgetItem(s.rateName));

        activeTable->setItem(i, 5, new QTableWidgetItem("(обновляется)"));
        activeTable->setItem(i, 6, new QTableWidgetItem("(обновляется)"));

        auto *end = new QPushButton("Завершить");
        end->setObjectName("DangerButton");
        end->setMinimumWidth(110);
        end->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        connect(end, &QPushButton::clicked, this, [this, id = s.id]() {
            QString err;
            if (!state->endSession(id, &err)) {
                statusLabel->setText("Ошибка: " + err);
                statusLabel->setStyleSheet("color:#dc2626;");
            }
        });
        auto *wrap = new QWidget();
        auto *row = new QHBoxLayout(wrap);
        row->setContentsMargins(6, 2, 6, 2);
        row->addWidget(end);
        wrap->setMinimumWidth(160);
        activeTable->setCellWidget(i, 7, wrap);
    }
}

void AdminSessionsPage::onCostUpdated(int sessionId, double cost, qint64 elapsedSeconds)
{
    // Update active rows
    for (int row = 0; row < activeTable->rowCount(); ++row) {
        auto *idItem = activeTable->item(row, 0);
        if (!idItem)
            continue;
        if (idItem->text().toInt() != sessionId)
            continue;

        activeTable->setItem(row, 5, new QTableWidgetItem(QString::number(cost, 'f', 2)));
        activeTable->setItem(row, 6, new QTableWidgetItem(fmtDuration(elapsedSeconds)));
        break;
    }
}
