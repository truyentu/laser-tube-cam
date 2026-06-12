#include "FeatureClassifier.h"
#include <core/tolerances.h>
#include <cmath>
#include <algorithm>

namespace ltc {

FeatureType FeatureClassifier::classify(const WireLoopInfo& loop,
                                         ITubeAnalyzer& analyzer,
                                         int parentFaceId,
                                         const TubeProfile& /*profile*/) {
    auto geom = analyzeLoopGeometry(loop, analyzer, parentFaceId);

    if (isCircularHole(geom)) return FeatureType::CircularHole;
    if (isOvalHole(geom))     return FeatureType::OvalHole;
    if (isRectSlot(geom))     return FeatureType::RectSlot;
    if (isCopeCut(geom))      return FeatureType::CopeCut;

    return FeatureType::FreeformCutout;
}

FeatureClassifier::LoopGeometry FeatureClassifier::analyzeLoopGeometry(
    const WireLoopInfo& loop, ITubeAnalyzer& analyzer, int /*parentFaceId*/) {

    LoopGeometry geom;
    auto points = analyzer.discretizeLoop(loop.loopId, tol::chordCut);

    if (!points.empty()) {
        geom.bbox.min = points[0];
        geom.bbox.max = points[0];
        for (const auto& p : points) {
            geom.bbox.min.x = std::min(geom.bbox.min.x, p.x);
            geom.bbox.min.y = std::min(geom.bbox.min.y, p.y);
            geom.bbox.min.z = std::min(geom.bbox.min.z, p.z);
            geom.bbox.max.x = std::max(geom.bbox.max.x, p.x);
            geom.bbox.max.y = std::max(geom.bbox.max.y, p.y);
            geom.bbox.max.z = std::max(geom.bbox.max.z, p.z);
        }
        geom.axialSpan = geom.bbox.sizeX();
    }

    // Count direction changes as proxy for edge count
    geom.edgeCount = 0;
    if (points.size() >= 3) {
        for (size_t i = 1; i + 1 < points.size(); i++) {
            Vec3 d1 = (points[i] - points[i-1]).normalized();
            Vec3 d2 = (points[i+1] - points[i]).normalized();
            double dot = d1.dot(d2);
            if (dot < 0.95) geom.edgeCount++;
        }
    }

    return geom;
}

bool FeatureClassifier::isCircularHole(const LoopGeometry& geom) const {
    double yzSize = std::max(geom.bbox.sizeY(), geom.bbox.sizeZ());
    if (yzSize < tol::coincident) return false;
    double yzAspect = geom.bbox.sizeY() / std::max(geom.bbox.sizeZ(), tol::coincident);
    bool squarish = (yzAspect > tol::circularAspectMin && yzAspect < tol::circularAspectMax);
    bool fewEdges = (geom.edgeCount <= 2);
    bool smallAxialSpan = (geom.axialSpan < yzSize * 1.5);
    return squarish && fewEdges && smallAxialSpan;
}

bool FeatureClassifier::isOvalHole(const LoopGeometry& geom) const {
    double yzAspect = geom.bbox.sizeY() / std::max(geom.bbox.sizeZ(), tol::coincident);
    return (geom.edgeCount >= 3 && geom.edgeCount <= 6) &&
           (yzAspect > 1.5 || yzAspect < 0.67);
}

bool FeatureClassifier::isRectSlot(const LoopGeometry& geom) const {
    return geom.edgeCount >= 4 && geom.edgeCount <= 8;
}

bool FeatureClassifier::isCopeCut(const LoopGeometry& geom) const {
    return geom.edgeCount > 8;
}

void FeatureClassifier::detectEndCuts(FeatureList& features,
                                       const TubeProfile& profile) {
    const double endTol = 5.0;

    for (auto& f : features.features) {
        if (f.boundary3D.points.empty()) continue;

        double minX = f.boundary3D.points[0].x;
        double maxX = f.boundary3D.points[0].x;
        for (const auto& p : f.boundary3D.points) {
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
        }

        if (minX < endTol || maxX > profile.length - endTol) {
            f.type = FeatureType::StraightEndCut;
        }
    }
}

} // namespace ltc
