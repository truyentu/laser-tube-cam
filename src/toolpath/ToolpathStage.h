#pragma once

#include <core/cut_feature.h>
#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <geometry/api/ISurfaceMapper.h>
#include <string>
#include <vector>

namespace ltc {

struct ToolpathStageOutput {
    bool                success = false;
    std::string         errorMessage;
    ToolpathSet         toolpaths;
    std::vector<std::string> warnings;
};

class ToolpathStage {
public:
    ToolpathStageOutput execute(const FeatureList& features,
                                const TubeProfile& profile,
                                const ProcessParams& params,
                                ISurfaceMapper& mapper);

    // Overload without mapper for testing (pure 2D)
    ToolpathStageOutput execute(const FeatureList& features,
                                const TubeProfile& profile,
                                const ProcessParams& params);

private:
    Toolpath generateToolpath(const CutFeature& feature,
                              const TubeProfile& profile,
                              const CuttingParams& cutParams);

    std::vector<CLPoint> contourToCLPoints(const Contour2D& contour,
                                            const TubeProfile& profile,
                                            CLPoint::PointType type,
                                            double feedrate, double power);
};

} // namespace ltc
