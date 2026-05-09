#pragma once

#include <QString>
#include <QJsonObject>
#include <QJsonArray>

class PrinterRepository {
public:
    static QString addPrinter(const QString& userId, const QString& name,
                              int resolutionX, int resolutionY, int pixelSizeMicrons);

    static QJsonArray getPrintersByUser(const QString& userId);

    static bool deletePrinter(const QString& printerId, const QString& userId);
};
