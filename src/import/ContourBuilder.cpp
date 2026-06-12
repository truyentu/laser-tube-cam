#include "ContourBuilder.h"
#include <algorithm>

namespace ltc {

bool ContourBuilder::pointsClose(const Vec2& a, const Vec2& b, double tol) const {
    return (a - b).length() < tol;
}

std::vector<ContourBuilder::Segment> ContourBuilder::extractSegments(
    const std::vector<DxfEntity>& entities) {
    std::vector<Segment> segs;
    for (const auto& e : entities) {
        if (e.points.size() < 2) continue;
        Segment s;
        s.start = e.points.front();
        s.end = e.points.back();
        for (size_t i = 1; i + 1 < e.points.size(); i++) {
            s.interior.push_back(e.points[i]);
        }
        segs.push_back(s);
    }
    return segs;
}

int ContourBuilder::removeDuplicates(std::vector<Segment>& segments) {
    int removed = 0;
    for (size_t i = 0; i < segments.size(); i++) {
        for (size_t j = i + 1; j < segments.size();) {
            bool dup = (pointsClose(segments[i].start, segments[j].start, dupTolerance) &&
                        pointsClose(segments[i].end, segments[j].end, dupTolerance)) ||
                       (pointsClose(segments[i].start, segments[j].end, dupTolerance) &&
                        pointsClose(segments[i].end, segments[j].start, dupTolerance));
            if (dup) {
                segments.erase(segments.begin() + static_cast<ptrdiff_t>(j));
                removed++;
            } else {
                j++;
            }
        }
    }
    return removed;
}

ContourBuildResult ContourBuilder::buildContours(const std::vector<DxfEntity>& entities) {
    ContourBuildResult result;

    auto segments = extractSegments(entities);
    result.removedDuplicates = removeDuplicates(segments);

    std::vector<bool> used(segments.size(), false);

    while (true) {
        // Find first unused segment
        int startIdx = -1;
        for (size_t i = 0; i < segments.size(); i++) {
            if (!used[i]) { startIdx = static_cast<int>(i); break; }
        }
        if (startIdx < 0) break;

        // Build chain from this segment
        std::vector<Vec2> chain;
        chain.push_back(segments[startIdx].start);
        for (const auto& p : segments[startIdx].interior) chain.push_back(p);
        chain.push_back(segments[startIdx].end);
        used[startIdx] = true;

        // Extend chain greedily
        bool extended = true;
        while (extended) {
            extended = false;
            const Vec2 chainEnd = chain.back();

            for (size_t i = 0; i < segments.size(); i++) {
                if (used[i]) continue;

                if (pointsClose(chainEnd, segments[i].start, gapTolerance)) {
                    if (!pointsClose(chainEnd, segments[i].start, dupTolerance))
                        result.closedGaps++;
                    for (const auto& p : segments[i].interior) chain.push_back(p);
                    chain.push_back(segments[i].end);
                    used[i] = true;
                    extended = true;
                    break;
                }
                if (pointsClose(chainEnd, segments[i].end, gapTolerance)) {
                    if (!pointsClose(chainEnd, segments[i].end, dupTolerance))
                        result.closedGaps++;
                    for (auto it = segments[i].interior.rbegin();
                         it != segments[i].interior.rend(); ++it)
                        chain.push_back(*it);
                    chain.push_back(segments[i].start);
                    used[i] = true;
                    extended = true;
                    break;
                }
            }
        }

        // Check if closed
        Contour2D contour;
        contour.points = chain;
        if (chain.size() >= 3 && pointsClose(chain.front(), chain.back(), gapTolerance)) {
            contour.isClosed = true;
            contour.direction = ContourDirection::Unknown;
            result.closedContours.push_back(contour);
        } else {
            contour.isClosed = false;
            contour.direction = ContourDirection::Unknown;
            result.openContours.push_back(contour);
            result.openChains++;
        }
    }

    return result;
}

} // namespace ltc
