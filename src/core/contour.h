#pragma once

#include "math_types.h"
#include "types.h"
#include <core/source_curve.h>
#include <vector>

namespace ltc {

struct Contour2D {
    std::vector<Vec2> points;
    bool              isClosed = false;
    ContourDirection  direction = ContourDirection::Unknown;
    std::vector<SourceCurve> sourceCurves;

    Vec2 startPoint() const { return points.empty() ? Vec2{} : points.front(); }
    Vec2 endPoint() const { return points.empty() ? Vec2{} : points.back(); }
    double signedArea() const;
};

struct EdgeChain3D {
    std::vector<Vec3> points;
    bool              isClosed = false;

    Vec3 startPoint() const { return points.empty() ? Vec3{} : points.front(); }
    Vec3 endPoint() const { return points.empty() ? Vec3{} : points.back(); }
    double totalLength() const;
};

} // namespace ltc
