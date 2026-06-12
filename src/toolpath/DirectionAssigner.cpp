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
    double area = contour.signedArea();
    if (area > 0) return ContourDirection::CW;
    if (area < 0) return ContourDirection::CCW;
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
