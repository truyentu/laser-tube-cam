#pragma once

#include <core/cut_feature.h>
#include <core/tube_profile.h>
#include <geometry/api/ISurfaceMapper.h>
#include <string>
#include <vector>

namespace ltc {

struct UnwrapOutput {
    bool success = false;
    std::string errorMessage;
    std::vector<std::string> warnings;
};

class UnwrapStage {
public:
    UnwrapOutput execute(FeatureList& features, ISurfaceMapper& mapper,
                         const TubeProfile& profile);

private:
    void unwrapFeature(CutFeature& feature, ISurfaceMapper& mapper,
                       const TubeProfile& profile);
    void computePosition(CutFeature& feature);
    void handleSeamCrossing(Contour2D& contour, double perimeter);
};

} // namespace ltc
