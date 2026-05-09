#include "MeshCore/MeshValidator.h"
#include <QMap>
#include <QSet>

ValidationResult MeshValidator::validate(const Mesh& mesh)
{
    ValidationResult result;

    // 1. Пустая сетка
    if (mesh.isEmpty()) {
        result.isValid = false;
        result.errorMessage = "Mesh is empty (no vertices or triangles)";
        return result;
    }

    // 2. Вырожденные треугольники (площадь ~ 0)
    int degenerateCount = 0;
    for (const auto& tri : mesh.triangles) {
        const QVector3D& a = mesh.vertices[tri.v1];
        const QVector3D& b = mesh.vertices[tri.v2];
        const QVector3D& c = mesh.vertices[tri.v3];

        QVector3D ab = b - a;
        QVector3D ac = c - a;
        float area = QVector3D::crossProduct(ab, ac).length() * 0.5f;

        if (area < 0.000001f) {
            ++degenerateCount;
        }
    }

    if (degenerateCount > 0) {
        result.isValid = false;
        result.errorMessage = QString("Mesh has %1 degenerate triangle(s) (zero area)").arg(degenerateCount);
        return result;
    }

    // 3. Проверка замкнутости (каждое ребро должно встречаться ровно 2 раза)
    // Ребро = пара индексов вершин (меньший, больший)
    using Edge = QPair<uint32_t, uint32_t>;

    QMap<Edge, int> edgeCount;

    auto addEdge = [&](uint32_t a, uint32_t b) {
        Edge edge = (a < b) ? Edge(a, b) : Edge(b, a);
        edgeCount[edge]++;
    };

    for (const auto& tri : mesh.triangles) {
        addEdge(tri.v1, tri.v2);
        addEdge(tri.v2, tri.v3);
        addEdge(tri.v3, tri.v1);
    }

    int boundaryEdges = 0;
    for (auto it = edgeCount.constBegin(); it != edgeCount.constEnd(); ++it) {
        if (it.value() != 2) {
            ++boundaryEdges;
        }
    }

    if (boundaryEdges > 0) {
        result.isValid = false;
        result.errorMessage = QString("Mesh is not watertight: %1 boundary edge(s) found").arg(boundaryEdges);
        return result;
    }

    // Всё хорошо
    result.isValid = true;
    return result;
}
