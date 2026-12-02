#include <ui/DocumentController.h>
#include <ui/PortableProjectCapture.h>
#include <io/QtAtomicFileStore.h>
#include <QDir>
#include <QFileInfo>
#include <QUuid>
#include <gtest/gtest.h>
#include <limits>

using namespace ltc;
namespace {
QString target() {
  const auto dir=QString("debug_output/r5-edges-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
  EXPECT_TRUE(QDir().mkpath(dir));return QDir(dir).absoluteFilePath("editable.ltcp");
}
void seed(DocumentController &c){ASSERT_TRUE(c.createCircle(50,200,2));}
void write(const QString &path,const io::LtcpProject &file) {
  io::QtAtomicFileStore store;io::writeAtomically(store,std::filesystem::path(path.toStdWString()),io::encodeProject(file));
}
}
TEST(PersistenceEdges, LayerAndAssignRevisionExhaustionRejectChangesButAllowNoOp) {
  DocumentController c;seed(c);c.docMutable().layerProject.contentRevision=std::numeric_limits<std::uint64_t>::max();
  const auto before=c.layerProject();auto draft=c.beginLayerEdit();
  EXPECT_EQ(c.commitLayers(draft).changed,0u);
  draft.layers[1].name="Different";EXPECT_THROW(c.commitLayers(draft),LayerError);EXPECT_EQ(c.layerProject(),before);
  auto assign=c.beginLayerAssign();assign.all=true;assign.target=layerId(2);
  EXPECT_THROW(c.commitAssign(assign),LayerError);EXPECT_EQ(c.layerProject(),before);
}
TEST(PersistenceEdges, OldTopologyOrderAndStampsRemainOldWhenRestoringStaleProject) {
  DocumentController c;seed(c);QString error;ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  auto file=c.captureProject();const auto inputs=file.project.results[0].inputStamps;
  const auto order=file.project.results[0].order;
  auto &part=file.project.parts[0];part.topologyEpoch=2;part.craft.epoch=2;part.geometryRevision=1;
  for(auto &contour:part.contours)contour.ref.epoch=2;
  file.project.results[0].staleReasons={"GeometryChanged"};const auto path=target();write(path,file);
  io::QtAtomicFileStore store;DocumentController reopened;ASSERT_TRUE(reopened.openProject(path,store,&error))<<error.toStdString();
  const auto after=reopened.captureProject();EXPECT_EQ(after.project.results[0].inputStamps,inputs);
  EXPECT_EQ(after.project.results[0].order,order);EXPECT_EQ(after.project.parts[0].topologyEpoch,2u);
  EXPECT_FALSE(reopened.isDirty());
}
TEST(PersistenceEdges, ImportedAssetIdsExtensionsAndUnattachedAssetsSurviveOpenSave) {
  DocumentController c;seed(c);auto prepared=c.prepareDxf("tests/fixtures/ltcp/triangle-cut.dxf");
  ASSERT_TRUE(prepared.success);ASSERT_TRUE(c.commitImport(prepared,{}));auto file=c.captureProject();
  file.project.parts[1].source.assetId="custom/source/id";file.assets[0].id="custom/source/id";
  std::vector<std::uint8_t> extra{1,2,3};file.assets.push_back({"extra","application/octet-stream","extra.bin",extra,io::sha256Hex(extra)});
  file.extensions["vendor"]=R"({"retained":[1,true,"x"]})";
  const auto path=target();write(path,file);io::QtAtomicFileStore store;DocumentController reopened;QString error;
  ASSERT_TRUE(reopened.openProject(path,store,&error))<<error.toStdString();auto after=reopened.captureProject();
  EXPECT_EQ(after.project,file.project);EXPECT_EQ(after.assets,file.assets);EXPECT_EQ(after.extensions,file.extensions);
}
TEST(PersistenceEdges, UnsupportedDxfImportOptionCannotBeSilentlyIgnoredDuringOpen) {
  DocumentController c;seed(c);auto prepared=c.prepareDxf("tests/fixtures/ltcp/triangle-cut.dxf");
  ASSERT_TRUE(prepared.success);ASSERT_TRUE(c.commitImport(prepared,{}));auto file=c.captureProject();
  file.project.parts[1].source.importOptions.onlyOuterWall=true;const auto path=target();write(path,file);
  const auto before=c.captureProject();io::QtAtomicFileStore store;QString error;
  EXPECT_FALSE(c.openProject(path,store,&error));EXPECT_EQ(c.captureProject(),before);
}
TEST(PersistenceEdges, ProcessLayerRevisionStalesOnlyDependentResultAndManualEmptyRoundTrips) {
  DocumentController c;seed(c);const auto a=c.layerWorkspace().partId;ASSERT_TRUE(c.createCircle(60,100,2));
  auto assign=c.beginLayerAssign();assign.all=true;assign.target=layerId(2);c.commitAssign(assign);
  QString error;ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  const auto before=c.captureProject();auto layers=c.beginLayerEdit();layers.layers[0].feed="1000";c.commitLayers(layers);
  const auto after=c.captureProject();io::validateProject(after);EXPECT_EQ(after.project.layerRevision,before.project.layerRevision+1);
  for(const auto &r:after.project.results) {
    if(r.partIds[0]==a)EXPECT_FALSE(r.staleReasons.empty());
    else {EXPECT_TRUE(r.staleReasons.empty());EXPECT_EQ(r.layerRevision,after.project.layerRevision);}
  }
  DocumentController manual;seed(manual);ASSERT_TRUE(manual.createManualStock(manual.layerWorkspace().partId,6000,2,0,&error));
  const auto empty=manual.captureProject();const auto path=target();io::QtAtomicFileStore store;
  ASSERT_TRUE(manual.saveProject(path,store,&error));DocumentController reopened;
  ASSERT_TRUE(reopened.openProject(path,store,&error))<<error.toStdString();EXPECT_EQ(reopened.captureProject().project,empty.project);
}
TEST(PersistenceEdges, PortableCaptureAndFailedSaveNeverSynchronizeIntoLiveLibrary) {
  DocumentController c;seed(c);c.docMutable().features.features[0].enabled=false;
  const auto before=c.doc().library[0].features.features[0].enabled;
  auto file=c.captureProject();EXPECT_FALSE(file.project.parts[0].contours[0].enabled);
  EXPECT_EQ(c.doc().library[0].features.features[0].enabled,before);
  io::QtAtomicFileStore store;QString error;
  const auto absent=QDir(QFileInfo(target()).absolutePath()).filePath("absent/editable.ltcp");
  EXPECT_FALSE(c.saveProject(absent,store,&error));
  EXPECT_EQ(c.doc().library[0].features.features[0].enabled,before);EXPECT_TRUE(c.isDirty());
}
TEST(PersistenceEdges, DemandChangeNotifiesLibraryViewsOnceButNoOpDoesNot) {
  DocumentController c;seed(c);int changes=0;
  QObject::connect(&c,&DocumentController::libraryChanged,&c,[&]{++changes;});
  const auto id=c.layerWorkspace().partId;
  ASSERT_TRUE(c.setPartDemand(id,3));EXPECT_EQ(changes,1);
  ASSERT_TRUE(c.setPartDemand(id,3));EXPECT_EQ(changes,1);
  EXPECT_EQ(c.doc().library[0].demand,3);
}
