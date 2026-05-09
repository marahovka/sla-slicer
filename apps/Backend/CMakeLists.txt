add_executable(Backend
    src/main.cpp
    src/db/Database.cpp
    src/db/UserRepository.cpp
    src/db/ModelRepository.cpp
    src/db/JobRepository.cpp
    src/db/PrinterRepository.cpp
    src/db/ResinRepository.cpp
)

target_include_directories(Backend PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(Backend PRIVATE
    MeshCore
    Orientation
    Slicer
    Rasterizer
    FileFormats
    Qt5::Core
    Qt5::Gui
    Qt5::Sql
    Qt5::Network
    Qt5::WebSockets
    Qt5::Concurrent
)

target_compile_features(Backend PRIVATE cxx_std_17)