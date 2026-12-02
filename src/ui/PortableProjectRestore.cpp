#include "PortableProjectRestore.h"
#include "DocumentController.h"
#include "PortableProjectCapture.h"
#include <pipeline/SourceGeometry.h>
#include <pipeline/PartCorrectionProducer.h>
#include <geometry/api/GeometryFactory.h>
#include <import/DxfImportStage.h>
#include <wrapping/DxfWrapStage.h>
#include <core/tolerances.h>
#include <core/process_differentiation.h>
#include <core/cam_surface.h>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <algorithm>
#include <cmath>
#include <set>

namespace ltc {
namespace {
TubeProfile runtimeProfile(const CamProfile &p) {
  TubeProfile out;
  switch(p.kind) {
  case CamProfileKind::Circle:out.type=ProfileType::Round;break;
  case CamProfileKind::Square:out.type=ProfileType::Square;break;
  case CamProfileKind::Rectangle:out.type=ProfileType::Rectangular;break;
  case CamProfileKind::Ellipse:out.type=ProfileType::Ellipse;break;
  case CamProfileKind::Stadium:out.type=ProfileType::Stadium;break;
  case CamProfileKind::Angle:out.type=ProfileType::Angle;break;
  case CamProfileKind::Channel:out.type=ProfileType::Channel;break;
  case CamProfileKind::HBeam:out.type=ProfileType::HBeam;break;
  case CamProfileKind::HotRolledAngle:out.type=ProfileType::HotRolledAngle;break;
  case CamProfileKind::HotRolledChannel:out.type=ProfileType::HotRolledChannel;break;
  case CamProfileKind::FlatSteel:out.type=ProfileType::FlatSteel;break;
  case CamProfileKind::CSteel:out.type=ProfileType::CSteel;break;
  case CamProfileKind::TSteel:out.type=ProfileType::TSteel;break;
  default:throw LayerError("Profile has no verified runtime geometry producer");
  }
  out.outerRadius=p.diameterMm/2;out.width=p.widthMm;out.height=p.heightMm;
  out.cornerRadius=p.cornerRadiusMm;out.length=p.lengthMm;out.wallThickness=p.wallMm;out.webThickness=p.webThicknessMm;
  out.tipRadius=p.tipRadiusMm;out.flangeSlope=p.flangeSlope;out.flangeLength=p.flangeLengthMm;
  return out;
}
bool nonzero(double value) {return std::abs(value)>tol::parallel;}
LibraryPart reconstructSource(const CamPart &part,const io::LtcpProject &file,DocumentController &producer) {
  const auto &r=part.source;
  const CamProfile baseCamProf = r.preCorrectionProfile.value_or(part.profile);
  const auto profile=runtimeProfile(baseCamProf);
  auto effectiveOptions=r.importOptions;effectiveOptions.previewEnabled=true;
  if(r.kind==CamSourceKind::Dxf)effectiveOptions.nestedHoleRecognition=false;
  if(r.kind!=CamSourceKind::Step&&effectiveOptions!=ImportOptions{})throw LayerError("Import option has no verified runtime producer");
  QString error;LibraryPart source;
  if(r.kind!=CamSourceKind::Parametric && !(r.kind==CamSourceKind::Step&&r.importOptions.isProfileSteel&&profile.isOpenProfile()) && !r.preCorrectionProfile && (nonzero(baseCamProf.beginMiterDeg)||nonzero(baseCamProf.beginBevelDeg)||
     nonzero(baseCamProf.endMiterDeg)||nonzero(baseCamProf.endBevelDeg)))
    throw LayerError("End-plane recipe has no verified runtime producer");
  if(r.kind==CamSourceKind::Parametric) {
    PartDrawSpec spec;spec.profile=profile;
    if(r.authoredLengthMm>0.0)spec.profile.length=r.authoredLengthMm;
    spec.beginMiterDeg=baseCamProf.beginMiterDeg;spec.beginBevelDeg=baseCamProf.beginBevelDeg;
    spec.endMiterDeg=baseCamProf.endMiterDeg;spec.endBevelDeg=baseCamProf.endBevelDeg;
    spec.authoredInSmartDraw=r.authoredInSmartDraw;
    spec.smartFeatures=r.smartFeatures;
    spec.authoringAccuracy=r.authoringAccuracy;
    for(const auto &h:r.holes)spec.holes.push_back({h.rectangular?HoleSpec::Rect:HoleSpec::Round,
      h.xMm,h.angleDeg,h.diameterMm,h.widthMm,h.heightMm,h.through});
    source=buildParametricSource(spec,baseCamProf.seamAngleDeg,&spec.authoringAccuracy);
    if((r.authoredInSmartDraw||!r.smartFeatures.empty()) &&
       std::abs(source.profile.length-baseCamProf.lengthMm)>tol::gapClose) {
      throw LayerError("Regenerated smart-draw effective length differs from project");
    }
  }else {
    const auto asset=std::find_if(file.assets.begin(),file.assets.end(),[&](const auto &a){return a.id==r.assetId;});
    if(asset==file.assets.end())throw LayerError("Missing embedded source asset");
    QTemporaryDir dir;
    if(!dir.isValid())throw LayerError("Cannot prepare embedded geometry candidate");
    const auto path=dir.filePath(r.kind==CamSourceKind::Step?"embedded.step":"embedded.dxf");QFile bytes(path);
    if(!bytes.open(QIODevice::WriteOnly)||
       bytes.write(reinterpret_cast<const char *>(asset->bytes.data()),static_cast<qint64>(asset->bytes.size()))!=static_cast<qint64>(asset->bytes.size()))
      throw LayerError("Cannot materialize embedded geometry candidate");
    bytes.close();
    if(r.kind==CamSourceKind::Step) {
      if(r.tilingEnabled||nonzero(r.wrapRotationDeg)||nonzero(r.wrapXOffsetMm)||
         nonzero(r.wrapYOffsetMm)||std::abs(r.wrapScale-1)>tol::parallel)
        throw LayerError("STEP cannot carry a DXF wrap recipe");
      const auto previous=producer.doc().library.size();
      producer.importStep(path,r.importOptions);
      if(producer.doc().library.size()!=previous+1)throw LayerError("Embedded STEP recipe cannot be reconstructed");
      source=producer.doc().library.back();
      const auto &actual=source.profile;
      const auto same=[](double a,double b){return std::abs(a-b)<=tol::gapClose;};
      if(actual.type!=profile.type||!same(actual.outerRadius,profile.outerRadius)||
         !same(actual.width,profile.width)||!same(actual.height,profile.height)||
         !same(actual.cornerRadius,profile.cornerRadius)||!same(actual.wallThickness,profile.wallThickness)||!same(actual.webThickness,profile.webThickness)||
         !same(actual.length,profile.isOpenProfile()?axialEnvelopeMaxMm(baseCamProf):profile.length))throw LayerError("Embedded STEP profile or wall thickness differs from the project");
      if(profile.isOpenProfile()) {
        if(!source.geometry.camProfile)throw LayerError("STEP end-plane recipe is unavailable");
        const auto &cp=*source.geometry.camProfile;
        if(!same(cp.lengthMm,baseCamProf.lengthMm)||!same(cp.beginMiterDeg,baseCamProf.beginMiterDeg)||!same(cp.endMiterDeg,baseCamProf.endMiterDeg)||
           !same(cp.beginBevelDeg,baseCamProf.beginBevelDeg)||!same(cp.endBevelDeg,baseCamProf.endBevelDeg))throw LayerError("STEP end planes differ from project recipe");
        source.geometry.camProfile=baseCamProf;
      }
    }else {
      if(profile.isRectangular()&&nonzero(baseCamProf.seamAngleDeg))
        throw LayerError("Nonzero rectangular seam has no verified angular adapter");
      producer.docMutable().profile=profile;
      if(r.hasEndCutoffs) {
        auto reader=GeometryFactory::createDxfReader();
        DxfImportStage dxfStage(true,0.005);
        auto imp=dxfStage.execute(path.toStdWString(),*reader);
        if(!imp.success)throw LayerError(imp.errorMessage);
        source.profile=profile;
        source.geometry.source=ImportSource::DXF;
        source.geometry.dxfCutContours=std::move(imp.cutContours);
        source.geometry.dxfEngraveContours=std::move(imp.engraveContours);
        source.geometry.dxfMarkContours=std::move(imp.markContours);
      } else {
        auto prepared=producer.prepareDxf(path);
        if(!prepared.success)throw LayerError(prepared.message.toStdString());
        source=std::move(prepared.source);
      }
      source.geometry.wrapAlignment={r.wrapXOffsetMm,r.wrapYOffsetMm,r.wrapRotationDeg,r.wrapScale};
      source.geometry.tiling={r.tilingEnabled,r.repeatSpacingMm,r.repeatCount};
      source.geometry.hasEndCutoffs=r.hasEndCutoffs;
      source.geometry.nestedHoleRecognition=r.importOptions.nestedHoleRecognition;
      source.geometry.wrapTubeProfile=profile;
      auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(profile);mapper->setSeamAngle(baseCamProf.seamAngleDeg);
      DxfWrapStage stage;auto wrapped=stage.execute(source.geometry,profile,*mapper);
      if(!wrapped.success)throw LayerError(wrapped.errorMessage);
      source.features=std::move(wrapped.features);
    }
    source.acceptedAsset=SourceAsset{asset->id,asset->mediaType,asset->originalName,asset->bytes,r.importOptions};
    source.geometry.originalFile.clear();
  }
  source.id=part.id;source.name=part.name;source.demand=part.demand;
  if(r.kind!=CamSourceKind::Parametric){source.profile=profile;if(profile.isOpenProfile())source.profile.length=axialEnvelopeMaxMm(baseCamProf);}
  source.seamAngle=baseCamProf.seamAngleDeg;
  if(!r.twoDEdits.empty()) {
    source.geometry.twoDEdits=r.twoDEdits;
    appendTwoDEditsToFeatures(source,r.twoDEdits);
  }
  const bool diffThick = file.project.systemConfig.partThicknessDifferentiation;
  LayerPart canonical;canonical.id=source.id;canonical.epoch=part.topologyEpoch;canonical.craftRevision=part.craftRevision;
  canonical.sectionKey=stockSectionKey(source.profile, diffThick);
  {
    const bool isSmartDrawn=source.geometry.isDrawn()&&source.geometry.drawSpec&&
      (source.geometry.drawSpec->authoredInSmartDraw||!source.geometry.drawSpec->smartFeatures.empty());
    const bool markToL8=isSmartDrawn||(source.geometry.isDXF()&&source.geometry.hasEndCutoffs)||
      (source.geometry.isSTEP()&&source.acceptedAsset&&source.acceptedAsset->options.identifyMarkingLayer)||!source.geometry.twoDEdits.empty();
    for(std::size_t i=0;i<source.features.features.size();++i) {
      const auto &f=source.features.features[i];
      const auto kind=f.isEndCut()?ContourKind::Cutoff:(f.type==FeatureType::Engrave||f.type==FeatureType::Mark)?ContourKind::Mark:ContourKind::Hole;
      const bool planar=isSmartDrawn&&f.isEndCut()?(f.type==FeatureType::StraightEndCut):f.isClosed;
      const auto defaultLayer=markToL8&&kind==ContourKind::Mark?layerId(8):layerId(1);
      canonical.contours.push_back({std::to_string(f.id),kind,
        (!r.processBaseLayers.empty()&&i<r.processBaseLayers.size())?r.processBaseLayers[i]:defaultLayer,
        f.isClosed,planar,f.isEndCut()?(f.axialPosition<=source.profile.length*0.5?CutoffEnd::Start:CutoffEnd::End):CutoffEnd::Unknown});
    }
  }
  if(r.appliedProcessLabels) {
    if(!r.processBaseLayers.empty()&&r.processBaseLayers.size()!=source.features.features.size())throw LayerError("Canonical base layer inventory mismatch");
    if(!::ltc::applyProcessDifferentiation(source,canonical,*r.appliedProcessLabels))throw LayerError("Process differentiation replay failed");
  } else if(!r.processBaseLayers.empty())throw LayerError("Canonical base layers require applied process labels");
  if(!r.partCorrections.empty() || r.preCorrectionProfile || r.nominalCornerRadiusMm || r.contourVectors || nonzero(r.lastRotateStepDeg) || r.nestIsolatedClone) {
    source.geometry.preCorrectionProfile=r.preCorrectionProfile;
    source.geometry.nominalCornerRadiusMm=r.nominalCornerRadiusMm;
    source.geometry.lastRotateStepDeg=r.lastRotateStepDeg;
    source.geometry.partCorrections=r.partCorrections;
    source.geometry.contourVectors=r.contourVectors;
    source.geometry.nestIsolatedClone=r.nestIsolatedClone;
    source.geometry.originPartId=r.originPartId;
    if(!r.partCorrections.empty()) {
      replayPartCorrectionSteps(source,canonical,r.partCorrections,&file.project.systemConfig);
    }
  }
  source.seamAngle=part.profile.seamAngleDeg;source.geometryRevision=part.geometryRevision;source.craft=part.craft;
  qualifySourceCurves(source, LayerPart{part.id,part.topologyEpoch,part.craftRevision,{},part.sectionKey},
    source.acceptedAsset ? std::optional<std::string>{io::sha256Hex(source.acceptedAsset->bytes)} : std::nullopt);
  if(source.features.features.size()!=part.contours.size())throw LayerError("Regenerated contour inventory does not match project");
  for(auto &feature:source.features.features) {
    const auto contour=std::find_if(part.contours.begin(),part.contours.end(),[&](const auto &c){return c.ref.localId==std::to_string(feature.id);});
    const auto kind=feature.isEndCut()?ContourKind::Cutoff:
      (feature.type==FeatureType::Mark||feature.type==FeatureType::Engrave)?ContourKind::Mark:ContourKind::Hole;
    const bool allowEditedKind = (!r.partCorrections.empty()) &&
      ((contour != part.contours.end()) && (contour->openCut || contour->kind == ContourKind::Hole));
    if(contour==part.contours.end()||(contour->kind!=kind && !allowEditedKind))throw LayerError("Regenerated contour identity or kind does not match project");
    feature.enabled=contour->enabled;
  }
  return source;
}
}
TubeDocument reconstructPortableProject(const io::LtcpProject &file) {
  io::validateProject(file);const auto &p=file.project;TubeDocument doc;DocumentController producer;
  doc.projectId=p.id;doc.info={p.name,p.notes,p.createdDate,p.modifiedDate};
  doc.nextStableId=p.nextStableId;doc.layerProcessRevision=p.layerRevision;doc.extensionFields=file.extensions;
  doc.processLabels=p.processLabels;
  doc.systemConfig=p.systemConfig;
  doc.reportQuotation=p.reportQuotation;
  doc.reportUserTemplates=p.reportUserTemplates;
  producer.docMutable().systemConfig=p.systemConfig;
  const bool diffThick = p.systemConfig.partThicknessDifferentiation;
  for(size_t i=0;i<8;++i) {const auto &l=p.layers[i];doc.layerProject.layers[i]={l.id,l.name,l.color,l.intent,l.suggested};}
  std::set<std::string> usedAssets;std::size_t points=0;
  for(const auto &part:p.parts) {
    auto source=reconstructSource(part,file,producer);
    for(const auto &f:source.features.features) {
      const auto count=f.boundary2D.points.size()+f.boundary3D.points.size();
      if(count>io::LtcpLimits{}.maxPathPoints-points)throw LayerError("Regenerated geometry exceeds point budget");
      points+=count;
    }
    LayerPart binding{part.id,part.topologyEpoch,part.craftRevision,{},part.sectionKey};
    if(stockSectionKey(source.profile, diffThick)!=part.sectionKey)throw LayerError("Regenerated stock section does not match project");
    for(const auto &c:part.contours)binding.contours.push_back({c.ref.localId,c.kind,c.layerId,c.closed,c.planar,c.cutoffEnd,c.openCut,c.groupTag,c.endBoundary3D});
    doc.library.push_back(std::move(source));doc.layerProject.parts.push_back(std::move(binding));
    if(!part.source.assetId.empty())usedAssets.insert(part.source.assetId);
  }
  for(const auto &asset:file.assets)if(!usedAssets.contains(asset.id))
    doc.unattachedAssets.push_back({asset.id,asset.mediaType,asset.originalName,asset.bytes,{}});
  for(const auto &r:p.results) {
    LayerResult result;result.id=r.id;result.locked=r.locked;result.stock=r.stock;
    result.sectionPartId=r.sectionPartId;result.placementItems=r.placementItems;result.mergeGroups=r.mergeGroups;
    result.placements=static_cast<int>(r.placementItems.size());
    for(const auto &v:r.placementItems)result.partIds.push_back(v.partId);
    for(const auto &v:r.order)result.order.push_back(v.placementId+"/"+v.contour.localId);
    result.stale.insert(r.staleReasons.begin(),r.staleReasons.end());
    if(file.engineSignature!=portableEngineSignature||r.engineSignature!=portableEngineSignature)result.stale.insert("EngineMismatch");
    doc.layerProject.results.push_back(std::move(result));doc.resultInputs[r.id]=r;
  }
  // Validate regenerated bindings plus captured provenance before live replacement.
  const auto regenerated=capturePortableProject(doc);
  if(regenerated.project.parts!=p.parts)throw LayerError("Source recipe cannot be reconstructed without changing authoring intent");
  return doc;
}
}
