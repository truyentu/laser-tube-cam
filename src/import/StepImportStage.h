#pragma once

#include <core/tube_profile.h>
#include <core/types.h>
#include <core/import_options.h>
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
    double              axialShiftX0Mm = 0.0;
    std::vector<std::string> warnings;
};

class StepImportStage {
public:
    StepImportOutput execute(const std::filesystem::path& stepFile,
                             IStepReader& reader,
                             ITubeAnalyzer& analyzer, char axisHint = 0);
    StepImportOutput execute(const std::filesystem::path &,IStepReader &,ITubeAnalyzer &,const ImportOptions &);

private:
    TubeProfile extractProfile(const TubeInfo& info);
};

} // namespace ltc
