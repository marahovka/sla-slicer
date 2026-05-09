#include "MeshCore/Mesh.h"

void Mesh::computeBoundingBox()
{
    if (vertices.isEmpty()) {
        minBox = QVector3D(0, 0, 0);
        maxBox = QVector3D(0, 0, 0);
        return;
    }

    minBox = vertices[0];
    maxBox = vertices[0];

    for (const auto& v : vertices) {
        minBox.setX(qMin(minBox.x(), v.x()));
        minBox.setY(qMin(minBox.y(), v.y()));
        minBox.setZ(qMin(minBox.z(), v.z()));

        maxBox.setX(qMax(maxBox.x(), v.x()));
        maxBox.setY(qMax(maxBox.y(), v.y()));
        maxBox.setZ(qMax(maxBox.z(), v.z()));
    }
}
