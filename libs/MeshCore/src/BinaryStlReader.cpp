#include "MeshCore/Mesh.h"
#include "MeshCore/StlParser.h"
#include <QFile>
#include <QDataStream>
#include <QMap>
#include <QVector3D>

// Читает бинарный STL. Вызывается только из StlParser.cpp
StlResult readBinaryStl(const QString& filePath)
{
    StlResult result;
    Mesh& mesh = result.mesh;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        result.success = false;
        result.errorMessage = "Cannot open binary STL file";
        return result;
    }

    QDataStream stream(&file);
    stream.setByteOrder(QDataStream::LittleEndian);
    stream.setFloatingPointPrecision(QDataStream::SinglePrecision);

    // Пропускаем 80-байтовый заголовок
    file.seek(80);

    // Читаем количество треугольников (uint32)
    quint32 triangleCount = 0;
    stream >> triangleCount;

    if (triangleCount == 0) {
        result.success = false;
        result.errorMessage = "No triangles in binary STL";
        file.close();
        return result;
    }

    result.triangleCount = static_cast<int>(triangleCount);

    // Резервируем память
    mesh.triangles.reserve(triangleCount);
    mesh.vertices.reserve(triangleCount * 3); // грубая оценка

    QMap<QString, uint32_t> vertexMap;

    auto getVertexIndex = [&](const QVector3D& v) -> uint32_t {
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

    for (quint32 i = 0; i < triangleCount; ++i) {
        // Читаем нормаль (12 байт)
        float nx, ny, nz;
        stream >> nx >> ny >> nz;

        // Читаем вершины (36 байт)
        float v1x, v1y, v1z;
        float v2x, v2y, v2z;
        float v3x, v3y, v3z;

        stream >> v1x >> v1y >> v1z;
        stream >> v2x >> v2y >> v2z;
        stream >> v3x >> v3y >> v3z;

        // Пропускаем атрибут (2 байта)
        quint16 attrib;
        stream >> attrib;

        Triangle tri;
        tri.normal = QVector3D(nx, ny, nz);
        tri.v1 = getVertexIndex(QVector3D(v1x, v1y, v1z));
        tri.v2 = getVertexIndex(QVector3D(v2x, v2y, v2z));
        tri.v3 = getVertexIndex(QVector3D(v3x, v3y, v3z));

        mesh.triangles.append(tri);
    }

    file.close();

    result.success = true;
    return result;
}
