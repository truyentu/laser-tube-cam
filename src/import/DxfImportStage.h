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
    std::vector<std::string>    cutSourceKeys, engraveSourceKeys, markSourceKeys;
    std::vector<std::pair<int,int>> nesting;

    int     totalEntities = 0;
    int     closedGaps = 0;
    int     removedDuplicates = 0;
    int     openChains = 0;
    std::vector<std::string> warnings;
};

class DxfImportStage {
public:
    explicit DxfImportStage(bool decodeBulgedPolylines = false, double arcSagittaMm = 0.0)
        : decodeBulgedPolylines_(decodeBulgedPolylines), arcSagittaMm_(arcSagittaMm) {}

    DxfImportOutput execute(const std::filesystem::path& dxfFile,
                            IDxfReader& reader);

private:
    bool decodeBulgedPolylines_ = false;
    double arcSagittaMm_ = 0.0;
};

} // namespace ltc
