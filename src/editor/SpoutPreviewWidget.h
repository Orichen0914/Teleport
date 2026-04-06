#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions_3_3_Core>
#include "core/Types.h"
#include "render/ShaderProgram.h"
#include <vector>

namespace teleport {

class SpoutPreviewWidget : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
    Q_OBJECT

public:
    explicit SpoutPreviewWidget(QWidget* parent = nullptr);

    void setSpoutTexture(GLuint texId, int w, int h);
    void setScreens(std::vector<ScreenShape>* screens) { m_screens = screens; }
    void setSelectedScreen(int index) { m_selectedScreen = index; update(); }

signals:
    void sourceRegionModified();

protected:
    void initializeGL() override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    enum InteractionState { Idle, Drawing, Moving, ResizingCorner, ResizingEdge };
    enum Edge { None, Left, Right, Top, Bottom };

    QPointF widgetToNormalized(const QPoint& widgetPos) const;
    QPoint normalizedToWidget(const QPointF& normPos) const;
    QRectF textureDisplayRect() const;

    // Hit test source region edges/corners/interior
    struct HitResult {
        InteractionState state = Idle;
        int cornerIndex = -1; // 0=TL, 1=TR, 2=BR, 3=BL
        Edge edge = None;
    };
    HitResult hitTestRegion(const QPointF& normPos, const QRectF& region) const;

    std::vector<ScreenShape>* m_screens = nullptr;
    int m_selectedScreen = -1;
    GLuint m_spoutTex = 0;
    int m_spoutW = 0;
    int m_spoutH = 0;

    // Interaction
    InteractionState m_state = Idle;
    QPointF m_dragStart;
    QRectF m_dragOrigRect;
    int m_dragCorner = -1;
    Edge m_dragEdge = None;

    // GL resources
    GLuint m_quadVao = 0;
    GLuint m_quadVbo = 0;
    ShaderProgram m_passthrough;
    bool m_glInitialized = false;
};

} // namespace teleport
