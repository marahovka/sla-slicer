#include "Rasterizer/Rasterizer.h"
#include <QtMath>
#include <QPainter>
#include <QPainterPath>

QImage Rasterizer::rasterizeLayer(
    const Layer& layer,
    int width,
    int height,
    double pixelSizeMm)
{
    // Создаём чёрное изображение (0 = не светим), 8 бит на пиксель
    QImage image(width, height, QImage::Format_Grayscale8);
    image.fill(0);

    if (layer.isEmpty()) {
        return image;
    }

    double scale = 1.0 / pixelSizeMm;
    double offsetX = width / 2.0;
    double offsetY = height / 2.0;

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setBrush(Qt::white);  // 255 = светим
    painter.setPen(Qt::NoPen);

    for (const Contour& contour : layer.contours) {
        if (contour.size() < 3) continue;

        QPainterPath path;
        QPointF first = contour.first();
        path.moveTo(
            first.x() * scale + offsetX,
            first.y() * scale + offsetY
        );

        for (int i = 1; i < contour.size(); ++i) {
            path.lineTo(
                contour[i].x() * scale + offsetX,
                contour[i].y() * scale + offsetY
            );
        }
        path.closeSubpath();

        painter.drawPath(path);
    }

    painter.end();
    return image;
}

QVector<QImage> Rasterizer::rasterizeAll(
    const QVector<Layer>& layers,
    int width,
    int height,
    double pixelSizeMm)
{
    QVector<QImage> images;
    images.reserve(layers.size());

    for (const Layer& layer : layers) {
        images.append(rasterizeLayer(layer, width, height, pixelSizeMm));
    }

    return images;
}
