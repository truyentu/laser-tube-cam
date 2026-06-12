#include "OcctStepReader.h"

namespace ltc {

// Stub implementation — requires OpenCASCADE for real functionality

StepImportResult OcctStepReader::import(const std::filesystem::path& path) {
    StepImportResult result;
    if (!std::filesystem::exists(path)) {
        result.success = false;
        result.errorMessage = "File not found: " + path.string();
        return result;
    }
    // Real implementation will use STEPControl_Reader
    result.success = false;
    result.errorMessage = "STEP import requires OpenCASCADE (USE_OCCT=ON)";
    return result;
}

void OcctStepReader::transferToAnalyzer(ITubeAnalyzer& /*analyzer*/, int /*solidIndex*/) {
    // Stub
}

} // namespace ltc
