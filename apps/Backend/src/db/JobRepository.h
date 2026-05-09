#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>

class JobRepository {
public:
    // Создать задание. Возвращает id или пустую строку.
    static QString createJob(
        const QString& userId,
        const QString& modelId,
        const QJsonObject& params
    );

    // Обновить статус задания
    static bool updateStatus(const QString& jobId, const QString& status,
                             const QString& outputPath = QString(),
                             const QString& errorMsg = QString());

    // Получить задание по id (только если принадлежит пользователю)
    static QJsonObject getJobById(const QString& jobId, const QString& userId);

    // Список заданий пользователя
    static QJsonArray getJobsByUser(const QString& userId, const QString& statusFilter = QString());

    // Удалить задание
    static bool deleteJob(const QString& jobId, const QString& userId);

    // Взять следующее задание из очереди (для воркера)
    static QJsonObject takeNextQueuedJob();
};
