#pragma once

#include <core/contour.h>
#include <core/math_types.h>
#include <geometry/api/IDxfReader.h>
#include <vector>

namespace ltc {

struct ContourBuildResult {
    std::vector<Contour2D>  closedContours;
    std::vector<Contour2D>  openContours;
    int                     closedGaps = 0;
    int                     removedDuplicates = 0;
    int                     openChains = 0;
};

class ContourBuilder {
public:
    double gapTolerance = 0.01;
    double dupTolerance = 0.001;

    ContourBuildResult buildContours(const std::vector<DxfEntity>& entities);

private:
    struct Segment {
        Vec2 start;
        Vec2 end;
        std::vector<Vec2> interior;
    };

    std::vector<Segment> extractSegments(const std::vector<DxfEntity>& entities);
    int removeDuplicates(std::vector<Segment>& segments);
    bool pointsClose(const Vec2& a, const Vec2& b, double tol) const;
};

} // namespace ltc
