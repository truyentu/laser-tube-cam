#pragma once

#include <core/contour.h>
#include <core/tube_profile.h>
#include <core/math_types.h>

namespace ltc {

class StartPointSelector {
public:
    // Geometric-only selection (no thermal info)
    int selectStartPoint(const Contour2D& contour, const TubeProfile& profile);

    // Thermal-aware selection (uses previous feature end position)
    int selectStartPoint(const Contour2D& contour, const TubeProfile& profile,
                         const Vec2* previousEndPoint, double thermalMinDist);

private:
    double localCurvature(const Contour2D& contour, int idx) const;
    bool isOnFlatFace(double arcY, const TubeProfile& profile) const;
    double arcDistance(const Contour2D& contour, int a, int b) const;
    bool isNearCorner(const Contour2D& contour, int idx, double minDist) const;

    static constexpr double MIN_CORNER_DIST = 2.0;       // mm arc-length
    static constexpr double CORNER_CURV_THRESHOLD = 0.5;  // 1/mm
};

} // namespace ltc
