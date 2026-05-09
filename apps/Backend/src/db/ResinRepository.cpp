#include "ResinRepository.h"
#include "Database.h"
#include <QSqlQuery>

QString ResinRepository::addResin(const QString& userId, const QString& name,
                                   int exposureTimeMs, int bottomExposureMs, int bottomLayers)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    QString id = Database::generateId();

    q.prepare("INSERT INTO resins (id, user_id, name, exposure_time_ms, bottom_exposure_ms, bottom_layers) "
              "VALUES (?, ?, ?, ?, ?, ?)");
    q.addBindValue(id);
    q.addBindValue(userId);
    q.addBindValue(name);
    q.addBindValue(exposureTimeMs);
    q.addBindValue(bottomExposureMs);
    q.addBindValue(bottomLayers);

    if (!q.exec()) return QString();
    return id;
}

QJsonArray ResinRepository::getResinsByUser(const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("SELECT id, name, exposure_time_ms, bottom_exposure_ms, bottom_layers FROM resins WHERE user_id = ? ORDER BY name");
    q.addBindValue(userId);
    q.exec();

    QJsonArray arr;
    while (q.next()) {
        QJsonObject obj;
        obj["id"] = q.value(0).toString();
        obj["name"] = q.value(1).toString();
        obj["exposure_time_ms"] = q.value(2).toInt();
        obj["bottom_exposure_ms"] = q.value(3).toInt();
        obj["bottom_layers"] = q.value(4).toInt();
        arr.append(obj);
    }
    return arr;
}

bool ResinRepository::deleteResin(const QString& resinId, const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("DELETE FROM resins WHERE id = ? AND user_id = ?");
    q.addBindValue(resinId);
    q.addBindValue(userId);

    return q.exec() && q.numRowsAffected() > 0;
}
