#ifndef PROFILEPAGE_H
#define PROFILEPAGE_H

#include <QWidget>

class AppState;
class QLineEdit;
class QPushButton;
class QLabel;

class ProfilePage : public QWidget
{
    Q_OBJECT
public:
    explicit ProfilePage(AppState *state, QWidget *parent = nullptr);

private slots:
    void onSaveClicked();
    void refresh();

private:
    void setupUi();

    AppState *state;
    QLineEdit *emailEdit;
    QLineEdit *addressEdit;
    QPushButton *saveButton;
    QLabel *statusLabel;
};

#endif // PROFILEPAGE_H

