#pragma once

#include <core/tube_profile.h>
#include <core/types.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <geometry/api/IStepReader.h>
#include <filesystem>
#include <string>
#include <vector>

namespace ltc {

struct StepImportOutput {
    bool                success = false;
    std::string         errorMessage;
    TubeProfile         profile;
    int                 shapeHandle = -1;
    std::vector<std::string> warnings;
};

class StepImportStage {
public:
    StepImportOutput execute(const std::filesystem::path& stepFile,
                             IStepReader& reader,
                             ITubeAnalyzer& analyzer);

private:
    TubeProfile extractProfile(const TubeInfo& info);
};

} // namespace ltc
