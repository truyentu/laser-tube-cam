#include "ContourBuilder.h"
#include <algorithm>
#include "SourceEntityCurves.h"

namespace ltc {

bool ContourBuilder::pointsClose(const Vec2& a, const Vec2& b, double tol) const {
    return (a - b).length() < tol;
}

std::vector<ContourBuilder::Segment> ContourBuilder::extractSegments(
    const std::vector<DxfEntity>& entities) {
    std::vector<Segment> segs;
    for (std::size_t entityIndex = 0; entityIndex < entities.size(); ++entityIndex) {
        const auto &e = entities[entityIndex];
        if (e.points.size() < 2) continue;
        Segment s;
        s.sourceKeys.insert(e.layer);
        s.start = e.points.front();
        s.end = e.type == DxfEntityType::Circle ? e.points.front() : e.points.back();
        s.curves = entitySourceCurves(e, "dxf:entity:" + std::to_string(entityIndex), decodeBulgedPolylines);
        for (size_t i = 1; i + 1 < e.points.size(); i++) {
            s.interior.push_back(e.points[i]);
        }
        if (e.type == DxfEntityType::Circle) s.interior.push_back(e.points.back());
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
            const auto &a = segments[i].interior, &b = segments[j].interior;
            if (dup && a.size() != b.size()) dup = false;
            if (dup) {
                bool forward = true, reverse = true;
                for (std::size_t k = 0; k < a.size(); ++k) {
                    forward &= pointsClose(a[k], b[k], dupTolerance);
                    reverse &= pointsClose(a[k], b[b.size()-1-k], dupTolerance);
                }
                dup = forward || reverse;
            }
            if (dup) {
                segments[i].sourceKeys.insert(segments[j].sourceKeys.begin(),segments[j].sourceKeys.end());
                segments.erase(segments.begin() + static_cast<ptrdiff_t>(j));
                removed++;
            } else {
                j++;
            }
        }
    }
    return removed;
}

void ContourBuilder::appendSegment(const Segment &s, bool reverse, Chain &chain) const {
    auto &points = chain.contour.points;
    if (points.empty()) points.push_back(reverse ? s.end : s.start);
    if (reverse) {
        points.insert(points.end(), s.interior.rbegin(), s.interior.rend());
        points.push_back(s.start);
        for (auto it = s.curves.rbegin(); it != s.curves.rend(); ++it)
            chain.contour.sourceCurves.push_back(reversedSourceCurve(*it));
    } else {
        points.insert(points.end(), s.interior.begin(), s.interior.end());
        points.push_back(s.end);
        chain.contour.sourceCurves.insert(chain.contour.sourceCurves.end(), s.curves.begin(), s.curves.end());
    }
    chain.sourceKeys.insert(s.sourceKeys.begin(), s.sourceKeys.end());
}

bool ContourBuilder::extendChain(const std::vector<Segment> &segments, std::vector<bool> &used,
                                  Chain &chain, int &gaps) const {
    const auto end = chain.contour.points.back();
    for (std::size_t i = 0; i < segments.size(); ++i) {
        if (used[i]) continue;
        const bool forward = pointsClose(end, segments[i].start, gapTolerance);
        const bool reverse = pointsClose(end, segments[i].end, gapTolerance);
        if (!forward && !reverse) continue;
        if (!pointsClose(end, forward ? segments[i].start : segments[i].end, dupTolerance)) ++gaps;
        appendSegment(segments[i], !forward, chain);
        used[i] = true;
        return true;
    }
    return false;
}

ContourBuildResult ContourBuilder::buildContours(const std::vector<DxfEntity>& entities) {
    ContourBuildResult result;
    auto segments = extractSegments(entities);
    result.removedDuplicates = removeDuplicates(segments);
    std::vector<bool> used(segments.size(), false);
    for (std::size_t i = 0; i < segments.size(); ++i) {
        if (used[i]) continue;
        Chain chain;
        appendSegment(segments[i], false, chain);
        used[i] = true;
        while (!pointsClose(chain.contour.points.front(), chain.contour.points.back(), gapTolerance) &&
               extendChain(segments, used, chain, result.closedGaps)) {}
        auto &contour = chain.contour;
        contour.isClosed = contour.points.size() >= 3 && pointsClose(contour.points.front(), contour.points.back(), gapTolerance);
        if (contour.isClosed) {
            result.closedContours.push_back(std::move(contour));
            result.closedSourceKeys.push_back(std::move(chain.sourceKeys));
        } else {
            result.openContours.push_back(std::move(contour));
            result.openSourceKeys.push_back(std::move(chain.sourceKeys));
            ++result.openChains;
        }
    }
    return result;
}
} // namespace ltc
