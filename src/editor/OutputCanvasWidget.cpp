#include "editor/OutputCanvasWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QWheelEvent>
#include <cmath>

namespace teleport {

OutputCanvasWidget::OutputCanvasWidget(QWidget* parent)
    : QOpenGLWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
}

void OutputCanvasWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    m_passthrough.loadFromResources(":/shaders/passthrough.vert", ":/shaders/passthrough.frag");

    // Fullscreen quad for compositor preview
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

    // Line drawing VBO
    glGenVertexArrays(1, &m_lineVao);
    glGenBuffers(1, &m_lineVbo);

    m_glInitialized = true;
}

QRectF OutputCanvasWidget::canvasDisplayRect() const
{
    float widgetAspect = float(width()) / float(height());
    float canvasAspect = float(m_canvasW) / float(m_canvasH);

    float displayW, displayH;
    if (widgetAspect > canvasAspect) {
        displayH = float(height());
        displayW = displayH * canvasAspect;
    } else {
        displayW = float(width());
        displayH = displayW / canvasAspect;
    }

    float x = (width() - displayW) / 2.0f;
    float y = (height() - displayH) / 2.0f;
    return QRectF(x, y, displayW, displayH);
}

QPointF OutputCanvasWidget::widgetToCanvas(const QPoint& widgetPos) const
{
    QRectF dr = canvasDisplayRect();
    float nx = (widgetPos.x() - dr.x()) / dr.width();
    float ny = (widgetPos.y() - dr.y()) / dr.height();
    return QPointF(nx * m_canvasW, ny * m_canvasH);
}

QPoint OutputCanvasWidget::canvasToWidget(const QPointF& canvasPos) const
{
    QRectF dr = canvasDisplayRect();
    float nx = canvasPos.x() / m_canvasW;
    float ny = canvasPos.y() / m_canvasH;
    return QPoint(int(dr.x() + nx * dr.width()), int(dr.y() + ny * dr.height()));
}

void OutputCanvasWidget::paintGL()
{
    if (!m_glInitialized) return;

    QPainter painter(this);

    // Use native OpenGL for texture rendering
    painter.beginNativePainting();

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Draw compositor output as background (letterboxed to canvas aspect ratio)
    if (m_compositorTex && m_canvasW > 0 && m_canvasH > 0) {
        float widgetAspect = float(width()) / float(height());
        float canvasAspect = float(m_canvasW) / float(m_canvasH);

        float qw, qh;
        if (widgetAspect > canvasAspect) {
            qh = 1.0f;
            qw = canvasAspect / widgetAspect;
        } else {
            qw = 1.0f;
            qh = widgetAspect / canvasAspect;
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
        m_passthrough.program()->setUniformValue("uFlipY", false);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, m_compositorTex);
        glBindVertexArray(m_quadVao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glBindVertexArray(0);
        m_passthrough.release();
    }

    painter.endNativePainting();

    // Use QPainter for overlay drawing (outlines, handles)
    painter.setRenderHint(QPainter::Antialiasing);

    QRectF dr = canvasDisplayRect();

    // Draw canvas border
    painter.setPen(QPen(QColor(80, 80, 80), 1));
    painter.drawRect(dr);

    if (!m_screens) { painter.end(); return; }

    // Draw all screen shapes
    for (int i = 0; i < static_cast<int>(m_screens->size()); ++i) {
        const auto& screen = (*m_screens)[i];
        bool selected = (i == m_selectedScreen);

        if (screen.vertices.empty()) continue;

        // Build polygon in widget coords
        QPolygonF poly;
        for (const auto& v : screen.vertices) {
            poly.append(canvasToWidget(v));
        }

        // Fill
        QColor fillColor = selected ? QColor(0, 120, 255, 60) : QColor(255, 255, 255, 30);
        if (!screen.visible) fillColor = QColor(255, 0, 0, 30);
        painter.setBrush(fillColor);

        // Outline - bright and clearly visible
        QColor lineColor = selected ? QColor(0, 180, 255) : QColor(255, 255, 255, 180);
        if (!screen.visible) lineColor = QColor(255, 80, 80, 150);
        painter.setPen(QPen(lineColor, selected ? 3.0 : 2.0));

        painter.drawPolygon(poly);

        // Label for all screens
        if (!poly.isEmpty()) {
            painter.setPen(selected ? Qt::white : QColor(200, 200, 200));
            QFont font = painter.font();
            font.setPointSize(selected ? 11 : 9);
            painter.setFont(font);
            painter.drawText(poly.boundingRect(), Qt::AlignCenter, screen.name);
        }

        // Draw vertex handles for selected screen
        if (selected) {
            painter.setBrush(QColor(0, 150, 255));
            painter.setPen(QPen(Qt::white, 1.5));
            for (const auto& v : screen.vertices) {
                QPoint wp = canvasToWidget(v);
                painter.drawEllipse(wp, 6, 6);
            }
        }
    }

    // Draw polygon being created
    if (m_drawingPolygon && !m_drawingVerts.empty()) {
        QPolygonF poly;
        for (const auto& v : m_drawingVerts) {
            poly.append(canvasToWidget(v));
        }

        painter.setBrush(QColor(255, 200, 0, 30));
        painter.setPen(QPen(QColor(255, 200, 0), 2, Qt::DashLine));
        painter.drawPolyline(poly);

        painter.setBrush(QColor(255, 200, 0));
        painter.setPen(Qt::NoPen);
        for (const auto& v : m_drawingVerts) {
            QPoint wp = canvasToWidget(v);
            painter.drawEllipse(wp, 4, 4);
        }
    }

    painter.end();
}

bool OutputCanvasWidget::pointInPolygon(const QPointF& p, const std::vector<QPointF>& poly) const
{
    bool inside = false;
    int n = static_cast<int>(poly.size());
    for (int i = 0, j = n - 1; i < n; j = i++) {
        if (((poly[i].y() > p.y()) != (poly[j].y() > p.y())) &&
            (p.x() < (poly[j].x() - poly[i].x()) * (p.y() - poly[i].y()) /
             (poly[j].y() - poly[i].y()) + poly[i].x())) {
            inside = !inside;
        }
    }
    return inside;
}

int OutputCanvasWidget::hitTestVertex(const QPointF& canvasPos, int screenIndex, float threshold) const
{
    if (!m_screens || screenIndex < 0 || screenIndex >= static_cast<int>(m_screens->size()))
        return -1;

    const auto& verts = (*m_screens)[screenIndex].vertices;
    for (int i = 0; i < static_cast<int>(verts.size()); ++i) {
        float dx = float(canvasPos.x() - verts[i].x());
        float dy = float(canvasPos.y() - verts[i].y());
        if (std::sqrt(dx * dx + dy * dy) < threshold) {
            return i;
        }
    }
    return -1;
}

int OutputCanvasWidget::hitTestScreen(const QPointF& canvasPos) const
{
    if (!m_screens) return -1;

    // Check in reverse order (top shapes first)
    for (int i = static_cast<int>(m_screens->size()) - 1; i >= 0; --i) {
        const auto& screen = (*m_screens)[i];
        if (screen.vertices.size() >= 3 && pointInPolygon(canvasPos, screen.vertices)) {
            return i;
        }
    }
    return -1;
}

void OutputCanvasWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) return;

    QPointF canvasPos = widgetToCanvas(event->pos());

    // Polygon drawing mode
    if (m_drawingPolygon) {
        m_drawingVerts.push_back(canvasPos);
        update();
        return;
    }

    // Check vertex hit on selected screen
    if (m_selectedScreen >= 0) {
        int vertIdx = hitTestVertex(canvasPos, m_selectedScreen);
        if (vertIdx >= 0) {
            m_dragging = true;
            m_dragVertex = vertIdx;
            return;
        }
    }

    // Check screen hit
    int hit = hitTestScreen(canvasPos);
    if (hit >= 0) {
        m_selectedScreen = hit;
        emit screenSelected(hit);

        // Start dragging the whole shape
        m_dragging = true;
        m_dragVertex = -1; // -1 means drag entire shape
        m_dragOffset = canvasPos;
        update();
    } else {
        m_selectedScreen = -1;
        emit screenSelected(-1);
        update();
    }
}

void OutputCanvasWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_dragging || !m_screens || m_selectedScreen < 0) return;

    QPointF canvasPos = widgetToCanvas(event->pos());
    auto& screen = (*m_screens)[m_selectedScreen];

    if (m_dragVertex >= 0 && m_dragVertex < static_cast<int>(screen.vertices.size())) {
        // Drag single vertex
        screen.vertices[m_dragVertex] = canvasPos;
    } else {
        // Drag entire shape
        QPointF delta = canvasPos - m_dragOffset;
        for (auto& v : screen.vertices) {
            v += delta;
        }
        m_dragOffset = canvasPos;
    }

    emit screenModified();
    update();
}

void OutputCanvasWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
        m_dragVertex = -1;
    }
}

void OutputCanvasWidget::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (m_drawingPolygon && m_drawingVerts.size() >= 3) {
        // Finish polygon
        if (m_screens && m_selectedScreen >= 0 &&
            m_selectedScreen < static_cast<int>(m_screens->size())) {
            (*m_screens)[m_selectedScreen].vertices = m_drawingVerts;
        }
        m_drawingPolygon = false;
        m_drawingVerts.clear();
        emit polygonFinished();
        emit screenModified();
        update();
    }
}

void OutputCanvasWidget::wheelEvent(QWheelEvent* event)
{
    if (!m_screens || m_selectedScreen < 0 ||
        m_selectedScreen >= static_cast<int>(m_screens->size())) {
        QOpenGLWidget::wheelEvent(event);
        return;
    }

    auto& screen = (*m_screens)[m_selectedScreen];
    if (screen.vertices.empty()) return;

    // Calculate center of the shape
    QPointF center(0, 0);
    for (const auto& v : screen.vertices) {
        center += v;
    }
    center /= double(screen.vertices.size());

    // Scale factor from scroll delta
    float delta = event->angleDelta().y();
    float scale = (delta > 0) ? 1.05f : 0.95f;

    // Scale all vertices around center
    for (auto& v : screen.vertices) {
        v = center + (v - center) * scale;
    }

    emit screenModified();
    update();
    event->accept();
}

void OutputCanvasWidget::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape && m_drawingPolygon) {
        m_drawingPolygon = false;
        m_drawingVerts.clear();
        // Remove the screen that was added for this polygon
        if (m_screens && m_selectedScreen >= 0) {
            m_screens->erase(m_screens->begin() + m_selectedScreen);
            m_selectedScreen = -1;
            emit screenSelected(-1);
        }
        update();
    } else if (event->key() == Qt::Key_Return && m_drawingPolygon && m_drawingVerts.size() >= 3) {
        if (m_screens && m_selectedScreen >= 0 &&
            m_selectedScreen < static_cast<int>(m_screens->size())) {
            (*m_screens)[m_selectedScreen].vertices = m_drawingVerts;
        }
        m_drawingPolygon = false;
        m_drawingVerts.clear();
        emit polygonFinished();
        emit screenModified();
        update();
    }

    QOpenGLWidget::keyPressEvent(event);
}

void OutputCanvasWidget::beginPolygonDrawing()
{
    m_drawingPolygon = true;
    m_drawingVerts.clear();
    setFocus();
}

} // namespace teleport
