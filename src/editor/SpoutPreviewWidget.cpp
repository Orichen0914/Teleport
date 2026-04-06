#include "editor/SpoutPreviewWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <cmath>
#include <algorithm>

namespace teleport {

SpoutPreviewWidget::SpoutPreviewWidget(QWidget* parent)
    : QOpenGLWidget(parent)
{
    setMouseTracking(true);
}

void SpoutPreviewWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);

    m_passthrough.loadFromResources(":/shaders/passthrough.vert", ":/shaders/passthrough.frag");

    float quadVerts[] = {
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
    };

    glGenVertexArrays(1, &m_quadVao);
    glGenBuffers(1, &m_quadVbo);
    glBindVertexArray(m_quadVao);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    m_glInitialized = true;
}

void SpoutPreviewWidget::setSpoutTexture(GLuint texId, int w, int h)
{
    m_spoutTex = texId;
    m_spoutW = w;
    m_spoutH = h;
}

QRectF SpoutPreviewWidget::textureDisplayRect() const
{
    if (m_spoutW == 0 || m_spoutH == 0) {
        return QRectF(0, 0, width(), height());
    }

    float widgetAspect = float(width()) / float(height());
    float texAspect = float(m_spoutW) / float(m_spoutH);

    float displayW, displayH;
    if (widgetAspect > texAspect) {
        displayH = float(height());
        displayW = displayH * texAspect;
    } else {
        displayW = float(width());
        displayH = displayW / texAspect;
    }

    float x = (width() - displayW) / 2.0f;
    float y = (height() - displayH) / 2.0f;
    return QRectF(x, y, displayW, displayH);
}

QPointF SpoutPreviewWidget::widgetToNormalized(const QPoint& widgetPos) const
{
    QRectF dr = textureDisplayRect();
    float nx = float(widgetPos.x() - dr.x()) / float(dr.width());
    float ny = float(widgetPos.y() - dr.y()) / float(dr.height());
    return QPointF(
        std::clamp(double(nx), 0.0, 1.0),
        std::clamp(double(ny), 0.0, 1.0)
    );
}

QPoint SpoutPreviewWidget::normalizedToWidget(const QPointF& normPos) const
{
    QRectF dr = textureDisplayRect();
    return QPoint(
        int(dr.x() + normPos.x() * dr.width()),
        int(dr.y() + normPos.y() * dr.height())
    );
}

SpoutPreviewWidget::HitResult SpoutPreviewWidget::hitTestRegion(const QPointF& normPos, const QRectF& region) const
{
    HitResult result;
    float threshold = 0.015f; // ~15px at normal size

    // Check corners
    QPointF corners[4] = {
        region.topLeft(), region.topRight(),
        region.bottomRight(), region.bottomLeft()
    };

    for (int i = 0; i < 4; ++i) {
        float dx = float(normPos.x() - corners[i].x());
        float dy = float(normPos.y() - corners[i].y());
        if (std::sqrt(dx * dx + dy * dy) < threshold) {
            result.state = ResizingCorner;
            result.cornerIndex = i;
            return result;
        }
    }

    // Check edges
    if (std::abs(normPos.x() - region.left()) < threshold &&
        normPos.y() >= region.top() && normPos.y() <= region.bottom()) {
        result.state = ResizingEdge; result.edge = Left; return result;
    }
    if (std::abs(normPos.x() - region.right()) < threshold &&
        normPos.y() >= region.top() && normPos.y() <= region.bottom()) {
        result.state = ResizingEdge; result.edge = Right; return result;
    }
    if (std::abs(normPos.y() - region.top()) < threshold &&
        normPos.x() >= region.left() && normPos.x() <= region.right()) {
        result.state = ResizingEdge; result.edge = Top; return result;
    }
    if (std::abs(normPos.y() - region.bottom()) < threshold &&
        normPos.x() >= region.left() && normPos.x() <= region.right()) {
        result.state = ResizingEdge; result.edge = Bottom; return result;
    }

    // Check interior
    if (region.contains(normPos)) {
        result.state = Moving;
        return result;
    }

    return result;
}

void SpoutPreviewWidget::paintGL()
{
    if (!m_glInitialized) return;

    QPainter painter(this);

    // Use native OpenGL for texture rendering
    painter.beginNativePainting();

    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Draw Spout texture with correct aspect ratio (letterboxed)
    if (m_spoutTex && m_spoutW > 0 && m_spoutH > 0) {
        // Compute letterboxed quad in NDC (-1 to 1)
        float widgetAspect = float(width()) / float(height());
        float texAspect = float(m_spoutW) / float(m_spoutH);

        float qw, qh;
        if (widgetAspect > texAspect) {
            qh = 1.0f;
            qw = texAspect / widgetAspect;
        } else {
            qw = 1.0f;
            qh = widgetAspect / texAspect;
        }

        float quadVerts[] = {
            -qw, -qh,  0.0f, 0.0f,
             qw, -qh,  1.0f, 0.0f,
             qw,  qh,  1.0f, 1.0f,
            -qw, -qh,  0.0f, 0.0f,
             qw,  qh,  1.0f, 1.0f,
            -qw,  qh,  0.0f, 1.0f,
        };

        glBindBuffer(GL_ARRAY_BUFFER, m_quadVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_DYNAMIC_DRAW);

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        m_passthrough.bind();
        m_passthrough.setUniform("uTexture", 0);
        m_passthrough.program()->setUniformValue("uFlipY", true);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_spoutTex);
        glBindVertexArray(m_quadVao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        m_passthrough.release();
    }

    painter.endNativePainting();

    // Draw source region overlays with QPainter
    painter.setRenderHint(QPainter::Antialiasing);

    if (!m_spoutTex) {
        painter.setPen(QColor(150, 150, 150));
        painter.drawText(rect(), Qt::AlignCenter, "No Spout input\nWaiting for sender...");
    }

    if (!m_screens) { painter.end(); return; }

    // Define colors for screens
    QColor colors[] = {
        QColor(255, 80, 80),   QColor(80, 255, 80),   QColor(80, 80, 255),
        QColor(255, 255, 80),  QColor(255, 80, 255),   QColor(80, 255, 255),
        QColor(255, 160, 80),  QColor(160, 80, 255),   QColor(80, 255, 160),
        QColor(255, 200, 200)
    };

    for (int i = 0; i < static_cast<int>(m_screens->size()); ++i) {
        const auto& screen = (*m_screens)[i];
        if (!screen.visible) continue;

        const auto& sr = screen.sourceRegion;
        QPoint tl = normalizedToWidget(sr.topLeft());
        QPoint br = normalizedToWidget(sr.bottomRight());
        QRect drawRect(tl, br);

        bool selected = (i == m_selectedScreen);
        QColor color = colors[i % 10];

        // Fill
        QColor fill = color;
        fill.setAlpha(selected ? 40 : 15);
        painter.setBrush(fill);

        // Outline
        painter.setPen(QPen(color, selected ? 2.5 : 1.0, selected ? Qt::SolidLine : Qt::DashLine));
        painter.drawRect(drawRect);

        // Corner handles for selected
        if (selected) {
            painter.setBrush(color);
            painter.setPen(Qt::NoPen);
            int hs = 5; // handle size
            QPoint corners[4] = { drawRect.topLeft(), drawRect.topRight(),
                                   drawRect.bottomRight(), drawRect.bottomLeft() };
            for (auto& c : corners) {
                painter.drawRect(c.x() - hs, c.y() - hs, hs * 2, hs * 2);
            }
        }

        // Label
        painter.setPen(color);
        painter.drawText(drawRect, Qt::AlignTop | Qt::AlignLeft,
                         QString(" %1").arg(screen.name));
    }

    // Drawing state indicator
    if (m_state == Drawing) {
        QPointF start = m_dragStart;
        QPoint startW = normalizedToWidget(start);
        painter.setPen(QPen(QColor(255, 255, 0), 2, Qt::DashLine));
        painter.setBrush(QColor(255, 255, 0, 30));
        // Draw from start to current cursor pos would need current pos - handled in move
    }

    painter.end();
}

void SpoutPreviewWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) return;

    QPointF normPos = widgetToNormalized(event->pos());

    // If a screen is selected, try to interact with its source region
    if (m_selectedScreen >= 0 && m_screens &&
        m_selectedScreen < static_cast<int>(m_screens->size())) {

        auto& screen = (*m_screens)[m_selectedScreen];
        HitResult hit = hitTestRegion(normPos, screen.sourceRegion);

        if (hit.state != Idle) {
            m_state = hit.state;
            m_dragStart = normPos;
            m_dragOrigRect = screen.sourceRegion;
            m_dragCorner = hit.cornerIndex;
            m_dragEdge = hit.edge;
            return;
        }
    }

    // Start drawing a new source region for the selected screen
    if (m_selectedScreen >= 0) {
        m_state = Drawing;
        m_dragStart = normPos;
    }
}

void SpoutPreviewWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (m_state == Idle || !m_screens || m_selectedScreen < 0) return;

    QPointF normPos = widgetToNormalized(event->pos());
    auto& screen = (*m_screens)[m_selectedScreen];

    switch (m_state) {
    case Moving: {
        QPointF delta = normPos - m_dragStart;
        QRectF newRect = m_dragOrigRect.translated(delta);

        // Clamp to 0-1
        if (newRect.left() < 0) newRect.moveLeft(0);
        if (newRect.top() < 0) newRect.moveTop(0);
        if (newRect.right() > 1) newRect.moveRight(1);
        if (newRect.bottom() > 1) newRect.moveBottom(1);

        screen.sourceRegion = newRect;
        break;
    }
    case ResizingCorner: {
        QRectF r = m_dragOrigRect;
        switch (m_dragCorner) {
        case 0: r.setTopLeft(normPos); break;     // TL
        case 1: r.setTopRight(normPos); break;    // TR
        case 2: r.setBottomRight(normPos); break; // BR
        case 3: r.setBottomLeft(normPos); break;  // BL
        }
        screen.sourceRegion = r.normalized();
        break;
    }
    case ResizingEdge: {
        QRectF r = m_dragOrigRect;
        switch (m_dragEdge) {
        case Left:   r.setLeft(normPos.x()); break;
        case Right:  r.setRight(normPos.x()); break;
        case Top:    r.setTop(normPos.y()); break;
        case Bottom: r.setBottom(normPos.y()); break;
        default: break;
        }
        screen.sourceRegion = r.normalized();
        break;
    }
    case Drawing: {
        screen.sourceRegion = QRectF(m_dragStart, normPos).normalized();
        break;
    }
    default:
        break;
    }

    // Clamp source region to valid bounds
    auto& sr = screen.sourceRegion;
    sr.setLeft(std::clamp(sr.left(), 0.0, 1.0));
    sr.setTop(std::clamp(sr.top(), 0.0, 1.0));
    sr.setRight(std::clamp(sr.right(), 0.0, 1.0));
    sr.setBottom(std::clamp(sr.bottom(), 0.0, 1.0));

    emit sourceRegionModified();
    update();
}

void SpoutPreviewWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_state = Idle;
        m_dragCorner = -1;
        m_dragEdge = None;
    }
}

} // namespace teleport
