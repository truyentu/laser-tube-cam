#include "DxfImportStage.h"
#include "SourceEntityCurves.h"

namespace ltc {

DxfImportOutput DxfImportStage::execute(const std::filesystem::path& dxfFile,
                                         IDxfReader& reader) {
    DxfImportOutput output;
    if (arcSagittaMm_ > 0.0) {
        reader.setArcSagittaMm(arcSagittaMm_);
    }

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

    // Preserve actual source keys before the old purpose grouping can merge
    // segments. Name-derived purposes are not verified marking metadata.
    std::vector<DxfEntity> supported;
    std::map<std::string,std::vector<DxfEntity>> groups;
    for(const auto &entity:importResult.entities) {
        auto it=importResult.layerMap.find(entity.layer);
        if(it!=importResult.layerMap.end() && it->second==DxfLayerPurpose::Reference)continue;
        if(entitySourceCurves(entity, "dxf:validation", decodeBulgedPolylines_).empty()) {
            output.errorMessage="Unsupported or invalid DXF source curve on layer "+entity.layer;
            return output;
        }
        supported.push_back(entity);
        groups[entity.layer].push_back(entity);
    }
    ContourBuilder builder;
    builder.decodeBulgedPolylines = decodeBulgedPolylines_;
    const auto combined=builder.buildContours(supported);
    for(const auto *collection:{&combined.closedSourceKeys,&combined.openSourceKeys})
        for(const auto &keys:*collection)
            if(keys.size()>1) {
                output.errorMessage="MixedSegmentMappingUnsupported ? import cannot commit";
                return output;
            }
    for(const auto &[key,entities]:groups) {
        const auto built=builder.buildContours(entities);
        const auto found=importResult.layerMap.find(key);
        const auto purpose=found==importResult.layerMap.end()?DxfLayerPurpose::Unknown:found->second;
        auto *contours=&output.cutContours;
        auto *keys=&output.cutSourceKeys;
        if(purpose==DxfLayerPurpose::Engrave) {contours=&output.engraveContours;keys=&output.engraveSourceKeys;}
        if(purpose==DxfLayerPurpose::Mark) {contours=&output.markContours;keys=&output.markSourceKeys;}
        for(const auto &contour:built.closedContours) {contours->push_back(contour);keys->push_back(key);}
        if(purpose==DxfLayerPurpose::Engrave || purpose==DxfLayerPurpose::Mark)
            for(const auto &contour:built.openContours) {contours->push_back(contour);keys->push_back(key);}
        else if(built.openChains) {
            output.openChains+=built.openChains;
            output.warnings.push_back(std::to_string(built.openChains)+" open chain(s) on source layer "+key+" (skipped)");
        }
        output.closedGaps+=built.closedGaps;
        output.removedDuplicates+=built.removedDuplicates;
    }

    output.success = true;
    return output;
}

} // namespace ltc
