#pragma once

#include <QString>
#include <cstdint>

// Все параметры слайсинга, которые передаются от бекенда в движок
struct SlicerParams {
    // Высота слоя в микронах (например 50 = 0.05 мм)
    int layerHeightMicrons = 50;

    // Время засветки обычного слоя в миллисекундах
    int exposureTimeMs = 2500;

    // Количество нижних слоёв (засвечиваются дольше для прилипания к столу)
    int bottomLayers = 6;

    // Время засветки нижних слоёв в миллисекундах
    int bottomExposureMs = 30000;

    // Разрешение выходного PNG по X (ширина LCD-матрицы принтера)
    int outputResolutionX = 1920;

    // Разрешение выходного PNG по Y (высота LCD-матрицы принтера)
    int outputResolutionY = 1080;

    // Размер пикселя в микронах (например 50 мкм для 2K-принтера)
    int pixelSizeMicrons = 50;

    // Применить автоориентацию перед слайсингом
    bool autoOrientation = true;

    // Путь к результирующему SL1-файлу
    QString outputFilePath;
};
