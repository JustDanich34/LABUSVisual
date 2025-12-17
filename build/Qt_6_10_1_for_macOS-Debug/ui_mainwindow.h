/********************************************************************************
** Form generated from reading UI file 'mainwindow.ui'
**
** Created by: Qt User Interface Compiler version 6.10.1
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_MAINWINDOW_H
#define UI_MAINWINDOW_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_MainWindow
{
public:
    QWidget *centralwidget;
    QVBoxLayout *verticalLayout;
    QSpacerItem *spacerTop;
    QLabel *labelTitle;
    QSpacerItem *spacerA;
    QLineEdit *lineEditUsername;
    QSpacerItem *spacerB;
    QLineEdit *lineEditPassword;
    QSpacerItem *spacerC;
    QLineEdit *lineEditUserType;
    QSpacerItem *spacerD;
    QPushButton *pushButtonLogin;
    QSpacerItem *spacerBottom;
    QMenuBar *menubar;
    QStatusBar *statusbar;

    void setupUi(QMainWindow *MainWindow)
    {
        if (MainWindow->objectName().isEmpty())
            MainWindow->setObjectName("MainWindow");
        MainWindow->resize(800, 600);
        centralwidget = new QWidget(MainWindow);
        centralwidget->setObjectName("centralwidget");
        verticalLayout = new QVBoxLayout(centralwidget);
        verticalLayout->setObjectName("verticalLayout");
        spacerTop = new QSpacerItem(20, 60, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(spacerTop);

        labelTitle = new QLabel(centralwidget);
        labelTitle->setObjectName("labelTitle");
        labelTitle->setAlignment(Qt::AlignCenter);

        verticalLayout->addWidget(labelTitle);

        spacerA = new QSpacerItem(20, 40, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(spacerA);

        lineEditUsername = new QLineEdit(centralwidget);
        lineEditUsername->setObjectName("lineEditUsername");

        verticalLayout->addWidget(lineEditUsername);

        spacerB = new QSpacerItem(20, 20, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(spacerB);

        lineEditPassword = new QLineEdit(centralwidget);
        lineEditPassword->setObjectName("lineEditPassword");
        lineEditPassword->setEchoMode(QLineEdit::Password);

        verticalLayout->addWidget(lineEditPassword);

        spacerC = new QSpacerItem(20, 20, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(spacerC);

        lineEditUserType = new QLineEdit(centralwidget);
        lineEditUserType->setObjectName("lineEditUserType");

        verticalLayout->addWidget(lineEditUserType);

        spacerD = new QSpacerItem(20, 30, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(spacerD);

        pushButtonLogin = new QPushButton(centralwidget);
        pushButtonLogin->setObjectName("pushButtonLogin");

        verticalLayout->addWidget(pushButtonLogin);

        spacerBottom = new QSpacerItem(20, 60, QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Expanding);

        verticalLayout->addItem(spacerBottom);

        MainWindow->setCentralWidget(centralwidget);
        menubar = new QMenuBar(MainWindow);
        menubar->setObjectName("menubar");
        menubar->setGeometry(QRect(0, 0, 800, 21));
        MainWindow->setMenuBar(menubar);
        statusbar = new QStatusBar(MainWindow);
        statusbar->setObjectName("statusbar");
        MainWindow->setStatusBar(statusbar);

        retranslateUi(MainWindow);

        QMetaObject::connectSlotsByName(MainWindow);
    } // setupUi

    void retranslateUi(QMainWindow *MainWindow)
    {
        centralwidget->setStyleSheet(QCoreApplication::translate("MainWindow", "background-color: #3a3a3a;", nullptr));
        labelTitle->setText(QCoreApplication::translate("MainWindow", "Login", nullptr));
        labelTitle->setStyleSheet(QCoreApplication::translate("MainWindow", "font-size:32px;color:black", nullptr));
        lineEditUsername->setPlaceholderText(QCoreApplication::translate("MainWindow", "username", nullptr));
        lineEditUsername->setStyleSheet(QCoreApplication::translate("MainWindow", "background-color:#d3d3d3;color:#444;font-size:20px;border-radius:18px;padding:12px;", nullptr));
        lineEditPassword->setPlaceholderText(QCoreApplication::translate("MainWindow", "password", nullptr));
        lineEditPassword->setStyleSheet(QCoreApplication::translate("MainWindow", "background-color:#d3d3d3;color:#444;font-size:20px;border-radius:18px;padding:12px;", nullptr));
        lineEditUserType->setPlaceholderText(QCoreApplication::translate("MainWindow", "user", nullptr));
        lineEditUserType->setStyleSheet(QCoreApplication::translate("MainWindow", "background-color:#d3d3d3;color:#444;font-size:20px;border-radius:18px;padding:12px;", nullptr));
        pushButtonLogin->setText(QCoreApplication::translate("MainWindow", "LOG IN", nullptr));
        pushButtonLogin->setStyleSheet(QCoreApplication::translate("MainWindow", "background-color:black;color:white;font-size:20px;border-radius:8px;padding:8px 32px;", nullptr));
        (void)MainWindow;
    } // retranslateUi

};

namespace Ui {
    class MainWindow: public Ui_MainWindow {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_MAINWINDOW_H
