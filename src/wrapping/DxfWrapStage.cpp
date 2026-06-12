#include "DxfWrapStage.h"

namespace ltc {

DxfWrapOutput DxfWrapStage::execute(const ImportedGeometry& geom,
                                     const TubeProfile& profile,
                                     ISurfaceMapper& mapper) {
    DxfWrapOutput output;
    nextId_ = 1;

    if (!geom.isDXF()) {
        output.success = false;
        output.errorMessage = "Not a DXF import";
        return output;
    }

    const auto& align = geom.wrapAlignment;

    for (const auto& contour : geom.dxfCutContours) {
        auto feature = wrapContour(contour, mapper, align, nextId_++,
                                    FeatureType::FreeformCutout, true);
        validateBounds(feature, profile, output.warnings);
        output.features.features.push_back(feature);
    }

    for (const auto& contour : geom.dxfEngraveContours) {
        auto feature = wrapContour(contour, mapper, align, nextId_++,
                                    FeatureType::Engrave, false);
        validateBounds(feature, profile, output.warnings);
        output.features.features.push_back(feature);
    }

    for (const auto& contour : geom.dxfMarkContours) {
        auto feature = wrapContour(contour, mapper, align, nextId_++,
                                    FeatureType::Mark, false);
        output.features.features.push_back(feature);
    }

    output.success = true;
    return output;
}

CutFeature DxfWrapStage::wrapContour(const Contour2D& contour,
                                      ISurfaceMapper& mapper,
                                      const WrapAlignment& align, int id,
                                      FeatureType type, bool isThrough) {
    CutFeature feature;
    feature.id = id;
    feature.type = type;
    feature.origin = FeatureOrigin::FromDXF;
    feature.isThrough = isThrough;
    feature.isClosed = contour.isClosed;
    feature.parentId = -1;

    // Apply alignment to 2D points
    std::vector<Vec2> alignedPoints;
    alignedPoints.reserve(contour.points.size());
    for (const auto& p : contour.points) {
        Vec2 ap;
        ap.x = p.x * align.scale + align.xOffset;
        ap.y = p.y * align.scale + align.yOffset;
        alignedPoints.push_back(ap);
    }

    // Wrap: 2D → 3D
    auto points3D = mapper.batchTo3D(alignedPoints);
    feature.boundary3D.points = points3D;
    feature.boundary3D.isClosed = contour.isClosed;

    // Store boundary2D (aligned version)
    feature.boundary2D.points = alignedPoints;
    feature.boundary2D.isClosed = contour.isClosed;

    return feature;
}

void DxfWrapStage::validateBounds(const CutFeature& feature,
                                   const TubeProfile& profile,
                                   std::vector<std::string>& warnings) {
    for (const auto& p : feature.boundary3D.points) {
        if (p.x < 0 || p.x > profile.length) {
            warnings.push_back("Feature " + std::to_string(feature.id) +
                " extends beyond tube length");
            return;
        }
    }
}

} // namespace ltc
