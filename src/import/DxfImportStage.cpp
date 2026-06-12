#include "DxfImportStage.h"

namespace ltc {

DxfImportOutput DxfImportStage::execute(const std::filesystem::path& dxfFile,
                                         IDxfReader& reader) {
    DxfImportOutput output;

    auto importResult = reader.import(dxfFile);
    if (!importResult.success) {
        output.success = false;
        output.errorMessage = importResult.errorMessage;
        return output;
    }

    if (importResult.entities.empty()) {
        output.success = false;
        output.errorMessage = "DXF file contains no entities";
        return output;
    }

    output.totalEntities = static_cast<int>(importResult.entities.size());

    // Group entities by layer purpose
    std::vector<DxfEntity> cutEntities, engraveEntities, markEntities;
    for (const auto& entity : importResult.entities) {
        auto it = importResult.layerMap.find(entity.layer);
        auto purpose = (it != importResult.layerMap.end())
            ? it->second : DxfLayerPurpose::Cut;

        switch (purpose) {
            case DxfLayerPurpose::Cut:      cutEntities.push_back(entity); break;
            case DxfLayerPurpose::Engrave:  engraveEntities.push_back(entity); break;
            case DxfLayerPurpose::Mark:     markEntities.push_back(entity); break;
            case DxfLayerPurpose::Reference: break;
            case DxfLayerPurpose::Unknown:  cutEntities.push_back(entity); break;
        }
    }

    ContourBuilder builder;

    if (!cutEntities.empty()) {
        auto cutResult = builder.buildContours(cutEntities);
        output.cutContours = cutResult.closedContours;
        output.closedGaps += cutResult.closedGaps;
        output.removedDuplicates += cutResult.removedDuplicates;
        if (cutResult.openChains > 0) {
            output.openChains += cutResult.openChains;
            output.warnings.push_back(std::to_string(cutResult.openChains) +
                " open chain(s) on cut layer (skipped)");
        }
    }

    if (!engraveEntities.empty()) {
        auto engResult = builder.buildContours(engraveEntities);
        output.engraveContours = engResult.closedContours;
        for (auto& c : engResult.openContours) {
            output.engraveContours.push_back(c);
        }
        output.closedGaps += engResult.closedGaps;
        output.removedDuplicates += engResult.removedDuplicates;
    }

    if (!markEntities.empty()) {
        auto markResult = builder.buildContours(markEntities);
        output.markContours = markResult.closedContours;
        for (auto& c : markResult.openContours) {
            output.markContours.push_back(c);
        }
    }

    output.success = true;
    return output;
}

} // namespace ltc
