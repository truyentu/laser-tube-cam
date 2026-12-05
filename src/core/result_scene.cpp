#include "result_scene.h"
#include "result_workflow.h"
#include "tolerances.h"
#include "cam_surface.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

namespace ltc {
std::optional<ResultScene> buildResultScene(const TubeDocument &doc,
    const std::string &resultId, std::string *error) {
  const auto fail=[&](const std::string &message)->std::optional<ResultScene>{
    if(error)*error=message;return std::nullopt;
  };
  if(error)error->clear();
  const auto state=checkResultAction(doc.layerProject,resultId,ResultAction::ManualEdit);
  if(!state.allowed)return fail(state.reason);
  const auto result=std::find_if(doc.layerProject.results.begin(),doc.layerProject.results.end(),
      [&](const auto &r){return r.id==resultId;});
  if(!result->stock || !validResultStock(*result->stock))return fail("Result stock is unavailable");
  if(result->placementItems.size()!=static_cast<size_t>(result->placements))return fail("Result placement identity is unavailable");
  const auto sourceFor=[&](const std::string &id)->const LibraryPart*{
    const LibraryPart *found=nullptr;
    for(const auto &source:doc.library)if(source.id==id){if(found)return nullptr;found=&source;}
    return found;
  };
  const auto registryFor=[&](const std::string &id)->const LayerPart*{
    const auto it=std::find_if(doc.layerProject.parts.begin(),doc.layerProject.parts.end(),[&](const auto &p){return p.id==id;});
    return it==doc.layerProject.parts.end()?nullptr:&*it;
  };
  const auto anchorId=!result->sectionPartId.empty()?result->sectionPartId:
      (result->partIds.empty()?std::string():result->partIds.front());
  const auto *anchor=sourceFor(anchorId);const auto *anchorBinding=registryFor(anchorId);
  if(!anchor || !anchorBinding)return fail("Result section source is unavailable");
  const bool diffThick = doc.systemConfig.partThicknessDifferentiation;
  const auto key=stockSectionKey(anchor->profile, diffThick);
  if(key.empty() || key!=anchorBinding->sectionKey || !std::isfinite(anchor->profile.length) || anchor->profile.length<=0)
    return fail("Result section profile is invalid");
  ResultScene scene;scene.resultId=resultId;scene.stock=*result->stock;
  scene.profile=anchor->profile;scene.profile.length=scene.stock.lengthMm;
  scene.processLabels=doc.processLabels;
  if(doc.layerProject.layers[1].intent==LayerIntent::Cut)scene.layer2CutColor=doc.layerProject.layers[1].color;
  std::set<std::string> contourKeys;
  for(const auto &placement:result->placementItems) {
    const auto *source=sourceFor(placement.partId);const auto *part=registryFor(placement.partId);
    if(!source || !part)return fail("Placement source geometry is unavailable");
    const auto profile=camProfileFor(source->profile,source->seamAngle);
    if(!validPlacementRotation(profile.kind,placement.rotationDeg)||(placement.flipZ&&!canFlipPlacementZ(profile.kind)))
      return fail("Placement orientation is not a section symmetry");
    if(stockSectionKey(source->profile, diffThick)!=key || part->sectionKey!=key || !std::isfinite(source->profile.length) ||
       std::abs(source->profile.length-placement.lengthMm)>tol::coincident)
      return fail("Placement source profile does not match result");
    ResultScenePlacement item;item.id=placement.id;item.partId=placement.partId;
    item.profile=source->profile;item.offsetMm=placement.offsetMm;item.rotationDeg=placement.rotationDeg;
    item.flipZ=placement.flipZ;
    item.drawSpec=source->geometry.drawSpec;
    item.partCorrections=source->geometry.partCorrections;
    item.hasAppliedProcessLabels=source->appliedProcessLabels.has_value();
    if(source->geometry.isSTEP())item.stepAsset=source->acceptedAsset;
    const double radians=placement.rotationDeg*M_PI/180.,cosine=std::cos(radians),sine=std::sin(radians);
    for(const auto &localId:placement.contourIds) {
      const auto binding=std::find_if(part->contours.begin(),part->contours.end(),[&](const auto &b){return b.localId==localId;});
      const auto feature=std::find_if(source->features.features.begin(),source->features.features.end(),[&](const auto &f){return std::to_string(f.id)==localId;});
      if(binding==part->contours.end() || feature==source->features.features.end() ||
         std::count_if(source->features.features.begin(),source->features.features.end(),[&](const auto &f){return std::to_string(f.id)==localId;})!=1)
        return fail("Placement source contour is unavailable");
      std::string effectiveLayerId = binding->layerId;
      for(const auto &mg:result->mergeGroups) {
        if(!mg.changeCutoffLayer||mg.cutoffLayerId.empty())continue;
        for(const auto &ic:mg.internalCutoffs) {
          if(ic.placementId==placement.id&&ic.contour.localId==localId) {
            effectiveLayerId=mg.cutoffLayerId;break;
          }
        }
      }
      const auto layer=std::find_if(doc.layerProject.layers.begin(),doc.layerProject.layers.end(),[&](const auto &l){return l.id==effectiveLayerId;});
      if(layer==doc.layerProject.layers.end())return fail("Placement contour layer is unavailable");
      ResultSceneContour contour;contour.id=placement.id+"/"+localId;contour.color=layer->color;contour.layerId=effectiveLayerId;
      contour.kind=binding->kind;contour.intent=layer->intent;
      if(!contourKeys.insert(contour.id).second)return fail("Duplicate placement contour identity");
      const auto order=std::find(result->order.begin(),result->order.end(),contour.id);
      if(order==result->order.end())return fail("Result contour order identity is unavailable");
      contour.ordinal=static_cast<int>(std::distance(result->order.begin(),order))+1;
      contour.boundary=feature->boundary3D;
      if(contour.boundary.points.size()<(binding->closed?3u:2u))return fail("Placement contour has no usable 3D geometry");
      if(!binding->closed && std::none_of(contour.boundary.points.begin()+1,contour.boundary.points.end(),[&](const auto &p){return (p-contour.boundary.points.front()).length()>tol::coincident;}))return fail("Open placement contour has zero span");
      for(auto &point:contour.boundary.points) {
        if(!std::isfinite(point.x)||!std::isfinite(point.y)||!std::isfinite(point.z) ||
           point.x < -tol::coincident || point.x>placement.lengthMm+tol::coincident)
          return fail("Placement contour geometry is invalid");
        if(placement.flipZ)point={placement.lengthMm-point.x,-point.y,point.z};
        point={point.x+placement.offsetMm,cosine*point.y-sine*point.z,sine*point.y+cosine*point.z};
        if(!std::isfinite(point.x)||!std::isfinite(point.y)||!std::isfinite(point.z))return fail("Placement transform is invalid");
      }
      item.contours.push_back(std::move(contour));
    }
    scene.placements.push_back(std::move(item));
  }
  if(contourKeys.size()!=result->order.size())return fail("Result contour order is incomplete");
  for(std::size_t j=1;j<result->placementItems.size();++j) {
    const auto &prevPl=result->placementItems[j-1];
    const auto &currPl=result->placementItems[j];
    if(!currPl.coEdgeWithPrev&&!currPl.islandCoEdgeWithPrev)continue;
    const auto *prevPart=registryFor(prevPl.partId);
    const auto *currPart=registryFor(currPl.partId);
    if(!prevPart||!currPart)continue;
    const CutoffEnd prevWanted=prevPl.flipZ?CutoffEnd::Start:CutoffEnd::End;
    const CutoffEnd currWanted=currPl.flipZ?CutoffEnd::End:CutoffEnd::Start;
    std::vector<const ResultSceneContour *> prevEndContours;
    std::vector<std::pair<ResultSceneContour *, bool>> currStartContours;
    for(auto &c:scene.placements[j-1].contours) {
      const auto pos=c.id.rfind('/');
      const std::string lid=pos==std::string::npos?c.id:c.id.substr(pos+1);
      const auto b=std::find_if(prevPart->contours.begin(),prevPart->contours.end(),[&](const auto &x){return x.localId==lid;});
      if(b!=prevPart->contours.end()&&b->kind==ContourKind::Cutoff&&b->cutoffEnd==prevWanted)prevEndContours.push_back(&c);
    }
    for(auto &c:scene.placements[j].contours) {
      const auto pos=c.id.rfind('/');
      const std::string lid=pos==std::string::npos?c.id:c.id.substr(pos+1);
      const auto b=std::find_if(currPart->contours.begin(),currPart->contours.end(),[&](const auto &x){return x.localId==lid;});
      if(b!=currPart->contours.end()&&b->kind==ContourKind::Cutoff&&b->cutoffEnd==currWanted)currStartContours.emplace_back(&c,b->closed);
    }
    if(currStartContours.empty())continue;
    if(currPl.coEdgeWithPrev) {
      for(auto &[currStartContour, _] : currStartContours) {
        currStartContour->suppressedByCoEdge=true;
      }
    } else if(currPl.islandCoEdgeWithPrev&&!prevEndContours.empty()) {
      const double islandTol = std::max(0.08, scene.stock.coEdgeAccuracy.islandCoEdgeAccuracyMm);
      std::vector<std::vector<Vec3>> prevPolys;
      prevPolys.reserve(prevEndContours.size());
      for (const auto *cand : prevEndContours) {
        if (cand->boundary.points.size() >= 2) {
          prevPolys.push_back(cand->boundary.points);
        }
      }
      for(std::size_t ci=0; ci<currStartContours.size(); ++ci) {
        auto &[currStartContour, currStartClosed] = currStartContours[ci];
        // Decompose against all facing end cutoff polylines of prevPl so disjoint open
        // profiles (HBeam/TSteel) match accurately even under flipZ or 180 deg rotation.
        const auto subs=decomposeIslandCutoff3D(prevPolys,currStartContour->boundary.points,currStartClosed,currPl.islandToolpath,islandTol);
        for(const auto &sub:subs) {
          EdgeChain3D chain;
          chain.points=sub.points;
          chain.isClosed=sub.closed;
          currStartContour->islandSubs.push_back({std::move(chain),std::to_string(currStartContour->ordinal)+sub.subSuffix});
        }
        if(currStartContour->islandSubs.empty()) {
          currStartContour->suppressedByCoEdge=true;
        }
      }
    }
  }
  const double section=scene.profile.isRound()?2*scene.profile.outerRadius:std::max(scene.profile.width,scene.profile.height);
  scene.displayLengthMm=scene.placements.empty()?scene.stock.lengthMm:
      std::min(scene.stock.lengthMm,scene.stock.usedSpanMm+std::max(2*section,.2*scene.stock.usedSpanMm));
  return scene;
}
}
