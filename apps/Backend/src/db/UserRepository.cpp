#include "UserRepository.h"
#include "Database.h"
#include <QSqlQuery>
#include <QDateTime>

QString UserRepository::createUser(const QString& login, const QString& password)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    // Проверка: существует ли уже такой логин
    q.prepare("SELECT id FROM users WHERE login = ?");
    q.addBindValue(login);
    q.exec();
    if (q.next()) {
        return QString(); // логин занят
    }

    QString id = Database::generateId();
    QString hash = Database::hashPassword(password);
    QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    q.prepare("INSERT INTO users (id, login, password_hash, created_at) VALUES (?, ?, ?, ?)");
    q.addBindValue(id);
    q.addBindValue(login);
    q.addBindValue(hash);
    q.addBindValue(now);

    if (!q.exec()) {
        return QString();
    }

    return id;
}

QString UserRepository::authenticate(const QString& login, const QString& password)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    QString hash = Database::hashPassword(password);

    q.prepare("SELECT id FROM users WHERE login = ? AND password_hash = ?");
    q.addBindValue(login);
    q.addBindValue(hash);
    q.exec();

    if (q.next()) {
        return q.value(0).toString();
    }

    return QString();
}

QJsonObject UserRepository::getUserById(const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("SELECT id, login, created_at FROM users WHERE id = ?");
    q.addBindValue(userId);
    q.exec();

    QJsonObject obj;
    if (q.next()) {
        obj["id"] = q.value(0).toString();
        obj["login"] = q.value(1).toString();
        obj["created_at"] = q.value(2).toString();
    }

    return obj;
}
