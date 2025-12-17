#include "AdminHomePage.h"

#include "AppState.h"

#include <QDateEdit>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QtGlobal>

namespace {

static int rentalDaysSafe(const QDate &start, const QDate &end)
{
    return qMax(1, start.daysTo(end));
}

static bool nameMatches(const QString &needle, const QString &haystack)
{
    if (needle.isEmpty() || haystack.isEmpty())
        return false;
    return haystack.contains(needle, Qt::CaseInsensitive);
}

} // namespace

AdminHomePage::AdminHomePage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();

    connect(this->state, &AppState::currentDateChanged, this, [this] {
        if (!this->state)
            return;
        dateEdit->setDate(this->state->currentDate);
    });
}

void AdminHomePage::setupUi()
{
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(16);

    // Left card: date control
    auto *dateCard = new QFrame(this);
    dateCard->setObjectName("Card");
    dateCard->setMinimumWidth(320);

    auto *dateLayout = new QVBoxLayout(dateCard);
    dateLayout->setContentsMargins(18, 18, 18, 18);
    dateLayout->setSpacing(10);

    auto *dateTitle = new QLabel("Текущая дата", dateCard);
    dateTitle->setObjectName("Title");

    dateEdit = new QDateEdit(dateCard);
    dateEdit->setCalendarPopup(true);
    dateEdit->setDisplayFormat("dd.MM.yyyy");
    dateEdit->setDate(state ? state->currentDate : QDate::currentDate());

    auto *applyDate = new QPushButton("Применить", dateCard);
    applyDate->setObjectName("PrimaryButton");

    auto *hint = new QLabel("Изменение даты пересчитает штрафы и обновит данные на вкладках.", dateCard);
    hint->setWordWrap(true);
    hint->setObjectName("Subtitle");

    dateLayout->addWidget(dateTitle);
    dateLayout->addWidget(hint);
    dateLayout->addSpacing(8);
    dateLayout->addWidget(dateEdit);
    dateLayout->addWidget(applyDate);
    dateLayout->addStretch(1);

    connect(applyDate, &QPushButton::clicked, this, [this] {
        if (!state)
            return;
        state->setCurrentDate(dateEdit->date());
    });

    // Right side: search + result
    auto *rightCol = new QVBoxLayout();
    rightCol->setSpacing(16);

    auto *searchCard = new QFrame(this);
    searchCard->setObjectName("Card");

    auto *searchLayout = new QVBoxLayout(searchCard);
    searchLayout->setContentsMargins(18, 18, 18, 18);
    searchLayout->setSpacing(10);

    auto *searchTitle = new QLabel("Поиск клиента", searchCard);
    searchTitle->setObjectName("Title");

    clientEdit = new QLineEdit(searchCard);
    clientEdit->setPlaceholderText("Введите Фамилию Имя (например: Иванов Иван)");

    auto *searchBtn = new QPushButton("Найти аренду", searchCard);
    searchBtn->setObjectName("PrimaryButton");

    statusLabel = new QLabel("", searchCard);
    statusLabel->setWordWrap(true);

    searchLayout->addWidget(searchTitle);
    searchLayout->addWidget(new QLabel("Кого ищем", searchCard));
    searchLayout->addWidget(clientEdit);
    searchLayout->addWidget(searchBtn);
    searchLayout->addWidget(statusLabel);

    connect(searchBtn, &QPushButton::clicked, this, &AdminHomePage::runSearch);
    connect(clientEdit, &QLineEdit::returnPressed, searchBtn, &QPushButton::click);

    auto *resultCard = new QFrame(this);
    resultCard->setObjectName("Card");

    auto *resultLayout = new QVBoxLayout(resultCard);
    resultLayout->setContentsMargins(18, 18, 18, 18);
    resultLayout->setSpacing(8);

    auto *resultTitle = new QLabel("Детали аренды", resultCard);
    resultTitle->setObjectName("Title");

    carLabel = new QLabel("Автомобиль: —", resultCard);
    clientLabel = new QLabel("Клиент: —", resultCard);
    engineLabel = new QLabel("Двигатель: —", resultCard);
    dateStartLabel = new QLabel("Дата начала: —", resultCard);
    dateEndLabel = new QLabel("Дата окончания: —", resultCard);
    periodLabel = new QLabel("Период (дней): —", resultCard);
    priceLabel = new QLabel("Стоимость (руб): —", resultCard);

    for (auto *l : {carLabel, clientLabel, engineLabel, dateStartLabel, dateEndLabel, periodLabel, priceLabel}) {
        l->setWordWrap(true);
    }

    resultLayout->addWidget(resultTitle);
    resultLayout->addWidget(carLabel);
    resultLayout->addWidget(clientLabel);
    resultLayout->addWidget(engineLabel);
    resultLayout->addSpacing(4);
    resultLayout->addWidget(dateStartLabel);
    resultLayout->addWidget(dateEndLabel);
    resultLayout->addWidget(periodLabel);
    resultLayout->addWidget(priceLabel);
    resultLayout->addStretch(1);

    rightCol->addWidget(searchCard);
    rightCol->addWidget(resultCard, 1);

    root->addWidget(dateCard);
    root->addLayout(rightCol, 1);
}

void AdminHomePage::runSearch()
{
    if (!state)
        return;

    const QString needle = clientEdit->text().trimmed();
    if (needle.isEmpty()) {
        statusLabel->setText("Введите имя клиента для поиска.");
        return;
    }

    auto tryFind = [&](const QList<RentalRequest> &list, RentalRequest &out) -> bool {
        for (const auto &r : list) {
            const QString name = r.clientName.isEmpty() ? state->currentClientName : r.clientName;
            if (nameMatches(needle, name)) {
                out = r;
                out.clientName = name;
                return true;
            }
        }
        return false;
    };

    RentalRequest found;
    bool ok = tryFind(state->activeRentals, found) ||
              tryFind(state->pendingRentals, found) ||
              tryFind(state->completedRentals, found);

    if (!ok || found.carIndex < 0 || found.carIndex >= state->cars.size()) {
        statusLabel->setText("Клиент не найден в арендах. Проверьте ввод.");
        carLabel->setText("Автомобиль: —");
        clientLabel->setText("Клиент: —");
        engineLabel->setText("Двигатель: —");
        dateStartLabel->setText("Дата начала: —");
        dateEndLabel->setText("Дата окончания: —");
        periodLabel->setText("Период (дней): —");
        priceLabel->setText("Стоимость (руб): —");
        return;
    }

    const CarInfo &car = state->cars[found.carIndex];
    const int days = rentalDaysSafe(found.startDate, found.endDate);
    const int totalCost = car.price.toInt() * days;

    statusLabel->setText("Найдена аренда клиента: " + found.clientName);
    carLabel->setText(QString("Автомобиль: %1 %2").arg(car.mark, car.model));
    clientLabel->setText(QString("Клиент: %1").arg(found.clientName));
    engineLabel->setText(QString("Двигатель: %1").arg(car.engine));
    dateStartLabel->setText(QString("Дата начала: %1").arg(found.startDate.toString("dd.MM.yyyy")));
    dateEndLabel->setText(QString("Дата окончания: %1").arg(found.endDate.toString("dd.MM.yyyy")));
    periodLabel->setText(QString("Период (дней): %1").arg(days));
    priceLabel->setText(QString("Стоимость (руб): %1").arg(totalCost));
}
