#include "ClientHomePage.h"

#include "AppState.h"

#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtGlobal>

ClientHomePage::ClientHomePage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refresh();

    connect(state, &AppState::rentalsUpdated, this, &ClientHomePage::refresh);
    connect(state, &AppState::carsUpdated, this, &ClientHomePage::refresh);
    connect(state, &AppState::currentDateChanged, this, &ClientHomePage::refresh);
}

void ClientHomePage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    titleLabel = new QLabel(this);
    titleLabel->setObjectName("Title");

    hintLabel = new QLabel(this);
    hintLabel->setWordWrap(true);
    hintLabel->setObjectName("Subtitle");

    table = new QTableWidget(this);
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Авто", "Двигатель", "Период", "Цена/день", "Итого", "Статус"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionMode(QAbstractItemView::NoSelection);

    root->addWidget(titleLabel);
    root->addWidget(hintLabel);
    root->addWidget(table, 1);
}

void ClientHomePage::refresh()
{
    if (!state)
        return;

    const QString clientName = state->currentClientName;
    titleLabel->setText(QString("Добро пожаловать, %1").arg(clientName));
    hintLabel->setText(QString("Текущая дата: %1. Здесь показываются ваши активные аренды.")
                           .arg(state->currentDate.toString("dd.MM.yyyy")));

    QList<RentalRequest> active;
    for (const auto &r : state->activeRentals) {
        const QString rn = r.clientName.isEmpty() ? clientName : r.clientName;
        if (rn == clientName)
            active.append(r);
    }

    table->setRowCount(active.size());
    for (int i = 0; i < active.size(); ++i) {
        const auto &r = active[i];
        if (r.carIndex < 0 || r.carIndex >= state->cars.size())
            continue;
        const auto &car = state->cars[r.carIndex];

        const int days = qMax(1, r.startDate.daysTo(r.endDate));
        const int total = car.price.toInt() * days;

        auto *autoItem = new QTableWidgetItem(QString("%1 %2").arg(car.mark, car.model));
        auto *engItem = new QTableWidgetItem(car.engine);
        auto *periodItem = new QTableWidgetItem(QString("%1 — %2")
                                                    .arg(r.startDate.toString("dd.MM.yyyy"),
                                                         r.endDate.toString("dd.MM.yyyy")));
        auto *priceItem = new QTableWidgetItem(car.price);
        auto *totalItem = new QTableWidgetItem(QString::number(total));
        auto *statusItem = new QTableWidgetItem("Активна");

        for (auto *it : {autoItem, engItem, periodItem, priceItem, totalItem, statusItem}) {
            it->setTextAlignment(Qt::AlignCenter);
        }

        table->setItem(i, 0, autoItem);
        table->setItem(i, 1, engItem);
        table->setItem(i, 2, periodItem);
        table->setItem(i, 3, priceItem);
        table->setItem(i, 4, totalItem);
        table->setItem(i, 5, statusItem);
    }

    if (active.isEmpty()) {
        hintLabel->setText(hintLabel->text() + "\n\nАктивных аренд нет — выберите автомобиль на вкладке «Автомобили»." );
    }
}
