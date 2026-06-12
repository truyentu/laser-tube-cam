#pragma once

#include <geometry/api/ICurveOperations.h>

namespace ltc {

class OcctCurveOperations : public ICurveOperations {
public:
    Contour2D offset(const Contour2D& contour, double distance,
                     OffsetSide side) override;

    std::vector<Vec2> generateArcLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir,
        double radius, double sweepAngleDeg) override;

    std::vector<Vec2> generateLineLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir,
        double length, double angleDeg) override;

    ContourDirection detectDirection(const Contour2D& contour) override;
    Contour2D reverse(const Contour2D& contour) override;
    bool isInside(const Vec2& point, const Contour2D& closedContour) override;

    std::vector<std::pair<int, int>> detectNesting(
        const std::vector<Contour2D>& contours) override;
};

} // namespace ltc
