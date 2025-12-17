#include "ReportManager.h"
#include "AppState.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QHBoxLayout>
#include <QDateEdit>
#include <QLabel>
#include <QtMath>

ReportManagerPage::ReportManagerPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    updateMetrics();
    connect(state, &AppState::rentalsUpdated, this, &ReportManagerPage::updateMetrics);
    connect(state, &AppState::carsUpdated, this, &ReportManagerPage::updateMetrics);
}

void ReportManagerPage::setupUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    QLabel *title = new QLabel("Доход", this);
    title->setObjectName("Title");
    QLabel *subtitle = new QLabel("Показатели рассчитываются по выбранному периоду и учитывают оплаченные штрафы.", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    // Строка с датами
    QHBoxLayout *filters = new QHBoxLayout();
    filters->setSpacing(20);

    // Стиль для полей ввода дат
    auto createDateEdit = []() {
        QDateEdit *edit = new QDateEdit();
        edit->setCalendarPopup(true);
        edit->setDisplayFormat("dd.MM.yyyy");
        return edit;
    };

    // Метки для дат
    QLabel *startLabel = new QLabel("Дата начала:");
    QLabel *endLabel = new QLabel("Дата окончания:");

    startEdit = createDateEdit();
    endEdit = createDateEdit();
    startEdit->setDate(state->currentDate.addDays(-7));
    endEdit->setDate(state->currentDate);

    filters->addWidget(startLabel);
    filters->addWidget(startEdit);
    filters->addSpacing(20);
    filters->addWidget(endLabel);
    filters->addWidget(endEdit);
    filters->addStretch();
    mainLayout->addLayout(filters);

    // Обновление метрик при изменении дат
    connect(startEdit, &QDateEdit::dateChanged, this, &ReportManagerPage::updateMetrics);
    connect(endEdit, &QDateEdit::dateChanged, this, &ReportManagerPage::updateMetrics);

    // При изменении текущей даты обновляем конечную дату периода
    connect(state, &AppState::currentDateChanged, this, [this]() {
        endEdit->setDate(state->currentDate);
        updateMetrics();
    });

    mainLayout->addSpacing(20);

    // Стиль для метрик
    auto styleStats = [](QLabel *lbl) {
        lbl->setObjectName("Card");
        lbl->setContentsMargins(12, 12, 12, 12);
    };

    incomeLabel = new QLabel("Общий доход(руб): ...");
    countLabel = new QLabel("Количество аренд: ...");
    loadLabel = new QLabel("Загруженность(%): ...");
    finesLabel = new QLabel("Штрафы(руб): ...");

    styleStats(incomeLabel);
    styleStats(countLabel);
    styleStats(loadLabel);
    styleStats(finesLabel);

    // Добавляем метрики
    mainLayout->addWidget(incomeLabel);
    mainLayout->addWidget(countLabel);
    mainLayout->addWidget(loadLabel);
    mainLayout->addWidget(finesLabel);

    mainLayout->addStretch();
}

double ReportManagerPage::parsePrice(const QString &price) const
{
    bool ok = false;
    double value = price.toDouble(&ok);
    if (!ok)
        value = price.toInt(&ok);
    if (!ok)
        value = 0.0;
    return value;
}

void ReportManagerPage::updateMetrics()
{
    if (!state)
        return;

    QDate start = startEdit->date();
    QDate end = endEdit->date();
    if (start > end)
        std::swap(start, end);

    const int periodDays = qMax(1, start.daysTo(end));
    const int totalFleetDays = qMax(1, state->cars.size() * periodDays);

    double totalIncome = 0.0;
    int rentalsCount = 0;
    int rentalDaysAccum = 0;

    auto considerList = [&](const QList<RentalRequest> &list) {
        for (const RentalRequest &req : list) {
            if (req.startDate.isNull() || req.endDate.isNull())
                continue;
            if (req.endDate < start || req.startDate > end)
                continue;
            int rentalDays = qMax(1, req.startDate.daysTo(req.endDate));
            rentalDaysAccum += rentalDays;
            rentalsCount++;
            if (req.carIndex >= 0 && req.carIndex < state->cars.size()) {
                const CarInfo &car = state->cars[req.carIndex];
                totalIncome += parsePrice(car.price) * rentalDays;
            }
        }
    };

    considerList(state->pendingRentals);
    considerList(state->activeRentals);
    considerList(state->completedRentals);

    // Подсчитываем оплаченные штрафы в выбранном периоде
    double totalFinesIncome = 0.0;
    for (const FineRecord &fine : state->paidFines) {
        if (fine.endDate.isValid() && fine.endDate >= start && fine.endDate <= end) {
            if (fine.carIndex >= 0 && fine.carIndex < state->cars.size()) {
                const CarInfo &car = state->cars[fine.carIndex];
                bool ok = false;
                double basePrice = car.price.toDouble(&ok);
                if (!ok) basePrice = car.price.toInt(&ok);
                if (!ok) basePrice = 0.0;
                const double costPerOverdueDay = basePrice + (basePrice * 0.25);
                const double fineAmount = costPerOverdueDay * fine.overdueDays;
                totalFinesIncome += fineAmount;
            }
        }
    }

    // Общий доход включает доход от аренд и оплаченные штрафы
    double totalRevenue = totalIncome + totalFinesIncome;

    double utilization = (totalFleetDays > 0)
                             ? (static_cast<double>(rentalDaysAccum) / totalFleetDays) * 100.0
                             : 0.0;

    incomeLabel->setText(QString("Общий доход(руб): %1").arg(static_cast<long long>(qRound(totalRevenue))));
    countLabel->setText(QString("Количество аренд: %1").arg(rentalsCount));
    loadLabel->setText(QString("Загруженность(%): %1").arg(QString::number(utilization, 'f', 1)));
    finesLabel->setText(QString("Штрафы(руб): %1").arg(static_cast<long long>(qRound(totalFinesIncome))));
}
