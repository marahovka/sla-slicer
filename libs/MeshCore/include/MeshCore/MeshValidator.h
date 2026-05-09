#pragma once

#include "Mesh.h"
#include <QString>

// Результат валидации
struct ValidationResult {
    bool isValid = false;
    QString errorMessage;
};

// Проверка целостности сетки
class MeshValidator {
public:
    // Проверить, что сетка замкнута (manifold) и нет вырожденных треугольников
    static ValidationResult validate(const Mesh& mesh);
};
