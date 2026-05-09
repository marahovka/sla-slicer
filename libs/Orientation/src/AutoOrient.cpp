#include "Orientation/AutoOrient.h"
#include <QtMath>
#include <QVector3D>
#include <algorithm>

OrientationResult AutoOrient::findBestOrientation(const Mesh& mesh)
{
    OrientationResult result;
    result.success = false;
    result.bestScore = 1e9f;

    if (mesh.isEmpty()) {
        result.errorMessage = "Mesh is empty";
        return result;
    }

    // Набор углов-кандидатов для поворота вокруг X и Y
    // (поворот вокруг Z не меняет площадь проекции на плоскость XY)
    QVector<float> angles = {0.0f, 90.0f, 180.0f, 270.0f};

    QMatrix4x4 bestRotation;
    float bestScore = 1e9f;

    for (float ax : angles) {
        for (float ay : angles) {
            // Строим матрицу поворота: сначала вокруг X, потом вокруг Y
            QMatrix4x4 rot;
            rot.setToIdentity();
            rot.rotate(ax, QVector3D(1, 0, 0));
            rot.rotate(ay, QVector3D(0, 1, 0));

            // Находим min/max Z после поворота (это высота первого и последнего слоя)
            float minZ = 1e9f;
            float maxZ = -1e9f;

            // И площадь проекции на XY (для первого слоя = minZ)
            float minX = 1e9f, maxX = -1e9f;
            float minY = 1e9f, maxY = -1e9f;

            for (const QVector3D& v : mesh.vertices) {
                QVector3D rv = rot * v;

                minZ = qMin(minZ, rv.z());
                maxZ = qMax(maxZ, rv.z());

                minX = qMin(minX, rv.x());
                maxX = qMax(maxX, rv.x());
                minY = qMin(minY, rv.y());
                maxY = qMax(maxY, rv.y());
            }

            // Площадь проекции первого слоя (прямоугольник, охватывающий модель)
            float area = (maxX - minX) * (maxY - minY);

            if (area < bestScore) {
                bestScore = area;
                bestRotation = rot;
            }
        }
    }

    result.rotation = bestRotation;
    result.bestScore = bestScore;
    result.success = true;
    return result;
}
