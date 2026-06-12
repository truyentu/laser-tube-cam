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
    int n = static_cast<int>(contour.points.size());
    if (n < 3) return 0;

    struct Candidate {
        int index;
        double score;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(n);

    double perimeter = profile.perimeter();

    for (int i = 0; i < n; i++) {
        double score = 0.0;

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

        candidates.push_back({i, score});
    }

    auto best = std::max_element(candidates.begin(), candidates.end(),
        [](const Candidate& a, const Candidate& b) { return a.score < b.score; });

    return best->index;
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

} // namespace ltc
