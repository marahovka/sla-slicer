#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>

class ModelRepository {
public:
    // Добавить запись о модели. Возвращает id или пустую строку при ошибке.
    static QString addModel(
        const QString& userId,
        const QString& originalName,
        const QString& filePath,
        int triangleCount,
        double dimX, double dimY, double dimZ,
        int fileSizeBytes
    );

    // Получить модель по id (только если принадлежит пользователю)
    static QJsonObject getModelById(const QString& modelId, const QString& userId);

    // Список моделей пользователя
    static QJsonArray getModelsByUser(const QString& userId);

    // Удалить модель (только если нет активных заданий)
    static bool deleteModel(const QString& modelId, const QString& userId);

    // Проверить, есть ли активные задания для модели
    static bool hasActiveJobs(const QString& modelId);
};
