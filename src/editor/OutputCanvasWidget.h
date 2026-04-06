#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include "core/Types.h"
#include "render/Compositor.h"
#include <vector>

namespace teleport {

class OutputCanvasWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    explicit OutputCanvasWidget(QWidget* parent = nullptr);

    void setScreens(std::vector<ScreenShape>* screens) { m_screens = screens; }
    void setSelectedScreen(int index) { m_selectedScreen = index; update(); }
    void setCompositorTexture(GLuint texId) { m_compositorTex = texId; }
    void setCanvasSize(int w, int h) { m_canvasW = w; m_canvasH = h; }

    // Enter polygon drawing mode
    void beginPolygonDrawing();
    bool isDrawingPolygon() const { return m_drawingPolygon; }

signals:
    void screenSelected(int index);
    void screenModified();
    void polygonFinished(); // emitted when polygon drawing completes

protected:
    void initializeGL() override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    // Coordinate transform: widget pixels <-> canvas pixels
    QPointF widgetToCanvas(const QPoint& widgetPos) const;
    QPoint canvasToWidget(const QPointF& canvasPos) const;
    QRectF canvasDisplayRect() const;

    // Hit testing
    int hitTestScreen(const QPointF& canvasPos) const;
    int hitTestVertex(const QPointF& canvasPos, int screenIndex, float threshold = 10.0f) const;
    bool pointInPolygon(const QPointF& p, const std::vector<QPointF>& poly) const;

    // Drawing helpers
    void drawScreenOutline(const ScreenShape& screen, bool selected);
    void drawVertexHandles(const ScreenShape& screen);

    std::vector<ScreenShape>* m_screens = nullptr;
    int m_selectedScreen = -1;
    GLuint m_compositorTex = 0;
    int m_canvasW = 1920;
    int m_canvasH = 1080;

    // Interaction state
    bool m_dragging = false;
    int m_dragVertex = -1;
    QPointF m_dragOffset;

    // Polygon drawing
    bool m_drawingPolygon = false;
    std::vector<QPointF> m_drawingVerts;

    // Line drawing VAO/VBO for overlays
    GLuint m_lineVao = 0;
    GLuint m_lineVbo = 0;

    // Passthrough rendering for compositor preview
    GLuint m_quadVao = 0;
    GLuint m_quadVbo = 0;
    ShaderProgram m_passthrough;
    bool m_glInitialized = false;
};

} // namespace teleport
