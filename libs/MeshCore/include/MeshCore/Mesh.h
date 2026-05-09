#pragma once

#include <QVector>
#include <QVector3D>
#include <cstdint>

// Треугольник: три индекса вершин + нормаль
struct Triangle {
    uint32_t v1, v2, v3;   // индексы в массиве вершин
    QVector3D normal;
};

// Структура сетки — центральный тип данных для всего движка
struct Mesh {
    QVector<QVector3D> vertices;
    QVector<Triangle> triangles;

    // Габариты (вычисляются один раз после загрузки)
    QVector3D minBox;
    QVector3D maxBox;

    // Проверка: загружена ли сетка
    bool isEmpty() const { return vertices.isEmpty() || triangles.isEmpty(); }

    // Количество треугольников
    int triangleCount() const { return triangles.size(); }

    // Вычислить габариты по вершинам (вызвать после загрузки)
    void computeBoundingBox();
};
