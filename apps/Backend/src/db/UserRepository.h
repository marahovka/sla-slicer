#pragma once

#include <QString>
#include <QJsonObject>

// CRUD для пользователей
class UserRepository {
public:
    // Создать пользователя. Возвращает id или пустую строку при ошибке (логин занят).
    static QString createUser(const QString& login, const QString& password);

    // Аутентификация. Возвращает id пользователя или пустую строку.
    static QString authenticate(const QString& login, const QString& password);

    // Получить информацию о пользователе по id
    static QJsonObject getUserById(const QString& userId);
};
