#include "OcctSurfaceMapper.h"
#include <core/tolerances.h>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

void OcctSurfaceMapper::setTubeProfile(const TubeProfile& profile) {
    profile_ = profile;
    if (profile_.isRectangular()) {
        precomputeRectArcs();
    }
}

void OcctSurfaceMapper::setSeamAngle(double angleDeg) {
    seamAngleRad_ = angleDeg * M_PI / 180.0;
}

Vec2 OcctSurfaceMapper::to2D(const Vec3& point3D) const {
    if (profile_.isRound()) return cylinderTo2D(point3D);
    return rectTo2D(point3D);
}

Vec3 OcctSurfaceMapper::to3D(const Vec2& point2D) const {
    if (profile_.isRound()) return cylinderTo3D(point2D);
    return rectTo3D(point2D);
}

Vec3 OcctSurfaceMapper::surfaceNormal(const Vec3& point3D) const {
    if (profile_.isRound()) {
        Vec3 radial{0.0, point3D.y, point3D.z};
        double len = radial.length();
        return (len > 1e-15) ? radial / len : Vec3{0, 1, 0};
    }
    // Rect: determine face from YZ position
    double hw = halfW_;
    double hh = halfH_;
    double ay = std::abs(point3D.y);
    double az = std::abs(point3D.z);

    if (az <= hh && ay >= az) {
        return (point3D.y > 0) ? Vec3{0, 1, 0} : Vec3{0, -1, 0};
    }
    return (point3D.z > 0) ? Vec3{0, 0, 1} : Vec3{0, 0, -1};
}

std::vector<Vec2> OcctSurfaceMapper::batchTo2D(const std::vector<Vec3>& points) const {
    std::vector<Vec2> result;
    result.reserve(points.size());
    for (const auto& p : points) result.push_back(to2D(p));
    return result;
}

std::vector<Vec3> OcctSurfaceMapper::batchTo3D(const std::vector<Vec2>& points) const {
    std::vector<Vec3> result;
    result.reserve(points.size());
    for (const auto& p : points) result.push_back(to3D(p));
    return result;
}

double OcctSurfaceMapper::perimeter() const { return profile_.perimeter(); }
double OcctSurfaceMapper::tubeLength() const { return profile_.length; }

// --- Cylinder mapping ---
// Coordinate convention: tube axis = X, cross-section in YZ plane
// Angle measured from +Y axis toward +Z (right-hand around X)
// Seam at seamAngleRad_

Vec2 OcctSurfaceMapper::cylinderTo2D(const Vec3& p) const {
    double R = profile_.outerRadius;
    double angle = std::atan2(p.z, p.y);
    angle -= seamAngleRad_;
    while (angle < 0) angle += 2.0 * M_PI;
    while (angle >= 2.0 * M_PI) angle -= 2.0 * M_PI;

    return {p.x, angle * R};
}

Vec3 OcctSurfaceMapper::cylinderTo3D(const Vec2& p) const {
    double R = profile_.outerRadius;
    double angle = p.y / R + seamAngleRad_;

    return {p.x, R * std::cos(angle), R * std::sin(angle)};
}

// --- Rectangular tube mapping ---
// Cross-section layout (seam at bottom-left corner when seamAngle=0):
// Unwrap order: bottom → right → top → left (with corners if cornerRadius > 0)
// Y-axis in 2D = arc length around perimeter starting from seam

void OcctSurfaceMapper::precomputeRectArcs() {
    halfW_ = profile_.width / 2.0;
    halfH_ = profile_.height / 2.0;
    double r = profile_.cornerRadius;

    segments_.clear();

    if (r <= 0.0) {
        // No corners: 4 flat faces
        double w = profile_.width;
        double h = profile_.height;
        double arc = 0.0;

        // Bottom: y=-halfH, z from -halfW to +halfW
        segments_.push_back({arc, arc + w, false, 0});
        arc += w;
        // Right: z=+halfW, y from -halfH to +halfH
        segments_.push_back({arc, arc + h, false, 1});
        arc += h;
        // Top: y=+halfH, z from +halfW to -halfW
        segments_.push_back({arc, arc + w, false, 2});
        arc += w;
        // Left: z=-halfW, y from +halfH to -halfH
        segments_.push_back({arc, arc + h, false, 3});
    } else {
        // With corners: 4 flat faces + 4 quarter-circle corners
        double flatW = profile_.width - 2.0 * r;
        double flatH = profile_.height - 2.0 * r;
        double cornerArc = M_PI * r / 2.0;
        double arc = 0.0;

        // Bottom flat
        segments_.push_back({arc, arc + flatW, false, 0});
        arc += flatW;
        // Bottom-right corner
        segments_.push_back({arc, arc + cornerArc, true, 0});
        arc += cornerArc;
        // Right flat
        segments_.push_back({arc, arc + flatH, false, 1});
        arc += flatH;
        // Top-right corner
        segments_.push_back({arc, arc + cornerArc, true, 1});
        arc += cornerArc;
        // Top flat
        segments_.push_back({arc, arc + flatW, false, 2});
        arc += flatW;
        // Top-left corner
        segments_.push_back({arc, arc + cornerArc, true, 2});
        arc += cornerArc;
        // Left flat
        segments_.push_back({arc, arc + flatH, false, 3});
        arc += flatH;
        // Bottom-left corner
        segments_.push_back({arc, arc + cornerArc, true, 3});
    }
}

Vec2 OcctSurfaceMapper::rectTo2D(const Vec3& p) const {
    double hw = halfW_;
    double hh = halfH_;
    double r = profile_.cornerRadius;
    double perim = profile_.perimeter();

    double arcY = 0.0;

    if (r <= 0.0) {
        // No corners — classify by which face the point is on
        double py = p.y;
        double pz = p.z;

        // Determine dominant face by proximity
        double distBottom = std::abs(py - (-hh));
        double distRight  = std::abs(pz - hw);
        double distTop    = std::abs(py - hh);
        double distLeft   = std::abs(pz - (-hw));

        double minDist = std::min({distBottom, distRight, distTop, distLeft});

        if (minDist == distBottom) {
            // Bottom face: z goes from -hw to +hw
            double t = (pz + hw) / profile_.width;
            arcY = t * profile_.width;
        } else if (minDist == distRight) {
            // Right face: y goes from -hh to +hh
            double t = (py + hh) / profile_.height;
            arcY = profile_.width + t * profile_.height;
        } else if (minDist == distTop) {
            // Top face: z goes from +hw to -hw (reversed)
            double t = (hw - pz) / profile_.width;
            arcY = profile_.width + profile_.height + t * profile_.width;
        } else {
            // Left face: y goes from +hh to -hh (reversed)
            double t = (hh - py) / profile_.height;
            arcY = 2.0 * profile_.width + profile_.height + t * profile_.height;
        }
    } else {
        // With corners — determine which segment
        double py = p.y;
        double pz = p.z;
        double flatW = profile_.width - 2.0 * r;
        double flatH = profile_.height - 2.0 * r;
        double innerHW = hw - r;
        double innerHH = hh - r;

        // Check corners first (point in corner region if both |y|-innerHH > 0 and |z|-innerHW > 0)
        bool inCornerY = std::abs(py) > innerHH;
        bool inCornerZ = std::abs(pz) > innerHW;

        if (inCornerY && inCornerZ) {
            // Corner region — find which corner
            double cy = (py > 0) ? innerHH : -innerHH;
            double cz = (pz > 0) ? innerHW : -innerHW;
            double angle = std::atan2(py - cy, pz - cz);

            int cornerIdx;
            double baseArc;
            if (py < 0 && pz > 0) { cornerIdx = 0; baseArc = flatW; }
            else if (py > 0 && pz > 0) { cornerIdx = 1; baseArc = flatW + M_PI * r / 2.0 + flatH; }
            else if (py > 0 && pz < 0) { cornerIdx = 2; baseArc = flatW + M_PI * r + flatH + flatW; }
            else { cornerIdx = 3; baseArc = flatW + 1.5 * M_PI * r + 2.0 * flatH + flatW; }

            // Normalize angle within corner
            double cornerAngle;
            switch (cornerIdx) {
                case 0: cornerAngle = std::atan2(-(py - (-innerHH)), pz - innerHW); break;
                case 1: cornerAngle = std::atan2(pz - innerHW, py - innerHH); break;
                case 2: cornerAngle = std::atan2(py - innerHH, -(pz - (-innerHW))); break;
                default: cornerAngle = std::atan2(-(pz - (-innerHW)), -(py - (-innerHH))); break;
            }
            if (cornerAngle < 0) cornerAngle += 2.0 * M_PI;
            cornerAngle = std::clamp(cornerAngle, 0.0, M_PI / 2.0);

            arcY = baseArc + cornerAngle * r;
        } else {
            // Flat face
            double distBottom = std::abs(py - (-hh));
            double distRight  = std::abs(pz - hw);
            double distTop    = std::abs(py - hh);
            double distLeft   = std::abs(pz - (-hw));
            double minDist = std::min({distBottom, distRight, distTop, distLeft});

            double cornerArc = M_PI * r / 2.0;

            if (minDist == distBottom) {
                double t = (pz + innerHW) / flatW;
                arcY = std::clamp(t, 0.0, 1.0) * flatW;
            } else if (minDist == distRight) {
                double t = (py + innerHH) / flatH;
                arcY = flatW + cornerArc + std::clamp(t, 0.0, 1.0) * flatH;
            } else if (minDist == distTop) {
                double t = (innerHW - pz) / flatW;
                arcY = flatW + cornerArc + flatH + cornerArc + std::clamp(t, 0.0, 1.0) * flatW;
            } else {
                double t = (innerHH - py) / flatH;
                arcY = flatW + cornerArc + flatH + cornerArc + flatW + cornerArc + std::clamp(t, 0.0, 1.0) * flatH;
            }
        }
    }

    // Wrap arcY to [0, perimeter)
    while (arcY < 0) arcY += perim;
    while (arcY >= perim) arcY -= perim;

    return {p.x, arcY};
}

Vec3 OcctSurfaceMapper::rectTo3D(const Vec2& p) const {
    double hw = halfW_;
    double hh = halfH_;
    double r = profile_.cornerRadius;
    double perim = profile_.perimeter();

    double arcY = p.y;
    while (arcY < 0) arcY += perim;
    while (arcY >= perim) arcY -= perim;

    double py = 0.0, pz = 0.0;

    if (r <= 0.0) {
        double w = profile_.width;
        double h = profile_.height;

        if (arcY < w) {
            // Bottom face
            pz = -hw + arcY;
            py = -hh;
        } else if (arcY < w + h) {
            // Right face
            pz = hw;
            py = -hh + (arcY - w);
        } else if (arcY < 2 * w + h) {
            // Top face
            pz = hw - (arcY - w - h);
            py = hh;
        } else {
            // Left face
            pz = -hw;
            py = hh - (arcY - 2 * w - h);
        }
    } else {
        double flatW = profile_.width - 2.0 * r;
        double flatH = profile_.height - 2.0 * r;
        double cornerArc = M_PI * r / 2.0;
        double innerHW = hw - r;
        double innerHH = hh - r;

        double remaining = arcY;

        // Bottom flat
        if (remaining < flatW) {
            pz = -innerHW + remaining;
            py = -hh;
            return {p.x, py, pz};
        }
        remaining -= flatW;

        // Bottom-right corner
        if (remaining < cornerArc) {
            double angle = remaining / r;
            pz = innerHW + r * std::sin(angle);
            py = -innerHH - r * std::cos(angle);
            return {p.x, py, pz};
        }
        remaining -= cornerArc;

        // Right flat
        if (remaining < flatH) {
            pz = hw;
            py = -innerHH + remaining;
            return {p.x, py, pz};
        }
        remaining -= flatH;

        // Top-right corner
        if (remaining < cornerArc) {
            double angle = remaining / r;
            pz = innerHW + r * std::cos(angle);
            py = innerHH + r * std::sin(angle);
            return {p.x, py, pz};
        }
        remaining -= cornerArc;

        // Top flat
        if (remaining < flatW) {
            pz = innerHW - remaining;
            py = hh;
            return {p.x, py, pz};
        }
        remaining -= flatW;

        // Top-left corner
        if (remaining < cornerArc) {
            double angle = remaining / r;
            pz = -innerHW - r * std::sin(angle);
            py = innerHH + r * std::cos(angle);
            return {p.x, py, pz};
        }
        remaining -= cornerArc;

        // Left flat
        if (remaining < flatH) {
            pz = -hw;
            py = innerHH - remaining;
            return {p.x, py, pz};
        }
        remaining -= flatH;

        // Bottom-left corner
        {
            double angle = remaining / r;
            pz = -innerHW - r * std::cos(angle);
            py = -innerHH - r * std::sin(angle);
        }
    }

    return {p.x, py, pz};
}

} // namespace ltc
