#pragma once

#include <cmath>
#include <numbers>
#include <core/cam_path.h>
#include <core/cam_profile.h>

namespace ltc::g4test {
inline CamProfile roundProfile() {
    CamProfile p;
    p.diameterMm = 50;
    p.lengthMm = 200;
    p.wallMm = 2;
    return p;
}
inline CamProfile rectangleProfile() {
    auto p = roundProfile();
    p.kind = CamProfileKind::Rectangle;
    p.diameterMm = 0;
    p.widthMm = 60;
    p.heightMm = 40;
    return p;
}
inline SurfaceNode roundNode(double x, double s) {
    return {{x, s}, {0, std::cos(s / 25), std::sin(s / 25)}, std::nullopt};
}
inline SurfaceNode bottomNode(double x, double s) {
    return {{x, s}, {0, -1, 0}, CamFace::Bottom};
}
inline ChartArc quarterArc() {
    return {roundNode(15, 20), roundNode(10, 25), {10, 20}, 5, 90};
}
inline constexpr double roundPerimeter = 50 * std::numbers::pi;
} // namespace ltc::g4test
