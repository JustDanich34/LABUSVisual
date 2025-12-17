QT       += core gui sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000

SOURCES += \
    club/ClubState.cpp \
    club/data/ClubRepository.cpp \
    club/data/DatabaseManager.cpp \
    club/models/Computer.cpp \
    club/models/Rate.cpp \
    club/models/Session.cpp \
    club/models/User.cpp \
    club/rates/NightDiscountStrategy.cpp \
    club/rates/RateStrategyFactory.cpp \
    club/rates/SimpleRateStrategy.cpp \
    club/reports/ReportManager.cpp \
    main.cpp \
    mainwindow.cpp \
    ui/AppShell.cpp \
    ui/LoginPage.cpp \
    ui/RegisterDialog.cpp \
    ui/RoleWindow.cpp \
    ui/pages/AdminReportsPage.cpp \
    ui/pages/AdminSearchPage.cpp \
    ui/pages/AdminSessionsPage.cpp \
    ui/pages/ClientBookingPage.cpp \
    ui/pages/ComputersPage.cpp \
    ui/pages/RatesPage.cpp

HEADERS += \
    club/ClubState.h \
    club/data/ClubRepository.h \
    club/data/DatabaseManager.h \
    club/models/Computer.h \
    club/models/Rate.h \
    club/models/Session.h \
    club/models/User.h \
    club/rates/NightDiscountStrategy.h \
    club/rates/RateStrategy.h \
    club/rates/RateStrategyFactory.h \
    club/rates/SimpleRateStrategy.h \
    club/reports/ReportManager.h \
    mainwindow.h \
    ui/AppShell.h \
    ui/LoginPage.h \
    ui/RegisterDialog.h \
    ui/RoleWindow.h \
    ui/pages/AdminReportsPage.h \
    ui/pages/AdminSearchPage.h \
    ui/pages/AdminSessionsPage.h \
    ui/pages/ClientBookingPage.h \
    ui/pages/ComputersPage.h \
    ui/pages/RatesPage.h

RESOURCES += \
    resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
