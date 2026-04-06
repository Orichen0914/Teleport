#include "render/Compositor.h"
#include <QDebug>

namespace teleport {

bool Compositor::initialize(int outputWidth, int outputHeight)
{
    if (m_initialized) return true;

    initializeOpenGLFunctions();

    if (!m_shader.loadFromResources(":/shaders/screen_map.vert", ":/shaders/screen_map.frag")) {
        qWarning() << "Failed to load compositor shaders";
        return false;
    }

    // Create VAO and VBO
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    // Position attribute (location 0)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);

    // TexCoord attribute (location 1)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    m_initialized = true;
    resize(outputWidth, outputHeight);
    return true;
}

void Compositor::resize(int w, int h)
{
    m_width = w;
    m_height = h;

    // Update projection
    m_projection.setToIdentity();
    m_projection.ortho(0.0f, float(w), float(h), 0.0f, -1.0f, 1.0f);

    // Recreate FBO texture
    if (m_outputTex) glDeleteTextures(1, &m_outputTex);
    if (m_fbo) glDeleteFramebuffers(1, &m_fbo);

    glGenTextures(1, &m_outputTex);
    glBindTexture(GL_TEXTURE_2D, m_outputTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glGenFramebuffers(1, &m_fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_outputTex, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        qWarning() << "Compositor FBO not complete!";
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Compositor::compose(GLuint spoutTextureId, const std::vector<ScreenShape>& screens)
{
    if (!m_initialized) return;

    glBindFramebuffer(GL_FRAMEBUFFER, m_fbo);
    glViewport(0, 0, m_width, m_height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (spoutTextureId == 0) {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return;
    }

    m_shader.bind();
    m_shader.setUniform("uProjection", m_projection);
    m_shader.setUniform("uSpoutTexture", 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, spoutTextureId);

    glBindVertexArray(m_vao);

    for (const auto& screen : screens) {
        if (!screen.visible || screen.vertices.empty()) continue;

        // Set source region uniform
        QVector4D srcRect(
            float(screen.sourceRegion.x()),
            float(screen.sourceRegion.y()),
            float(screen.sourceRegion.width()),
            float(screen.sourceRegion.height())
        );
        m_shader.setUniform("uSourceRect", srcRect);

        // Generate mesh
        std::vector<Vertex> verts;
        if (screen.type == ScreenShape::Quad) {
            verts = MeshGenerator::generateQuadMesh(screen);
        } else {
            verts = MeshGenerator::generatePolygonMesh(screen);
        }

        if (!verts.empty()) {
            uploadAndDraw(verts);
        }
    }

    glBindVertexArray(0);
    m_shader.release();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Compositor::uploadAndDraw(const std::vector<Vertex>& vertices)
{
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 vertices.size() * sizeof(Vertex),
                 vertices.data(),
                 GL_DYNAMIC_DRAW);

    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
}

void Compositor::shutdown()
{
    if (!m_initialized) return;

    if (m_vao) { glDeleteVertexArrays(1, &m_vao); m_vao = 0; }
    if (m_vbo) { glDeleteBuffers(1, &m_vbo); m_vbo = 0; }
    if (m_outputTex) { glDeleteTextures(1, &m_outputTex); m_outputTex = 0; }
    if (m_fbo) { glDeleteFramebuffers(1, &m_fbo); m_fbo = 0; }

    m_initialized = false;
}

} // namespace teleport
