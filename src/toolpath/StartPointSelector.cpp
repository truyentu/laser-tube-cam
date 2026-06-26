#include "StartPointSelector.h"
#include <cmath>
#include <algorithm>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

int StartPointSelector::selectStartPoint(const Contour2D& contour,
                                          const TubeProfile& profile) {
    return selectStartPoint(contour, profile, nullptr, 8.0);
}

int StartPointSelector::selectStartPoint(const Contour2D& contour,
                                          const TubeProfile& profile,
                                          const Vec2* previousEndPoint,
                                          double thermalMinDist) {
    int n = static_cast<int>(contour.points.size());
    if (n < 3) return 0;

    struct Candidate {
        int index;
        double score;
        bool eligible;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(n);

    double perimeter = profile.perimeter();

    for (int i = 0; i < n; i++) {
        double score = 0.0;
        bool eligible = true;

        // Hard constraint: reject if too close to corner
        if (isNearCorner(contour, i, MIN_CORNER_DIST)) {
            eligible = false;
        }

        // Criterion 1: Low curvature (straight segment) — max 40 points
        double curv = localCurvature(contour, i);
        score += (1.0 / (1.0 + curv * 100.0)) * 40.0;

        // Criterion 2: Away from seam (y=0 or y=perimeter) — max 15 points
        double seamDist = std::min(
            std::abs(contour.points[i].y),
            std::abs(contour.points[i].y - perimeter)
        );
        score += std::min(seamDist / 10.0, 1.0) * 15.0;

        // Criterion 3: On flat face for rect tube — max 15 points
        if (profile.isRectangular() && isOnFlatFace(contour.points[i].y, profile)) {
            score += 15.0;
        }

        // Criterion 4: Long adjacent segments — max 30 points
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;
        double segLen = (contour.points[next] - contour.points[prev]).length();
        score += std::min(segLen / 5.0, 1.0) * 30.0;

        // Criterion 5: Thermal — distance from previous feature end — max 25 points
        if (previousEndPoint) {
            double dx = contour.points[i].x - previousEndPoint->x;
            double dy = contour.points[i].y - previousEndPoint->y;
            double dist = std::sqrt(dx * dx + dy * dy);
            score += std::min(dist / thermalMinDist, 1.0) * 25.0;
        } else {
            score += 25.0;  // no previous → full bonus
        }

        candidates.push_back({i, score, eligible});
    }

    // First try: pick best among eligible candidates
    int bestIdx = -1;
    double bestScore = -1.0;
    for (const auto& c : candidates) {
        if (c.eligible && c.score > bestScore) {
            bestScore = c.score;
            bestIdx = c.index;
        }
    }

    // Fallback: if all rejected (tiny contour), pick best score regardless
    if (bestIdx < 0) {
        for (const auto& c : candidates) {
            if (c.score > bestScore) {
                bestScore = c.score;
                bestIdx = c.index;
            }
        }
    }

    return (bestIdx >= 0) ? bestIdx : 0;
}

double StartPointSelector::localCurvature(const Contour2D& contour, int idx) const {
    int n = static_cast<int>(contour.points.size());
    if (n < 3) return 0.0;

    int prev = (idx - 1 + n) % n;
    int next = (idx + 1) % n;

    Vec2 d1 = (contour.points[idx] - contour.points[prev]).normalized();
    Vec2 d2 = (contour.points[next] - contour.points[idx]).normalized();

    double cross = d1.x * d2.y - d1.y * d2.x;
    double segLen = (contour.points[next] - contour.points[prev]).length();

    return (segLen > 1e-10) ? std::abs(cross) / segLen : 0.0;
}

bool StartPointSelector::isOnFlatFace(double arcY, const TubeProfile& profile) const {
    if (!profile.isRectangular()) return true;

    double W = profile.width;
    double H = profile.height;
    double r = profile.cornerRadius;
    double perim = profile.perimeter();

    double y = std::fmod(arcY, perim);
    if (y < 0) y += perim;

    double flatW = (r > 0) ? (W - 2*r) : W;
    double flatH = (r > 0) ? (H - 2*r) : H;
    double cornerArc = (r > 0) ? (M_PI * r / 2.0) : 0.0;

    double pos = 0;
    if (y < flatW) return true;
    pos += flatW;
    if (y < pos + cornerArc) return false;
    pos += cornerArc;
    if (y < pos + flatH) return true;
    pos += flatH;
    if (y < pos + cornerArc) return false;
    pos += cornerArc;
    if (y < pos + flatW) return true;
    pos += flatW;
    if (y < pos + cornerArc) return false;
    pos += cornerArc;
    if (y < pos + flatH) return true;

    return false;
}

double StartPointSelector::arcDistance(const Contour2D& contour, int a, int b) const {
    int n = static_cast<int>(contour.points.size());
    if (n < 2 || a == b) return 0.0;

    // Clamp to valid range
    a = std::clamp(a, 0, n - 1);
    b = std::clamp(b, 0, n - 1);

    double dist = 0.0;
    int lo = std::min(a, b);
    int hi = std::max(a, b);
    for (int i = lo; i < hi && i + 1 < n; i++) {
        dist += (contour.points[i+1] - contour.points[i]).length();
    }

    // For closed contours, consider shorter wrap-around path
    if (contour.isClosed) {
        double totalLen = 0.0;
        for (int i = 0; i < n - 1; i++)
            totalLen += (contour.points[i+1] - contour.points[i]).length();
        totalLen += (contour.points[0] - contour.points[n-1]).length();
        double wrapDist = totalLen - dist;
        dist = std::min(dist, wrapDist);
    }
    return dist;
}

bool StartPointSelector::isNearCorner(const Contour2D& contour, int idx, double minDist) const {
    int n = static_cast<int>(contour.points.size());
    if (n < 6) return false;  // too small contour — skip constraint

    // Search nearby points for high curvature (corners)
    int window = std::min(5, (n - 1) / 2);  // don't exceed half contour
    for (int offset = -window; offset <= window; offset++) {
        if (offset == 0) continue;
        int j = (idx + offset + n) % n;
        double curv = localCurvature(contour, j);
        if (curv > CORNER_CURV_THRESHOLD) {
            double dist = arcDistance(contour, idx, j);
            if (dist < minDist) return true;
        }
    }
    return false;
}

} // namespace ltc
