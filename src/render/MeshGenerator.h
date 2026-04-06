#pragma once

#include "core/Types.h"
#include <vector>

namespace teleport {

struct Vertex {
    float x, y;   // Position in output canvas pixels
    float u, v;   // UV coordinate (0-1 within the source region)
};

class MeshGenerator {
public:
    // Generate a subdivided quad mesh for perspective-correct warping
    // subdivision: NxN grid (default 8x8 = 128 triangles)
    static std::vector<Vertex> generateQuadMesh(const ScreenShape& shape, int subdivision = 8);

    // Generate a triangulated polygon mesh
    // Uses ear-clipping for concave polygons, fan for convex
    static std::vector<Vertex> generatePolygonMesh(const ScreenShape& shape);

private:
    // Bilinear interpolation of 4 corners
    static QPointF bilinearInterp(const QPointF& tl, const QPointF& tr,
                                   const QPointF& br, const QPointF& bl,
                                   float s, float t);

    // Ear-clipping triangulation
    static std::vector<int> triangulate(const std::vector<QPointF>& polygon);

    // Check if polygon is counter-clockwise
    static bool isCCW(const std::vector<QPointF>& polygon);

    // Check if a point is inside a triangle
    static bool pointInTriangle(const QPointF& p, const QPointF& a,
                                 const QPointF& b, const QPointF& c);

    // Check if an ear is valid
    static bool isEar(const std::vector<QPointF>& polygon,
                       const std::vector<int>& indices, int prev, int cur, int next);
};

} // namespace teleport
