#pragma once

#include <QString>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QVariantMap>
#include <QDateTime>
#include <QCryptographicHash>
#include <QUuid>

// Абстракция над базой данных
// Реализация — SQLite через Qt5::Sql
class Database {
public:
    static Database& instance();

    bool open(const QString& dbPath);
    void close();

    QSqlDatabase& db();

    // Создание таблиц при первом запуске
    bool createTables();

    // Хеширование пароля
    static QString hashPassword(const QString& password);

    // UUID
    static QString generateId();

private:
    Database() = default;
    QSqlDatabase m_db;
};
