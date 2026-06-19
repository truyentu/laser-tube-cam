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

    // NEW: Use boundary-edge detection (getCutLoops)
    auto cutLoops = analyzer.getCutLoops();

    // ALSO check inner wires on OUTER faces only (not inner tube surface)
    // Filter: only faces at outer radius (skip inner wall with thickness)
    auto allFaces = analyzer.getFaces();
    double outerR = profile.outerRadius;
    for (const auto& face : allFaces) {
        if (face.surfaceType == SurfaceType::Cylindrical && face.isMainTubeFace) {
            // Check if face is at outer radius by examining bbox extent in YZ
            double faceR = std::max({
                std::abs(face.bbox.min.y), std::abs(face.bbox.max.y),
                std::abs(face.bbox.min.z), std::abs(face.bbox.max.z)});
            // Only collect from outer surface (radius ≈ outerR)
            // Skip if faceR < outerR (inner wall — even 0.5mm difference means inner)
            if (faceR < outerR - 0.1) continue;  // 0.1mm tolerance

            auto innerLoops = analyzer.getInnerLoops(face.faceId);
            for (const auto& loop : innerLoops) {
                CutLoopInfo info;
                info.loopId = loop.loopId;
                info.bbox = loop.bbox;
                cutLoops.push_back(info);
            }
        }
    }

    // Deduplicate: same hole on multiple faces → keep only one
    // Use larger tolerance — same feature bbox centers may differ by up to 1mm
    // due to different parametric representations across split faces
    const double dedupTol = 1.0;  // 1mm — features closer than this are duplicates
    std::vector<CutLoopInfo> uniqueLoops;
    for (const auto& loop : cutLoops) {
        double cx = (loop.bbox.min.x + loop.bbox.max.x) / 2.0;
        double cy = (loop.bbox.min.y + loop.bbox.max.y) / 2.0;
        double cz = (loop.bbox.min.z + loop.bbox.max.z) / 2.0;

        bool isDuplicate = false;
        for (const auto& existing : uniqueLoops) {
            double ex = (existing.bbox.min.x + existing.bbox.max.x) / 2.0;
            double ey = (existing.bbox.min.y + existing.bbox.max.y) / 2.0;
            double ez = (existing.bbox.min.z + existing.bbox.max.z) / 2.0;
            double dist = std::sqrt((cx-ex)*(cx-ex) + (cy-ey)*(cy-ey) + (cz-ez)*(cz-ez));
            if (dist < dedupTol) {
                isDuplicate = true;
                break;
            }
        }
        if (!isDuplicate) {
            uniqueLoops.push_back(loop);
        }
    }
    cutLoops = uniqueLoops;

    if (cutLoops.empty()) {
        // Final fallback: try all cylindrical faces
        auto mainFaces = findMainFaces(analyzer, profile);
        for (int faceId : mainFaces) {
            auto loops = analyzer.getInnerLoops(faceId);
            for (const auto& loop : loops) {
                CutLoopInfo info;
                info.loopId = loop.loopId;
                info.bbox = loop.bbox;
                cutLoops.push_back(info);
            }
        }
        if (!cutLoops.empty()) {
            output.warnings.push_back("Used inner-wire fallback method");
        }
    }

    if (cutLoops.empty()) {
        output.success = false;
        output.errorMessage = "No cut features detected";
        return output;
    }

    output.mainFaceCount = static_cast<int>(cutLoops.size());

    // Discretize each loop → CutFeature
    FeatureClassifier classifier;
    for (const auto& loop : cutLoops) {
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
        feature.type = FeatureType::FreeformCutout;  // default, classify later

        output.features.features.push_back(feature);
    }

    // Detect end cuts by position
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
