#pragma once

#include <core/cut_feature.h>
#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <geometry/api/ICurveOperations.h>
#include <string>
#include <vector>

namespace ltc {

struct CompensationOutput {
    bool                success = false;
    std::string         errorMessage;
    ToolpathSet         compensatedPaths;
    std::vector<std::string> warnings;
};

class CompensationStage {
public:
    CompensationOutput execute(const ToolpathSet& rawPaths,
                               const FeatureList& features,
                               const ProcessParams& params,
                               const TubeProfile& profile,
                               ICurveOperations& curveOps);

private:
    Toolpath compensatePath(const Toolpath& raw, const CutFeature& feature,
                            const ProcessParams& params, const TubeProfile& profile,
                            ICurveOperations& curveOps,
                            std::vector<std::string>& warnings);

    // resolvedSide phải là kết quả của resolveCutSide() — không nhận CutSide::Auto.
    void addLeadIn(Toolpath& path, const CutFeature& feature,
                   const LeadInOutParams& leadParams, const TubeProfile& profile,
                   ICurveOperations& curveOps, CutSide resolvedSide);

    void addLeadOut(Toolpath& path, const LeadInOutParams& leadParams,
                    const TubeProfile& profile);
};

} // namespace ltc
