#pragma once

#include <optional>
#include <string>
#include <variant>
#include <core/math_types.h>

namespace ltc {
enum class CamPathIssue {
    InvalidGeometry, UnsupportedProducer, InvalidNormal, InvalidArc,
    MissingPath, StaleInput, InvalidIdentity, LimitExceeded, Cancelled
};
struct CamPathError {
    CamPathIssue code;
    std::string path, message;
};
enum class CamFace { Bottom, Right, Top, Left, Web };
struct ChartPoint {
    double xMm = 0, sMm = 0;
};
struct SurfaceNode {
    ChartPoint chart;
    Vec3 normalLocal;
    std::optional<CamFace> face;
};
struct ChartLine {
    SurfaceNode start, end;
};
struct ChartArc {
    SurfaceNode start, end;
    ChartPoint center;
    double radiusMm = 0, sweepDeg = 0;
};
using ChartCurve = std::variant<ChartLine, ChartArc>;
} // namespace ltc
