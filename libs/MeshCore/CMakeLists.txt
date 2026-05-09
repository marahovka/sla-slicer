add_library(MeshCore STATIC
    src/Mesh.cpp
    src/StlParser.cpp
    src/AsciiStlReader.cpp
    src/BinaryStlReader.cpp
    src/MeshValidator.cpp
)

target_include_directories(MeshCore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(MeshCore PUBLIC
    Qt5::Core
    Qt5::Gui
)

target_compile_features(MeshCore PUBLIC cxx_std_17)