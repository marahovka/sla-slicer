#pragma once

#include <QString>
#include <QByteArray>
#include <QVector>
#include <QFile>
#include <cstdint>

// Запись одного файла в ZIP-архив
struct ZipEntry {
    QString name;           // имя файла внутри архива (например "layer_0001.png")
    QByteArray data;        // содержимое файла
};

// Минимальный ZIP-писатель (только метод Store, без сжатия)
// Поддерживает формат, достаточный для SL1
class ZipWriter {
public:
    ZipWriter() = default;

    // Добавить файл в архив
    void addFile(const QString& name, const QByteArray& data);

    // Записать готовый ZIP-архив на диск
    bool writeToFile(const QString& filePath);

private:
    QVector<ZipEntry> m_entries;

    // Запись little-endian чисел
    static void writeUint16(QByteArray& out, uint16_t val);
    static void writeUint32(QByteArray& out, uint32_t val);

    // CRC-32 (стандартный полином)
    static uint32_t crc32(const QByteArray& data);
};
