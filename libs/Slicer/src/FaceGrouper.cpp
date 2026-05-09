#include "Slicer/SliceEngine.h"
#include <QtMath>

// Группирует индексы граней по слоям, которые они пересекают
QVector<QVector<int>> SliceEngine::groupFacesByLayers(
    const Mesh& mesh,
    float layerHeightMm,
    float minZ,
    float maxZ)
{
    int totalLayers = static_cast<int>(qCeil((maxZ - minZ) / layerHeightMm));
    if (totalLayers <= 0) totalLayers = 1;

    QVector<QVector<int>> buckets(totalLayers);

    for (int fi = 0; fi < mesh.triangles.size(); ++fi) {
        const Triangle& tri = mesh.triangles[fi];
        const QVector3D& v1 = mesh.vertices[tri.v1];
        const QVector3D& v2 = mesh.vertices[tri.v2];
        const QVector3D& v3 = mesh.vertices[tri.v3];

        // Z-диапазон грани
        float triMinZ = qMin(qMin(v1.z(), v2.z()), v3.z());
        float triMaxZ = qMax(qMax(v1.z(), v2.z()), v3.z());

        // Какие слои пересекает эта грань
        int firstLayer = static_cast<int>(qFloor((triMinZ - minZ) / layerHeightMm));
        int lastLayer  = static_cast<int>(qCeil((triMaxZ - minZ) / layerHeightMm));

        if (firstLayer < 0) firstLayer = 0;
        if (lastLayer >= totalLayers) lastLayer = totalLayers - 1;

        for (int layer = firstLayer; layer <= lastLayer && layer < totalLayers; ++layer) {
            buckets[layer].append(fi);
        }
    }

    return buckets;
}
