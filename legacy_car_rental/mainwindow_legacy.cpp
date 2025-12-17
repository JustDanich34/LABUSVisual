#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QTimer>
#include <QPointer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // СТИЛИЗАЦИЯ ОКНА РЕГИСТРАЦИИ
    // Основной фон
    ui->centralwidget->setStyleSheet("background-color: #2c3e50;");

    // Стилизация полей ввода
    ui->lineEditUserType->setStyleSheet(
        "background-color: #34495e; "
        "color: #ecf0f1; "
        "border: 2px solid #3498db; "
        "border-radius: 15px; "
        "padding: 12px 20px; "
        "font-size: 16px; "
        "selection-background-color: #2980b9;"
        );

    ui->lineEditUsername->setStyleSheet(
        "background-color: #34495e; "
        "color: #ecf0f1; "
        "border: 2px solid #3498db; "
        "border-radius: 15px; "
        "padding: 12px 20px; "
        "font-size: 16px; "
        "selection-background-color: #2980b9;"
        );

    ui->lineEditPassword->setStyleSheet(
        "background-color: #34495e; "
        "color: #ecf0f1; "
        "border: 2px solid #3498db; "
        "border-radius: 15px; "
        "padding: 12px 20px; "
        "font-size: 16px; "
        "selection-background-color: #2980b9;"
        );

    // Стилизация кнопки входа
    ui->pushButtonLogin->setStyleSheet(
        "QPushButton {"
        "   background-color: #3498db; "
        "   color: white; "
        "   border: none; "
        "   border-radius: 15px; "
        "   padding: 15px 30px; "
        "   font-size: 18px; "
        "   font-weight: bold; "
        "   margin-top: 20px;"
        "}"
        "QPushButton:hover {"
        "   background-color: #2980b9; "
        "}"
        "QPushButton:pressed {"
        "   background-color: #1c5d87; "
        "}"
        );

    // Добавляем placeholder text для подсказок
    ui->lineEditUserType->setPlaceholderText("Введите 'admin' или 'client'");
    ui->lineEditUsername->setPlaceholderText("Введите имя пользователя");
    ui->lineEditPassword->setPlaceholderText("Введите пароль");

    // Устанавливаем выравнивание текста
    ui->lineEditUserType->setAlignment(Qt::AlignCenter);
    ui->lineEditUsername->setAlignment(Qt::AlignCenter);
    ui->lineEditPassword->setAlignment(Qt::AlignCenter);

    // Устанавливаем режим эха для пароля
    ui->lineEditPassword->setEchoMode(QLineEdit::Password);

    // Настраиваем размеры
    ui->lineEditUserType->setMinimumHeight(45);
    ui->lineEditUsername->setMinimumHeight(45);
    ui->lineEditPassword->setMinimumHeight(45);
    ui->pushButtonLogin->setMinimumHeight(50);

    pages = new QStackedWidget(this);
    loginPage = ui->centralwidget;
    pages->addWidget(loginPage);
    adminPage = nullptr;
    clientPage = nullptr;
    state = new AppState(this);
    adminCarsPage = new CarsPage(state);
    clientCarsPage = new ClientCarsPage(state);
    adminRentalPage = new RentalPage(state);
    clientRentalPage = new ClientRentalPage(state);
    adminFinePage = new FinePage(state);
    clientFinePage = new ClientFinePage(state);
    reportManagerPage = new ReportManagerPage(state);
    importPage = new ImportPage(state);
    pages->addWidget(adminCarsPage);
    pages->addWidget(clientCarsPage);
    pages->addWidget(adminRentalPage);
    pages->addWidget(clientRentalPage);
    pages->addWidget(adminFinePage);
    pages->addWidget(clientFinePage);
    pages->addWidget(reportManagerPage);
    pages->addWidget(importPage);
    setCentralWidget(pages);
    connect(ui->pushButtonLogin, &QPushButton::clicked, this, &MainWindow::onLoginButtonClicked);
    // Навигация между страницами (back/logout сигналы)
    connect(adminCarsPage, &CarsPage::logoutPressed, this, &MainWindow::onLogoutClicked);
    connect(adminCarsPage, &CarsPage::backPressed, this, &MainWindow::showAdminPage);
    connect(clientCarsPage, &ClientCarsPage::logoutPressed, this, &MainWindow::onLogoutClicked);
    connect(clientCarsPage, &ClientCarsPage::backPressed, this, &MainWindow::showClientPage);

    connect(adminRentalPage, &RentalPage::logoutPressed, this, &MainWindow::onLogoutClicked);
    connect(adminRentalPage, &RentalPage::backPressed, this, &MainWindow::showAdminPage);
    connect(clientRentalPage, &ClientRentalPage::logoutPressed, this, &MainWindow::onLogoutClicked);
    connect(clientRentalPage, &ClientRentalPage::backPressed, this, &MainWindow::showClientPage);

    connect(adminFinePage, &FinePage::logoutPressed, this, &MainWindow::onLogoutClicked);
    connect(adminFinePage, &FinePage::backPressed, this, &MainWindow::showAdminPage);
    connect(clientFinePage, &ClientFinePage::logoutPressed, this, &MainWindow::onLogoutClicked);
    connect(clientFinePage, &ClientFinePage::backPressed, this, &MainWindow::showClientPage);

    connect(reportManagerPage, &ReportManagerPage::logoutPressed, this, &MainWindow::onLogoutClicked);
    connect(reportManagerPage, &ReportManagerPage::backPressed, this, &MainWindow::showAdminPage);
    connect(importPage, &ImportPage::logoutPressed, this, &MainWindow::onLogoutClicked);
    connect(importPage, &ImportPage::backPressed, this, &MainWindow::showAdminPage);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::clearLoginInputs()
{
    ui->lineEditUsername->clear();
    ui->lineEditPassword->clear();
    ui->lineEditUserType->clear();
}

void MainWindow::showLoginPage()
{
    clearLoginInputs();
    pages->setCurrentWidget(loginPage);
}

QPushButton* findMenuButton(QWidget* parent, const char* nameStart) {
    QList<QPushButton*> buttons = parent->findChildren<QPushButton*>();
    for (auto b : buttons) {
        if (b->text().startsWith(nameStart)) return b;
    }
    return nullptr;
}

void MainWindow::showAdminPage()
{
    if (adminPage) {
        pages->removeWidget(adminPage);
        adminPage->deleteLater();
    }
    adminPage = new QWidget();
    QVBoxLayout *vMain = new QVBoxLayout(adminPage);
    QHBoxLayout *roleRow = new QHBoxLayout();
    QLabel *roleLabel = new QLabel("Роль: Администратор");
    roleLabel->setStyleSheet("color:white;font-size:24px;");
    QLabel *idLabel = new QLabel("Id: 1");
    idLabel->setStyleSheet("color:white;font-size:24px;");
    QPushButton *logoutBtn = new QPushButton("Выйти");
    logoutBtn->setStyleSheet("background:black;color:white;font-size:22px;border-radius:10px;padding:4px 32px;");
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogoutClicked);
    roleRow->addWidget(roleLabel);
    roleRow->addStretch();
    roleRow->addWidget(idLabel);
    roleRow->addStretch();
    roleRow->addWidget(logoutBtn);
    vMain->addLayout(roleRow);
    QFrame *line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background:white;max-height:2px;");
    vMain->addWidget(line);
    QHBoxLayout *menu = new QHBoxLayout();
    // Кнопки меню
    QPushButton *carsBtn = new QPushButton("Автомобили");
    QPushButton *rentalBtn = new QPushButton("Аренда");
    QPushButton *fineBtn = new QPushButton("Штрафы");
    QPushButton *reportBtn = new QPushButton("Доход");
    QPushButton *importBtn = new QPushButton("Загрузить/Выгрузить");
    QList<QPushButton*> headerButtons = {carsBtn, rentalBtn, fineBtn, reportBtn, importBtn};
    for (QPushButton *b : headerButtons) {
        b->setStyleSheet("background:black;color:white;font-size:26px;border-radius:10px;padding:8px 32px;");
    }
    connect(carsBtn, &QPushButton::clicked, this, &MainWindow::showCarsPage);
    connect(rentalBtn, &QPushButton::clicked, this, &MainWindow::showRentalPage);
    connect(fineBtn, &QPushButton::clicked, this, &MainWindow::showFinePage);
    connect(reportBtn, &QPushButton::clicked, this, &MainWindow::showReportManagerPage);
    connect(importBtn, &QPushButton::clicked, this, &MainWindow::showImportPage);
    for (auto *b : headerButtons) menu->addWidget(b);
    vMain->addLayout(menu);

    // Добавляем UI для изменения текущей даты
    QHBoxLayout *dateRow = new QHBoxLayout();
    QLabel *dateLabel = new QLabel("Текущая дата:");
    dateLabel->setStyleSheet("color:white;font-size:20px;");
    QDateEdit *currentDateEdit = new QDateEdit(state->currentDate);
    currentDateEdit->setCalendarPopup(true);
    currentDateEdit->setDisplayFormat("dd.MM.yyyy");
    currentDateEdit->setStyleSheet("background:#2f2f2f;color:white;border:1px solid #5a5a5a;padding:6px;border-radius:6px;font-size:18px;");
    QPushButton *updateDateBtn = new QPushButton("Обновить дату");
    updateDateBtn->setStyleSheet("background:#25b032;color:white;font-size:18px;border-radius:8px;padding:6px 20px;");

    // Используем QPointer для безопасного доступа
    QPointer<QDateEdit> safeDateEdit = currentDateEdit;
    QPointer<QWidget> safeAdminPage = adminPage;

    connect(updateDateBtn, &QPushButton::clicked, this, [this, safeDateEdit]() {
        if (!safeDateEdit) return;
        state->setCurrentDate(safeDateEdit->date());
        if (safeDateEdit) {
            safeDateEdit->setDate(state->currentDate);
        }
    });
    dateRow->addWidget(dateLabel);
    dateRow->addWidget(currentDateEdit);
    dateRow->addWidget(updateDateBtn);
    dateRow->addStretch();
    vMain->addLayout(dateRow);

    // Обновляем дату в виджете при изменении в state
    // Используем отложенное обновление и безопасный доступ
    connect(state, &AppState::currentDateChanged, this, [this, safeDateEdit, safeAdminPage]() {
        // Обновляем виджет даты, если он еще существует
        if (safeDateEdit) {
            safeDateEdit->setDate(state->currentDate);
        }
        // При смене даты перекидываем на страницу авторизации с задержкой
        QTimer::singleShot(200, this, [this]() {
            onLogoutClicked();
        });
    });

    auto pillButton = [](const QString &text) {
        QPushButton *btn = new QPushButton(text);
        btn->setEnabled(false);
        btn->setStyleSheet("background:black;color:white;font-size:18px;border-radius:12px;padding:10px 28px;");
        return btn;
    };

    QHBoxLayout *filters = new QHBoxLayout();
    filters->addWidget(pillButton("Дата начала"));
    filters->addWidget(pillButton("Дата окончания"));
    filters->addWidget(pillButton("Марка"));
    filters->addWidget(pillButton("Модель"));
    filters->addStretch();
    vMain->addLayout(filters);

    QHBoxLayout *content = new QHBoxLayout();
    content->setContentsMargins(0, 20, 0, 0);
    content->setSpacing(40);
    vMain->addLayout(content);

    QVBoxLayout *left = new QVBoxLayout();
    left->setSpacing(16);
    content->addLayout(left, /*stretch*/2);

    auto styledEdit = [](const QString &placeholder) {
        QLineEdit *edit = new QLineEdit();
        edit->setPlaceholderText(placeholder);
        edit->setStyleSheet("background:#d6d6d6;color:#222;font-size:20px;border:none;border-radius:20px;padding:10px 20px;");
        return edit;
    };

    QLineEdit *lastNameEdit = styledEdit("Фамилия");
    QLineEdit *firstNameEdit = styledEdit("Имя");
    left->addWidget(lastNameEdit);
    left->addWidget(firstNameEdit);

    QLabel *statusLabel = new QLabel();
    statusLabel->setStyleSheet("color:#f5f5f5;font-size:18px;");
    statusLabel->setVisible(false);

    QPushButton *searchBtn = new QPushButton("Поиск");
    searchBtn->setStyleSheet("background:#1fb237;color:white;font-size:20px;border-radius:10px;padding:10px 40px;");
    left->addWidget(searchBtn);
    left->addWidget(statusLabel);
    left->addStretch();

    QFrame *infoCard = new QFrame();
    infoCard->setStyleSheet("background:#434343;border:2px solid #2c92d7;border-radius:16px;color:white;font-size:20px;padding:22px;");
    infoCard->setVisible(false);
    QVBoxLayout *infoLayout = new QVBoxLayout(infoCard);
    infoLayout->setSpacing(8);
    QLabel *carLabel = new QLabel("Автомобиль: -");
    QLabel *clientLabel = new QLabel("Клиент: -");
    QLabel *engineLabel = new QLabel("Двигатель: -");
    QLabel *dateStartLabel = new QLabel("Дата начала: -");
    QLabel *dateEndLabel = new QLabel("Дата окончания: -");
    QLabel *periodLabel = new QLabel("Период(день): -");
    QLabel *priceLabel = new QLabel("Стоимость(руб): -");
    for (QLabel *lbl : {carLabel, clientLabel, engineLabel, dateStartLabel, dateEndLabel, periodLabel, priceLabel}) {
        lbl->setStyleSheet("color:white;font-size:20px;");
        infoLayout->addWidget(lbl);
    }
    content->addWidget(infoCard, /*stretch*/3);

    auto performSearch = [this, lastNameEdit, firstNameEdit, infoCard, statusLabel,
                          carLabel, clientLabel, engineLabel, dateStartLabel, dateEndLabel, periodLabel, priceLabel]() {
        QString ln = lastNameEdit->text().trimmed();
        QString fn = firstNameEdit->text().trimmed();

        if (ln.isEmpty() && fn.isEmpty()) {
            statusLabel->setVisible(true);
            statusLabel->setStyleSheet("color:#cf2220;font-size:18px;");
            statusLabel->setText("Введите Фамилию и Имя для поиска.");
            infoCard->setVisible(false);
            return;
        }

        // Ищем клиента во всех арендах (активные, на рассмотрении, завершенные)
        RentalRequest foundRental;
        bool found = false;
        QString foundClientName;

        // Функция для проверки совпадения имени
        auto matchesClient = [&](const QString &rentalClientName) -> bool {
            if (rentalClientName.isEmpty()) return false;

            // Если введено полное имя "Фамилия Имя", ищем точное совпадение или содержит
            if (!ln.isEmpty() && !fn.isEmpty()) {
                QString fullName = ln + " " + fn;
                if (rentalClientName.compare(fullName, Qt::CaseInsensitive) == 0) {
                    return true;
                }
                // Также проверяем содержит ли имя введенные части
                QStringList parts = rentalClientName.split(" ");
                if (parts.size() >= 2) {
                    QString rentalLastName = parts[0];
                    QString rentalFirstName = parts[1];
                    if (rentalLastName.compare(ln, Qt::CaseInsensitive) == 0 &&
                        rentalFirstName.compare(fn, Qt::CaseInsensitive) == 0) {
                        return true;
                    }
                }
            } else if (!ln.isEmpty()) {
                // Ищем только по фамилии
                QStringList parts = rentalClientName.split(" ");
                if (parts.size() > 0 && parts[0].compare(ln, Qt::CaseInsensitive) == 0) {
                    return true;
                }
            } else if (!fn.isEmpty()) {
                // Ищем только по имени
                QStringList parts = rentalClientName.split(" ");
                if (parts.size() > 1 && parts[1].compare(fn, Qt::CaseInsensitive) == 0) {
                    return true;
                }
            }
            return false;
        };

        // Сначала ищем в активных арендах
        for (const RentalRequest &rental : state->activeRentals) {
            QString rentalClientName = rental.clientName.isEmpty() ? state->currentClientName : rental.clientName;
            if (matchesClient(rentalClientName)) {
                foundRental = rental;
                foundClientName = rentalClientName;
                found = true;
                break;
            }
        }

        // Если не нашли в активных, ищем в заявках на рассмотрении
        if (!found) {
            for (const RentalRequest &rental : state->pendingRentals) {
                QString rentalClientName = rental.clientName.isEmpty() ? state->currentClientName : rental.clientName;
                if (matchesClient(rentalClientName)) {
                    foundRental = rental;
                    foundClientName = rentalClientName;
                    found = true;
                    break;
                }
            }
        }

        // Если не нашли, ищем в завершенных
        if (!found) {
            for (const RentalRequest &rental : state->completedRentals) {
                QString rentalClientName = rental.clientName.isEmpty() ? state->currentClientName : rental.clientName;
                if (matchesClient(rentalClientName)) {
                    foundRental = rental;
                    foundClientName = rentalClientName;
                    found = true;
                    break;
                }
            }
        }

        statusLabel->setVisible(true);
        if (found && foundRental.carIndex >= 0 && foundRental.carIndex < state->cars.size()) {
            const CarInfo &car = state->cars[foundRental.carIndex];
            int rentalDays = qMax(1, foundRental.startDate.daysTo(foundRental.endDate));
            int totalCost = car.price.toInt() * rentalDays;

            carLabel->setText(QString("Автомобиль: %1 %2").arg(car.mark, car.model));
            clientLabel->setText(QString("Клиент: %1").arg(foundClientName));
            engineLabel->setText(QString("Двигатель: %1").arg(car.engine));
            dateStartLabel->setText(QString("Дата начала: %1").arg(foundRental.startDate.toString("dd.MM.yy")));
            dateEndLabel->setText(QString("Дата окончания: %1").arg(foundRental.endDate.toString("dd.MM.yy")));
            periodLabel->setText(QString("Период(день): %1").arg(rentalDays));
            priceLabel->setText(QString("Стоимость(руб): %1").arg(totalCost));

            infoCard->setVisible(true);
            statusLabel->setStyleSheet("color:#1fb237;font-size:18px;");
            statusLabel->setText(QString("Клиент найден: %1").arg(foundClientName));
        } else {
            infoCard->setVisible(false);
            statusLabel->setStyleSheet("color:#cf2220;font-size:18px;");
            statusLabel->setText("Клиент не найден. Проверьте Фамилию и Имя.");
        }
    };
    connect(searchBtn, &QPushButton::clicked, this, performSearch);

    adminPage->setStyleSheet("background-color: #414141;");
    pages->addWidget(adminPage);
    pages->setCurrentWidget(adminPage);
}

// Показываем соответствующую страницу по нажатию пункта меню
void MainWindow::showCarsPage() {
    if (currentRole == ActiveRole::Admin)
        pages->setCurrentWidget(adminCarsPage);
    else
        pages->setCurrentWidget(clientCarsPage);
}
void MainWindow::showRentalPage() {
    if (currentRole == ActiveRole::Admin)
        pages->setCurrentWidget(adminRentalPage);
    else
        pages->setCurrentWidget(clientRentalPage);
}
void MainWindow::showFinePage() {
    if (currentRole == ActiveRole::Admin)
        pages->setCurrentWidget(adminFinePage);
    else
        pages->setCurrentWidget(clientFinePage);
}
void MainWindow::showReportManagerPage(){ pages->setCurrentWidget(reportManagerPage);}
void MainWindow::showImportPage()       { pages->setCurrentWidget(importPage);       }

void MainWindow::showClientPage()
{
    if (clientPage) {
        pages->removeWidget(clientPage);
        clientPage->deleteLater();
    }
    clientPage = new QWidget();
    QVBoxLayout *vMain = new QVBoxLayout(clientPage);

    // Верхняя строка с ролью, id и кнопкой выхода
    QHBoxLayout *roleRow = new QHBoxLayout();
    QLabel *roleLabel = new QLabel("Роль: Клиент");
    roleLabel->setStyleSheet("color:white; font-size:24px; font-weight:bold;");

    QLabel *idLabel = new QLabel("Id: 2");
    idLabel->setStyleSheet("color:white; font-size:24px; font-weight:bold;");

    QPushButton *logoutBtn = new QPushButton("Выйти");
    logoutBtn->setStyleSheet(
        "QPushButton {"
        "   background:#3498db;"
        "   color:white;"
        "   font-size:22px;"
        "   font-weight:bold;"
        "   border-radius:15px;"
        "   padding:10px 40px;"
        "   border:none;"
        "}"
        "QPushButton:hover {"
        "   background:#2980b9;"
        "}"
        "QPushButton:pressed {"
        "   background:#1c5d87;"
        "}"
        );

    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::onLogoutClicked);
    roleRow->addWidget(roleLabel);
    roleRow->addStretch();
    roleRow->addWidget(idLabel);
    roleRow->addStretch();
    roleRow->addWidget(logoutBtn);
    vMain->addLayout(roleRow);

    // Линия-разделитель
    QFrame *line = new QFrame();
    line->setFrameShape(QFrame::HLine);
    line->setStyleSheet("background:white; max-height:2px; margin:10px 0;");
    vMain->addWidget(line);

    // Меню с кнопками Cars, Rental, Fine
    QHBoxLayout *menu = new QHBoxLayout();
    menu->setSpacing(20);

    QStringList menuItems = {"Автомобили", "Аренда", "Штрафы"};
    QString menuButtonStyle =
        "QPushButton {"
        "   background:#34495e;"
        "   color:white;"
        "   font-size:26px;"
        "   font-weight:bold;"
        "   border-radius:15px;"
        "   padding:15px 50px;"
        "   border:2px solid #3498db;"
        "}"
        "QPushButton:hover {"
        "   background:#3498db;"
        "   border:2px solid #2980b9;"
        "}"
        "QPushButton:pressed {"
        "   background:#1c5d87;"
        "   border:2px solid #1c5d87;"
        "}";

    for (auto &mi : menuItems) {
        QPushButton *b = new QPushButton(mi);
        b->setStyleSheet(menuButtonStyle);
        if (mi == "Автомобили")
            connect(b, &QPushButton::clicked, this, &MainWindow::showCarsPage);
        else if (mi == "Аренда")
            connect(b, &QPushButton::clicked, this, &MainWindow::showRentalPage);
        else if (mi == "Штрафы")
            connect(b, &QPushButton::clicked, this, &MainWindow::showFinePage);
        menu->addWidget(b);
    }
    vMain->addLayout(menu);
    vMain->addSpacing(32);

    // Контейнер для активных аренд с дизайном как на втором фото
    QFrame *rentalsContainer = new QFrame();
    rentalsContainer->setStyleSheet(
        "background-color: #2c3e50;"
        "border: 2px solid #3498db;"
        "border-radius: 10px;"
        "padding: 20px;"
        );

    QVBoxLayout *rentalsLayout = new QVBoxLayout(rentalsContainer);
    rentalsLayout->setSpacing(16);
    rentalsLayout->setAlignment(Qt::AlignTop);

    // Заголовок для секции активных аренд
    QLabel *activeRentalsLabel = new QLabel("Активные аренды");
    activeRentalsLabel->setStyleSheet(
        "color: white;"
        "font-size: 28px;"
        "font-weight: bold;"
        "padding-bottom: 10px;"
        "border-bottom: 2px solid #3498db;"
        "margin-bottom: 20px;"
        );
    activeRentalsLabel->setAlignment(Qt::AlignCenter);
    rentalsLayout->addWidget(activeRentalsLabel);

    // Функция для обновления карточек активных аренд
    auto updateActiveRentals = [this, rentalsLayout, rentalsContainer]() {
        // Очищаем старые карточки (кроме заголовка)
        QLayoutItem *child;
        while (rentalsLayout->count() > 1) { // Оставляем заголовок
            child = rentalsLayout->takeAt(1);
            if (child) {
                if (child->widget())
                    child->widget()->deleteLater();
                delete child;
            }
        }

        const QString clientName = state->currentClientName;
        QList<RentalRequest> clientActiveRentals;

        // Находим активные аренды для этого клиента
        for (const RentalRequest &rental : state->activeRentals) {
            if (rental.clientName == clientName || (rental.clientName.isEmpty() && rental.clientName == clientName)) {
                clientActiveRentals.append(rental);
            }
        }

        if (clientActiveRentals.isEmpty()) {
            // Сообщение об отсутствии аренд
            QLabel *msg = new QLabel("Активные аренды отсутствуют, пожалуйста перейдите в раздел Cars и подтвердите свой выбор");
            msg->setStyleSheet(
                "color: white;"
                "font-size: 26px;"
                "font-weight: bold;"
                "padding: 40px;"
                "background-color: #34495e;"
                "border: 2px dashed #3498db;"
                "border-radius: 15px;"
                "text-align: center;"
                );
            msg->setWordWrap(true);
            msg->setAlignment(Qt::AlignCenter);
            rentalsLayout->addWidget(msg);
        } else {
            // Создаем карточки для каждой активной аренды в стиле таблицы
            for (const RentalRequest &req : clientActiveRentals) {
                if (req.carIndex < 0 || req.carIndex >= state->cars.size()) {
                    continue;
                }
                const CarInfo &car = state->cars.value(req.carIndex);
                int rentalDays = qMax(1, req.startDate.daysTo(req.endDate));

                // Карточка аренды
                QFrame *card = new QFrame();
                card->setStyleSheet(
                    "background-color: #ecf0f1;"
                    "border: 2px solid #3498db;"
                    "border-radius: 10px;"
                    "padding: 15px;"
                    "margin: 10px 0;"
                    );

                // Табличный layout для карточки
                QHBoxLayout *cardLayout = new QHBoxLayout(card);
                cardLayout->setSpacing(20);

                // Стиль для меток в карточке
                QString labelStyle =
                    "color: #2c3e50;"
                    "font-size: 18px;"
                    "font-weight: bold;"
                    "padding: 5px;"
                    "min-width: 200px;";

                // Автомобиль
                QLabel *carLabel = new QLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model));
                carLabel->setStyleSheet(labelStyle);

                // Клиент
                QLabel *clientLabel = new QLabel(QString("Клиент: %1").arg(req.clientName.isEmpty() ? state->currentClientName : req.clientName));
                clientLabel->setStyleSheet(labelStyle);

                // Двигатель
                QLabel *engineLabel = new QLabel(QString("Двигатель: %1").arg(car.engine));
                engineLabel->setStyleSheet(labelStyle);

                // Даты
                QLabel *datesLabel = new QLabel(QString("Период: %1 - %2").arg(req.startDate.toString("dd.MM.yy"), req.endDate.toString("dd.MM.yy")));
                datesLabel->setStyleSheet(labelStyle);

                // Стоимость
                QLabel *priceLabel = new QLabel(QString("Стоимость: %1 руб").arg(car.price));
                priceLabel->setStyleSheet(labelStyle);

                // Добавляем все в карточку
                cardLayout->addWidget(carLabel);
                cardLayout->addWidget(clientLabel);
                cardLayout->addWidget(engineLabel);
                cardLayout->addWidget(datesLabel);
                cardLayout->addWidget(priceLabel);

                rentalsLayout->addWidget(card);
            }
        }

        rentalsLayout->addStretch();
    };

    // Изначальное обновление
    updateActiveRentals();

    // Подключаем обновление при изменении аренд
    QPointer<QFrame> safeContainer = rentalsContainer;
    QPointer<QVBoxLayout> safeLayout = rentalsLayout;
    connect(state, &AppState::rentalsUpdated, this, [this, safeContainer, safeLayout]() {
        QTimer::singleShot(50, this, [this, safeContainer, safeLayout]() {
            if (!safeContainer || !safeLayout) return;

            // Очищаем старые карточки (кроме заголовка)
            QLayoutItem *child;
            while (safeLayout->count() > 1) {
                child = safeLayout->takeAt(1);
                if (child) {
                    if (child->widget())
                        child->widget()->deleteLater();
                    delete child;
                }
            }

            const QString clientName = state->currentClientName;
            QList<RentalRequest> clientActiveRentals;

            for (const RentalRequest &rental : state->activeRentals) {
                QString rentalClientName = rental.clientName.isEmpty() ? clientName : rental.clientName;
                if (rentalClientName == clientName) {
                    clientActiveRentals.append(rental);
                }
            }

            if (clientActiveRentals.isEmpty()) {
                QLabel *msg = new QLabel("Активные аренды отсутствуют, пожалуйста перейдите в раздел Атомобили и подтвердите свой выбор");
                msg->setStyleSheet(
                    "color: white;"
                    "font-size: 26px;"
                    "font-weight: bold;"
                    "padding: 40px;"
                    "background-color: #34495e;"
                    "border: 2px dashed #3498db;"
                    "border-radius: 15px;"
                    "text-align: center;"
                    );
                msg->setWordWrap(true);
                msg->setAlignment(Qt::AlignCenter);
                safeLayout->addWidget(msg);
            } else {
                for (const RentalRequest &req : clientActiveRentals) {
                    if (req.carIndex < 0 || req.carIndex >= state->cars.size()) continue;

                    const CarInfo &car = state->cars.value(req.carIndex);
                    int rentalDays = qMax(1, req.startDate.daysTo(req.endDate));

                    QFrame *card = new QFrame();
                    card->setStyleSheet(
                        "background-color: #ecf0f1;"
                        "border: 2px solid #3498db;"
                        "border-radius: 10px;"
                        "padding: 15px;"
                        "margin: 10px 0;"
                        );

                    QHBoxLayout *cardLayout = new QHBoxLayout(card);
                    cardLayout->setSpacing(20);

                    QString labelStyle =
                        "color: #2c3e50;"
                        "font-size: 18px;"
                        "font-weight: bold;"
                        "padding: 5px;"
                        "min-width: 200px;";

                    QLabel *carLabel = new QLabel(QString("Автомобиль: %1 %2").arg(car.mark, car.model));
                    carLabel->setStyleSheet(labelStyle);

                    QLabel *clientLabel = new QLabel(QString("Клиент: %1").arg(req.clientName.isEmpty() ? state->currentClientName : req.clientName));
                    clientLabel->setStyleSheet(labelStyle);

                    QLabel *engineLabel = new QLabel(QString("Двигатель: %1").arg(car.engine));
                    engineLabel->setStyleSheet(labelStyle);

                    QLabel *datesLabel = new QLabel(QString("Период: %1 - %2").arg(req.startDate.toString("dd.MM.yy"), req.endDate.toString("dd.MM.yy")));
                    datesLabel->setStyleSheet(labelStyle);

                    QLabel *priceLabel = new QLabel(QString("Стоимость: %1 руб").arg(car.price));
                    priceLabel->setStyleSheet(labelStyle);

                    cardLayout->addWidget(carLabel);
                    cardLayout->addWidget(clientLabel);
                    cardLayout->addWidget(engineLabel);
                    cardLayout->addWidget(datesLabel);
                    cardLayout->addWidget(priceLabel);

                    safeLayout->addWidget(card);
                }
            }
            safeLayout->addStretch();
        });
    });

    vMain->addWidget(rentalsContainer, 1);

    // Общий стиль страницы
    clientPage->setStyleSheet("background-color: #2c3e50;");
    pages->addWidget(clientPage);
    pages->setCurrentWidget(clientPage);
}

void MainWindow::onLoginButtonClicked()
{
    QString userType = ui->lineEditUserType->text().trimmed();
    QString username = ui->lineEditUsername->text().trimmed();

    if (userType == "admin") {
        currentRole = ActiveRole::Admin;
        showAdminPage();
    } else if (userType == "client") {
        if (username.isEmpty()) {
            state->currentClientName = "Иванов Иван";
        } else {
            // Используем введенное имя в формате "Фамилия Имя"
            state->currentClientName = username;
        }
        currentRole = ActiveRole::Client;
        showClientPage();
    } else {
        QMessageBox::warning(this, "Ошибка", "Введите admin или client для входа");
    }
}

void MainWindow::onLogoutClicked()
{
    currentRole = ActiveRole::None;
    showLoginPage();
}
