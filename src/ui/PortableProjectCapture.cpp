#include "PortableProjectCapture.h"
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace ltc {
namespace {
template<class Range> const auto &byId(const Range &range,const std::string &id) {
  const auto it=std::find_if(range.begin(),range.end(),[&](const auto &v){return v.id==id;});
  if(it==range.end())throw LayerError("Portable authoring source is missing: "+id);
  return *it;
}
CamProfile profile(const LibraryPart &source) {
  // Library length is the placement envelope. Authoring length and end planes
  // belong to the immutable drawn recipe (also shared by CAM generation).
  if(source.geometry.isDrawn()&&source.geometry.drawSpec) {
    if(source.geometry.drawSpec->authoredInSmartDraw||!source.geometry.drawSpec->smartFeatures.empty())
      return camProfileFor(source.profile,source.seamAngle);
    return source.geometry.drawSpec->camProfile(source.seamAngle);
  }
  if(source.geometry.camProfile)return *source.geometry.camProfile;
  return camProfileFor(source.profile,source.seamAngle);
}
std::vector<CamOrderEntry> qualifiedOrder(const LayerResult &result,const CamResult &inputs) {
  // Match complete keys against the actual inventory. IDs may contain '/'.
  std::map<std::string,std::vector<CamOrderEntry>> keys;
  for(const auto &p:result.placementItems) {
    const auto stamp=std::find_if(inputs.inputStamps.begin(),inputs.inputStamps.end(),[&](const auto &s){return s.partId==p.partId;});
    if(stamp==inputs.inputStamps.end())throw LayerError("Result input stamp unavailable");
    for(const auto &id:p.contourIds) {
      CamOrderEntry entry{p.id,{p.partId,stamp->topologyEpoch,id}};
      keys[p.id+"/"+id].push_back(entry);keys[id].push_back(entry);
    }
  }
  std::vector<CamOrderEntry> out;
  for(const auto &key:result.order) {
    const auto found=keys.find(key);
    if(found==keys.end()||found->second.size()!=1)throw LayerError("Result order identity is missing or ambiguous");
    out.push_back(found->second.front());
  }
  return out;
}
}
void captureResultInputs(TubeDocument &doc,const std::string &id) {
  const auto &r=byId(doc.layerProject.results,id);
  if(!r.stale.empty())throw LayerError("Cannot recapture inputs of a stale result");
  CamResult out;out.id=id;out.engineSignature=portableEngineSignature;
  out.layerRevision=doc.layerProcessRevision;out.sectionPartId=r.sectionPartId;
  out.sectionKey=byId(doc.layerProject.parts,r.sectionPartId).sectionKey;
  const std::set<std::string> unique(r.partIds.begin(),r.partIds.end());
  for(const auto &partId:unique) {
    const auto &source=byId(doc.library,partId);const auto &part=byId(doc.layerProject.parts,partId);
    CamInputStamp stamp{partId,part.epoch,source.geometryRevision,part.craftRevision,source.demand,{}};
    for(const auto &binding:part.contours)stamp.contourIds.push_back(binding.localId);
    out.partIds.push_back(partId);out.inputStamps.push_back(std::move(stamp));
  }
  doc.resultInputs[id]=std::move(out);
}
io::LtcpProject capturePortableProject(const TubeDocument &doc) {
  io::LtcpProject out;auto &p=out.project;p.id=doc.projectId;
  p.name=doc.info.name.empty()?"Tube job":doc.info.name;p.notes=doc.info.notes;
  p.createdDate=doc.info.createdDate;p.modifiedDate=doc.info.modifiedDate;
  p.nextStableId=doc.nextStableId;p.layerRevision=doc.layerProcessRevision;
  p.processLabels=doc.processLabels;
  p.systemConfig=doc.systemConfig;
  p.reportQuotation=doc.reportQuotation;
  p.reportUserTemplates=doc.reportUserTemplates;
  out.engineSignature=portableEngineSignature;p.layers.clear();
  out.extensions=doc.extensionFields;
  for(const auto &layer:doc.layerProject.layers)
    p.layers.push_back({layer.id,layer.name,layer.intent,layer.color,layer.suggested});
  if(doc.library.size()!=doc.layerProject.parts.size())throw LayerError("Incomplete source registry");
  for(const auto &source:doc.library) {
    const auto &part=byId(doc.layerProject.parts,source.id);CamPart item;
    item.id=source.id;item.name=source.name;item.demand=source.demand;item.profile=profile(source);
    item.topologyEpoch=part.epoch;item.geometryRevision=source.geometryRevision;
    item.craftRevision=part.craftRevision;item.craft=source.craft;item.sectionKey=part.sectionKey;
    for(const auto &binding:part.contours) {
      const auto feature=std::find_if(source.features.features.begin(),source.features.features.end(),[&](const auto &f){return std::to_string(f.id)==binding.localId;});
      if(feature==source.features.features.end())throw LayerError("Incomplete source contour inventory");
      item.contours.push_back({{part.id,part.epoch,binding.localId},binding.kind,binding.layerId,
                               feature->enabled,binding.closed,binding.planar,binding.cutoffEnd,
                               binding.openCut,binding.groupTag,binding.endBoundary3D});
    }
    const auto &geom=source.geometry;auto &recipe=item.source;
    recipe.appliedProcessLabels=source.appliedProcessLabels;
    for(const auto &base:source.unsplitBindings)recipe.processBaseLayers.push_back(base.layerId);
    recipe.twoDEdits=geom.twoDEdits;
    recipe.preCorrectionProfile=geom.preCorrectionProfile;
    recipe.nominalCornerRadiusMm=geom.nominalCornerRadiusMm;
    recipe.lastRotateStepDeg=geom.lastRotateStepDeg;
    recipe.partCorrections=geom.partCorrections;
    recipe.contourVectors=geom.contourVectors;
    recipe.nestIsolatedClone=geom.nestIsolatedClone;
    recipe.originPartId=geom.originPartId;
    if(geom.isDrawn()&&geom.drawSpec) {
      const CamProfile authoredBase = geom.preCorrectionProfile.value_or(item.profile);
      for(const auto &h:geom.drawSpec->holes)
        recipe.holes.push_back({h.kind==HoleSpec::Rect,h.through,h.x,h.a,h.diameter,h.width,h.height});
      recipe.authoredInSmartDraw=geom.drawSpec->authoredInSmartDraw;
      recipe.smartFeatures=geom.drawSpec->smartFeatures;
      recipe.authoringAccuracy=geom.drawSpec->authoringAccuracy;
      if((recipe.authoredInSmartDraw||!recipe.smartFeatures.empty()) &&
         std::abs(geom.drawSpec->profile.length-authoredBase.lengthMm)>tol::coincident) {
        recipe.authoredLengthMm=geom.drawSpec->profile.length;
      }
    } else if(geom.isSTEP()||geom.isDXF()) {
      if(!source.acceptedAsset||source.acceptedAsset->bytes.empty())throw LayerError("Accepted imported source bytes unavailable");
      const auto &asset=*source.acceptedAsset;recipe.kind=geom.isSTEP()?CamSourceKind::Step:CamSourceKind::Dxf;
      recipe.assetId=asset.id.empty()?"asset-"+part.id:asset.id;recipe.importOptions=asset.options;
      recipe.wrapXOffsetMm=geom.wrapAlignment.xOffset;recipe.wrapYOffsetMm=geom.wrapAlignment.yOffset;
      recipe.wrapRotationDeg=geom.wrapAlignment.rotation;recipe.wrapScale=geom.wrapAlignment.scale;
      recipe.tilingEnabled=geom.tiling.enabled;recipe.repeatCount=geom.tiling.repeatCount;recipe.repeatSpacingMm=geom.tiling.repeatSpacing;
      recipe.hasEndCutoffs=geom.isDXF()&&geom.hasEndCutoffs;
      if(std::none_of(out.assets.begin(),out.assets.end(),[&](const auto &a){return a.id==recipe.assetId;}))
        out.assets.push_back({recipe.assetId,geom.isSTEP()?"model/step":"application/dxf",asset.originalName,asset.bytes,io::sha256Hex(asset.bytes)});
    } else throw LayerError("Source has no reproducible authoring recipe");
    p.parts.push_back(std::move(item));
  }
  for(const auto &r:doc.layerProject.results) {
    const auto inputs=doc.resultInputs.find(r.id);
    if(inputs==doc.resultInputs.end())throw LayerError("Result was not stamped by its producer");
    auto result=inputs->second;result.order=qualifiedOrder(r,result);
    result.locked=r.locked;result.stock=r.stock;result.placementItems=r.placementItems;result.mergeGroups=r.mergeGroups;
    result.staleReasons.assign(r.stale.begin(),r.stale.end());p.results.push_back(std::move(result));
  }
  for(const auto &asset:doc.unattachedAssets)
    out.assets.push_back({asset.id,asset.mediaType,asset.originalName,asset.bytes,io::sha256Hex(asset.bytes)});
  io::validateProject(out);return out;
}
}
