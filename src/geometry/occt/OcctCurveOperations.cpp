#include "OcctCurveOperations.h"
#include <core/tolerances.h>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

Contour2D OcctCurveOperations::offset(const Contour2D& contour, double distance,
                                       OffsetSide side) {
    // Polygon offset using normal-based approach
    if (contour.points.size() < 2) return contour;

    double d = distance;
    if (side == OffsetSide::Right) d = -d;
    if (side == OffsetSide::None) return contour;

    const auto& pts = contour.points;
    const size_t n = pts.size();
    Contour2D result;
    result.isClosed = contour.isClosed;
    result.direction = contour.direction;
    result.points.reserve(n);

    for (size_t i = 0; i < n; i++) {
        size_t prev = (i == 0) ? (contour.isClosed ? n - 1 : 0) : i - 1;
        size_t next = (i == n - 1) ? (contour.isClosed ? 0 : n - 1) : i + 1;

        Vec2 d1 = (pts[i] - pts[prev]).normalized();
        Vec2 d2 = (pts[next] - pts[i]).normalized();

        // Normals (perpendicular, left side)
        Vec2 n1{-d1.y, d1.x};
        Vec2 n2{-d2.y, d2.x};

        // Average normal (bisector)
        Vec2 avgN = (n1 + n2).normalized();
        double dot = n1.dot(avgN);
        if (std::abs(dot) < tol::parallel) dot = 1.0;

        // Offset point
        Vec2 offsetPt = pts[i] + avgN * (d / dot);
        result.points.push_back(offsetPt);
    }

    return result;
}

std::vector<Vec2> OcctCurveOperations::generateArcLeadIn(
    const Vec2& startPoint, const Vec2& tangentDir,
    double radius, double sweepAngleDeg) {

    std::vector<Vec2> points;
    double sweepRad = sweepAngleDeg * M_PI / 180.0;

    // Arc center is offset perpendicular to tangent
    Vec2 normal{-tangentDir.y, tangentDir.x};
    Vec2 center = startPoint + normal * radius;

    // Generate arc points from pierce (far) TO entry (on contour)
    // so that points[0] = pierce point, points[last] = startPoint (entry)
    int numPts = std::max(8, static_cast<int>(std::abs(sweepAngleDeg) / 5.0));
    double startAngle = std::atan2(startPoint.y - center.y, startPoint.x - center.x);
    double endAngle = startAngle - sweepRad;  // pierce point angle

    points.reserve(numPts + 1);
    for (int i = 0; i <= numPts; i++) {
        double t = static_cast<double>(i) / numPts;
        double angle = endAngle + t * sweepRad;  // from pierce toward entry
        Vec2 pt{center.x + radius * std::cos(angle),
                center.y + radius * std::sin(angle)};
        points.push_back(pt);
    }

    return points;
}

std::vector<Vec2> OcctCurveOperations::generateLineLeadIn(
    const Vec2& startPoint, const Vec2& tangentDir,
    double length, double angleDeg) {

    double angleRad = angleDeg * M_PI / 180.0;

    // Rotate tangent by angle to get lead-in direction
    double cs = std::cos(angleRad);
    double sn = std::sin(angleRad);
    Vec2 leadDir{tangentDir.x * cs - tangentDir.y * sn,
                 tangentDir.x * sn + tangentDir.y * cs};

    Vec2 leadStart = startPoint - leadDir * length;
    return {leadStart, startPoint};
}

ContourDirection OcctCurveOperations::detectDirection(const Contour2D& contour) {
    // Use bottom-most vertex algorithm — robust for all simple polygons
    // including concave shapes like "S" on unwrapped tube surfaces.
    const auto& pts = contour.points;
    if (pts.size() < 3) return ContourDirection::Unknown;

    // Find bottom-most vertex (min Y, then min X for ties)
    size_t idx = 0;
    for (size_t i = 1; i < pts.size(); i++) {
        if (pts[i].y < pts[idx].y ||
            (pts[i].y == pts[idx].y && pts[i].x < pts[idx].x)) {
            idx = i;
        }
    }

    // Get prev and next vertices (wrapping around)
    size_t n = pts.size();
    size_t prev = (idx == 0) ? n - 1 : idx - 1;
    size_t next = (idx + 1) % n;

    // Skip duplicate points
    while (prev != idx && std::abs(pts[prev].x - pts[idx].x) < tol::coincident &&
           std::abs(pts[prev].y - pts[idx].y) < tol::coincident) {
        prev = (prev == 0) ? n - 1 : prev - 1;
    }
    while (next != idx && std::abs(pts[next].x - pts[idx].x) < tol::coincident &&
           std::abs(pts[next].y - pts[idx].y) < tol::coincident) {
        next = (next + 1) % n;
    }

    // Cross product of edges at bottom-most vertex
    double dx1 = pts[idx].x - pts[prev].x;
    double dy1 = pts[idx].y - pts[prev].y;
    double dx2 = pts[next].x - pts[idx].x;
    double dy2 = pts[next].y - pts[idx].y;
    double cross = dx1 * dy2 - dy1 * dx2;

    // Project convention: matches signedArea() where positive = CW in Y-up 2D unwrap
    if (cross < -tol::coincident) return ContourDirection::CW;
    if (cross > tol::coincident) return ContourDirection::CCW;
    return ContourDirection::Unknown;
}

Contour2D OcctCurveOperations::reverse(const Contour2D& contour) {
    Contour2D result = contour;
    std::reverse(result.points.begin(), result.points.end());
    if (result.direction == ContourDirection::CW)
        result.direction = ContourDirection::CCW;
    else if (result.direction == ContourDirection::CCW)
        result.direction = ContourDirection::CW;
    return result;
}

bool OcctCurveOperations::isInside(const Vec2& point, const Contour2D& closedContour) {
    // Ray casting algorithm
    const auto& pts = closedContour.points;
    const size_t n = pts.size();
    if (n < 3) return false;

    int crossings = 0;
    for (size_t i = 0; i < n; i++) {
        size_t j = (i + 1) % n;
        const Vec2& a = pts[i];
        const Vec2& b = pts[j];

        if ((a.y <= point.y && b.y > point.y) || (b.y <= point.y && a.y > point.y)) {
            double t = (point.y - a.y) / (b.y - a.y);
            double x = a.x + t * (b.x - a.x);
            if (point.x < x) crossings++;
        }
    }
    return (crossings % 2) == 1;
}

std::vector<std::pair<int, int>> OcctCurveOperations::detectNesting(
    const std::vector<Contour2D>& contours) {

    std::vector<std::pair<int, int>> nesting;
    const size_t n = contours.size();

    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j < n; j++) {
            if (i == j) continue;
            // Check if contour j's first point is inside contour i
            if (!contours[j].points.empty() && contours[i].isClosed) {
                if (isInside(contours[j].points[0], contours[i])) {
                    nesting.push_back({static_cast<int>(i), static_cast<int>(j)});
                }
            }
        }
    }
    return nesting;
}

} // namespace ltc
