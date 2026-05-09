#pragma once

#include "SlicerParams.h"
#include "Layer.h"
#include <MeshCore/Mesh.h>
#include <QObject>
#include <QVector>

// Главный класс движка слайсинга
// Получает меш и параметры, выдаёт набор слоёв
class SliceEngine : public QObject {
    Q_OBJECT
public:
    explicit SliceEngine(QObject* parent = nullptr);

    // Запустить слайсинг. Возвращает список слоёв.
    QVector<Layer> slice(const Mesh& mesh, const SlicerParams& params);

signals:
    // Сигнал прогресса: текущий слой / всего слоёв
    void progressChanged(int currentLayer, int totalLayers);

private:
    // Группировка граней по слоям
    QVector<QVector<int>> groupFacesByLayers(const Mesh& mesh, float layerHeightMm, float minZ, float maxZ);

    // Пересечение одной грани плоскостью
    bool intersectFacePlane(const Mesh& mesh, int faceIndex, float z, QPointF& a, QPointF& b);

    // Сшивка отрезков в замкнутые контуры
    QVector<Contour> buildContours(const QVector<QPair<QPointF, QPointF>>& segments);
};
