cmake_minimum_required(VERSION 3.16)
project(SlaSlicer VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Указываем путь к Qt
set(CMAKE_PREFIX_PATH "C:/Qt/Qt5.12.12/5.12.12/mingw73_64" ${CMAKE_PREFIX_PATH})

# Ищем Qt5
find_package(Qt5 REQUIRED COMPONENTS Core Gui Sql Network WebSockets Concurrent)

add_subdirectory(libs/MeshCore)
add_subdirectory(libs/Orientation)
add_subdirectory(libs/Slicer)
add_subdirectory(libs/Rasterizer)
add_subdirectory(libs/FileFormats)
add_subdirectory(apps/Backend)

message(STATUS "SlaSlicer project configured. Kit: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")