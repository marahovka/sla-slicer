#pragma once

#include "Mesh.h"
#include <QString>

// Результат парсинга
struct StlResult {
    Mesh mesh;
    bool success = false;
    QString errorMessage;

    // Число обнаруженных треугольников (до валидации)
    int triangleCount = 0;
};

// Парсер STL (поддерживает ASCII и Binary)
class StlParser {
public:
    // Загрузить STL из файла. Возвращает результат с мешем или ошибкой.
    static StlResult parse(const QString& filePath);
};
