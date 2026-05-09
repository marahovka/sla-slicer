#include "MeshCore/Mesh.h"
#include "MeshCore/StlParser.h"
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QVector3D>

// Читает ASCII STL. Вызывается только из StlParser.cpp
StlResult readAsciiStl(const QString& filePath)
{
    StlResult result;
    Mesh& mesh = result.mesh;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        result.success = false;
        result.errorMessage = "Cannot open ASCII STL file";
        return result;
    }

    QTextStream stream(&file);
    QStringList lines;
    while (!stream.atEnd()) {
        lines.append(stream.readLine().trimmed());
    }
    file.close();

    // QMap: вершина (x,y,z) → индекс в mesh.vertices
    QMap<QString, uint32_t> vertexMap;

    auto getVertexIndex = [&](const QVector3D& v) -> uint32_t {
        // Ключ — строка с достаточной точностью (4 знака)
        QString key = QString("%1|%2|%3")
            .arg(v.x(), 0, 'f', 4)
            .arg(v.y(), 0, 'f', 4)
            .arg(v.z(), 0, 'f', 4);

        if (vertexMap.contains(key)) {
            return vertexMap[key];
        }

        uint32_t idx = static_cast<uint32_t>(mesh.vertices.size());
        mesh.vertices.append(v);
        vertexMap[key] = idx;
        return idx;
    };

    QVector3D normal;
    QVector<QVector3D> faceVertices;
    bool inFacet = false;
    bool inOuterLoop = false;
    int triangleCount = 0;

    for (const QString& rawLine : lines) {
        QString line = rawLine.simplified().toLower();

        if (line.startsWith("facet normal")) {
            inFacet = true;
            faceVertices.clear();

            // Парсим нормаль: "facet normal nx ny nz"
            QStringList parts = rawLine.simplified().split(' ', QString::SkipEmptyParts);
            if (parts.size() >= 5) {
                normal = QVector3D(
                    parts[2].toFloat(),
                    parts[3].toFloat(),
                    parts[4].toFloat()
                );
            } else {
                normal = QVector3D(0, 1, 0);
            }

        } else if (line.startsWith("outer loop")) {
            inOuterLoop = true;

        } else if (line.startsWith("vertex") && inOuterLoop) {
            QStringList parts = rawLine.simplified().split(' ', QString::SkipEmptyParts);
            if (parts.size() >= 4) {
                QVector3D v(
                    parts[1].toFloat(),
                    parts[2].toFloat(),
                    parts[3].toFloat()
                );
                faceVertices.append(v);
            }

        } else if (line.startsWith("endloop")) {
            inOuterLoop = false;

        } else if (line.startsWith("endfacet") && inFacet) {
            inFacet = false;

            if (faceVertices.size() == 3) {
                Triangle tri;
                tri.normal = normal;
                tri.v1 = getVertexIndex(faceVertices[0]);
                tri.v2 = getVertexIndex(faceVertices[1]);
                tri.v3 = getVertexIndex(faceVertices[2]);
                mesh.triangles.append(tri);
                ++triangleCount;
            }
        }
    }

    result.triangleCount = triangleCount;
    if (triangleCount == 0) {
        result.success = false;
        result.errorMessage = "No triangles found in ASCII STL";
    } else {
        result.success = true;
    }

    return result;
}
