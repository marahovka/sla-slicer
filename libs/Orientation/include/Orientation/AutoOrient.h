#pragma once

#include <MeshCore/Mesh.h>
#include <QMatrix4x4>

// Результат автоориентации
struct OrientationResult {
    QMatrix4x4 rotation;        // Матрица поворота для наилучшей ориентации
    float bestScore;            // Площадь проекции первого слоя (меньше = лучше)
    bool success;
    QString errorMessage;
};

// Автоматический поиск наилучшей ориентации модели
class AutoOrient {
public:
    // Находит ориентацию с минимальной площадью первого слоя
    // Перебирает набор стандартных углов
    static OrientationResult findBestOrientation(const Mesh& mesh);
};
