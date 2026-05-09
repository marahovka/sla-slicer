#include "JobRepository.h"
#include "Database.h"
#include <QSqlQuery>
#include <QDateTime>
#include <QJsonDocument>

QString JobRepository::createJob(
    const QString& userId,
    const QString& modelId,
    const QJsonObject& params)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    QString id = Database::generateId();
    QString paramsJson = QString(QJsonDocument(params).toJson(QJsonDocument::Compact));
    QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    q.prepare(
        "INSERT INTO jobs (id, user_id, model_id, params_json, status, created_at) "
        "VALUES (?, ?, ?, ?, 'queued', ?)"
    );
    q.addBindValue(id);
    q.addBindValue(userId);
    q.addBindValue(modelId);
    q.addBindValue(paramsJson);
    q.addBindValue(now);

    if (!q.exec()) {
        return QString();
    }

    return id;
}

bool JobRepository::updateStatus(const QString& jobId, const QString& status,
                                  const QString& outputPath, const QString& errorMsg)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    QString now = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);

    if (status == "completed" || status == "failed") {
        q.prepare("UPDATE jobs SET status = ?, output_path = ?, error_msg = ?, finished_at = ? WHERE id = ?");
        q.addBindValue(status);
        q.addBindValue(outputPath.isEmpty() ? QVariant() : outputPath);
        q.addBindValue(errorMsg.isEmpty() ? QVariant() : errorMsg);
        q.addBindValue(now);
        q.addBindValue(jobId);
    } else {
        q.prepare("UPDATE jobs SET status = ? WHERE id = ?");
        q.addBindValue(status);
        q.addBindValue(jobId);
    }

    return q.exec() && q.numRowsAffected() > 0;
}

QJsonObject JobRepository::getJobById(const QString& jobId, const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("SELECT id, user_id, model_id, params_json, status, output_path, "
              "error_msg, created_at, finished_at FROM jobs WHERE id = ? AND user_id = ?");
    q.addBindValue(jobId);
    q.addBindValue(userId);
    q.exec();

    QJsonObject obj;
    if (q.next()) {
        obj["job_id"] = q.value(0).toString();
        obj["user_id"] = q.value(1).toString();
        obj["model_id"] = q.value(2).toString();
        obj["params"] = QJsonDocument::fromJson(q.value(3).toString().toUtf8()).object();
        obj["status"] = q.value(4).toString();
        obj["output_ready"] = (q.value(4).toString() == "completed");
        if (!q.value(5).isNull()) obj["output_path"] = q.value(5).toString();
        if (!q.value(6).isNull()) obj["error_msg"] = q.value(6).toString();
        obj["created_at"] = q.value(7).toString();
        if (!q.value(8).isNull()) obj["finished_at"] = q.value(8).toString();
    }

    return obj;
}

QJsonArray JobRepository::getJobsByUser(const QString& userId, const QString& statusFilter)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    QString sql = "SELECT id, model_id, params_json, status, output_path, "
                  "created_at, finished_at FROM jobs WHERE user_id = ?";
    if (!statusFilter.isEmpty()) {
        sql += " AND status = ?";
    }
    sql += " ORDER BY created_at DESC";

    q.prepare(sql);
    q.addBindValue(userId);
    if (!statusFilter.isEmpty()) {
        q.addBindValue(statusFilter);
    }
    q.exec();

    QJsonArray arr;
    while (q.next()) {
        QJsonObject obj;
        obj["job_id"] = q.value(0).toString();
        obj["model_id"] = q.value(1).toString();
        obj["status"] = q.value(3).toString();
        obj["output_ready"] = (q.value(3).toString() == "completed");
        obj["created_at"] = q.value(5).toString();
        if (!q.value(6).isNull()) obj["finished_at"] = q.value(6).toString();
        arr.append(obj);
    }

    return arr;
}

bool JobRepository::deleteJob(const QString& jobId, const QString& userId)
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("DELETE FROM jobs WHERE id = ? AND user_id = ?");
    q.addBindValue(jobId);
    q.addBindValue(userId);

    return q.exec() && q.numRowsAffected() > 0;
}

QJsonObject JobRepository::takeNextQueuedJob()
{
    QSqlDatabase& db = Database::instance().db();
    QSqlQuery q(db);

    q.prepare("SELECT id, user_id, model_id, params_json FROM jobs WHERE status = 'queued' ORDER BY created_at ASC LIMIT 1");
    q.exec();

    QJsonObject obj;
    if (q.next()) {
        QString jobId = q.value(0).toString();
        // Сразу переводим в processing
        updateStatus(jobId, "processing");
        obj["job_id"] = jobId;
        obj["user_id"] = q.value(1).toString();
        obj["model_id"] = q.value(2).toString();
        obj["params"] = QJsonDocument::fromJson(q.value(3).toString().toUtf8()).object();
    }

    return obj;
}
