#include "StepImportStage.h"
#include <core/tolerances.h>

namespace ltc {

StepImportOutput StepImportStage::execute(const std::filesystem::path& stepFile,
                                           IStepReader& reader,
                                           ITubeAnalyzer& analyzer) {
    StepImportOutput output;

    auto importResult = reader.import(stepFile);
    if (!importResult.success) {
        output.success = false;
        output.errorMessage = importResult.errorMessage;
        return output;
    }

    if (importResult.numSolids == 0) {
        output.success = false;
        output.errorMessage = "No solids found in STEP file";
        return output;
    }

    int tubeIdx = importResult.tubeIndices.empty() ? 0 : importResult.tubeIndices[0];
    reader.transferToAnalyzer(analyzer, tubeIdx);

    if (importResult.numSolids > 1) {
        output.warnings.push_back("Multiple solids found (" +
            std::to_string(importResult.numSolids) + "), using first tube");
    }

    analyzer.healTopology(tol::healing);

    auto tubeInfo = analyzer.analyzeTube();
    if (!tubeInfo.has_value()) {
        output.success = false;
        output.errorMessage = "Cannot identify tube geometry in solid";
        return output;
    }

    output.profile = extractProfile(tubeInfo.value());
    output.shapeHandle = tubeIdx;
    output.success = true;
    return output;
}

TubeProfile StepImportStage::extractProfile(const TubeInfo& info) {
    TubeProfile profile;
    profile.type = info.profileType;
    profile.outerRadius = info.mainCylinder.radius;
    profile.width = info.width;
    profile.height = info.height;
    profile.cornerRadius = info.cornerRadius;
    profile.length = info.length;
    return profile;
}

} // namespace ltc
