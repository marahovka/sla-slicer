#include "PrinterRepository.h"
#include "Database.h"
#include <QSqlQuery>

QString PrinterRepository::addPrinter(const QString& userId, const QString& name,
                                       int resolutionX, int resolutionY, int pixelSizeMicrons)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    QString id = Database::generateId();

    q.prepare("INSERT INTO printers (id, user_id, name, resolution_x, resolution_y, pixel_size_microns) "
              "VALUES (?, ?, ?, ?, ?, ?)");
    q.addBindValue(id);
    q.addBindValue(userId);
    q.addBindValue(name);
    q.addBindValue(resolutionX);
    q.addBindValue(resolutionY);
    q.addBindValue(pixelSizeMicrons);

    if (!q.exec()) return QString();
    return id;
}

QJsonArray PrinterRepository::getPrintersByUser(const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("SELECT id, name, resolution_x, resolution_y, pixel_size_microns FROM printers WHERE user_id = ? ORDER BY name");
    q.addBindValue(userId);
    q.exec();

    QJsonArray arr;
    while (q.next()) {
        QJsonObject obj;
        obj["id"] = q.value(0).toString();
        obj["name"] = q.value(1).toString();
        obj["resolution_x"] = q.value(2).toInt();
        obj["resolution_y"] = q.value(3).toInt();
        obj["pixel_size_microns"] = q.value(4).toInt();
        arr.append(obj);
    }
    return arr;
}

bool PrinterRepository::deletePrinter(const QString& printerId, const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("DELETE FROM printers WHERE id = ? AND user_id = ?");
    q.addBindValue(printerId);
    q.addBindValue(userId);

    return q.exec() && q.numRowsAffected() > 0;
}
