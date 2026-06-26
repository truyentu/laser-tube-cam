#include "ToolpathStage.h"
#include "DirectionAssigner.h"
#include "StartPointSelector.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

ToolpathStageOutput ToolpathStage::execute(const FeatureList& features,
                                            const TubeProfile& profile,
                                            const ProcessParams& params,
                                            ISurfaceMapper& /*mapper*/) {
    return execute(features, profile, params);
}

ToolpathStageOutput ToolpathStage::execute(const FeatureList& features,
                                            const TubeProfile& profile,
                                            const ProcessParams& params) {
    ToolpathStageOutput output;

    if (features.features.empty()) {
        output.success = false;
        output.errorMessage = "No features to generate toolpath";
        return output;
    }

    for (const auto& feature : features.features) {
        if (!feature.enabled) continue;  // skip disabled features

        if (feature.boundary2D.points.empty()) {
            output.warnings.push_back("Feature " + std::to_string(feature.id) +
                " has no boundary2D — skipped");
            continue;
        }

        const CuttingParams& cutParams =
            (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark)
            ? params.engrave : params.cutting;

        auto path = generateToolpath(feature, profile, cutParams);
        output.toolpaths.paths.push_back(path);
    }

    output.success = true;
    return output;
}

Toolpath ToolpathStage::generateToolpath(const CutFeature& feature,
                                          const TubeProfile& profile,
                                          const CuttingParams& cutParams) {
    DirectionAssigner dirAssigner;
    StartPointSelector startSelector;

    // Copy boundary2D and fix direction
    Contour2D contour = feature.boundary2D;
    ContourDirection desired = dirAssigner.desiredDirection(feature);
    dirAssigner.ensureDirection(contour, desired);

    // Select start point and rotate
    if (contour.isClosed && contour.points.size() >= 3) {
        const Vec2* prevEnd = feature.hasPrevFeatureEnd ? &feature.prevFeatureEndUV : nullptr;
        int startIdx = startSelector.selectStartPoint(contour, profile, prevEnd, 8.0);
        if (startIdx > 0) {
            std::rotate(contour.points.begin(),
                        contour.points.begin() + startIdx,
                        contour.points.end());
        }
    }

    // Convert to CLPoints
    CLPoint::PointType ptType = (feature.type == FeatureType::Engrave)
        ? CLPoint::Engrave : CLPoint::Cut;

    auto points = contourToCLPoints(contour, profile, ptType,
                                     cutParams.feedrate, cutParams.power);

    // Close contour — A must be continuous with last point
    if (feature.isClosed && !points.empty()) {
        CLPoint closePoint = points.front();
        closePoint.pointType = CLPoint::Cut;
        double delta = closePoint.a - points.back().a;
        while (delta >  180.0) delta -= 360.0;
        while (delta < -180.0) delta += 360.0;
        closePoint.a = points.back().a + delta;
        points.push_back(closePoint);
    }

    Toolpath path;
    path.featureId = feature.id;
    path.points = points;

    // Compute total length
    double len = 0;
    for (size_t i = 1; i < points.size(); i++) {
        double dx = points[i].x - points[i-1].x;
        double da = (points[i].a - points[i-1].a) * M_PI / 180.0 * profile.outerRadius;
        len += std::sqrt(dx * dx + da * da);
    }
    path.totalLength = len;
    path.estimatedTime = (cutParams.feedrate > 0) ? (len / cutParams.feedrate * 60.0) : 0;

    return path;
}

std::vector<CLPoint> ToolpathStage::contourToCLPoints(const Contour2D& contour,
                                                       const TubeProfile& profile,
                                                       CLPoint::PointType type,
                                                       double feedrate, double power) {
    std::vector<CLPoint> points;
    points.reserve(contour.points.size());

    double perimeter = profile.perimeter();
    double prevA = 0.0;
    bool first = true;

    for (const auto& p : contour.points) {
        CLPoint cl;
        cl.x = p.x;
        double rawA = p.y / perimeter * 360.0;
        if (first) {
            cl.a = rawA;
            prevA = rawA;
            first = false;
        } else {
            double delta = rawA - prevA;
            while (delta >  180.0) delta -= 360.0;
            while (delta < -180.0) delta += 360.0;
            cl.a = prevA + delta;
            prevA = cl.a;
        }
        cl.feedrate = feedrate;
        cl.power = power;
        cl.pointType = type;
        points.push_back(cl);
    }
    return points;
}

} // namespace ltc
