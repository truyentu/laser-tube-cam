#include "DocumentController.h"
#include "PortableProjectCapture.h"
#include "AcceptedSourceFile.h"
#include <QFile>
#include <QSaveFile>
#include <QSettings>
#include <QSignalBlocker>
#include <QFont>
#include <QPainterPath>
#include <QPolygonF>
#include <QTemporaryDir>
#include <QTextStream>
#include <QFileInfo>
#include <QRegularExpression>
#include <cmath>
#include <limits>
#include <unordered_set>
#include <core/tolerances.h>
#include <core/cam_surface.h>
#include <core/process_differentiation.h>
#include <core/layer_preview.h>
#include <core/result_scene.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <import/DxfImportStage.h>
#include <import/StepImportStage.h>
#include <io/LtcpAuthoring.h>
#include <recognition/RecognitionStage.h>
#include <wrapping/DxfWrapStage.h>
#include <pipeline/SourceGeometry.h>
#include <pipeline/PartCorrectionProducer.h>
#ifdef LTC_HAS_OCCT
#include <geometry/occt/OcctPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Trsf.hxx>
#include <gp_Vec.hxx>
#endif

namespace ltc {
namespace {
// Session settings stay outside the controller's object layout. Several test
// executables compile this translation unit independently under MSBuild.
std::map<const DocumentController *,std::optional<NestRequest>> nestSessions;

std::pair<std::vector<Vec3>, bool> extractImportedEndBoundaryAndPlanarity(
    const LibraryPart &source, const CutFeature &f) {
  if (source.geometry.isDrawn() || source.profile.isOpenProfile() || !f.isEndCut() || f.boundary3D.points.size() < 3) {
    return {{}, f.isClosed};
  }
  double minAx = std::numeric_limits<double>::infinity();
  double maxAx = -std::numeric_limits<double>::infinity();
  for (const auto &pt : f.boundary3D.points) {
    minAx = std::min(minAx, pt.x);
    maxAx = std::max(maxAx, pt.x);
  }
  if (!(maxAx - minAx > 1e-3)) {
    return {{}, f.isClosed};
  }
  const auto &pts = f.boundary3D.points;
  const std::size_t n = pts.size();
  const std::size_t maxSamples = 96;
  std::vector<Vec3> sampled;
  sampled.reserve(std::min(n, maxSamples) + 1);
  if (n <= maxSamples) {
    sampled = pts;
  } else {
    for (std::size_t k = 0; k < maxSamples; ++k) {
      const std::size_t idx = (k * n) / maxSamples;
      sampled.push_back(pts[idx]);
    }
  }
  if (f.isClosed && !sampled.empty() && (sampled.back() - sampled.front()).length() > 1e-4) {
    sampled.push_back(sampled.front());
  }
  for (auto &p : sampled) {
    p.x = std::round(p.x * 1e6) * 1e-6;
    p.y = std::round(p.y * 1e6) * 1e-6;
    p.z = std::round(p.z * 1e6) * 1e-6;
  }
  // Least-squares fit x = x0 + ky*y + kz*z to distinguish planar miter from 3D saddle
  double mx = 0.0, my = 0.0, mz = 0.0;
  for (const auto &p : sampled) { mx += p.x; my += p.y; mz += p.z; }
  const double invN = 1.0 / static_cast<double>(sampled.size());
  mx *= invN; my *= invN; mz *= invN;
  double syy = 0.0, szz = 0.0, syz = 0.0, sxy = 0.0, sxz = 0.0;
  for (const auto &p : sampled) {
    const double dy = p.y - my, dz = p.z - mz, dx = p.x - mx;
    syy += dy * dy; szz += dz * dz; syz += dy * dz;
    sxy += dx * dy; sxz += dx * dz;
  }
  const double det = syy * szz - syz * syz;
  double ky = 0.0, kz = 0.0;
  if (std::abs(det) > 1e-9) {
    ky = (sxy * szz - sxz * syz) / det;
    kz = (sxz * syy - sxy * syz) / det;
  }
  double maxRes = 0.0;
  for (const auto &p : sampled) {
    const double pred = mx + ky * (p.y - my) + kz * (p.z - mz);
    maxRes = std::max(maxRes, std::abs(p.x - pred));
  }
  const bool isPlanar = f.isClosed && (maxRes <= 0.05);
  return {std::move(sampled), isPlanar};
}

std::map<std::string,CamPart> resultSourceParts(const TubeDocument &doc) {
  std::map<std::string,CamPart> out;
  for(const auto &source:doc.library) {
    const auto registry=std::find_if(doc.layerProject.parts.begin(),doc.layerProject.parts.end(),[&](const auto &p){return p.id==source.id;});
    if(registry==doc.layerProject.parts.end())continue;
    CamPart part;part.id=source.id;part.name=source.name;part.demand=source.demand;part.craft=source.craft;
    part.profile=(source.geometry.isDrawn()&&source.geometry.drawSpec&&!source.geometry.drawSpec->authoredInSmartDraw&&source.geometry.drawSpec->smartFeatures.empty())?source.geometry.drawSpec->camProfile(source.seamAngle):source.geometry.camProfile.value_or(camProfileFor(source.profile,source.seamAngle));
    part.sectionKey=registry->sectionKey;part.topologyEpoch=registry->epoch;part.geometryRevision=source.geometryRevision;part.craftRevision=registry->craftRevision;
    part.source.originPartId=source.geometry.originPartId;
    part.source.nestIsolatedClone=source.geometry.nestIsolatedClone;
    part.source.contourVectors=source.geometry.contourVectors;
    part.source.preCorrectionProfile=source.geometry.preCorrectionProfile;
    part.source.partCorrections=source.geometry.partCorrections;
    if(source.geometry.isDrawn()&&source.geometry.drawSpec) {
      part.source.authoredInSmartDraw=source.geometry.drawSpec->authoredInSmartDraw;
      part.source.smartFeatures=source.geometry.drawSpec->smartFeatures;
      const CamProfile authoredBase=source.geometry.preCorrectionProfile.value_or(part.profile);
      if((part.source.authoredInSmartDraw||!part.source.smartFeatures.empty())&&
         std::abs(source.geometry.drawSpec->profile.length-authoredBase.lengthMm)>tol::coincident) {
        part.source.authoredLengthMm=source.geometry.drawSpec->profile.length;
      }
    }
    for(const auto &c:registry->contours) {
      const auto feature=std::find_if(source.features.features.begin(),source.features.features.end(),[&](const auto &f){return std::to_string(f.id)==c.localId;});
      part.contours.push_back({{part.id,part.topologyEpoch,c.localId},c.kind,c.layerId,feature!=source.features.features.end()&&feature->enabled,c.closed,c.planar,c.cutoffEnd,c.openCut,c.groupTag,c.endBoundary3D});
    }
    out.emplace(part.id,std::move(part));
  }
  return out;
}
std::map<std::string,CamProfile> resultProfiles(const std::map<std::string,CamPart> &sources) {
  std::map<std::string,CamProfile> out;for(const auto &[id,source]:sources)out.emplace(id,source.profile);return out;
}
}

DocumentController::DocumentController(QObject *parent) : QObject(parent) {
  workerThread_ = new QThread(this);
  worker_ = new PipelineWorker();
  worker_->moveToThread(workerThread_);

  connect(workerThread_, &QThread::finished, worker_, &QObject::deleteLater);
  connect(worker_, &PipelineWorker::stageStarted, this,
          &DocumentController::onStageStarted);
  connect(worker_, &PipelineWorker::pipelineComplete, this,
          &DocumentController::onPipelineComplete);

  qRegisterMetaType<CamGenerationResult>();
  connect(worker_, &PipelineWorker::camComplete, this, [this](const CamGenerationResult &r) {
    const bool accepted=r.isOk()&&completeCamGeneration(r.value());
    emit generateComplete(accepted,r.isErr()?QStringList{QString::fromStdString(r.error().message)}:
      (accepted?QStringList{}:QStringList{"CAM result discarded: context changed or cancelled"}));
  });
  workerThread_->start();
}

DocumentController::~DocumentController() {
  nestSessions.erase(this);
  workerThread_->quit();
  workerThread_->wait();
}
const std::optional<NestRequest> &DocumentController::nestSessionSettings() const {
  static const std::optional<NestRequest> empty;
  const auto found=nestSessions.find(this);
  return found==nestSessions.end()?empty:found->second;
}
void DocumentController::seedNestSessionSettings(double stockLengthMm, double gapMm, double reservedTailMm) {
  NestRequest req = nestSessions[this].value_or(NestRequest{});
  req.stockLengthMm = std::max(500.0, stockLengthMm);
  req.gapMm = std::max(0.0, gapMm);
  req.reservedTailMm = std::max(0.0, reservedTailMm);
  nestSessions[this] = std::move(req);
}

const TubeDocument &DocumentController::doc() const { return doc_; }
TubeDocument &DocumentController::docMutable() { return doc_; }

bool DocumentController::isDirty() const { return doc_.layerProject.contentRevision!=savedRevision_; }
bool DocumentController::isGenerating() const { return generating_; }

bool DocumentController::hasToolpaths() const {
  return !doc_.toolpaths.paths.empty();
}

bool DocumentController::hasFeatures() const {
  return !doc_.features.features.empty();
}

void DocumentController::markDirty() {
  if(generating_||playbackBusy_||doc_.layerProject.contentRevision==std::numeric_limits<std::uint64_t>::max())return;
  ++doc_.layerProject.contentRevision;
  setDirty(true);
  emit documentChanged();
}
io::LtcpProject DocumentController::captureProject() {
  if(generating_||playbackBusy_)throw LayerError("Workspace is busy - stop before capturing project");
  // Synchronize only a temporary authoring view. Failed Save/capture must not
  // mutate the live Library as a side effect.
  auto candidate=doc_;
  const auto source=std::find_if(candidate.library.begin(),candidate.library.end(),[&](const auto &p){return p.id==layerWorkspace_.partId;});
  if(source!=candidate.library.end()) {
    source->profile=doc_.profile;source->geometry=doc_.importedGeom;
    source->features=doc_.features;source->seamAngle=doc_.seamAngle;
  }
  return capturePortableProject(candidate);
}
DocumentSnapshot DocumentController::captureSnapshot() {
  if (generating_ || playbackBusy_)
    throw LayerError("Workspace is busy - stop before capturing snapshot");
  storeActiveSource();
  return {doc_, layerWorkspace_.partId, isDirty()};
}
bool DocumentController::restoreSnapshot(const DocumentSnapshot &snapshot, QString *error) {
  auto fail=[&](const QString &message){if(error)*error=message;return false;};
  if(generating_||playbackBusy_)return fail("Workspace is busy - stop before restoring snapshot");
  if (doc_.layerProject.generation == std::numeric_limits<std::uint64_t>::max())
    return fail("Project generation exhausted");
  // Validate the candidate without touching the live document or selection.
  const auto &candidate = snapshot.document;
  try {
    const LayerWorkspace empty;
    previewLayers(candidate.layerProject, empty, editLayers(candidate.layerProject, empty));
    std::set<std::string> ids;
    if (candidate.library.size() != candidate.layerProject.parts.size())
      throw LayerError("Snapshot source registry does not match Library");
    for (const auto &source : candidate.library) {
      if (source.id.empty() || !ids.insert(source.id).second || source.demand < 0 || source.demand > 9999)
        throw LayerError("Invalid snapshot part identity or demand");
      const auto &p = source.profile;
      for (double value : {p.outerRadius, p.width, p.height, p.cornerRadius,
                           p.wallThickness, p.length, source.seamAngle})
        if (!std::isfinite(value)) throw LayerError("Invalid snapshot profile");
      if (p.length <= 0 || p.wallThickness < 0 ||
          (p.isRound() ? p.outerRadius <= 0 :
           ((!p.isRectangular()&&!p.isOpenProfile()&&p.type!=ProfileType::Ellipse&&p.type!=ProfileType::Stadium) || p.width <= 0 || p.height <= 0)))
        throw LayerError("Invalid snapshot profile dimensions");
      const auto part = std::find_if(candidate.layerProject.parts.begin(), candidate.layerProject.parts.end(),
          [&](const auto &item) { return item.id == source.id; });
      if (part == candidate.layerProject.parts.end() || part->epoch == 0)
        throw LayerError("Snapshot has a dangling source part");
      if (part->sectionKey != stockSectionKey(source.profile, candidate.systemConfig.partThicknessDifferentiation))
        throw LayerError("Snapshot profile and stock section disagree");
      std::set<std::string> featureIds, bindings;
      for (const auto &feature : source.features.features) {
        if (feature.id < 0 || !featureIds.insert(std::to_string(feature.id)).second)
          throw LayerError("Invalid snapshot feature identity");
        for (const auto &point : feature.boundary3D.points)
          if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z))
            throw LayerError("Invalid snapshot feature geometry");
        for (const auto &point : feature.boundary2D.points)
          if (!std::isfinite(point.x) || !std::isfinite(point.y))
            throw LayerError("Invalid snapshot feature geometry");
      }
      for (const auto &binding : part->contours) {
        if (!featureIds.contains(binding.localId) || !bindings.insert(binding.localId).second ||
            (binding.kind != ContourKind::Cutoff && binding.kind != ContourKind::Hole && binding.kind != ContourKind::Mark) ||
            std::none_of(candidate.layerProject.layers.begin(), candidate.layerProject.layers.end(),
                [&](const auto &layer) { return layer.id == binding.layerId; }))
          throw LayerError("Invalid snapshot contour binding");
      }
      if (bindings != featureIds) throw LayerError("Snapshot feature bindings are incomplete");
      validateCraftState(source.craft,*part);
    }
    std::set<std::string> registryIds, resultIds;
    for (const auto &part : candidate.layerProject.parts)
      if (!ids.contains(part.id) || !registryIds.insert(part.id).second)
        throw LayerError("Invalid snapshot source registry");
    for (const auto &result : candidate.layerProject.results) {
      if (result.id.empty() || !resultIds.insert(result.id).second || result.placements < 0)
        throw LayerError("Invalid snapshot result identity");
      if(result.stock && !validResultStock(*result.stock))throw LayerError("Invalid snapshot stock accounting");
      for (const auto &id : result.partIds)
        if (!ids.contains(id)) throw LayerError("Snapshot result refers to a missing part");
    }
    auto validationProject=candidate.layerProject;
    for(auto &result:validationProject.results)result.stale.clear();
    for(std::size_t ri=0;ri<validationProject.results.size();++ri) {
      const auto &result=validationProject.results[ri];
      const bool wasStale=!candidate.layerProject.results[ri].stale.empty();
      auto checkProject=validationProject;
      if(wasStale) {
        const auto stamped=candidate.resultInputs.find(result.id);
        if(stamped!=candidate.resultInputs.end()) {
          for(auto &p:checkProject.parts)if(p.id==stamped->second.sectionPartId)p.sectionKey=stamped->second.sectionKey;
          for(const auto &stamp:stamped->second.inputStamps) {
            auto p=std::find_if(checkProject.parts.begin(),checkProject.parts.end(),[&](const auto &v){return v.id==stamp.partId;});
            if(p==checkProject.parts.end())continue;
            p->sectionKey=stamped->second.sectionKey;
            for(const auto &cid:stamp.contourIds)
              if(std::none_of(p->contours.begin(),p->contours.end(),[&](const auto &c){return c.localId==cid;}))
                p->contours.push_back({cid,ContourKind::Hole,layerId(1)});
          }
        }
      }
      const auto state=checkResultAction(checkProject,result.id,ResultAction::Nest);
      if(!state.allowed && !result.locked)throw LayerError(state.reason);
      if(result.locked) {
        auto unlocked=checkProject;
        auto row=std::find_if(unlocked.results.begin(),unlocked.results.end(),[&](const auto &r){return r.id==result.id;});row->locked=false;
        const auto structural=checkResultAction(unlocked,result.id,ResultAction::Nest);
        if(!structural.allowed)throw LayerError(structural.reason);
      }
    }
  } catch (const LayerError &ex) { return fail(QString::fromStdString(ex.what())); }
  replaceValidatedDocument(snapshot);return true;
}
void DocumentController::replaceValidatedDocument(DocumentSnapshot snapshot) {
  auto restored=std::move(snapshot.document);
  cancelCamGeneration();restored.camCache.clear();
  presentationScene_.reset();presentationCache_.reset();
  restored.layerProject.generation = doc_.layerProject.generation + 1;
  if(snapshot.dirty&&restored.layerProject.contentRevision==0)restored.layerProject.contentRevision=1;
  doc_ = std::move(restored);
  savedRevision_=snapshot.dirty?doc_.layerProject.contentRevision-1:doc_.layerProject.contentRevision;
  projectFilename_.clear();
  lastProjectNotice_.clear();
  layerWorkspace_={};
  layerWorkspace_.activeLayerId=layerId(1);
  const auto current=std::find_if(doc_.layerProject.parts.begin(),doc_.layerProject.parts.end(),
      [&](const auto &part){return part.id==snapshot.currentPartId;});
  layerWorkspace_.partId=current!=doc_.layerProject.parts.end()?current->id:
      (doc_.layerProject.parts.empty()?std::string():doc_.layerProject.parts.front().id);
  selection_.clear(); playbackBusy_=false; generating_=false;
  const auto source = std::find_if(doc_.library.begin(), doc_.library.end(),
      [&](const auto &part) { return part.id == layerWorkspace_.partId; });
  if (source != doc_.library.end()) loadSource(*source);
  else { doc_.toolpaths={}; doc_.machinePaths={}; doc_.gcode={}; doc_.pipelineState={}; refreshPreviewGate(); }
  setDirty(snapshot.dirty);
  emit systemConfigChanged(); emit reportQuotationChanged(); emit reportTemplatesChanged();
  emit libraryChanged(); emit currentPartChanged(); emit selectionChanged(); emit layersChanged();
  emit featuresChanged(); emit documentChanged();
}
bool DocumentController::newProject(bool discardChanges, QString *error) {
  auto fail=[&](const QString &message){if(error)*error=message;return false;};
  if(generating_||playbackBusy_)return fail("Workspace is busy - stop before creating a project");
  if(isDirty()&&!discardChanges)return fail("Project has unsaved changes; choose Save or discard explicitly");
  if (doc_.layerProject.generation == std::numeric_limits<std::uint64_t>::max())
    return fail("Project generation exhausted");
  const auto generation = doc_.layerProject.generation + 1;
  const auto retainedSys = doc_.systemConfig;
  const auto retainedTemplates = doc_.reportUserTemplates;
  ReportQuotationConfig retainedQuoteMeta;
  retainedQuoteMeta.priceUnit = doc_.reportQuotation.priceUnit;
  retainedQuoteMeta.customCurrencies = doc_.reportQuotation.customCurrencies;
  cancelCamGeneration();
  doc_=TubeDocument{}; doc_.layerProject.generation=generation;
  doc_.systemConfig = retainedSys;
  doc_.reportUserTemplates = retainedTemplates;
  doc_.reportQuotation = retainedQuoteMeta;
  savedRevision_=0;projectFilename_.clear();lastProjectNotice_.clear();
  layerWorkspace_={}; layerWorkspace_.activeLayerId=layerId(1);
  selection_.clear(); doc_.nextStableId=1; layerPreviewBlocked_=false; nestSessions.erase(this); setDirty(false);
  emit systemConfigChanged(); emit reportQuotationChanged();
  emit libraryChanged(); emit currentPartChanged(); emit selectionChanged(); emit layersChanged();
  emit featuresChanged(); emit documentChanged();
  return true;
}
bool DocumentController::retainSnapshot(const QString &filename, QString *error) {
  const auto name=filename.trimmed();
  static const QRegularExpression valid(QStringLiteral(R"(^[^<>:"/\\|?*\x00-\x1f]+\.review\.json$)"),
      QRegularExpression::CaseInsensitiveOption);
  if (!valid.match(name).hasMatch()) {
    if(error)*error="Use a filename ending in .review.json (no path).";
    return false;
  }
  try {
    auto snapshot=captureSnapshot();
    snapshot.document.info.name=name.toStdString();
    retainedSnapshot_=std::move(snapshot); retainedName_=name;
    emit documentChanged();
    return true;
  } catch (const LayerError &ex) {
    if(error)*error=QString::fromStdString(ex.what());
    return false;
  }
}
bool DocumentController::openRetainedSnapshot(QString *error) {
  if (!retainedSnapshot_) { if(error)*error="No snapshot retained in this session"; return false; }
  auto candidate=*retainedSnapshot_;candidate.dirty=true;
  return restoreSnapshot(candidate,error);
}

LayerWorkspace DocumentController::layerWorkspace() const {
  auto w = layerWorkspace_;
  w.busy = generating_ || playbackBusy_;
  w.selected.clear();
  if (!w.resultContext && !doc_.layerProject.parts.empty()) {
    const auto part = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
        [&](const auto &p) { return p.id == w.partId; });
    if (part != doc_.layerProject.parts.end())
      for (int id : selectedFeatureIds())
        w.selected.push_back({part->id, part->epoch, std::to_string(id)});
  }
  return w;
}

PartCorrectionContext DocumentController::capturePartCorrectionContext() const {
  PartCorrectionContext context;
  const auto workspace = layerWorkspace();
  context.token = layerToken(doc_.layerProject, workspace);
  context.generation = doc_.layerProject.generation;
  context.revision = doc_.layerProject.contentRevision;
  context.partId = workspace.partId;
  context.resultContext = workspace.resultContext;
  const auto part = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
      [&](const auto &item) { return item.id == workspace.partId; });
  if (part != doc_.layerProject.parts.end()) context.epoch = part->epoch;
  return context;
}

bool DocumentController::commitPartCorrection(
    const PartCorrectionContext &expected, TubeDocument candidate,
    const std::set<std::string> &affectedParts, QString *error) {
  const auto fail = [&](const QString &message) {
    if (error) *error = message;
    return false;
  };
  if (generating_ || playbackBusy_)
    return fail(QStringLiteral("Workspace is busy - wait until stopped"));
  const auto current = capturePartCorrectionContext();
  if (expected.resultContext || current.resultContext || expected.partId.empty() ||
      expected.generation != current.generation || expected.revision != current.revision ||
      expected.token != current.token || expected.partId != current.partId ||
      expected.epoch != current.epoch)
    return fail(QStringLiteral("Context changed - reopen Part correction"));
  const auto source = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
      [&](const auto &part) { return part.id == expected.partId && part.epoch == expected.epoch; });
  if (source == doc_.layerProject.parts.end())
    return fail(QStringLiteral("Source Part is no longer available"));
  for (const auto &result : doc_.layerProject.results) {
    if (!result.locked) continue;
    const bool affected = std::any_of(result.partIds.begin(), result.partIds.end(),
        [&](const auto &partId) { return affectedParts.contains(partId); });
    if (affected)
      return fail(QStringLiteral("Affected Result is locked - unlock before Part correction"));
  }
  if (doc_.layerProject.contentRevision == std::numeric_limits<std::uint64_t>::max())
    return fail(QStringLiteral("Project revision capacity reached"));

  for (auto &result : candidate.layerProject.results) {
    const bool affected = std::any_of(result.partIds.begin(), result.partIds.end(),
        [&](const auto &partId) { return affectedParts.contains(partId); });
    if (affected) result.stale.insert("PartCorrectionChanged");
  }

  bool changed = false;
  try {
    changed = capturePortableProject(candidate).project.parts != capturePortableProject(doc_).project.parts;
  } catch (const std::exception &exception) {
    return fail(QString::fromUtf8(exception.what()));
  }
  if (!changed) return true;

  const auto beforeSnap = captureSnapshot();
  const auto beforeWorkspace = layerWorkspace_;

  candidate.layerProject.generation = doc_.layerProject.generation;
  candidate.layerProject.contentRevision = doc_.layerProject.contentRevision + 1;
  for (const auto &partId : affectedParts) candidate.camCache.erase(partId);
  candidate.pipelineState.invalidateFrom(PipelineStage::Toolpath);
  doc_ = std::move(candidate);
  cancelCamGeneration();

  pushUndoSnapshot(beforeSnap, beforeWorkspace, true);

  if (!layerWorkspace_.resultContext && !layerWorkspace_.partId.empty() &&
      affectedParts.contains(layerWorkspace_.partId)) {
    compileCamPaths(layerWorkspace_.partId);
  }
  refreshPreviewGate();
  setDirty(true);
  emit libraryChanged();
  emit featuresChanged();
  emit layersChanged();
  emit documentChanged();
  emit camPresentationChanged();
  return true;
}

LayersDraft DocumentController::beginLayerEdit() const {
  return editLayers(layerProject(), layerWorkspace());
}
AssignDraft DocumentController::beginLayerAssign() const {
  return assignLayers(layerProject(), layerWorkspace());
}
LayerImpact DocumentController::commitLayers(const LayersDraft &draft) {
  auto candidate=doc_.layerProject;
  applyLayers(candidate,layerWorkspace(),draft);
  bool processChanged=false;
  for(size_t i=0;i<8;++i) {
    const auto &a=doc_.layerProject.layers[i];const auto &b=candidate.layers[i];
    processChanged|=a.intent!=b.intent||a.suggested!=b.suggested;
  }
  if(processChanged&&doc_.layerProcessRevision==std::numeric_limits<std::uint64_t>::max())
    throw LayerError("Layer process revision exhausted");
  auto impact = applyLayers(doc_.layerProject, layerWorkspace(), draft);
  if(processChanged) {
    ++doc_.layerProcessRevision;
    // Unaffected results have no dependency on the edited process rows. Advance
    // their catalogue stamp here, with that proof, never retrospectively at Save.
    for(auto &[id,inputs]:doc_.resultInputs) {
      const auto r=std::find_if(doc_.layerProject.results.begin(),doc_.layerProject.results.end(),[&](const auto &v){return v.id==id;});
      if(r!=doc_.layerProject.results.end()&&r->stale.empty())inputs.layerRevision=doc_.layerProcessRevision;
    }
  }
  finishLayerCommit(impact);
  return impact;
}
LayerImpact DocumentController::commitAssign(const AssignDraft &draft) {
  auto impact = applyAssign(doc_.layerProject, layerWorkspace(), draft);
  finishLayerCommit(impact);
  return impact;
}
void DocumentController::finishLayerCommit(const LayerImpact &impact) {
  if (!impact.changed)
    return;
  if (impact.affectedParts.contains(layerWorkspace_.partId)) {
    doc_.pipelineState.invalidateFrom(PipelineStage::Toolpath);
    layerPreviewBlocked_ = true;
  }
  setDirty(true);
  emit layersChanged();
  emit documentChanged();
}
void DocumentController::setActiveViewLayer(int slot) {
  if (slot >= 1 && slot <= 8 && !generating_ && !playbackBusy_)
    layerWorkspace_.activeLayerId = layerId(slot);
}
void DocumentController::setLayerResultContext(const std::string &resultId) {
  layerWorkspace_.resultContext = true;
  layerWorkspace_.resultId = resultId;
  emit layersChanged();
}
void DocumentController::setLayerPartContext() {
  if (std::none_of(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
                   [&](const auto &p) { return p.id == layerWorkspace_.partId; }) &&
      !doc_.layerProject.parts.empty())
    layerWorkspace_.partId = doc_.layerProject.parts.front().id;
  layerWorkspace_.resultContext = false;
  layerWorkspace_.resultId.clear();
  emit layersChanged();
}
void DocumentController::setPlaybackBusy(bool busy) {
  if (playbackBusy_ == busy)
    return;
  playbackBusy_ = busy;
  emit layersChanged();
}
bool DocumentController::canAssignLayers() const {
  const auto w = layerWorkspace();
  const auto part = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
                                [&](const auto &p) { return p.id == w.partId; });
  return !w.busy && !w.resultContext && part != doc_.layerProject.parts.end() &&
         !part->contours.empty();
}
bool DocumentController::canUseBasicCraft() const {
  if(!canAssignLayers())return false;
  const auto w=layerWorkspace();
  const auto part=std::find_if(doc_.layerProject.parts.begin(),doc_.layerProject.parts.end(),[&](const auto &p){return p.id==w.partId;});
  return part!=doc_.layerProject.parts.end()&&std::any_of(part->contours.begin(),part->contours.end(),[](const auto &c){return c.kind!=ContourKind::Mark;});
}
CraftDraft DocumentController::beginCraft(CraftOperation operation) const {
  if(!canUseBasicCraft())throw LayerError("Choose an available source part with cut contours");
  const auto w=layerWorkspace();
  const auto source=std::find_if(doc_.library.begin(),doc_.library.end(),[&](const auto &p){return p.id==w.partId;});
  if(source==doc_.library.end())throw LayerError("Source part unavailable");
  return editCraft(layerProject(),w,source->craft,operation);
}
LayerImpact DocumentController::previewCraftDraft(const CraftDraft &draft) const {
  const auto w=layerWorkspace();
  const auto source=std::find_if(doc_.library.begin(),doc_.library.end(),[&](const auto &p){return p.id==w.partId;});
  if(source==doc_.library.end())throw LayerError("Source part unavailable");
  return previewCraft(layerProject(),w,source->craft,draft,craftContours());
}
std::vector<CraftContour> DocumentController::craftContours() const {
  const auto w=layerWorkspace();
  const auto part=std::find_if(doc_.layerProject.parts.begin(),doc_.layerProject.parts.end(),[&](const auto &p){return p.id==w.partId;});
  if(part==doc_.layerProject.parts.end())throw LayerError("Source part unavailable");
  std::vector<CraftContour> contours;
  for(const auto &binding:part->contours) {
    const auto feature=std::find_if(doc_.features.features.begin(),doc_.features.features.end(),[&](const auto &f){return std::to_string(f.id)==binding.localId;});
    if(feature==doc_.features.features.end())throw LayerError("Source contour geometry unavailable");
    const auto &path=feature->boundary3D;
    std::optional<double> length;
    if(path.points.size()>=2&&std::all_of(path.points.begin(),path.points.end(),[](const auto &v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);})) {
      double measured=path.totalLength();
      if(path.isClosed)measured+=(path.points.back()-path.points.front()).length();
      if(std::isfinite(measured)&&measured>0)length=measured;
    }
    contours.push_back({binding.localId,binding.kind,length});
  }
  return contours;
}
bool DocumentController::layerPreviewBlocked() const { return layerPreviewBlocked_; }
namespace {
QString formatReportSectionLabel(const TubeProfile &p,
                                 CircleExpressionMode circleExpr,
                                 SystemUnitMode unitMode = SystemUnitMode::Metric) {
  const auto u = [unitMode](double mmVal) { return mmToSystemUnit(mmVal, unitMode); };
  if (p.isRound()) {
    if (circleExpr == CircleExpressionMode::Radius) {
      return QString("Circle R%1 \u00b7 t%2")
          .arg(u(p.outerRadius), 0, 'g', 12)
          .arg(u(p.wallThickness), 0, 'g', 12);
    }
    return QString("Circle D%1 \u00b7 t%2")
        .arg(u(p.outerRadius * 2.0), 0, 'g', 12)
        .arg(u(p.wallThickness), 0, 'g', 12);
  }
  const char *name =
      p.type == ProfileType::Square ? "Square" :
      p.type == ProfileType::Rectangular ? "Rectangle" :
      p.type == ProfileType::Ellipse ? "Ellipse" :
      p.type == ProfileType::Stadium ? "Stadium" :
      p.type == ProfileType::Angle ? "Angle steel" :
      p.type == ProfileType::HotRolledAngle ? "Hot-rolled angle" :
      p.type == ProfileType::Channel ? "Channel steel" :
      p.type == ProfileType::HotRolledChannel ? "Hot-rolled U steel" :
      p.type == ProfileType::FlatSteel ? "Flat steel" :
      p.type == ProfileType::CSteel ? "C steel" :
      p.type == ProfileType::TSteel ? "T steel" :
      p.type == ProfileType::HBeam ? "H-beam" : "Rectangle";
  return QString("%1 %2\u00d7%3 \u00b7 t%4")
      .arg(QString::fromUtf8(name))
      .arg(u(p.width), 0, 'g', 12)
      .arg(u(p.height), 0, 'g', 12)
      .arg(u(p.wallThickness), 0, 'g', 12);
}

double chainLength3D(const EdgeChain3D &chain) {
  if (chain.points.size() < 2) return 0.0;
  double total = 0.0;
  for (std::size_t i = 0; i + 1 < chain.points.size(); ++i) {
    total += (chain.points[i + 1] - chain.points[i]).length();
  }
  if (chain.isClosed && (chain.points.front() - chain.points.back()).length() > 1e-4) {
    total += (chain.points.front() - chain.points.back()).length();
  }
  return total;
}

double chainLength2D(const Contour2D &chain) {
  if (chain.points.size() < 2) return 0.0;
  double total = 0.0;
  for (std::size_t i = 0; i + 1 < chain.points.size(); ++i) {
    total += (chain.points[i + 1] - chain.points[i]).length();
  }
  if (chain.isClosed && (chain.points.front() - chain.points.back()).length() > 1e-4) {
    total += (chain.points.front() - chain.points.back()).length();
  }
  return total;
}

void syncSectionKeysAndStaleResultsForConfig(TubeDocument &doc) {
  const bool diffThick = doc.systemConfig.partThicknessDifferentiation;
  for (const auto &src : doc.library) {
    auto partIt = std::find_if(doc.layerProject.parts.begin(), doc.layerProject.parts.end(),
                               [&](const auto &p) { return p.id == src.id; });
    if (partIt != doc.layerProject.parts.end()) {
      partIt->sectionKey = stockSectionKey(src.profile, diffThick);
    }
  }
  for (auto &res : doc.layerProject.results) {
    const auto anchorIt = std::find_if(doc.layerProject.parts.begin(), doc.layerProject.parts.end(),
                                       [&](const auto &p) { return p.id == res.sectionPartId; });
    if (anchorIt != doc.layerProject.parts.end()) {
      auto stampIt = doc.resultInputs.find(res.id);
      if (stampIt != doc.resultInputs.end()) {
        stampIt->second.sectionKey = anchorIt->sectionKey;
      }
      bool sectionMismatch = false;
      for (const auto &pl : res.placementItems) {
        const auto pIt = std::find_if(doc.layerProject.parts.begin(), doc.layerProject.parts.end(),
                                      [&](const auto &p) { return p.id == pl.partId; });
        if (pIt != doc.layerProject.parts.end() && pIt->sectionKey != anchorIt->sectionKey) {
          sectionMismatch = true;
        }
      }
      if (sectionMismatch) {
        res.stale.insert("SectionRuleChanged");
      } else {
        res.stale.erase("SectionRuleChanged");
      }
    }
  }
}
} // namespace

double DocumentController::partUnitPrice(const std::string &partId) const {
  const auto it = doc_.reportQuotation.partUnitPrices.find(partId);
  if (it != doc_.reportQuotation.partUnitPrices.end() && std::isfinite(it->second) && it->second >= 0.0) {
    return it->second;
  }
  const auto srcIt = std::find_if(doc_.library.begin(), doc_.library.end(),
                                  [&](const auto &s) { return s.id == partId; });
  if (srcIt != doc_.library.end() && !srcIt->name.empty()) {
    const auto byName = doc_.reportQuotation.partUnitPrices.find("name:" + srcIt->name);
    if (byName != doc_.reportQuotation.partUnitPrices.end() &&
        std::isfinite(byName->second) && byName->second >= 0.0) {
      return byName->second;
    }
  }
  return 0.0;
}

bool DocumentController::setSystemConfig(const SystemConfig &cfg, QString *error) {
  if (cfg.accuracy.nonLineSegmentPoints < 4 ||
      !std::isfinite(cfg.accuracy.curvePointAngleDeg) || cfg.accuracy.curvePointAngleDeg <= 0.0 ||
      !std::isfinite(cfg.accuracy.identicalCoEdgeAccuracyMm) || cfg.accuracy.identicalCoEdgeAccuracyMm <= 0.0 ||
      !std::isfinite(cfg.accuracy.islandCoEdgeAccuracyMm) || cfg.accuracy.islandCoEdgeAccuracyMm <= 0.0 ||
      !std::isfinite(cfg.accuracy.minCoEdgeAccuracyMm) || cfg.accuracy.minCoEdgeAccuracyMm <= 0.0) {
    if (error) *error = "Algorithm accuracy values must be positive finite numbers.";
    return false;
  }
  for (const auto &preset : cfg.customHeadPresets) {
    std::string headErr;
    if (!validateCuttingHeadPreset(preset, &headErr)) {
      if (error) *error = QString::fromStdString(headErr);
      return false;
    }
  }
  const bool diffChanged = (doc_.systemConfig.partThicknessDifferentiation != cfg.partThicknessDifferentiation);
  const bool accuracyChanged = !(doc_.systemConfig.accuracy == cfg.accuracy);
  doc_.systemConfig = cfg;
  if (diffChanged) {
    syncSectionKeysAndStaleResultsForConfig(doc_);
  }
  if (accuracyChanged) {
    doc_.camCache.clear();
  }
  emit systemConfigChanged();
  emit libraryChanged();
  if (diffChanged) {
    emit layersChanged();
    emit documentChanged();
  }
  emit camPresentationChanged();
  return true;
}

bool DocumentController::setReportQuotation(const ReportQuotationConfig &quote, QString *error) {
  for (const auto &[key, price] : quote.partUnitPrices) {
    if (key.empty() || !std::isfinite(price) || price < 0.0) {
      if (error) *error = "Unit price of part must be a finite non-negative number (>= 0).";
      return false;
    }
  }
  doc_.reportQuotation = quote;
  if (doc_.reportQuotation.priceUnit.empty()) {
    doc_.reportQuotation.priceUnit = "CNY";
  }
  emit reportQuotationChanged();
  return true;
}

bool DocumentController::setReportUserTemplates(std::vector<ReportUserTemplate> templates, QString *error) {
  for (const auto &t : templates) {
    if (t.name.empty()) {
      if (error) *error = "Report template name cannot be empty.";
      return false;
    }
  }
  doc_.reportUserTemplates = std::move(templates);
  emit reportTemplatesChanged();
  return true;
}

ReportSnapshot DocumentController::reportSnapshot() const {
  if(layerWorkspace().busy) {
    ReportSnapshot unavailable;unavailable.status=ReportStatus::Busy;
    unavailable.reason="Workspace is busy - wait until stopped";return unavailable;
  }
  ReportBuildOptions opts;
  opts.enableLiveMetrics = false;
  opts.priceUnit = doc_.reportQuotation.priceUnit;
  std::vector<ReportSource> sources;sources.reserve(doc_.library.size());
  for(const auto &source:doc_.library) {
    if(source.geometry.nestIsolatedClone) {
      if(!source.geometry.originPartId.empty()) {
        opts.cloneToOriginPartId[source.id] = source.geometry.originPartId;
      }
      continue;
    }
    const auto part=std::find_if(doc_.layerProject.parts.begin(),doc_.layerProject.parts.end(),
      [&](const auto &p){return p.id==source.id;});
    std::string key;
    if(part!=doc_.layerProject.parts.end())key=partStockSection(*part);
    const auto &p=source.profile;
    const QString section = formatReportSectionLabel(p, CircleExpressionMode::Diameter);
    sources.push_back({source.id,source.name,key,section.toStdString(),p.length,source.demand});
  }
  return buildReportSnapshot(sources,doc_.layerProject,opts);
}

ReportSnapshot DocumentController::liveReportSnapshot() const {
  if (layerWorkspace().busy) {
    ReportSnapshot unavailable;
    unavailable.status = ReportStatus::Busy;
    unavailable.reason = "Workspace is busy - wait until stopped";
    return unavailable;
  }
  ReportBuildOptions opts;
  opts.enableLiveMetrics = true;
  opts.priceUnit = doc_.reportQuotation.priceUnit.empty() ? "CNY" : doc_.reportQuotation.priceUnit;

  std::vector<ReportSource> sources;
  sources.reserve(doc_.library.size());
  for (const auto &source : doc_.library) {
    if (source.geometry.nestIsolatedClone) {
      if (!source.geometry.originPartId.empty()) {
        opts.cloneToOriginPartId[source.id] = source.geometry.originPartId;
      }
      continue;
    }
    const auto part = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
                                   [&](const auto &p) { return p.id == source.id; });
    std::string key;
    if (part != doc_.layerProject.parts.end()) key = partStockSection(*part);
    const auto &p = source.profile;
    const QString section = formatReportSectionLabel(
        p, doc_.systemConfig.circleExpression, doc_.systemConfig.systemUnit);

    std::int64_t enabledContours = 0;
    double partCutLen = 0.0;
    for (const auto &f : source.features.features) {
      if (!f.enabled) continue;
      ++enabledContours;
      partCutLen += !f.boundary3D.points.empty() ? chainLength3D(f.boundary3D) : chainLength2D(f.boundary2D);
    }
    ReportSource rs;
    rs.id = source.id;
    rs.name = source.name;
    rs.sectionKey = key;
    rs.sectionLabel = section.toStdString();
    rs.lengthMm = p.length;
    rs.demand = source.demand;
    rs.contourCount = enabledContours;
    rs.cuttingLengthMm = partCutLen;
    rs.unitPrice = partUnitPrice(source.id);
    sources.push_back(std::move(rs));
  }

  for (const auto &res : doc_.layerProject.results) {
    if (!res.stale.empty()) continue;
    ReportRowLiveMetrics metrics;
    if (auto scene = buildResultScene(doc_, res.id)) {
      for (const auto &pl : scene->placements) {
        for (const auto &c : pl.contours) {
          if (c.suppressedByCoEdge) continue;
          if (!c.islandSubs.empty()) {
            for (const auto &sub : c.islandSubs) {
              metrics.cuttingLengthMm += chainLength3D(sub.boundary);
            }
          } else {
            ++metrics.contourCount;
            metrics.cuttingLengthMm += chainLength3D(c.boundary);
          }
        }
      }
    }
    opts.rowMetrics[res.id] = metrics;
  }

  return buildReportSnapshot(sources, doc_.layerProject, opts);
}
bool DocumentController::canUseResult(const std::string &resultId, ResultAction action) const {
  return checkResultAction(doc_.layerProject, resultId, action).allowed;
}
bool DocumentController::buildResultExportSummary(
    ResultScope scope, const QString &currentResultId,
    const QStringList &selectedResultIds, QString *summary,
    QString *error) const {
  if (generating_ || playbackBusy_) {
    if (error) *error = "Workspace is busy - wait until stopped";
    return false;
  }
  std::vector<std::string> selected;
  selected.reserve(selectedResultIds.size());
  for (const auto &id : selectedResultIds) selected.push_back(id.toStdString());
  std::string message;
  const auto result = ::ltc::buildResultExportSummary(
      doc_.layerProject, scope, currentResultId.toStdString(), selected, &message);
  if (!result) {
    if (error) *error = QString::fromStdString(message);
    return false;
  }
  if (summary) {
    const auto scopeName = [](ResultScope value) {
      switch (value) {
      case ResultScope::Current: return QStringLiteral("current");
      case ResultScope::Selected: return QStringLiteral("selected");
      case ResultScope::All: return QStringLiteral("all");
      }
      return QStringLiteral("current");
    };
    *summary = QStringLiteral("Scope: %1\nResults: %2\nPlacements: %3\nNo file written")
        .arg(scopeName(result->scope))
        .arg(result->resultIds.size())
        .arg(result->placements);
    for(const auto &id:result->resultIds) {
      const auto found=std::find_if(doc_.layerProject.results.begin(),doc_.layerProject.results.end(),
        [&](const auto &item){return item.id==id;});
      QStringList order;for(const auto &item:found->order)order<<QString::fromStdString(item);
      *summary+=QString("\n\nResult %1 · %2\n%3 placements / stock\nOrder: %4")
        .arg(QString::fromStdString(id),QString::fromStdString(found->stock && !found->stock->name.empty()?found->stock->name:id))
        .arg(found->placements).arg(order.join(QStringLiteral(" → ")));
      if(found->stock) {
        const auto &s=*found->stock;
        *summary+=QString("\nRepeats: %1\nStock: %2 mm · Spacing: %3 mm · Reserved tail: %4 mm\nUsed span: %5 mm · Remnant: %6 mm")
          .arg(s.repeats).arg(s.lengthMm,0,'g',12).arg(s.gapMm,0,'g',12).arg(s.reservedTailMm,0,'g',12)
          .arg(s.usedSpanMm,0,'g',12).arg(std::max(0.,s.lengthMm-s.usedSpanMm),0,'g',12);
      } else *summary+="\nStock / repeats / spacing / tail / span / remnant: unavailable from this result";
      // Only fresh results reach this point. Their source intents remain valid
      // under the existing stale gate; this is provenance, not generated paths.
      const std::set<std::string> sources(found->partIds.begin(),found->partIds.end());
      for(const auto &sourceId:sources) {
        const auto part=std::find_if(doc_.layerProject.parts.begin(),doc_.layerProject.parts.end(),
            [&](const auto &p){return p.id==sourceId;});
        const auto source=std::find_if(doc_.library.begin(),doc_.library.end(),
            [&](const auto &p){return p.id==sourceId;});
        if(part==doc_.layerProject.parts.end()||source==doc_.library.end()||source->craft.epoch!=part->epoch) {
          *summary+=QString("\nSource %1 · Craft intent provenance unavailable").arg(QString::fromStdString(sourceId));continue;
        }
        *summary+=QString("\nSource %1 · Craft revision %2 · epoch %3 (fresh source intent)")
            .arg(QString::fromStdString(sourceId)).arg(part->craftRevision).arg(part->epoch);
        std::set<std::string> contours;
        for(const auto &placement:found->placementItems)if(placement.partId==sourceId)
          contours.insert(placement.contourIds.begin(),placement.contourIds.end());
        if(contours.empty()) {*summary+="\nPlacement-contour provenance unavailable";continue;}
        for(const auto &localId:contours) {
          const auto intent=source->craft.contours.find(localId);
          *summary+=QString("\n  Contour %1 · ").arg(QString::fromStdString(localId));
          if(intent==source->craft.contours.end()||!intent->second.compensation) {*summary+="no compensation";continue;}
          const auto &comp=*intent->second.compensation;
          const QString side=comp.side==CompensationSide::Automatic?"automatic":comp.side==CompensationSide::Inward?"inward":"outward";
          *summary+=QString("Compensation: %1 %2 mm (intent only)").arg(side).arg(comp.distance,0,'g',12);
        }
      }
    }
  }
  return true;
}
bool DocumentController::prepareResultPlayback(const std::string &resultId,
                                               std::vector<std::string> *order,
                                               QString *error) const {
  if (generating_ || playbackBusy_) {
    if (error) *error = "Workspace is busy - wait until stopped";
    return false;
  }
  std::string message;
  const auto plan = ::ltc::buildResultPlaybackPlan(doc_.layerProject, resultId, &message);
  if (!plan) {
    if (error) *error = QString::fromStdString(message);
    return false;
  }
  if (order) *order = plan->contourIds;
  return true;
}
bool DocumentController::sortResult(const std::string &resultId,
                                    const std::vector<std::string> &order,
                                    QString *error) {
  if (generating_ || playbackBusy_) {
    if (error) *error = "Workspace is busy - wait until stopped";
    return false;
  }
  const auto before = std::find_if(doc_.layerProject.results.begin(), doc_.layerProject.results.end(),
      [&](const auto &item) { return item.id == resultId; });
  const auto beforeOrder = before == doc_.layerProject.results.end()
      ? std::vector<std::string>{} : before->order;
  std::string message;
  const auto beforeSnapshot=captureSnapshot(); const auto beforeWorkspace=layerWorkspace_;
  if (!applyManualSort(doc_.layerProject, resultId, order, &message)) {
    if (error) *error = QString::fromStdString(message);
    return false;
  }
  pushUndoSnapshot(beforeSnapshot,beforeWorkspace);
  if (beforeOrder != order) {
    setDirty(true);
    emit layersChanged();
    emit documentChanged();
  }
  return true;
}
bool DocumentController::sortResultAlongY(const std::string &id,QString *error) {
  if(generating_||playbackBusy_){if(error)*error="Workspace is busy - wait until stopped";return false;}
  storeActiveSource();std::string message;const auto plan=::ltc::sortResultAlongY(doc_,id,&message);
  if(!plan){if(error)*error=QString::fromStdString(message);return false;}return sortResult(id,plan->order,error);
}
bool DocumentController::sortResultByFace(const std::string &id,double length,QString *error) {
  if(generating_||playbackBusy_){if(error)*error="Workspace is busy - wait until stopped";return false;}
  storeActiveSource();std::string message;const auto plan=::ltc::sortResultByFace(doc_,id,length,&message);
  if(!plan){if(error)*error=QString::fromStdString(message);return false;}return sortResult(id,plan->order,error);
}
bool DocumentController::stepResultOrder(const std::string &id,const std::string &key,StaticOrderStep step,QString *error) {
  if(!canUseResult(id,ResultAction::Sort)){if(error)*error="Result sort is unavailable";return false;}
  const auto &results=doc_.layerProject.results;const auto r=std::find_if(results.begin(),results.end(),[&](const auto &v){return v.id==id;});
  const auto plan=stepResultContourOrder(r->order,key,step);return sortResult(id,plan.order,error);
}
bool DocumentController::setResultLocked(const std::string &resultId,bool locked,QString *error) {
  const auto fail=[&](const QString &message){if(error)*error=message;return false;};
  if(generating_||playbackBusy_)return fail("Workspace is busy - wait until stopped");
  auto &project=doc_.layerProject;
  const auto result=std::find_if(project.results.begin(),project.results.end(),[&](const auto &r){return r.id==resultId;});
  if(result==project.results.end())return fail("Result is not available");
  if(result->locked==locked)return true;
  if(project.contentRevision==std::numeric_limits<std::uint64_t>::max())return fail("Project revision capacity reached");
  // Unlocking stale retained rows must remain possible before an explicit
  // rebuild. No source revision, placement or stale reason changes here.
  result->locked=locked;++project.contentRevision;setDirty(true);
  emit layersChanged();emit documentChanged();return true;
}
bool DocumentController::autoNest(NestScope scope, const std::vector<std::string>& checkedPartIds,
                                  double stockLengthMm, double gapMm, double reservedTailMm,
                                  QString *error) {
  return autoNest(scope, checkedPartIds, {}, stockLengthMm, gapMm, reservedTailMm, error);
}
bool DocumentController::autoNest(NestScope scope, const std::vector<std::string>& checkedPartIds,
                                  const std::unordered_map<std::string, double>& stockByPart,
                                  double stockLengthMm, double gapMm, double reservedTailMm,
                                  QString *error) {
  return autoNest(scope, checkedPartIds, stockByPart, {}, stockLengthMm, gapMm, reservedTailMm, error);
}
bool DocumentController::autoNest(NestScope scope, const std::vector<std::string>& checkedPartIds,
                                  const std::unordered_map<std::string,double>& stockByPart,
                                  const std::unordered_map<std::string,int>& availabilityByPart,
                                  double stockLengthMm, double gapMm, double reservedTailMm, QString *error) {
  if (generating_ || playbackBusy_) { if (error) *error = "Workspace is busy - wait until stopped"; return false; }
  NestRequest request; request.scope=scope; request.stockLengthMm=stockLengthMm;
  request.gapMm=gapMm; request.reservedTailMm=reservedTailMm;
  const std::unordered_set<std::string> checked(checkedPartIds.begin(),checkedPartIds.end());
  for (const auto &part : doc_.layerProject.parts) {
    auto source=std::find_if(doc_.library.begin(),doc_.library.end(),
      [&](const auto &value){return value.id==part.id;});
    if(source!=doc_.library.end()&&source->geometry.nestIsolatedClone)continue;
    const double length = source!=doc_.library.end() ? source->profile.length :
      (doc_.profile.length > 0 ? doc_.profile.length : 100.0);
    const int demand = source!=doc_.library.end() ? source->demand : 1;
    const std::string name = source!=doc_.library.end() ? source->name : part.id;
    const auto stock = stockByPart.find(part.id);
    request.parts.push_back({part.id,name,length,demand,checked.contains(part.id),
                             stock == stockByPart.end() ? 0.0 : stock->second,
                             availabilityByPart.contains(part.id) ? availabilityByPart.at(part.id) : 999});
  }
  return autoNest(std::move(request),error);
}
bool DocumentController::autoNest(NestRequest request,QString *error) {
  if(generating_||playbackBusy_){if(error)*error="Workspace is busy - wait until stopped";return false;}
  const auto beforeSnapshot=captureSnapshot();const auto beforeWorkspace=layerWorkspace_;
  if (request.accuracy == AlgorithmAccuracyConfig{}) {
    request.accuracy = doc_.systemConfig.accuracy;
  }
  request.sourcePartsByPart=resultSourceParts(doc_);request.profilesByPart=resultProfiles(request.sourcePartsByPart);
  const auto requested=request.parts;request.parts.clear();
  for(const auto &binding:doc_.layerProject.parts) {
    if(!request.sourcePartsByPart.contains(binding.id)){if(error)*error="Nest source geometry is unavailable";return false;}
    const auto &source=request.sourcePartsByPart.at(binding.id);
    if(source.source.nestIsolatedClone) {
      int lockedRetained = 0;
      for(const auto &r : doc_.layerProject.results) {
        if(!r.locked) continue;
        lockedRetained += static_cast<int>(std::count(r.partIds.begin(), r.partIds.end(), binding.id)) *
                          (r.stock ? r.stock->repeats : 1);
      }
      if(lockedRetained <= 0) continue;
      NestPartInput cloneInput;
      cloneInput.id = binding.id;
      cloneInput.name = source.name;
      cloneInput.lengthMm = axialEnvelopeMaxMm(source.profile);
      cloneInput.demand = lockedRetained;
      cloneInput.checked = true;
      request.parts.push_back(std::move(cloneInput));
      continue;
    }
    const auto old=std::find_if(requested.begin(),requested.end(),[&](const auto &p){return p.id==binding.id;});
    NestPartInput part=old==requested.end()?NestPartInput{}:*old;
    part.id=binding.id;part.name=source.name;part.lengthMm=axialEnvelopeMaxMm(source.profile);part.demand=source.demand;
    request.parts.push_back(std::move(part));
  }
  const auto before=doc_.layerProject.results;
  auto candidateDoc = doc_;
  std::string message;
  if (!buildAutoNest(candidateDoc.layerProject,request,&message)) { if (error) *error=QString::fromStdString(message); return false; }
  for (auto &res : candidateDoc.layerProject.results) {
    if (res.locked || !res.stale.empty() || res.placementItems.empty()) continue;
    if (auto safe = ::ltc::sortResultPhysicallySafe(candidateDoc, res.id)) {
      res.order = std::move(safe->order);
    }
  }
  nestSessions[this]=request;
  if (candidateDoc.layerProject.results == before) return true;
  if (candidateDoc.layerProject.contentRevision == doc_.layerProject.contentRevision) {
    if (candidateDoc.layerProject.contentRevision == std::numeric_limits<std::uint64_t>::max()) {
      if (error) *error = "Project revision capacity reached";
      return false;
    }
    ++candidateDoc.layerProject.contentRevision;
  }
  doc_.layerProject = std::move(candidateDoc.layerProject);
  storeActiveSource();
  for(const auto &result:doc_.layerProject.results) {
    const auto old=std::find_if(before.begin(),before.end(),[&](const auto &r){return r.id==result.id;});
    if(old==before.end()||*old!=result)captureResultInputs(doc_,result.id);
  }
  pushUndoSnapshot(beforeSnapshot,beforeWorkspace);
  setDirty(true); layerWorkspace_.resultContext=false; layerWorkspace_.resultId.clear();
  emit layersChanged(); emit documentChanged(); return true;
}
bool DocumentController::createManualStock(const std::string &partId, double stockLengthMm,
                                           double gapMm, double reservedTailMm, QString *error,int repeats,
                                           bool allowIdenticalCoEdge,
                                           bool allowIslandCoEdge,
                                           bool islandSamePartsOnly,
                                           IslandToolpathMode islandToolpath) {
  if (generating_ || playbackBusy_) { if (error) *error = "Workspace is busy - wait until stopped"; return false; }
  auto source = std::find_if(doc_.library.begin(), doc_.library.end(), [&](const auto &item) { return item.id == partId; });
  const auto part = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(), [&](const auto &item) { return item.id == partId; });
  if (part == doc_.layerProject.parts.end()) { if (error) *error = "Part is not available"; return false; }
  const QString name = source != doc_.library.end() ? QString::fromStdString(source->name) + " · Manual stock" : QString::fromStdString(partId) + " · Manual stock";
  std::string message;
  const auto beforeSnapshot=captureSnapshot(); const auto beforeWorkspace=layerWorkspace_;
  if (!::ltc::createManualStock(doc_.layerProject, partId, name.toStdString(), stockLengthMm, gapMm, reservedTailMm, &message,repeats,
                                allowIdenticalCoEdge, allowIslandCoEdge, islandSamePartsOnly, islandToolpath,
                                doc_.systemConfig.accuracy)) {
    if (error) *error = QString::fromStdString(message); return false;
  }
  storeActiveSource();captureResultInputs(doc_,doc_.layerProject.results.back().id);
  pushUndoSnapshot(beforeSnapshot,beforeWorkspace);
  setDirty(true); emit layersChanged(); emit documentChanged(); return true;
}

bool DocumentController::verifyResult3DNonOverlap(const std::string &resultId,
                                                  double *maxOverlapVolumeMm3,
                                                  QString *error) const {
  if (maxOverlapVolumeMm3) *maxOverlapVolumeMm3 = 0.0;
  const auto rIt = std::find_if(doc_.layerProject.results.begin(), doc_.layerProject.results.end(),
                                [&](const auto &r) { return r.id == resultId; });
  if (rIt == doc_.layerProject.results.end()) {
    if (error) *error = QStringLiteral("Result is not available");
    return false;
  }
  if (rIt->placementItems.size() < 2) return true;
  const auto sources = resultSourceParts(doc_);
  double maxVol = 0.0;
  for (std::size_t i = 1; i < rIt->placementItems.size(); ++i) {
    const auto &pa = rIt->placementItems[i - 1];
    const auto &pb = rIt->placementItems[i];
    if (sources.contains(pa.partId) && sources.contains(pb.partId)) {
      const double minSafeStep = deltaTouchPart(sources.at(pa.partId), pa, sources.at(pb.partId), pb);
      const double actualStep = pb.offsetMm - pa.offsetMm;
      if (actualStep + tol::gapClose < minSafeStep) {
        if (error) *error = QStringLiteral("3D axial envelope overlap detected between placements %1 and %2")
                                .arg(QString::fromStdString(pa.id), QString::fromStdString(pb.id));
        return false;
      }
    }
#ifdef LTC_HAS_OCCT
    const auto buildPlacedShape = [&](const ResultPlacement &pl, TopoDS_Shape &outShape) -> bool {
      const auto srcIt = std::find_if(doc_.library.begin(), doc_.library.end(),
                                      [&](const auto &s) { return s.id == pl.partId; });
      if (srcIt == doc_.library.end()) return false;
      TopoDS_Shape base;
      if (srcIt->geometry.isDrawn() && srcIt->geometry.drawSpec) {
        std::string errStr;
        double shiftX = 0.0;
        base = OcctPartBuilder::buildSolidShape(*srcIt->geometry.drawSpec, errStr, &shiftX);
        if (base.IsNull()) return false;
        if (std::abs(shiftX) > 1e-9) {
          gp_Trsf shiftTrsf;
          shiftTrsf.SetTranslation(gp_Vec(-shiftX, 0.0, 0.0));
          base = BRepBuilderAPI_Transform(base, shiftTrsf, true).Shape();
        }
      } else if (srcIt->geometry.isSTEP() && srcIt->acceptedAsset && !srcIt->acceptedAsset->bytes.empty()) {
        QTemporaryDir dir;
        if (!dir.isValid()) return false;
        const QString stepPath = dir.filePath("verify.step");
        QFile f(stepPath);
        if (!f.open(QIODevice::WriteOnly) ||
            f.write(reinterpret_cast<const char *>(srcIt->acceptedAsset->bytes.data()),
                    static_cast<qint64>(srcIt->acceptedAsset->bytes.size())) !=
                static_cast<qint64>(srcIt->acceptedAsset->bytes.size()))
          return false;
        f.close();
        OcctTubeAnalyzer analyzer;
        auto reader = GeometryFactory::createStepReader();
        StepImportStage stage;
        const auto imported = stage.execute(stepPath.toStdWString(), *reader, analyzer, srcIt->acceptedAsset->options);
        if (!imported.success) return false;
        base = analyzer.getNormalizedShape();
        if (base.IsNull()) return false;
      } else {
        return false;
      }
      for (const auto &step : srcIt->geometry.partCorrections) {
        if (step.kind == PartCorrectionOpKind::MirrorYoz) {
          gp_Trsf mir;
          if (srcIt->profile.type == ProfileType::Angle || srcIt->profile.type == ProfileType::HotRolledAngle) {
            mir.SetMirror(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 1.0, -1.0)));
          } else {
            mir.SetMirror(gp_Ax2(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)));
          }
          base = BRepBuilderAPI_Transform(base, mir, true).Shape();
        } else if (step.kind == PartCorrectionOpKind::RotateSection && std::abs(step.rotateAngleDeg) > 1e-9) {
          gp_Trsf rotSec;
          rotSec.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)),
                             step.rotateAngleDeg * M_PI / 180.0);
          base = BRepBuilderAPI_Transform(base, rotSec, true).Shape();
        }
      }
      if (pl.flipZ) {
        gp_Trsf flipTrsf;
        flipTrsf.SetRotation(gp_Ax1(gp_Pnt(pl.lengthMm * 0.5, 0.0, 0.0), gp_Dir(0.0, 0.0, 1.0)), M_PI);
        base = BRepBuilderAPI_Transform(base, flipTrsf, true).Shape();
      }
      if (std::abs(pl.rotationDeg) > 1e-9) {
        gp_Trsf rotTrsf;
        rotTrsf.SetRotation(gp_Ax1(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0)), pl.rotationDeg * M_PI / 180.0);
        base = BRepBuilderAPI_Transform(base, rotTrsf, true).Shape();
      }
      if (std::abs(pl.offsetMm) > 1e-9) {
        gp_Trsf offTrsf;
        offTrsf.SetTranslation(gp_Vec(pl.offsetMm, 0.0, 0.0));
        base = BRepBuilderAPI_Transform(base, offTrsf, true).Shape();
      }
      outShape = std::move(base);
      return true;
    };
    TopoDS_Shape shapeA, shapeB;
    if (buildPlacedShape(pa, shapeA) && buildPlacedShape(pb, shapeB)) {
      try {
        BRepAlgoAPI_Common common(shapeA, shapeB);
        if (common.IsDone() && !common.Shape().IsNull()) {
          GProp_GProps props;
          BRepGProp::VolumeProperties(common.Shape(), props);
          const double vol = std::max(0.0, props.Mass());
          maxVol = std::max(maxVol, vol);
          if (vol > 1e-2) {
            if (maxOverlapVolumeMm3) *maxOverlapVolumeMm3 = maxVol;
            if (error) *error = QStringLiteral("3D OCCT solid collision volume %1 mm^3 between %2 and %3")
                                    .arg(vol, 0, 'f', 4)
                                    .arg(QString::fromStdString(pa.id), QString::fromStdString(pb.id));
            return false;
          }
        }
      } catch (...) {
      }
    }
#endif
  }
  if (maxOverlapVolumeMm3) *maxOverlapVolumeMm3 = maxVol;
  return true;
}
bool DocumentController::placeManualResult(const std::string &resultId, const std::string &partId, QString *error) {
  // Callers may pass an id that aliases a result's vector element. The core
  // producer can append/reallocate that vector, so keep stable value copies
  // before any mutation and use them for all post-mutation bookkeeping.
  const std::string resultKey=resultId;
  const std::string partKey=partId;
  if (generating_ || playbackBusy_) { if (error) *error = "Workspace is busy - wait until stopped"; return false; }
  auto source = std::find_if(doc_.library.begin(), doc_.library.end(), [&](const auto &item) { return item.id == partKey; });
  auto part = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(), [&](const auto &item) { return item.id == partKey; });
  if (part == doc_.layerProject.parts.end()) { if (error) *error = "Part is not available"; return false; }
  const double length = source != doc_.library.end() && source->profile.length > 0 ? source->profile.length : (doc_.profile.length > 0 ? doc_.profile.length : 100.0);
  const int demand = source != doc_.library.end() ? source->demand : 1;
  const auto result = std::find_if(doc_.layerProject.results.begin(), doc_.layerProject.results.end(), [&](const auto &item) { return item.id == resultKey; });
  if (result == doc_.layerProject.results.end()) { if (error) *error = "Result is not available"; return false; }
  std::int64_t already=0;
  for (const auto &row : doc_.layerProject.results) {
    int count=static_cast<int>(std::count(row.partIds.begin(),row.partIds.end(),partKey));
    if(row.placementItems.empty() && row.partIds.size()==1 && row.partIds.front()==partKey)count=row.placements;
    if(count>0 && (!row.stock || !validResultStock(*row.stock))) {if(error)*error="Placed demand accounting is unavailable";return false;}
    if(row.stock)already+=static_cast<std::int64_t>(count)*row.stock->repeats;
  }
  if (already + (result->stock ? result->stock->repeats : 1) > demand) { if (error) *error = "Requested demand is already placed"; return false; }
  std::vector<std::string> contours; for (const auto &binding : part->contours) contours.push_back(binding.localId);
  std::string message;
  const auto beforeSnapshot=captureSnapshot(); const auto beforeWorkspace=layerWorkspace_;
  const auto sources=resultSourceParts(doc_);const auto profiles=resultProfiles(sources);
  if(sources.contains(partKey))std::erase_if(contours,[&](const auto &id){const auto &items=sources.at(partKey).contours;return std::none_of(items.begin(),items.end(),[&](const auto &c){return c.ref.localId==id&&c.enabled;});});
  if (!::ltc::placeManualResult(doc_.layerProject, resultKey, partKey, length, contours, &message,profiles,sources)) {
    if (error) *error = QString::fromStdString(message); return false;
  }
  if (auto safe = ::ltc::sortResultPhysicallySafe(doc_, resultKey)) {
    auto rIt = std::find_if(doc_.layerProject.results.begin(), doc_.layerProject.results.end(),
                            [&](const auto &r) { return r.id == resultKey; });
    if (rIt != doc_.layerProject.results.end()) rIt->order = std::move(safe->order);
  }
  storeActiveSource(); captureResultInputs(doc_,resultKey);
  pushUndoSnapshot(beforeSnapshot,beforeWorkspace);
  setDirty(true); emit layersChanged(); emit documentChanged(); return true;
}
bool DocumentController::moveManualPlacement(const std::string &resultId,
                                              const std::string &placementId,
                                              int delta, QString *error) {
  if (generating_ || playbackBusy_) { if (error) *error = "Workspace is busy - wait until stopped"; return false; }
  std::string message;
  const auto beforeSnapshot=captureSnapshot(); const auto beforeWorkspace=layerWorkspace_;
  const auto sources=resultSourceParts(doc_);const auto profiles=resultProfiles(sources);
  if (!::ltc::moveManualPlacement(doc_.layerProject, resultId, placementId, delta, &message,profiles,sources)) {
    if (error) *error = QString::fromStdString(message); return false;
  }
  if (auto safe = ::ltc::sortResultPhysicallySafe(doc_, resultId)) {
    auto rIt = std::find_if(doc_.layerProject.results.begin(), doc_.layerProject.results.end(),
                            [&](const auto &r) { return r.id == resultId; });
    if (rIt != doc_.layerProject.results.end()) rIt->order = std::move(safe->order);
  }
  pushUndoSnapshot(beforeSnapshot,beforeWorkspace);
  setDirty(true); emit layersChanged(); emit documentChanged(); return true;
}
bool DocumentController::removeManualPlacement(const std::string &resultId,
                                                const std::string &placementId,
                                                QString *error) {
  if (generating_ || playbackBusy_) { if (error) *error = "Workspace is busy - stop before editing placements"; return false; }
  std::string message;
  const auto beforeSnapshot=captureSnapshot(); const auto beforeWorkspace=layerWorkspace_;
  const auto sources=resultSourceParts(doc_);const auto profiles=resultProfiles(sources);
  if (!::ltc::removeManualPlacement(doc_.layerProject, resultId, placementId, &message,profiles,sources)) {
    if (error) *error = QString::fromStdString(message); return false;
  }
  if (auto safe = ::ltc::sortResultPhysicallySafe(doc_, resultId)) {
    auto rIt = std::find_if(doc_.layerProject.results.begin(), doc_.layerProject.results.end(),
                            [&](const auto &r) { return r.id == resultId; });
    if (rIt != doc_.layerProject.results.end()) rIt->order = std::move(safe->order);
  }
  storeActiveSource();captureResultInputs(doc_,resultId);
  pushUndoSnapshot(beforeSnapshot,beforeWorkspace);
  setDirty(true); emit layersChanged(); emit documentChanged(); return true;
}
bool DocumentController::rotateManualPlacement(const std::string &resultId,
                                                const std::string &placementId,
                                                double deltaDeg, QString *error) {
  if (generating_ || playbackBusy_) { if (error) *error = "Workspace is busy - stop before editing placements"; return false; }
  std::string message;
  const auto revision=doc_.layerProject.contentRevision;
  const auto beforeSnapshot=captureSnapshot(); const auto beforeWorkspace=layerWorkspace_;
  const auto sources=resultSourceParts(doc_);const auto profiles=resultProfiles(sources);
  if (!::ltc::rotateManualPlacement(doc_.layerProject, resultId, placementId, deltaDeg, &message,profiles,sources)) {
    if (error) *error = QString::fromStdString(message); return false;
  }
  if (revision != doc_.layerProject.contentRevision) {
    if (auto safe = ::ltc::sortResultPhysicallySafe(doc_, resultId)) {
      auto rIt = std::find_if(doc_.layerProject.results.begin(), doc_.layerProject.results.end(),
                              [&](const auto &r) { return r.id == resultId; });
      if (rIt != doc_.layerProject.results.end()) rIt->order = std::move(safe->order);
    }
  }
  pushUndoSnapshot(beforeSnapshot,beforeWorkspace);
  if(revision!=doc_.layerProject.contentRevision){setDirty(true); emit layersChanged(); emit documentChanged();} return true;
}
bool DocumentController::flipManualPlacement(const std::string &id,const std::string &pid,QString *error) {
  if(generating_||playbackBusy_){if(error)*error="Workspace is busy - stop before editing placements";return false;}
  const auto before=captureSnapshot();const auto workspace=layerWorkspace_;
  const auto sources=resultSourceParts(doc_);const auto profiles=resultProfiles(sources);std::string message;
  if(!::ltc::flipManualPlacement(doc_.layerProject,id,pid,profiles,&message,sources)){if(error)*error=QString::fromStdString(message);return false;}
  if (auto safe = ::ltc::sortResultPhysicallySafe(doc_, id)) {
    auto rIt = std::find_if(doc_.layerProject.results.begin(), doc_.layerProject.results.end(),
                            [&](const auto &r) { return r.id == id; });
    if (rIt != doc_.layerProject.results.end()) rIt->order = std::move(safe->order);
  }
  captureResultInputs(doc_,id);pushUndoSnapshot(before,workspace);setDirty(true);emit layersChanged();emit documentChanged();return true;
}
std::optional<MergeDraft> DocumentController::prepareManualMerge(
    const std::string &resultId, const std::vector<std::string> &placementIds,
    QString *error) const {
  if (generating_ || playbackBusy_) {
    if (error) *error = "Workspace is busy - wait until stopped";
    return std::nullopt;
  }
  std::string message;
  const auto draft = ::ltc::prepareManualMerge(doc_.layerProject, resultId, placementIds, &message);
  if (!draft && error) *error = QString::fromStdString(message);
  if (draft) for (const auto& stamp : draft->group.sourceStamps) {
    const auto source = std::find_if(doc_.library.begin(),doc_.library.end(),[&](const auto& part){return part.id==stamp.partId;});
    const auto binding = std::find_if(doc_.layerProject.parts.begin(),doc_.layerProject.parts.end(),[&](const auto& part){return part.id==stamp.partId;});
    const bool active = layerWorkspace_.partId == stamp.partId;
    const auto reject = [&]() -> std::optional<MergeDraft> {
      if(error)*error="Merge requires supported closed, full-profile straight axial cutoffs";
      return std::nullopt;
    };
    if(source==doc_.library.end()||binding==doc_.layerProject.parts.end())return reject();
    const auto& profile=active?doc_.profile:source->profile;
    const auto& features=active?doc_.features:source->features;
    if((!profile.isRound()&&!profile.isRectangular()&&profile.type!=ProfileType::Ellipse&&profile.type!=ProfileType::Stadium)||stockSectionKey(profile, doc_.systemConfig.partThicknessDifferentiation)!=binding->sectionKey)return reject();
    for(const auto& contour:binding->contours)if(contour.kind==ContourKind::Cutoff) {
      const auto feature=std::find_if(features.features.begin(),features.features.end(),[&](const auto& f){return std::to_string(f.id)==contour.localId;});
      if(feature==features.features.end()||feature->type!=FeatureType::StraightEndCut||!feature->enabled||
         !feature->isClosed||!feature->boundary3D.isClosed||feature->boundary3D.points.size()<3)return reject();
      const double axial=contour.cutoffEnd==CutoffEnd::Start?0:profile.length;
      if(contour.cutoffEnd==CutoffEnd::Unknown||!std::all_of(feature->boundary3D.points.begin(),feature->boundary3D.points.end(),[&](const auto& p){
        return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z)&&std::abs(p.x-axial)<=tol::coincident;
      }))return reject();
    }
  }
  return draft;
}
bool DocumentController::commitManualMerge(const MergeDraft &draft, QString *error) {
  if (generating_ || playbackBusy_) {
    if (error) *error = "Workspace is busy - wait until stopped";
    return false;
  }
  const auto fresh=prepareManualMerge(draft.token.resultId,draft.group.placementIds,error);
  if(!fresh)return false;
  if(fresh->token!=draft.token||fresh->group!=draft.group) {
    if(error)*error="Context changed - Merge draft is stale";
    return false;
  }
  std::string message;
  const auto before = captureSnapshot();
  const auto beforeWorkspace = layerWorkspace_;
  auto candidate=doc_;
  if (!::ltc::commitManualMerge(candidate.layerProject, draft, &message)) {
    if (error) *error = QString::fromStdString(message);
    return false;
  }
  try { captureResultInputs(candidate, draft.token.resultId); }
  catch (const std::exception &ex) { if (error) *error = QString::fromUtf8(ex.what()); return false; }
  doc_=std::move(candidate);
  pushUndoSnapshot(before, beforeWorkspace);
  setDirty(true);
  emit layersChanged(); emit documentChanged();
  return true;
}
bool DocumentController::applyAutoMerge(const AutoMergeRequest &request,QString *error) {
  if(generating_||playbackBusy_){if(error)*error="Workspace is busy - wait until stopped";return false;}
  const auto before=captureSnapshot();const auto workspace=layerWorkspace_;
  auto candidate=doc_;std::string message;
  if(!::ltc::applyAutoMerge(candidate.layerProject,workspace.resultId,request,&message,resultSourceParts(doc_))) {
    if(error)*error=QString::fromStdString(message);return false;
  }
  // Check actual source geometry with the same producer guard as Manual Merge,
  // before installing any of the groups from an All-results operation.
  try {
    for(const auto &result:candidate.layerProject.results) {
      const auto old=std::find_if(doc_.layerProject.results.begin(),doc_.layerProject.results.end(),[&](const auto &r){return r.id==result.id;});
      if(old==doc_.layerProject.results.end()||old->mergeGroups==result.mergeGroups)continue;
      for(const auto &group:result.mergeGroups) {
        if(std::any_of(old->mergeGroups.begin(),old->mergeGroups.end(),[&](const auto &g){return g.id==group.id;}))continue;
        if(!prepareManualMerge(result.id,group.placementIds,error))return false;
      }
      captureResultInputs(candidate,result.id);
    }
  }catch(const std::exception &ex){if(error)*error=QString::fromUtf8(ex.what());return false;}
  doc_=std::move(candidate);pushUndoSnapshot(before,workspace);setDirty(true);emit layersChanged();emit documentChanged();return true;
}
void DocumentController::pushUndoSnapshot(const DocumentSnapshot &before,const LayerWorkspace &workspace,bool craft) {
  if(before.document.layerProject.contentRevision==doc_.layerProject.contentRevision)return;
  if(!undoHistory_.empty()&&(undoHistory_.back().expectedGeneration!=before.document.layerProject.generation||
      undoHistory_.back().expectedRevision!=before.document.layerProject.contentRevision))undoHistory_.clear();
  undoHistory_.push_back({before,workspace,doc_.layerProject.generation,doc_.layerProject.contentRevision,craft});
  constexpr std::size_t kMaxUndoHistory = 64;
  if (undoHistory_.size() > kMaxUndoHistory) {
    undoHistory_.erase(undoHistory_.begin(),
                       undoHistory_.begin() + static_cast<std::ptrdiff_t>(undoHistory_.size() - kMaxUndoHistory));
  }
  redoHistory_.clear();
}
bool DocumentController::undo(QString *error) {
  if (generating_ || playbackBusy_) { if (error) *error = "Workspace is busy - wait until stopped"; return false; }
  if (undoHistory_.empty()) { if (error) *error = "Nothing to undo"; return false; }
  if(doc_.layerProject.contentRevision==std::numeric_limits<std::uint64_t>::max()) {if(error)*error="Project revision capacity reached";return false;}
  if(undoHistory_.back().expectedGeneration!=doc_.layerProject.generation||undoHistory_.back().expectedRevision!=doc_.layerProject.contentRevision) {
    if(error)*error="Context changed - Undo is no longer current";return false;
  }
  const auto current = captureSnapshot(); const auto currentWorkspace = layerWorkspace_;
  const auto filename=projectFilename_;const auto saved=savedRevision_;
  auto entry = std::move(undoHistory_.back()); undoHistory_.pop_back();
  auto restored=entry.snapshot;restored.document.layerProject.contentRevision=current.document.layerProject.contentRevision+1;restored.dirty=true;
  restored.document.systemConfig = doc_.systemConfig;
  restored.document.reportQuotation = doc_.reportQuotation;
  restored.document.reportUserTemplates = doc_.reportUserTemplates;
  syncSectionKeysAndStaleResultsForConfig(restored.document);
  if (!restoreSnapshot(restored, error)) { undoHistory_.push_back(std::move(entry)); return false; }
  projectFilename_=filename;savedRevision_=saved;
  if(filename.isEmpty()&&!entry.snapshot.dirty&&entry.snapshot.document.library.empty())
    savedRevision_=doc_.layerProject.contentRevision;
  setDirty(isDirty());
  redoHistory_.push_back({current, currentWorkspace,doc_.layerProject.generation,doc_.layerProject.contentRevision,entry.craft});
  if(!undoHistory_.empty()) {undoHistory_.back().expectedGeneration=doc_.layerProject.generation;undoHistory_.back().expectedRevision=doc_.layerProject.contentRevision;}
  if (entry.workspace.resultContext) setLayerResultContext(entry.workspace.resultId); else setLayerPartContext();
  if(entry.craft&&!layerWorkspace_.partId.empty())compileCamPaths(layerWorkspace_.partId);
  return true;
}
bool DocumentController::canUndo() const {
  return !generating_&&!layerWorkspace_.busy&&!undoHistory_.empty()&&
    undoHistory_.back().expectedGeneration==doc_.layerProject.generation&&
    undoHistory_.back().expectedRevision==doc_.layerProject.contentRevision;
}
bool DocumentController::canRedo() const {
  return !generating_&&!layerWorkspace_.busy&&!redoHistory_.empty()&&
    redoHistory_.back().expectedGeneration==doc_.layerProject.generation&&
    redoHistory_.back().expectedRevision==doc_.layerProject.contentRevision;
}
bool DocumentController::redo(QString *error) {
  if (generating_ || playbackBusy_) { if (error) *error = "Workspace is busy - wait until stopped"; return false; }
  if (redoHistory_.empty()) { if (error) *error = "Nothing to redo"; return false; }
  if(doc_.layerProject.contentRevision==std::numeric_limits<std::uint64_t>::max()) {if(error)*error="Project revision capacity reached";return false;}
  if(redoHistory_.back().expectedGeneration!=doc_.layerProject.generation||redoHistory_.back().expectedRevision!=doc_.layerProject.contentRevision) {
    if(error)*error="Context changed - Redo is no longer current";return false;
  }
  const auto current = captureSnapshot(); const auto currentWorkspace = layerWorkspace_;
  const auto filename=projectFilename_;const auto saved=savedRevision_;
  auto entry = std::move(redoHistory_.back()); redoHistory_.pop_back();
  auto restored=entry.snapshot;restored.document.layerProject.contentRevision=current.document.layerProject.contentRevision+1;restored.dirty=true;
  restored.document.systemConfig = doc_.systemConfig;
  restored.document.reportQuotation = doc_.reportQuotation;
  restored.document.reportUserTemplates = doc_.reportUserTemplates;
  syncSectionKeysAndStaleResultsForConfig(restored.document);
  if (!restoreSnapshot(restored, error)) { redoHistory_.push_back(std::move(entry)); return false; }
  projectFilename_=filename;savedRevision_=saved;setDirty(isDirty());
  undoHistory_.push_back({current, currentWorkspace,doc_.layerProject.generation,doc_.layerProject.contentRevision,entry.craft});
  if(!redoHistory_.empty()) {redoHistory_.back().expectedGeneration=doc_.layerProject.generation;redoHistory_.back().expectedRevision=doc_.layerProject.contentRevision;}
  if (entry.workspace.resultContext) setLayerResultContext(entry.workspace.resultId); else setLayerPartContext();
  if(entry.craft&&!layerWorkspace_.partId.empty())compileCamPaths(layerWorkspace_.partId);
  return true;
}
void DocumentController::storeActiveSource() {
  auto source = std::find_if(doc_.library.begin(), doc_.library.end(),
      [&](const auto &p) { return p.id == layerWorkspace_.partId; });
  if (source == doc_.library.end()) return;
  if (doc_.importedGeom.isDXF() && !stockSectionKey(doc_.profile).empty() && doc_.profile.length > 0.0)
    doc_.importedGeom.wrapTubeProfile = doc_.profile;
  source->profile = doc_.profile;
  source->geometry = doc_.importedGeom;
  source->features = doc_.features;
  source->seamAngle = doc_.seamAngle;
}
void DocumentController::refreshPreviewGate() {
  layerPreviewBlocked_ = false;
  const auto part = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
      [&](const auto &p) { return p.id == layerWorkspace_.partId; });
  if (part == doc_.layerProject.parts.end()) return;
  for (const auto &binding : part->contours) {
    const auto layer = std::find_if(doc_.layerProject.layers.begin(), doc_.layerProject.layers.end(),
        [&](const auto &l) { return l.id == binding.layerId; });
    if (layer == doc_.layerProject.layers.end() ||
        !previewReady(*layer) || binding.layerId != layerId(1) ||
        layer->intent != LayerIntent::Cut || part->craftRevision)
      layerPreviewBlocked_ = true;
  }
}
void DocumentController::loadSource(const LibraryPart &source) {
  doc_.profile = source.profile;
  doc_.importedGeom = source.geometry;
  doc_.features = source.features;
  doc_.seamAngle = source.seamAngle;
  doc_.toolpaths = {};
  doc_.machinePaths = {};
  doc_.gcode = {};
  doc_.featureOverrides.clear();
  doc_.pipelineState = {};
  doc_.pipelineState.stageValid[0] = true;
  doc_.pipelineState.stageValid[1] = true;
  refreshPreviewGate();
}
bool DocumentController::activatePart(const std::string &id) {
  if (generating_ || playbackBusy_) return false;
  const auto source = std::find_if(doc_.library.begin(), doc_.library.end(),
      [&](const auto &p) { return p.id == id; });
  if (source == doc_.library.end()) return false;
  if (id == layerWorkspace_.partId && !layerWorkspace_.resultContext) return true;
  storeActiveSource();
  layerWorkspace_.partId = id;
  layerWorkspace_.resultId.clear();
  layerWorkspace_.resultContext = false;
  selection_.clear();
  loadSource(*source);
  emit currentPartChanged();
  emit selectionChanged();
  emit layersChanged();
  emit documentChanged();
  return true;
}
bool DocumentController::setPartDemand(const std::string &id, int demand) {
  if (generating_ || playbackBusy_ || demand < 0 || demand > 9999) return false;
  const auto source = std::find_if(doc_.library.begin(), doc_.library.end(),
      [&](const auto &p) { return p.id == id; });
  if (source == doc_.library.end()) return false;
  if (source->demand == demand) return true;
  if (doc_.layerProject.contentRevision == std::numeric_limits<std::uint64_t>::max()) return false;
  source->demand = demand;
  ++doc_.layerProject.contentRevision;
  for (auto &result : doc_.layerProject.results) result.stale.insert("DemandChanged");
  setDirty(true);
  emit libraryChanged();
  emit layersChanged();
  emit documentChanged();
  return true;
}
void DocumentController::appendSource(LibraryPart source, const std::vector<std::string> &targets) {
  if (!targets.empty() && targets.size()!=source.features.features.size())
    throw LayerError("Incomplete import contour mapping");
  for(const auto &target:targets)
    if(std::none_of(doc_.layerProject.layers.begin(),doc_.layerProject.layers.end(),[&](const auto &l){return l.id==target;}))
      throw LayerError("Unknown target LayerId");
  auto candidate = doc_.layerProject;
  if (candidate.contentRevision == std::numeric_limits<std::uint64_t>::max() ||
      doc_.nextStableId == std::numeric_limits<std::uint64_t>::max())
    throw LayerError("Project revision or part ID capacity reached");
  auto nextId=doc_.nextStableId;
  source.id = "part-" + std::to_string(nextId);
  while (std::any_of(candidate.parts.begin(), candidate.parts.end(),
                    [&](const auto &p) { return p.id == source.id; })) {
    if (++nextId == std::numeric_limits<std::uint64_t>::max())
      throw LayerError("Part ID capacity reached");
    source.id = "part-" + std::to_string(nextId);
  }
  const auto baseName=source.name;
  for(int suffix=2;std::any_of(doc_.library.begin(),doc_.library.end(),[&](const auto &p){return p.name==source.name;});++suffix)
    source.name=baseName+" ("+std::to_string(suffix)+")";
  LayerPart part{source.id, 1, 0, {}};
  qualifySourceCurves(source, part, source.acceptedAsset ?
    std::optional<std::string>{io::sha256Hex(source.acceptedAsset->bytes)} : std::nullopt);
  part.sectionKey = stockSectionKey(source.profile, doc_.systemConfig.partThicknessDifferentiation);
  const bool isSmartDrawn = source.geometry.isDrawn() && source.geometry.drawSpec &&
      (source.geometry.drawSpec->authoredInSmartDraw || !source.geometry.drawSpec->smartFeatures.empty());
  const bool markToLayer8 = isSmartDrawn ||
      (source.geometry.isDXF() && source.geometry.hasEndCutoffs) ||
      (source.geometry.isSTEP() && source.acceptedAsset && source.acceptedAsset->options.identifyMarkingLayer) ||
      !source.geometry.twoDEdits.empty();
  for (const auto &f : source.features.features) {
    const auto kind = f.isEndCut() ? ContourKind::Cutoff :
        (f.type == FeatureType::Engrave || f.type == FeatureType::Mark) ? ContourKind::Mark : ContourKind::Hole;
    const auto cutoffEnd = f.isEndCut() ?
        (f.axialPosition <= source.profile.length * 0.5 ? CutoffEnd::Start : CutoffEnd::End) : CutoffEnd::Unknown;
    auto [importedEnd3D, importedPlanar] = extractImportedEndBoundaryAndPlanarity(source, f);
    const bool planar = isSmartDrawn && f.isEndCut()
        ? (f.type == FeatureType::StraightEndCut)
        : (!importedEnd3D.empty() ? importedPlanar : f.isClosed);
    const auto defaultLayer = (markToLayer8 && kind == ContourKind::Mark) ? layerId(8) : layerId(1);
    part.contours.push_back({std::to_string(f.id), kind, targets.empty()?defaultLayer:targets[part.contours.size()],
                             f.isClosed, planar, cutoffEnd, false, {}, std::move(importedEnd3D)});
  }
  candidate.parts.push_back(std::move(part));
  for (auto &result : candidate.results) result.stale.insert("LibraryChanged");
  ++candidate.contentRevision;
  storeActiveSource();
  doc_.library.reserve(doc_.library.size() + 1);
  doc_.layerProject = std::move(candidate);
  doc_.library.push_back(std::move(source));
  doc_.nextStableId=nextId+1;
  layerWorkspace_.partId = doc_.library.back().id;
  layerWorkspace_.resultId.clear();
  layerWorkspace_.resultContext = false;
  selection_.clear();
  loadSource(doc_.library.back());
  setDirty(true);
  emit libraryChanged();
  emit currentPartChanged();
  emit selectionChanged();
  emit layersChanged();
}
void DocumentController::selectFeature(int featureId) {
  std::vector<int> groupIds;
  if (!layerWorkspace_.resultContext && !layerWorkspace_.partId.empty()) {
    const auto pIt = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
        [&](const auto &p) { return p.id == layerWorkspace_.partId; });
    if (pIt != doc_.layerProject.parts.end()) {
      const std::string key = std::to_string(featureId);
      const auto bIt = std::find_if(pIt->contours.begin(), pIt->contours.end(),
          [&](const auto &b) { return b.localId == key; });
      if (bIt != pIt->contours.end() && !bIt->groupTag.empty() && bIt->groupTag != "pc08_broken") {
        const std::string &tag = bIt->groupTag;
        for (const auto &b : pIt->contours) {
          if (b.groupTag == tag) groupIds.push_back(std::stoi(b.localId));
        }
      }
    }
  }
  if (groupIds.size() >= 2) {
    selection_.clear();
    selection_.selectAll(groupIds);
  } else {
    selection_.select(featureId);
  }
  emit selectionChanged();
}

bool DocumentController::replaceFeatureSelection(const LayerToken& expected,const std::set<int>& ids,QString* error) {
  const auto w=layerWorkspace();
  if(w.busy||w.resultContext||layerToken(layerProject(),w)!=expected) {
    if(error)*error="Context changed - selection was not applied";return false;
  }
  for(int id:ids)if(std::count_if(doc_.features.features.begin(),doc_.features.features.end(),
      [&](const auto& f){return f.id==id&&f.enabled;})!=1){if(error)*error="Contour unavailable";return false;}
  selection_.clear();selection_.selectAll(std::vector<int>(ids.begin(),ids.end()));emit selectionChanged();return true;
}

void DocumentController::toggleFeature(int featureId) {
  selection_.toggle(featureId);
  emit selectionChanged();
}

void DocumentController::deselectFeature(int featureId) {
  selection_.deselect(featureId);
  emit selectionChanged();
}

void DocumentController::clearSelection() {
  if (!selection_.empty()) {
    selection_.clear();
    emit selectionChanged();
  }
}

void DocumentController::selectAllFeatures() {
  std::vector<int> ids;
  for (const auto &f : doc_.features.features) {
    ids.push_back(f.id);
  }
  selection_.selectAll(ids);
  emit selectionChanged();
}

void DocumentController::reverseSelection() {
  std::vector<int> ids;
  for (const auto &f : doc_.features.features) {
    ids.push_back(f.id);
  }
  selection_.reverse(ids);
  emit selectionChanged();
}

int DocumentController::selectedFeatureId() const {
  // Legacy: return first selected ID
  if (selection_.empty())
    return -1;
  return *selection_.selectedIds().begin();
}

std::vector<int> DocumentController::selectedFeatureIds() const {
  return std::vector<int>(selection_.selectedIds().begin(),
                          selection_.selectedIds().end());
}

bool DocumentController::isFeatureSelected(int featureId) const {
  return selection_.isSelected(featureId);
}

void DocumentController::setFeatureEnabled(int featureId, bool enabled) {
  if(generating_||playbackBusy_)return;
  for (auto &f : doc_.features.features) {
    if (f.id == featureId) {
      if(f.enabled==enabled)return;
      auto source=std::find_if(doc_.library.begin(),doc_.library.end(),[&](const auto &p){return p.id==layerWorkspace_.partId;});
      if(source==doc_.library.end()||source->geometryRevision==std::numeric_limits<std::uint64_t>::max()||
         doc_.layerProject.contentRevision==std::numeric_limits<std::uint64_t>::max())return;
      f.enabled = enabled;
      ++source->geometryRevision;++doc_.layerProject.contentRevision;
      for(auto &result:doc_.layerProject.results)
        if(std::find(result.partIds.begin(),result.partIds.end(),source->id)!=result.partIds.end())result.stale.insert("GeometryChanged");
      storeActiveSource();doc_.pipelineState.invalidateFrom(PipelineStage::Toolpath);
      setDirty(true);
      emit featuresChanged();
      emit layersChanged();emit documentChanged();
      return;
    }
  }
}

void DocumentController::setDirty(bool d) {
  // This bool is only the last emitted signal value. The clock owns dirty.
  d=isDirty();
  if (dirty_ != d) {
    dirty_ = d;
    emit dirtyStateChanged(d);
  }
}

void DocumentController::importStep(const QString &path, const ImportOptions &options) {
  if (generating_ || playbackBusy_) return;
  if (options.leadInLength != 0 || options.leadOutLength != 0) {
    emit importComplete(false, "Requested STEP import option has no verified adapter"); return;
  }
  if (options.isProfileSteel && (options.nestedHoleRecognition || options.onlyOuterWall || options.identifyMarkingLayer)) {
    emit importComplete(false, "Profile steel uses mold-face recognition; turn off outer-wall, nested-hole, and marking options"); return;
  }
  try {
  AcceptedSourceFile accepted(path,".step");
  auto reader = GeometryFactory::createStepReader();
  auto analyzer = GeometryFactory::createTubeAnalyzer();
  StepImportStage stage;
    auto result = stage.execute(accepted.path().toStdWString(), *reader, *analyzer,options);
  if (!result.success) { emit importComplete(false, QString::fromStdString(result.errorMessage)); return; }
  if(stockSectionKey(result.profile).empty()) {emit importComplete(false,"Tube wall thickness/section is not established by the source geometry");return;}
  RecognitionStage recognition;
  auto recognized = result.profile.isOpenProfile()?RecognitionOutput{}:recognition.execute(*analyzer, result.profile, options);
  std::optional<CamProfile> importedProfile;
  if(result.profile.isOpenProfile()) {
    auto open=analyzer->openProfileGeometry(result.profile);
    if(open.isErr()){emit importComplete(false,QString::fromStdString(open.error()));return;}
    recognized.success=true;recognized.features=open.value().features;importedProfile=open.value().profile;
  }
  if (!recognized.success) { emit importComplete(false, QString::fromStdString(recognized.errorMessage)); return; }
  LibraryPart source;
  source.name = QFileInfo(path).completeBaseName().toStdString();
  source.profile = result.profile;
  source.geometry.source = ImportSource::STEP;
  source.geometry.originalFile = path.toStdString();
  source.geometry.shapeHandle = result.shapeHandle;
  source.geometry.camProfile=importedProfile;
  source.acceptedAsset=accepted.asset();source.acceptedAsset->options=options;
  source.features = std::move(recognized.features);
  source.seamAngle = recognized.seamAngle;
  try { appendSource(std::move(source)); }
  catch (const LayerError &e) { emit importComplete(false, e.what()); return; }
  emit featuresChanged(); emit documentChanged();
  emit importComplete(true, "STEP source appended; no automatic Craft/Nest/Sort");
  }catch(const LayerError &e){emit importComplete(false,QString::fromUtf8(e.what()));}
}
PreparedLayerImport DocumentController::prepareDxf(const QString &path) const {
  PreparedLayerImport prepared;
  prepared.token=layerToken(layerProject(),layerWorkspace());
  prepared.source.name=QFileInfo(path).completeBaseName().toStdString();
  if(generating_||playbackBusy_) {prepared.message="Wait until the workspace is stopped";return prepared;}
  try {
  AcceptedSourceFile accepted(path,".dxf");
  auto reader=GeometryFactory::createDxfReader();
  DxfImportStage stage;
  const auto result=stage.execute(accepted.path().toStdWString(),*reader);
  if(!result.success) {prepared.message=QString::fromStdString(result.errorMessage);return prepared;}
  auto &source=prepared.source;
  source.profile=doc_.profile;
  source.geometry.source=ImportSource::DXF;
  if(!stockSectionKey(source.profile).empty()&&source.profile.length>0.0)
    source.geometry.wrapTubeProfile=source.profile;
  source.acceptedAsset=accepted.asset();
  source.geometry.originalFile=path.toStdString();
  source.geometry.dxfCutContours=result.cutContours;
  source.geometry.dxfEngraveContours=result.engraveContours;
  source.geometry.dxfMarkContours=result.markContours;
  auto mapper=GeometryFactory::createSurfaceMapper();
  mapper->setTubeProfile(source.profile); mapper->setSeamAngle(0);
  DxfWrapStage wrap;
  auto wrapped=wrap.execute(source.geometry,source.profile,*mapper);
  if(!wrapped.success) {prepared.message=QString::fromStdString(wrapped.errorMessage);return prepared;}
  if(wrapped.features.features.empty()) {prepared.message="No supported source contours";return prepared;}
  source.features=std::move(wrapped.features);
  // Current DXF reader supplies explicit layer keys but infers semantic purposes
  // from names. Never elevate that heuristic to verified marking evidence.
  for(const auto *keys:{&result.cutSourceKeys,&result.engraveSourceKeys,&result.markSourceKeys})
    for(const auto &key:*keys) prepared.evidence.push_back({{key},true,false});
  if(prepared.evidence.size()!=source.features.features.size()) {prepared.message="Reader source mapping is incomplete";return prepared;}
  prepared.success=true;
  prepared.message="Source keys read from DXF entities; marking intent is not verified from layer names";
  }catch(const LayerError &e){prepared.message=QString::fromUtf8(e.what());}
  return prepared;
}
bool DocumentController::commitImport(const PreparedLayerImport &prepared,
                                     const LayerImportOptions &options,QString *error) {
  auto fail=[&](const QString &message){if(error)*error=message;return false;};
  if(!prepared.success)return fail(prepared.message);
  if(generating_||playbackBusy_||layerToken(layerProject(),layerWorkspace())!=prepared.token)
    return fail("Import context changed; reopen the source preview");
  try {
    const auto targets=resolveImportLayers(layerProject(),prepared.evidence,options);
    appendSource(prepared.source,targets);
  } catch(const LayerError &e) {return fail(QString::fromUtf8(e.what()));}
  emit featuresChanged(); emit documentChanged();
  emit importComplete(true,"DXF source appended; no automatic Craft/Nest/Sort");
  return true;
}
void DocumentController::importDxf(const QString &path) {
  if(generating_||playbackBusy_)return;
  const auto prepared=prepareDxf(path);
  QString error;
  if(!commitImport(prepared,LayerImportOptions{},&error))emit importComplete(false,error);
}
bool DocumentController::canDifferentiateProcess() const {
  const auto w=layerWorkspace();if(w.busy||w.resultContext)return false;
  const auto source=std::find_if(doc_.library.begin(),doc_.library.end(),[&](const auto &s){return s.id==w.partId;});
  return source!=doc_.library.end()&&source->profile.isOpenProfile();
}
bool DocumentController::setProcessLabels(const ProcessLabelsConfig &config,QString *error) {
  const auto fail=[&](const QString &message){if(error)*error=message;return false;};
  if(layerWorkspace().busy)return fail("Workspace is busy");
  for(double v:{config.hBeamCoeffN,config.hBeamExtraXMm,config.hotRolledUBoundaryMm,config.hotRolledUWingMm,config.uBoundaryMm,config.uWingMm,config.angleBoundaryMm})
    if(!std::isfinite(v)||v<0)return fail("Use finite, nonnegative process label values");
  if(doc_.processLabels==config)return true;
  if(doc_.layerProject.contentRevision==std::numeric_limits<std::uint64_t>::max())return fail("Project revision capacity reached");
  auto before=captureSnapshot();const auto workspace=layerWorkspace_;const bool hadCam=!doc_.camCache.empty();doc_.processLabels=config;++doc_.layerProject.contentRevision;
  presentationScene_.reset();
  pushUndoSnapshot(before,workspace,hadCam);
  setDirty(true);emit documentChanged();emit camPresentationChanged();return true;
}
bool DocumentController::applyProcessDifferentiation(QString *error) {
  const auto fail=[&](const QString &message){if(error)*error=message;return false;};
  if(!canDifferentiateProcess())return fail("Choose an available Angle, Channel or H-beam source part");
  if(doc_.layerProject.contentRevision==std::numeric_limits<std::uint64_t>::max())return fail("Project revision capacity reached");
  auto before=captureSnapshot();const auto workspace=layerWorkspace_;auto candidate=doc_;
  auto source=std::find_if(candidate.library.begin(),candidate.library.end(),[&](const auto &s){return s.id==workspace.partId;});
  auto binding=std::find_if(candidate.layerProject.parts.begin(),candidate.layerProject.parts.end(),[&](const auto &s){return s.id==workspace.partId;});
  try {if(!::ltc::applyProcessDifferentiation(*source,*binding,candidate.processLabels))return false;}
  catch(const std::exception &e){return fail(QString::fromUtf8(e.what()));}
  for(auto &r:candidate.layerProject.results)if(std::find(r.partIds.begin(),r.partIds.end(),workspace.partId)!=r.partIds.end())r.stale.insert("TopologyChanged");
  candidate.camCache.erase(workspace.partId);candidate.pipelineState.invalidateFrom(PipelineStage::Toolpath);++candidate.layerProject.contentRevision;
  doc_=std::move(candidate);selection_.clear();const auto current=std::find_if(doc_.library.begin(),doc_.library.end(),[&](const auto &s){return s.id==workspace.partId;});loadSource(*current);
  pushUndoSnapshot(before,workspace);
  setDirty(true);emit featuresChanged();emit layersChanged();emit selectionChanged();emit documentChanged();emit camPresentationChanged();return true;
}
bool DocumentController::createCircle(double diameter, double length, double wall, QString *error) {
  auto fail = [&](const QString &message) { if (error) *error = message; return false; };
  if (generating_ || playbackBusy_) return fail("Wait until the workspace is stopped");
  if (!std::isfinite(diameter) || !std::isfinite(length) || !std::isfinite(wall) ||
      diameter <= 0 || length <= 0 || wall <= 0 || wall >= diameter / 2)
    return fail("Use finite diameter/length > 0 and 0 < wall < diameter / 2");
  PartDrawSpec spec;spec.profile.outerRadius=diameter/2;
  spec.profile.length=length;spec.profile.wallThickness=wall;
    return createStandardPart(spec,error);
  }
  bool DocumentController::createStandardPart(const PartDrawSpec &spec,QString *error) {
    if(generating_||playbackBusy_) {if(error)*error="Wait until the workspace is stopped";return false;}
  try {
    auto source=buildParametricSource(spec, 0.0, &doc_.systemConfig.accuracy);
      const auto &p=spec.profile;
      const QString name=p.isRound()?QString("Circle D%1").arg(p.outerRadius*2):
        QString("%1 %2x%3").arg(p.type==ProfileType::Square?"Square":p.type==ProfileType::Rectangular?"Rectangle":
          p.type==ProfileType::Ellipse?"Ellipse":p.type==ProfileType::Angle?"Angle":
          p.type==ProfileType::HotRolledAngle?"Hot-rolled angle":
          p.type==ProfileType::Channel?"Channel":p.type==ProfileType::HotRolledChannel?"Hot-rolled U":
          p.type==ProfileType::FlatSteel?"Flat steel":p.type==ProfileType::CSteel?"C steel":
          p.type==ProfileType::TSteel?"T steel":p.type==ProfileType::HBeam?"H-beam":"Stadium").arg(p.width).arg(p.height);
      source.name=name.toStdString();
      const auto before=captureSnapshot();const auto workspace=layerWorkspace_;
    appendSource(std::move(source));
      pushUndoSnapshot(before, workspace);
  }
    catch (const LayerError &e) {if(error)*error=QString::fromUtf8(e.what());return false;}
  emit featuresChanged(); emit documentChanged();
  return true;
}

namespace {
QString defaultDrawnPartName(const TubeProfile &p) {
  return p.isRound() ? QString("Circle D%1").arg(p.outerRadius * 2) :
      QString("%1 %2x%3").arg(
          p.type == ProfileType::Square ? "Square" :
          p.type == ProfileType::Rectangular ? "Rectangle" :
          p.type == ProfileType::Ellipse ? "Ellipse" :
          p.type == ProfileType::Angle ? "Angle" :
          p.type == ProfileType::HotRolledAngle ? "Hot-rolled angle" :
          p.type == ProfileType::Channel ? "Channel" :
          p.type == ProfileType::HotRolledChannel ? "Hot-rolled U" :
          p.type == ProfileType::FlatSteel ? "Flat steel" :
          p.type == ProfileType::CSteel ? "C steel" :
          p.type == ProfileType::TSteel ? "T steel" :
          p.type == ProfileType::HBeam ? "H-beam" : "Stadium")
      .arg(p.width).arg(p.height);
}

bool validateSmartFeatureIds(const PartDrawSpec &spec, QString *error) {
  std::set<std::string> seen;
  for (const auto &f : spec.smartFeatures) {
    if (f.id.empty()) continue;
    if (!isValidStableId(f.id) || !seen.insert(f.id).second) {
      if (error) *error = QStringLiteral("Invalid or duplicate smart feature ID");
      return false;
    }
  }
  return true;
}

struct ParsedWrappingDxf {
  SourceAsset asset;
  DxfImportOutput imported;
  double minX = 0.0;
  double maxX = 0.0;
  double minY = 0.0;
  double maxY = 0.0;
};

bool parseAndMeasureWrappingDxf(const QString &dxfPath, double rotateAngleDeg,
                                ParsedWrappingDxf *out, QString *error) {
  const auto fail = [&](const QString &message) {
    if (error) *error = message;
    return false;
  };
  if (dxfPath.trimmed().isEmpty() || !QFileInfo::exists(dxfPath) || !QFileInfo(dxfPath).isFile())
    return fail(QStringLiteral("File does not exist."));
  if (!std::isfinite(rotateAngleDeg) || std::abs(rotateAngleDeg) > 360.0)
    return fail(QStringLiteral("Rotate angle must be between -360 and 360 degrees."));

  try {
    AcceptedSourceFile accepted(dxfPath, ".dxf");
    auto reader = GeometryFactory::createDxfReader();
    DxfImportStage stage(true, 0.005);
    auto result = stage.execute(accepted.path().toStdWString(), *reader);
    if (!result.success) return fail(QString::fromStdString(result.errorMessage));
    if (result.cutContours.empty() && result.engraveContours.empty() && result.markContours.empty())
      return fail(QStringLiteral("No supported source contours"));

    const double rad = std::remainder(rotateAngleDeg, 360.0) * M_PI / 180.0;
    const double c = std::cos(rad);
    const double s = std::sin(rad);
    double minX = std::numeric_limits<double>::infinity();
    double maxX = -std::numeric_limits<double>::infinity();
    double minY = std::numeric_limits<double>::infinity();
    double maxY = -std::numeric_limits<double>::infinity();
    bool hasPoint = false;

    const auto includePt = [&](Vec2 rp) -> bool {
      if (!std::isfinite(rp.x) || !std::isfinite(rp.y)) return false;
      minX = std::min(minX, rp.x);
      maxX = std::max(maxX, rp.x);
      minY = std::min(minY, rp.y);
      maxY = std::max(maxY, rp.y);
      hasPoint = true;
      return true;
    };
    const auto rot = [&](Vec2 p) -> Vec2 {
      return {p.x * c - p.y * s, p.x * s + p.y * c};
    };

    const auto isMicroDebris = [](const Contour2D &contour) {
      if (contour.points.empty()) return true;
      double cMinX = std::numeric_limits<double>::infinity();
      double cMaxX = -std::numeric_limits<double>::infinity();
      double cMinY = std::numeric_limits<double>::infinity();
      double cMaxY = -std::numeric_limits<double>::infinity();
      double polyLen = 0.0;
      for (std::size_t i = 0; i < contour.points.size(); ++i) {
        const Vec2 p = contour.points[i];
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) return false;
        cMinX = std::min(cMinX, p.x);
        cMaxX = std::max(cMaxX, p.x);
        cMinY = std::min(cMinY, p.y);
        cMaxY = std::max(cMaxY, p.y);
        if (i > 0) polyLen += std::hypot(p.x - contour.points[i - 1].x, p.y - contour.points[i - 1].y);
      }
      for (const auto &sc : contour.sourceCurves) {
        if (const auto *arc = std::get_if<SourceArc2D>(&sc.geometry)) {
          if (arc->radiusMm >= 0.05) return false;
        }
      }
      return (cMaxX - cMinX) < 0.1 - 1e-6 && (cMaxY - cMinY) < 0.1 - 1e-6 && polyLen < 0.1 - 1e-6;
    };

    bool hasValidNonDebris = false;
    for (const auto *group : {&result.cutContours, &result.engraveContours, &result.markContours}) {
      for (const auto &cItem : *group) {
        if (!isMicroDebris(cItem)) { hasValidNonDebris = true; break; }
      }
      if (hasValidNonDebris) break;
    }
    if (hasValidNonDebris) {
      std::erase_if(result.cutContours, isMicroDebris);
      std::erase_if(result.engraveContours, isMicroDebris);
      std::erase_if(result.markContours, isMicroDebris);
    }

    for (const auto *group : {&result.cutContours, &result.engraveContours, &result.markContours}) {
      for (const auto &contour : *group) {
        for (const auto &p : contour.points) {
          if (!std::isfinite(p.x) || !std::isfinite(p.y) || !includePt(rot(p)))
            return fail(QStringLiteral("DXF source has nonfinite coordinates"));
        }
        for (const auto &sc : contour.sourceCurves) {
          if (const auto *arc = std::get_if<SourceArc2D>(&sc.geometry)) {
            if (!std::isfinite(arc->center.x) || !std::isfinite(arc->center.y) ||
                !std::isfinite(arc->radiusMm) || !std::isfinite(arc->sweepDeg) || arc->radiusMm <= 0.0)
              return fail(QStringLiteral("DXF source has invalid arc coordinates"));
            const Vec2 rc = rot(arc->center);
            const Vec2 rs = rot(arc->start);
            const Vec2 re = rot(arc->end);
            if (!includePt(rs) || !includePt(re))
              return fail(QStringLiteral("DXF source has nonfinite coordinates"));
            if (std::abs(arc->sweepDeg) >= 360.0 - tol::angleDeg) {
              if (!includePt({rc.x - arc->radiusMm, rc.y - arc->radiusMm}) ||
                  !includePt({rc.x + arc->radiusMm, rc.y + arc->radiusMm}))
                return fail(QStringLiteral("DXF source has nonfinite coordinates"));
            } else {
              const double a0 = std::atan2(rs.y - rc.y, rs.x - rc.x);
              const double sw = arc->sweepDeg * M_PI / 180.0;
              for (double ca : {0.0, 0.5 * M_PI, M_PI, -0.5 * M_PI}) {
                double delta = std::fmod(sw >= 0.0 ? ca - a0 : a0 - ca, 2.0 * M_PI);
                if (delta < 0.0) delta += 2.0 * M_PI;
                if (delta <= std::abs(sw) + 1e-12) {
                  if (!includePt({rc.x + arc->radiusMm * std::cos(ca),
                                  rc.y + arc->radiusMm * std::sin(ca)}))
                    return fail(QStringLiteral("DXF source has nonfinite coordinates"));
                }
              }
            }
          }
        }
      }
    }

    if (!hasPoint || ((maxX - minX) <= tol::coincident && (maxY - minY) <= tol::coincident))
      return fail(QStringLiteral("DXF source has empty or zero-span geometry"));

    if (out) {
      out->asset = accepted.asset();
      out->imported = std::move(result);
      out->minX = minX;
      out->maxX = maxX;
      out->minY = minY;
      out->maxY = maxY;
    }
    return true;
  } catch (const std::exception &e) {
    return fail(QString::fromUtf8(e.what()));
  }
}
} // namespace

bool DocumentController::createSmartDrawnPart(PartDrawSpec spec, QString *error) {
  const auto fail = [&](const QString &message) {
    if (error) *error = message;
    return false;
  };
  if (generating_ || playbackBusy_ || jobWriteBusy_)
    return fail(QStringLiteral("Wait until the workspace is stopped"));
  spec.authoredInSmartDraw = true;
  if (!validateSmartFeatureIds(spec, error)) return false;

  try {
    auto source = buildParametricSource(spec, 0.0, &doc_.systemConfig.accuracy);
    source.name = defaultDrawnPartName(spec.profile).toStdString();
    const auto before = captureSnapshot();
    const auto workspace = layerWorkspace_;
    appendSource(std::move(source));
    pushUndoSnapshot(before, workspace, true);
    compileCamPaths(layerWorkspace_.partId);
  } catch (const std::exception &e) {
    return fail(QString::fromUtf8(e.what()));
  }
  emit featuresChanged();
  emit documentChanged();
  emit camPresentationChanged();
  return true;
}

bool DocumentController::updateSmartDrawnPart(const std::string &partId, PartDrawSpec spec,
                                              QString *error) {
  const auto fail = [&](const QString &message) {
    if (error) *error = message;
    return false;
  };
  if (generating_ || playbackBusy_ || jobWriteBusy_)
    return fail(QStringLiteral("Workspace is busy - wait until stopped"));
  if (partId.empty())
    return fail(QStringLiteral("Source part is not available"));
  if (doc_.layerProject.contentRevision == std::numeric_limits<std::uint64_t>::max())
    return fail(QStringLiteral("Project revision capacity reached"));

  const auto existingSource = std::find_if(doc_.library.begin(), doc_.library.end(),
      [&](const auto &p) { return p.id == partId; });
  const auto existingBinding = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
      [&](const auto &p) { return p.id == partId; });
  if (existingSource == doc_.library.end() || existingBinding == doc_.layerProject.parts.end())
    return fail(QStringLiteral("Source part is not available"));
  if (existingBinding->epoch == std::numeric_limits<std::uint64_t>::max() ||
      existingSource->geometryRevision == std::numeric_limits<std::uint64_t>::max())
    return fail(QStringLiteral("Part revision capacity reached"));

  for (const auto &r : doc_.layerProject.results) {
    if (!r.locked) continue;
    const bool inPartIds = std::find(r.partIds.begin(), r.partIds.end(), partId) != r.partIds.end();
    const bool inPlacements = std::any_of(r.placementItems.begin(), r.placementItems.end(),
        [&](const auto &pl) { return pl.partId == partId; });
    if (inPartIds || inPlacements)
      return fail(QStringLiteral("Affected Result is locked - unlock before editing drawn part"));
  }

  spec.authoredInSmartDraw = true;
  if (!validateSmartFeatureIds(spec, error)) return false;
  const double seamAngle = (partId == layerWorkspace_.partId) ? doc_.seamAngle : existingSource->seamAngle;

  LibraryPart rebuilt;
  try {
    rebuilt = buildParametricSource(spec, seamAngle, &doc_.systemConfig.accuracy);
  } catch (const std::exception &e) {
    return fail(QString::fromUtf8(e.what()));
  }

  try {
    const auto before = captureSnapshot();
    const auto beforeWorkspace = layerWorkspace_;
    auto candidate = doc_;
    auto srcIt = std::find_if(candidate.library.begin(), candidate.library.end(),
        [&](const auto &p) { return p.id == partId; });
    auto partIt = std::find_if(candidate.layerProject.parts.begin(), candidate.layerProject.parts.end(),
        [&](const auto &p) { return p.id == partId; });
    if (srcIt == candidate.library.end() || partIt == candidate.layerProject.parts.end())
      return fail(QStringLiteral("Source part is not available"));

    rebuilt.id = partId;
    rebuilt.name = srcIt->name;
    rebuilt.demand = srcIt->demand;
    rebuilt.seamAngle = srcIt->seamAngle;
    rebuilt.geometryRevision = srcIt->geometryRevision + 1;

    ++partIt->epoch;
    partIt->craftRevision = 0;
    partIt->sectionKey = stockSectionKey(rebuilt.profile, candidate.systemConfig.partThicknessDifferentiation);
    rebuilt.craft = CraftState{partIt->epoch};
    rebuilt.appliedProcessLabels.reset();
    rebuilt.unsplitFeatures = {};
    rebuilt.unsplitBindings.clear();

    partIt->contours.clear();
    for (const auto &f : rebuilt.features.features) {
      const auto kind = f.isEndCut() ? ContourKind::Cutoff :
          (f.type == FeatureType::Engrave || f.type == FeatureType::Mark) ? ContourKind::Mark : ContourKind::Hole;
      const auto cutoffEnd = f.isEndCut() ?
          (f.axialPosition <= rebuilt.profile.length * 0.5 ? CutoffEnd::Start : CutoffEnd::End) : CutoffEnd::Unknown;
      const bool planar = f.isEndCut() ? (f.type == FeatureType::StraightEndCut) : f.isClosed;
      const auto defaultLayer = (kind == ContourKind::Mark) ? layerId(8) : layerId(1);
      partIt->contours.push_back({std::to_string(f.id), kind, defaultLayer, f.isClosed, planar, cutoffEnd});
    }
    qualifySourceCurves(rebuilt, *partIt, std::nullopt);
    *srcIt = std::move(rebuilt);

    for (auto &r : candidate.layerProject.results) {
      const bool inPartIds = std::find(r.partIds.begin(), r.partIds.end(), partId) != r.partIds.end();
      const bool inPlacements = std::any_of(r.placementItems.begin(), r.placementItems.end(),
          [&](const auto &pl) { return pl.partId == partId; });
      if (inPartIds || inPlacements) r.stale.insert("GeometryChanged");
    }

    candidate.camCache.erase(partId);
    candidate.pipelineState.invalidateFrom(PipelineStage::Toolpath);
    ++candidate.layerProject.contentRevision;

    const std::string targetPartId = partId;
    doc_ = std::move(candidate);
    cancelCamGeneration();
    layerWorkspace_.partId = targetPartId;
    layerWorkspace_.resultContext = false;
    layerWorkspace_.resultId.clear();
    selection_.clear();
    const auto updatedSrc = std::find_if(doc_.library.begin(), doc_.library.end(),
        [&](const auto &p) { return p.id == targetPartId; });
    loadSource(*updatedSrc);

    pushUndoSnapshot(before, beforeWorkspace, true);
    compileCamPaths(targetPartId);
  } catch (const std::exception &e) {
    return fail(QString::fromUtf8(e.what()));
  }

  setDirty(true);
  emit libraryChanged();
  emit currentPartChanged();
  emit selectionChanged();
  emit layersChanged();
  emit featuresChanged();
  emit documentChanged();
  emit camPresentationChanged();
  return true;
}

bool DocumentController::measureWrappingDxfBounds(const QString &dxfPath, double rotateAngleDeg,
                                                  Vec2 *outSizeMm, QString *error) {
  ParsedWrappingDxf parsed;
  if (!parseAndMeasureWrappingDxf(dxfPath, rotateAngleDeg, &parsed, error)) return false;
  if (outSizeMm) *outSizeMm = {parsed.maxX - parsed.minX, parsed.maxY - parsed.minY};
  return true;
}

bool DocumentController::createWrappingPart(const WrappingPartSpec &spec, QString *error) {
  const auto fail = [&](const QString &message) {
    if (error) *error = message;
    return false;
  };
  if (generating_ || playbackBusy_ || jobWriteBusy_)
    return fail(QStringLiteral("Wait until the workspace is stopped"));
  if (spec.dxfPath.trimmed().isEmpty() || !QFileInfo::exists(spec.dxfPath) || !QFileInfo(spec.dxfPath).isFile())
    return fail(QStringLiteral("File does not exist."));

  TubeProfile normalized = spec.sectionProfile;
  if (normalized.isOpenProfile() ||
      (normalized.type != ProfileType::Round &&
       normalized.type != ProfileType::Square &&
       normalized.type != ProfileType::Rectangular &&
       normalized.type != ProfileType::Ellipse &&
       normalized.type != ProfileType::Stadium)) {
    return fail(QStringLiteral("Wrapping part requires one of the 5 closed tube profiles."));
  }
  for (double v : {normalized.outerRadius, normalized.width, normalized.height,
                   normalized.cornerRadius, normalized.wallThickness}) {
    if (!std::isfinite(v))
      return fail(QStringLiteral("Section dimensions must be finite."));
  }
  if (normalized.isRound()) {
    if (normalized.outerRadius <= 0.0 || normalized.wallThickness <= 0.0 ||
        normalized.wallThickness >= normalized.outerRadius)
      return fail(QStringLiteral("Use finite diameter > 0 and 0 < wall < diameter / 2."));
    normalized.width = 0.0;
    normalized.height = 0.0;
    normalized.cornerRadius = 0.0;
    normalized.webThickness = 0.0;
  } else {
    normalized.outerRadius = 0.0;
    normalized.webThickness = 0.0;
    if (normalized.type == ProfileType::Stadium) {
      if (normalized.width <= normalized.height)
        return fail(QStringLiteral("Width must exceed height for Stadium section"));
      if (std::abs(normalized.cornerRadius - 0.5 * normalized.height) > tol::coincident)
        return fail(QStringLiteral("Stadium corner radius must equal half height."));
      normalized.cornerRadius = 0.5 * normalized.height;
    } else if (normalized.type == ProfileType::Ellipse) {
      if (normalized.width < normalized.height || std::abs(normalized.cornerRadius) > tol::coincident)
        return fail(QStringLiteral("Invalid ellipse dimensions or corner radius."));
      normalized.cornerRadius = 0.0;
    } else if (normalized.type == ProfileType::Square) {
      if (normalized.width <= 0.0 || std::abs(normalized.width - normalized.height) > tol::coincident)
        return fail(QStringLiteral("Square width and height must be positive and equal."));
    }
  }

  TubeProfile testProfile = normalized;
  testProfile.length = 100.0;
  if (stockSectionKey(testProfile).empty())
    return fail(QStringLiteral("Invalid section dimensions or wall thickness."));
  const auto perimCheck = camProfilePerimeter(camProfileFor(testProfile));
  if (perimCheck.isErr())
    return fail(QString::fromStdString(perimCheck.error().message));

  if (!std::isfinite(spec.leftDistanceMm) || spec.leftDistanceMm < 0.0 ||
      !std::isfinite(spec.rightDistanceMm) || spec.rightDistanceMm < 0.0 ||
      !std::isfinite(spec.wrapStartingMm)) {
    return fail(QStringLiteral("Wrap distances and starting offset must be finite and non-negative."));
  }

  ParsedWrappingDxf parsed;
  if (!parseAndMeasureWrappingDxf(spec.dxfPath, spec.rotateAngleDeg, &parsed, error))
    return false;

  const double spanX = parsed.maxX - parsed.minX;
  const double tubeLengthMm = spec.leftDistanceMm + spanX + spec.rightDistanceMm;
  if (!std::isfinite(tubeLengthMm) || tubeLengthMm <= tol::gapClose || tubeLengthMm > 12000.0)
    return fail(QStringLiteral("Resulting wrapped tube length must be in (0.01, 12000] mm."));

  try {
    LibraryPart source;
    const QString baseName = QFileInfo(spec.dxfPath).completeBaseName();
    source.name = (baseName.isEmpty() ? QStringLiteral("Wrapped part") : baseName).toStdString();
    source.profile = normalized;
    source.profile.length = tubeLengthMm;
    source.geometry.source = ImportSource::DXF;
    source.geometry.originalFile = spec.dxfPath.toStdString();
    source.geometry.dxfCutContours = std::move(parsed.imported.cutContours);
    source.geometry.dxfEngraveContours = std::move(parsed.imported.engraveContours);
    source.geometry.dxfMarkContours = std::move(parsed.imported.markContours);
    source.geometry.wrapAlignment.rotation = spec.rotateAngleDeg;
    source.geometry.wrapAlignment.scale = 1.0;
    source.geometry.wrapAlignment.xOffset = spec.leftDistanceMm - parsed.minX;
    source.geometry.wrapAlignment.yOffset = spec.wrapStartingMm - parsed.minY;
    source.geometry.hasEndCutoffs = true;
    source.geometry.nestedHoleRecognition = spec.nestedHoleRecognition;
    source.geometry.wrapTubeProfile = source.profile;
    source.acceptedAsset = std::move(parsed.asset);
    source.acceptedAsset->options.nestedHoleRecognition = spec.nestedHoleRecognition;

    auto mapper = GeometryFactory::createSurfaceMapper();
    mapper->setTubeProfile(source.profile);
    mapper->setSeamAngle(0.0);
    DxfWrapStage wrap;
    auto wrapped = wrap.execute(source.geometry, source.profile, *mapper);
    if (!wrapped.success)
      return fail(QString::fromStdString(wrapped.errorMessage));
    if (wrapped.features.features.size() < 3)
      return fail(QStringLiteral("No supported source contours"));
    source.features = std::move(wrapped.features);

    const auto before = captureSnapshot();
    const auto workspace = layerWorkspace_;
    appendSource(std::move(source));
    pushUndoSnapshot(before, workspace, true);
    compileCamPaths(layerWorkspace_.partId);
  } catch (const std::exception &e) {
    return fail(QString::fromUtf8(e.what()));
  }

  emit featuresChanged();
  emit documentChanged();
  emit camPresentationChanged();
  return true;
}

bool DocumentController::importProjectEedf(const QString &path, QString *error) {
  const auto fail = [&](const QString &message) {
    if (error) *error = message;
    return false;
  };
  if (generating_ || playbackBusy_ || jobWriteBusy_)
    return fail(QStringLiteral("Wait until the workspace is stopped"));
  QFile in(path);
  if (!in.open(QIODevice::ReadOnly))
    return fail(QStringLiteral("Cannot open part file."));
  const QByteArray bytes = in.readAll();
  if (bytes.isEmpty())
    return fail(QStringLiteral("Part file is empty."));
  const QByteArray trimmed = bytes.trimmed();
  if (trimmed.isEmpty() || trimmed.front() != '{') {
    return fail(QStringLiteral("BY_DESIGN_4AXIS: Proprietary OEM binary .eedf is unsupported; use STEP or project .eedf/.modelpart."));
  }
  PartDrawSpec loaded;
  std::string decodeErr;
  if (!io::readSmartDrawEedf(bytes.toStdString(), &loaded, &decodeErr)) {
    return fail(QString::fromStdString(
        decodeErr.empty()
            ? "BY_DESIGN_4AXIS: Unsupported .eedf format; use project .eedf/.modelpart or STEP."
            : decodeErr));
  }
  loaded.authoredInSmartDraw = true;
  if (!createSmartDrawnPart(std::move(loaded), error)) return false;
  const QString base = QFileInfo(path).completeBaseName().trimmed();
  if (!base.isEmpty() && !doc_.library.empty()) {
    std::string desired = base.toStdString();
    for (int suffix = 2; std::any_of(doc_.library.begin(), doc_.library.end() - 1,
                                     [&](const auto &p) { return p.name == desired; }); ++suffix) {
      desired = base.toStdString() + " (" + std::to_string(suffix) + ")";
    }
    doc_.library.back().name = desired;
    emit libraryChanged();
  }
  return true;
}

bool DocumentController::createCompiledAuthoringParts(
    const std::vector<CompiledAuthoringPart> &parts,
    bool singleSmartDrawFlag,
    QString *error) {
  const auto fail = [&](const QString &message) {
    if (error) *error = message;
    return false;
  };
  if (generating_ || playbackBusy_ || jobWriteBusy_)
    return fail(QStringLiteral("Wait until the workspace is stopped"));
  if (parts.empty())
    return true; // Bounded empty-BOM no-op

  struct StagedEntry {
    LibraryPart source;
    std::vector<std::string> targets;
    CompiledAuthoringPart spec;
  };
  std::vector<StagedEntry> staged;
  staged.reserve(parts.size());

  try {
    for (const auto &cp : parts) {
      if (cp.demand < 1 || cp.demand > 9999)
        return fail(QStringLiteral("Part demand must be between 1 and 9999."));
      PartDrawSpec spec = cp.drawSpec;
      spec.authoredInSmartDraw = singleSmartDrawFlag;
      if (!validateSmartFeatureIds(spec, error)) return false;
      LibraryPart source = buildParametricSource(spec, 0.0, &doc_.systemConfig.accuracy);
      source.name = cp.name.empty() ? defaultDrawnPartName(spec.profile).toStdString() : cp.name;
      source.demand = cp.demand;

      const int markSlot = std::clamp(cp.markingLayerSlot, 1, 8);
      const std::string closedMarkLayer = layerId(markSlot);
      const bool markSlotIsEngrave =
          (doc_.layerProject.layers[static_cast<std::size_t>(markSlot - 1)].intent == LayerIntent::Engrave);
      const std::string openMarkLayer = markSlotIsEngrave ? closedMarkLayer : layerId(8);

      std::vector<std::string> targets;
      targets.reserve(source.features.features.size() + cp.twoDEdits.size());
      for (const auto &f : source.features.features) {
        const bool isMk = !f.isEndCut() && (f.type == FeatureType::Engrave || f.type == FeatureType::Mark);
        targets.push_back(isMk ? (f.isClosed ? closedMarkLayer : openMarkLayer) : layerId(1));
      }

      if (!cp.twoDEdits.empty()) {
        std::vector<CamTwoDContour> adjustedEdits = cp.twoDEdits;
        for (auto &ed : adjustedEdits) {
          if (ed.isMark) {
            ed.layerId = ed.closed ? closedMarkLayer : openMarkLayer;
          } else if (ed.layerId.empty()) {
            ed.layerId = layerId(1);
          }
        }
        source.geometry.twoDEdits = adjustedEdits;
        appendTwoDEditsToFeatures(source, source.geometry.twoDEdits, &targets);
      }

      staged.push_back({std::move(source), std::move(targets), cp});
    }

    const auto before = captureSnapshot();
    const auto workspace = layerWorkspace_;
    std::vector<std::string> createdIds;
    createdIds.reserve(staged.size());
    {
      const QSignalBlocker batchBlocker(this);
      for (auto &entry : staged) {
        appendSource(std::move(entry.source), entry.targets);
        const std::string pid = doc_.library.back().id;
        createdIds.push_back(pid);

        const auto &cp = entry.spec;
        if ((cp.autoWeldseamAvoidance || cp.autoCuttingLineProcess > 0 || cp.autoPipeFaceProcess > 0) &&
            !doc_.library.back().profile.isOpenProfile() &&
            doc_.library.back().profile.wallThickness > tol::coincident) {
          auto &addedSrc = doc_.library.back();
          auto &addedBind = doc_.layerProject.parts.back();
          addedSrc.craft.epoch = addedBind.epoch;
          for (const auto &c : addedBind.contours) {
            if (c.kind == ContourKind::Mark) continue;
            const auto lay = std::find_if(doc_.layerProject.layers.begin(), doc_.layerProject.layers.end(),
                                          [&](const auto &l) { return l.id == c.layerId; });
            if (lay == doc_.layerProject.layers.end() || lay->intent != LayerIntent::Cut) continue;
            const auto fIt = std::find_if(addedSrc.features.features.begin(), addedSrc.features.features.end(),
                                          [&](const auto &f) { return std::to_string(f.id) == c.localId; });
            ContourCraftIntent ci;
            if (c.kind == ContourKind::Cutoff) {
              if (cp.autoCuttingLineProcess == 2) {
                ci.innerContour = InnerContourIntent{true};
              } else if (cp.autoCuttingLineProcess == 1 && fIt != addedSrc.features.features.end() &&
                         !fIt->boundary3D.points.empty()) {
                double minX = 1e30, maxX = -1e30;
                for (const auto &pt : fIt->boundary3D.points) {
                  minX = std::min(minX, pt.x);
                  maxX = std::max(maxX, pt.x);
                }
                if ((maxX - minX) > tol::coincident * 5.0)
                  ci.weldseam = WeldseamCompensationIntent{WeldseamMode::SectionAntiInterference};
              } else if (cp.autoWeldseamAvoidance) {
                ci.weldseam = WeldseamCompensationIntent{
                    WeldseamMode::SeamAvoidance, cp.autoWeldseamAngleDeg, 4.0, 1.5};
              }
            } else if (c.kind == ContourKind::Hole) {
              if (cp.autoPipeFaceProcess == 2) {
                ci.innerContour = InnerContourIntent{true};
              } else if (cp.autoPipeFaceProcess == 1) {
                ci.intersectHole = IntersectHoleIntent{IntersectHoleMode::Vertical};
              }
              if (cp.autoWeldseamAvoidance && !ci.weldseam) {
                ci.weldseam = WeldseamCompensationIntent{
                    WeldseamMode::SeamAvoidance, cp.autoWeldseamAngleDeg, 4.0, 1.5};
              }
            }
            if (hasAnyCraftIntent(ci))
              addedSrc.craft.contours[c.localId] = std::move(ci);
          }
          if (!addedSrc.craft.contours.empty()) {
            ++addedBind.craftRevision;
            loadSource(addedSrc);
          }
        }
      }
      if (!createdIds.empty()) {
        activatePart(createdIds.front());
      }
      pushUndoSnapshot(before, workspace, true);

      for (const auto &pid : createdIds) {
        if (!compileCamPaths(pid)) {
          auto srcIt = std::find_if(doc_.library.begin(), doc_.library.end(),
                                    [&](const auto &p) { return p.id == pid; });
          auto bindIt = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
                                     [&](const auto &p) { return p.id == pid; });
          if (srcIt != doc_.library.end() && bindIt != doc_.layerProject.parts.end() &&
              !srcIt->craft.contours.empty()) {
            for (auto &[cid, ci] : srcIt->craft.contours) {
              if (ci.intersectHole && ci.intersectHole->mode == IntersectHoleMode::Vertical)
                ci.intersectHole->mode = IntersectHoleMode::Common;
            }
            if (!compileCamPaths(pid)) {
              for (auto it = srcIt->craft.contours.begin(); it != srcIt->craft.contours.end();) {
                it->second.intersectHole.reset();
                if (!hasAnyCraftIntent(it->second)) it = srcIt->craft.contours.erase(it);
                else ++it;
              }
              if (srcIt->craft.contours.empty()) bindIt->craftRevision = 0;
              compileCamPaths(pid);
            }
          }
        }
      }
    }
    if (!createdIds.empty()) {
      activatePart(createdIds.front());
    }
  } catch (const std::exception &e) {
    return fail(QString::fromUtf8(e.what()));
  }

  emit libraryChanged();
  emit currentPartChanged();
  emit featuresChanged();
  emit layersChanged();
  emit documentChanged();
  emit camPresentationChanged();
  return true;
}

bool DocumentController::applyTwoDEdits(
    const std::string &partId,
    const std::vector<CamTwoDContour> &newTwoDEdits,
    const std::vector<std::pair<std::string, std::string>> &existingLayerAssignments,
    QString *error) {
  const auto fail = [&](const QString &message) {
    if (error) *error = message;
    return false;
  };
  if (generating_ || playbackBusy_ || jobWriteBusy_)
    return fail(QStringLiteral("Workspace is busy - wait until stopped"));
  if (partId.empty())
    return fail(QStringLiteral("Source part is not available"));
  if (doc_.layerProject.contentRevision == std::numeric_limits<std::uint64_t>::max())
    return fail(QStringLiteral("Project revision capacity reached"));

  storeActiveSource();
  const auto existingSource = std::find_if(doc_.library.begin(), doc_.library.end(),
      [&](const auto &p) { return p.id == partId; });
  const auto existingBinding = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
      [&](const auto &p) { return p.id == partId; });
  if (existingSource == doc_.library.end() || existingBinding == doc_.layerProject.parts.end())
    return fail(QStringLiteral("Source part is not available"));
  if (existingBinding->epoch == std::numeric_limits<std::uint64_t>::max() ||
      existingSource->geometryRevision == std::numeric_limits<std::uint64_t>::max())
    return fail(QStringLiteral("Part revision capacity reached"));

  for (const auto &r : doc_.layerProject.results) {
    if (!r.locked) continue;
    const bool inPartIds = std::find(r.partIds.begin(), r.partIds.end(), partId) != r.partIds.end();
    const bool inPlacements = std::any_of(r.placementItems.begin(), r.placementItems.end(),
        [&](const auto &pl) { return pl.partId == partId; });
    if (inPartIds || inPlacements)
      return fail(QStringLiteral("Affected Result is locked - unlock before 2D editing"));
  }

  try {
    LibraryPart rebuilt;
    if (existingSource->geometry.isDrawn() && existingSource->geometry.drawSpec) {
      rebuilt = buildParametricSource(*existingSource->geometry.drawSpec, existingSource->seamAngle,
                                      &existingSource->geometry.drawSpec->authoringAccuracy);
    } else if (existingSource->geometry.isDXF()) {
      rebuilt = *existingSource;
      rebuilt.geometry.twoDEdits.clear();
      auto mapper = GeometryFactory::createSurfaceMapper();
      mapper->setTubeProfile(rebuilt.profile);
      mapper->setSeamAngle(rebuilt.seamAngle);
      DxfWrapStage wrap;
      auto wrapped = wrap.execute(rebuilt.geometry, rebuilt.profile, *mapper);
      if (!wrapped.success) return fail(QString::fromStdString(wrapped.errorMessage));
      rebuilt.features = std::move(wrapped.features);
    } else if (existingSource->geometry.isSTEP()) {
      rebuilt = *existingSource;
      rebuilt.geometry.twoDEdits.clear();
      std::erase_if(rebuilt.features.features, [](const CutFeature &f) {
        return !f.sourceCurves.curves.empty() &&
               f.sourceCurves.curves.front().sourceKey.rfind("twod:", 0) == 0;
      });
    } else {
      return fail(QStringLiteral("Unsupported source kind for 2D editing"));
    }

    std::map<std::string, std::string> overrideMap;
    for (const auto &[localId, lid] : existingLayerAssignments) {
      overrideMap[localId] = lid;
    }

    using LayerElem = std::remove_cvref_t<decltype(doc_.layerProject.layers.front())>;
    const auto findLayer = [&](const std::string &lid) -> const LayerElem * {
      const auto it = std::find_if(doc_.layerProject.layers.begin(), doc_.layerProject.layers.end(),
                                   [&](const auto &l) { return l.id == lid; });
      return it != doc_.layerProject.layers.end() ? &(*it) : nullptr;
    };

    std::vector<std::string> baseLayers;
    baseLayers.reserve(rebuilt.features.features.size() + newTwoDEdits.size());
    for (const auto &f : rebuilt.features.features) {
      const std::string lidKey = std::to_string(f.id);
      std::string chosenLayer = layerId(1);
      const auto oldBind = std::find_if(existingBinding->contours.begin(), existingBinding->contours.end(),
                                        [&](const auto &c) { return c.localId == lidKey; });
      if (oldBind != existingBinding->contours.end()) chosenLayer = oldBind->layerId;
      if (const auto ov = overrideMap.find(lidKey); ov != overrideMap.end()) chosenLayer = ov->second;
      const LayerElem *lay = findLayer(chosenLayer);
      if (!lay) return fail(QStringLiteral("Unknown target layer in 2D editing"));
      if (!f.isClosed && !rebuilt.profile.isOpenProfile() && lay->intent == LayerIntent::Cut) {
        return fail(QStringLiteral("Open contour cannot be assigned to a Cut layer; use Layer 8 (Mark)."));
      }
      baseLayers.push_back(chosenLayer);
    }

    std::vector<CamTwoDContour> validatedEdits = newTwoDEdits;
    for (auto &ed : validatedEdits) {
      if (ed.layerId.empty()) ed.layerId = ed.isMark ? layerId(8) : layerId(1);
      const LayerElem *lay = findLayer(ed.layerId);
      if (!lay) return fail(QStringLiteral("Unknown layer on 2D contour"));
      if (lay->intent == LayerIntent::Engrave) {
        ed.isMark = true;
      } else {
        ed.isMark = false;
        if (!ed.closed && !rebuilt.profile.isOpenProfile()) {
          return fail(QStringLiteral("Open 2D contours require an Engrave/Mark layer (e.g. Layer 8)."));
        }
      }
    }

    rebuilt.geometry.twoDEdits = validatedEdits;
    appendTwoDEditsToFeatures(rebuilt, rebuilt.geometry.twoDEdits, &baseLayers);

    const auto before = captureSnapshot();
    const auto beforeWorkspace = layerWorkspace_;
    auto candidate = doc_;
    auto srcIt = std::find_if(candidate.library.begin(), candidate.library.end(),
        [&](const auto &p) { return p.id == partId; });
    auto partIt = std::find_if(candidate.layerProject.parts.begin(), candidate.layerProject.parts.end(),
        [&](const auto &p) { return p.id == partId; });
    if (srcIt == candidate.library.end() || partIt == candidate.layerProject.parts.end())
      return fail(QStringLiteral("Source part is not available"));

    rebuilt.id = partId;
    rebuilt.name = srcIt->name;
    rebuilt.demand = srcIt->demand;
    rebuilt.seamAngle = srcIt->seamAngle;
    rebuilt.acceptedAsset = srcIt->acceptedAsset;
    rebuilt.geometryRevision = srcIt->geometryRevision + 1;

    ++partIt->epoch;
    partIt->craftRevision = 0;
    partIt->sectionKey = stockSectionKey(rebuilt.profile, candidate.systemConfig.partThicknessDifferentiation);
    rebuilt.craft = CraftState{partIt->epoch};
    rebuilt.appliedProcessLabels.reset();
    rebuilt.unsplitFeatures = {};
    rebuilt.unsplitBindings.clear();

    const bool isSmartDrawn = rebuilt.geometry.isDrawn() && rebuilt.geometry.drawSpec &&
        (rebuilt.geometry.drawSpec->authoredInSmartDraw || !rebuilt.geometry.drawSpec->smartFeatures.empty());
    partIt->contours.clear();
    for (std::size_t i = 0; i < rebuilt.features.features.size(); ++i) {
      const auto &f = rebuilt.features.features[i];
      const auto kind = f.isEndCut() ? ContourKind::Cutoff :
          (f.type == FeatureType::Engrave || f.type == FeatureType::Mark) ? ContourKind::Mark : ContourKind::Hole;
      const auto cutoffEnd = f.isEndCut() ?
          (f.axialPosition <= rebuilt.profile.length * 0.5 ? CutoffEnd::Start : CutoffEnd::End) : CutoffEnd::Unknown;
      auto [importedEnd3D, importedPlanar] = extractImportedEndBoundaryAndPlanarity(rebuilt, f);
      const bool planar = isSmartDrawn && f.isEndCut()
          ? (f.type == FeatureType::StraightEndCut)
          : (!importedEnd3D.empty() ? importedPlanar : f.isClosed);
      partIt->contours.push_back({std::to_string(f.id), kind, baseLayers[i], f.isClosed, planar, cutoffEnd,
                                  false, {}, std::move(importedEnd3D)});
    }

    qualifySourceCurves(
        rebuilt, *partIt,
        rebuilt.acceptedAsset ? std::optional<std::string>{io::sha256Hex(rebuilt.acceptedAsset->bytes)} : std::nullopt);
    *srcIt = std::move(rebuilt);

    for (auto &r : candidate.layerProject.results) {
      const bool inPartIds = std::find(r.partIds.begin(), r.partIds.end(), partId) != r.partIds.end();
      const bool inPlacements = std::any_of(r.placementItems.begin(), r.placementItems.end(),
          [&](const auto &pl) { return pl.partId == partId; });
      if (inPartIds || inPlacements) r.stale.insert("GeometryChanged");
    }

    candidate.camCache.erase(partId);
    candidate.pipelineState.invalidateFrom(PipelineStage::Toolpath);
    ++candidate.layerProject.contentRevision;

    const std::string targetPartId = partId;
    doc_ = std::move(candidate);
    cancelCamGeneration();
    layerWorkspace_.partId = targetPartId;
    layerWorkspace_.resultContext = false;
    layerWorkspace_.resultId.clear();
    selection_.clear();
    const auto updatedSrc = std::find_if(doc_.library.begin(), doc_.library.end(),
        [&](const auto &p) { return p.id == targetPartId; });
    loadSource(*updatedSrc);

    pushUndoSnapshot(before, beforeWorkspace, true);
    compileCamPaths(targetPartId);
  } catch (const std::exception &e) {
    return fail(QString::fromUtf8(e.what()));
  }

  setDirty(true);
  emit libraryChanged();
  emit currentPartChanged();
  emit selectionChanged();
  emit layersChanged();
  emit featuresChanged();
  emit documentChanged();
  emit camPresentationChanged();
  return true;
}

void DocumentController::generate() {
  if (layerPreviewBlocked_) {
    emit generateComplete(false, {"Preview unavailable: layer process "
                                  "adapter/capability is not verified"});
    return;
  }
  if (!doc_.importedGeom.hasGeometry()) {
    emit generateComplete(false, {"No geometry loaded"});
    return;
  }

  if (generating_)
    return; // block double-invoke
  generating_ = true;

  emit generateStarted();

  // Invoke worker on its thread (queued connection via moveToThread)
  QMetaObject::invokeMethod(worker_, "runPipeline", Qt::QueuedConnection,
                            Q_ARG(ltc::TubeDocument *, &doc_));
}

void DocumentController::onStageStarted(int stageIndex,
                                        const QString &stageName) {
  emit stageProgress(stageIndex, stageName);
}

void DocumentController::onPipelineComplete(bool success,
                                            const QStringList &warnings) {
  generating_ = false;

  storeActiveSource();

  if (success) {
    // Generating preview is not a project Save.
    setDirty(true);
    emit toolpathsChanged();
  }

  emit featuresChanged();
  emit generateComplete(success, warnings);
  emit documentChanged();
}

void DocumentController::exportGcode(const QString &path) {
  if (!doc_.layerProject.results.empty()) {
    QStringList unmergedFreshIds;
    for (const auto &res : doc_.layerProject.results) {
      if (res.stale.empty() && res.mergeGroups.empty()) {
        unmergedFreshIds << QString::fromStdString(res.id);
      }
    }
    const QString curId = QString::fromStdString(layerWorkspace_.resultId);
    ResultScope scope = ResultScope::All;
    QStringList checkedIds;
    if (!unmergedFreshIds.isEmpty() &&
        static_cast<std::size_t>(unmergedFreshIds.size()) < doc_.layerProject.results.size()) {
      scope = ResultScope::Selected;
      checkedIds = unmergedFreshIds;
    } else if (!curId.isEmpty() && layerWorkspace_.resultContext) {
      scope = ResultScope::Current;
    }
    PostProcessorOptions postOpts;
    {
      QSettings s(QStringLiteral("laser_asking"), QStringLiteral("postprocessor_g4"));
      postOpts.axialAxis = s.value(QStringLiteral("axis/axial"), QStringLiteral("X")).toString().toStdString();
      postOpts.verticalAxis = s.value(QStringLiteral("axis/vertical"), QStringLiteral("Y")).toString().toStdString();
      postOpts.transverseAxis = s.value(QStringLiteral("axis/transverse"), QStringLiteral("Z")).toString().toStdString();
      postOpts.rotaryAxis = s.value(QStringLiteral("axis/rotary"), QStringLiteral("A")).toString().toStdString();
      postOpts.laserOnCode = s.value(QStringLiteral("mcode/laserOn"), QStringLiteral("M62 P0")).toString().toStdString();
      postOpts.laserOffCode = s.value(QStringLiteral("mcode/laserOff"), QStringLiteral("M63 P0")).toString().toStdString();
      postOpts.gasCutOnCode = s.value(QStringLiteral("mcode/gasCutOn"), QStringLiteral("M62 P1")).toString().toStdString();
      postOpts.gasMarkOnCode = s.value(QStringLiteral("mcode/gasMarkOn"), QStringLiteral("M62 P2")).toString().toStdString();
      postOpts.gasOffCode = s.value(QStringLiteral("mcode/gasOff"), QStringLiteral("M63 P1")).toString().toStdString();
      postOpts.gasMarkOffCode = s.value(QStringLiteral("mcode/gasMarkOff"), QStringLiteral("M63 P2")).toString().toStdString();
      postOpts.programEndCode = s.value(QStringLiteral("format/programEnd"), QStringLiteral("M2")).toString().toStdString();
      postOpts.decimals = s.value(QStringLiteral("format/decimals"), 3).toInt();
      postOpts.includeComments = s.value(QStringLiteral("format/comments"), true).toBool();
      postOpts.includeLineNumbers = s.value(QStringLiteral("format/lineNumbers"), false).toBool();
      postOpts.cuttingHeightMm = s.value(QStringLiteral("zheight/cutting"), 1.0).toDouble();
      postOpts.pierceHeightMm = s.value(QStringLiteral("zheight/pierce"), 5.0).toDouble();
      postOpts.safeHeightMm = s.value(QStringLiteral("zheight/safe"), 20.0).toDouble();
      if (!validatePostProcessorOptions(postOpts)) {
        postOpts = PostProcessorOptions{};
      }
    }
    PostProcessAuditReport audit;
    const auto compiled = compileG4Gcode(scope, curId, checkedIds, postOpts, &audit);
    if (compiled.isErr()) {
      emit exportComplete(false, compiled.error());
      return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
      emit exportComplete(false, "Cannot write file: " + path);
      return;
    }
    const QByteArray bytes = QByteArray::fromStdString(compiled.value());
    if (file.write(bytes) != bytes.size() || !file.commit()) {
      emit exportComplete(false, "Cannot commit file: " + path);
      return;
    }
    emit exportComplete(true, path);
    return;
  }

  if (layerPreviewBlocked_) {
    emit exportComplete(false, "Preview unavailable: layer process "
                               "adapter/capability is not verified");
    return;
  }
  if (doc_.gcode.isEmpty()) {
    emit exportComplete(false, "No G-code generated. Run Generate first.");
    return;
  }

  QFile file(path);
  if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    QTextStream out(&file);
    out << QString::fromStdString(doc_.gcode.content);
    emit exportComplete(true, path);
  } else {
    emit exportComplete(false, "Cannot write file: " + path);
  }
}

std::vector<CamTwoDContour> DocumentController::generateDrawTextGlyphContours(
    const TubeProfile &profile,
    double seamAngleDeg,
    const QString &fontFamily,
    const QString &text,
    double heightMm,
    const std::string &targetLayerId,
    bool rotate90,
    Vec2 placementChart) {
  std::vector<CamTwoDContour> out;
  const QString trimmed = text.trimmed();
  if (trimmed.isEmpty() || !std::isfinite(heightMm) || heightMm <= 0.5) return out;

  QFont font(fontFamily.isEmpty() ? QStringLiteral("Arial") : fontFamily);
  font.setPixelSize(200);
  QPainterPath rawPath;
  rawPath.addText(0.0, 0.0, font, trimmed);
  const QRectF bbox = rawPath.boundingRect();
  if (bbox.width() <= 1e-6 || bbox.height() <= 1e-6) return out;

  const double scale = heightMm / bbox.height();
  const double cx = bbox.center().x();
  const double cy = bbox.center().y();

  const CamProfile cp = camProfileFor(profile, seamAngleDeg);
  const auto perimRes = camProfilePerimeter(cp);
  const double perim = perimRes.isOk() ? perimRes.value() : std::max(10.0, profile.perimeter());
  const bool openProf = camIsOpenProfile(cp);
  const double axMax = std::max(5.0, axialEnvelopeMaxMm(cp));

  const double halfSpanX = 0.5 * (rotate90 ? bbox.height() : bbox.width()) * scale;
  const double safeX0 = std::clamp(placementChart.x,
                                   std::min(axMax * 0.5, halfSpanX + 0.5),
                                   std::max(axMax * 0.5, axMax - halfSpanX - 0.5));
  double safeS0 = placementChart.y;
  if (!openProf && perim > 0.0) {
    safeS0 = std::fmod(safeS0, perim);
    if (safeS0 < 0.0) safeS0 += perim;
  }

  const std::string useLayer = targetLayerId.empty() ? layerId(1) : targetLayerId;
  const bool isMark = (useLayer == layerId(8));
  const double chir = (camSurfaceExteriorChiralityAtS(cp, safeS0) < 0) ? -1.0 : 1.0;
  double sClampLo = 0.15;
  double sClampHi = std::max(0.20, perim - 0.15);
  if (openProf) {
    for (CamFace f : {CamFace::Left, CamFace::Right, CamFace::Top, CamFace::Bottom, CamFace::Web}) {
      const auto iv = camOpenFaceInterval(cp, f);
      if (iv && safeS0 >= iv->first - tol::roundTrip && safeS0 <= iv->second + tol::roundTrip) {
        if (cp.kind == CamProfileKind::TSteel || cp.kind == CamProfileKind::HBeam) {
          sClampLo = iv->first + 0.15;
          sClampHi = std::max(sClampLo + 0.05, iv->second - 0.15);
        }
        break;
      }
    }
  }
  const auto polygons = rawPath.toSubpathPolygons();

  for (const QPolygonF &poly : polygons) {
    if (poly.size() < 3) continue;
    std::vector<Vec2> pts;
    pts.reserve(static_cast<std::size_t>(poly.size()));
    for (const QPointF &qp : poly) {
      const double u = (qp.x() - cx) * scale;
      const double v = -(qp.y() - cy) * scale;
      const double dx = rotate90 ? -v : u;
      const double ds = (rotate90 ? u : v) * chir;
      Vec2 mapped{std::clamp(safeX0 + dx, 0.15, axMax - 0.15), safeS0 + ds};
      if (openProf) {
        mapped.y = std::clamp(mapped.y, sClampLo, sClampHi);
      }
      if (!pts.empty() && std::hypot(mapped.x - pts.back().x, mapped.y - pts.back().y) <= 0.04) {
        continue;
      }
      pts.push_back(mapped);
    }
    if (pts.size() >= 3 &&
        std::hypot(pts.back().x - pts.front().x, pts.back().y - pts.front().y) <= 0.04) {
      pts.pop_back();
    }
    if (pts.size() < 3) continue;

    // Rotate polygon so it starts at the midpoint of its longest edge (optimal lead-in / pierce site on narrow glyph stems)
    std::size_t bestEdge = 0;
    double bestEdgeLen = -1.0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
      const Vec2 &a = pts[i];
      const Vec2 &b = pts[(i + 1) % pts.size()];
      const double len = std::hypot(b.x - a.x, b.y - a.y);
      if (len > bestEdgeLen) {
        bestEdgeLen = len;
        bestEdge = i;
      }
    }
    if (bestEdgeLen > 0.2) {
      std::vector<Vec2> rotated;
      rotated.reserve(pts.size() + 1);
      const Vec2 &ea = pts[bestEdge];
      const Vec2 &eb = pts[(bestEdge + 1) % pts.size()];
      rotated.push_back({0.5 * (ea.x + eb.x), 0.5 * (ea.y + eb.y)});
      for (std::size_t k = 1; k <= pts.size(); ++k) {
        rotated.push_back(pts[(bestEdge + k) % pts.size()]);
      }
      pts = std::move(rotated);
    }

    CamTwoDContour contour;
    contour.layerId = useLayer;
    contour.isMark = isMark;
    contour.closed = true;
    for (std::size_t i = 0; i < pts.size(); ++i) {
      const Vec2 &a = pts[i];
      const Vec2 &b = pts[(i + 1) % pts.size()];
      if (std::hypot(b.x - a.x, b.y - a.y) <= tol::coincident * 2.0) continue;
      CamTwoDPrimitive pr;
      pr.isArc = false;
      pr.start = a;
      pr.end = b;
      contour.primitives.push_back(pr);
    }
    if (contour.primitives.size() >= 3) {
      // Ensure exact loop closure
      contour.primitives.back().end = contour.primitives.front().start;
      out.push_back(std::move(contour));
    }
  }
  return out;
}

namespace {
void syncCraftAfterTopologyEdit(LibraryPart &src, LayerPart &binding) {
  std::set<std::string> validCutIds;
  for (const auto &b : binding.contours) {
    if (b.kind != ContourKind::Mark) validCutIds.insert(b.localId);
  }
  std::erase_if(src.craft.contours, [&](const auto &kv) {
    return !validCutIds.contains(kv.first);
  });
  for (auto &[cid, intent] : src.craft.contours) {
    if (intent.bridge) {
      std::erase_if(intent.bridge->links, [&](const BridgeLinkSpec &lnk) {
        return !validCutIds.contains(lnk.partnerLocalId);
      });
      if (intent.bridge->links.empty()) intent.bridge.reset();
    }
    if (intent.flycut) {
      const std::string gid = intent.flycut->groupId;
      int aliveInGroup = 0;
      for (const auto &[otherId, otherIntent] : src.craft.contours) {
        if (otherIntent.flycut && otherIntent.flycut->groupId == gid) ++aliveInGroup;
      }
      if (aliveInGroup < 2) intent.flycut.reset();
    }
  }
  std::erase_if(src.craft.contours, [](const auto &kv) {
    return !hasAnyCraftIntent(kv.second);
  });
  src.craft.epoch = binding.epoch;
}
} // namespace

bool DocumentController::applyPartCorrectionToCurrentPart(
    PartCorrectionStep step,
    QString *error,
    bool *outNoOp) {
  if (outNoOp) *outNoOp = false;
  const auto fail = [&](const QString &msg) {
    if (error) *error = msg;
    return false;
  };
  if (generating_ || playbackBusy_ || jobWriteBusy_) {
    return fail(QStringLiteral("Workspace is busy - wait until stopped"));
  }
  storeActiveSource();
  const auto context = capturePartCorrectionContext();
  if (context.partId.empty() || context.resultContext) {
    return fail(QStringLiteral("Part correction requires an available source Part context"));
  }

  auto candidate = doc_;
  auto srcIt = std::find_if(candidate.library.begin(), candidate.library.end(),
      [&](const auto &p) { return p.id == context.partId; });
  auto partIt = std::find_if(candidate.layerProject.parts.begin(), candidate.layerProject.parts.end(),
      [&](const auto &p) { return p.id == context.partId; });
  if (srcIt == candidate.library.end() || partIt == candidate.layerProject.parts.end()) {
    return fail(QStringLiteral("Source Part is not available"));
  }

  try {
    const auto res = applyPartCorrectionStep(*srcIt, *partIt, step, &candidate.systemConfig);
    if (!res.success) {
      return fail(QString::fromStdString(res.diagnostic));
    }
    if (!res.changed) {
      if (outNoOp) *outNoOp = true;
      return true;
    }

    srcIt->geometry.partCorrections.push_back(std::move(step));
    ++srcIt->geometryRevision;
    ++partIt->epoch;
    partIt->sectionKey = stockSectionKey(srcIt->profile, candidate.systemConfig.partThicknessDifferentiation);
    syncCraftAfterTopologyEdit(*srcIt, *partIt);
    qualifySourceCurves(
        *srcIt, *partIt,
        srcIt->acceptedAsset ? std::optional<std::string>{io::sha256Hex(srcIt->acceptedAsset->bytes)} : std::nullopt);

    candidate.profile = srcIt->profile;
    candidate.importedGeom = srcIt->geometry;
    candidate.features = srcIt->features;
    candidate.seamAngle = srcIt->seamAngle;

    if (!commitPartCorrection(context, std::move(candidate), {context.partId}, error)) {
      return false;
    }
    // Prune any stale selected feature IDs that no longer exist
    std::vector<int> keepSelected;
    for (int fid : selection_.selectedIds()) {
      if (doc_.features.findById(fid)) keepSelected.push_back(fid);
    }
    selection_.clear();
    if (!keepSelected.empty()) selection_.selectAll(keepSelected);
    emit selectionChanged();
    return true;
  } catch (const std::exception &ex) {
    return fail(QString::fromUtf8(ex.what()));
  }
}

bool DocumentController::applyAutoAntiCollisionScope(
    const ContourVectorProfile &params,
    bool allSectionGroups,
    QString *error,
    QStringList *failedPartNames) {
  if (failedPartNames) failedPartNames->clear();
  const auto fail = [&](const QString &msg) {
    if (error) *error = msg;
    return false;
  };
  if (generating_ || playbackBusy_ || jobWriteBusy_) {
    return fail(QStringLiteral("Workspace is busy - wait until stopped"));
  }
  storeActiveSource();
  const auto context = capturePartCorrectionContext();
  if (context.partId.empty() || context.resultContext) {
    return fail(QStringLiteral("Auto anti-collision requires an active source Part context"));
  }

  const auto activePartIt = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
      [&](const auto &p) { return p.id == context.partId; });
  if (activePartIt == doc_.layerProject.parts.end()) {
    return fail(QStringLiteral("Source Part is not available"));
  }
  const std::string targetSectionKey = activePartIt->sectionKey;

  auto candidate = doc_;
  std::set<std::string> affectedParts;
  QStringList failures;

  for (std::size_t i = 0; i < candidate.library.size(); ++i) {
    auto &src = candidate.library[i];
    if (src.geometry.nestIsolatedClone) continue;
    auto pIt = std::find_if(candidate.layerProject.parts.begin(), candidate.layerProject.parts.end(),
        [&](const auto &p) { return p.id == src.id; });
    if (pIt == candidate.layerProject.parts.end()) continue;
    if (!allSectionGroups && pIt->sectionKey != targetSectionKey && src.id != context.partId) {
      continue;
    }

    const CuttingHeadPreset activeHead = resolveActiveCuttingHeadPreset(candidate.systemConfig);
    const std::string chosenHeadName = params.headName.empty() ? activeHead.name : params.headName;
    const CuttingHeadPreset headToUse = findCuttingHeadPresetByName(candidate.systemConfig, chosenHeadName)
                                            .value_or(activeHead);
    PartCorrectionStep step;
    step.kind = PartCorrectionOpKind::AutoAntiCollision;
    step.vectorProfile = src.geometry.contourVectors.value_or(
        buildDefaultContourVectorProfile(src.profile, headToUse.name, params.followHeightMm,
                                         params.allowanceMm, params.deviationDistanceMm));
    step.vectorProfile.headName = headToUse.name;
    step.vectorProfile.followHeightMm = params.followHeightMm;
    step.vectorProfile.allowanceMm = params.allowanceMm;
    step.vectorProfile.deviationDistanceMm = params.deviationDistanceMm;

    std::string failReason;
    if (!solveAutoAntiCollision4Axis(src.profile, step.vectorProfile, &failReason, &headToUse)) {
      failures.push_back(QString::fromStdString(src.name.empty() ? src.id : src.name));
      continue;
    }
    const auto res = applyPartCorrectionStep(src, *pIt, step, &candidate.systemConfig);
    if (!res.success) {
      failures.push_back(QString::fromStdString(src.name.empty() ? src.id : src.name));
      continue;
    }
    if (res.changed) {
      src.geometry.partCorrections.push_back(std::move(step));
      ++src.geometryRevision;
      ++pIt->epoch;
      syncCraftAfterTopologyEdit(src, *pIt);
      qualifySourceCurves(
          src, *pIt,
          src.acceptedAsset ? std::optional<std::string>{io::sha256Hex(src.acceptedAsset->bytes)} : std::nullopt);
      affectedParts.insert(src.id);
    }
  }

  if (!failures.isEmpty()) {
    if (failedPartNames) *failedPartNames = failures;
    return fail(QStringLiteral("There are parts that have failed to be modified, please confirm!"));
  }

  if (affectedParts.empty()) {
    return true;
  }

  const auto activeCand = std::find_if(candidate.library.begin(), candidate.library.end(),
      [&](const auto &p) { return p.id == context.partId; });
  if (activeCand != candidate.library.end()) {
    candidate.profile = activeCand->profile;
    candidate.importedGeom = activeCand->geometry;
    candidate.features = activeCand->features;
    candidate.seamAngle = activeCand->seamAngle;
  }

  return commitPartCorrection(context, std::move(candidate), affectedParts, error);
}

bool DocumentController::applySplitLongHoleScopes(
    const SplitLongHoleScopeRequest &req,
    QString *error,
    bool *outNoOp) {
  if (outNoOp) *outNoOp = false;
  const auto fail = [&](const QString &msg) {
    if (error) *error = msg;
    return false;
  };
  if (generating_ || playbackBusy_ || jobWriteBusy_) {
    return fail(QStringLiteral("Workspace is busy - wait until stopped"));
  }
  if (!req.applyCurrentDisplayed && !req.applyPartList && !req.applyNestList) {
    if (outNoOp) *outNoOp = true;
    return true;
  }

  storeActiveSource();
  const auto beforeSnap = captureSnapshot();
  const auto beforeWorkspace = layerWorkspace_;
  auto candidate = doc_;

  const double segLen = std::max(0.01, req.segmentLengthMm);
  const double tolMm = std::max(0.01, req.toleranceMm);

  // 1. Collect deduplicated Part targets: partId -> (allHoles, explicitLocalIds)
  struct ScopeTarget {
    bool allHoles = false;
    std::set<std::string> localIds;
  };
  std::map<std::string, ScopeTarget> partTargets;
  // 2. Collect deduplicated Nest placement targets: (resultId, placementId) -> ScopeTarget
  std::map<std::pair<std::string, std::string>, ScopeTarget> nestTargets;

  if (req.applyCurrentDisplayed) {
    if (!layerWorkspace_.resultContext) {
      if (!layerWorkspace_.partId.empty()) {
        auto &tgt = partTargets[layerWorkspace_.partId];
        if (req.currentAll) {
          tgt.allHoles = true;
        } else {
          for (int fid : selectedFeatureIds()) tgt.localIds.insert(std::to_string(fid));
        }
      }
    } else if (!layerWorkspace_.resultId.empty()) {
      const auto rIt = std::find_if(candidate.layerProject.results.begin(), candidate.layerProject.results.end(),
          [&](const auto &r) { return r.id == layerWorkspace_.resultId; });
      if (rIt != candidate.layerProject.results.end()) {
        if (req.currentAll) {
          for (const auto &pl : rIt->placementItems) {
            nestTargets[{rIt->id, pl.id}].allHoles = true;
          }
        } else {
          for (const auto &fullKey : req.selectedResultContourKeys) {
            const auto slash = fullKey.rfind('/');
            if (slash == std::string::npos) continue;
            const std::string plId = fullKey.substr(0, slash);
            const std::string locId = fullKey.substr(slash + 1);
            nestTargets[{rIt->id, plId}].localIds.insert(locId);
          }
        }
      }
    }
  }

  if (req.applyPartList) {
    const std::set<std::string> checkedParts(req.checkedPartIds.begin(), req.checkedPartIds.end());
    for (const auto &src : candidate.library) {
      if (src.geometry.nestIsolatedClone) continue;
      if (!req.partListAll && !checkedParts.contains(src.id)) continue;
      partTargets[src.id].allHoles = true;
    }
  }

  if (req.applyNestList) {
    const std::set<std::string> checkedNests(req.checkedResultIds.begin(), req.checkedResultIds.end());
    for (const auto &r : candidate.layerProject.results) {
      if (!req.nestListAll && !checkedNests.contains(r.id)) continue;
      for (const auto &pl : r.placementItems) {
        nestTargets[{r.id, pl.id}].allHoles = true;
      }
    }
  }

  const auto allocCloneId = [&](const std::string &baseId) {
    for (;;) {
      const std::string cid = baseId + "-nestsplit-" + std::to_string(candidate.nextStableId++);
      if (std::none_of(candidate.library.begin(), candidate.library.end(),
                       [&](const auto &p) { return p.id == cid; })) {
        return cid;
      }
    }
  };

  bool anyMutated = false;

  try {
    // 3. Before mutating library parts in partTargets, isolate ALL existing Nest placements
    //    that reference those library parts onto an unsplit clone first so untargeted Nests
    //    (and partial-vs-all overlap Nests) start from exact pre-split source geometry!
    for (const auto &[pid, ptgt] : partTargets) {
      if (!ptgt.allHoles && ptgt.localIds.empty()) continue;
      const auto srcIt = std::find_if(candidate.library.begin(), candidate.library.end(),
          [&](const auto &p) { return p.id == pid; });
      const auto bindIt = std::find_if(candidate.layerProject.parts.begin(), candidate.layerProject.parts.end(),
          [&](const auto &p) { return p.id == pid; });
      if (srcIt == candidate.library.end() || bindIt == candidate.layerProject.parts.end()) continue;

      // Test on a dry-run copy whether pid actually splits
      LibraryPart probeSrc = *srcIt;
      LayerPart probeBind = *bindIt;
      PartCorrectionStep probeStep;
      probeStep.kind = PartCorrectionOpKind::SplitLongHole;
      probeStep.applyAll = ptgt.allHoles;
      probeStep.targetLocalIds.assign(ptgt.localIds.begin(), ptgt.localIds.end());
      probeStep.equalParts = req.equalParts;
      probeStep.segmentLengthMm = segLen;
      probeStep.toleranceMm = tolMm;
      const auto probeRes = applyPartCorrectionStep(probeSrc, probeBind, probeStep);
      if (!probeRes.success || !probeRes.changed) continue;

      // Isolate all existing placements in fresh results that currently reference pid.
      // Already-stale results retain their original partId/resultInputs and simply
      // record PartCorrectionChanged instead of replacing partId without a fresh stamp.
      std::string unsplitCloneId;
      int unsplitClonePlacements = 0;
      for (auto &res : candidate.layerProject.results) {
        if (!res.stale.empty()) {
          if (std::find(res.partIds.begin(), res.partIds.end(), pid) != res.partIds.end()) {
            res.stale.insert("PartCorrectionChanged");
          }
          continue;
        }
        bool resTouched = false;
        for (auto &pl : res.placementItems) {
          if (pl.partId != pid) continue;
          if (unsplitCloneId.empty()) {
            unsplitCloneId = allocCloneId(pid);
          }
          pl.partId = unsplitCloneId;
          unsplitClonePlacements += (res.stock ? res.stock->repeats : 1);
          resTouched = true;
        }
        if (resTouched) {
          res.partIds.clear();
          for (const auto &pl : res.placementItems) res.partIds.push_back(pl.partId);
          if (res.sectionPartId == pid) res.sectionPartId = unsplitCloneId;
          for (auto &mg : res.mergeGroups) {
            for (auto &st : mg.sourceStamps) {
              if (st.partId == pid) st.partId = unsplitCloneId;
            }
            for (auto &ic : mg.internalCutoffs) {
              if (ic.contour.partId == pid) ic.contour.partId = unsplitCloneId;
            }
          }
        }
      }
      if (!unsplitCloneId.empty()) {
        LibraryPart cloneSrc = *srcIt;
        LayerPart cloneBind = *bindIt;
        cloneSrc.id = unsplitCloneId;
        cloneBind.id = unsplitCloneId;
        cloneSrc.demand = std::max(1, unsplitClonePlacements);
        cloneSrc.geometry.nestIsolatedClone = true;
        cloneSrc.geometry.originPartId = srcIt->geometry.originPartId.empty() ? pid : srcIt->geometry.originPartId;
        cloneSrc.craft.epoch = cloneBind.epoch;
        qualifySourceCurves(
            cloneSrc, cloneBind,
            cloneSrc.acceptedAsset ? std::optional<std::string>{io::sha256Hex(cloneSrc.acceptedAsset->bytes)} : std::nullopt);
        candidate.library.push_back(std::move(cloneSrc));
        candidate.layerProject.parts.push_back(std::move(cloneBind));
        for (const auto &res : candidate.layerProject.results) {
          if (std::find(res.partIds.begin(), res.partIds.end(), unsplitCloneId) != res.partIds.end() &&
              res.stale.empty()) {
            captureResultInputs(candidate, res.id);
          }
        }
      }

      // Now mutate the library part itself!
      const auto realSrcIt = std::find_if(candidate.library.begin(), candidate.library.end(),
          [&](const auto &p) { return p.id == pid; });
      const auto realBindIt = std::find_if(candidate.layerProject.parts.begin(), candidate.layerProject.parts.end(),
          [&](const auto &p) { return p.id == pid; });
      const auto applyRes = applyPartCorrectionStep(*realSrcIt, *realBindIt, probeStep);
      if (applyRes.success && applyRes.changed) {
        realSrcIt->geometry.partCorrections.push_back(probeStep);
        ++realSrcIt->geometryRevision;
        ++realBindIt->epoch;
        syncCraftAfterTopologyEdit(*realSrcIt, *realBindIt);
        qualifySourceCurves(
            *realSrcIt, *realBindIt,
            realSrcIt->acceptedAsset ? std::optional<std::string>{io::sha256Hex(realSrcIt->acceptedAsset->bytes)} : std::nullopt);
        candidate.camCache.erase(pid);
        anyMutated = true;
      }
    }

    // 4. Process Nest placement targets (isolated from library source & un-targeted placements/nests; preserves Lock!)
    for (auto &res : candidate.layerProject.results) {
      bool resultMutated = false;
      std::set<std::string> mutatedPlacementIds;
      for (auto &pl : res.placementItems) {
        const auto ntIt = nestTargets.find({res.id, pl.id});
        if (ntIt == nestTargets.end()) continue;
        const auto &nt = ntIt->second;
        if (!nt.allHoles && nt.localIds.empty()) continue;

        const auto origSrcIt = std::find_if(candidate.library.begin(), candidate.library.end(),
            [&](const auto &p) { return p.id == pl.partId; });
        const auto origBindIt = std::find_if(candidate.layerProject.parts.begin(), candidate.layerProject.parts.end(),
            [&](const auto &p) { return p.id == pl.partId; });
        if (origSrcIt == candidate.library.end() || origBindIt == candidate.layerProject.parts.end()) continue;

        LibraryPart splitSrc = *origSrcIt;
        LayerPart splitBind = *origBindIt;
        const std::vector<LayerBinding> beforeContours = splitBind.contours;

        PartCorrectionStep nStep;
        nStep.kind = PartCorrectionOpKind::SplitLongHole;
        nStep.applyAll = nt.allHoles;
        nStep.targetLocalIds.assign(nt.localIds.begin(), nt.localIds.end());
        nStep.equalParts = req.equalParts;
        nStep.segmentLengthMm = segLen;
        nStep.toleranceMm = tolMm;
        const auto nRes = applyPartCorrectionStep(splitSrc, splitBind, nStep);
        if (!nRes.success || !nRes.changed) {
          continue;
        }

        const std::string originId = origSrcIt->geometry.originPartId.empty()
            ? origSrcIt->id
            : origSrcIt->geometry.originPartId;
        const std::string cloneId = allocCloneId(originId);
        splitSrc.id = cloneId;
        splitBind.id = cloneId;
        splitSrc.demand = std::max(1, res.stock ? res.stock->repeats : 1);
        splitSrc.geometry.nestIsolatedClone = true;
        splitSrc.geometry.originPartId = originId;
        splitSrc.geometry.partCorrections.push_back(nStep);
        ++splitSrc.geometryRevision;
        ++splitBind.epoch;
        syncCraftAfterTopologyEdit(splitSrc, splitBind);
        qualifySourceCurves(
            splitSrc, splitBind,
            splitSrc.acceptedAsset ? std::optional<std::string>{io::sha256Hex(splitSrc.acceptedAsset->bytes)} : std::nullopt);

        // Map each original localId -> extra split bay localIds inserted immediately after it in splitBind.contours
        std::set<std::string> oldContourSet;
        for (const auto &bc : beforeContours) oldContourSet.insert(bc.localId);
        std::map<std::string, std::vector<std::string>> extrasAfterParent;
        std::vector<std::string> orphanExtras;
        std::string currentParentId;
        for (const auto &ac : splitBind.contours) {
          if (oldContourSet.contains(ac.localId)) {
            currentParentId = ac.localId;
          } else if (!currentParentId.empty()) {
            extrasAfterParent[currentParentId].push_back(ac.localId);
          } else {
            orphanExtras.push_back(ac.localId);
          }
        }

        const std::set<std::string> placedBeforeSet(pl.contourIds.begin(), pl.contourIds.end());
        std::vector<std::string> newPlacementContours;
        for (const auto &ac : splitBind.contours) {
          if (oldContourSet.contains(ac.localId)) {
            if (placedBeforeSet.contains(ac.localId)) newPlacementContours.push_back(ac.localId);
          } else {
            newPlacementContours.push_back(ac.localId);
          }
        }

        const std::string prefix = pl.id + "/";
        std::vector<std::string> newOrder;
        std::set<std::string> splicedParents;
        for (const auto &ordKey : res.order) {
          if (ordKey.rfind(prefix, 0) == 0) {
            const std::string lid = ordKey.substr(prefix.size());
            newOrder.push_back(ordKey);
            if (const auto exIt = extrasAfterParent.find(lid); exIt != extrasAfterParent.end()) {
              for (const auto &eid : exIt->second) newOrder.push_back(prefix + eid);
              splicedParents.insert(lid);
            }
          } else {
            newOrder.push_back(ordKey);
          }
        }
        for (const auto &[parId, exVec] : extrasAfterParent) {
          if (!splicedParents.contains(parId)) {
            for (const auto &eid : exVec) newOrder.push_back(prefix + eid);
          }
        }
        for (const auto &eid : orphanExtras) newOrder.push_back(prefix + eid);

        pl.partId = cloneId;
        pl.contourIds = std::move(newPlacementContours);
        res.order = std::move(newOrder);
        mutatedPlacementIds.insert(pl.id);

        candidate.library.push_back(std::move(splitSrc));
        candidate.layerProject.parts.push_back(std::move(splitBind));
        resultMutated = true;
        anyMutated = true;
      }

      if (resultMutated) {
        if (!mutatedPlacementIds.empty() && !res.mergeGroups.empty()) {
          res.mergeGroups.erase(
              std::remove_if(res.mergeGroups.begin(), res.mergeGroups.end(),
                             [&](const ResultMergeGroup &mg) {
                               return std::any_of(mg.placementIds.begin(), mg.placementIds.end(),
                                                  [&](const std::string &pid) { return mutatedPlacementIds.contains(pid); });
                             }),
              res.mergeGroups.end());
        }
        res.partIds.clear();
        for (const auto &pl : res.placementItems) res.partIds.push_back(pl.partId);
        if (!res.partIds.empty() &&
            std::find(res.partIds.begin(), res.partIds.end(), res.sectionPartId) == res.partIds.end()) {
          res.sectionPartId = res.partIds.front();
        }
        res.stale.clear();
        captureResultInputs(candidate, res.id);
      }
    }

    // 5. Garbage-collect any nestIsolatedClone no longer referenced by any result placement
    {
      std::set<std::string> referencedPartIds;
      for (const auto &res : candidate.layerProject.results) {
        for (const auto &pl : res.placementItems) referencedPartIds.insert(pl.partId);
      }
      std::set<std::string> deadClones;
      for (const auto &src : candidate.library) {
        if (src.geometry.nestIsolatedClone && !referencedPartIds.contains(src.id)) {
          deadClones.insert(src.id);
        }
      }
      if (!deadClones.empty()) {
        candidate.library.erase(
            std::remove_if(candidate.library.begin(), candidate.library.end(),
                           [&](const auto &p) { return deadClones.contains(p.id); }),
            candidate.library.end());
        candidate.layerProject.parts.erase(
            std::remove_if(candidate.layerProject.parts.begin(), candidate.layerProject.parts.end(),
                           [&](const auto &p) { return deadClones.contains(p.id); }),
            candidate.layerProject.parts.end());
      }
    }

    if (!anyMutated) {
      if (outNoOp) *outNoOp = true;
      return true;
    }

    // Validate complete portable project before committing
    (void)capturePortableProject(candidate);

    ++candidate.layerProject.contentRevision;
    candidate.pipelineState.invalidateFrom(PipelineStage::Toolpath);
    if (!layerWorkspace_.resultContext && !layerWorkspace_.partId.empty()) {
      const auto actIt = std::find_if(candidate.library.begin(), candidate.library.end(),
          [&](const auto &p) { return p.id == layerWorkspace_.partId; });
      if (actIt != candidate.library.end()) {
        candidate.profile = actIt->profile;
        candidate.importedGeom = actIt->geometry;
        candidate.features = actIt->features;
        candidate.seamAngle = actIt->seamAngle;
      }
    }

    doc_ = std::move(candidate);
    cancelCamGeneration();

    pushUndoSnapshot(beforeSnap, beforeWorkspace, true);

    if (!layerWorkspace_.resultContext && !layerWorkspace_.partId.empty()) {
      compileCamPaths(layerWorkspace_.partId);
    }
    selection_.clear();
    refreshPreviewGate();
    setDirty(true);
    emit selectionChanged();
    emit libraryChanged();
    emit featuresChanged();
    emit layersChanged();
    emit documentChanged();
    emit camPresentationChanged();
    return true;
  } catch (const std::exception &ex) {
    return fail(QString::fromUtf8(ex.what()));
  }
}

} // namespace ltc
