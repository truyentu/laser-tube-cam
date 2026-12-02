#pragma once

#include "types.h"
#include "math_types.h"
#include "contour.h"
#include <vector>
#include <string>

namespace ltc {

struct CutFeature {
    int             id = -1;
    FeatureType     type = FeatureType::FreeformCutout;
    FeatureOrigin   origin = FeatureOrigin::FromSTEP;

    // Geometry — 3D edge chain on tube surface
    EdgeChain3D     boundary3D;

    // Unwrapped 2D representation (filled by Unwrap stage)
    Contour2D       boundary2D;
    SourceCurveChain sourceCurves;
    std::vector<Vec3> innerWallBoundary3D;

    // Position on tube (computed from boundary2D)
    double          axialPosition = 0.0;    // X center (mm along tube)
    double          angularPosition = 0.0;  // A center (degrees)
    BBox2D          bbox2D;

    // Classification
    bool            isThrough = true;
    bool            isClosed = true;
    bool            enabled = true;       // false = skip in pipeline
    ContourDirection direction = ContourDirection::Unknown;

    // Thermal: end position of previous feature in cutting sequence (set by OrderingStage)
    Vec2            prevFeatureEndUV = {0.0, 0.0};
    bool            hasPrevFeatureEnd = false;

    // Nesting
    int             parentId = -1;          // -1 if top-level
    std::vector<int> childIds;

    // Convenience
    Vec2 startPoint2D() const { return boundary2D.startPoint(); }
    Vec2 endPoint2D() const { return boundary2D.endPoint(); }
    bool isInner() const { return parentId >= 0; }
    bool isEndCut() const {
        return type == FeatureType::StraightEndCut ||
               type == FeatureType::AngledEndCut ||
               type == FeatureType::CompoundEndCut;
    }
};

struct FeatureList {
    std::vector<CutFeature> features;

    CutFeature* findById(int id);
    const CutFeature* findById(int id) const;

    std::vector<const CutFeature*> throughFeatures() const;
    std::vector<const CutFeature*> engraveFeatures() const;
    std::vector<const CutFeature*> endCuts() const;
    std::vector<const CutFeature*> innerFeatures() const;
};

} // namespace ltc
