#ifndef CARSPAGE_H
#define CARSPAGE_H

#include <QWidget>
#include "AppState.h"
#include <QVector>
#include <QTableWidget>

class QComboBox;
class QLineEdit;
class QLabel;
class QFrame;
class QScrollArea;
class QVBoxLayout;

class QPushButton;
class AppState;

class CarsPage : public QWidget
{
    Q_OBJECT
public:
    explicit CarsPage(AppState *state, QWidget *parent = nullptr);
    void filterCarsByCol(int col, const QString &value);
    void sortCarsByPrice();

private slots:
    void onAddCar();
    void onEditCar();
    void onDeleteCar();

private:
    void setupUi();
    void rebuildFilters();
    void applyFilters();
    void fillTable(const QList<int> &carIndexes);
    QList<int> filteredIndexes() const;
    void updateStats();
    void updateSelectionHint();
    void clearCards();
    QFrame *makeCarCard(int carIndex);
    void highlightSelection();

    AppState *state;
    int activeRowIdx;

    // UI
    QLineEdit *searchEdit;
    QComboBox *markFilter;
    QComboBox *engineFilter;
    QComboBox *modelFilter;
    QComboBox *statusFilter;
    QPushButton *sortPriceBtn;
    QPushButton *clearBtn;

    QScrollArea *listScroll;
    QVBoxLayout *cardsLayout;
    QVector<QFrame*> cardWidgets;
    QVector<int> visibleCarIndexes;
    bool sortEnabled = false;
    bool sortAscending = true;

    QPushButton *addBtn;
    QPushButton *editBtn;
    QPushButton *delBtn;
    QLabel *totalBadge;
    QLabel *freeBadge;
    QLabel *busyBadge;
    QLabel *pendingBadge;
    QLabel *selectionHint;
signals:
    void backPressed();
    void logoutPressed();
};

class ClientCarsPage : public QWidget
{
    Q_OBJECT
public:
    explicit ClientCarsPage(AppState *state, QWidget *parent = nullptr);
    void refresh();
signals:
    void backPressed();
    void logoutPressed();
private slots:
    void rentCar(int carIndex);
private:
    void setupUi();
    void refreshTable();
    void clearClientCards();
    QFrame *makeClientCard(int carIndex);
    QVector<QFrame*> clientCardWidgets;
    QScrollArea *clientListScroll;
    QVBoxLayout *clientCardsLayout;
    AppState *state;
    QVector<int> clientVisibleIndexes;
};

#endif // CARSPAGE_H
