#pragma once

#include <QOpenGLWindow>
#include <QOpenGLFunctions_3_3_Core>
#include "render/ShaderProgram.h"

namespace teleport {

class OutputWindow : public QOpenGLWindow, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    explicit OutputWindow(QWindow* parent = nullptr);
    ~OutputWindow() override;

    void setOutputTexture(GLuint texId) { m_texId = texId; }
    void goFullscreen(int screenIndex);
    void goWindowed();

protected:
    void initializeGL() override;
    void paintGL() override;

private:
    GLuint m_texId = 0;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    ShaderProgram m_passthrough;
    bool m_glInitialized = false;
};

} // namespace teleport
