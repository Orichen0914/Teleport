#include "render/OutputWindow.h"
#include <QGuiApplication>
#include <QScreen>
#include <QDebug>

namespace teleport {

OutputWindow::OutputWindow(QWindow* parent)
    : QOpenGLWindow(QOpenGLWindow::NoPartialUpdate, parent)
{
    setTitle("Teleport Output");
}

OutputWindow::~OutputWindow()
{
    makeCurrent();
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    doneCurrent();
}

void OutputWindow::initializeGL()
{
    initializeOpenGLFunctions();

    if (!m_passthrough.loadFromResources(":/shaders/passthrough.vert", ":/shaders/passthrough.frag")) {
        qWarning() << "Failed to load passthrough shaders for output window";
        return;
    }

    // Fullscreen quad: positions + texcoords
    float quadVerts[] = {
        // pos      // uv
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,

        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
    };

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    m_glInitialized = true;
}

void OutputWindow::paintGL()
{
    if (!m_glInitialized) return;

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (m_texId == 0) return;

    m_passthrough.bind();
    m_passthrough.setUniform("uTexture", 0);
    m_passthrough.program()->setUniformValue("uFlipY", false);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_texId);

    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    m_passthrough.release();
}

void OutputWindow::goFullscreen(int screenIndex)
{
    auto screens = QGuiApplication::screens();
    if (screenIndex < 0 || screenIndex >= screens.size()) {
        qWarning() << "Invalid screen index:" << screenIndex;
        return;
    }

    QScreen* screen = screens[screenIndex];
    setScreen(screen);
    setGeometry(screen->geometry());
    showFullScreen();
    setCursor(Qt::BlankCursor);
}

void OutputWindow::goWindowed()
{
    showNormal();
    setCursor(Qt::ArrowCursor);
    resize(800, 600);
}

} // namespace teleport
