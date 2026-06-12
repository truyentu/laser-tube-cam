#pragma once

#include <core/types.h>
#include <core/math_types.h>
#include <core/contour.h>
#include <vector>

namespace ltc {

class ICurveOperations {
public:
    virtual ~ICurveOperations() = default;

    virtual Contour2D offset(const Contour2D& contour, double distance,
                             OffsetSide side) = 0;

    virtual std::vector<Vec2> generateArcLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir,
        double radius, double sweepAngleDeg) = 0;

    virtual std::vector<Vec2> generateLineLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir,
        double length, double angleDeg) = 0;

    virtual ContourDirection detectDirection(const Contour2D& contour) = 0;
    virtual Contour2D reverse(const Contour2D& contour) = 0;
    virtual bool isInside(const Vec2& point, const Contour2D& closedContour) = 0;

    virtual std::vector<std::pair<int, int>> detectNesting(
        const std::vector<Contour2D>& contours) = 0;
};

} // namespace ltc
