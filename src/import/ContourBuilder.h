#pragma once

#include <core/contour.h>
#include <core/math_types.h>
#include <geometry/api/IDxfReader.h>
#include <vector>
#include <set>

namespace ltc {

struct ContourBuildResult {
    std::vector<Contour2D>  closedContours;
    std::vector<Contour2D>  openContours;
    int                     closedGaps = 0;
    int                     removedDuplicates = 0;
    int                     openChains = 0;
    std::vector<std::set<std::string>> closedSourceKeys, openSourceKeys;
};

class ContourBuilder {
public:
    double gapTolerance = 0.01;
    double dupTolerance = 0.001;
    bool decodeBulgedPolylines = false;

    ContourBuildResult buildContours(const std::vector<DxfEntity>& entities);

private:
    struct Segment {
        Vec2 start;
        Vec2 end;
        std::vector<Vec2> interior;
        std::set<std::string> sourceKeys;
        std::vector<SourceCurve> curves;
    };
    struct Chain { Contour2D contour; std::set<std::string> sourceKeys; };

    std::vector<Segment> extractSegments(const std::vector<DxfEntity>& entities);
    int removeDuplicates(std::vector<Segment>& segments);
    void appendSegment(const Segment &, bool reverse, Chain &) const;
    bool extendChain(const std::vector<Segment> &, std::vector<bool> &, Chain &, int &closedGaps) const;
    bool pointsClose(const Vec2& a, const Vec2& b, double tol) const;
};

} // namespace ltc
