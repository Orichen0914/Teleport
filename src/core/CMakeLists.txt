add_library(teleport_core STATIC
    SpoutInput.cpp
    SpoutInput.h
    ScreenConfig.cpp
    ScreenConfig.h
    ProjectFile.cpp
    ProjectFile.h
    Types.h
)

target_include_directories(teleport_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(teleport_core PUBLIC
    Qt6::Core
    Qt6::Gui
    Spout_static
    OpenGL::GL
)
target_compile_definitions(teleport_core PUBLIC SPOUT_BUILD_STATIC)
