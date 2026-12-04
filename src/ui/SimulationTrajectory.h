#pragma once

#include <core/cam_path_scene.h>
#include <core/cam_profile.h>
#include <core/math_types.h>
#include <core/part_correction.h>
#include <core/project_layers.h>
#include <core/system_config.h>
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace ltc {

class DocumentController;

enum class SimMotionRole {
    Cut,
    Mark,
    Lead,
    Travel,
    MicrojointGap
};

struct SimSample4Axis {
    double distMm = 0.0;
    double pct = 0.0;              // [0.0, 100.0]
    Vec3 surfacePos{0.0, 0.0, 0.0};
    Vec3 localPos{0.0, 0.0, 0.0};  // surfacePos + localNormal * (followHeightMm + liftMm)
    Vec3 localNormal{0.0, 1.0, 0.0}; // Strictly transverse: |localNormal.x| < 1e-9 (ADR-001)
    double chuckRotationDeg = 0.0; // Continuous unwrapped rotary angle thetaDeg around X_cam
    Vec3 worldHeadTip{0.0, 0.0, 0.0}; // R_x(theta) * surfacePos + (0, followHeightMm + liftMm, 0)
    double liftMm = 0.0;
    SimMotionRole role = SimMotionRole::Cut;
    int contourIndex = 0;
    std::string contourKey;
    bool headCollision = false;
    bool exceedsRotaryLimit = false;
    std::string collisionDetail;
};

struct SimPolylineChain {
    std::vector<Vec3> points;      // Tube-local coordinates (rotated with tube by chuckRotationDeg)
    SimMotionRole role = SimMotionRole::Cut;
    int contourIndex = 0;
    std::string contourKey;
};

struct SimTrailSegment {
    Vec3 a{0.0, 0.0, 0.0};
    Vec3 b{0.0, 0.0, 0.0};
};

struct SimTrajectory4Axis {
    bool valid = false;
    bool resultContext = false;
    std::string contextId;         // partId or resultId
    std::string headModel = "BC.BM03E.1002";
    CuttingHeadPreset headPreset = builtinCuttingHeadPresets().front();
    bool detectInterference = true;
    double followHeightMm = 1.0;
    double allowanceMm = 2.0;
    double totalWeightedDistMm = 0.0;
    int totalContours = 0;
    int collisionSampleCount = 0;
    int rotaryLimitSampleCount = 0;
    std::string firstCollisionSummary;
    std::vector<SimSample4Axis> samples;
    std::vector<SimPolylineChain> travelLinks;
    // Precomputed flat kerf segments & O(1) prefix indices for zero-copy 2-VBO live trail rendering
    std::vector<SimTrailSegment> precomputedKerfSegments;
    std::vector<std::size_t> samplePrefixSegCount;
    std::vector<std::size_t> sampleCompletedContourSegCount; // Segs belonging to strictly completed prior contours
    std::vector<int> samplePrefixChainCount;
    std::vector<Vec3> sampleLastKerfPos;
    std::vector<int> sampleActiveKerfContour;
    std::vector<std::uint8_t> sampleActiveChainHasEdge;
};

struct SimPose4Axis {
    bool valid = false;
    double pct = 0.0;
    std::size_t sampleIndex = 0;
    double sampleAlpha = 0.0;
    Vec3 surfacePos{0.0, 0.0, 0.0};
    Vec3 localNormal{0.0, 1.0, 0.0};
    double chuckRotationDeg = 0.0;
    Vec3 worldHeadTip{0.0, 0.0, 0.0};
    double liftMm = 0.0;
    SimMotionRole role = SimMotionRole::Cut;
    int contourIndex = 0;
    std::string contourKey;
    bool headCollision = false;
    bool exceedsRotaryLimit = false;
    std::string collisionDetail;
    int completedTrailCount = 0;
    bool hasPartialTrailSegment = false;
    Vec3 partialTrailStart{0.0, 0.0, 0.0};
    std::vector<std::vector<Vec3>> completedCutTrails; // Populated when includeCompletedTrails=true
};

// Evaluates 3D multi-tier cutting head envelope at surfacePos + localNormal * (followHeight + lift)
// against open/concave cross-section walls & flanges (HBeam, Channel, Angle, CSteel, TSteel, etc.).
bool checkCuttingHeadSectionCollision(const CamProfile &profile,
                                      const CuttingHeadPreset &headPreset,
                                      const Vec3 &surfacePos,
                                      const Vec3 &localNormal,
                                      double followHeightMm,
                                      double liftMm,
                                      double allowanceMm,
                                      std::string *detail = nullptr);

bool checkCuttingHeadSectionCollision(const CamProfile &profile,
                                      const Vec3 &surfacePos,
                                      const Vec3 &localNormal,
                                      double followHeightMm,
                                      double liftMm,
                                      double allowanceMm,
                                      std::string *detail = nullptr);

SimTrajectory4Axis buildPartSimTrajectory(const DocumentController &controller,
                                          const std::vector<ContourRef> &selectedSubset = {});

SimTrajectory4Axis buildResultSimTrajectory(const DocumentController &controller,
                                            const std::string &resultId,
                                            const std::set<std::string> &selectedSubset = {});

SimPose4Axis evaluateSimPose(const SimTrajectory4Axis &traj, double progressPct,
                             bool includeCompletedTrails = true);

} // namespace ltc
