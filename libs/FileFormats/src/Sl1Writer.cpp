#include "FileFormats/Sl1Writer.h"
#include "FileFormats/ZipWriter.h"
#include <QBuffer>

QByteArray Sl1Writer::generateConfig(const SlicerParams& params)
{
    QByteArray config;
    config.append("[Parameters]\n");
    config.append(QString("layerHeight=%1\n").arg(params.layerHeightMicrons / 1000.0, 0, 'f', 3).toUtf8());
    config.append(QString("exposureTime=%1\n").arg(params.exposureTimeMs / 1000.0, 0, 'f', 1).toUtf8());
    config.append(QString("bottomLayers=%1\n").arg(params.bottomLayers).toUtf8());
    config.append(QString("bottomExposure=%1\n").arg(params.bottomExposureMs / 1000.0, 0, 'f', 1).toUtf8());
    return config;
}

bool Sl1Writer::write(
    const QVector<Layer>& layers,
    const QVector<QImage>& images,
    const SlicerParams& params,
    const QString& outputPath)
{
    if (layers.size() != images.size()) {
        return false;
    }

    ZipWriter zip;

    // Добавляем config.ini
    zip.addFile("config.ini", generateConfig(params));

    // Добавляем слои как PNG
    for (int i = 0; i < images.size(); ++i) {
        QString name = QString("layer_%1.png")
            .arg(i + 1, 5, 10, QChar('0')); // layer_00001.png

        QByteArray pngData;
        QBuffer buffer(&pngData);
        buffer.open(QIODevice::WriteOnly);
        images[i].save(&buffer, "PNG");
        buffer.close();

        zip.addFile(name, pngData);
    }

    return zip.writeToFile(outputPath);
}
