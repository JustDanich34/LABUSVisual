#include "Rental.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QLayout>
#include <QDateEdit>
#include <QSpacerItem>
#include <QScrollArea>
#include "AppState.h"

namespace {

QLabel *placeholder(const QString &text)
{
    QLabel *lbl = new QLabel(text);
    lbl->setWordWrap(true);
    lbl->setObjectName("Subtitle");
    return lbl;
}

QLabel *sectionHeader(const QString &text, QWidget *parent = nullptr)
{
    QLabel *lbl = new QLabel(text, parent);
    lbl->setObjectName("Title");
    QFont f = lbl->font();
    f.setPointSize(18);
    f.setBold(true);
    lbl->setFont(f);
    return lbl;
}

QLabel *infoLabel(const QString &text, QWidget *parent = nullptr)
{
    QLabel *lbl = new QLabel(text, parent);
    lbl->setWordWrap(true);
    return lbl;
}

} // namespace

// -------------------- RentalPage (admin) --------------------

RentalPage::RentalPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    rebuildLists();
    connect(state, &AppState::rentalsUpdated, this, &RentalPage::rebuildLists);
    connect(state, &AppState::carsUpdated, this, &RentalPage::rebuildLists);
}

void RentalPage::setupUi()
{
    auto *main = new QVBoxLayout(this);
    main->setContentsMargins(16, 16, 16, 16);
    main->setSpacing(16);

    auto *title = new QLabel("Аренда (администратор)", this);
    title->setObjectName("Title");
    auto *subtitle = new QLabel("Одобрение заявок, контроль сроков и закрытие сделок.", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    main->addWidget(title);
    main->addWidget(subtitle);
    main->addSpacing(8);

    auto *statsCard = new QFrame(this);
    statsCard->setObjectName("Card");
    auto *stats = new QHBoxLayout(statsCard);
    stats->setContentsMargins(14, 12, 14, 12);
    stats->setSpacing(12);
    auto makeCounter = [](const QString &text) {
        auto *lbl = new QLabel(text);
        lbl->setObjectName("Pill");
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setMinimumWidth(140);
        return lbl;
    };
    pendingCount = makeCounter("На рассмотрении: 0");
    activeCount = makeCounter("Активных: 0");
    stats->addWidget(pendingCount);
    stats->addWidget(activeCount);
    stats->addStretch();
    main->addWidget(statsCard);

    auto *pendingCard = new QFrame(this);
    pendingCard->setObjectName("Card");
    auto *pendingBox = new QVBoxLayout(pendingCard);
    pendingBox->setContentsMargins(14, 12, 14, 12);
    pendingBox->setSpacing(8);
    pendingBox->addWidget(sectionHeader("Заявки в рассмотрении", this));
    pendingScroll = new QScrollArea(pendingCard);
    pendingScroll->setWidgetResizable(true);
    auto *pendingHost = new QWidget(pendingScroll);
    pendingLayout = new QVBoxLayout(pendingHost);
    pendingLayout->setSpacing(12);
    pendingLayout->setContentsMargins(0, 0, 0, 0);
    pendingHost->setLayout(pendingLayout);
    pendingScroll->setWidget(pendingHost);
    pendingBox->addWidget(pendingScroll);
    main->addWidget(pendingCard, 1);

    auto *activeCard = new QFrame(this);
    activeCard->setObjectName("Card");
    auto *activeBox = new QVBoxLayout(activeCard);
    activeBox->setContentsMargins(14, 12, 14, 12);
    activeBox->setSpacing(8);
    activeBox->addWidget(sectionHeader("Активные сделки", this));
    activeScroll = new QScrollArea(activeCard);
    activeScroll->setWidgetResizable(true);
    auto *activeHost = new QWidget(activeScroll);
    activeLayout = new QVBoxLayout(activeHost);
    activeLayout->setSpacing(12);
    activeLayout->setContentsMargins(0, 0, 0, 0);
    activeHost->setLayout(activeLayout);
    activeScroll->setWidget(activeHost);
    activeBox->addWidget(activeScroll);
    main->addWidget(activeCard, 1);
    main->addStretch();
}

void RentalPage::clearLayout(QLayout *layout)
{
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
}

QWidget *RentalPage::createPendingCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    auto *card = new QFrame();
    card->setObjectName("Card");
    
    auto *box = new QVBoxLayout(card);
    box->setContentsMargins(18, 18, 18, 18);
    box->setSpacing(12);

    auto *carLabel = infoLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model), card);
    auto *clientLabel = infoLabel(QString("Клиент: %1").arg(req.clientName), card);
    auto *engineLabel = infoLabel(QString("Двигатель: %1").arg(car.engine), card);
    auto *periodLabel = infoLabel(QString("Период: %1 — %2")
                                  .arg(req.startDate.toString("dd.MM.yyyy"),
                                       req.endDate.toString("dd.MM.yyyy")), card);
    auto *priceLabel = infoLabel(QString("Стоимость: %1 руб/день").arg(car.price), card);
    
    const int days = qMax(1, req.startDate.daysTo(req.endDate));
    const int total = car.price.toInt() * days;
    auto *totalLabel = infoLabel(QString("Итого: %1 руб").arg(total), card);
    QFont totalFont = totalLabel->font();
    totalFont.setBold(true);
    totalLabel->setFont(totalFont);

    box->addWidget(carLabel);
    box->addWidget(clientLabel);
    box->addWidget(engineLabel);
    box->addWidget(periodLabel);
    box->addWidget(priceLabel);
    box->addWidget(totalLabel);
    box->addSpacing(8);

    auto *btns = new QHBoxLayout();
    btns->setSpacing(12);
    auto *decline = new QPushButton("Отклонить", card);
    decline->setObjectName("DangerButton");
    auto *approve = new QPushButton("Одобрить", card);
    approve->setObjectName("PrimaryButton");
    
    connect(decline, &QPushButton::clicked, this, [this, idx=req.carIndex]() { 
        state->declinePendingRental(idx); 
    });
    connect(approve, &QPushButton::clicked, this, [this, idx=req.carIndex, name=req.clientName]() {
        state->confirmRental(idx, name);
    });
    
    btns->addWidget(decline);
    btns->addWidget(approve);
    box->addLayout(btns);
    return card;
}

QWidget *RentalPage::createActiveCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    auto *card = new QFrame();
    card->setObjectName("Card");
    
    auto *box = new QVBoxLayout(card);
    box->setContentsMargins(18, 18, 18, 18);
    box->setSpacing(12);

    auto *carLabel = infoLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model), card);
    auto *clientLabel = infoLabel(QString("Клиент: %1").arg(req.clientName), card);
    auto *engineLabel = infoLabel(QString("Двигатель: %1").arg(car.engine), card);
    auto *periodLabel = infoLabel(QString("Срок: %1 — %2")
                                  .arg(req.startDate.toString("dd.MM.yyyy"),
                                       req.endDate.toString("dd.MM.yyyy")), card);
    auto *priceLabel = infoLabel(QString("Стоимость: %1 руб/день").arg(car.price), card);
    
    const int days = qMax(1, req.startDate.daysTo(req.endDate));
    const int total = car.price.toInt() * days;
    auto *totalLabel = infoLabel(QString("Итого: %1 руб").arg(total), card);
    QFont totalFont = totalLabel->font();
    totalFont.setBold(true);
    totalLabel->setFont(totalFont);
    
    auto *statusLabel = infoLabel("Статус: Активна", card);
    QFont statusFont = statusLabel->font();
    statusFont.setBold(true);
    statusLabel->setFont(statusFont);
    statusLabel->setStyleSheet("color: #16a34a;");

    box->addWidget(carLabel);
    box->addWidget(clientLabel);
    box->addWidget(engineLabel);
    box->addWidget(periodLabel);
    box->addWidget(priceLabel);
    box->addWidget(totalLabel);
    box->addWidget(statusLabel);
    box->addSpacing(8);

    QDate today = state->currentDate;
    bool canClose = today >= req.startDate && today <= req.endDate;

    if (canClose) {
        auto *closeLayout = new QHBoxLayout();
        closeLayout->setSpacing(12);
        auto *closeLabel = new QLabel("Закрыть аренду:", card);
        auto *closeDateEdit = new QDateEdit(today, card);
        closeDateEdit->setMinimumDate(req.startDate);
        closeDateEdit->setMaximumDate(req.endDate);
        closeDateEdit->setCalendarPopup(true);
        closeDateEdit->setDisplayFormat("dd.MM.yyyy");
        auto *closeBtn = new QPushButton("Закрыть", card);
        closeBtn->setObjectName("DangerButton");
        
        connect(closeBtn, &QPushButton::clicked, this, [this, idx=req.carIndex, closeDateEdit]() {
            state->closeRentalEarly(idx, closeDateEdit->date(), QString());
        });
        
        closeLayout->addWidget(closeLabel);
        closeLayout->addWidget(closeDateEdit);
        closeLayout->addWidget(closeBtn);
        closeLayout->addStretch();
        box->addLayout(closeLayout);
    }

    return card;
}

void RentalPage::rebuildLists()
{
    clearLayout(pendingLayout);
    clearLayout(activeLayout);

    if (state->pendingRentals.isEmpty()) {
        pendingLayout->addWidget(placeholder("Нет заявок на рассмотрении."));
    } else {
        for (const RentalRequest &req : state->pendingRentals)
            pendingLayout->addWidget(createPendingCard(req));
    }

    if (state->activeRentals.isEmpty()) {
        activeLayout->addWidget(placeholder("Активные сделки отсутствуют."));
    } else {
        for (const RentalRequest &req : state->activeRentals)
            activeLayout->addWidget(createActiveCard(req));
    }

    updateCounters();
}

// -------------------- ClientRentalPage --------------------

ClientRentalPage::ClientRentalPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    rebuildLists();
    connect(state, &AppState::rentalsUpdated, this, &ClientRentalPage::rebuildLists);
    connect(state, &AppState::carsUpdated, this, &ClientRentalPage::rebuildLists);
    connect(state, &AppState::currentDateChanged, this, &ClientRentalPage::rebuildLists);
}

void ClientRentalPage::setupUi()
{
    auto *main = new QVBoxLayout(this);
    main->setContentsMargins(16, 16, 16, 16);
    main->setSpacing(16);

    auto *title = new QLabel("Аренда (клиент)", this);
    title->setObjectName("Title");
    auto *subtitle = new QLabel("Выберите даты, отправьте заявку и следите за статусом.", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    main->addWidget(title);
    main->addWidget(subtitle);
    main->addSpacing(8);

    auto *statsCard = new QFrame(this);
    statsCard->setObjectName("Card");
    auto *stats = new QHBoxLayout(statsCard);
    stats->setContentsMargins(14, 12, 14, 12);
    stats->setSpacing(12);
    auto makeCounter = [](const QString &text) {
        auto *lbl = new QLabel(text);
        lbl->setObjectName("Pill");
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setMinimumWidth(140);
        return lbl;
    };
    draftCount = makeCounter("Черновики: 0");
    pendingCount = makeCounter("На рассмотрении: 0");
    activeCount = makeCounter("Активно: 0");
    stats->addWidget(draftCount);
    stats->addWidget(pendingCount);
    stats->addWidget(activeCount);
    stats->addStretch();
    main->addWidget(statsCard);

    auto buildSection = [this](const QString &titleText, QVBoxLayout *&targetLayout, QScrollArea *&scroll) {
        auto *card = new QFrame(this);
        card->setObjectName("Card");
        auto *box = new QVBoxLayout(card);
        box->setContentsMargins(14, 12, 14, 12);
        box->setSpacing(8);
        box->addWidget(sectionHeader(titleText, card));
        scroll = new QScrollArea(card);
        scroll->setWidgetResizable(true);
        auto *host = new QWidget(scroll);
        targetLayout = new QVBoxLayout(host);
        targetLayout->setSpacing(12);
        targetLayout->setContentsMargins(0, 0, 0, 0);
        host->setLayout(targetLayout);
        scroll->setWidget(host);
        box->addWidget(scroll);
        return card;
    };

    main->addWidget(buildSection("Черновики (выберите даты)", draftLayout, draftScroll), 1);
    main->addWidget(buildSection("Заявки на рассмотрении", pendingLayout, pendingScroll), 1);
    main->addWidget(buildSection("Ваши активные аренды", activeLayout, activeScroll), 1);
    main->addStretch();
}

void ClientRentalPage::clearLayout(QLayout *layout)
{
    QLayoutItem *child;
    while ((child = layout->takeAt(0)) != nullptr) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
}

QWidget *ClientRentalPage::createDraftCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    auto *card = new QFrame();
    card->setObjectName("Card");
    
    auto *box = new QVBoxLayout(card);
    box->setContentsMargins(18, 18, 18, 18);
    box->setSpacing(12);

    auto *carLabel = infoLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model), card);
    auto *engineLabel = infoLabel(QString("Двигатель: %1").arg(car.engine), card);
    auto *priceLabel = infoLabel(QString("Цена: %1 руб/день").arg(car.price), card);

    box->addWidget(carLabel);
    box->addWidget(engineLabel);
    box->addWidget(priceLabel);
    box->addSpacing(8);

    auto *dates = new QHBoxLayout();
    dates->setSpacing(12);
    auto *startLbl = new QLabel("Дата начала:", card);
    auto *startEdit = new QDateEdit(req.startDate, card);
    startEdit->setDisplayFormat("dd.MM.yyyy");
    startEdit->setCalendarPopup(true);
    auto *endLbl = new QLabel("Дата окончания:", card);
    auto *endEdit = new QDateEdit(req.endDate, card);
    endEdit->setDisplayFormat("dd.MM.yyyy");
    endEdit->setCalendarPopup(true);

    dates->addWidget(startLbl);
    dates->addWidget(startEdit);
    dates->addWidget(endLbl);
    dates->addWidget(endEdit);
    dates->addStretch();
    box->addLayout(dates);

    auto syncDates = [this, idx=req.carIndex, startEdit, endEdit]() {
        if (startEdit->date() <= endEdit->date())
            state->updateDraftRentalDates(idx, startEdit->date(), endEdit->date());
    };
    connect(startEdit, &QDateEdit::dateChanged, this, [syncDates](const QDate &) { syncDates(); });
    connect(endEdit, &QDateEdit::dateChanged, this, [syncDates](const QDate &) { syncDates(); });

    box->addSpacing(8);
    
    const int days = qMax(1, req.startDate.daysTo(req.endDate));
    const int total = car.price.toInt() * days;
    auto *totalLabel = infoLabel(QString("Итого: %1 руб (%2 дней)").arg(total).arg(days), card);
    QFont totalFont = totalLabel->font();
    totalFont.setBold(true);
    totalLabel->setFont(totalFont);
    box->addWidget(totalLabel);
    box->addSpacing(8);

    auto *btns = new QHBoxLayout();
    btns->setSpacing(12);
    auto *cancel = new QPushButton("Отмена", card);
    cancel->setObjectName("DangerButton");
    auto *confirm = new QPushButton("Отправить заявку", card);
    confirm->setObjectName("PrimaryButton");
    
    connect(cancel, &QPushButton::clicked, this, [this, idx=req.carIndex, name=state->currentClientName]() {
        state->removeDraftRental(idx, name);
    });
    connect(confirm, &QPushButton::clicked, this, [this, idx=req.carIndex]() { 
        state->submitDraftRental(idx); 
    });
    
    btns->addWidget(cancel);
    btns->addWidget(confirm);
    box->addLayout(btns);
    return card;
}

QWidget *ClientRentalPage::createPendingCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    auto *card = new QFrame();
    card->setObjectName("Card");
    
    auto *box = new QVBoxLayout(card);
    box->setContentsMargins(18, 18, 18, 18);
    box->setSpacing(12);

    auto *carLabel = infoLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model), card);
    auto *periodLabel = infoLabel(QString("Период: %1 — %2")
                                  .arg(req.startDate.toString("dd.MM.yyyy"),
                                       req.endDate.toString("dd.MM.yyyy")), card);
    
    const int days = qMax(1, req.startDate.daysTo(req.endDate));
    const int total = car.price.toInt() * days;
    auto *totalLabel = infoLabel(QString("Итого: %1 руб (%2 дней)").arg(total).arg(days), card);
    QFont totalFont = totalLabel->font();
    totalFont.setBold(true);
    totalLabel->setFont(totalFont);
    
    auto *statusLabel = infoLabel("Статус: На рассмотрении", card);
    QFont statusFont = statusLabel->font();
    statusFont.setBold(true);
    statusLabel->setFont(statusFont);
    statusLabel->setStyleSheet("color: #2563eb;");

    box->addWidget(carLabel);
    box->addWidget(periodLabel);
    box->addWidget(totalLabel);
    box->addWidget(statusLabel);
    box->addSpacing(8);

    auto *cancel = new QPushButton("Отменить заявку", card);
    cancel->setObjectName("DangerButton");
    connect(cancel, &QPushButton::clicked, this, [this, idx=req.carIndex, name=state->currentClientName]() {
        state->cancelPendingRental(idx, name);
    });
    box->addWidget(cancel);
    return card;
}

QWidget *ClientRentalPage::createActiveCard(const RentalRequest &req)
{
    const CarInfo &car = state->cars[req.carIndex];
    auto *card = new QFrame();
    card->setObjectName("Card");
    
    auto *box = new QVBoxLayout(card);
    box->setContentsMargins(18, 18, 18, 18);
    box->setSpacing(12);

    auto *carLabel = infoLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model), card);
    auto *periodLabel = infoLabel(QString("Срок: %1 — %2")
                                  .arg(req.startDate.toString("dd.MM.yyyy"),
                                       req.endDate.toString("dd.MM.yyyy")), card);
    auto *priceLabel = infoLabel(QString("Стоимость: %1 руб/день").arg(car.price), card);
    
    const int days = qMax(1, req.startDate.daysTo(req.endDate));
    const int total = car.price.toInt() * days;
    auto *totalLabel = infoLabel(QString("Итого: %1 руб (%2 дней)").arg(total).arg(days), card);
    QFont totalFont = totalLabel->font();
    totalFont.setBold(true);
    totalLabel->setFont(totalFont);
    
    auto *statusLabel = infoLabel("Статус: Активна", card);
    QFont statusFont = statusLabel->font();
    statusFont.setBold(true);
    statusLabel->setFont(statusFont);
    statusLabel->setStyleSheet("color: #16a34a;");

    box->addWidget(carLabel);
    box->addWidget(periodLabel);
    box->addWidget(priceLabel);
    box->addWidget(totalLabel);
    box->addWidget(statusLabel);
    box->addSpacing(8);

    QDate today = state->currentDate;
    bool canCloseEarly = today >= req.startDate.addDays(1) && today <= req.endDate;

    if (canCloseEarly) {
        auto *closeLayout = new QHBoxLayout();
        closeLayout->setSpacing(12);
        auto *closeLabel = new QLabel("Закрыть аренду:", card);
        auto *closeDateEdit = new QDateEdit(today, card);
        closeDateEdit->setMinimumDate(req.startDate.addDays(1));
        closeDateEdit->setMaximumDate(req.endDate);
        closeDateEdit->setCalendarPopup(true);
        closeDateEdit->setDisplayFormat("dd.MM.yyyy");
        auto *closeBtn = new QPushButton("Закрыть", card);
        closeBtn->setObjectName("DangerButton");
        
        connect(closeBtn, &QPushButton::clicked, this, [this, idx=req.carIndex, closeDateEdit, name=state->currentClientName]() {
            state->closeRentalEarly(idx, closeDateEdit->date(), name);
        });
        
        closeLayout->addWidget(closeLabel);
        closeLayout->addWidget(closeDateEdit);
        closeLayout->addWidget(closeBtn);
        closeLayout->addStretch();
        box->addLayout(closeLayout);
    }

    return card;
}

void ClientRentalPage::rebuildLists()
{
    clearLayout(draftLayout);
    clearLayout(pendingLayout);
    clearLayout(activeLayout);

    const QString clientName = state->currentClientName;

    QList<RentalRequest> clientDrafts;
    for (const RentalRequest &req : state->draftRentals) {
        QString rentalClientName = req.clientName.isEmpty() ? clientName : req.clientName;
        if (rentalClientName == clientName) {
            clientDrafts.append(req);
        }
    }

    if (clientDrafts.isEmpty())
        draftLayout->addWidget(placeholder("Черновиков нет. Выберите автомобиль на вкладке Автомобили."));
    else
        for (const RentalRequest &req : clientDrafts)
            draftLayout->addWidget(createDraftCard(req));

    QList<RentalRequest> clientPending;
    for (const RentalRequest &req : state->pendingRentals) {
        QString rentalClientName = req.clientName.isEmpty() ? clientName : req.clientName;
        if (rentalClientName == clientName) {
            clientPending.append(req);
        }
    }

    if (clientPending.isEmpty())
        pendingLayout->addWidget(placeholder("Нет заявок на рассмотрении."));
    else
        for (const RentalRequest &req : clientPending)
            pendingLayout->addWidget(createPendingCard(req));

    QList<RentalRequest> clientActive;
    for (const RentalRequest &req : state->activeRentals) {
        QString rentalClientName = req.clientName.isEmpty() ? clientName : req.clientName;
        if (rentalClientName == clientName) {
            clientActive.append(req);
        }
    }

    if (clientActive.isEmpty())
        activeLayout->addWidget(placeholder("Активные аренды отсутствуют."));
    else
        for (const RentalRequest &req : clientActive)
            activeLayout->addWidget(createActiveCard(req));

    updateCounters();
}

void RentalPage::updateCounters()
{
    if (!pendingCount || !activeCount)
        return;
    pendingCount->setText(QString("На рассмотрении: %1").arg(state ? state->pendingRentals.size() : 0));
    activeCount->setText(QString("Активных: %1").arg(state ? state->activeRentals.size() : 0));
}

void ClientRentalPage::updateCounters()
{
    if (!state)
        return;
    const QString clientName = state->currentClientName;
    int drafts = 0, pending = 0, active = 0;
    for (const RentalRequest &req : state->draftRentals) {
        const QString name = req.clientName.isEmpty() ? clientName : req.clientName;
        if (name == clientName)
            drafts++;
    }
    for (const RentalRequest &req : state->pendingRentals) {
        const QString name = req.clientName.isEmpty() ? clientName : req.clientName;
        if (name == clientName)
            pending++;
    }
    for (const RentalRequest &req : state->activeRentals) {
        const QString name = req.clientName.isEmpty() ? clientName : req.clientName;
        if (name == clientName)
            active++;
    }

    draftCount->setText(QString("Черновики: %1").arg(drafts));
    pendingCount->setText(QString("На рассмотрении: %1").arg(pending));
    activeCount->setText(QString("Активно: %1").arg(active));
}
