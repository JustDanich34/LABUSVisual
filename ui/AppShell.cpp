#include "AppShell.h"

#include "club/ClubState.h"

#include "ui/pages/AdminReportsPage.h"
#include "ui/pages/AdminSearchPage.h"
#include "ui/pages/AdminSessionsPage.h"
#include "ui/pages/ComputersPage.h"
#include "ui/pages/ClientBookingPage.h"
#include "ui/pages/RatesPage.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QListWidgetItem>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

AppShell::AppShell(ClubState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    buildPages();
}

void AppShell::setupUi()
{
    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(12);

    // Sidebar
    auto *sidebar = new QFrame(this);
    sidebar->setObjectName("SideBar");
    sidebar->setMinimumWidth(240);

    auto *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(10, 10, 10, 10);
    sideLayout->setSpacing(8);

    auto *appName = new QLabel("Компьютерный клуб", sidebar);
    appName->setObjectName("Title");

    auto *appHint = new QLabel("Навигация", sidebar);
    appHint->setObjectName("Subtitle");

    navList = new QListWidget(sidebar);
    navList->setObjectName("NavList");

    sideLayout->addWidget(appName);
    sideLayout->addWidget(appHint);
    sideLayout->addWidget(navList, 1);

    // Main area
    auto *mainCol = new QVBoxLayout();
    mainCol->setSpacing(12);

    auto *topBar = new QFrame(this);
    topBar->setObjectName("TopBar");

    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(12, 10, 12, 10);

    userLabel = new QLabel(topBar);
    userLabel->setObjectName("Subtitle");

    auto *logoutBtn = new QPushButton("Выйти", topBar);
    logoutBtn->setObjectName("DangerButton");
    logoutBtn->setMinimumHeight(40);
    logoutBtn->setMinimumWidth(120);

    topLayout->addWidget(userLabel);
    topLayout->addStretch(1);
    topLayout->addWidget(logoutBtn);

    stack = new QStackedWidget(this);

    mainCol->addWidget(topBar);
    mainCol->addWidget(stack, 1);

    root->addWidget(sidebar);
    root->addLayout(mainCol, 1);

    connect(logoutBtn, &QPushButton::clicked, this, &AppShell::logoutRequested);

    connect(navList, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0)
            return;
        const QVariant v = navList->item(row)->data(Qt::UserRole);
        setCurrent(static_cast<PageId>(v.toInt()));
    });
}

void AppShell::addNavItem(const QString &text, PageId id)
{
    auto *item = new QListWidgetItem(text);
    item->setData(Qt::UserRole, static_cast<int>(id));
    navList->addItem(item);
}

void AppShell::buildPages()
{
    pageIndex.clear();
    navList->clear();

    const bool isAdmin = state && state->currentUser().role == User::Role::Admin;
    const QString roleText = isAdmin ? "Администратор" : "Клиент";
    const QString nameText = state ? state->currentUser().username : "";
    userLabel->setText(roleText + " • " + nameText);

    if (isAdmin) {
        addNavItem("Поиск", PageId::AdminSearch);
        pageIndex[PageId::AdminSearch] = stack->addWidget(new AdminSearchPage(state));

        addNavItem("Заявки/Сессии", PageId::AdminSessions);
        pageIndex[PageId::AdminSessions] = stack->addWidget(new AdminSessionsPage(state));

        addNavItem("ПК", PageId::AdminComputers);
        pageIndex[PageId::AdminComputers] = stack->addWidget(new ComputersPage(state));

        addNavItem("Тарифы", PageId::AdminRates);
        pageIndex[PageId::AdminRates] = stack->addWidget(new RatesPage(state));

        addNavItem("Отчёты", PageId::AdminReports);
        pageIndex[PageId::AdminReports] = stack->addWidget(new AdminReportsPage(state));

        navList->setCurrentRow(0);
        return;
    }

    // Client
    addNavItem("Запись/Мои сессии", PageId::ClientBooking);
    pageIndex[PageId::ClientBooking] = stack->addWidget(new ClientBookingPage(state));
    navList->setCurrentRow(0);
}

void AppShell::setCurrent(PageId id)
{
    if (!pageIndex.contains(id))
        return;
    stack->setCurrentIndex(pageIndex.value(id));
}
