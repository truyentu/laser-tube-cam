#include <ui/DocumentController.h>
#include <io/LtcpFormat.h>
#include <QFile>
#include <QTemporaryDir>
#include <gtest/gtest.h>

using namespace ltc;
namespace {
void circle(DocumentController &c) {
  QString error;
  ASSERT_TRUE(c.createCircle(50,200,2,&error)) << error.toStdString();
}
}
TEST(PersistenceUi, CircleCaptureCarriesRecipeBindingsAndAllocator) {
  DocumentController c;circle(c);
  const auto p=c.captureProject();io::validateProject(p);
  ASSERT_EQ(p.project.parts.size(),1u);
  const auto &part=p.project.parts.front();
  EXPECT_EQ(part.source.kind,CamSourceKind::Parametric);
  EXPECT_DOUBLE_EQ(part.profile.diameterMm,50);EXPECT_DOUBLE_EQ(part.profile.lengthMm,200);
  EXPECT_EQ(part.contours.size(),2u);EXPECT_EQ(p.project.nextStableId,2u);
  EXPECT_EQ(part.sectionKey,c.layerProject().parts.front().sectionKey);
}
TEST(PersistenceUi, CapturedResultStampsRetainOldDemandAfterSourceEdit) {
  DocumentController c;circle(c);QString error;
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  const auto before=c.captureProject();ASSERT_EQ(before.project.results.size(),1u);
  ASSERT_TRUE(c.setPartDemand(c.layerWorkspace().partId,3));
  const auto after=c.captureProject();io::validateProject(after);
  EXPECT_EQ(after.project.results[0].inputStamps,before.project.results[0].inputStamps);
  EXPECT_EQ(after.project.results[0].order,before.project.results[0].order);
  EXPECT_EQ(after.project.results[0].inputStamps[0].demand,1);
  EXPECT_FALSE(after.project.results[0].staleReasons.empty());
}
TEST(PersistenceUi, MetadataOnlyLayerEditDoesNotChangeProcessStamp) {
  DocumentController c;circle(c);QString error;
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  auto before=c.captureProject();auto draft=c.beginLayerEdit();draft.layers[0].name="New cut name";
  c.commitLayers(draft);const auto after=c.captureProject();io::validateProject(after);
  EXPECT_EQ(after.project.layerRevision,before.project.layerRevision);
  EXPECT_TRUE(after.project.results[0].staleReasons.empty());
}
TEST(PersistenceUi, FeatureEnableNoOpAndChangeUseRevisionAndStaleFence) {
  DocumentController c;circle(c);QString error;
  ASSERT_TRUE(c.autoNest(NestScope::All,{},6000,2,0,&error));
  auto revision=c.layerProject().contentRevision;
  const int id=c.doc().features.features.front().id;
  c.setFeatureEnabled(id,true);EXPECT_EQ(c.layerProject().contentRevision,revision);
  c.setFeatureEnabled(id,false);EXPECT_EQ(c.layerProject().contentRevision,revision+1);
  EXPECT_TRUE(c.layerProject().results[0].stale.contains("GeometryChanged"));
  const auto p=c.captureProject();EXPECT_FALSE(p.project.parts[0].contours[0].enabled);
  EXPECT_EQ(p.project.results[0].inputStamps[0].geometryRevision,0u);
}
TEST(PersistenceUi, SessionRetentionCannotAcknowledgeDiskSave) {
  DocumentController c;circle(c);QString error;
  ASSERT_TRUE(c.isDirty());ASSERT_TRUE(c.retainSnapshot("memory.review.json",&error));
  EXPECT_TRUE(c.isDirty());
}
TEST(PersistenceUi, DxfCaptureUsesAcceptedBytesAfterOriginalChanges) {
  QTemporaryDir dir;ASSERT_TRUE(dir.isValid());const auto path=dir.filePath("source.dxf");
  QFile source("tests/fixtures/ltcp/triangle-cut.dxf");ASSERT_TRUE(source.open(QIODevice::ReadOnly));
  const auto bytes=source.readAll();QFile target(path);ASSERT_TRUE(target.open(QIODevice::WriteOnly));
  ASSERT_EQ(target.write(bytes),bytes.size());target.close();
  DocumentController c;circle(c);auto prepared=c.prepareDxf(path);ASSERT_TRUE(prepared.success)<<prepared.message.toStdString();
  QString error;ASSERT_TRUE(c.commitImport(prepared,{},&error))<<error.toStdString();
  ASSERT_TRUE(target.open(QIODevice::WriteOnly));target.write("changed after accept");target.close();
  auto p=c.captureProject();io::validateProject(p);ASSERT_EQ(p.assets.size(),1u);
  EXPECT_EQ(p.assets[0].bytes,std::vector<std::uint8_t>(bytes.begin(),bytes.end()));
  EXPECT_EQ(p.project.parts.back().source.assetId,p.assets[0].id);
}
