#ifndef RENTALPAGE_H
#define RENTALPAGE_H

#include <QWidget>
#include <QDate>
#include "AppState.h"

class QPushButton;
class QComboBox;
class QHBoxLayout;
class QVBoxLayout;
class QLabel;
class QScrollArea;
struct RentalRequest;

class RentalPage : public QWidget
{
    Q_OBJECT
public:
    explicit RentalPage(AppState *state, QWidget *parent = nullptr);
signals:
    void backPressed();
    void logoutPressed();
private:
    void setupUi();
    void rebuildLists();
    QWidget *createPendingCard(const RentalRequest &req);
    QWidget *createActiveCard(const RentalRequest &req);
    void clearLayout(QLayout *layout);
    void updateCounters();
    AppState *state;
    QVBoxLayout *pendingLayout;
    QVBoxLayout *activeLayout;
    QLabel *pendingCount;
    QLabel *activeCount;
    QScrollArea *pendingScroll;
    QScrollArea *activeScroll;
};

class ClientRentalPage : public QWidget
{
    Q_OBJECT
public:
    explicit ClientRentalPage(AppState *state, QWidget *parent = nullptr);
signals:
    void backPressed();
    void logoutPressed();
private:
    void setupUi();
    void rebuildLists();
    QWidget *createDraftCard(const RentalRequest &req);
    QWidget *createPendingCard(const RentalRequest &req);
    QWidget *createActiveCard(const RentalRequest &req);
    void clearLayout(QLayout *layout);
    void updateCounters();
    AppState *state;
    QVBoxLayout *draftLayout;
    QVBoxLayout *pendingLayout;
    QVBoxLayout *activeLayout;
    QLabel *draftCount;
    QLabel *pendingCount;
    QLabel *activeCount;
    QScrollArea *draftScroll;
    QScrollArea *pendingScroll;
    QScrollArea *activeScroll;
};

#endif // RENTALPAGE_H