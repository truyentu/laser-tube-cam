#pragma once

#include <core/contour.h>
#include <core/math_types.h>
#include <geometry/api/IDxfReader.h>
#include "ContourBuilder.h"
#include <filesystem>
#include <string>
#include <vector>
#include <utility>

namespace ltc {

struct DxfImportOutput {
    bool                        success = false;
    std::string                 errorMessage;
    std::vector<Contour2D>      cutContours;
    std::vector<Contour2D>      engraveContours;
    std::vector<Contour2D>      markContours;
    std::vector<std::pair<int,int>> nesting;

    int     totalEntities = 0;
    int     closedGaps = 0;
    int     removedDuplicates = 0;
    int     openChains = 0;
    std::vector<std::string> warnings;
};

class DxfImportStage {
public:
    DxfImportOutput execute(const std::filesystem::path& dxfFile,
                            IDxfReader& reader);
};

} // namespace ltc
