#ifndef ADMINHOMEPAGE_H
#define ADMINHOMEPAGE_H

#include <QWidget>

class AppState;
class QDateEdit;
class QLabel;
class QLineEdit;

class AdminHomePage : public QWidget
{
    Q_OBJECT
public:
    explicit AdminHomePage(AppState *state, QWidget *parent = nullptr);

private:
    void setupUi();
    void runSearch();

    AppState *state;

    QDateEdit *dateEdit;
    QLineEdit *clientEdit;

    QLabel *statusLabel;
    QLabel *carLabel;
    QLabel *clientLabel;
    QLabel *engineLabel;
    QLabel *dateStartLabel;
    QLabel *dateEndLabel;
    QLabel *periodLabel;
    QLabel *priceLabel;
};

#endif // ADMINHOMEPAGE_H
