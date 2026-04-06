#pragma once

#include <QString>
#include <QPointF>
#include <QRectF>
#include <vector>

namespace teleport {

struct ScreenShape {
    enum Type { Quad, Polygon };

    Type type = Quad;
    QString name;
    bool visible = true;

    // Destination vertices in output canvas pixel coordinates
    std::vector<QPointF> vertices;

    // Source region on the Spout input, normalized 0-1
    QRectF sourceRegion{0.0, 0.0, 1.0, 1.0};

    static ScreenShape createDefaultQuad(const QString& name, const QRectF& rect) {
        ScreenShape s;
        s.type = Quad;
        s.name = name;
        s.vertices = {
            rect.topLeft(),
            rect.topRight(),
            rect.bottomRight(),
            rect.bottomLeft()
        };
        return s;
    }

    static ScreenShape createDefaultPolygon(const QString& name) {
        ScreenShape s;
        s.type = Polygon;
        s.name = name;
        return s;
    }
};

struct ProjectData {
    int version = 1;
    QString name = "Untitled";
    int outputWidth = 1920;
    int outputHeight = 1080;
    QString spoutSenderName;
    std::vector<ScreenShape> screens;
};

} // namespace teleport
