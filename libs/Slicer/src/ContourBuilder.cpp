#include "Slicer/SliceEngine.h"
#include <QMap>
#include <cmath>

// Сшивает отрезки в замкнутые контуры
QVector<Contour> SliceEngine::buildContours(const QVector<QPair<QPointF, QPointF>>& segments)
{
    QVector<Contour> contours;

    if (segments.isEmpty()) {
        return contours;
    }

    // Копия отрезков, которые будем вынимать по мере построения контуров
    QVector<QPair<QPointF, QPointF>> remaining = segments;

    const double eps = 0.0001; // эпсилон для сравнения точек

    while (!remaining.isEmpty()) {
        Contour contour;

        // Начинаем новый контур с первого доступного отрезка
        QPair<QPointF, QPointF> seg = remaining.takeLast();
        contour.append(seg.first);
        QPointF target = seg.second;

        bool closed = false;

        while (!closed && !remaining.isEmpty()) {
            bool found = false;

            for (int i = 0; i < remaining.size(); ++i) {
                const auto& s = remaining[i];

                // Проверяем, совпадает ли target с началом или концом отрезка
                double d1 = std::hypot(target.x() - s.first.x(), target.y() - s.first.y());
                double d2 = std::hypot(target.x() - s.second.x(), target.y() - s.second.y());

                if (d1 < eps) {
                    contour.append(s.first);
                    target = s.second;
                    remaining.removeAt(i);
                    found = true;
                    break;
                } else if (d2 < eps) {
                    contour.append(s.second);
                    target = s.first;
                    remaining.removeAt(i);
                    found = true;
                    break;
                }
            }

            if (!found) {
                // Не смогли продолжить — обрываем контур
                break;
            }

            // Проверяем, замкнулся ли контур
            double distToStart = std::hypot(
                target.x() - contour.first().x(),
                target.y() - contour.first().y()
            );

            if (distToStart < eps) {
                closed = true;
            }
        }

        if (contour.size() >= 3) {
            contours.append(contour);
        }
    }

    return contours;
}
