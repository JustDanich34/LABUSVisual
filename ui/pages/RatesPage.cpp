#include "RatesPage.h"

#include "club/ClubState.h"

#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

static bool editRateDialog(QWidget *parent, Rate *rate)
{
    if (!rate)
        return false;

    QDialog dlg(parent);
    dlg.setWindowTitle("Тариф");

    QFormLayout form(&dlg);

    QLineEdit *name = new QLineEdit(rate->name, &dlg);
    QLineEdit *type = new QLineEdit(rate->type.isEmpty() ? "simple" : rate->type, &dlg);
    QLineEdit *price = new QLineEdit(QString::number(rate->pricePerHour, 'f', 0), &dlg);
    QLineEdit *params = new QLineEdit(rate->paramsJson.isEmpty() ? "{}" : rate->paramsJson, &dlg);

    form.addRow("Название", name);
    form.addRow("Тип (simple / night_discount)", type);
    form.addRow("Цена (₽/час)", price);
    form.addRow("Params JSON", params);

    auto *bb = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
    form.addRow(bb);

    QObject::connect(bb, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    QObject::connect(bb, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);

    if (dlg.exec() != QDialog::Accepted)
        return false;

    bool ok = false;
    double p = price->text().toDouble(&ok);
    if (!ok)
        p = 0.0;

    rate->name = name->text().trimmed();
    rate->type = type->text().trimmed();
    rate->pricePerHour = p;
    rate->paramsJson = params->text().trimmed();

    return true;
}

RatesPage::RatesPage(ClubState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
    refresh();

    connect(state, &ClubState::ratesChanged, this, &RatesPage::refresh);
}

void RatesPage::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 16);
    root->setSpacing(12);

    auto *title = new QLabel("Тарифы", this);
    title->setObjectName("Title");

    auto *subtitle = new QLabel(
        "Strategy-паттерн: тип тарифа определяет алгоритм расчёта стоимости.\n"
        "Примеры: simple, night_discount.",
        this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    statusLabel = new QLabel("", this);
    statusLabel->setObjectName("Subtitle");
    statusLabel->setWordWrap(true);

    table = new QTableWidget(this);
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({"ID", "Название", "Тип", "₽/час", "Params"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);

    auto *btnRow = new QHBoxLayout();
    auto *addBtn = new QPushButton("Добавить", this);
    addBtn->setObjectName("PrimaryButton");
    auto *editBtn = new QPushButton("Изменить", this);
    auto *delBtn = new QPushButton("Удалить", this);
    delBtn->setObjectName("DangerButton");
    btnRow->addWidget(addBtn);
    btnRow->addWidget(editBtn);
    btnRow->addWidget(delBtn);
    btnRow->addStretch();

    root->addWidget(title);
    root->addWidget(subtitle);
    root->addWidget(statusLabel);
    root->addLayout(btnRow);
    root->addWidget(table, 1);

    connect(addBtn, &QPushButton::clicked, this, &RatesPage::onAdd);
    connect(editBtn, &QPushButton::clicked, this, &RatesPage::onEdit);
    connect(delBtn, &QPushButton::clicked, this, &RatesPage::onDelete);
}

void RatesPage::refresh()
{
    if (!state)
        return;

    const auto list = state->rates();
    table->setRowCount(list.size());
    for (int i = 0; i < list.size(); ++i) {
        table->setItem(i, 0, new QTableWidgetItem(QString::number(list[i].id)));
        table->setItem(i, 1, new QTableWidgetItem(list[i].name));
        table->setItem(i, 2, new QTableWidgetItem(list[i].type));
        table->setItem(i, 3, new QTableWidgetItem(QString::number(list[i].pricePerHour, 'f', 0)));
        table->setItem(i, 4, new QTableWidgetItem(list[i].paramsJson));
    }
}

void RatesPage::onAdd()
{
    Rate r;
    r.name = "Новый тариф";
    r.type = "simple";
    r.pricePerHour = 100.0;
    r.paramsJson = "{}";

    if (!editRateDialog(this, &r))
        return;

    QString err;
    if (!state->addRate(r, &err)) {
        statusLabel->setText("Ошибка: " + err);
        statusLabel->setStyleSheet("color:#dc2626;");
        return;
    }

    statusLabel->setText("Тариф добавлен.");
    statusLabel->setStyleSheet("color:#16a34a;");
}

void RatesPage::onEdit()
{
    const int row = table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Тарифы", "Выберите строку");
        return;
    }

    Rate r;
    r.id = table->item(row, 0)->text().toInt();
    r.name = table->item(row, 1)->text();
    r.type = table->item(row, 2)->text();
    r.pricePerHour = table->item(row, 3)->text().toDouble();
    r.paramsJson = table->item(row, 4)->text();

    if (!editRateDialog(this, &r))
        return;

    QString err;
    if (!state->updateRate(r, &err)) {
        statusLabel->setText("Ошибка: " + err);
        statusLabel->setStyleSheet("color:#dc2626;");
        return;
    }

    statusLabel->setText("Тариф обновлен.");
    statusLabel->setStyleSheet("color:#16a34a;");
}

void RatesPage::onDelete()
{
    const int row = table->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Тарифы", "Выберите строку");
        return;
    }

    const int id = table->item(row, 0)->text().toInt();

    if (QMessageBox::question(this, "Тарифы", "Удалить тариф?") != QMessageBox::Yes)
        return;

    QString err;
    if (!state->deleteRate(id, &err)) {
        statusLabel->setText("Ошибка: " + err);
        statusLabel->setStyleSheet("color:#dc2626;");
        return;
    }

    statusLabel->setText("Тариф удален.");
    statusLabel->setStyleSheet("color:#16a34a;");
}
