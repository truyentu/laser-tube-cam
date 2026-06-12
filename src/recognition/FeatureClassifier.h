#pragma once

#include <core/cut_feature.h>
#include <core/tube_profile.h>
#include <geometry/api/ITubeAnalyzer.h>

namespace ltc {

class FeatureClassifier {
public:
    FeatureType classify(const WireLoopInfo& loop,
                         ITubeAnalyzer& analyzer,
                         int parentFaceId,
                         const TubeProfile& profile);

    void detectEndCuts(FeatureList& features, const TubeProfile& profile);

private:
    struct LoopGeometry {
        int edgeCount = 0;
        BBox3D bbox;
        double axialSpan = 0.0;
    };

    LoopGeometry analyzeLoopGeometry(const WireLoopInfo& loop,
                                      ITubeAnalyzer& analyzer,
                                      int parentFaceId);

    bool isCircularHole(const LoopGeometry& geom) const;
    bool isOvalHole(const LoopGeometry& geom) const;
    bool isRectSlot(const LoopGeometry& geom) const;
    bool isCopeCut(const LoopGeometry& geom) const;
};

} // namespace ltc
