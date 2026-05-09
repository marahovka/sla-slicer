set(CMAKE_AUTOMOC ON)

add_library(Slicer STATIC
    src/FaceGrouper.cpp
    src/PlaneIntersector.cpp
    src/ContourBuilder.cpp
    src/SliceEngine.cpp
    include/Slicer/SliceEngine.h
)

target_include_directories(Slicer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(Slicer PUBLIC
    MeshCore
    Qt5::Core
    Qt5::Gui
)

target_compile_features(Slicer PUBLIC cxx_std_17)