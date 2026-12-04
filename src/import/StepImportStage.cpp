#include "StepImportStage.h"
#include <core/tolerances.h>

namespace ltc {

StepImportOutput StepImportStage::execute(const std::filesystem::path &path,IStepReader &reader,ITubeAnalyzer &analyzer,const ImportOptions &options) {
    if(options.extensionDirection!=ImportOptions::ExtensionDirection::Manual && !options.isProfileSteel && !options.onlyOuterWall && !options.nestedHoleRecognition && !options.preserveRoll) {
        const char axis=options.extensionDirection==ImportOptions::ExtensionDirection::X?'X':
            options.extensionDirection==ImportOptions::ExtensionDirection::Y?'Y':options.extensionDirection==ImportOptions::ExtensionDirection::Z?'Z':0;
        return execute(path,reader,analyzer,axis);
    }
    StepImportOutput out;if(options.manualAxisIndex<0){out.errorMessage="Invalid manual axis index";return out;}
    const auto imported=reader.import(path);
    if(!imported.success || imported.numSolids==0){out.errorMessage=imported.errorMessage.empty()?"No solids found in STEP file":imported.errorMessage;return out;}
    const int index=imported.tubeIndices.empty()?0:imported.tubeIndices.front();
    if(options.nestedHoleRecognition && !options.isProfileSteel)reader.transferToAnalyzerWithIslands(analyzer,index);
    else reader.transferToAnalyzer(analyzer,index);
    analyzer.setProfileSteelMode(options.isProfileSteel);
    analyzer.setOnlyOuterWall(options.onlyOuterWall);
    analyzer.setPreserveRoll(options.preserveRoll);
    if(options.extensionDirection==ImportOptions::ExtensionDirection::Manual)analyzer.setManualAxisIndex(options.manualAxisIndex);
    else analyzer.setAxisHint(options.extensionDirection==ImportOptions::ExtensionDirection::X?'X':
        options.extensionDirection==ImportOptions::ExtensionDirection::Y?'Y':options.extensionDirection==ImportOptions::ExtensionDirection::Z?'Z':0);
    analyzer.healTopology(tol::healing);const auto info=analyzer.analyzeTube();
    if(!info){out.errorMessage=analyzer.recognitionError();if(out.errorMessage.empty())out.errorMessage="Cannot identify verified stock on the selected axis";return out;}
    out.profile=extractProfile(*info);out.shapeHandle=index;out.axialShiftX0Mm=analyzer.lastAxialShiftX0Mm();out.success=!stockSectionKey(out.profile).empty();return out;
}

StepImportOutput StepImportStage::execute(const std::filesystem::path& stepFile,
                                           IStepReader& reader,
                                           ITubeAnalyzer& analyzer, char axisHint) {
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
    analyzer.setProfileSteelMode(false);
    analyzer.setOnlyOuterWall(false);
    analyzer.setPreserveRoll(false);
    analyzer.setAxisHint(axisHint); // transfer resets analyzer state

    if (importResult.numSolids > 1) {
        output.warnings.push_back("Multiple solids found (" +
            std::to_string(importResult.numSolids) + "), using first tube");
    }

    analyzer.healTopology(tol::healing);

    auto tubeInfo = analyzer.analyzeTube();
    if (!tubeInfo.has_value()) {
        output.success = false;
        output.errorMessage = analyzer.recognitionError();
        if(output.errorMessage.empty())output.errorMessage="Cannot identify tube geometry in solid";
        return output;
    }

    output.profile = extractProfile(tubeInfo.value());
    if(stockSectionKey(output.profile).empty()) {
        output.errorMessage="Closed tube wall thickness could not be verified";return output;
    }
    output.shapeHandle = tubeIdx;
    output.axialShiftX0Mm = analyzer.lastAxialShiftX0Mm();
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
    profile.wallThickness = info.wallThickness;
    profile.webThickness = info.webThickness;
    return profile;
}

} // namespace ltc
