#pragma once

#include <core/cut_feature.h>
#include <core/tube_profile.h>
#include <core/imported_geometry.h>
#include <geometry/api/ISurfaceMapper.h>
#include <optional>
#include <string>
#include <vector>

namespace ltc {

struct DxfWrapOutput {
    bool                success = false;
    std::string         errorMessage;
    FeatureList         features;
    std::vector<std::string> warnings;
};

class DxfWrapStage {
public:
    DxfWrapOutput execute(const ImportedGeometry& geom,
                          const TubeProfile& profile,
                          ISurfaceMapper& mapper);

private:
    CutFeature wrapContour(const Contour2D& contour, ISurfaceMapper& mapper,
                           const WrapAlignment& align, int id,
                           FeatureType type, bool isThrough,
                           std::optional<double> reflectSMm = std::nullopt);
    void validateBounds(const CutFeature& feature, const TubeProfile& profile,
                        std::vector<std::string>& warnings);
    int nextId_ = 1;
};

} // namespace ltc
