#include <ui/DocumentController.h>
#include <pipeline/CamGeneration.h>
#include <io/QtAtomicFileStore.h>
#include <QApplication>
#include <QElapsedTimer>
#include <QTemporaryDir>
#include <QThread>
#include <gtest/gtest.h>
#include <algorithm>
#include <core/cam_job_assembly.h>
#include <core/cam_job_consumer.h>
using namespace ltc;
TEST(CamGeneration, Wave2BResultHistoryIsAtomicAndNoOpPreservesRedo) {
    DocumentController c;QString e;
    ASSERT_TRUE(c.createCircle(50,100,2,&e));const auto id=c.layerWorkspace().partId;
    ASSERT_TRUE(c.setPartDemand(id,3));
    ASSERT_TRUE(c.autoNest(NestScope::All,{},500,2,0,&e))<<e.toStdString();
    const auto nested=c.layerProject().results;
    const auto nestedRevision=c.layerProject().contentRevision;
    ASSERT_TRUE(c.autoNest(NestScope::All,{},500,2,0,&e));
    EXPECT_EQ(c.layerProject().contentRevision,nestedRevision);
    ASSERT_TRUE(c.undo(&e))<<e.toStdString();EXPECT_TRUE(c.layerProject().results.empty());
    ASSERT_TRUE(c.redo(&e))<<e.toStdString();EXPECT_EQ(c.layerProject().results,nested);
    const auto rid=nested[0].id;auto order=nested[0].order;std::reverse(order.begin(),order.end());
    ASSERT_TRUE(c.sortResult(rid,order,&e));ASSERT_TRUE(c.undo(&e));
    const auto revision=c.layerProject().contentRevision;
    ASSERT_TRUE(c.sortResult(rid,nested[0].order,&e));
    EXPECT_EQ(c.layerProject().contentRevision,revision);EXPECT_TRUE(c.canRedo());
    ASSERT_TRUE(c.redo(&e));EXPECT_EQ(c.layerProject().results[0].order,order);
}
TEST(CamGeneration, Wave2BGeometricSortAndStaticReorderShareAtomicHistory) {
    DocumentController c;QString e;ASSERT_TRUE(c.createCircle(50,100,2,&e));
    const auto id=c.layerWorkspace().partId;ASSERT_TRUE(c.setPartDemand(id,2));
    ASSERT_TRUE(c.autoNest(NestScope::All,{},500,2,0,&e));
    const auto rid=c.layerProject().results[0].id;auto reverse=c.layerProject().results[0].order;std::reverse(reverse.begin(),reverse.end());
    ASSERT_TRUE(c.sortResult(rid,reverse,&e));
    ASSERT_TRUE(c.sortResultAlongY(rid,&e))<<e.toStdString();const auto sorted=c.layerProject().results[0].order;EXPECT_NE(sorted,reverse);
    ASSERT_TRUE(c.undo(&e));EXPECT_EQ(c.layerProject().results[0].order,reverse);
    ASSERT_TRUE(c.redo(&e));EXPECT_EQ(c.layerProject().results[0].order,sorted);
    const auto revision=c.layerProject().contentRevision;
    EXPECT_FALSE(c.sortResultByFace(rid,0,&e));EXPECT_EQ(c.layerProject().contentRevision,revision);
    ASSERT_TRUE(c.stepResultOrder(rid,"",StaticOrderStep::MoveLast,&e));EXPECT_EQ(c.layerProject().contentRevision,revision);
    ASSERT_TRUE(c.stepResultOrder(rid,sorted.back(),StaticOrderStep::MoveFirst,&e));
    EXPECT_EQ(c.layerProject().results[0].order.front(),sorted.back());
    ASSERT_TRUE(c.undo(&e));EXPECT_EQ(c.layerProject().results[0].order,sorted);
}
TEST(CamGeneration, Wave2BMultiStockAndMiterProducerReachVerticalG4) {
    DocumentController c;QString e;PartDrawSpec s;s.profile.type=ProfileType::Square;s.profile.width=s.profile.height=50;s.profile.wallThickness=2;s.profile.length=100;s.endMiterDeg=45;
    ASSERT_TRUE(c.createStandardPart(s,&e));const auto id=c.layerWorkspace().partId;ASSERT_TRUE(c.setPartDemand(id,2));
    NestRequest request;request.gapMm=2;request.stockRows={{c.layerProject().parts[0].sectionKey,210,1}};
    ASSERT_TRUE(c.autoNest(request,&e))<<e.toStdString();EXPECT_NEAR(c.layerProject().results[0].stock->usedSpanMm,202,1e-9);
    EXPECT_TRUE(c.layerProject().results[0].placementItems[1].flipZ);
    ASSERT_TRUE(c.compileCamPaths(id,&e))<<e.toStdString();auto file=c.captureProject();
    auto job=assembleCamJob(file.project,JobPreviewScope::All,"",{},{*c.camPaths(id)});ASSERT_TRUE(job.isOk())<<job.error().message;
    auto points=evaluateCamJob(job.value(),100000);ASSERT_TRUE(points.isOk())<<points.error().message;
    for(const auto &p:points.value()){EXPECT_LT(std::abs(p.normal.x),1e-9);EXPECT_NEAR(p.normal.length(),1,1e-6);}
    ASSERT_TRUE(c.undo(&e));EXPECT_TRUE(c.layerProject().results.empty());ASSERT_TRUE(c.redo(&e));EXPECT_NEAR(c.layerProject().results[0].stock->usedSpanMm,202,1e-9);
}
TEST(CamGeneration, Wave2BManualSixActionsRespectDemandSymmetryAndHistory) {
    for(auto type:{ProfileType::Round,ProfileType::Square,ProfileType::Rectangular,ProfileType::Ellipse,ProfileType::Stadium,ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam}) {
        DocumentController c;QString e;PartDrawSpec s;s.profile.type=type;s.profile.outerRadius=25;s.profile.width=80;s.profile.height=40;s.profile.wallThickness=2;s.profile.webThickness=2;s.profile.length=100;
        if(type==ProfileType::Square)s.profile.height=80;
        if(type==ProfileType::Stadium)s.profile.cornerRadius=20;
        ASSERT_TRUE(c.createStandardPart(s,&e))<<e.toStdString();const auto id=c.layerWorkspace().partId;ASSERT_TRUE(c.setPartDemand(id,3));
        ASSERT_TRUE(c.createManualStock(id,500,2,0,&e,2));const auto rid=c.layerProject().results.back().id;
        ASSERT_TRUE(c.placeManualResult(rid,id,&e));EXPECT_FALSE(c.placeManualResult(rid,id,&e));
        const auto pid=c.layerProject().results.back().placementItems[0].id;
        const auto step=manualRotationStepDeg(camProfileFor(s.profile).kind);
        if(step==0){const auto rev=c.layerProject().contentRevision;EXPECT_FALSE(c.rotateManualPlacement(rid,pid,90,&e));EXPECT_FALSE(c.flipManualPlacement(rid,pid,&e));EXPECT_EQ(c.layerProject().contentRevision,rev);}
        else {
            ASSERT_TRUE(c.rotateManualPlacement(rid,pid,step,&e))<<e.toStdString();EXPECT_DOUBLE_EQ(c.layerProject().results.back().placementItems[0].rotationDeg,step);
            ASSERT_TRUE(c.undo(&e));EXPECT_DOUBLE_EQ(c.layerProject().results.back().placementItems[0].rotationDeg,0);ASSERT_TRUE(c.redo(&e));
            ASSERT_TRUE(c.flipManualPlacement(rid,pid,&e));EXPECT_TRUE(c.layerProject().results.back().placementItems[0].flipZ);ASSERT_TRUE(c.undo(&e));EXPECT_FALSE(c.layerProject().results.back().placementItems[0].flipZ);
        }
        EXPECT_NO_THROW(c.captureProject());
    }
}
namespace {
std::string seed(DocumentController &c) {
    QString e; EXPECT_TRUE(c.createCircle(100,200,2,&e))<<e.toStdString();
    return c.layerWorkspace().partId;
}
void compile(DocumentController &c,const std::string &id) {
    QString e; ASSERT_TRUE(c.compileCamPaths(id,&e))<<e.toStdString();
    ASSERT_NE(c.camPaths(id),nullptr);
}
CraftDraft compensation(DocumentController &c,double distance=.2) {
    auto d=c.beginCraft(CraftOperation::Compensation);
    d.request.settings=CompensationIntent{distance,CompensationSide::Outward};return d;
}
}
TEST(CamGeneration, NoLiveWorkerMutation) {
    DocumentController c;const auto id=seed(c);const auto before=c.captureProject();
    const auto request=c.beginCamGeneration(id);
    auto result=generateCam(request);ASSERT_TRUE(result.isOk());
    EXPECT_EQ(c.captureProject().project,before.project);EXPECT_TRUE(c.doc().camCache.empty());
    ASSERT_TRUE(c.completeCamGeneration(result.value()));EXPECT_NE(c.camPaths(id),nullptr);
    EXPECT_FALSE(c.completeCamGeneration(result.value()));
}
TEST(CamGeneration, LateNewOpenDiscard) {
    DocumentController c;const auto id=seed(c);auto result=generateCam(c.beginCamGeneration(id));
    ASSERT_TRUE(result.isOk());const auto saved=c.captureSnapshot();
    ASSERT_TRUE(c.newProject(true));seed(c);
    EXPECT_FALSE(c.completeCamGeneration(result.value()));EXPECT_TRUE(c.doc().camCache.empty());
    auto other=generateCam(c.beginCamGeneration(c.layerWorkspace().partId));ASSERT_TRUE(other.isOk());
    ASSERT_TRUE(c.restoreSnapshot(saved));EXPECT_FALSE(c.completeCamGeneration(other.value()));
}
TEST(CamGeneration, CraftLayerRevisionInvalidates) {
    DocumentController c;const auto id=seed(c);compile(c,id);
    const auto old=c.doc().camCache.at(id);c.commitCraft(compensation(c));
    ASSERT_NE(c.camPaths(id),nullptr);EXPECT_NE(c.doc().camCache.at(id),old);
    auto late=generateCam(c.beginCamGeneration(id));ASSERT_TRUE(late.isOk());
    auto layer=c.beginLayerEdit();layer.layers[0].feed="500";c.commitLayers(layer);
    EXPECT_EQ(c.camPaths(id),nullptr);EXPECT_FALSE(c.completeCamGeneration(late.value()));
    EXPECT_NE(c.doc().camCache.at(id),old);compile(c,id);
    auto assign=c.beginLayerAssign();assign.all=true;assign.target=layerId(2);c.commitAssign(assign);
    EXPECT_EQ(c.camPaths(id),nullptr);
}
TEST(CamGeneration, GeometryEpochInvalidates) {
    DocumentController c;const auto id=seed(c);compile(c,id);const auto old=c.doc().camCache.at(id);
    auto late=generateCam(c.beginCamGeneration(id));ASSERT_TRUE(late.isOk());
    c.setFeatureEnabled(c.doc().features.features[0].id,false);
    EXPECT_EQ(c.camPaths(id),nullptr);EXPECT_EQ(c.doc().camCache.at(id),old);
    EXPECT_FALSE(c.completeCamGeneration(late.value()));compile(c,id);
    ++c.docMutable().layerProject.parts[0].epoch;
    EXPECT_EQ(c.camPaths(id),nullptr);
}
TEST(CamGeneration, DemandOnlyReusesRawCache) {
    DocumentController c;const auto id=seed(c);compile(c,id);const auto old=c.doc().camCache.at(id);
    ASSERT_TRUE(c.setPartDemand(id,3));EXPECT_EQ(c.camPaths(id),nullptr);compile(c,id);
    EXPECT_EQ(c.doc().camCache.at(id)->raw,old->raw);
    EXPECT_EQ(c.camPaths(id)->stamp.demand,3);EXPECT_EQ(old->crafted->stamp.demand,1);
}
TEST(CamGeneration, CancelAndFailurePreserveValidCache) {
    DocumentController c;const auto id=seed(c);compile(c,id);const auto old=c.doc().camCache.at(id);
    auto late=generateCam(c.beginCamGeneration(id));ASSERT_TRUE(late.isOk());c.cancelCamGeneration();
    EXPECT_FALSE(c.completeCamGeneration(late.value()));EXPECT_EQ(c.doc().camCache.at(id),old);
    const auto before=c.captureProject().project;
    auto invalid=c.beginCraft(CraftOperation::Microjoint);invalid.request.all=true;
    MicrojointIntent joint;joint.width=10000;invalid.request.settings=joint;
    EXPECT_THROW(c.commitCraft(invalid),LayerError);
    EXPECT_EQ(c.captureProject().project,before);EXPECT_EQ(c.doc().camCache.at(id),old);
    auto request=c.beginCamGeneration(id);request.curves.clear();request.cached.reset();
    EXPECT_TRUE(generateCam(request).isErr());EXPECT_EQ(c.doc().camCache.at(id),old);
}
TEST(CamGeneration, OnlySuccessfulStagesValid) {
    DocumentController c;const auto id=seed(c);auto r=c.beginCamGeneration(id);
    MicrojointIntent joint;joint.width=10000;
    r.part.craft.contours[r.part.contours[0].ref.localId].microjoint=joint;
    EXPECT_TRUE(generateCam(r).isErr());EXPECT_TRUE(c.doc().camCache.empty());
    EXPECT_FALSE(c.doc().pipelineState.isValid(PipelineStage::Toolpath));
    compile(c,id);EXPECT_TRUE(c.doc().camCache.at(id)->raw);EXPECT_TRUE(c.doc().camCache.at(id)->crafted);
}
TEST(CamGeneration, NoMachineStages) {
    DocumentController c;const auto id=seed(c);compile(c,id);
    EXPECT_FALSE(c.doc().pipelineState.isValid(PipelineStage::Kinematics));
    EXPECT_FALSE(c.doc().pipelineState.isValid(PipelineStage::PostProcess));
    EXPECT_TRUE(c.doc().machinePaths.paths.empty());EXPECT_TRUE(c.doc().gcode.isEmpty());
}
TEST(CamGeneration, ApplyCommitsIntentAndPathOnce) {
    DocumentController c;const auto id=seed(c);const auto rev=c.layerProject().contentRevision;
    int changeEvents=0;QObject::connect(&c,&DocumentController::documentChanged,[&]{++changeEvents;});
    EXPECT_EQ(c.commitCraft(compensation(c)).changed,2u);ASSERT_NE(c.camPaths(id),nullptr);
    EXPECT_EQ(c.layerProject().contentRevision,rev+1);EXPECT_EQ(changeEvents,1);
    EXPECT_EQ(c.camPaths(id)->stamp.craftRevision,1u);
    EXPECT_EQ(c.camPaths(id)->producerSignature,"g4-craft-chart-v1");
    EXPECT_NEAR(std::get<ChartLine>(c.camPaths(id)->paths[0].segments[0].curve).start.chart.xMm,-.2,1e-8);
}
TEST(CamGeneration, NoOpApplyKeepsRevision) {
    DocumentController c;const auto id=seed(c);c.commitCraft(compensation(c));
    const auto old=c.doc().camCache.at(id);const auto rev=c.layerProject().contentRevision;
    EXPECT_EQ(c.commitCraft(compensation(c)).changed,0u);
    EXPECT_EQ(c.layerProject().contentRevision,rev);EXPECT_EQ(c.doc().camCache.at(id),old);
}
TEST(CamGeneration, NoOpAfterRestoreRebuildsDerivedOnly) {
    DocumentController c;const auto id=seed(c);c.commitCraft(compensation(c));
    const auto saved=c.captureSnapshot();ASSERT_TRUE(c.restoreSnapshot(saved));
    EXPECT_TRUE(c.doc().camCache.empty());const auto clock=c.layerProject();
    EXPECT_EQ(c.commitCraft(compensation(c)).changed,0u);EXPECT_EQ(c.layerProject(),clock);
    EXPECT_NE(c.camPaths(id),nullptr);
}
TEST(CamGeneration, ExportRebuildIsDerivedOnly) {
    QTemporaryDir dir;ASSERT_TRUE(dir.isValid());io::QtAtomicFileStore store;QString e;
    DocumentController c;const auto id=seed(c);c.commitCraft(compensation(c));
    ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&e));
    const auto path=dir.filePath("cam.ltcp");ASSERT_TRUE(c.saveProject(path,store,&e))<<e.toStdString();
    DocumentController opened;ASSERT_TRUE(opened.openProject(path,store,&e))<<e.toStdString();
    EXPECT_TRUE(opened.doc().camCache.empty());const auto before=opened.captureProject().project;
    const auto clock=opened.layerProject();compile(opened,id);
    EXPECT_EQ(opened.captureProject().project,before);EXPECT_EQ(opened.layerProject(),clock);
    EXPECT_FALSE(opened.isDirty());EXPECT_EQ(opened.projectFilename(),path);
    EXPECT_TRUE(opened.layerProject().results[0].stale.empty());
}
TEST(CamGeneration, QueuedWorkerDiscardsAfterEditAndOwnerDestruction) {
    auto c=std::make_unique<DocumentController>();const auto id=seed(*c);int completions=0;bool success=true;
    QObject::connect(c.get(),&DocumentController::generateComplete,[&](bool ok,const auto &){++completions;success=ok;});
    c->requestCamGeneration(id);c->setPartDemand(id,2);
    QElapsedTimer timer;timer.start();
    while(!completions&&timer.elapsed()<10000){QApplication::processEvents();QThread::msleep(1);}
    EXPECT_EQ(completions,1);EXPECT_FALSE(success);EXPECT_TRUE(c->doc().camCache.empty());
    c->requestCamGeneration(id);c.reset();QApplication::processEvents();
}
TEST(CamGeneration, CurveChangesWithoutClockCannotReuseOrInstall) {
    DocumentController c;const auto id=seed(c);compile(c,id);const auto old=c.doc().camCache.at(id);
    const auto r=generateCam(c.beginCamGeneration(id));ASSERT_TRUE(r.isOk());
    auto &curve=c.docMutable().features.features[0].sourceCurves.curves[0].geometry;
    std::get<SourceLine2D>(curve).start.x+=1;
    EXPECT_EQ(c.camPaths(id),nullptr);EXPECT_EQ(c.doc().camCache.at(id),old);
    EXPECT_FALSE(c.completeCamGeneration(r.value()));
}
TEST(CamGeneration, SupersededOperationsCannotInstall) {
    DocumentController c;const auto id=seed(c);
    auto first=generateCam(c.beginCamGeneration(id));auto second=generateCam(c.beginCamGeneration(id));
    ASSERT_TRUE(first.isOk());ASSERT_TRUE(second.isOk());
    EXPECT_FALSE(c.completeCamGeneration(first.value()));EXPECT_TRUE(c.doc().camCache.empty());
    EXPECT_TRUE(c.completeCamGeneration(second.value()));
}
TEST(CamGeneration, CachedRawCannotBypassDemandValidation) {
    DocumentController c;const auto id=seed(c);compile(c,id);const auto old=c.doc().camCache.at(id);
    auto request=c.beginCamGeneration(id);request.part.demand=0;
    EXPECT_TRUE(generateCam(request).isErr());EXPECT_EQ(c.doc().camCache.at(id),old);
}
TEST(CamGeneration, QueuedSuccessPublishesDerivedCacheOnly) {
    DocumentController c;const auto id=seed(c);const auto before=c.captureProject().project;
    const auto clock=c.layerProject();int completions=0;bool success=false;
    QObject::connect(&c,&DocumentController::generateComplete,[&](bool ok,const auto &){++completions;success=ok;});
    c.requestCamGeneration(id);QElapsedTimer timer;timer.start();
    while(!completions&&timer.elapsed()<10000){QApplication::processEvents();QThread::msleep(1);}
    EXPECT_EQ(completions,1);EXPECT_TRUE(success);EXPECT_NE(c.camPaths(id),nullptr);
    EXPECT_EQ(c.captureProject().project,before);EXPECT_EQ(c.layerProject(),clock);
}
TEST(CamGeneration, RejectsCandidateWithMismatchedPathStamp) {
    DocumentController c;const auto id=seed(c);auto generated=generateCam(c.beginCamGeneration(id));
    ASSERT_TRUE(generated.isOk());auto candidate=generated.value();
    auto corrupted=std::make_shared<CamPathCache>(*candidate.cache);
    auto paths=std::make_shared<CamSourcePaths>(*corrupted->crafted);
    ++paths->stamp.geometryRevision;corrupted->crafted=paths;candidate.cache=corrupted;
    EXPECT_FALSE(c.completeCamGeneration(candidate));EXPECT_TRUE(c.doc().camCache.empty());
}
TEST(CamGeneration, FailedApplySupersedesEarlierOperation) {
    DocumentController c;const auto id=seed(c);compile(c,id);const auto old=c.doc().camCache.at(id);
    auto late=generateCam(c.beginCamGeneration(id));ASSERT_TRUE(late.isOk());
    auto invalid=c.beginCraft(CraftOperation::Microjoint);invalid.request.all=true;
    MicrojointIntent joint;joint.width=10000;invalid.request.settings=joint;
    EXPECT_THROW(c.commitCraft(invalid),LayerError);
    EXPECT_FALSE(c.completeCamGeneration(late.value()));EXPECT_EQ(c.doc().camCache.at(id),old);
}

