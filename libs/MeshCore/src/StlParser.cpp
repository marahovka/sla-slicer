#include "MeshCore/StlParser.h"
#include <QFile>
#include <QFileInfo>
#include <QDataStream>
#include <QTextStream>

// Внутренние функции (не видны снаружи)
namespace {

bool isAsciiStl(const QString& filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
        return false;

    // Читаем первые 80 байт или до конца файла
    QByteArray header = file.read(80);
    file.close();

    // Если начинается с "solid" — ASCII
    return header.trimmed().startsWith("solid");
}

} // namespace

StlResult StlParser::parse(const QString& filePath)
{
    StlResult result;

    // Проверка существования файла
    QFileInfo fi(filePath);
    if (!fi.exists()) {
        result.success = false;
        result.errorMessage = QString("File not found: %1").arg(filePath);
        return result;
    }

    // Определяем тип и парсим
    // Сами функции AsciiStlReader::read и BinaryStlReader::read
    // объявлены в соответствующих .cpp файлах
    // (подключим ниже вручную, а пока — forward declaration)

    if (isAsciiStl(filePath)) {
        // Вызов из AsciiStlReader.cpp
        extern StlResult readAsciiStl(const QString& path);
        result = readAsciiStl(filePath);
    } else {
        // Вызов из BinaryStlReader.cpp
        extern StlResult readBinaryStl(const QString& path);
        result = readBinaryStl(filePath);
    }

    // Если загрузили успешно — вычислим габариты
    if (result.success && !result.mesh.isEmpty()) {
        result.mesh.computeBoundingBox();
    }

    return result;
}
