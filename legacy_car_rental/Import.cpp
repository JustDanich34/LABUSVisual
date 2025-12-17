#include "Import.h"
#include "AppState.h"

#include <QVBoxLayout>
#include <QPushButton>
#include <QHBoxLayout>
#include <QLabel>
#include <QFrame>
#include <QFileDialog>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QDate>
#include <QDateTime>

ImportPage::ImportPage(AppState *state, QWidget *parent)
    : QWidget(parent)
    , state(state)
{
    setupUi();
}

void ImportPage::setupUi() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    QLabel *title = new QLabel("Импорт/Экспорт", this);
    title->setObjectName("Title");
    QLabel *subtitle = new QLabel("Быстро сохраняйте резервные копии и переносите данные между окружениями.", this);
    subtitle->setObjectName("Subtitle");
    subtitle->setWordWrap(true);

    mainLayout->addWidget(title);
    mainLayout->addWidget(subtitle);

    auto makeCard = [this](const QString &titleText, const QString &desc, const QString &importText, const QString &exportText, auto importSlot, auto exportSlot) {
        QFrame *card = new QFrame(this);
        card->setObjectName("Card");
        QVBoxLayout *box = new QVBoxLayout(card);
        box->setContentsMargins(14, 12, 14, 12);
        box->setSpacing(8);

        QLabel *header = new QLabel(titleText, card);
        header->setObjectName("Title");
        QFont hf = header->font();
        hf.setPointSize(18);
        hf.setBold(true);
        header->setFont(hf);

        QLabel *descLabel = new QLabel(desc, card);
        descLabel->setWordWrap(true);
        descLabel->setObjectName("Subtitle");

        QHBoxLayout *btns = new QHBoxLayout();
        btns->setSpacing(10);
        QPushButton *importBtn = new QPushButton(importText, card);
        QPushButton *exportBtn = new QPushButton(exportText, card);
        importBtn->setObjectName("PrimaryButton");
        exportBtn->setObjectName("SecondaryButton");
        btns->addWidget(importBtn);
        btns->addWidget(exportBtn);
        btns->addStretch();

        connect(importBtn, &QPushButton::clicked, this, importSlot);
        connect(exportBtn, &QPushButton::clicked, this, exportSlot);

        box->addWidget(header);
        box->addWidget(descLabel);
        box->addLayout(btns);
        return card;
    };

    mainLayout->addWidget(makeCard("Автопарк", "Импортируйте новые каталоги или выгружайте актуальный список автомобилей для интеграции с партнёрами.", "Импортировать автомобили", "Экспортировать автомобили", &ImportPage::onImportCars, &ImportPage::onExportCars));
    mainLayout->addWidget(makeCard("Аренды", "Полный перенос заявок: черновики, в рассмотрении, активные и завершённые сделки.", "Импортировать аренды", "Экспортировать аренды", &ImportPage::onImportRental, &ImportPage::onExportRental));
    mainLayout->addWidget(makeCard("Штрафы", "История начисленных и оплаченных штрафов с датами и периодами аренды.", "Импортировать штрафы", "Экспортировать штрафы", &ImportPage::onImportFine, &ImportPage::onExportFine));
    mainLayout->addWidget(makeCard("Отчёты", "Готовые метрики по доходам, штрафам и загрузке автопарка.", "Импортировать отчёт", "Экспортировать отчёт", &ImportPage::onImportReport, &ImportPage::onExportReport));
    mainLayout->addStretch();
}

QString ImportPage::askOpenFile(const QString &title) const
{
    return QFileDialog::getOpenFileName(const_cast<ImportPage*>(this), title, QString(), "Файлы JSON (*.json)");
}

QString ImportPage::askSaveFile(const QString &title) const
{
    return QFileDialog::getSaveFileName(const_cast<ImportPage*>(this), title, QString(), "Файлы JSON (*.json)");
}

bool ImportPage::writeJson(const QJsonDocument &doc, const QString &path)
{
    if (path.isEmpty())
        return false;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для записи.");
        return false;
    }
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

QJsonDocument ImportPage::readJson(const QString &path)
{
    if (path.isEmpty())
        return QJsonDocument();
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Ошибка", "Не удалось открыть файл для чтения.");
        return QJsonDocument();
    }
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error != QJsonParseError::NoError) {
        QMessageBox::warning(this, "Ошибка", "Некорректный формат JSON: " + error.errorString());
        return QJsonDocument();
    }
    return doc;
}

void ImportPage::onImportCars()
{
    if (!state) return;
    QJsonDocument doc = readJson(askOpenFile("Выберите файл JSON с автомобилями"));
    if (!doc.isArray())
        return;
    QList<CarInfo> cars;
    for (const QJsonValue &value : doc.array()) {
        QJsonObject obj = value.toObject();
        CarInfo info;
        info.mark = obj.value("mark").toString();
        info.engine = obj.value("engine").toString();
        info.model = obj.value("model").toString();
        info.price = obj.value("price").toString();
        info.status = obj.value("status").toString();
        if (!info.mark.isEmpty())
            cars.append(info);
    }
    if (!cars.isEmpty()) {
        state->cars = cars;
        state->emitCarsUpdated();
        QMessageBox::information(this, "Выполнено", "Загрузка автомобилей завершена.");
    }
}

void ImportPage::onExportCars()
{
    if (!state) return;
    QJsonArray arr;
    for (const CarInfo &car : state->cars) {
        QJsonObject obj;
        obj["mark"] = car.mark;
        obj["engine"] = car.engine;
        obj["model"] = car.model;
        obj["price"] = car.price;
        obj["status"] = car.status;
        arr.append(obj);
    }
    if (writeJson(QJsonDocument(arr), askSaveFile("Сохранить автомобили в файл JSON")))
        QMessageBox::information(this, "Выполнено", "Выгрузка автомобилей завершена.");
}

static QJsonObject rentalToJson(const RentalRequest &req)
{
    QJsonObject obj;
    obj["carIndex"] = req.carIndex;
    obj["clientName"] = req.clientName;
    obj["startDate"] = req.startDate.toString(Qt::ISODate);
    obj["endDate"] = req.endDate.toString(Qt::ISODate);
    return obj;
}

static RentalRequest rentalFromJson(const QJsonObject &obj)
{
    RentalRequest req;
    req.carIndex = obj.value("carIndex").toInt(-1);
    req.clientName = obj.value("clientName").toString();
    req.startDate = QDate::fromString(obj.value("startDate").toString(), Qt::ISODate);
    req.endDate = QDate::fromString(obj.value("endDate").toString(), Qt::ISODate);
    return req;
}

void ImportPage::onImportRental()
{
    if (!state) return;
    QJsonDocument doc = readJson(askOpenFile("Выберите файл JSON с арендами"));
    if (!doc.isObject()) return;
    QJsonObject root = doc.object();

    auto loadList = [](const QJsonArray &arr) {
        QList<RentalRequest> list;
        for (const QJsonValue &value : arr)
            list.append(rentalFromJson(value.toObject()));
        return list;
    };

    if (root.contains("draft"))
        state->draftRentals = loadList(root.value("draft").toArray());
    if (root.contains("pending"))
        state->pendingRentals = loadList(root.value("pending").toArray());
    if (root.contains("active"))
        state->activeRentals = loadList(root.value("active").toArray());
    if (root.contains("completed"))
        state->completedRentals = loadList(root.value("completed").toArray());

    state->emitRentalsUpdated();
    QMessageBox::information(this, "Выполнено", "Данные аренд загружены.");
}

void ImportPage::onExportRental()
{
    if (!state) return;
    QJsonObject root;
    auto fill = [](const QList<RentalRequest> &list) {
        QJsonArray arr;
        for (const RentalRequest &req : list)
            arr.append(rentalToJson(req));
        return arr;
    };
    root["draft"] = fill(state->draftRentals);
    root["pending"] = fill(state->pendingRentals);
    root["active"] = fill(state->activeRentals);
    root["completed"] = fill(state->completedRentals);

    if (writeJson(QJsonDocument(root), askSaveFile("Сохранить аренды в файл JSON")))
        QMessageBox::information(this, "Выполнено", "Выгрузка аренд завершена.");
}

void ImportPage::onImportFine()
{
    if (!state) return;
    QJsonDocument doc = readJson(askOpenFile("Выберите файл JSON со штрафами"));
    if (!doc.isObject() && !doc.isArray()) return;

    QList<FineRecord> fines;
    QList<FineRecord> paidFines;

    if (doc.isObject()) {
        // Новый формат с разделением на fines и paidFines
        QJsonObject root = doc.object();
        if (root.contains("fines")) {
            for (const QJsonValue &val : root.value("fines").toArray()) {
                QJsonObject obj = val.toObject();
                FineRecord record;
                record.carIndex = obj.value("carIndex").toInt(-1);
                record.clientName = obj.value("clientName").toString();
                record.startDate = QDate::fromString(obj.value("startDate").toString(), Qt::ISODate);
                record.endDate = QDate::fromString(obj.value("endDate").toString(), Qt::ISODate);
                record.rentalDays = obj.value("rentalDays").toInt();
                record.overdueDays = obj.value("overdueDays").toInt();
                fines.append(record);
            }
        }
        if (root.contains("paidFines")) {
            for (const QJsonValue &val : root.value("paidFines").toArray()) {
                QJsonObject obj = val.toObject();
                FineRecord record;
                record.carIndex = obj.value("carIndex").toInt(-1);
                record.clientName = obj.value("clientName").toString();
                record.startDate = QDate::fromString(obj.value("startDate").toString(), Qt::ISODate);
                record.endDate = QDate::fromString(obj.value("endDate").toString(), Qt::ISODate);
                record.rentalDays = obj.value("rentalDays").toInt();
                record.overdueDays = obj.value("overdueDays").toInt();
                paidFines.append(record);
            }
        }
        // Загружаем текущую дату, если она есть
        if (root.contains("currentDate")) {
            QDate savedDate = QDate::fromString(root.value("currentDate").toString(), Qt::ISODate);
            if (savedDate.isValid()) {
                state->setCurrentDate(savedDate);
            }
        }
    } else if (doc.isArray()) {
        // Старый формат - только fines
        for (const QJsonValue &val : doc.array()) {
            QJsonObject obj = val.toObject();
            FineRecord record;
            record.carIndex = obj.value("carIndex").toInt(-1);
            record.clientName = obj.value("clientName").toString();
            record.startDate = QDate::fromString(obj.value("startDate").toString(), Qt::ISODate);
            record.endDate = QDate::fromString(obj.value("endDate").toString(), Qt::ISODate);
            record.rentalDays = obj.value("rentalDays").toInt();
            record.overdueDays = obj.value("overdueDays").toInt();
            fines.append(record);
        }
    }

    state->fines = fines;
    state->paidFines = paidFines;
    QMessageBox::information(this, "Выполнено", "Загрузка штрафов завершена.");
}

void ImportPage::onExportFine()
{
    if (!state) return;
    QJsonObject root;
    QJsonArray finesArr;
    for (const FineRecord &record : state->fines) {
        QJsonObject obj;
        obj["carIndex"] = record.carIndex;
        obj["clientName"] = record.clientName;
        obj["startDate"] = record.startDate.toString(Qt::ISODate);
        obj["endDate"] = record.endDate.toString(Qt::ISODate);
        obj["rentalDays"] = record.rentalDays;
        obj["overdueDays"] = record.overdueDays;
        finesArr.append(obj);
    }
    root["fines"] = finesArr;

    QJsonArray paidFinesArr;
    for (const FineRecord &record : state->paidFines) {
        QJsonObject obj;
        obj["carIndex"] = record.carIndex;
        obj["clientName"] = record.clientName;
        obj["startDate"] = record.startDate.toString(Qt::ISODate);
        obj["endDate"] = record.endDate.toString(Qt::ISODate);
        obj["rentalDays"] = record.rentalDays;
        obj["overdueDays"] = record.overdueDays;
        paidFinesArr.append(obj);
    }
    root["paidFines"] = paidFinesArr;

    // Сохраняем текущую дату
    root["currentDate"] = state->currentDate.toString(Qt::ISODate);

    if (writeJson(QJsonDocument(root), askSaveFile("Сохранить штрафы в файл JSON")))
        QMessageBox::information(this, "Выполнено", "Выгрузка штрафов завершена.");
}

QJsonObject ImportPage::buildReportMetrics() const
{
    QJsonObject report;
    if (!state) return report;

    double totalIncome = 0.0;
    int rentalsCount = 0;
    int rentalDaysAccum = 0;
    const int fleetSize = qMax(1, state->cars.size());

    auto parsePrice = [](const QString &price) {
        bool ok = false;
        double value = price.toDouble(&ok);
        if (!ok) value = price.toInt(&ok);
        if (!ok) value = 0.0;
        return value;
    };

    auto processList = [&](const QList<RentalRequest> &list) {
        for (const auto &req : list) {
            if (req.startDate.isNull() || req.endDate.isNull())
                continue;
            int days = qMax(1, req.startDate.daysTo(req.endDate));
            rentalDaysAccum += days;
            rentalsCount++;
            if (req.carIndex >= 0 && req.carIndex < state->cars.size())
                totalIncome += parsePrice(state->cars[req.carIndex].price) * days;
        }
    };

    processList(state->pendingRentals);
    processList(state->activeRentals);
    processList(state->completedRentals);

    // Подсчитываем оплаченные штрафы
    double totalFinesIncome = 0.0;
    for (const FineRecord &fine : state->paidFines) {
        if (fine.carIndex >= 0 && fine.carIndex < state->cars.size()) {
            const CarInfo &car = state->cars[fine.carIndex];
            bool ok = false;
            double basePrice = car.price.toDouble(&ok);
            if (!ok) basePrice = car.price.toInt(&ok);
            if (!ok) basePrice = 0.0;
            const double costPerOverdueDay = basePrice + (basePrice * 0.25);
            const double fineAmount = costPerOverdueDay * fine.overdueDays;
            totalFinesIncome += fineAmount;
        }
    }

    double utilization = (fleetSize > 0)
                             ? (static_cast<double>(rentalDaysAccum) / (fleetSize * 30.0)) * 100.0
                             : 0.0;

    report["generatedAt"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    report["currentDate"] = state->currentDate.toString(Qt::ISODate); // Сохраняем текущую дату
    report["totalIncome"] = totalIncome;
    report["totalFinesIncome"] = totalFinesIncome; // Добавляем доход от штрафов
    report["totalRevenue"] = totalIncome + totalFinesIncome; // Общий доход
    report["rentalsCount"] = rentalsCount;
    report["utilizationPercent"] = utilization;
    return report;
}

void ImportPage::onImportReport()
{
    QJsonDocument doc = readJson(askOpenFile("Импортировать отчет"));
    if (!doc.isObject()) return;
    QJsonObject obj = doc.object();

    // Загружаем текущую дату, если она есть
    if (obj.contains("currentDate")) {
        QDate savedDate = QDate::fromString(obj.value("currentDate").toString(), Qt::ISODate);
        if (savedDate.isValid()) {
            state->setCurrentDate(savedDate);
        }
    }

    QString totalRevenue = QString::number(obj.value("totalRevenue").toDouble(obj.value("totalIncome").toDouble()), 'f', 0);
    QString finesIncome = QString::number(obj.value("totalFinesIncome").toDouble(0.0), 'f', 0);

    QString summary = QString("Отчет от %1\nОбщий доход: %2 руб.\n  - Аренды: %3 руб.\n  - Штрафы: %4 руб.\nАренды: %5\nЗагруженность: %6%")
                          .arg(obj.value("generatedAt").toString(""),
                               totalRevenue,
                               QString::number(obj.value("totalIncome").toDouble(), 'f', 0),
                               finesIncome)
                          .arg(obj.value("rentalsCount").toInt())
                          .arg(QString::number(obj.value("utilizationPercent").toDouble(), 'f', 1));
    QMessageBox::information(this, "Импортированный отчет", summary);
}

void ImportPage::onExportReport()
{
    if (writeJson(QJsonDocument(buildReportMetrics()), askSaveFile("Выгрузить отчет JSON")))
        QMessageBox::information(this, "Выполнено", "Отчет выгружен.");
}
