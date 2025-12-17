#include "Fine.h"
#include "AppState.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QHBoxLayout>
#include <QtMath>

FinePage::FinePage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    rebuildCards();
    connect(state, &AppState::rentalsUpdated, this, &FinePage::rebuildCards);
    connect(state, &AppState::carsUpdated, this, &FinePage::rebuildCards);
    connect(state, &AppState::currentDateChanged, this, &FinePage::rebuildCards);
}

void FinePage::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    QLabel *title = new QLabel("Штрафы (администратор)", this);
    title->setObjectName("Title");
    QLabel *subtitle = new QLabel("Просрочки по активным арендам рассчитываются от текущей даты.", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);
    cardsLayout = new QVBoxLayout();
    cardsLayout->setSpacing(16);
    mainLayout->addLayout(cardsLayout);
    mainLayout->addStretch();

}

void FinePage::clearLayout(QLayout *layout)
{
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
}

void FinePage::rebuildCards()
{
    clearLayout(cardsLayout);
    if (state->fines.isEmpty()) {
        QLabel *empty = new QLabel("Задолженности по штрафам отсутствуют.");
        empty->setStyleSheet("color:#c0c0c0;font-size:19px;font-family:Tahoma;");
        cardsLayout->addWidget(empty);
        return;
    }
    for (const FineRecord &record : state->fines) {
        cardsLayout->addWidget(buildFineCard(record));
    }
}

QWidget *FinePage::buildFineCard(const FineRecord &record)
{
    const CarInfo car = state->cars.value(record.carIndex);
    bool ok = false;
    double basePrice = car.price.toDouble(&ok);
    if (!ok) basePrice = car.price.toInt(&ok);
    if (!ok) basePrice = 0.0;
    // За каждый просроченный день: стоимость аренды + 25% штрафа
    const double costPerOverdueDay = basePrice + (basePrice * 0.25); // basePrice * 1.25
    const double nextPayment = costPerOverdueDay;
    const double totalPenalty = costPerOverdueDay * record.overdueDays;

    auto formatMoney = [](double value) {
        return QString::number(qRound(value));
    };

    QFrame *card = new QFrame();
    card->setObjectName("Card");
    QVBoxLayout *layout = new QVBoxLayout(card);
    auto addLine = [layout](const QString &text) {
        QLabel *lbl = new QLabel(text);
        lbl->setWordWrap(true);
        layout->addWidget(lbl);
    };

    addLine(QString("Автомобиль: %1 %2").arg(car.mark, car.model));
    addLine(QString("Клиент: %1").arg(record.clientName));
    addLine(QString("Тип двигателя: %1").arg(car.engine));
    addLine(QString("Дата начала:  %1").arg(record.startDate.toString("dd.MM.yy")));
    addLine(QString("Дата окончания:  %1").arg(record.endDate.toString("dd.MM.yy")));
    layout->addSpacing(4);
    addLine(QString("Период (дней): %1").arg(record.rentalDays));
    addLine(QString("Стоимость (руб): %1").arg(car.price));
    addLine(QString("Просрочено (дней): %1").arg(record.overdueDays));
    addLine(QString("Далее оплата (руб): %1").arg(formatMoney(nextPayment)));

    QLabel *total = new QLabel(QString("К оплате: %1 руб.").arg(formatMoney(totalPenalty)));
    total->setStyleSheet("color:#8b0000;font-size:20px;font-weight:bold;font-family:Tahoma;");
    layout->addWidget(total);
    return card;
}

// -------- Client Fine ----------

ClientFinePage::ClientFinePage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refreshInfo();
    connect(state, &AppState::rentalsUpdated, this, &ClientFinePage::refreshInfo);
    connect(state, &AppState::carsUpdated, this, &ClientFinePage::refreshInfo);
    // Подключаемся к сигналу обновления текущей даты для пересчета штрафов
    connect(state, &AppState::currentDateChanged, this, &ClientFinePage::refreshInfo);
}

void ClientFinePage::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    QLabel *title = new QLabel("Штрафы (клиент)", this);
    title->setObjectName("Title");
    QLabel *subtitle = new QLabel("Штраф начисляется как (цена/день + 25%) за каждый просроченный день.", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);
    QLabel *warning = new QLabel("За нарушение сроков аренды дополнительно начисляется 25% к стоимости за каждый просроченный день!");
    warning->setWordWrap(true);
    mainLayout->addWidget(warning);

    cardsLayout = new QVBoxLayout();
    cardsLayout->setSpacing(16);
    mainLayout->addLayout(cardsLayout);
    mainLayout->addStretch();
}

void ClientFinePage::clearLayout(QLayout *layout)
{
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
}

QWidget *ClientFinePage::buildFineCard(const FineRecord &record)
{
    const CarInfo car = state->cars.value(record.carIndex);
    bool ok = false;
    double basePrice = car.price.toDouble(&ok);
    if (!ok) basePrice = car.price.toInt(&ok);
    if (!ok) basePrice = 0.0;
    // За каждый просроченный день: стоимость аренды + 25% штрафа
    const double costPerOverdueDay = basePrice + (basePrice * 0.25); // basePrice * 1.25
    const double totalPenalty = costPerOverdueDay * record.overdueDays;

    auto formatMoney = [](double value) {
        return QString::number(qRound(value));
    };

    QFrame *card = new QFrame();
    card->setObjectName("Card");
    QVBoxLayout *layout = new QVBoxLayout(card);
    auto addLine = [layout](const QString &text) {
        QLabel *lbl = new QLabel(text);
        lbl->setWordWrap(true);
        layout->addWidget(lbl);
    };

    addLine(QString("Автомобиль: %1 %2").arg(car.mark, car.model));
    addLine(QString("Клиент: %1").arg(record.clientName));
    addLine(QString("Дата начала: %1").arg(record.startDate.toString("dd.MM.yy")));
    addLine(QString("Дата окончания: %1").arg(record.endDate.toString("dd.MM.yy")));
    layout->addSpacing(4);
    addLine(QString("Период (дней): %1").arg(record.rentalDays));
    addLine(QString("Стоимость (руб): %1").arg(car.price));
    addLine(QString("Просрочено (дней): %1").arg(record.overdueDays));

    QLabel *total = new QLabel(QString("К оплате: %1 руб.").arg(formatMoney(totalPenalty)));
    total->setStyleSheet("color:#8b0000;font-size:20px;font-weight:bold;font-family:Tahoma;");
    layout->addWidget(total);

    // Добавляем кнопку погашения штрафа
    QPushButton *payBtn = new QPushButton("Оплатить штраф");
    payBtn->setObjectName("PrimaryButton");
    connect(payBtn, &QPushButton::clicked, this, [this, idx=record.carIndex, name=record.clientName]() {
        state->payFine(idx, name);
    });
    layout->addWidget(payBtn);

    return card;
}

void ClientFinePage::refreshInfo()
{
    clearLayout(cardsLayout);
    const QString clientName = state->currentClientName; // Имя текущего клиента

    // Ищем штрафы для этого клиента
    QList<FineRecord> clientFines;
    for (const FineRecord &fine : state->fines) {
        if (fine.clientName == clientName) {
            clientFines.append(fine);
        }
    }

    if (clientFines.isEmpty()) {
        QLabel *empty = new QLabel("Штрафы не найдены. Соблюдайте сроки аренды для избежания дополнительных начислений.");
        empty->setStyleSheet("color:#c0c0c0;font-size:19px;font-family:Tahoma;");
        cardsLayout->addWidget(empty);
    } else {
        for (const FineRecord &fine : clientFines) {
            cardsLayout->addWidget(buildFineCard(fine));
        }
    }
}
