#include "CompensationStage.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

CompensationOutput CompensationStage::execute(const ToolpathSet& rawPaths,
                                               const FeatureList& features,
                                               const ProcessParams& params,
                                               const TubeProfile& profile,
                                               ICurveOperations& curveOps) {
    CompensationOutput output;

    for (const auto& raw : rawPaths.paths) {
        const CutFeature* feature = features.findById(raw.featureId);
        if (!feature || !feature->enabled) {
            if (!feature)
                output.warnings.push_back("Feature " + std::to_string(raw.featureId) + " not found");
            output.compensatedPaths.paths.push_back(raw);
            continue;
        }

        auto compensated = compensatePath(raw, *feature, params, profile,
                                           curveOps, output.warnings);
        output.compensatedPaths.paths.push_back(compensated);
    }

    output.success = true;
    return output;
}

Toolpath CompensationStage::compensatePath(const Toolpath& raw,
                                            const CutFeature& feature,
                                            const ProcessParams& params,
                                            const TubeProfile& profile,
                                            ICurveOperations& curveOps,
                                            std::vector<std::string>& warnings) {
    Toolpath result = raw;

    // Skip compensation for engrave/mark
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark) {
        result.isCompensated = false;
        return result;
    }

    // Apply kerf offset directly to the already-normalized CLPoints from ToolpathStage.
    // ToolpathStage ensures CW direction → "left of tangent" = inward (waste side).
    // Offset each point perpendicular to local cutting direction by kerf/2.
    if (feature.isClosed && result.points.size() >= 3) {
        OffsetSide side = OffsetSide::Left;
        if (!params.kerf.autoDirection) {
            side = params.kerf.defaultSide;
        }

        double offsetDist = params.kerf.width / 2.0;
        if (side == OffsetSide::Right) offsetDist = -offsetDist;
        if (side == OffsetSide::None) offsetDist = 0.0;

        if (std::abs(offsetDist) > 1e-9) {
            double perim = profile.perimeter();
            size_t n = result.points.size();

            // Remove closing point if present (last == first) — offset as pure loop
            bool hadClose = false;
            if (n >= 3 && std::abs(result.points.back().x - result.points.front().x) < 0.001 &&
                std::abs(result.points.back().a - result.points.front().a) < 0.001) {
                result.points.pop_back();
                n = result.points.size();
                hadClose = true;
            }
            if (n < 3) { return result; }

            // Work in UV space (x, a_as_arc_length)
            std::vector<Vec2> uvPts;
            uvPts.reserve(n);
            for (const auto& cl : result.points) {
                uvPts.push_back({cl.x, cl.a / 360.0 * perim});
            }

            // Offset each point along local left normal
            std::vector<Vec2> offsetPts;
            offsetPts.reserve(n);
            for (size_t i = 0; i < n; i++) {
                size_t prev = (i == 0) ? n - 1 : i - 1;
                size_t next = (i + 1) % n;

                Vec2 d1 = (uvPts[i] - uvPts[prev]).normalized();
                Vec2 d2 = (uvPts[next] - uvPts[i]).normalized();
                Vec2 n1{-d1.y, d1.x};  // left normal
                Vec2 n2{-d2.y, d2.x};
                Vec2 avgN = (n1 + n2).normalized();
                double dot = n1.dot(avgN);
                if (std::abs(dot) < 0.1) dot = 1.0;

                offsetPts.push_back(uvPts[i] + avgN * (offsetDist / dot));
            }

            // Write back to CLPoints
            for (size_t i = 0; i < n; i++) {
                result.points[i].x = offsetPts[i].x;
                result.points[i].a = offsetPts[i].y / perim * 360.0;
            }

            // Re-add closing point if we removed one
            if (hadClose && !result.points.empty()) {
                CLPoint closePoint = result.points.front();
                closePoint.pointType = CLPoint::Cut;
                result.points.push_back(closePoint);
            }

            result.isCompensated = true;
        }
    }

    // Add lead-in/out
    if (feature.isClosed && result.points.size() >= 3) {
        addLeadIn(result, feature, params.leadInOut, profile, curveOps);
        // Lead-out (overcut) only for holes/cutouts, not end cuts
        if (feature.type != FeatureType::CopeCut &&
            feature.type != FeatureType::StraightEndCut &&
            feature.type != FeatureType::AngledEndCut) {
            addLeadOut(result, params.leadInOut, profile);
        }
    }

    return result;
}

void CompensationStage::addLeadIn(Toolpath& path, const CutFeature& feature,
                                   const LeadInOutParams& leadParams,
                                   const TubeProfile& profile,
                                   ICurveOperations& /*curveOps*/) {
    if (leadParams.leadInType == LeadInOutParams::None) return;
    if (path.points.size() < 2) return;

    // Skip lead-in for non-through features
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark) return;

    double perim = profile.perimeter();
    Vec2 entry{path.points[0].x, path.points[0].a / 360.0 * perim};
    Vec2 next{path.points[1].x, path.points[1].a / 360.0 * perim};
    Vec2 tangent = (next - entry).normalized();

    // Lead-in = perpendicular line from pierce point to entry point.
    // ToolpathStage normalizes all contours to CW → left of tangent = inward.
    // Determine direction from user setting (cutSide):
    Vec2 leftNormal{-tangent.y, tangent.x};  // inward for CW contour

    bool pierceInside = true;  // default
    if (leadParams.cutSide == CutSide::Inner) {
        pierceInside = true;
    } else if (leadParams.cutSide == CutSide::Outer) {
        pierceInside = false;
    } else {  // Auto — decide based on feature type
        if (feature.type == FeatureType::CopeCut ||
            feature.type == FeatureType::StraightEndCut ||
            feature.type == FeatureType::AngledEndCut) {
            pierceInside = false;
        }
    }

    Vec2 normal = pierceInside ? leftNormal : Vec2{-leftNormal.x, -leftNormal.y};

    double leadLength = leadParams.leadInLength;
    Vec2 piercePoint = entry + normal * leadLength;

    // Lead-in: pierce → entry (2 points, straight line perpendicular to contour)
    CLPoint pierceCL;
    pierceCL.x = piercePoint.x;
    pierceCL.a = piercePoint.y / perim * 360.0;
    pierceCL.feedrate = path.points[0].feedrate * 0.5;
    pierceCL.power = path.points[0].power;
    pierceCL.pointType = CLPoint::Pierce;

    CLPoint leadEndCL;
    leadEndCL.x = entry.x;
    leadEndCL.a = entry.y / perim * 360.0;
    leadEndCL.feedrate = path.points[0].feedrate * 0.5;
    leadEndCL.power = path.points[0].power;
    leadEndCL.pointType = CLPoint::LeadIn;

    path.points.insert(path.points.begin(), {pierceCL, leadEndCL});
    path.hasLeadIn = true;
}

void CompensationStage::addLeadOut(Toolpath& path, const LeadInOutParams& leadParams,
                                    const TubeProfile& profile) {
    if (leadParams.overcut <= 0) return;
    if (path.points.size() < 3) return;

    double R = profile.outerRadius;

    int cutStart = 0;
    for (int i = 0; i < static_cast<int>(path.points.size()); i++) {
        if (path.points[i].pointType == CLPoint::Cut) {
            cutStart = i;
            break;
        }
    }

    double accumulated = 0;
    int idx = cutStart + 1;
    while (accumulated < leadParams.overcut && idx < static_cast<int>(path.points.size())) {
        double dx = path.points[idx].x - path.points[idx-1].x;
        double da = (path.points[idx].a - path.points[idx-1].a) * M_PI / 180.0 * R;
        accumulated += std::sqrt(dx*dx + da*da);

        CLPoint pt = path.points[idx];
        pt.pointType = CLPoint::LeadOut;
        path.points.push_back(pt);
        idx++;
    }
    path.hasLeadOut = true;
}

} // namespace ltc
