#include "SourceEntityCurves.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace ltc {
std::vector<SourceCurve> entitySourceCurves(const DxfEntity &e, const std::string &fallback,
                                            bool decodeBulgedPolylines) {
    const auto key = e.sourceKey.empty() ? fallback : e.sourceKey;
    if (e.points.size() < 2) return {};
    if (e.hasBulge && (!decodeBulgedPolylines || e.type != DxfEntityType::LWPolyline || e.rawVertices.size() < 2)) {
        return {};
    }
    if (e.type == DxfEntityType::Arc || e.type == DxfEntityType::Circle) {
        if (!std::isfinite(e.radius) || e.radius <= 0) return {};
        double sweep = e.type == DxfEntityType::Circle ? 360 : e.endAngle - e.startAngle;
        if (sweep <= 0) sweep += 360;
        const auto end = e.type == DxfEntityType::Circle ? e.points.front() : e.points.back();
        return {{key, e.layer, SourceArc2D{e.points.front(), end, e.center, e.radius, sweep}}};
    }
    if (e.type == DxfEntityType::LWPolyline && e.hasBulge && decodeBulgedPolylines) {
        std::vector<SourceCurve> curves;
        const std::size_t n = e.rawVertices.size();
        const std::size_t segCount = e.isClosedPolyline ? n : (n - 1);
        for (std::size_t i = 0; i < segCount; ++i) {
            const Vec2 p0 = e.rawVertices[i];
            const Vec2 p1 = e.rawVertices[(i + 1) % n];
            const double b = (i < e.vertexBulges.size()) ? e.vertexBulges[i] : 0.0;
            const double dx = p1.x - p0.x;
            const double dy = p1.y - p0.y;
            const double chord = std::hypot(dx, dy);
            if (!std::isfinite(chord) || !std::isfinite(b)) return {};
            if (chord <= 1e-9) continue;
            const std::string segKey = key + (segCount > 1 ? "/segment:" + std::to_string(i + 1) : "");
            if (std::abs(b) <= 1e-12) {
                curves.push_back({segKey, e.layer, SourceLine2D{p0, p1}});
            } else {
                const double theta = 4.0 * std::atan(b);
                const double r = chord * (1.0 + b * b) / (4.0 * std::abs(b));
                const double cotHalf = (1.0 - b * b) / (2.0 * b);
                const double nx = -dy / chord;
                const double ny = dx / chord;
                const Vec2 center{0.5 * (p0.x + p1.x) + cotHalf * 0.5 * chord * nx,
                                  0.5 * (p0.y + p1.y) + cotHalf * 0.5 * chord * ny};
                const double sweepDeg = theta * 180.0 / std::acos(-1.0);
                if (!std::isfinite(r) || r <= 0.0 || !std::isfinite(sweepDeg) || std::abs(sweepDeg) >= 360.0) {
                    return {};
                }
                curves.push_back({segKey, e.layer, SourceArc2D{p0, p1, center, r, sweepDeg}});
            }
        }
        return curves;
    }
    if (e.type != DxfEntityType::Line && e.type != DxfEntityType::LWPolyline) return {};
    std::vector<SourceCurve> curves;
    for (std::size_t i = 1; i < e.points.size(); ++i)
        curves.push_back({key + (e.points.size() > 2 ? "/segment:" + std::to_string(i) : ""),
                          e.layer, SourceLine2D{e.points[i - 1], e.points[i]}});
    return curves;
}

SourceCurve reversedSourceCurve(SourceCurve curve) {
    std::visit([](auto &geometry) {
        if constexpr (requires {geometry.start; geometry.end;}) {
            std::swap(geometry.start, geometry.end);
            if constexpr (requires {geometry.sweepDeg;}) geometry.sweepDeg = -geometry.sweepDeg;
        } else {
            std::reverse(geometry.samples.begin(), geometry.samples.end());
            std::reverse(geometry.parameters.begin(), geometry.parameters.end());
        }
    }, curve.geometry);
    return curve;
}
} // namespace ltc
