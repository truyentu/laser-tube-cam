#include "cam_path_validation.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <type_traits>
#include <utility>
#include <core/cam_surface.h>
#include <core/tolerances.h>

namespace ltc {
namespace {
using Check = Result<bool, CamPathError>;
Check fail(CamPathIssue code, std::string path, const char *message) {
    return Check::err({code, std::move(path), message});
}

Check validateNode(const CamProfile &p, const SurfaceNode &node, const char *path) {
    const auto expected = evaluateCamSurface(p, node.chart, node.face);
    if (expected.isErr()) {
        auto e = expected.error();
        if (e.path.starts_with("/point")) e.path = std::string(path) + e.path.substr(6);
        return Check::err(std::move(e));
    }
    if (camHasSharpCorners(p) && !node.face)
        return fail(CamPathIssue::InvalidGeometry, std::string(path) + "/face", "Rectangular nodes require explicit face identity");
    const auto &n = node.normalLocal;
    const double magnitude = std::hypot(n.x, n.y, n.z);
    if (!std::isfinite(magnitude) || std::abs(n.x)>=1e-9 || std::abs(magnitude - 1) > tol::unitNormal ||
        1 - n.dot(expected.value().normal) > tol::parallel)
        return fail(CamPathIssue::InvalidNormal, std::string(path) + "/normalLocal", "Normal must be a finite outward unit surface normal");
    return Check::ok(true);
}

Check validateArc(const ChartArc &arc) {
    if (!std::isfinite(arc.center.xMm) || !std::isfinite(arc.center.sMm) ||
        !std::isfinite(arc.radiusMm) || !std::isfinite(arc.sweepDeg) || arc.radiusMm <= 0 ||
        std::abs(arc.sweepDeg) <= tol::angleDeg || arc.sweepDeg <= -360 || arc.sweepDeg > 360)
        return fail(CamPathIssue::InvalidArc, "/curve", "Invalid arc center, positive radius or canonical signed sweep");
    const double dx = arc.start.chart.xMm - arc.center.xMm;
    const double ds = arc.start.chart.sMm - arc.center.sMm;
    const double startRadius = std::hypot(dx, ds);
    const double endRadius = std::hypot(arc.end.chart.xMm - arc.center.xMm,
        arc.end.chart.sMm - arc.center.sMm);
    // An endpoint at the center has no radial direction, regardless of tolerance.
    if (!std::isfinite(startRadius) || !std::isfinite(endRadius) || startRadius <= 0 || endRadius <= 0 ||
        std::abs(startRadius - arc.radiusMm) > tol::roundTrip ||
        std::abs(endRadius - arc.radiusMm) > tol::roundTrip)
        return fail(CamPathIssue::InvalidArc, "/curve/radiusMm", "Arc endpoints must lie on the declared chart circle");
    const double radians = arc.sweepDeg / 180 * std::numbers::pi;
    const double x = arc.center.xMm + dx * std::cos(radians) - ds * std::sin(radians);
    const double s = arc.center.sMm + dx * std::sin(radians) + ds * std::cos(radians);
    const double error = std::hypot(x - arc.end.chart.xMm, s - arc.end.chart.sMm);
    if (!std::isfinite(error) || error > tol::roundTrip)
        return fail(CamPathIssue::InvalidArc, "/curve/end", "Arc end disagrees with signed sweep and unwrapped coordinates");
    return Check::ok(true);
}

bool onSweep(double angle, double start, double sweep) {
    const double turn = 2 * std::numbers::pi;
    double delta = std::fmod(sweep > 0 ? angle - start : start - angle, turn);
    if (delta < 0) delta += turn;
    return delta <= std::abs(sweep) + tol::angleDeg / 180 * std::numbers::pi;
}

std::pair<double, double> arcSRange(const ChartArc &arc) {
    double minimum = std::min(arc.start.chart.sMm, arc.end.chart.sMm);
    double maximum = std::max(arc.start.chart.sMm, arc.end.chart.sMm);
    const double start = std::atan2(arc.start.chart.sMm - arc.center.sMm,
        arc.start.chart.xMm - arc.center.xMm);
    const double sweep = arc.sweepDeg / 180 * std::numbers::pi;
    if (onSweep(std::numbers::pi / 2, start, sweep))
        maximum = std::max(maximum, arc.center.sMm + arc.radiusMm);
    if (onSweep(-std::numbers::pi / 2, start, sweep))
        minimum = std::min(minimum, arc.center.sMm - arc.radiusMm);
    return {minimum, maximum};
}

Check rectangleRange(const CamProfile &p, const SurfaceNode &start, const SurfaceNode &end,
                      std::pair<double, double> range) {
    if (start.face != end.face)
        return fail(CamPathIssue::InvalidGeometry, "/curve/face", "Split primitives at sharp face transitions");
    if(camIsOpenProfile(p)) {
        const auto [lo,hi]=camOpenFaceStockInterval(p,*start.face);
        if(!std::isfinite(range.first) || !std::isfinite(range.second) ||
           range.first<lo-tol::roundTrip || range.second>hi+tol::roundTrip)
            return fail(CamPathIssue::InvalidGeometry,"/curve/face","Open curve must remain on its non-periodic face");
        return Check::ok(true);
    }
    const double perimeter = 2 * (p.widthMm + p.heightMm);
    const std::array<double, 5> bounds{0, p.widthMm, p.widthMm + p.heightMm,
        2 * p.widthMm + p.heightMm, perimeter};
    const auto face = static_cast<std::size_t>(*start.face);
    const double winding = std::floor((start.chart.sMm - bounds[face] + tol::roundTrip) / perimeter);
    const double lower = bounds[face] + winding * perimeter;
    const double upper = bounds[face + 1] + winding * perimeter;
    if (!std::isfinite(range.first) || !std::isfinite(range.second) ||
        !std::isfinite(lower) || !std::isfinite(upper) ||
        range.first < lower - tol::roundTrip || range.second > upper + tol::roundTrip)
        return fail(CamPathIssue::InvalidGeometry, "/curve/face", "Entire primitive must stay within one unwrapped face interval");
    return Check::ok(true);
}
} // namespace

Result<bool, CamPathError> validateChartCurve(const CamProfile &p, const ChartCurve &curve) {
    return std::visit([&](const auto &primitive) -> Check {
        const auto start = validateNode(p, primitive.start, "/curve/start");
        if (start.isErr()) return start;
        const auto end = validateNode(p, primitive.end, "/curve/end");
        if (end.isErr()) return end;
        std::pair<double, double> range;
        if constexpr (std::is_same_v<std::decay_t<decltype(primitive)>, ChartArc>) {
            const auto arc = validateArc(primitive);
            if (arc.isErr()) return arc;
            range = arcSRange(primitive);
        } else {
            const double length = std::hypot(primitive.end.chart.xMm - primitive.start.chart.xMm,
                primitive.end.chart.sMm - primitive.start.chart.sMm);
            if (!std::isfinite(length) || length <= tol::coincident)
                return fail(CamPathIssue::InvalidGeometry, "/curve", "Line must have finite nondegenerate chart length");
            range = {std::min(primitive.start.chart.sMm, primitive.end.chart.sMm),
                std::max(primitive.start.chart.sMm, primitive.end.chart.sMm)};
        }
        if (camHasSharpCorners(p))
            return rectangleRange(p, primitive.start, primitive.end, range);
        return Check::ok(true);
    }, curve);
}
} // namespace ltc
