#ifndef CLIENTHOMEPAGE_H
#define CLIENTHOMEPAGE_H

#include <QWidget>

class AppState;
class QLabel;
class QTableWidget;

class ClientHomePage : public QWidget
{
    Q_OBJECT
public:
    explicit ClientHomePage(AppState *state, QWidget *parent = nullptr);

private:
    void setupUi();
    void refresh();

    AppState *state;
    QLabel *titleLabel;
    QLabel *hintLabel;
    QTableWidget *table;
};

#endif // CLIENTHOMEPAGE_H
