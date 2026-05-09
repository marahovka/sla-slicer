#pragma once

#include <QVector>
#include <QPair>
#include <QPointF>

// Один замкнутый контур на слое — это полигон (набор точек)
using Contour = QVector<QPointF>;

// Слой после слайсинга: набор замкнутых контуров
// Первый контур — внешний, остальные — дырки (если есть)
struct Layer {
    int zMicrons = 0;               // Высота слоя в микронах
    QVector<Contour> contours;       // Контуры этого слоя

    bool isEmpty() const { return contours.isEmpty(); }
};
