#pragma once

#include <core/cut_feature.h>
#include <core/toolpath.h>
#include <core/process_params.h>
#include <core/tube_profile.h>
#include <string>
#include <vector>
#include <map>

namespace ltc {

enum class CutPriority : int {
    EngraveMark = 0,
    InnerFeature = 1,
    SmallHole = 2,
    MediumFeature = 3,
    LargeFeature = 4,
    ClampZone = 99,
    EndCut = 100
};

struct OrderingOutput {
    bool                success = false;
    std::string         errorMessage;
    ToolpathSet         orderedPaths;
    std::vector<std::string> warnings;
};

class OrderingStage {
public:
    OrderingOutput execute(const ToolpathSet& compensatedPaths,
                           FeatureList& features,
                           const ProcessParams& params,
                           const MachineConfig& machine,
                           double tubePerimeter);

    // Legacy overload (backward-compatible)
    OrderingOutput execute(const ToolpathSet& compensatedPaths,
                           const FeatureList& features,
                           const ProcessParams& params);

    // Distance & cost (public for testing)
    double travelDistance(double axialA, double angularA,
                          double axialB, double angularB,
                          double perimeter) const;

    double thermalPenalty(double axialA, double angularA,
                          double axialB, double angularB,
                          double minDist, double perimeter) const;

    double edgeCost(double axialA, double angularA,
                     double axialB, double angularB,
                     const OrderingParams& params,
                     double perimeter) const;

    // Exposed for testing
    std::vector<int> nnWithThermal(const std::vector<int>& ids,
                                    const FeatureList& features,
                                    const OrderingParams& params,
                                    double perimeter);

    std::vector<int> twoOptImprove(const std::vector<int>& order,
                                    const FeatureList& features,
                                    const OrderingParams& params,
                                    double perimeter);

    bool validateAndRepair(std::vector<int>& order,
                           const FeatureList& features,
                           std::vector<std::string>& warnings);

private:
    CutPriority assignPriority(const CutFeature& feature,
                               const FeatureList& all,
                               const MachineConfig& machine,
                               const OrderingParams& params) const;

    // Legacy priority (for backward-compatible overload)
    int assignPriorityLegacy(const CutFeature& feature,
                             const FeatureList& all) const;

    struct AxialBin {
        double startX = 0, endX = 0;
        std::vector<int> featureIds;
    };

    std::vector<AxialBin> buildAxialBins(const FeatureList& features,
                                          double threshold,
                                          const MachineConfig& machine);

    std::vector<int> computeOrder(const FeatureList& features,
                                   const ProcessParams& params);

    std::vector<int> nearestNeighbor(const std::vector<int>& ids,
                                      const FeatureList& features);

    void insertRapids(ToolpathSet& set);
};

} // namespace ltc
