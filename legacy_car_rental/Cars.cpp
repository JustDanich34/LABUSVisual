#include "Cars.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QMenu>
#include <QInputDialog>
#include <QMessageBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QSet>
#include <QFont>
#include <QVariant>
#include <QComboBox>
#include <QLineEdit>
#include <QStringList>
#include <QtGlobal>
#include <QFrame>
#include <QGridLayout>
#include <QScrollArea>
#include <QTableWidget>
#include <QHeaderView>
#include <algorithm>
#include "AppState.h"


CarsPage::CarsPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    activeRowIdx = -1;
    setupUi();
    rebuildFilters();
    applyFilters();

    connect(state, &AppState::carsUpdated, this, [this]{
        rebuildFilters();
        applyFilters();
    });
}

void CarsPage::setupUi()
{
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto *title = new QLabel("Автомобили", this);
    title->setObjectName("Title");
    auto *subtitle = new QLabel("Управление автопарком: быстрый поиск, фильтры и операции с карточкой.", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    // Stat badges
    auto *statsFrame = new QFrame(this);
    statsFrame->setObjectName("Card");
    auto *statsLayout = new QHBoxLayout(statsFrame);
    statsLayout->setContentsMargins(14, 12, 14, 12);
    statsLayout->setSpacing(12);

    auto makeBadge = [](const QString &text) {
        auto *lbl = new QLabel(text);
        lbl->setObjectName("Pill");
        lbl->setMinimumWidth(120);
        lbl->setAlignment(Qt::AlignCenter);
        return lbl;
    };
    totalBadge = makeBadge("Всего: 0");
    freeBadge = makeBadge("Свободно: 0");
    busyBadge = makeBadge("Занято: 0");
    pendingBadge = makeBadge("На рассмотрении: 0");

    statsLayout->addWidget(totalBadge);
    statsLayout->addWidget(freeBadge);
    statsLayout->addWidget(busyBadge);
    statsLayout->addWidget(pendingBadge);
    statsLayout->addStretch();

    mainLayout->addWidget(statsFrame);

    // Filters row
    auto *filtersFrame = new QFrame(this);
    filtersFrame->setObjectName("Card");
    auto *filters = new QGridLayout(filtersFrame);
    filters->setContentsMargins(14, 12, 14, 12);
    filters->setHorizontalSpacing(10);
    filters->setVerticalSpacing(10);

    searchEdit = new QLineEdit(this);
    searchEdit->setPlaceholderText("Поиск по бренду/модели/двигателю...");

    markFilter = new QComboBox(this);
    engineFilter = new QComboBox(this);
    modelFilter = new QComboBox(this);
    statusFilter = new QComboBox(this);

    markFilter->setMinimumWidth(160);
    engineFilter->setMinimumWidth(160);
    modelFilter->setMinimumWidth(160);
    statusFilter->setMinimumWidth(160);

    sortPriceBtn = new QPushButton("Сортировать по цене", this);
    clearBtn = new QPushButton("Сброс", this);

    filters->addWidget(searchEdit, 0, 0, 1, 4);
    filters->addWidget(markFilter, 1, 0);
    filters->addWidget(engineFilter, 1, 1);
    filters->addWidget(modelFilter, 1, 2);
    filters->addWidget(statusFilter, 1, 3);
    filters->addWidget(sortPriceBtn, 2, 0, 1, 2);
    filters->addWidget(clearBtn, 2, 2, 1, 2, Qt::AlignRight);

    mainLayout->addWidget(filtersFrame);

    // Cards list instead of table
    listScroll = new QScrollArea(this);
    listScroll->setWidgetResizable(true);
    auto *host = new QWidget(listScroll);
    cardsLayout = new QVBoxLayout(host);
    cardsLayout->setSpacing(12);
    cardsLayout->setContentsMargins(0, 0, 0, 0);
    host->setLayout(cardsLayout);
    listScroll->setWidget(host);

    mainLayout->addWidget(listScroll, 1);

    // Actions
    auto *btnRow = new QHBoxLayout();
    btnRow->setSpacing(10);

    selectionHint = new QLabel("Выберите строку для редактирования", this);
    selectionHint->setObjectName("Subtitle");

    addBtn = new QPushButton("Создать", this);
    addBtn->setObjectName("PrimaryButton");

    editBtn = new QPushButton("Изменить", this);
    delBtn = new QPushButton("Удалить", this);
    delBtn->setObjectName("DangerButton");

    btnRow->addWidget(selectionHint, 1);
    btnRow->addWidget(addBtn);
    btnRow->addWidget(editBtn);
    btnRow->addWidget(delBtn);
    btnRow->addStretch(1);

    mainLayout->addLayout(btnRow);

    // Wiring
    connect(addBtn, &QPushButton::clicked, this, &CarsPage::onAddCar);
    connect(editBtn, &QPushButton::clicked, this, &CarsPage::onEditCar);
    connect(delBtn, &QPushButton::clicked, this, &CarsPage::onDeleteCar);

    connect(searchEdit, &QLineEdit::textChanged, this, &CarsPage::applyFilters);
    connect(markFilter, &QComboBox::currentIndexChanged, this, &CarsPage::applyFilters);
    connect(engineFilter, &QComboBox::currentIndexChanged, this, &CarsPage::applyFilters);
    connect(modelFilter, &QComboBox::currentIndexChanged, this, &CarsPage::applyFilters);
    connect(statusFilter, &QComboBox::currentIndexChanged, this, &CarsPage::applyFilters);

    connect(sortPriceBtn, &QPushButton::clicked, this, &CarsPage::sortCarsByPrice);
    connect(clearBtn, &QPushButton::clicked, this, [this] {
        searchEdit->clear();
        markFilter->setCurrentIndex(0);
        engineFilter->setCurrentIndex(0);
        modelFilter->setCurrentIndex(0);
        statusFilter->setCurrentIndex(0);
        sortEnabled = false;
        sortAscending = true;
        sortPriceBtn->setText("Сортировать по цене");
        applyFilters();
    });

    updateSelectionHint();
}

void CarsPage::rebuildFilters()
{
    auto unique = [](const QList<CarInfo> &cars, auto getter) {
        QSet<QString> set;
        for (const auto &c : cars) {
            const QString v = getter(c).trimmed();
            if (!v.isEmpty())
                set.insert(v);
        }
        QStringList list = set.values();
        std::sort(list.begin(), list.end(), [](const QString &a, const QString &b) {
            return a.localeAwareCompare(b) < 0;
        });
        return list;
    };

    const int prevMark = markFilter->currentIndex();
    const int prevEngine = engineFilter->currentIndex();
    const int prevModel = modelFilter->currentIndex();
    const int prevStatus = statusFilter->currentIndex();

    markFilter->blockSignals(true);
    engineFilter->blockSignals(true);
    modelFilter->blockSignals(true);
    statusFilter->blockSignals(true);

    markFilter->clear();
    engineFilter->clear();
    modelFilter->clear();
    statusFilter->clear();

    markFilter->addItem("Все бренды", "");
    engineFilter->addItem("Все двигатели", "");
    modelFilter->addItem("Все модели", "");
    statusFilter->addItem("Все статусы", "");

    for (const auto &v : unique(state->cars, [](const CarInfo &c) { return c.mark; }))
        markFilter->addItem(v, v);
    for (const auto &v : unique(state->cars, [](const CarInfo &c) { return c.engine; }))
        engineFilter->addItem(v, v);
    for (const auto &v : unique(state->cars, [](const CarInfo &c) { return c.model; }))
        modelFilter->addItem(v, v);
    for (const auto &v : unique(state->cars, [](const CarInfo &c) { return c.status; }))
        statusFilter->addItem(v, v);

    // try restore selection (best-effort)
    markFilter->setCurrentIndex(qMax(0, prevMark));
    engineFilter->setCurrentIndex(qMax(0, prevEngine));
    modelFilter->setCurrentIndex(qMax(0, prevModel));
    statusFilter->setCurrentIndex(qMax(0, prevStatus));

    markFilter->blockSignals(false);
    engineFilter->blockSignals(false);
    modelFilter->blockSignals(false);
    statusFilter->blockSignals(false);
}

QList<int> CarsPage::filteredIndexes() const
{
    QList<int> idxs;
    if (!state)
        return idxs;

    const QString q = searchEdit->text().trimmed();
    const QString mark = markFilter->currentData().toString();
    const QString engine = engineFilter->currentData().toString();
    const QString model = modelFilter->currentData().toString();
    const QString status = statusFilter->currentData().toString();

    auto containsCI = [](const QString &hay, const QString &needle) {
        if (needle.isEmpty())
            return true;
        return hay.contains(needle, Qt::CaseInsensitive);
    };

    for (int i = 0; i < state->cars.size(); ++i) {
        const auto &c = state->cars[i];
        if (!mark.isEmpty() && c.mark != mark)
            continue;
        if (!engine.isEmpty() && c.engine != engine)
            continue;
        if (!model.isEmpty() && c.model != model)
            continue;
        if (!status.isEmpty() && c.status != status)
            continue;

        if (!q.isEmpty()) {
            const QString combined = c.mark + " " + c.model + " " + c.engine + " " + c.status + " " + c.price;
            if (!containsCI(combined, q))
                continue;
        }

        idxs.append(i);
    }

    if (sortEnabled) {
        std::sort(idxs.begin(), idxs.end(), [this](int a, int b) {
            const int pa = state->cars[a].price.toInt();
            const int pb = state->cars[b].price.toInt();
            return sortAscending ? (pa < pb) : (pa > pb);
        });
    }

    return idxs;
}

void CarsPage::fillTable(const QList<int> &carIndexes)
{
    visibleCarIndexes = QVector<int>(carIndexes.begin(), carIndexes.end());
    clearCards();

    for (int row = 0; row < carIndexes.size(); ++row) {
        const int idx = carIndexes[row];
        QFrame *card = makeCarCard(idx);
        cardWidgets.append(card);
        cardsLayout->addWidget(card);
    }
    cardsLayout->addStretch();

    activeRowIdx = -1;
    updateSelectionHint();
    highlightSelection();
}

void CarsPage::applyFilters()
{
    if (!state)
        return;

    fillTable(filteredIndexes());
    updateStats();
}

// Backwards-compatible API
void CarsPage::filterCarsByCol(int col, const QString &value)
{
    if (col == -1) {
        clearBtn->click();
        return;
    }

    // Set corresponding combo (best effort)
    auto setCombo = [](QComboBox *combo, const QString &val) {
        int idx = combo->findData(val);
        if (idx < 0)
            idx = combo->findText(val);
        combo->setCurrentIndex(qMax(0, idx));
    };

    if (col == 0)
        setCombo(markFilter, value);
    else if (col == 1)
        setCombo(engineFilter, value);
    else if (col == 2)
        setCombo(modelFilter, value);
    else if (col == 4)
        setCombo(statusFilter, value);

    applyFilters();
}

void CarsPage::sortCarsByPrice()
{
    if (!sortEnabled) {
        sortEnabled = true;
        sortAscending = true;
    } else {
        sortAscending = !sortAscending;
    }

    sortPriceBtn->setText(sortAscending ? "Сортировка цены: возр." : "Сортировка цены: убыв.");
    applyFilters();
}

void CarsPage::onAddCar() {
    QDialog dlg(this);
    dlg.setWindowTitle("Новый автомобиль");
    QFormLayout form(&dlg);
    QLineEdit *eMark = new QLineEdit(&dlg);
    QLineEdit *eModel = new QLineEdit(&dlg);
    QLineEdit *ePrice = new QLineEdit(&dlg);
    QComboBox *eEngine = new QComboBox(&dlg);
    eEngine->addItems(QStringList() << "ДВС" << "Электрический");
    QComboBox *eStatus = new QComboBox(&dlg);
    eStatus->addItems(QStringList() << "Свободен" << "Занят");
    form.addRow("Бренд:", eMark);
    form.addRow("Тип двигателя:", eEngine);
    form.addRow("Модель:", eModel);
    form.addRow("Стоимость:", ePrice);
    form.addRow("Состояние:", eStatus);
    auto btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addWidget(btnBox);
    QObject::connect(btnBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(btnBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        CarInfo newCar = {eMark->text(),
                          eEngine->currentText(),
                          eModel->text(),
                          ePrice->text(),
                          eStatus->currentText()};
        state->cars.append(newCar);
        activeRowIdx = -1;
        state->emitCarsUpdated();
    }
}

void CarsPage::onDeleteCar() {
    if (activeRowIdx < 0 || activeRowIdx >= state->cars.size()) { QMessageBox::warning(this, "Не выбрано", "Выберите запись для удаления"); return; }
    state->cars.removeAt(activeRowIdx);
    activeRowIdx = -1;
    state->emitCarsUpdated();
}

void CarsPage::onEditCar() {
    if (activeRowIdx < 0 || activeRowIdx >= state->cars.size()) { QMessageBox::warning(this, "Не выбрано", "Выберите запись для изменения"); return; }
    CarInfo &car = state->cars[activeRowIdx];
    QDialog dlg(this); dlg.setWindowTitle("Изменить автомобиль"); QFormLayout form(&dlg);
    QLineEdit *eMark = new QLineEdit(car.mark,&dlg);
    QLineEdit *eModel = new QLineEdit(car.model,&dlg);
    QLineEdit *ePrice = new QLineEdit(car.price,&dlg);
    QComboBox *eEngine = new QComboBox(&dlg);
    eEngine->addItems(QStringList() << "ДВС" << "Электрический");
    int engIdx = eEngine->findText(car.engine);
    if (engIdx >= 0) eEngine->setCurrentIndex(engIdx);
    QComboBox *eStatus = new QComboBox(&dlg);
    eStatus->addItems(QStringList() << "Свободен" << "Занят");
    int stIdx = eStatus->findText(car.status);
    if (stIdx >= 0) eStatus->setCurrentIndex(stIdx);
    form.addRow("Бренд:", eMark);
    form.addRow("Тип двигателя:", eEngine);
    form.addRow("Модель:", eModel);
    form.addRow("Стоимость:", ePrice);
    form.addRow("Состояние:", eStatus);
    auto btnBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addWidget(btnBox); QObject::connect(btnBox, &QDialogButtonBox::accepted, &dlg, &QDialog::accept); QObject::connect(btnBox, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        car.mark = eMark->text();
        car.engine = eEngine->currentText();
        car.model = eModel->text();
        car.price = ePrice->text();
        car.status = eStatus->currentText();
        activeRowIdx = -1;
        state->emitCarsUpdated();
    }
}

void CarsPage::updateStats()
{
    if (!state)
        return;

    int total = state->cars.size();
    int free = 0;
    int busy = 0;
    int pending = 0;
    for (const auto &c : state->cars) {
        const QString s = c.status.trimmed().toLower();
        if (s == "занят")
            busy++;
        else if (s == "свободен" || s == "доступен")
            free++;
        else if (s == "на рассмотрении")
            pending++;
    }

    totalBadge->setText(QString("Всего: %1").arg(total));
    freeBadge->setText(QString("Свободно: %1").arg(free));
    busyBadge->setText(QString("Занято: %1").arg(busy));
    pendingBadge->setText(QString("На рассмотрении: %1").arg(pending));
}

void CarsPage::updateSelectionHint()
{
    if (!selectionHint)
        return;
    if (activeRowIdx < 0)
        selectionHint->setText("Выберите строку для редактирования");
    else if (activeRowIdx < state->cars.size())
        selectionHint->setText(QString("Выбрано: %1 %2").arg(state->cars[activeRowIdx].mark, state->cars[activeRowIdx].model));
}

void CarsPage::clearCards()
{
    while (QLayoutItem *child = cardsLayout->takeAt(0)) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
    cardWidgets.clear();
}

QFrame *CarsPage::makeCarCard(int carIndex)
{
    const auto &car = state->cars[carIndex];
    auto *card = new QFrame();
    card->setObjectName("Card");

    auto *box = new QVBoxLayout(card);
    box->setContentsMargins(16, 14, 16, 14);
    box->setSpacing(8);

    auto *headerRow = new QHBoxLayout();
    headerRow->setSpacing(8);
    auto *title = new QLabel(QString("%1 %2").arg(car.mark, car.model), card);
    title->setObjectName("Title");
    QFont f = title->font();
    f.setPointSize(18);
    f.setBold(true);
    title->setFont(f);

    auto *status = new QLabel(car.status, card);
    status->setObjectName("Pill");
    status->setAlignment(Qt::AlignCenter);
    const QString s = car.status.trimmed().toLower();
    if (s == "занят")
        status->setStyleSheet("background: #fee2e2; color: #b91c1c;");
    else if (s == "свободен" || s == "доступен")
        status->setStyleSheet("background: #dcfce7; color: #15803d;");
    else if (s == "на рассмотрении")
        status->setStyleSheet("background: #fef9c3; color: #b45309;");

    headerRow->addWidget(title);
    headerRow->addStretch();
    headerRow->addWidget(status);
    box->addLayout(headerRow);

    auto addRow = [card](const QString &label, const QString &value) {
        auto *row = new QHBoxLayout();
        row->setSpacing(6);
        auto *lbl = new QLabel(label, card);
        lbl->setObjectName("Subtitle");
        auto *val = new QLabel(value, card);
        row->addWidget(lbl);
        row->addWidget(val, 1);
        return row;
    };

    box->addLayout(addRow("Тип двигателя:", car.engine));
    box->addLayout(addRow("Цена/день:", car.price + " руб."));

    auto *actions = new QHBoxLayout();
    actions->setSpacing(10);
    QPushButton *pick = new QPushButton("Выбрать", card);
    pick->setObjectName("PrimaryButton");
    QPushButton *quickEdit = new QPushButton("Изменить", card);
    QPushButton *quickDelete = new QPushButton("Удалить", card);
    quickDelete->setObjectName("DangerButton");

    connect(pick, &QPushButton::clicked, this, [this, carIndex]() {
        activeRowIdx = carIndex;
        updateSelectionHint();
        highlightSelection();
    });
    connect(quickEdit, &QPushButton::clicked, this, [this, carIndex]() {
        activeRowIdx = carIndex;
        updateSelectionHint();
        highlightSelection();
        onEditCar();
    });
    connect(quickDelete, &QPushButton::clicked, this, [this, carIndex]() {
        activeRowIdx = carIndex;
        updateSelectionHint();
        highlightSelection();
        onDeleteCar();
    });

    actions->addWidget(pick);
    actions->addWidget(quickEdit);
    actions->addWidget(quickDelete);
    actions->addStretch();
    box->addLayout(actions);

    return card;
}

void CarsPage::highlightSelection()
{
    for (int i = 0; i < cardWidgets.size(); ++i) {
        QFrame *card = cardWidgets[i];
        if (!card)
            continue;
        int carIdx = (i < visibleCarIndexes.size()) ? visibleCarIndexes[i] : -1;
        if (carIdx == activeRowIdx)
            card->setStyleSheet("QFrame#Card { border: 2px solid #2563eb; }");
        else
            card->setStyleSheet("");
    }
}

void ClientCarsPage::clearClientCards()
{
    while (QLayoutItem *child = clientCardsLayout->takeAt(0)) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }
    clientCardWidgets.clear();
}

QFrame *ClientCarsPage::makeClientCard(int carIndex)
{
    const auto &car = state->cars[carIndex];
    auto *card = new QFrame();
    card->setObjectName("Card");

    auto *box = new QVBoxLayout(card);
    box->setContentsMargins(16, 14, 16, 14);
    box->setSpacing(8);

    auto *headerRow = new QHBoxLayout();
    headerRow->setSpacing(8);

    auto *title = new QLabel(QString("%1 %2").arg(car.mark, car.model), card);
    title->setObjectName("Title");
    QFont f = title->font();
    f.setPointSize(18);
    f.setBold(true);
    title->setFont(f);

    auto *status = new QLabel(car.status, card);
    status->setObjectName("Pill");
    status->setAlignment(Qt::AlignCenter);
    const QString s = car.status.trimmed().toLower();
    if (s == "занят")
        status->setStyleSheet("background: #fee2e2; color: #b91c1c;");
    else if (s == "свободен" || s == "доступен")
        status->setStyleSheet("background: #dcfce7; color: #15803d;");
    else if (s == "на рассмотрении")
        status->setStyleSheet("background: #fef9c3; color: #b45309;");

    headerRow->addWidget(title);
    headerRow->addStretch();
    headerRow->addWidget(status);
    box->addLayout(headerRow);

    auto addRow = [card](const QString &label, const QString &value) {
        auto *row = new QHBoxLayout();
        row->setSpacing(6);
        auto *lbl = new QLabel(label, card);
        lbl->setObjectName("Subtitle");
        auto *val = new QLabel(value, card);
        row->addWidget(lbl);
        row->addWidget(val, 1);
        return row;
    };

    box->addLayout(addRow("Тип двигателя:", car.engine));
    box->addLayout(addRow("Цена/день:", car.price + " руб."));

    auto *actions = new QHBoxLayout();
    actions->setSpacing(10);
    QPushButton *rentBtn = new QPushButton("Арендовать", card);
    rentBtn->setMinimumHeight(32);
    bool canRent = state->isCarFree(carIndex) && !state->isCarPending(carIndex) && !state->isCarDraft(carIndex);
    if (canRent) {
        rentBtn->setObjectName("PrimaryButton");
    }
    if (!canRent) {
        rentBtn->setEnabled(false);
        if (!state->isCarFree(carIndex))
            rentBtn->setText("Занято");
        else if (s == "на рассмотрении")
            rentBtn->setText("На рассмотрении");
        else if (state->isCarDraft(carIndex))
            rentBtn->setText("Выбрано");
        else
            rentBtn->setText("В ожидании");
    }
    connect(rentBtn, &QPushButton::clicked, this, [this, carIndex]{ rentCar(carIndex); });

    actions->addWidget(rentBtn);
    actions->addStretch();
    box->addLayout(actions);

    return card;
}

// ---------------- ClientCarsPage ----------------

ClientCarsPage::ClientCarsPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refresh();
    connect(state, &AppState::carsUpdated, this, &ClientCarsPage::refresh);
    connect(state, &AppState::rentalsUpdated, this, &ClientCarsPage::refresh);
}

void ClientCarsPage::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    QLabel *title = new QLabel("Автомобили", this);
    title->setObjectName("Title");
    QLabel *subtitle = new QLabel("Выберите свободный автомобиль и создайте черновик аренды.", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    clientListScroll = new QScrollArea(this);
    clientListScroll->setWidgetResizable(true);
    auto *host = new QWidget(clientListScroll);
    clientCardsLayout = new QVBoxLayout(host);
    clientCardsLayout->setSpacing(12);
    clientCardsLayout->setContentsMargins(0, 0, 0, 0);
    host->setLayout(clientCardsLayout);
    clientListScroll->setWidget(host);

    mainLayout->addWidget(clientListScroll, 1);
}

void ClientCarsPage::refresh()
{
    clearClientCards();
    clientVisibleIndexes.clear();
    for (int i = 0; i < state->cars.size(); ++i) {
        clientVisibleIndexes.append(i);
        QFrame *card = makeClientCard(i);
        clientCardWidgets.append(card);
        clientCardsLayout->addWidget(card);
    }
    clientCardsLayout->addStretch();
}

void ClientCarsPage::rentCar(int carIndex)
{
    state->addDraftRental(carIndex, state->currentClientName);
}
