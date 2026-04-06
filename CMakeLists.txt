cmake_minimum_required(VERSION 3.21)
project(Teleport VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets OpenGL OpenGLWidgets)

# OpenGL
find_package(OpenGL REQUIRED)

# Spout2 static library
add_subdirectory(extern/Spout2/SPOUTSDK/SpoutGL)

# Sub-libraries
add_subdirectory(src/core)
add_subdirectory(src/render)
add_subdirectory(src/editor)

# Main executable
add_executable(Teleport WIN32
    src/main.cpp
    resources/teleport.qrc
)

target_link_libraries(Teleport PRIVATE
    teleport_editor
    teleport_render
    teleport_core
    Qt6::Widgets
)
