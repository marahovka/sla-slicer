add_library(FileFormats STATIC
    src/Sl1Writer.cpp
    src/ZipWriter.cpp
)

target_include_directories(FileFormats PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(FileFormats PUBLIC
    Rasterizer
    Slicer
    MeshCore
    Qt5::Core
    Qt5::Gui
)

target_compile_features(FileFormats PUBLIC cxx_std_17)