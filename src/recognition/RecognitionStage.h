#pragma once

#include <core/cut_feature.h>
#include <core/import_options.h>
#include <core/tube_profile.h>
#include <core/types.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <string>
#include <vector>

namespace ltc {

struct RecognitionOutput {
    bool                success = false;
    std::string         errorMessage;
    FeatureList         features;
    int                 mainFaceCount = 0;
    double              seamAngle = 0.0;
    std::vector<std::string> warnings;
};

class RecognitionStage {
public:
    RecognitionOutput execute(ITubeAnalyzer& analyzer,
                              const TubeProfile& profile,
                              const ImportOptions& options = {});

private:
    std::vector<int> findMainFaces(ITubeAnalyzer& analyzer, const TubeProfile& profile);
    double findOptimalSeamAngle(const std::vector<CutFeature>& features,
                                const TubeProfile& profile);
    int nextFeatureId_ = 1;
};

} // namespace ltc
