#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QPalette>

#include "club/ClubState.h"
#include "mainwindow.h"

static void applyAppTheme(QApplication &app)
{
    app.setStyle("Fusion");

    QPalette p = app.palette();
    p.setColor(QPalette::Window, QColor("#0b1426"));
    p.setColor(QPalette::Base, QColor("#0f1a2c"));
    p.setColor(QPalette::AlternateBase, QColor("#101a2d"));
    p.setColor(QPalette::Text, QColor("#e8edf5"));
    p.setColor(QPalette::Button, QColor("#0f213c"));
    p.setColor(QPalette::ButtonText, QColor("#e8edf5"));
    p.setColor(QPalette::Highlight, QColor("#2f7bff"));
    p.setColor(QPalette::HighlightedText, QColor("#0b1426"));
    app.setPalette(p);

    QFile f(":/styles/app.qss");
    if (f.open(QIODevice::ReadOnly))
        app.setStyleSheet(QString::fromUtf8(f.readAll()));
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    applyAppTheme(a);

    auto *state = new ClubState();
    QString err;
    if (!state->init(&err)) {
        QMessageBox::critical(nullptr, "Ошибка", "Не удалось запустить приложение: " + err);
        return 1;
    }

    MainWindow w(state);
    state->setParent(&w);
    w.show();

    return a.exec();
}
