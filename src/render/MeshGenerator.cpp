#include "render/MeshGenerator.h"
#include <cmath>
#include <algorithm>

namespace teleport {

QPointF MeshGenerator::bilinearInterp(const QPointF& tl, const QPointF& tr,
                                       const QPointF& br, const QPointF& bl,
                                       float s, float t)
{
    // s goes left-to-right (0-1), t goes top-to-bottom (0-1)
    QPointF top = tl * (1.0f - s) + tr * s;
    QPointF bot = bl * (1.0f - s) + br * s;
    return top * (1.0f - t) + bot * t;
}

std::vector<Vertex> MeshGenerator::generateQuadMesh(const ScreenShape& shape, int subdivision)
{
    if (shape.vertices.size() != 4) return {};

    const auto& tl = shape.vertices[0]; // top-left
    const auto& tr = shape.vertices[1]; // top-right
    const auto& br = shape.vertices[2]; // bottom-right
    const auto& bl = shape.vertices[3]; // bottom-left

    int n = subdivision;
    std::vector<Vertex> vertices;
    vertices.reserve(n * n * 6); // 2 triangles per cell, 3 verts each

    for (int row = 0; row < n; ++row) {
        for (int col = 0; col < n; ++col) {
            float s0 = col / float(n);
            float s1 = (col + 1) / float(n);
            float t0 = row / float(n);
            float t1 = (row + 1) / float(n);

            QPointF p00 = bilinearInterp(tl, tr, br, bl, s0, t0);
            QPointF p10 = bilinearInterp(tl, tr, br, bl, s1, t0);
            QPointF p01 = bilinearInterp(tl, tr, br, bl, s0, t1);
            QPointF p11 = bilinearInterp(tl, tr, br, bl, s1, t1);

            // Triangle 1
            vertices.push_back({float(p00.x()), float(p00.y()), s0, t0});
            vertices.push_back({float(p10.x()), float(p10.y()), s1, t0});
            vertices.push_back({float(p11.x()), float(p11.y()), s1, t1});

            // Triangle 2
            vertices.push_back({float(p00.x()), float(p00.y()), s0, t0});
            vertices.push_back({float(p11.x()), float(p11.y()), s1, t1});
            vertices.push_back({float(p01.x()), float(p01.y()), s0, t1});
        }
    }

    return vertices;
}

bool MeshGenerator::isCCW(const std::vector<QPointF>& polygon)
{
    double area = 0;
    int n = static_cast<int>(polygon.size());
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        area += polygon[i].x() * polygon[j].y();
        area -= polygon[j].x() * polygon[i].y();
    }
    return area > 0;
}

bool MeshGenerator::pointInTriangle(const QPointF& p, const QPointF& a,
                                     const QPointF& b, const QPointF& c)
{
    auto sign = [](const QPointF& p1, const QPointF& p2, const QPointF& p3) {
        return (p1.x() - p3.x()) * (p2.y() - p3.y()) -
               (p2.x() - p3.x()) * (p1.y() - p3.y());
    };

    double d1 = sign(p, a, b);
    double d2 = sign(p, b, c);
    double d3 = sign(p, c, a);

    bool hasNeg = (d1 < 0) || (d2 < 0) || (d3 < 0);
    bool hasPos = (d1 > 0) || (d2 > 0) || (d3 > 0);

    return !(hasNeg && hasPos);
}

bool MeshGenerator::isEar(const std::vector<QPointF>& polygon,
                           const std::vector<int>& indices,
                           int prev, int cur, int next)
{
    const QPointF& a = polygon[indices[prev]];
    const QPointF& b = polygon[indices[cur]];
    const QPointF& c = polygon[indices[next]];

    // Check if the triangle is CCW (convex vertex)
    double cross = (b.x() - a.x()) * (c.y() - a.y()) -
                   (b.y() - a.y()) * (c.x() - a.x());
    if (cross <= 0) return false;

    // Check no other vertex is inside this triangle
    for (int i = 0; i < static_cast<int>(indices.size()); ++i) {
        if (i == prev || i == cur || i == next) continue;
        if (pointInTriangle(polygon[indices[i]], a, b, c)) return false;
    }

    return true;
}

std::vector<int> MeshGenerator::triangulate(const std::vector<QPointF>& polygon)
{
    int n = static_cast<int>(polygon.size());
    if (n < 3) return {};

    std::vector<int> indices(n);
    for (int i = 0; i < n; ++i) indices[i] = i;

    // Ensure CCW winding
    if (!isCCW(polygon)) {
        std::reverse(indices.begin(), indices.end());
    }

    std::vector<int> triangles;
    triangles.reserve((n - 2) * 3);

    while (static_cast<int>(indices.size()) > 2) {
        bool earFound = false;
        int count = static_cast<int>(indices.size());

        for (int i = 0; i < count; ++i) {
            int prev = (i + count - 1) % count;
            int next = (i + 1) % count;

            if (isEar(polygon, indices, prev, i, next)) {
                triangles.push_back(indices[prev]);
                triangles.push_back(indices[i]);
                triangles.push_back(indices[next]);
                indices.erase(indices.begin() + i);
                earFound = true;
                break;
            }
        }

        if (!earFound) break; // Degenerate polygon
    }

    return triangles;
}

std::vector<Vertex> MeshGenerator::generatePolygonMesh(const ScreenShape& shape)
{
    if (shape.vertices.size() < 3) return {};

    // Compute bounding box for UV mapping
    double minX = shape.vertices[0].x(), maxX = minX;
    double minY = shape.vertices[0].y(), maxY = minY;
    for (const auto& v : shape.vertices) {
        minX = std::min(minX, v.x());
        maxX = std::max(maxX, v.x());
        minY = std::min(minY, v.y());
        maxY = std::max(maxY, v.y());
    }

    double rangeX = maxX - minX;
    double rangeY = maxY - minY;
    if (rangeX < 1e-6) rangeX = 1.0;
    if (rangeY < 1e-6) rangeY = 1.0;

    auto triIndices = triangulate(shape.vertices);

    std::vector<Vertex> vertices;
    vertices.reserve(triIndices.size());

    for (int idx : triIndices) {
        const auto& p = shape.vertices[idx];
        float u = float((p.x() - minX) / rangeX);
        float v = float((p.y() - minY) / rangeY);
        vertices.push_back({float(p.x()), float(p.y()), u, v});
    }

    return vertices;
}

} // namespace teleport
