#include <ui/DocumentController.h>
#include <gtest/gtest.h>
#include <io/QtAtomicFileStore.h>
#include <QTemporaryDir>
#include <cmath>

using namespace ltc;

namespace {
std::string seed(DocumentController &controller) {
  QString error;
  EXPECT_TRUE(controller.createCircle(100, 200, 2, &error)) << error.toStdString();
  return controller.layerWorkspace().partId;
}

void compile(DocumentController &controller, const std::string &partId) {
  QString error;
  ASSERT_TRUE(controller.compileCamPaths(partId, &error)) << error.toStdString();
}
}

TEST(CamViewportUi, CurrentCommittedCacheProducesDetachedPresentation) {
  DocumentController controller;
  const auto partId = seed(controller);
  EXPECT_FALSE(controller.camPathPresentation().scene);
  compile(controller, partId);

  const auto presentation = controller.camPathPresentation();
  ASSERT_TRUE(presentation.scene);
  EXPECT_EQ(presentation.scene->partId, partId);
  EXPECT_FALSE(presentation.scene->segments.empty());
  EXPECT_EQ(presentation.scene->layers.size(), 8u);
}

TEST(CamViewportUi, AssignAndDemandInvalidatePresentation) {
  DocumentController controller;
  const auto partId = seed(controller);
  compile(controller, partId);
  ASSERT_TRUE(controller.camPathPresentation().scene);

  auto assign = controller.beginLayerAssign();
  assign.all = true;
  assign.target = layerId(2);
  controller.commitAssign(assign);
  EXPECT_FALSE(controller.camPathPresentation().scene);

  compile(controller, partId);
  ASSERT_TRUE(controller.camPathPresentation().scene);
  ASSERT_TRUE(controller.setPartDemand(partId, 2));
  EXPECT_FALSE(controller.camPathPresentation().scene);
}

TEST(CamViewportUi, FailedApplyKeepsPriorPresentation) {
  DocumentController controller;
  const auto partId = seed(controller);
  compile(controller, partId);
  const auto before = controller.camPathPresentation();
  ASSERT_TRUE(before.scene);

  auto invalid = controller.beginCraft(CraftOperation::Microjoint);
  invalid.request.all = true;
  MicrojointIntent joint;
  joint.width = 10000;
  invalid.request.settings = joint;
  EXPECT_THROW(controller.commitCraft(invalid), LayerError);

  const auto after = controller.camPathPresentation();
  ASSERT_TRUE(after.scene);
  EXPECT_EQ(after.scene->stamp, before.scene->stamp);
  EXPECT_EQ(after.scene->segments.size(), before.scene->segments.size());
}


TEST(CamViewportUi, ViewOnlySelectionDoesNotMutatePresentationOrDocument) {
  DocumentController controller;
  const auto partId = seed(controller);
  compile(controller, partId);
  const auto beforeProject = controller.captureProject().project;
  const auto beforeScene = controller.camPathPresentation();
  ASSERT_TRUE(beforeScene.scene);

  controller.setActiveViewLayer(2);
  controller.selectFeature(controller.doc().features.features.front().id);
  controller.clearSelection();

  const auto afterProject = controller.captureProject().project;
  const auto afterScene = controller.camPathPresentation();
  EXPECT_EQ(afterProject, beforeProject);
  ASSERT_TRUE(afterScene.scene);
  EXPECT_EQ(afterScene.scene->stamp, beforeScene.scene->stamp);
  EXPECT_EQ(afterScene.scene, beforeScene.scene);
}

TEST(CamViewportUi, StaleProcessGeometryAndQualifiedIdentityAreUnavailable) {
  DocumentController c; const auto id = seed(c); compile(c, id);
  const auto cache = c.doc().camCache.at(id);
  auto process = c.beginLayerEdit(); process.layers[0].feed = "500";
  c.commitLayers(process); EXPECT_FALSE(c.camPathPresentation().available());
  compile(c, id); ASSERT_TRUE(c.camPathPresentation().available());
  c.setFeatureEnabled(c.doc().features.features.front().id, false);
  EXPECT_FALSE(c.camPathPresentation().available());
  compile(c, id); ASSERT_TRUE(c.camPathPresentation().available());
  ++c.docMutable().layerProject.parts.front().epoch;
  EXPECT_FALSE(c.camPathPresentation().available());
  c.docMutable().camCache[id] = cache;
  EXPECT_FALSE(c.camPathPresentation().available());
}

TEST(CamViewportUi, SuccessfulPublicationIsAtomicAndLegacyGateDoesNotBlockTypedScene) {
  DocumentController c; const auto id = seed(c);
  int publications = 0;
  QObject::connect(&c, &DocumentController::camPresentationChanged, [&] {
    ++publications;
    const auto view = c.camPathPresentation();
    ASSERT_TRUE(view.scene);
    EXPECT_EQ(view.scene->stamp.craftRevision, c.layerProject().parts.front().craftRevision);
    EXPECT_EQ(view.cache->part.craft, c.doc().library.front().craft);
  });
  auto draft = c.beginCraft(CraftOperation::Compensation);
  draft.request.all = true;
  draft.request.settings = CompensationIntent{.2, CompensationSide::Outward};
  c.commitCraft(draft);
  EXPECT_EQ(publications, 1); EXPECT_TRUE(c.layerPreviewBlocked());
  EXPECT_TRUE(c.camPathPresentation().available());
  const auto clock = c.layerProject();
  c.commitCraft(c.beginCraft(CraftOperation::Compensation));
  EXPECT_EQ(publications, 1); EXPECT_EQ(c.layerProject(), clock);
  auto late = generateCam(c.beginCamGeneration(id)); ASSERT_TRUE(late.isOk());
  c.cancelCamGeneration(); EXPECT_FALSE(c.completeCamGeneration(late.value()));
  EXPECT_EQ(publications, 1);
}

TEST(CamViewportUi, ResultSwitchNewAndRestoredCachesNeverLeakSourceScene) {
  DocumentController c; const auto first = seed(c); compile(c, first);
  QString error; ASSERT_TRUE(c.createCircle(80, 100, 2, &error));
  const auto second = c.layerWorkspace().partId;
  EXPECT_FALSE(c.camPathPresentation().available());
  compile(c, second); ASSERT_TRUE(c.camPathPresentation().available());
  ASSERT_TRUE(c.autoNest(NestScope::All, {}, 6000, 2, 0, &error));
  const auto project = c.captureProject().project; const auto clock = c.layerProject();
  const auto dirty = c.isDirty(); const auto filename = c.projectFilename();
  c.setLayerResultContext(c.layerProject().results.front().id);
  EXPECT_FALSE(c.camPathPresentation().available());
  c.setLayerPartContext(); ASSERT_TRUE(c.camPathPresentation().available());
  EXPECT_EQ(c.captureProject().project, project); EXPECT_EQ(c.layerProject(), clock);
  EXPECT_EQ(c.isDirty(), dirty); EXPECT_EQ(c.projectFilename(), filename);
  ASSERT_TRUE(c.activatePart(first));
  EXPECT_EQ(c.camPathPresentation().scene->partId, first);
  const auto saved = c.captureSnapshot();
  ASSERT_TRUE(c.restoreSnapshot(saved)); EXPECT_FALSE(c.camPathPresentation().available());
  EXPECT_TRUE(c.doc().camCache.empty());
  ASSERT_TRUE(c.newProject(true)); EXPECT_FALSE(c.camPathPresentation().available());
}

TEST(CamViewportUi, ActualChartHoleAndOpenMarkKeepTypedRolesThroughDiskOpen) {
  DocumentController c;auto& profile=c.docMutable().profile;
  profile.outerRadius=25;profile.length=200;profile.wallThickness=2;
  const auto prepared=c.prepareDxf("tests/fixtures/ltcp/cv-hole-mark.dxf");ASSERT_TRUE(prepared.success);
  LayerImportOptions mapping;mapping.recognize=true;
  mapping.targets={{"CUT",layerId(2)},{"MARK",layerId(8)}};
  QString error;ASSERT_TRUE(c.commitImport(prepared,mapping,&error))<<error.toStdString();
  const auto id=c.layerWorkspace().partId;compile(c,id);
  auto presentation=c.camPathPresentation();ASSERT_TRUE(presentation.scene);
  ASSERT_EQ(presentation.cache->raw->paths.size(),2u);
  EXPECT_TRUE(presentation.cache->raw->paths[0].closed);
  EXPECT_FALSE(presentation.cache->raw->paths[1].closed);
  EXPECT_EQ(presentation.cache->raw->paths[1].intent,LayerIntent::Engrave);
  for(const auto& segment:presentation.scene->segments)
    for(const auto& point:segment.nodes)EXPECT_NEAR(std::hypot(point.position.y,point.position.z),25,1e-8);
  auto lead=c.beginCraft(CraftOperation::Lead);lead.request.all=true;lead.request.settings=LeadIntent{};
  c.commitCraft(lead);presentation=c.camPathPresentation();ASSERT_TRUE(presentation.scene);
  bool foundLead=false,foundEngrave=false;
  for(const auto& segment:presentation.scene->segments) {
    foundLead|=!segment.rawReference&&segment.role==CamPathRole::LeadIn;
    foundEngrave|=!segment.rawReference&&segment.layerId==layerId(8)&&segment.role==CamPathRole::Engrave;
  }
  EXPECT_TRUE(foundLead);EXPECT_TRUE(foundEngrave);
  QTemporaryDir dir;io::QtAtomicFileStore store;
  ASSERT_TRUE(c.saveProject(dir.filePath("hole-mark.ltcp"),store,&error))<<error.toStdString();
  DocumentController opened;ASSERT_TRUE(opened.openProject(dir.filePath("hole-mark.ltcp"),store,&error))<<error.toStdString();
  EXPECT_FALSE(opened.camPathPresentation().available());compile(opened,id);
  const auto after=opened.camPathPresentation();ASSERT_TRUE(after.scene);
  EXPECT_EQ(after.scene->stamp,presentation.scene->stamp);
  EXPECT_EQ(after.scene->segments.size(),presentation.scene->segments.size());
}
