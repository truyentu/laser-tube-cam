#pragma once

#include <core/cut_feature.h>
#include <core/toolpath.h>
#include <core/process_params.h>
#include <string>
#include <vector>

namespace ltc {

struct OrderingOutput {
    bool                success = false;
    std::string         errorMessage;
    ToolpathSet         orderedPaths;
    std::vector<std::string> warnings;
};

class OrderingStage {
public:
    OrderingOutput execute(const ToolpathSet& compensatedPaths,
                           const FeatureList& features,
                           const ProcessParams& params);

private:
    int assignPriority(const CutFeature& feature, const FeatureList& all) const;
    std::vector<int> computeOrder(const FeatureList& features,
                                   const ProcessParams& params);
    std::vector<int> nearestNeighbor(const std::vector<int>& ids,
                                      const FeatureList& features);
    void insertRapids(ToolpathSet& set);
};

} // namespace ltc
