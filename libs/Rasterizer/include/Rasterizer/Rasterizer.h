#pragma once

#include <Slicer/Layer.h>
#include <QImage>
#include <QVector>

// Превращает контуры слоя в чёрно-белое растровое изображение
class Rasterizer {
public:
    // Растеризовать один слой
    // width, height — разрешение выходного изображения в пикселях
    // pixelSizeMm — размер пикселя в миллиметрах
    // Возвращает QImage формата QImage::Format_Mono (чёрно-белый, 1 бит на пиксель)
    static QImage rasterizeLayer(
        const Layer& layer,
        int width,
        int height,
        double pixelSizeMm
    );

    // Растеризовать все слои. Возвращает массив изображений.
    static QVector<QImage> rasterizeAll(
        const QVector<Layer>& layers,
        int width,
        int height,
        double pixelSizeMm
    );
};
