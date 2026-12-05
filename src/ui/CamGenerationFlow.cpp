#include "DocumentController.h"
#include "PortableProjectCapture.h"
#include <pipeline/SourceGeometry.h>
#include <algorithm>
#include <limits>

namespace ltc {
namespace {
CamGenerationRequest snapshot(const TubeDocument &doc,const std::string &id) {
    const auto source=std::find_if(doc.library.begin(),doc.library.end(),[&](const auto &s){return s.id==id;});
    const auto binding=std::find_if(doc.layerProject.parts.begin(),doc.layerProject.parts.end(),[&](const auto &p){return p.id==id;});
    if(source==doc.library.end()||binding==doc.layerProject.parts.end())throw LayerError("CAM source unavailable");
    // The portable capture shares the authoring conversion and validation. It
    // does not serialize, reconstruct CAD or include runtime caches in output.
    const auto authoring=capturePortableProject(doc).project;
    CamGenerationRequest r;r.token={doc.layerProject.generation,doc.layerProject.contentRevision};
    r.part=*std::find_if(authoring.parts.begin(),authoring.parts.end(),[&](const auto &p){return p.id==id;});
    r.layers=authoring.layers;r.layerRevision=doc.layerProcessRevision;
    auto curves=sourceCurveSnapshot(*source,*binding);
    if(curves.isErr())throw LayerError(curves.error().path+": "+curves.error().message);
    r.curves=curves.takeValue();
    const auto cached=doc.camCache.find(id);if(cached!=doc.camCache.end())r.cached=cached->second;
    return r;
}
}
CamGenerationRequest DocumentController::snapshotCam(const std::string &id) const {
    auto view=doc_;
    const auto source=std::find_if(view.library.begin(),view.library.end(),[&](const auto &s){return s.id==layerWorkspace_.partId;});
    if(source!=view.library.end()) {
        source->profile=doc_.profile;source->features=doc_.features;
        source->geometry=doc_.importedGeom;source->seamAngle=doc_.seamAngle;
    }
    return snapshot(view,id);
}
CamGenerationRequest DocumentController::beginCamGeneration(const std::string &id) {
    if(generating_||playbackBusy_)throw LayerError("Workspace is busy - wait until stopped");
    if(camOperationId_==std::numeric_limits<std::uint64_t>::max())throw LayerError("CAM operation ID exhausted");
    auto request=snapshotCam(id);request.operationId=++camOperationId_;
    pendingCam_=request;return request;
}
bool DocumentController::completeCamGeneration(const CamGenerationCandidate &candidate) {
    if(!pendingCam_||candidate.operationId!=camOperationId_||candidate.operationId!=pendingCam_->operationId||candidate.token!=pendingCam_->token||
       !candidate.cache||!matchesCamInputs(*candidate.cache,*pendingCam_))return false;
    try {
        const auto current=snapshotCam(pendingCam_->part.id);
        if(current.token!=candidate.token||!matchesCamInputs(*candidate.cache,current))return false;
        doc_.camCache[candidate.cache->part.id]=candidate.cache;
        pendingCam_.reset();
        emit camPresentationChanged();
        return true;
    } catch(const std::exception &) {return false;}
}
void DocumentController::cancelCamGeneration() {pendingCam_.reset();}
std::shared_ptr<const CamSourcePaths> DocumentController::camPaths(const std::string &id) const {
    const auto found=doc_.camCache.find(id);if(found==doc_.camCache.end()||!found->second)return {};
    try {if(matchesCamInputs(*found->second,snapshotCam(id)))return found->second->crafted;}
    catch(const std::exception &) {}return {};
}
CamPathPresentation DocumentController::camPathPresentation() const {
    CamPathPresentation out;
    const auto id = layerWorkspace_.partId;
    if (id.empty()) { out.unavailableReason = "No current source part"; return out; }
    if (layerWorkspace_.resultContext) {
        out.unavailableReason = "Result context owns the viewport";
        return out;
    }
    const auto found = doc_.camCache.find(id);
    if (found == doc_.camCache.end() || !found->second) {
        out.unavailableReason = "CAM scene unavailable until Apply succeeds";
        return out;
    }
    try {
        const auto request = snapshotCam(id);
        const auto &cache = *found->second;
        if (!cache.raw || !cache.crafted || !matchesCamInputs(cache, request)) {
            out.unavailableReason = "CAM scene is stale for the current source or layer context";
            return out;
        }
        constexpr std::size_t kPresentationSampleBudget = 1000000;
        out.cache = found->second;
        if (presentationCache_.lock() == out.cache && presentationScene_ &&
            presentationProcessLabels_ == doc_.processLabels &&
            presentationLayers_ == request.layers) {
            out.scene = presentationScene_;
            return out;
        }
        auto scene = buildCamPathScene(request.part, request.layers,
                                             *cache.raw, *cache.crafted,
                                             kPresentationSampleBudget,
                                             &doc_.processLabels);
        if (scene.isErr()) {
            out.unavailableReason = QString::fromStdString(scene.error().path + ": " + scene.error().message);
            return out;
        }
        out.scene = std::make_shared<const CamPathScene>(scene.takeValue());
        presentationCache_ = out.cache;
        presentationScene_ = out.scene;
        presentationProcessLabels_ = doc_.processLabels;
        presentationLayers_ = request.layers;
    } catch (const std::exception &error) {
        out.unavailableReason = QString::fromUtf8(error.what());
    }
    return out;
}
bool DocumentController::compileCamPaths(const std::string &id,QString *error) {
    try {
        if(camPaths(id))return true;
        auto result=generateCam(beginCamGeneration(id));
        if(result.isErr())throw LayerError(result.error().path+": "+result.error().message);
        if(!completeCamGeneration(result.value()))throw LayerError("CAM context changed - retry");
        return true;
    } catch(const std::exception &e) {cancelCamGeneration();if(error)*error=QString::fromUtf8(e.what());return false;}
}
void DocumentController::requestCamGeneration(const std::string &id) {
    auto request=beginCamGeneration(id);
    QMetaObject::invokeMethod(worker_,[worker=worker_,request=std::move(request)]() mutable {
        worker->runCam(std::move(request));
    },Qt::QueuedConnection);
}
LayerImpact DocumentController::commitCraft(const CraftDraft &draft) {
    const auto w=layerWorkspace();
    const auto before=captureSnapshot();
    const auto beforeWorkspace=w;
    auto proposed=doc_;
    auto source=std::find_if(proposed.library.begin(),proposed.library.end(),[&](const auto &s){return s.id==w.partId;});
    if(source==proposed.library.end())throw LayerError("Source part unavailable");
    source->profile=doc_.profile;source->features=doc_.features;
    source->geometry=doc_.importedGeom;source->seamAngle=doc_.seamAngle;
    const auto impact=applyCraft(proposed.layerProject,w,source->craft,draft,craftContours());
    if(!impact.changed) {
        QString error;if(!compileCamPaths(w.partId,&error))throw LayerError(error.toStdString());
        return impact;
    }
    auto request=snapshot(proposed,w.partId);
    const DocumentToken original{doc_.layerProject.generation,doc_.layerProject.contentRevision};
    if(camOperationId_==std::numeric_limits<std::uint64_t>::max())throw LayerError("CAM operation ID exhausted");
    request.operationId=++camOperationId_;
    auto result=generateCam(request);
    if(result.isErr())throw LayerError(result.error().path+": "+result.error().message);
    if(original!=DocumentToken{doc_.layerProject.generation,doc_.layerProject.contentRevision}||layerToken(doc_.layerProject,layerWorkspace())!=draft.token)
        throw LayerError("Context changed - reopen Craft");
    proposed.camCache[w.partId]=result.value().cache;
    if(!undoHistory_.empty()&&(undoHistory_.back().expectedGeneration!=before.document.layerProject.generation||
        undoHistory_.back().expectedRevision!=before.document.layerProject.contentRevision))undoHistory_.clear();
    doc_=std::move(proposed);cancelCamGeneration();
    undoHistory_.push_back({std::move(before),beforeWorkspace,doc_.layerProject.generation,doc_.layerProject.contentRevision,true});
    redoHistory_.clear();
    finishLayerCommit(impact);
    emit camPresentationChanged();
    return impact;
}
} // namespace ltc
