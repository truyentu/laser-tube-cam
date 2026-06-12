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
        if (!feature) {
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

    // Apply kerf offset to boundary2D, then regenerate CLPoints
    if (feature.boundary2D.isClosed && feature.boundary2D.points.size() >= 3) {
        OffsetSide side = OffsetSide::Left;
        if (!params.kerf.autoDirection) {
            side = params.kerf.defaultSide;
        }

        double offsetDist = params.kerf.width / 2.0;
        auto offsetContour = curveOps.offset(feature.boundary2D, offsetDist, side);

        if (offsetContour.points.size() >= 3) {
            double perim = profile.perimeter();
            result.points.clear();
            for (const auto& p : offsetContour.points) {
                CLPoint cl;
                cl.x = p.x;
                cl.a = p.y / perim * 360.0;
                cl.feedrate = raw.points.empty() ? 3000.0 : raw.points[0].feedrate;
                cl.power = raw.points.empty() ? 1000.0 : raw.points[0].power;
                cl.pointType = CLPoint::Cut;
                result.points.push_back(cl);
            }
            // Close
            if (!result.points.empty()) {
                result.points.push_back(result.points.front());
                result.points.back().pointType = CLPoint::Cut;
            }
            result.isCompensated = true;
        } else {
            warnings.push_back("Feature " + std::to_string(feature.id) +
                " too small for kerf offset");
        }
    }

    // Add lead-in/out
    if (feature.isClosed && result.points.size() >= 3) {
        addLeadIn(result, feature, params.leadInOut, profile, curveOps);
        addLeadOut(result, params.leadInOut);
    }

    return result;
}

void CompensationStage::addLeadIn(Toolpath& path, const CutFeature& /*feature*/,
                                   const LeadInOutParams& leadParams,
                                   const TubeProfile& profile,
                                   ICurveOperations& curveOps) {
    if (leadParams.leadInType == LeadInOutParams::None) return;
    if (path.points.size() < 2) return;

    double perim = profile.perimeter();
    Vec2 entry{path.points[0].x, path.points[0].a / 360.0 * perim};
    Vec2 next{path.points[1].x, path.points[1].a / 360.0 * perim};
    Vec2 tangent = (next - entry).normalized();

    std::vector<Vec2> leadPts;
    if (leadParams.leadInType == LeadInOutParams::Arc) {
        leadPts = curveOps.generateArcLeadIn(entry, tangent,
            leadParams.leadInRadius, 90.0);
    } else {
        leadPts = curveOps.generateLineLeadIn(entry, tangent,
            leadParams.leadInLength, leadParams.leadInAngle);
    }

    std::vector<CLPoint> leadCL;
    for (const auto& p : leadPts) {
        CLPoint cl;
        cl.x = p.x;
        cl.a = p.y / perim * 360.0;
        cl.feedrate = path.points[0].feedrate * 0.5;
        cl.power = path.points[0].power;
        cl.pointType = CLPoint::LeadIn;
        leadCL.push_back(cl);
    }

    if (!leadCL.empty()) {
        leadCL.front().pointType = CLPoint::Pierce;
    }

    path.points.insert(path.points.begin(), leadCL.begin(), leadCL.end());
    path.hasLeadIn = true;
}

void CompensationStage::addLeadOut(Toolpath& path, const LeadInOutParams& leadParams) {
    if (leadParams.overcut <= 0) return;
    if (path.points.size() < 3) return;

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
        double da = path.points[idx].a - path.points[idx-1].a;
        accumulated += std::sqrt(dx*dx + da*da);

        CLPoint pt = path.points[idx];
        pt.pointType = CLPoint::LeadOut;
        path.points.push_back(pt);
        idx++;
    }
    path.hasLeadOut = true;
}

} // namespace ltc
