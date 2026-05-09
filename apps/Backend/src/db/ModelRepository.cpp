#include "ModelRepository.h"
#include "Database.h"
#include <QSqlQuery>
#include <QDateTime>

QString ModelRepository::addModel(
    const QString& userId,
    const QString& originalName,
    const QString& filePath,
    int triangleCount,
    double dimX, double dimY, double dimZ,
    int fileSizeBytes)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    QString id = Database::generateId();
    QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    q.prepare(
        "INSERT INTO models (id, user_id, original_name, file_path, triangle_count, "
        "dim_x_mm, dim_y_mm, dim_z_mm, file_size_bytes, status, uploaded_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, 'uploaded', ?)"
    );
    q.addBindValue(id);
    q.addBindValue(userId);
    q.addBindValue(originalName);
    q.addBindValue(filePath);
    q.addBindValue(triangleCount);
    q.addBindValue(dimX);
    q.addBindValue(dimY);
    q.addBindValue(dimZ);
    q.addBindValue(fileSizeBytes);
    q.addBindValue(now);

    if (!q.exec()) {
        return QString();
    }

    return id;
}

QJsonObject ModelRepository::getModelById(const QString& modelId, const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("SELECT id, user_id, original_name, file_path, triangle_count, "
              "dim_x_mm, dim_y_mm, dim_z_mm, file_size_bytes, status, uploaded_at "
              "FROM models WHERE id = ? AND user_id = ?");
    q.addBindValue(modelId);
    q.addBindValue(userId);
    q.exec();

    QJsonObject obj;
    if (q.next()) {
        obj["model_id"] = q.value(0).toString();
        obj["user_id"] = q.value(1).toString();
        obj["name"] = q.value(2).toString();
        obj["file_path"] = q.value(3).toString();
        obj["triangle_count"] = q.value(4).toInt();
        obj["dimensions_mm"] = QJsonObject{
            {"x", q.value(5).toDouble()},
            {"y", q.value(6).toDouble()},
            {"z", q.value(7).toDouble()}
        };
        obj["file_size_bytes"] = q.value(8).toInt();
        obj["status"] = q.value(9).toString();
        obj["uploaded_at"] = q.value(10).toString();
    }

    return obj;
}

QJsonArray ModelRepository::getModelsByUser(const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("SELECT id, original_name, triangle_count, dim_x_mm, dim_y_mm, dim_z_mm, "
              "status, uploaded_at FROM models WHERE user_id = ? ORDER BY uploaded_at DESC");
    q.addBindValue(userId);
    q.exec();

    QJsonArray arr;
    while (q.next()) {
        QJsonObject obj;
        obj["model_id"] = q.value(0).toString();
        obj["name"] = q.value(1).toString();
        obj["triangle_count"] = q.value(2).toInt();
        obj["dimensions_mm"] = QJsonObject{
            {"x", q.value(3).toDouble()},
            {"y", q.value(4).toDouble()},
            {"z", q.value(5).toDouble()}
        };
        obj["status"] = q.value(6).toString();
        obj["uploaded_at"] = q.value(7).toString();
        arr.append(obj);
    }

    return arr;
}

bool ModelRepository::deleteModel(const QString& modelId, const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("DELETE FROM models WHERE id = ? AND user_id = ?");
    q.addBindValue(modelId);
    q.addBindValue(userId);

    return q.exec() && q.numRowsAffected() > 0;
}

bool ModelRepository::hasActiveJobs(const QString& modelId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("SELECT COUNT(*) FROM jobs WHERE model_id = ? AND status IN ('queued', 'processing')");
    q.addBindValue(modelId);
    q.exec();

    if (q.next()) {
        return q.value(0).toInt() > 0;
    }

    return false;
}
