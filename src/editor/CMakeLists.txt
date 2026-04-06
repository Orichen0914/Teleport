add_library(teleport_editor STATIC
    MainWindow.cpp
    MainWindow.h
    SpoutPreviewWidget.cpp
    SpoutPreviewWidget.h
    OutputCanvasWidget.cpp
    OutputCanvasWidget.h
    ScreenListPanel.cpp
    ScreenListPanel.h
    PropertyPanel.cpp
    PropertyPanel.h
)

target_include_directories(teleport_editor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(teleport_editor PUBLIC
    teleport_render
    teleport_core
    Qt6::Widgets
    Qt6::OpenGLWidgets
)
