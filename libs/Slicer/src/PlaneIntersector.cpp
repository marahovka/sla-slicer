#include "Slicer/SliceEngine.h"
#include <QtMath>

// Пересекает одну грань горизонтальной плоскостью на высоте Z
// Возвращает отрезок пересечения в (a, b)
bool SliceEngine::intersectFacePlane(
    const Mesh& mesh,
    int faceIndex,
    float z,
    QPointF& a,
    QPointF& b)
{
    const Triangle& tri = mesh.triangles[faceIndex];
    const QVector3D& v1 = mesh.vertices[tri.v1];
    const QVector3D& v2 = mesh.vertices[tri.v2];
    const QVector3D& v3 = mesh.vertices[tri.v3];

    // Находим, какие вершины выше/ниже плоскости
    bool above1 = v1.z() > z;
    bool above2 = v2.z() > z;
    bool above3 = v3.z() > z;

    // Если все вершины с одной стороны — пересечения нет
    if ((above1 && above2 && above3) || (!above1 && !above2 && !above3)) {
        return false;
    }

    // Функция интерполяции точки на ребре
    auto interpolate = [z](const QVector3D& low, const QVector3D& high) -> QPointF {
        float t = (z - low.z()) / (high.z() - low.z());
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
        float x = low.x() + t * (high.x() - low.x());
        float y = low.y() + t * (high.y() - low.y());
        return QPointF(static_cast<double>(x), static_cast<double>(y));
    };

    QPointF points[2];
    int count = 0;

    // Проверяем каждое ребро
    auto checkEdge = [&](const QVector3D& va, const QVector3D& vb, bool aAbove, bool bAbove) {
        if (count >= 2) return;
        if (aAbove != bAbove) {
            // Вершины по разные стороны плоскости
            if (va.z() < vb.z()) {
                points[count++] = interpolate(va, vb);
            } else {
                points[count++] = interpolate(vb, va);
            }
        }
    };

    checkEdge(v1, v2, above1, above2);
    checkEdge(v2, v3, above2, above3);
    checkEdge(v3, v1, above3, above1);

    // Особый случай: одна вершина лежит ровно на плоскости
    auto onPlane = [z](const QVector3D& v) -> bool {
        return qFabs(v.z() - z) < 0.000001f;
    };

    if (count == 1) {
        // Найти вторую точку среди вершин на плоскости
        if (onPlane(v1) && count < 2) {
            points[count++] = QPointF(static_cast<double>(v1.x()), static_cast<double>(v1.y()));
        }
        if (onPlane(v2) && count < 2) {
            points[count++] = QPointF(static_cast<double>(v2.x()), static_cast<double>(v2.y()));
        }
        if (onPlane(v3) && count < 2) {
            points[count++] = QPointF(static_cast<double>(v3.x()), static_cast<double>(v3.y()));
        }
    }

    if (count >= 2) {
        a = points[0];
        b = points[1];
        return true;
    }

    return false;
}
