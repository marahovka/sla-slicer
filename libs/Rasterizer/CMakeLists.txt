add_library(Rasterizer STATIC
    src/Rasterizer.cpp
)

target_include_directories(Rasterizer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(Rasterizer PUBLIC
    Slicer
    MeshCore
    Qt5::Core
    Qt5::Gui
)

target_compile_features(Rasterizer PUBLIC cxx_std_17)