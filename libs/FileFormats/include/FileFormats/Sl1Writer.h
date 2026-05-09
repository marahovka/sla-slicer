#pragma once

#include <Slicer/SlicerParams.h>
#include <Slicer/Layer.h>
#include <QImage>
#include <QString>
#include <QVector>

// Запись результата слайсинга в формат SL1 (Prusa SL1)
class Sl1Writer {
public:
    // Записать SL1-файл
    // layers — слои после слайсинга
    // images — растеризованные изображения слоёв (в том же порядке)
    // params — параметры слайсинга
    // outputPath — путь к выходному .sl1 файлу
    // Возвращает true при успехе
    static bool write(
        const QVector<Layer>& layers,
        const QVector<QImage>& images,
        const SlicerParams& params,
        const QString& outputPath
    );

private:
    // Генерация config.ini
    static QByteArray generateConfig(const SlicerParams& params);
};
