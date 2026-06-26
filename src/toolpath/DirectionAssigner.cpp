#include "DirectionAssigner.h"
#include <algorithm>

namespace ltc {

ContourDirection DirectionAssigner::desiredDirection(const CutFeature& feature) const {
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark) {
        return ContourDirection::CW;
    }

    if (feature.isInner()) return ContourDirection::CW;

    // Through-cut: CW = kerf offset left = cut into slug
    return ContourDirection::CW;
}

ContourDirection DirectionAssigner::detectDirection(const Contour2D& contour) const {
    // Use bottom-most vertex (lowest Y, ties: leftmost X) to determine winding.
    // At the extreme vertex, the local cross product gives correct direction
    // regardless of concavity — works for all simple polygons including "S" shapes.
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
    while (prev != idx && pts[prev].x == pts[idx].x && pts[prev].y == pts[idx].y) {
        prev = (prev == 0) ? n - 1 : prev - 1;
    }
    while (next != idx && pts[next].x == pts[idx].x && pts[next].y == pts[idx].y) {
        next = (next + 1) % n;
    }

    // Cross product of edges at bottom-most vertex
    double dx1 = pts[idx].x - pts[prev].x;
    double dy1 = pts[idx].y - pts[prev].y;
    double dx2 = pts[next].x - pts[idx].x;
    double dy2 = pts[next].y - pts[idx].y;
    double cross = dx1 * dy2 - dy1 * dx2;

    // Project convention: matches signedArea() where positive = CW in Y-up 2D unwrap
    if (cross < 0) return ContourDirection::CW;
    if (cross > 0) return ContourDirection::CCW;
    return ContourDirection::Unknown;
}

void DirectionAssigner::ensureDirection(Contour2D& contour, ContourDirection desired) {
    if (desired == ContourDirection::Unknown) return;

    ContourDirection current = detectDirection(contour);
    if (current != ContourDirection::Unknown && current != desired) {
        std::reverse(contour.points.begin(), contour.points.end());
        contour.direction = desired;
    } else {
        contour.direction = current;
    }
}

} // namespace ltc
