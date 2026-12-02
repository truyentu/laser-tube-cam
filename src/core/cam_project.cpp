#include "cam_project.h"
#include "result_workflow.h"
#include "tolerances.h"
#include "cam_surface.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
#include <type_traits>

namespace ltc {
namespace {
void require(bool condition, const std::string &path, const char *message,
             CamProjectIssue issue = CamProjectIssue::InvalidValue) {
  if (!condition) throw CamProjectError(message, path, issue);
}
bool nonNegative(double value) { return std::isfinite(value) && value >= 0; }
bool positive(double value) { return std::isfinite(value) && value > 0; }
bool angle(double value) { return std::isfinite(value) && value >= -360 && value <= 360; }
template<class T> void uniqueIds(const T &values, const std::string &path) {
  std::set<std::string> seen;
  for (const auto &id : values) {
    require(isValidStableId(id),path,"Invalid ID");
    require(seen.insert(id).second,path,"Duplicate ID",CamProjectIssue::DuplicateId);
  }
}
void validateProfile(const CamProfile &p, const std::string &path) {
  if(camIsOpenProfile(p)) {
    const auto checked=camProfilePerimeter(p);
    require(checked.isOk(),path,"Invalid open steel profile or crossing end planes");
    return;
  }
  for (auto value : {p.diameterMm, p.widthMm, p.heightMm, p.cornerRadiusMm})
    require(nonNegative(value), path, "Profile values must be finite and non-negative");
  require(positive(p.lengthMm), path + "/lengthMm", "Length must be positive");
  double minimum = 0;
  switch (p.kind) {
  case CamProfileKind::Circle:
    require(positive(p.diameterMm), path + "/diameterMm", "Diameter must be positive");
    minimum = p.diameterMm; break;
  case CamProfileKind::Square:
    require(positive(p.widthMm) && std::abs(p.widthMm - p.heightMm) <= tol::coincident,
            path, "Square sides must be positive and equal");
    minimum = p.widthMm; break;
  case CamProfileKind::Rectangle: case CamProfileKind::Ellipse: case CamProfileKind::Stadium:
    require(positive(p.widthMm) && positive(p.heightMm), path, "Section dimensions must be positive");
    minimum = std::min(p.widthMm, p.heightMm); break;
  default: throw CamProjectError("Unknown profile kind", path + "/kind");
  }
  require(positive(p.wallMm) && p.wallMm < minimum * .5, path + "/wallMm", "Wall must leave an inner section");
  require(p.cornerRadiusMm <= minimum * .5, path + "/cornerRadiusMm", "Corner radius exceeds the section");
  require(angle(p.seamAngleDeg), path + "/seamAngleDeg", "Invalid seam angle");
  if(p.kind==CamProfileKind::Stadium)
    require(p.widthMm>p.heightMm && std::abs(p.cornerRadiusMm-p.heightMm/2)<=tol::coincident,
            path,"Stadium requires width > height and R = height/2");
  if(p.kind==CamProfileKind::Ellipse)
    require(p.widthMm>=p.heightMm && p.cornerRadiusMm==0,path,"Invalid ellipse dimensions/radius");
  for (auto value : {p.beginMiterDeg, p.beginBevelDeg, p.endMiterDeg, p.endBevelDeg})
    require(std::isfinite(value) && std::abs(value) < 90, path, "End plane angle must be between -90 and 90 degrees");
  const auto slope=[](double a){return std::tan(a*std::numbers::pi/180);};
  const double support=camSectionSupport(p,slope(p.beginMiterDeg),slope(p.beginBevelDeg))+
      camSectionSupport(p,slope(p.endMiterDeg),slope(p.endBevelDeg));
  require(std::isfinite(support) && support+tol::gapClose<p.lengthMm,path,
      "Left and right end cut planes intersect within the tube section");
}
void validateSource(const CamPart &part, const std::string &path) {
  const auto &s = part.source;
  switch (s.kind) {
  case CamSourceKind::Parametric:
    require(s.assetId.empty(), path + "/assetId", "Parametric source cannot bind an imported asset");
    require(!s.hasEndCutoffs, path + "/hasEndCutoffs", "Parametric source cannot set DXF hasEndCutoffs");
    require(nonNegative(s.authoredLengthMm), path + "/authoredLengthMm", "Parametric authoredLengthMm must be finite and non-negative");
    break;
  case CamSourceKind::Step:
    require(isValidStableId(s.assetId), path + "/assetId", "Imported source requires an asset");
    require(s.holes.empty(), path + "/holes", "Imported source cannot own parametric holes");
    require(!s.authoredInSmartDraw, path + "/authoredInSmartDraw", "Imported source cannot set authoredInSmartDraw");
    require(s.smartFeatures.empty(), path + "/smartFeatures", "Imported source cannot own smartFeatures");
    require(s.authoredLengthMm == 0.0, path + "/authoredLengthMm", "Imported source cannot set authoredLengthMm");
    require(!s.hasEndCutoffs, path + "/hasEndCutoffs", "STEP source cannot set DXF hasEndCutoffs");
    break;
  case CamSourceKind::Dxf:
    require(isValidStableId(s.assetId), path + "/assetId", "Imported source requires an asset");
    require(s.holes.empty(), path + "/holes", "Imported source cannot own parametric holes");
    require(!s.authoredInSmartDraw, path + "/authoredInSmartDraw", "Imported source cannot set authoredInSmartDraw");
    require(s.smartFeatures.empty(), path + "/smartFeatures", "Imported source cannot own smartFeatures");
    require(s.authoredLengthMm == 0.0, path + "/authoredLengthMm", "Imported source cannot set authoredLengthMm");
    break;
  default: throw CamProjectError("Unknown source kind", path + "/kind");
  }
  const auto &o = s.importOptions;
  require(o.manualAxisIndex>=0,path+"/importOptions/manualAxisIndex","Manual axis index must be non-negative");
  require(o.extensionDirection >= ImportOptions::ExtensionDirection::Auto &&
          o.extensionDirection <= ImportOptions::ExtensionDirection::Manual,
          path + "/importOptions/extensionDirection", "Invalid extension direction");
  require(nonNegative(o.leadInLength) && nonNegative(o.leadOutLength), path + "/importOptions", "Invalid import lead length");
  require(std::isfinite(s.wrapXOffsetMm) && std::isfinite(s.wrapYOffsetMm) && angle(s.wrapRotationDeg) && positive(s.wrapScale),
          path, "Invalid wrap alignment");
  require(s.repeatCount >= 0 && nonNegative(s.repeatSpacingMm) &&
          (!s.tilingEnabled || (s.repeatCount > 0 && s.repeatSpacingMm > 0)), path, "Invalid tiling recipe");
  for (size_t i = 0; i < s.holes.size(); ++i) {
    const auto &h = s.holes[i];
    require(nonNegative(h.xMm) && h.xMm <= part.profile.lengthMm && angle(h.angleDeg) &&
            nonNegative(h.diameterMm) && nonNegative(h.widthMm) && nonNegative(h.heightMm) &&
            (h.rectangular ? positive(h.widthMm) && positive(h.heightMm) : positive(h.diameterMm)),
            path + "/holes/" + std::to_string(i), "Invalid parametric hole recipe");
  }
  if (!s.smartFeatures.empty()) {
    TubeProfile baseProfile = tubeProfileFromCam(part.profile);
    if (s.authoredLengthMm > 0.0) baseProfile.length = s.authoredLengthMm;
    std::size_t totalInstances = 0;
    std::set<std::string> seenFeatureIds;
    for (std::size_t i = 0; i < s.smartFeatures.size(); ++i) {
      const auto &feat = s.smartFeatures[i];
      const auto featPath = path + "/smartFeatures/" + std::to_string(i);
      if (!feat.id.empty()) {
        require(isValidStableId(feat.id), featPath + "/id", "Invalid smart feature ID");
        require(seenFeatureIds.insert(feat.id).second, featPath + "/id",
                "Duplicate smart feature ID", CamProjectIssue::DuplicateId);
      }
      std::string err;
      require(validateSmartDrawFeature(feat, baseProfile, &err),
              featPath, err.empty() ? "Invalid smart draw feature" : err.c_str());
      totalInstances += smartFeatureInstanceCount(feat);
      require(totalInstances <= kMaxSmartDrawExpandedInstances,
              path + "/smartFeatures", "Expanded smart feature instances exceed 256");
    }
  }
  require(s.twoDEdits.size() <= 512, path + "/twoDEdits", "2D edit contour count exceeds limit");
  for (std::size_t i = 0; i < s.twoDEdits.size(); ++i) {
    const auto &edit = s.twoDEdits[i];
    const auto editPath = path + "/twoDEdits/" + std::to_string(i);
    require(!edit.primitives.empty() && edit.primitives.size() <= 1024,
            editPath + "/primitives", "2D edit contour requires 1..1024 primitives");
    if (!edit.isMark) {
      require(edit.closed, editPath + "/closed", "2D cut contour must be closed");
    }
    for (std::size_t j = 0; j < edit.primitives.size(); ++j) {
      const auto &pr = edit.primitives[j];
      const auto prPath = editPath + "/primitives/" + std::to_string(j);
      require(std::isfinite(pr.start.x) && std::isfinite(pr.start.y) &&
              std::isfinite(pr.end.x) && std::isfinite(pr.end.y) &&
              std::isfinite(pr.center.x) && std::isfinite(pr.center.y) &&
              std::isfinite(pr.radiusMm) && std::isfinite(pr.sweepDeg),
              prPath, "2D edit primitive coordinates must be finite");
      if (pr.isArc) {
        require(pr.radiusMm > tol::coincident && std::abs(pr.sweepDeg) > tol::angleDeg &&
                std::abs(pr.sweepDeg) <= 360.0 + tol::angleDeg,
                prPath, "2D edit arc requires positive radius and sweep in (0, 360]");
      }
    }
  }
  if (s.preCorrectionProfile) {
    validateProfile(*s.preCorrectionProfile, path + "/preCorrectionProfile");
  }
  if (s.nominalCornerRadiusMm) {
    require(nonNegative(*s.nominalCornerRadiusMm), path + "/nominalCornerRadiusMm", "Nominal corner radius must be finite and non-negative");
  }
  require(std::isfinite(s.lastRotateStepDeg) && std::abs(s.lastRotateStepDeg) <= 360.0,
          path + "/lastRotateStepDeg", "Invalid stored rotation step");
  require(s.partCorrections.size() <= 512, path + "/partCorrections", "Part correction log exceeds limit");
  const auto checkVectorProfile = [&](const ContourVectorProfile &vp, const std::string &vpPath) {
    require(std::isfinite(vp.followHeightMm) && vp.followHeightMm >= 0.0 &&
            std::isfinite(vp.allowanceMm) && vp.allowanceMm >= 0.0 &&
            std::isfinite(vp.deviationDistanceMm) && vp.deviationDistanceMm >= 0.0 &&
            vp.nodes.size() <= 256,
            vpPath, "Invalid contour vector parameters");
    for (std::size_t ni = 0; ni < vp.nodes.size(); ++ni) {
      const auto &nd = vp.nodes[ni];
      const auto ndPath = vpPath + "/nodes/" + std::to_string(ni);
      require(std::isfinite(nd.sRatio) && nd.sRatio >= -tol::coincident && nd.sRatio <= 1.0 + tol::coincident &&
              std::isfinite(nd.angleDeg) && std::abs(nd.angleDeg) <= 720.0,
              ndPath, "Invalid contour vector node");
      require(std::isfinite(nd.axialTiltDeg) && std::abs(nd.axialTiltDeg) < 1e-9,
              ndPath + "/axialTiltDeg", "5-axis axial X-tilt is unsupported on 4-axis XYZA hardware (ADR-001)");
    }
  };
  if (s.contourVectors) {
    checkVectorProfile(*s.contourVectors, path + "/contourVectors");
  }
  for (std::size_t ci = 0; ci < s.partCorrections.size(); ++ci) {
    const auto &step = s.partCorrections[ci];
    const auto cPath = path + "/partCorrections/" + std::to_string(ci);
    require(std::isfinite(step.targetCornerRadiusMm) && std::isfinite(step.nominalCornerRadiusMm) &&
            std::isfinite(step.rotateAngleDeg) && std::isfinite(step.textHeightMm) &&
            std::isfinite(step.placementChart.x) && std::isfinite(step.placementChart.y) &&
            std::isfinite(step.startChart.x) && std::isfinite(step.startChart.y) &&
            std::isfinite(step.endChart.x) && std::isfinite(step.endChart.y) &&
            std::isfinite(step.splitChart.x) && std::isfinite(step.splitChart.y) &&
            std::isfinite(step.splitRatio) && std::isfinite(step.maxDistanceMm) &&
            std::isfinite(step.segmentLengthMm) && std::isfinite(step.toleranceMm) &&
            std::isfinite(step.maxWidthMm) && std::isfinite(step.overrunMm) &&
            step.fragmentLayers.size() <= 1024 && step.fragmentIntersectTags.size() <= 1024,
            cPath, "Non-finite or excessive Part correction step value");
    for (const auto &[fid, lid] : step.fragmentLayers) {
      require(!fid.empty() && !lid.empty(), cPath + "/fragmentLayers", "Empty fragment layer mapping");
    }
    for (const auto &[fid, tag] : step.fragmentIntersectTags) {
      require(!fid.empty() && !tag.empty(), cPath + "/fragmentIntersectTags", "Empty fragment intersect tag");
    }
    checkVectorProfile(step.vectorProfile, cPath + "/vectorProfile");
  }
}
template<class T> void validateStoredCraft(const T &s, const std::string &path) {
  // The interactive validator normalizes inactive controls. Persistence must
  // also reject non-finite values in those stored fields, without normalizing
  // away the evidence or changing authoring data during Save.
  if constexpr (std::is_same_v<T,StartIntent>)
    require(positive(s.accuracy) && angle(s.angle),path,"Invalid stored starting-point value");
  else if constexpr (std::is_same_v<T,LeadIntent>) {
    for (const auto &end : {s.in,s.out})
      require(angle(end.angle) && nonNegative(end.length) && nonNegative(end.radius),path,"Invalid stored lead value");
    require(angle(s.sectionAngle),path,"Invalid stored section angle");
  } else if constexpr (std::is_same_v<T,CompensationIntent>)
    require(nonNegative(s.distance),path,"Invalid stored compensation");
  else require(nonNegative(s.count) && nonNegative(s.interval) && positive(s.width) && nonNegative(s.minimum) && nonNegative(s.maximum),path,"Invalid stored microjoint value");
}
void validateStoredCraft(const CraftState &state, const std::string &path) {
  for (const auto &[id, c] : state.contours) {
    if (c.start) validateStoredCraft(*c.start,path);
    if (c.lead) validateStoredCraft(*c.lead,path);
    if (c.compensation) validateStoredCraft(*c.compensation,path);
    if (c.microjoint) validateStoredCraft(*c.microjoint,path);
    if (c.weldseam) {
      require(angle(c.weldseam->seamAngleDeg) && nonNegative(c.weldseam->seamWidthMm) && nonNegative(c.weldseam->offsetDepthMm),
              path, "Invalid stored weldseam value");
    }
    if (c.splicing) {
      require(nonNegative(c.splicing->offsetCutMm), path, "Invalid stored splicing offset");
    }
    if (c.cutoff) {
      require(nonNegative(c.cutoff->startOffsetMm) && std::isfinite(c.cutoff->cornerDistanceMm),
              path, "Invalid stored cutoff chop value");
    }
    if (c.flycut) {
      require(!c.flycut->groupId.empty() && c.flycut->groupSize >= 2 &&
              c.flycut->sequenceIndex >= 0 && c.flycut->sequenceIndex < c.flycut->groupSize &&
              positive(c.flycut->fittingAccuracyMm) && positive(c.flycut->allowableDeviationMm) &&
              nonNegative(c.flycut->segmentLengthMm) && std::isfinite(c.flycut->maxIntervalMm) &&
              std::isfinite(c.flycut->entryAngleDeg),
              path, "Invalid stored flycut value");
    }
    if (c.bridge) {
      require(!c.bridge->links.empty(), path, "Empty stored bridge links");
      for (const auto &lnk : c.bridge->links) {
        require(!lnk.bridgeId.empty() && !lnk.partnerLocalId.empty() &&
                positive(lnk.maxDistanceMm) && nonNegative(lnk.widthMm) &&
                std::isfinite(lnk.pickStart.x) && std::isfinite(lnk.pickStart.y) &&
                std::isfinite(lnk.pickEnd.x) && std::isfinite(lnk.pickEnd.y),
                path, "Invalid stored bridge link");
      }
    }
  }
  for (const auto &[op,req] : state.lastApplied)
    std::visit([&](const auto &v){validateStoredCraft(v,path);},req.settings);
}
}

StableId allocateCamId(CamProject &project, const std::string &prefix) {
  require(isValidStableId(prefix), "/project/nextStableId", "Invalid ID prefix");
  auto next = project.nextStableId;
  std::set<std::string> occupied{project.id};
  for (const auto &p : project.parts) {
    occupied.insert(p.id);
    for (const auto &c : p.contours) occupied.insert(c.ref.localId);
    for (const auto &f : p.source.smartFeatures) if (!f.id.empty()) occupied.insert(f.id);
    if (!p.source.assetId.empty()) occupied.insert(p.source.assetId);
  }
  for (const auto &r : project.results) {
    occupied.insert(r.id);
    for (const auto &p : r.placementItems) occupied.insert(p.id);
  }
  for (const auto &layer : project.layers) occupied.insert(layer.id);
  for (;;) {
    require(next > 0 && next < (std::numeric_limits<std::uint64_t>::max)(),
            "/project/nextStableId", "Stable ID allocator exhausted");
    const auto id = prefix + "-" + std::to_string(next++);
    if (!occupied.contains(id)) { project.nextStableId = next; return id; }
  }
}

void validateCamProject(const CamProject &project) {
  require(project.processLabels.isValid(),"/project/processLabels","Process label dimensions must be finite and non-negative");
  require(project.systemConfig.accuracy.nonLineSegmentPoints >= 4 &&
              std::isfinite(project.systemConfig.accuracy.curvePointAngleDeg) &&
              project.systemConfig.accuracy.curvePointAngleDeg > 0.0 &&
              std::isfinite(project.systemConfig.accuracy.identicalCoEdgeAccuracyMm) &&
              project.systemConfig.accuracy.identicalCoEdgeAccuracyMm > 0.0 &&
              std::isfinite(project.systemConfig.accuracy.islandCoEdgeAccuracyMm) &&
              project.systemConfig.accuracy.islandCoEdgeAccuracyMm > 0.0 &&
              std::isfinite(project.systemConfig.accuracy.minCoEdgeAccuracyMm) &&
              project.systemConfig.accuracy.minCoEdgeAccuracyMm > 0.0,
          "/project/systemConfig/accuracy", "Algorithm accuracy values must be positive and finite");
  for (std::size_t i = 0; i < project.systemConfig.customHeadPresets.size(); ++i) {
    std::string headErr;
    const bool validHead = validateCuttingHeadPreset(project.systemConfig.customHeadPresets[i], &headErr);
    require(validHead,
            "/project/systemConfig/customHeadPresets/" + std::to_string(i),
            headErr.empty() ? "Invalid cutting head preset" : headErr.c_str());
  }
  for (const auto &[partKey, unitPrice] : project.reportQuotation.partUnitPrices) {
    require(!partKey.empty() && std::isfinite(unitPrice) && unitPrice >= 0.0,
            "/project/reportQuotation/partUnitPrices", "Quotation unit price must be finite and non-negative");
  }
  require(isValidStableId(project.id), "/project/id", "Invalid project ID");
  require(project.nextStableId > 0, "/project/nextStableId", "Invalid stable ID cursor");
  require(project.layers.size() == 8, "/layers", "Project requires the fixed eight-layer catalogue");
  LayerProject catalogue;
  std::set<LayerId> layerIds;
  for (size_t i = 0; i < project.layers.size(); ++i) {
    const auto &layer = project.layers[i];
    require(layer.id == layerId(static_cast<int>(i + 1)) && layerIds.insert(layer.id).second,
            "/layers/" + std::to_string(i) + "/id", "Invalid fixed layer identity");
    catalogue.layers[i] = {layer.id, layer.name, layer.color, layer.intent, layer.suggested};
  }
  try { const LayerWorkspace w; previewLayers(catalogue, w, editLayers(catalogue, w)); }
  catch (const LayerError &error) { throw CamProjectError(error.what(), "/layers"); }

  std::map<PartId, const CamPart *> parts;
  for (size_t i = 0; i < project.parts.size(); ++i) {
    const auto &part = project.parts[i];
    const auto path = "/parts/" + std::to_string(i);
    require(isValidStableId(part.id),path+"/id","Invalid part ID");
    require(parts.emplace(part.id,&part).second,path+"/id","Duplicate part ID",CamProjectIssue::DuplicateId);
    require(part.demand >= 0 && part.demand <= 9999, path + "/demand", "Invalid demand");
    require(part.topologyEpoch > 0, path + "/topologyEpoch", "Invalid topology epoch");
    validateProfile(part.profile, path + "/profile");
    validateSource(part, path + "/source");
    if(part.source.appliedProcessLabels) {
      require(camIsOpenProfile(part.profile)&&part.source.appliedProcessLabels->isValid(),path+"/source/appliedProcessLabels","Applied process labels require valid open steel configuration");
      for(const auto &base:part.source.processBaseLayers)require(layerIds.contains(base),path+"/source/processBaseLayers","Unknown canonical base layer");
    } else require(part.source.processBaseLayers.empty(),path+"/source/processBaseLayers","Canonical layers require applied process labels");
    std::set<ContourRef> contours;
    LayerPart craftPart; craftPart.id = part.id; craftPart.epoch = part.topologyEpoch;
    craftPart.craftRevision = part.craftRevision; craftPart.sectionKey = part.sectionKey;
    for (size_t c = 0; c < part.contours.size(); ++c) {
      const auto &contour = part.contours[c];
      const auto field = path + "/contours/" + std::to_string(c);
      require(contour.ref.partId == part.id && contour.ref.epoch == part.topologyEpoch &&
              isValidStableId(contour.ref.localId), field, "Invalid contour identity");
      require(contours.insert(contour.ref).second,field,"Duplicate contour identity",CamProjectIssue::DuplicateId);
      require(contour.kind >= ContourKind::Cutoff && contour.kind <= ContourKind::Mark, field + "/kind", "Invalid contour kind");
      if(contour.kind!=ContourKind::Mark && !contour.openCut)
        require(contour.closed == !(camIsOpenProfile(part.profile) && contour.kind==ContourKind::Cutoff),
                field+"/closed","Cutoff topology must match open/closed section; holes remain closed");
      require(layerIds.contains(contour.layerId), field + "/layerId", "Unknown contour layer",CamProjectIssue::DanglingReference);
      require(contour.kind == ContourKind::Cutoff || contour.cutoffEnd == CutoffEnd::Unknown,
              field + "/cutoffEnd", "Only cutoff contours may carry an axial end");
      craftPart.contours.push_back({contour.ref.localId, contour.kind, contour.layerId,
                                    contour.closed, contour.planar, contour.cutoffEnd,
                                    contour.openCut, contour.groupTag});
    }
    try { validateCraftState(part.craft, craftPart); }
    catch (const LayerError &error) { throw CamProjectError(error.what(), path + "/craft"); }
    validateStoredCraft(part.craft,path + "/craft");
    catalogue.parts.push_back(std::move(craftPart));
  }
  std::set<ResultId> resultIds;
  for (size_t i = 0; i < project.results.size(); ++i) {
    const auto &result = project.results[i];
    const auto path = "/results/" + std::to_string(i);
    require(isValidStableId(result.id),path+"/id","Invalid result ID");
    require(resultIds.insert(result.id).second,path+"/id","Duplicate result ID",CamProjectIssue::DuplicateId);
    uniqueIds(result.partIds, path + "/partIds");
    uniqueIds(result.staleReasons, path + "/staleReasons");
    for (const auto &id : result.partIds) require(parts.contains(id), path + "/partIds", "Dangling result part reference",CamProjectIssue::DanglingReference);
    require(result.stock && validResultStock(*result.stock), path + "/stock", "Missing or invalid stock accounting");
    require(parts.contains(result.sectionPartId), path + "/sectionPartId", "Missing stock section anchor",CamProjectIssue::DanglingReference);
    require(!result.sectionKey.empty() && (!result.staleReasons.empty() || result.sectionKey == parts.at(result.sectionPartId)->sectionKey),
            path + "/sectionKey", "Stock section does not match anchor");
    std::map<PartId, const CamInputStamp *> stamps;
    for (size_t j = 0; j < result.inputStamps.size(); ++j) {
      const auto &stamp = result.inputStamps[j];
      const auto field = path + "/inputStamps/" + std::to_string(j);
      require(parts.contains(stamp.partId) && stamps.emplace(stamp.partId, &stamp).second &&
              std::find(result.partIds.begin(), result.partIds.end(), stamp.partId) != result.partIds.end(), field, "Invalid input stamp owner");
      require(stamp.topologyEpoch > 0 && stamp.demand >= 0 && stamp.demand <= 9999, field, "Invalid input stamp");
      uniqueIds(stamp.contourIds, field + "/contourIds");
      if (result.staleReasons.empty()) {
        const auto &part = *parts.at(stamp.partId);
        require(stamp.topologyEpoch == part.topologyEpoch && stamp.geometryRevision == part.geometryRevision &&
                stamp.craftRevision == part.craftRevision && stamp.demand == part.demand && result.layerRevision == project.layerRevision,
                field, "Changed source requires an explicit stale reason");
        std::set<std::string> ids;
        for (const auto &contour : part.contours) ids.insert(contour.ref.localId);
        require(ids == std::set<std::string>(stamp.contourIds.begin(), stamp.contourIds.end()), field, "Incomplete input contour inventory");
      }
    }
    require(stamps.size() == result.partIds.size(), path + "/inputStamps", "Missing result input stamps");
    std::map<std::string, const ResultPlacement *> placements;
    std::set<CamOrderEntry> expected, actual;
    std::set<PartId> placementSources;
    double used = 0;
    for (size_t j = 0; j < result.placementItems.size(); ++j) {
      const auto &p = result.placementItems[j]; const auto field = path + "/placements/" + std::to_string(j);
      require(isValidStableId(p.id) && placements.emplace(p.id, &p).second && stamps.contains(p.partId), field, "Invalid placement identity or source");
      require(positive(p.lengthMm) && nonNegative(p.offsetMm) && angle(p.rotationDeg) &&
              p.offsetMm + p.lengthMm <= result.stock->lengthMm - result.stock->reservedTailMm + tol::coincident,
              field, "Invalid placement bounds");
      require(j>0||(!p.coEdgeWithPrev&&!p.islandCoEdgeWithPrev),field+"/coEdgeWithPrev","First placement cannot share a previous edge");
      require(!(p.coEdgeWithPrev&&p.islandCoEdgeWithPrev),field+"/islandCoEdgeWithPrev","Placement cannot be both identical and island common-line");
      if(result.staleReasons.empty())
        require(!p.flipZ||canFlipPlacementZ(parts.at(p.partId)->profile.kind),field+"/flipZ","Flip is not a section symmetry");
      if(j>0) {
        const auto &prev=result.placementItems[j-1];
        const bool shared=p.coEdgeWithPrev||p.islandCoEdgeWithPrev;
        const double effGap=shared?0.0:((p.placedInTail&&result.stock->tailPolicy.enabled&&result.stock->tailPolicy.tailIntervalMm>0.0)?result.stock->tailPolicy.tailIntervalMm:result.stock->gapMm);
        if(result.staleReasons.empty()) {
          const auto &a=*parts.at(prev.partId),&b=*parts.at(p.partId);
          const AlgorithmAccuracyConfig &effAcc =
              (result.stock->coEdgeAccuracy != AlgorithmAccuracyConfig{})
                  ? result.stock->coEdgeAccuracy
                  : project.systemConfig.accuracy;
          if(p.coEdgeWithPrev)require(canCoEdgeJoin(a,prev,b,p,effAcc.identicalCoEdgeAccuracyMm),field+"/coEdgeWithPrev","Common-line requires qualified coinciding end planes");
          if(p.islandCoEdgeWithPrev)require(canIslandCoEdgeJoin(a,prev,b,p,result.stock->islandSamePartsOnly,effAcc.islandCoEdgeAccuracyMm,effAcc.minCoEdgeAccuracyMm,effAcc.identicalCoEdgeAccuracyMm),field+"/islandCoEdgeWithPrev","Island common-line requires qualified touching non-identical ends");
          const double expectedOffset=prev.offsetMm+deltaTouchPart(a,prev,b,p)+effGap;
          require(std::abs(p.offsetMm-expectedOffset) <= tol::coincident,field+"/offsetMm","Placement offset does not match spacing");
        } else {
          const double step=p.offsetMm-prev.offsetMm-effGap;
          require(step >= -tol::coincident && step <= prev.lengthMm + tol::coincident,
                  field+"/offsetMm","Placement offset does not match spacing");
        }
      } else {
        require(std::abs(p.offsetMm) <= tol::coincident,field+"/offsetMm","Placement offset does not match spacing");
      }
      used=std::max(used,p.offsetMm+p.lengthMm);
      placementSources.insert(p.partId);
      if (result.staleReasons.empty()) {
        require(parts.at(p.partId)->sectionKey == result.sectionKey, field, "Placement source has a different stock section");
        require(std::abs(p.lengthMm-axialEnvelopeMaxMm(parts.at(p.partId)->profile)) <= tol::coincident,field+"/lengthMm","Placement length does not match fresh source envelope");
      }
      uniqueIds(p.contourIds, field + "/contourIds");
      const auto &stamp = *stamps.at(p.partId);
      for (const auto &id : p.contourIds) {
        require(std::find(stamp.contourIds.begin(), stamp.contourIds.end(), id) != stamp.contourIds.end(), field, "Placement contour absent from input stamp");
        expected.insert({p.id, {p.partId, stamp.topologyEpoch, id}});
      }
    }
    require(std::abs(used-result.stock->usedSpanMm) <= tol::coincident,path+"/stock/usedSpanMm","Placement span does not match stock accounting");
    require(placementSources == std::set<PartId>(result.partIds.begin(),result.partIds.end()),path+"/partIds","Result sources do not match placements");
    for (size_t j = 0; j < result.order.size(); ++j) {
      const auto &entry = result.order[j];
      require(expected.contains(entry) && actual.insert(entry).second, path + "/order/" + std::to_string(j), "Invalid, duplicate or old-epoch order reference");
    }
    require(actual == expected, path + "/order", "Order is not a complete placement contour permutation");
    LayerResult runtime;
    runtime.id = result.id; runtime.locked = result.locked;
    // CamResult owns unique source IDs; LayerResult owns one source per occurrence.
    for (const auto& placement : result.placementItems) runtime.partIds.push_back(placement.partId);
    runtime.placements = static_cast<int>(result.placementItems.size()); runtime.stock = result.stock;
    runtime.placementItems = result.placementItems; runtime.mergeGroups = result.mergeGroups;
    runtime.sectionPartId = result.sectionPartId;
    runtime.order.reserve(result.order.size());
    for (const auto &entry : result.order) runtime.order.push_back(entry.placementId + "/" + entry.contour.localId);
    runtime.stale.insert(result.staleReasons.begin(), result.staleReasons.end());
    catalogue.contentRevision = project.layerRevision;
    std::string mergeError;
    const bool mergeValid = validateMergeGroups(catalogue, runtime, &mergeError, true);
    require(mergeValid, path + "/mergeGroups", mergeError.c_str());
  }
}
} // namespace ltc
