#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>

class ResinRepository {
public:
    static QString addResin(const QString& userId, const QString& name,
                            int exposureTimeMs, int bottomExposureMs, int bottomLayers);

    static QJsonArray getResinsByUser(const QString& userId);

    static bool deleteResin(const QString& resinId, const QString& userId);
};
