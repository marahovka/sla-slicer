#include "Slicer/SliceEngine.h"
#include <QtMath>
#include <QPair>

SliceEngine::SliceEngine(QObject* parent)
    : QObject(parent)
{
}

QVector<Layer> SliceEngine::slice(const Mesh& mesh, const SlicerParams& params)
{
    QVector<Layer> layers;

    if (mesh.isEmpty()) {
        return layers;
    }

    // Высота слоя в миллиметрах
    float layerHeightMm = params.layerHeightMicrons / 1000.0f;

    // Z-диапазон модели
    float minZ = mesh.minBox.z();
    float maxZ = mesh.maxBox.z();

    // Количество слоёв
    int totalLayers = static_cast<int>(qCeil((maxZ - minZ) / layerHeightMm));
    if (totalLayers <= 0) totalLayers = 1;

    // Группируем грани по слоям
    QVector<QVector<int>> buckets = groupFacesByLayers(mesh, layerHeightMm, minZ, maxZ);

    // Режем каждый слой
    for (int layerIdx = 0; layerIdx < totalLayers; ++layerIdx) {
        float z = minZ + layerIdx * layerHeightMm + layerHeightMm * 0.5f; // середина слоя

        QVector<QPair<QPointF, QPointF>> segments;

        // Пересекаем все грани, попавшие в этот слой
        for (int fi : buckets[layerIdx]) {
            QPointF a, b;
            if (intersectFacePlane(mesh, fi, z, a, b)) {
                segments.append(qMakePair(a, b));
            }
        }

        // Сшиваем отрезки в контуры
        QVector<Contour> contours = buildContours(segments);

        Layer layer;
        layer.zMicrons = static_cast<int>(z * 1000.0f);
        layer.contours = contours;
        layers.append(layer);

        // Сигнал прогресса каждые 10 слоёв или на последнем
        if (layerIdx % 10 == 0 || layerIdx == totalLayers - 1) {
            emit progressChanged(layerIdx + 1, totalLayers);
        }
    }

    return layers;
}
