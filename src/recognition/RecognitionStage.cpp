#include "RecognitionStage.h"
#include "FeatureClassifier.h"
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>

namespace ltc {

RecognitionOutput RecognitionStage::execute(ITubeAnalyzer& analyzer,
                                            const TubeProfile& profile) {
    RecognitionOutput output;
    nextFeatureId_ = 1;

    // Step 1: Find main tube faces
    auto mainFaceIds = findMainFaces(analyzer, profile);
    if (mainFaceIds.empty()) {
        output.success = false;
        output.errorMessage = "Cannot identify main tube face(s)";
        return output;
    }
    output.mainFaceCount = static_cast<int>(mainFaceIds.size());

    // Step 2: Extract inner loops from each main face
    FeatureClassifier classifier;

    for (int faceId : mainFaceIds) {
        auto loops = analyzer.getInnerLoops(faceId);

        for (const auto& loop : loops) {
            auto points = analyzer.discretizeLoop(loop.loopId, tol::chordCut);
            if (points.size() < 3) continue;

            CutFeature feature;
            feature.id = nextFeatureId_++;
            feature.origin = FeatureOrigin::FromSTEP;
            feature.boundary3D.points = points;
            feature.boundary3D.isClosed = true;
            feature.isThrough = true;
            feature.isClosed = true;
            feature.parentId = -1;

            feature.type = classifier.classify(loop, analyzer, faceId, profile);

            output.features.features.push_back(feature);
        }
    }

    // Step 3: Detect end cuts
    classifier.detectEndCuts(output.features, profile);

    // Step 4: Find optimal seam angle
    output.seamAngle = findOptimalSeamAngle(output.features.features, profile);

    output.success = true;
    return output;
}

std::vector<int> RecognitionStage::findMainFaces(ITubeAnalyzer& analyzer,
                                                  const TubeProfile& profile) {
    auto faces = analyzer.getFaces();
    std::vector<int> mainFaces;

    if (profile.isRound()) {
        int bestFace = -1;
        double bestSize = 0;
        for (const auto& f : faces) {
            if (f.surfaceType == SurfaceType::Cylindrical) {
                double size = f.bbox.sizeX() * f.bbox.sizeY() * f.bbox.sizeZ();
                if (size > bestSize) {
                    bestSize = size;
                    bestFace = f.faceId;
                }
            }
        }
        if (bestFace >= 0) mainFaces.push_back(bestFace);
    } else {
        std::vector<std::pair<double, int>> planarFaces;
        for (const auto& f : faces) {
            if (f.surfaceType == SurfaceType::Planar) {
                double size = f.bbox.sizeX() * std::max(f.bbox.sizeY(), f.bbox.sizeZ());
                planarFaces.push_back({size, f.faceId});
            }
        }
        std::sort(planarFaces.rbegin(), planarFaces.rend());
        const int maxFaces = std::min(4, static_cast<int>(planarFaces.size()));
        for (int i = 0; i < maxFaces; i++) {
            mainFaces.push_back(planarFaces[i].second);
        }
    }

    return mainFaces;
}

double RecognitionStage::findOptimalSeamAngle(const std::vector<CutFeature>& features,
                                               const TubeProfile& /*profile*/) {
    if (features.empty()) return 0.0;

    std::vector<double> angles;
    for (const auto& f : features) {
        angles.push_back(f.angularPosition);
    }
    std::sort(angles.begin(), angles.end());

    double maxGap = 0;
    double seamAngle = 0;
    for (size_t i = 0; i < angles.size(); i++) {
        size_t next = (i + 1) % angles.size();
        double gap = (next == 0) ? (360.0 - angles.back() + angles.front())
                                  : (angles[next] - angles[i]);
        if (gap > maxGap) {
            maxGap = gap;
            double midAngle = angles[i] + gap / 2.0;
            if (midAngle >= 360.0) midAngle -= 360.0;
            seamAngle = midAngle;
        }
    }
    return seamAngle;
}

} // namespace ltc
