#include "cam_path_sampling.h"

#include "cam_path_validation.h"
#include "tolerances.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace ltc {
namespace {
constexpr std::size_t kExpansionLimit = 1000000;

CamPathError error(CamPathIssue code, const char *path, const char *message) {
    return {code, path, message};
}

Result<std::size_t, CamPathError> checkedSubdivisions(
    const CamProfile &profile, const CamPathSegment &segment, LayerIntent intent,
    std::size_t maxSamples) {
    using Out = Result<std::size_t, CamPathError>;
    const auto valid = validateChartCurve(profile, segment.curve);
    if (valid.isErr()) return Out::err(valid.error());
    double speed = 0.0, acceleration = 0.0;
    double transverseSpeed = 0.0;
    std::visit([&](const auto &curve) {
        if constexpr (requires { curve.radiusMm; }) {
            const double omega = std::abs(curve.sweepDeg) * std::numbers::pi / 180.0;
            speed = curve.radiusMm * omega;
            transverseSpeed = speed;
            acceleration = speed * omega;
            acceleration += speed * speed / (curve.radiusMm * curve.radiusMm);
        } else {
            speed = std::hypot(curve.end.chart.xMm - curve.start.chart.xMm,
                               curve.end.chart.sMm - curve.start.chart.sMm);
            transverseSpeed = camIsOpenProfile(profile)
                ? std::abs(curve.end.chart.sMm - curve.start.chart.sMm)
                : speed;
        }
    }, segment.curve);
    acceleration += transverseSpeed * transverseSpeed * camSegmentTransverseCurvatureMax(profile, segment.curve);
    const double chord = intent == LayerIntent::Cut ? tol::chordCut : tol::chordEngrave;
    const double subdivisions = std::ceil(std::max({1.0, speed / tol::maxSegment,
        std::sqrt(acceleration / (8.0 * chord))}));
    if (!std::isfinite(subdivisions) || subdivisions < 1.0 ||
        subdivisions >= static_cast<double>(kExpansionLimit))
        return Out::err(error(CamPathIssue::LimitExceeded, "/segment",
                              "Segment sample expansion budget exceeded"));
    const auto n = static_cast<std::size_t>(subdivisions);
    if (n == std::numeric_limits<std::size_t>::max() || n + 1 > maxSamples)
        return Out::err(error(CamPathIssue::LimitExceeded, "/segment",
                              "Segment sample budget exceeded"));
    return Out::ok(n + 1);
}

ChartPoint chartAt(const ChartCurve &curve, double t) {
    return std::visit([&](const auto &primitive) -> ChartPoint {
        if (t <= 0.0) return primitive.start.chart;
        if (t >= 1.0) return primitive.end.chart;
        if constexpr (requires { primitive.radiusMm; }) {
            const double angle = primitive.sweepDeg * t * std::numbers::pi / 180.0;
            const double x = primitive.start.chart.xMm - primitive.center.xMm;
            const double s = primitive.start.chart.sMm - primitive.center.sMm;
            return {primitive.center.xMm + x * std::cos(angle) - s * std::sin(angle),
                    primitive.center.sMm + x * std::sin(angle) + s * std::cos(angle)};
        } else {
            return {std::lerp(primitive.start.chart.xMm, primitive.end.chart.xMm, t),
                    std::lerp(primitive.start.chart.sMm, primitive.end.chart.sMm, t)};
        }
    }, curve);
}
} // namespace

Result<std::size_t, CamPathError> countCamSegmentSamples(
    const CamProfile &profile, const CamPathSegment &segment, LayerIntent intent,
    std::size_t maxSamples) {
    return checkedSubdivisions(profile, segment, intent, maxSamples);
}

Result<CamSegmentSamples, CamPathError> sampleCamSegment(
    const CamProfile &profile, const CamPathSegment &segment, LayerIntent intent,
    std::size_t maxSamples) {
    using Out = Result<CamSegmentSamples, CamPathError>;
    const auto count = checkedSubdivisions(profile, segment, intent, maxSamples);
    if (count.isErr()) return Out::err(count.error());
    CamSegmentSamples output;
    output.nodes.reserve(count.value());
    for (std::size_t i = 0; i < count.value(); ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(count.value() - 1);
        const auto surface = evaluateCamSurface(profile, chartAt(segment.curve, t),
                                                std::visit([](const auto &curve) {
                                                    return curve.start.face;
                                                }, segment.curve));
        if (surface.isErr()) return Out::err(surface.error());
        output.nodes.push_back(surface.value());
    }
    return Out::ok(std::move(output));
}
} // namespace ltc
