add_library(teleport_render STATIC
    ShaderProgram.cpp
    ShaderProgram.h
    MeshGenerator.cpp
    MeshGenerator.h
    Compositor.cpp
    Compositor.h
    OutputWindow.cpp
    OutputWindow.h
)

target_include_directories(teleport_render PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(teleport_render PUBLIC
    teleport_core
    Qt6::Gui
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    OpenGL::GL
)
