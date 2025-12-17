#include "AppState.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QStandardPaths>
#include <QDir>

AppState::AppState(QObject *parent)
    : QObject(parent)
    , currentDate(QDate::currentDate())
    , currentClientName("Иванов Иван")
{
    cars = {
        {"Suabru","Двс","Levorg","5800","Свободен"},
        {"Toyota","Двс","Avenis","5500","Свободен"},
        {"Lexus","Двс","RX 300","4700","Свободен"},
        {"BMW","Двс","F 90","999","Свободен"},
        {"Tesla","Электро","Model X Plaid","2100","Свободен"},
        {"Xiomi","Электро","SU7","500","Свободен"},
        {"Mercedes-Benz","Двс","G-Class","7000","Свободен"}
    };
    updateFines();
    // Профиль будет загружен при входе пользователя в mainwindow.cpp
}



bool AppState::isCarFree(int index) const
{
    if (index < 0 || index >= cars.size()) return false;
    QString s = cars[index].status.trimmed().toLower();
    return s == "свободен" || s == "доступен";
}

bool AppState::isCarDraft(int index) const
{
    for (const auto &req : draftRentals)
        if (req.carIndex == index) return true;
    return false;
}

bool AppState::isCarPending(int index) const
{
    for (const auto &req : pendingRentals)
        if (req.carIndex == index) return true;
    return false;
}

bool AppState::isCarActive(int index) const
{
    for (const auto &req : activeRentals)
        if (req.carIndex == index) return true;
    return false;
}

void AppState::addDraftRental(int carIndex, const QString &clientName)
{
    if (!isCarFree(carIndex))
        return;
    for (const auto &req : draftRentals)
        if (req.carIndex == carIndex) return;
    RentalRequest req;
    req.carIndex = carIndex;
    req.clientName = clientName;
    req.startDate = QDate::currentDate();
    req.endDate = QDate::currentDate().addDays(3);
    draftRentals.append(req);
    emit rentalsUpdated();
}

void AppState::removeDraftRental(int carIndex, const QString &clientName)
{
    for (int i = 0; i < draftRentals.size(); ++i) {
        if (draftRentals[i].carIndex == carIndex) {
            // Если указано имя клиента, проверяем что это его черновик
            if (!clientName.isEmpty()) {
                QString rentalClientName = draftRentals[i].clientName.isEmpty() ? currentClientName : draftRentals[i].clientName;
                if (rentalClientName != clientName) {
                    return; // Это не черновик этого клиента
                }
            }
            draftRentals.removeAt(i);
            emit rentalsUpdated();
            return;
        }
    }
}

void AppState::updateDraftRentalDates(int carIndex, const QDate &start, const QDate &end)
{
    for (auto &req : draftRentals) {
        if (req.carIndex == carIndex) {
            req.startDate = start;
            req.endDate = end;
            emit rentalsUpdated();
            return;
        }
    }
}

void AppState::submitDraftRental(int carIndex)
{
    for (int i = 0; i < draftRentals.size(); ++i) {
        if (draftRentals[i].carIndex == carIndex) {
            if (draftRentals[i].startDate > draftRentals[i].endDate)
                return;
            pendingRentals.append(draftRentals[i]);
            draftRentals.removeAt(i);
            if (carIndex >= 0 && carIndex < cars.size())
                cars[carIndex].status = "На рассмотрении";
            emit rentalsUpdated();
            emit carsUpdated();
            return;
        }
    }
}

void AppState::cancelPendingRental(int carIndex, const QString &clientName)
{
    for (int i = 0; i < pendingRentals.size(); ++i) {
        if (pendingRentals[i].carIndex == carIndex) {
            // Если указано имя клиента, проверяем что это его заявка
            if (!clientName.isEmpty()) {
                QString rentalClientName = pendingRentals[i].clientName.isEmpty() ? currentClientName : pendingRentals[i].clientName;
                if (rentalClientName != clientName) {
                    return; // Это не заявка этого клиента
                }
            }
            pendingRentals.removeAt(i);
            if (carIndex >= 0 && carIndex < cars.size() && !isCarActive(carIndex))
                cars[carIndex].status = "Свободен";
            emit rentalsUpdated();
            emit carsUpdated();
            return;
        }
    }
}

void AppState::declinePendingRental(int carIndex)
{
    cancelPendingRental(carIndex);
}

void AppState::confirmRental(int carIndex, const QString &clientName)
{
    QString finalName = clientName;
    for (int i = 0; i < pendingRentals.size(); ++i) {
        if (pendingRentals[i].carIndex == carIndex) {
            if (finalName.isEmpty())
                finalName = pendingRentals[i].clientName;
            activeRentals.append(pendingRentals[i]);
            pendingRentals.removeAt(i);
            break;
        }
    }
    if (carIndex >= 0 && carIndex < cars.size())
        cars[carIndex].status = "Занят";
    // Обновляем штрафы при создании новой активной аренды
    
    updateFines();
    emit rentalsUpdated();
    emit carsUpdated();
}

void AppState::emitCarsUpdated()
{
    emit carsUpdated();
}

void AppState::emitRentalsUpdated()
{
    emit rentalsUpdated();
}

void AppState::emitProfileUpdated()
{
    emit profileUpdated();
}

void AppState::setCurrentDate(const QDate &date)
{
    if (date.isValid() && currentDate != date) {
        currentDate = date;
        updateFines();
        emit currentDateChanged();
        emit rentalsUpdated(); // Обновляем аренды, так как штрафы могут измениться
    }
}

void AppState::updateFines()
{
    fines.clear();
    
    // Проверяем активные аренды на просрочку
    for (const RentalRequest &rental : activeRentals) {
        if (rental.endDate.isValid() && currentDate > rental.endDate) {
            int overdueDays = rental.endDate.daysTo(currentDate);
            if (overdueDays > 0) {
            FineRecord fine;
            fine.carIndex = rental.carIndex;
            fine.clientName = rental.clientName.isEmpty() ? currentClientName : rental.clientName;
                fine.startDate = rental.startDate;
                fine.endDate = rental.endDate;
                fine.rentalDays = qMax(1, rental.startDate.daysTo(rental.endDate));
                fine.overdueDays = overdueDays;
                fines.append(fine);
            }
        }
    }
}

void AppState::payFine(int carIndex, const QString &clientName)
{
    // Ищем штраф для погашения
    for (int i = 0; i < fines.size(); ++i) {
        if (fines[i].carIndex == carIndex && fines[i].clientName == clientName) {
            // Перемещаем в оплаченные штрафы
            paidFines.append(fines[i]);
            // Удаляем из текущих штрафов
            fines.removeAt(i);
            emit rentalsUpdated(); // Обновляем UI
            return;
        }
    }
}

void AppState::closeRentalEarly(int carIndex, const QDate &closeDate, const QString &clientName)
{
    for (int i = 0; i < activeRentals.size(); ++i) {
        if (activeRentals[i].carIndex == carIndex) {
            RentalRequest &rental = activeRentals[i];
            
            // Если указано имя клиента, проверяем что это его аренда
            if (!clientName.isEmpty()) {
                QString rentalClientName = rental.clientName.isEmpty() ? currentClientName : rental.clientName;
                if (rentalClientName != clientName) {
                    return; // Это не аренда этого клиента
                }
            }
            
            // Проверяем, что дата закрытия не раньше даты начала
            if (closeDate < rental.startDate) {
                return; // Нельзя закрыть раньше начала
            }
            
            // Если закрываем в день начала, только админ может это сделать (проверка в UI)
            // Обновляем дату окончания на фактическую дату закрытия
            rental.endDate = closeDate;
            
            // Освобождаем автомобиль
            if (carIndex >= 0 && carIndex < cars.size()) {
                cars[carIndex].status = "Свободен";
            }
            
            // Перемещаем в завершенные аренды (для отчетов)
            RentalRequest completed = rental;
            completed.endDate = closeDate; // Обновляем на фактическую дату закрытия
            completedRentals.append(completed);
            
            // Удаляем из активных
            activeRentals.removeAt(i);
            
            // Обновляем штрафы
            updateFines();
            
            emit rentalsUpdated();
            emit carsUpdated();
            return;
        }
    }
}

UserProfile AppState::getProfile() const
{
    return userProfile;
}

void AppState::setProfile(const UserProfile &profile)
{
    userProfile = profile;
    saveProfile();
    emit profileUpdated();
}

void AppState::loadProfile()
{
    QString profilePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(profilePath);
    profilePath += "/user_profiles.json";
    
    QFile file(profilePath);
    if (!file.open(QIODevice::ReadOnly)) {
        // Если файл не существует, используем значения по умолчанию
        userProfile.email = "";
        userProfile.address = "";
        return;
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        userProfile.email = "";
        userProfile.address = "";
        return;
    }
    
    // Получаем объект со всеми профилями пользователей
    QJsonObject allProfiles = doc.object();
    
    // Загружаем профиль для текущего пользователя
    QString userName = currentClientName;
    if (allProfiles.contains(userName)) {
        QJsonObject userObj = allProfiles[userName].toObject();
        userProfile.email = userObj.value("email").toString("");
        userProfile.address = userObj.value("address").toString("");
    } else {
        // Если профиля для этого пользователя нет, используем значения по умолчанию
        userProfile.email = "";
        userProfile.address = "";
    }
}

void AppState::saveProfile()
{
    QString profilePath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(profilePath);
    profilePath += "/user_profiles.json";
    
    // Сначала загружаем существующие профили, чтобы не потерять данные других пользователей
    QJsonObject allProfiles;
    QFile file(profilePath);
    if (file.open(QIODevice::ReadOnly)) {
        QByteArray data = file.readAll();
        file.close();
        QJsonDocument doc = QJsonDocument::fromJson(data);
        if (!doc.isNull() && doc.isObject()) {
            allProfiles = doc.object();
        }
    }
    
    // Обновляем профиль текущего пользователя
    QString userName = currentClientName;
    QJsonObject userObj;
    userObj["email"] = userProfile.email;
    userObj["address"] = userProfile.address;
    allProfiles[userName] = userObj;
    
    // Сохраняем все профили обратно в файл
    QJsonDocument doc(allProfiles);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(doc.toJson());
        file.close();
    }
}

