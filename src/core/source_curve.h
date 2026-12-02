#pragma once

#include <optional>
#include <string>
#include <variant>
#include <vector>
#include <core/math_types.h>
#include <core/project_layers.h>
#include <core/cam_path.h>

namespace ltc {
struct SourceLine2D { Vec2 start, end; bool operator==(const SourceLine2D &) const = default; };
struct SourceArc2D {
    Vec2 start, end, center;
    double radiusMm = 0, sweepDeg = 0;
    // Exact copied-value identity for cache keys, not a geometric tolerance test.
    bool operator==(const SourceArc2D &) const = default;
};
// Actual normalized CAD edge samples; never an inferred analytic chart arc.
struct SourceEdge3D {
    std::vector<Vec3> samples;
    std::vector<double> parameters;
    double approximationBoundMm = 0;
    std::string curveKind;
    // Exact copied-value identity for cache keys, not a geometric tolerance test.
    bool operator==(const SourceEdge3D &) const = default;
};
struct SourceCurve {
    std::string sourceKey, layer;
    std::variant<SourceLine2D, SourceArc2D, SourceEdge3D> geometry;
    std::optional<CamFace> face;
    // Exact copied-value identity for cache keys, not a geometric tolerance test.
    bool operator==(const SourceCurve &) const = default;
};
struct SourceCurveChain {
    ContourRef contour;
    std::vector<SourceCurve> curves;
    std::optional<std::string> sourceDigest;
    std::vector<Vec2> innerWallProjection;
    // Exact copied-value identity for cache keys, not a geometric tolerance test.
    bool operator==(const SourceCurveChain &) const = default;
};
} // namespace ltc
