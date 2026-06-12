#include "UnwrapStage.h"
#include <core/tolerances.h>
#include <cmath>
#include <algorithm>

namespace ltc {

UnwrapOutput UnwrapStage::execute(FeatureList& features, ISurfaceMapper& mapper,
                                   const TubeProfile& profile) {
    UnwrapOutput output;

    for (auto& feature : features.features) {
        if (feature.boundary3D.points.empty()) {
            output.warnings.push_back("Feature " + std::to_string(feature.id) +
                " has no boundary3D");
            continue;
        }
        unwrapFeature(feature, mapper, profile);
    }

    output.success = true;
    return output;
}

void UnwrapStage::unwrapFeature(CutFeature& feature, ISurfaceMapper& mapper,
                                 const TubeProfile& profile) {
    auto points2D = mapper.batchTo2D(feature.boundary3D.points);

    double perimeter = profile.perimeter();
    Contour2D contour;
    contour.points = points2D;
    contour.isClosed = feature.boundary3D.isClosed;
    handleSeamCrossing(contour, perimeter);

    feature.boundary2D = contour;

    // Compute bbox
    if (!contour.points.empty()) {
        feature.bbox2D.min = contour.points[0];
        feature.bbox2D.max = contour.points[0];
        for (const auto& p : contour.points) {
            feature.bbox2D.min.x = std::min(feature.bbox2D.min.x, p.x);
            feature.bbox2D.min.y = std::min(feature.bbox2D.min.y, p.y);
            feature.bbox2D.max.x = std::max(feature.bbox2D.max.x, p.x);
            feature.bbox2D.max.y = std::max(feature.bbox2D.max.y, p.y);
        }
    }

    computePosition(feature);
}

void UnwrapStage::computePosition(CutFeature& feature) {
    if (feature.boundary2D.points.empty()) return;

    double sumX = 0, sumY = 0;
    for (const auto& p : feature.boundary2D.points) {
        sumX += p.x;
        sumY += p.y;
    }
    double n = static_cast<double>(feature.boundary2D.points.size());
    feature.axialPosition = sumX / n;
    feature.angularPosition = sumY / n;
}

void UnwrapStage::handleSeamCrossing(Contour2D& contour, double perimeter) {
    if (contour.points.size() < 2) return;

    double halfPerim = perimeter * tol::seamJumpRatio;
    for (size_t i = 0; i + 1 < contour.points.size(); i++) {
        double dy = contour.points[i + 1].y - contour.points[i].y;
        if (dy > halfPerim) {
            for (size_t j = i + 1; j < contour.points.size(); j++) {
                contour.points[j].y -= perimeter;
            }
        } else if (dy < -halfPerim) {
            for (size_t j = i + 1; j < contour.points.size(); j++) {
                contour.points[j].y += perimeter;
            }
        }
    }
}

} // namespace ltc
