add_library(Orientation STATIC
    src/AutoOrient.cpp
)

target_include_directories(Orientation PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(Orientation PUBLIC
    MeshCore
    Qt5::Core
    Qt5::Gui
)

target_compile_features(Orientation PUBLIC cxx_std_17)