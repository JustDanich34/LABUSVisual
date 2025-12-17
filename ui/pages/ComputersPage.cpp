#include "ComputersPage.h"

#include "club/ClubState.h"

#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ComputersPage::ComputersPage(ClubState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refresh();

    connect(state, &ClubState::computersChanged, this, &ComputersPage::refresh);
}

void ComputersPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto *title = new QLabel("ПК (управление)", this);
    title->setObjectName("Title");

    auto *subtitle = new QLabel("Добавление и удаление компьютеров (номер ПК).", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    statusLabel = new QLabel("", this);
    statusLabel->setObjectName("Subtitle");
    statusLabel->setWordWrap(true);

    table = new QTableWidget(this);
    table->setColumnCount(2);
    table->setHorizontalHeaderLabels({"ID", "Номер ПК"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);

    auto *btnRow = new QHBoxLayout();
    auto *addBtn = new QPushButton("Добавить", this);
    addBtn->setObjectName("PrimaryButton");
    auto *delBtn = new QPushButton("Удалить", this);
    delBtn->setObjectName("DangerButton");
    btnRow->addWidget(addBtn);
    btnRow->addWidget(delBtn);
    btnRow->addStretch();

    root->addWidget(title);
    root->addWidget(subtitle);
    root->addWidget(statusLabel);
    root->addLayout(btnRow);
    root->addWidget(table, 1);

    connect(addBtn, &QPushButton::clicked, this, &ComputersPage::onAdd);
    connect(delBtn, &QPushButton::clicked, this, &ComputersPage::onDelete);
}

void ComputersPage::refresh()
{
    if (!state)
        return;

    const auto list = state->computers();
    table->setRowCount(list.size());

    for (int i = 0; i < list.size(); ++i) {
        table->setItem(i, 0, new QTableWidgetItem(QString::number(list[i].id)));
        table->setItem(i, 1, new QTableWidgetItem(QString::number(list[i].number)));
    }
}

void ComputersPage::onAdd()
{
    bool ok = false;
    int number = QInputDialog::getInt(this, "Добавить ПК", "Номер ПК:", 1, 1, 999, 1, &ok);
    if (!ok)
        return;

    QString err;
    if (!state->addComputer(number, &err)) {
        statusLabel->setText("Ошибка: " + err);
        statusLabel->setStyleSheet("color:#dc2626;");
        return;
    }

    statusLabel->setText("ПК добавлен.");
    statusLabel->setStyleSheet("color:#16a34a;");
}

void ComputersPage::onDelete()
{
    auto items = table->selectedItems();
    if (items.isEmpty()) {
        QMessageBox::warning(this, "Удаление", "Выберите строку");
        return;
    }
    const int row = table->currentRow();
    const int id = table->item(row, 0)->text().toInt();

    if (QMessageBox::question(this, "Удаление", "Удалить выбранный ПК?") != QMessageBox::Yes)
        return;

    QString err;
    if (!state->deleteComputer(id, &err)) {
        statusLabel->setText("Ошибка: " + err);
        statusLabel->setStyleSheet("color:#dc2626;");
        return;
    }

    statusLabel->setText("ПК удален.");
    statusLabel->setStyleSheet("color:#16a34a;");
}
