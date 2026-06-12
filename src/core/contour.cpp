// core/contour.cpp — Contour2D, EdgeChain3D implementations
#include "contour.h"
#include <cmath>

namespace ltc {

double Contour2D::signedArea() const {
    if (points.size() < 3) return 0.0;

    double area = 0.0;
    const size_t n = points.size();
    for (size_t i = 0; i < n; i++) {
        size_t j = (i + 1) % n;
        area += (points[j].x - points[i].x) * (points[j].y + points[i].y);
    }
    return area / 2.0;
}

double EdgeChain3D::totalLength() const {
    if (points.size() < 2) return 0.0;

    double len = 0.0;
    for (size_t i = 1; i < points.size(); i++) {
        Vec3 diff = points[i] - points[i - 1];
        len += diff.length();
    }
    return len;
}

} // namespace ltc
