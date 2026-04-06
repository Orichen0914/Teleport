#pragma once

#include "core/Types.h"
#include "render/ShaderProgram.h"
#include "render/MeshGenerator.h"
#include <QOpenGLFunctions_3_3_Core>
#include <QMatrix4x4>
#include <vector>

namespace teleport {

class Compositor : protected QOpenGLFunctions_3_3_Core {
public:
    bool initialize(int outputWidth, int outputHeight);
    void resize(int w, int h);
    void compose(GLuint spoutTextureId, const std::vector<ScreenShape>& screens);
    void shutdown();

    GLuint outputTextureId() const { return m_outputTex; }
    int width() const { return m_width; }
    int height() const { return m_height; }

private:
    void uploadAndDraw(const std::vector<Vertex>& vertices);

    GLuint m_fbo = 0;
    GLuint m_outputTex = 0;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    int m_width = 0;
    int m_height = 0;
    ShaderProgram m_shader;
    QMatrix4x4 m_projection;
    bool m_initialized = false;
};

} // namespace teleport
