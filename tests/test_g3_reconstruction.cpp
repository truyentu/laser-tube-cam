#include <ui/DocumentController.h>
#include <ui/PortableProjectRestore.h>
#include <ui/PortableProjectCapture.h>
#include <io/QtAtomicFileStore.h>
#include <core/tolerances.h>
#include <core/cam_job_consumer.h>
#include <core/result_scene.h>
#include <io/JobFile.h>
#include <io/LtcpAuthoring.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <recognition/RecognitionStage.h>
#include <wrapping/DxfWrapStage.h>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QUuid>
#include <gtest/gtest.h>
#include <limits>
#include <cmath>
#ifdef LTC_HAS_OCCT
#include <STEPControl_Writer.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <gp_Trsf.hxx>
#include <gp_Ax1.hxx>
#endif

using namespace ltc;
namespace {
PartDrawSpec spec(ProfileType type=ProfileType::Round) {
  PartDrawSpec s;s.profile.type=type;s.profile.outerRadius=25;
  s.profile.width=60;s.profile.height=type==ProfileType::Square?60:40;
  s.profile.wallThickness=2;s.profile.length=200;return s;
}
QString stepFixture(const QString &path,const PartDrawSpec &s,char axis=0) {
#ifdef LTC_HAS_OCCT
  auto builder=GeometryFactory::createPartBuilder();OcctTubeAnalyzer analyzer;
  auto built=builder->buildInto(s,analyzer);
  if(!built.isOk())return {};
  auto shape=analyzer.getNormalizedShape();
  if(axis=='Y'||axis=='Z') {
    gp_Trsf rotation;rotation.SetRotation(gp_Ax1(gp_Pnt(0,0,0),axis=='Y'?gp_Dir(0,0,1):gp_Dir(0,1,0)),axis=='Y'?M_PI/2:-M_PI/2);
    shape=BRepBuilderAPI_Transform(shape,rotation,true).Shape();
  }
  STEPControl_Writer writer;
  if(writer.Transfer(shape,STEPControl_AsIs)!=IFSelect_RetDone||
     writer.Write(path.toStdString().c_str())!=IFSelect_RetDone)return {};
  return path;
#else
  return {};
#endif
}
void writeFile(const QString &path,const io::LtcpProject &project) {
  io::QtAtomicFileStore store;
  io::writeAtomically(store,std::filesystem::path(path.toStdWString()),io::encodeProject(project));
}
io::LtcpProject parametric(ProfileType type) {
  DocumentController c;EXPECT_TRUE(c.createCircle(50,200,2));
  auto file=c.captureProject();auto &p=file.project.parts[0];
  p.profile.kind=type==ProfileType::Square?CamProfileKind::Square:CamProfileKind::Rectangle;
  p.profile.diameterMm=0;p.profile.widthMm=60;p.profile.heightMm=type==ProfileType::Square?60:40;
  auto tube=spec(type).profile;tube.outerRadius=0;p.sectionKey=stockSectionKey(tube);return file;
}
}

TEST(G3Profile, SquareAndRectangleRebuildRealEndsAndRoundTripAuthoring) {
  for(auto type:{ProfileType::Square,ProfileType::Rectangular}) {
    auto file=parametric(type);
    TubeDocument restored;
    ASSERT_NO_THROW(restored=reconstructPortableProject(file));
    ASSERT_EQ(restored.library.size(),1u);
    const auto &source=restored.library[0];EXPECT_EQ(source.profile.type,type);
    ASSERT_EQ(source.features.features.size(),2u);
    for(const auto &f:source.features.features) {
      EXPECT_TRUE(f.isEndCut());ASSERT_GE(f.boundary3D.points.size(),5u);
      for(const auto &p:f.boundary3D.points) {
        EXPECT_NEAR(p.x,f.id==1?0:200,1e-7);
        EXPECT_LE(std::abs(p.y),(type==ProfileType::Square?30:20)+1e-7);
        EXPECT_LE(std::abs(p.z),30+1e-7);
        EXPECT_NEAR(std::min(std::abs(std::abs(p.y)-(type==ProfileType::Square?30:20)),
          std::abs(std::abs(p.z)-30)),0,1e-7);
      }
    }
    EXPECT_EQ(capturePortableProject(restored).project,file.project);
  }
}

TEST(G3Wave1B, SplitAndUnsplitSteelRetainAppliedConfigAcrossThreeDiskCyclesAndG4) {
  QTemporaryDir dir;DocumentController c;QString error;io::QtAtomicFileStore store;
  for(auto type:{ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam}) {
    PartDrawSpec s;s.profile.type=type;s.profile.width=100;s.profile.height=80;s.profile.wallThickness=8;s.profile.webThickness=6;s.profile.cornerRadius=4;s.profile.length=250;
    s.beginMiterDeg=30;s.endMiterDeg=45;
    if(type==ProfileType::HBeam)s.holes={{HoleSpec::Round,120,90,10,0,0,true}};
    ASSERT_TRUE(c.createStandardPart(s,&error))<<error.toStdString();
    if(type!=ProfileType::Channel){auto labels=c.doc().processLabels;labels.hBeamCustom=type==ProfileType::HBeam;ASSERT_TRUE(c.setProcessLabels(labels,&error));ASSERT_TRUE(c.applyProcessDifferentiation(&error))<<error.toStdString();}
    auto craft=c.beginCraft(CraftOperation::Compensation);craft.request.all=true;craft.request.settings=CompensationIntent{.1,CompensationSide::Inward};c.commitCraft(craft);
  }
  PartDrawSpec step;step.profile.type=ProfileType::Angle;step.profile.width=80;step.profile.height=60;step.profile.wallThickness=4;step.profile.length=180;step.beginMiterDeg=30;step.endMiterDeg=15;
  auto path=stepFixture(dir.filePath("open-angle.step"),step);ASSERT_FALSE(path.isEmpty());ImportOptions options;options.isProfileSteel=true;
  c.importStep(path,options);ASSERT_EQ(c.doc().library.size(),4u);
  auto later=c.doc().processLabels;later.angleBoundaryMm=9;later.hBeamExtraXMm=11;ASSERT_TRUE(c.setProcessLabels(later,&error));
  ASSERT_TRUE(c.autoNest(NestScope::All,{},1500,2,0,&error))<<error.toStdString();const auto original=c.captureProject();
  for(int pass=0;pass<3;++pass) {
    auto file=dir.filePath(QString("steel-%1.ltcp").arg(pass));ASSERT_TRUE(c.saveProject(file,store,&error))<<error.toStdString();
    ASSERT_TRUE(c.openProject(file,store,&error))<<error.toStdString();EXPECT_EQ(c.captureProject().project,original.project);EXPECT_EQ(c.captureProject().assets,original.assets);
    for(const auto &result:c.layerProject().results){std::string reason;auto scene=buildResultScene(c.doc(),result.id,&reason);ASSERT_TRUE(scene)<<reason;}
    const auto result=QString::fromStdString(c.layerProject().results.front().id);auto job=c.prepareJobExport(ResultScope::All,result,{},&error);ASSERT_TRUE(job)<<error.toStdString();
    auto output=dir.filePath(QString("job-%1.ltcp").arg(pass));ASSERT_TRUE(c.writeJobExport(job,output,store,&error))<<error.toStdString();
    auto decoded=io::readCamJobFile(store,std::filesystem::path(output.toStdWString()));auto points=evaluateCamJob(decoded.job,1000000);ASSERT_TRUE(points.isOk())<<points.error().message;
    for(const auto &point:points.value())EXPECT_DOUBLE_EQ(point.normal.x,0);
  }
}
TEST(G3Wave1A, MixedMiterRecipesRemainStableAcrossRepeatedDiskOpenAndG4) {
  QTemporaryDir dir;ASSERT_TRUE(dir.isValid());DocumentController c;QString error;
  std::vector<std::string> ids;
  for(auto type:{ProfileType::Square,ProfileType::Ellipse,ProfileType::Stadium}) {
    auto s=spec(type);s.profile.width=80;s.profile.height=type==ProfileType::Square?80:40;
    s.profile.cornerRadius=type==ProfileType::Square?5:type==ProfileType::Stadium?20:0;
    s.beginMiterDeg=45;s.endMiterDeg=30;
    ASSERT_TRUE(c.createStandardPart(s,&error))<<error.toStdString();ids.push_back(c.layerWorkspace().partId);
    auto craft=c.beginCraft(CraftOperation::Compensation);craft.request.all=true;
    // Stock begins at X=0; inward compensation keeps the complete cutoff in
    // usable stock. Outward compensation at offset zero must fail export.
    craft.request.settings=CompensationIntent{.2,CompensationSide::Inward};
    ASSERT_NO_THROW(c.commitCraft(craft));
    const auto request=c.beginCamGeneration(ids.back());c.cancelCamGeneration();
    EXPECT_DOUBLE_EQ(request.part.profile.lengthMm,200);EXPECT_DOUBLE_EQ(request.part.profile.beginMiterDeg,45);
    EXPECT_NEAR(c.doc().profile.length,axialEnvelopeMaxMm(s.camProfile()),tol::roundTrip);
    ASSERT_TRUE(c.createManualStock(ids.back(),1000,2,0,&error));
    ASSERT_TRUE(c.placeManualResult(c.layerProject().results.back().id,ids.back(),&error));
  }
  auto s=spec(ProfileType::Rectangular);s.profile.width=90;s.profile.height=50;s.profile.cornerRadius=5;
  s.holes={{HoleSpec::Round,100,0,12,0,0,true}};
  const auto step=stepFixture(dir.filePath("rounded.step"),s);ASSERT_FALSE(step.isEmpty());
  ImportOptions options;options.extensionDirection=ImportOptions::ExtensionDirection::Manual;
  c.importStep(step,options);ASSERT_EQ(c.doc().library.size(),4u);
  ASSERT_TRUE(c.autoNest(NestScope::All,{},1000,2,0,&error))<<error.toStdString();
  const auto original=c.captureProject();io::QtAtomicFileStore store;
  for(int pass=0;pass<3;++pass) {
    const auto path=dir.filePath(QString("roundtrip-%1.ltcp").arg(pass));
    ASSERT_TRUE(c.saveProject(path,store,&error))<<error.toStdString();
    DocumentController opened;ASSERT_TRUE(opened.openProject(path,store,&error))<<error.toStdString();
    EXPECT_EQ(opened.captureProject().project,original.project);EXPECT_EQ(opened.captureProject().assets,original.assets);
    for(size_t i=0;i<c.doc().library.size();++i) {
      const auto &a=c.doc().library[i],&b=opened.doc().library[i];
      ASSERT_EQ(a.features.features.size(),b.features.features.size());
      for(size_t j=0;j<a.features.features.size();++j) {
        const auto &aa=a.features.features[j].boundary3D.points,&bb=b.features.features[j].boundary3D.points;
        ASSERT_EQ(aa.size(),bb.size());for(size_t k=0;k<aa.size();++k)EXPECT_LT((aa[k]-bb[k]).length(),tol::roundTrip);
      }
    }
    const auto result=opened.layerProject().results.front().id;
    const auto scene=buildResultScene(opened.doc(),result);ASSERT_TRUE(scene);
    ASSERT_FALSE(scene->placements.empty());ASSERT_TRUE(scene->placements.front().drawSpec);
    EXPECT_DOUBLE_EQ(scene->placements.front().drawSpec->beginMiterDeg,45);
    auto job=opened.prepareJobExport(ResultScope::All,QString::fromStdString(result),{},&error);
    ASSERT_TRUE(job)<<error.toStdString();
    const auto output=dir.filePath(QString("job-%1.ltcp").arg(pass));
    ASSERT_TRUE(opened.writeJobExport(job,output,store,&error))<<error.toStdString();
    const auto decoded=io::readCamJobFile(store,std::filesystem::path(output.toStdWString()));
    const auto evaluated=evaluateCamJob(decoded.job,1000000);ASSERT_TRUE(evaluated.isOk())<<evaluated.error().message;
    for(const auto &p:evaluated.value())EXPECT_DOUBLE_EQ(p.normal.x,0);
    ASSERT_TRUE(c.openProject(path,store,&error))<<error.toStdString();
  }
}

TEST(G3Wave2B, PlacementFlagsSortedOrderAndAutoMergeSurviveThreeCyclesAndG4) {
  QTemporaryDir dir; ASSERT_TRUE(dir.isValid()); DocumentController c; QString error; io::QtAtomicFileStore store;
  PartDrawSpec spec; spec.profile.type=ProfileType::Square; spec.profile.width=60; spec.profile.height=60;
  spec.profile.wallThickness=2; spec.profile.length=100;
  ASSERT_TRUE(c.createStandardPart(spec,&error)) << error.toStdString();
  const auto part=c.layerWorkspace().partId; ASSERT_TRUE(c.setPartDemand(part,6));
  ASSERT_TRUE(c.createManualStock(part,500,0,0,&error)); const auto first=c.layerProject().results.back().id;
  for(int i=0;i<3;++i) ASSERT_TRUE(c.placeManualResult(first,part,&error));
  auto &firstResult=c.docMutable().layerProject.results.back();
  ASSERT_GE(firstResult.placementItems.size(),3u);
  ASSERT_TRUE(c.flipManualPlacement(first,firstResult.placementItems[1].id,&error)) << error.toStdString();
  auto &flipped=c.docMutable().layerProject.results.back();
  flipped.placementItems[1].coEdgeWithPrev=true;
  flipped.stock->gapMm=0; flipped.stock->usedSpanMm=300;
  ASSERT_TRUE(c.sortResult(first,{flipped.order.back(),flipped.order.front(),flipped.order[1],flipped.order[2],flipped.order[3],flipped.order[4]} ,&error)) << error.toStdString();
  ASSERT_TRUE(c.createManualStock(part,500,0,0,&error)); const auto second=c.layerProject().results.back().id;
  for(int i=0;i<3;++i) ASSERT_TRUE(c.placeManualResult(second,part,&error));
  c.setLayerResultContext(second);
  AutoMergeRequest merge; ASSERT_TRUE(c.applyAutoMerge(merge,&error)) << error.toStdString();
  ASSERT_EQ(c.layerProject().results.back().mergeGroups.size(),1u);
  const auto original=c.captureProject();
  for(int pass=0;pass<3;++pass) {
    const auto path=dir.filePath(QString("wave2b-%1.ltcp").arg(pass));
    ASSERT_TRUE(c.saveProject(path,store,&error)) << error.toStdString();
    DocumentController reopened; ASSERT_TRUE(reopened.openProject(path,store,&error)) << error.toStdString();
    EXPECT_EQ(reopened.captureProject().project,original.project); EXPECT_EQ(reopened.captureProject().assets,original.assets);
    const auto &stored=reopened.layerProject().results.front(); ASSERT_GE(stored.placementItems.size(),2u);
    EXPECT_TRUE(stored.placementItems[1].flipZ); EXPECT_TRUE(stored.placementItems[1].coEdgeWithPrev);
    EXPECT_EQ(reopened.layerProject().results.back().mergeGroups.size(),1u);
    auto job=reopened.prepareJobExport(ResultScope::Current,QString::fromStdString(stored.id),{},&error);
    ASSERT_TRUE(job) << error.toStdString(); const auto jobPath=dir.filePath(QString("wave2b-job-%1.ltcp").arg(pass));
    ASSERT_TRUE(reopened.writeJobExport(job,jobPath,store,&error)) << error.toStdString();
    const auto decoded=io::readCamJobFile(store,std::filesystem::path(jobPath.toStdWString()));
    const auto evaluated=evaluateCamJob(decoded.job,1000000); ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
    for(const auto &point:evaluated.value()) { EXPECT_LT(std::abs(point.normal.x),1e-9); EXPECT_NEAR(point.normal.length(),1,1e-6); }
    ASSERT_TRUE(c.openProject(path,store,&error)) << error.toStdString();
  }
}

TEST(G3Step, AcceptedHoleStepHasRealThicknessAndReopensWithoutOriginalPath) {
  QTemporaryDir original,disk;ASSERT_TRUE(original.isValid());ASSERT_TRUE(disk.isValid());
  auto s=spec();HoleSpec hole;hole.x=100;hole.a=90;hole.diameter=10;s.holes.push_back(hole);
  const auto path=stepFixture(original.filePath("hole.step"),s);ASSERT_FALSE(path.isEmpty());
  DocumentController c;QString error;bool imported=false;QString importError;
  QObject::connect(&c,&DocumentController::importComplete,&c,[&](bool ok,const QString &m){imported=ok;importError=m;});
  c.importStep(path);ASSERT_TRUE(imported)<<importError.toStdString();
  EXPECT_NEAR(c.doc().profile.wallThickness,2,1e-6);
  EXPECT_FALSE(stockSectionKey(c.doc().profile).empty());
  ASSERT_FALSE(c.doc().features.features.empty());
  const auto file=disk.filePath("embedded.ltcp");io::QtAtomicFileStore store;
  ASSERT_TRUE(c.saveProject(file,store,&error))<<error.toStdString();
  const auto before=c.captureProject();
  QFile changed(path);ASSERT_TRUE(changed.open(QIODevice::WriteOnly));changed.write("original replaced");changed.close();
  DocumentController reopened;
  ASSERT_TRUE(reopened.openProject(file,store,&error))<<error.toStdString();
  EXPECT_EQ(reopened.captureProject().project,before.project);
  EXPECT_EQ(reopened.captureProject().assets,before.assets);
  EXPECT_FALSE(reopened.isDirty());EXPECT_FALSE(reopened.hasToolpaths());
  ASSERT_EQ(reopened.doc().features.features.size(),c.doc().features.features.size());
  EXPECT_TRUE(reopened.doc().importedGeom.originalFile.empty());
}

TEST(G3Dxf, RotationScaleOffsetsAndTilingProduceNumericGeometryAndUniqueIds) {
  auto profile=spec().profile;profile.length=400;
  auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(profile);mapper->setSeamAngle(30);
  ImportedGeometry geometry;geometry.source=ImportSource::DXF;
  Contour2D contour;contour.points={{1,2},{3,2},{1,4}};contour.isClosed=true;
  geometry.dxfCutContours={contour};geometry.wrapAlignment={10,20,90,2};geometry.tiling={true,50,3};
  DxfWrapStage stage;const auto built=stage.execute(geometry,profile,*mapper);
  ASSERT_TRUE(built.success)<<built.errorMessage;ASSERT_EQ(built.features.features.size(),3u);
  for(int i=0;i<3;++i) {
    const auto &f=built.features.features[i];EXPECT_EQ(f.id,i+1);
    EXPECT_NEAR(f.boundary2D.points[0].x,6+50*i,1e-8);
    EXPECT_NEAR(f.boundary2D.points[0].y,22,1e-8);
    const double angle=30*M_PI/180+22/25.;
    EXPECT_NEAR(f.boundary3D.points[0].y,25*std::cos(angle),1e-8);
    EXPECT_NEAR(f.boundary3D.points[0].z,25*std::sin(angle),1e-8);
  }
}

TEST(G3Dxf, NonidentityRecipeAndSeamRoundTripDiskWithLayersAndCraft) {
  DocumentController c;ASSERT_TRUE(c.createCircle(50,400,2));
  auto prepared=c.prepareDxf("tests/fixtures/ltcp/triangle-cut.dxf");ASSERT_TRUE(prepared.success);
  prepared.source.geometry.wrapAlignment={20,15,12,1.5};prepared.source.geometry.tiling={true,60,3};
  prepared.source.seamAngle=37;
  auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(prepared.source.profile);mapper->setSeamAngle(37);
  DxfWrapStage stage;auto wrapped=stage.execute(prepared.source.geometry,prepared.source.profile,*mapper);
  ASSERT_TRUE(wrapped.success);prepared.source.features=wrapped.features;
  const auto evidence=prepared.evidence;prepared.evidence.clear();
  for(int i=0;i<3;++i)prepared.evidence.insert(prepared.evidence.end(),evidence.begin(),evidence.end());
  QString error;ASSERT_TRUE(c.commitImport(prepared,{},&error))<<error.toStdString();
  auto assign=c.beginLayerAssign();assign.all=true;assign.target=layerId(2);c.commitAssign(assign);
  const auto before=c.captureProject();QTemporaryDir dir;io::QtAtomicFileStore store;
  ASSERT_TRUE(c.saveProject(dir.filePath("wrap.ltcp"),store,&error))<<error.toStdString();
  DocumentController reopened;ASSERT_TRUE(reopened.openProject(dir.filePath("wrap.ltcp"),store,&error))<<error.toStdString();
  EXPECT_EQ(reopened.captureProject().project,before.project);EXPECT_EQ(reopened.captureProject().assets,before.assets);
  ASSERT_TRUE(reopened.activatePart(before.project.parts.back().id));
  const auto &a=c.doc().features.features;const auto &b=reopened.doc().features.features;
  ASSERT_EQ(a.size(),b.size());
  for(size_t i=0;i<a.size();++i) {
    ASSERT_EQ(a[i].boundary3D.points.size(),b[i].boundary3D.points.size());
    for(size_t j=0;j<a[i].boundary3D.points.size();++j)
      EXPECT_NEAR((a[i].boundary3D.points[j]-b[i].boundary3D.points[j]).length(),0,1e-8);
  }
}

TEST(G3Save, UnrealizedRecipeCannotOverwriteOldFileOrAcknowledgeSave) {
  DocumentController c;ASSERT_TRUE(c.createCircle(50,200,2));
  HoleSpec marking;marking.through=false;marking.x=80;marking.diameter=8;
  c.docMutable().importedGeom.drawSpec->holes.push_back(marking);
  QTemporaryDir dir;const auto path=dir.filePath("prior.ltcp");QFile old(path);
  ASSERT_TRUE(old.open(QIODevice::WriteOnly));old.write("previous document");old.close();
  const auto before=c.captureProject();const auto clock=c.layerProject();io::QtAtomicFileStore store;QString error;
  EXPECT_FALSE(c.saveProject(path,store,&error));EXPECT_FALSE(error.isEmpty());
  ASSERT_TRUE(old.open(QIODevice::ReadOnly));EXPECT_EQ(old.readAll(),"previous document");
  EXPECT_TRUE(c.isDirty());EXPECT_TRUE(c.projectFilename().isEmpty());
  EXPECT_EQ(c.captureProject(),before);EXPECT_EQ(c.layerProject(),clock);
}

TEST(G3Step, ProfileMismatchAndUnsupportedOptionPreserveLiveDocumentAndSelection) {
  QTemporaryDir dir;auto s=spec();HoleSpec hole;hole.x=100;hole.diameter=10;s.holes.push_back(hole);
  const auto source=stepFixture(dir.filePath("hole.step"),s);ASSERT_FALSE(source.isEmpty());
  DocumentController imported;imported.importStep(source);ASSERT_EQ(imported.doc().library.size(),1u);
  io::LtcpProject file;ASSERT_NO_THROW(file=imported.captureProject());
  DocumentController live;ASSERT_TRUE(live.createCircle(80,300,3));live.selectAllFeatures();
  const auto before=live.captureProject();const auto clock=live.layerProject();const auto selected=live.selectedFeatureIds();
  io::QtAtomicFileStore store;QString error;
  for(int branch=0;branch<3;++branch) {
    auto invalid=file;
    if(branch==0){invalid.project.parts[0].profile.wallMm=3;auto p=spec().profile;p.wallThickness=3;invalid.project.parts[0].sectionKey=stockSectionKey(p);}
    if(branch==1)invalid.project.parts[0].source.importOptions.onlyOuterWall=true;
    if(branch==2){invalid.assets[0].bytes={'b','a','d'};invalid.assets[0].sha256=io::sha256Hex(invalid.assets[0].bytes);}
    const auto path=dir.filePath(QString("invalid-%1.ltcp").arg(branch));writeFile(path,invalid);
    EXPECT_FALSE(live.openProject(path,store,&error));EXPECT_FALSE(error.isEmpty());
    EXPECT_EQ(live.captureProject(),before);EXPECT_EQ(live.layerProject(),clock);
    EXPECT_EQ(live.selectedFeatureIds(),selected);EXPECT_TRUE(live.isDirty());
  }
}

TEST(G3Profile, ThroughHoleRecipeRebuildsActualCutContoursWithoutDroppingEnds) {
  DocumentController c;ASSERT_TRUE(c.createCircle(50,200,2));auto file=c.captureProject();
  auto s=spec();HoleSpec h;h.x=100;h.a=90;h.diameter=10;s.holes.push_back(h);
  auto builder=GeometryFactory::createPartBuilder();auto analyzer=GeometryFactory::createTubeAnalyzer();
  ASSERT_TRUE(builder->buildInto(s,*analyzer).isOk());analyzer->healTopology(tol::healing);
  RecognitionStage recognition;const auto detected=recognition.execute(*analyzer,s.profile);ASSERT_TRUE(detected.success);
  auto &part=file.project.parts[0];part.source.holes.push_back({false,true,100,90,10,0,0});
  for(const auto &feature:detected.features.features)
    part.contours.push_back({{part.id,1,std::to_string(feature.id+2)},ContourKind::Hole,layerId(2),true});
  TubeDocument restored;ASSERT_NO_THROW(restored=reconstructPortableProject(file));
  EXPECT_EQ(capturePortableProject(restored).project,file.project);
  ASSERT_EQ(restored.library[0].features.features.size(),2+detected.features.features.size());
  for(size_t i=2;i<restored.library[0].features.features.size();++i) {
    const auto &f=restored.library[0].features.features[i];EXPECT_FALSE(f.isEndCut());
    ASSERT_FALSE(f.boundary3D.points.empty());
    for(const auto &p:f.boundary3D.points)EXPECT_NEAR(p.x,100,6);
  }
}

TEST(G3Profile, RectangleSolidFrameMatchesWidthAlongZAndHeightAlongY) {
  auto builder=GeometryFactory::createPartBuilder();auto analyzer=GeometryFactory::createTubeAnalyzer();
  ASSERT_TRUE(builder->buildInto(spec(ProfileType::Rectangular),*analyzer).isOk());
  const auto actual=analyzer->analyzeTube();ASSERT_TRUE(actual.has_value());
  EXPECT_NEAR(actual->width,60,1e-5);EXPECT_NEAR(actual->height,40,1e-5);
  EXPECT_NEAR(actual->wallThickness,2,1e-5);
}

TEST(G3Dxf, ExcessiveTilingAndNonfiniteTransformsFailBeforeAllocatingGeometry) {
  auto profile=spec().profile;auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(profile);
  ImportedGeometry geometry;geometry.source=ImportSource::DXF;
  Contour2D contour;contour.points={{0,0},{1,1},{2,2}};geometry.dxfCutContours={contour};
  DxfWrapStage stage;
  geometry.tiling={true,10,1000000000};EXPECT_FALSE(stage.execute(geometry,profile,*mapper).success);
  geometry.tiling={};geometry.wrapAlignment.scale=std::numeric_limits<double>::infinity();
  EXPECT_FALSE(stage.execute(geometry,profile,*mapper).success);
}

TEST(G3Step, AxisAndPreviewOptionsSurviveEmbeddedDiskRoundTrip) {
  for(const auto axis:{'X','Y','Z'}) {
    QTemporaryDir dir;auto s=spec();HoleSpec hole;hole.x=100;hole.a=90;hole.diameter=10;s.holes.push_back(hole);
    const auto path=stepFixture(dir.filePath("oriented.step"),s,axis);ASSERT_FALSE(path.isEmpty());
    ImportOptions options;options.previewEnabled=false;
    options.extensionDirection=axis=='X'?ImportOptions::ExtensionDirection::X:axis=='Y'?ImportOptions::ExtensionDirection::Y:ImportOptions::ExtensionDirection::Z;
    DocumentController c;c.importStep(path,options);ASSERT_EQ(c.doc().library.size(),1u);
    EXPECT_NEAR(c.doc().profile.wallThickness,2,1e-6);EXPECT_NEAR(c.doc().profile.length,200,1e-5);
    const auto before=c.captureProject();io::QtAtomicFileStore store;QString error;const auto saved=dir.filePath("oriented.ltcp");
    ASSERT_TRUE(c.saveProject(saved,store,&error))<<error.toStdString();DocumentController reopened;
    ASSERT_TRUE(reopened.openProject(saved,store,&error))<<error.toStdString();
    EXPECT_EQ(reopened.captureProject().project,before.project);EXPECT_EQ(reopened.captureProject().assets,before.assets);
  }
}

TEST(G3Save, GeometryWithoutMatchingAuthoringRecipeCannotBeSilentlyLostOnSave) {
  DocumentController c;ASSERT_TRUE(c.createCircle(50,200,2));
  c.docMutable().features.features[0].boundary3D.points[0].y+=5;
  QTemporaryDir dir;const auto path=dir.filePath("mismatch.ltcp");io::QtAtomicFileStore store;QString error;
  EXPECT_FALSE(c.saveProject(path,store,&error));EXPECT_FALSE(QFile::exists(path));EXPECT_TRUE(c.isDirty());
}

TEST(G3Restart, MixedSourcesKeepAuthoringResultsOrderLocksAndRepeatsOnDisk) {
  const auto root=QDir().absoluteFilePath("debug_output/g3-r43-fixture-"+QUuid::createUuid().toString(QUuid::WithoutBraces));
  ASSERT_TRUE(QDir().mkpath(root));DocumentController c;ASSERT_TRUE(c.createCircle(50,200,2));
  auto dxf=c.prepareDxf("tests/fixtures/ltcp/triangle-cut.dxf");ASSERT_TRUE(dxf.success);
  dxf.source.geometry.wrapAlignment={20,10,15,1.2};dxf.source.geometry.tiling={true,60,2};dxf.source.seamAngle=25;
  auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(dxf.source.profile);mapper->setSeamAngle(25);
  DxfWrapStage wrap;const auto wrapped=wrap.execute(dxf.source.geometry,dxf.source.profile,*mapper);ASSERT_TRUE(wrapped.success);
  dxf.source.features=wrapped.features;const auto evidence=dxf.evidence;dxf.evidence.insert(dxf.evidence.end(),evidence.begin(),evidence.end());
  ASSERT_TRUE(c.commitImport(dxf,{}));
  auto s=spec();HoleSpec hole;hole.x=100;hole.a=90;hole.diameter=10;s.holes.push_back(hole);
  const auto step=stepFixture(QDir(root).filePath("accepted-hole.step"),s);ASSERT_FALSE(step.isEmpty());
  c.importStep(step);ASSERT_EQ(c.doc().library.size(),3u);auto file=c.captureProject();
  for(auto type:{ProfileType::Square,ProfileType::Rectangular}) {
    auto extra=parametric(type).project.parts[0];extra.id="part-"+std::to_string(file.project.parts.size()+1);
    extra.name=type==ProfileType::Square?"Square 60":"Rectangle 60x40";
    for(auto &contour:extra.contours)contour.ref.partId=extra.id;
    file.project.parts.push_back(std::move(extra));
  }
  auto extra=file.project.parts[0];extra.id="part-6";extra.name="Circle with actual through hole";
  for(auto &contour:extra.contours)contour.ref.partId=extra.id;
  extra.source.holes.push_back({false,true,100,90,10,0,0});
  auto builder=GeometryFactory::createPartBuilder();auto analyzer=GeometryFactory::createTubeAnalyzer();
  ASSERT_TRUE(builder->buildInto(s,*analyzer).isOk());analyzer->healTopology(tol::healing);
  RecognitionStage recognition;const auto holes=recognition.execute(*analyzer,s.profile);ASSERT_TRUE(holes.success);
  for(const auto &f:holes.features.features)extra.contours.push_back({{extra.id,1,std::to_string(f.id+2)},ContourKind::Hole,layerId(2),true});
  file.project.parts.push_back(std::move(extra));file.project.nextStableId=7;
  ASSERT_TRUE(c.restoreSnapshot({reconstructPortableProject(file),"part-2",true}));
  auto assign=c.beginLayerAssign();assign.all=true;assign.target=layerId(2);c.commitAssign(assign);
  auto craft=c.beginCraft(CraftOperation::Compensation);craft.request.all=true;
  std::get<CompensationIntent>(craft.request.settings).distance=.2;c.commitCraft(craft);
  const auto ids=c.doc().library;
  for(const auto &source:ids)ASSERT_TRUE(c.setPartDemand(source.id,3));
  QString error;ASSERT_TRUE(c.createManualStock("part-1",200,0,0,&error));
  const auto manual=c.layerProject().results.back().id;
  ASSERT_TRUE(c.placeManualResult(manual,"part-1",&error));ASSERT_TRUE(c.setResultLocked(manual,true,&error));
  ASSERT_TRUE(c.autoNest(NestScope::All,{},200,0,0,&error))<<error.toStdString();
  const auto before=c.captureProject();const auto path=QDir(root).filePath("mixed.ltcp");io::QtAtomicFileStore store;
  ASSERT_TRUE(c.saveProject(path,store,&error))<<error.toStdString();DocumentController reopened;
  ASSERT_TRUE(reopened.openProject(path,store,&error))<<error.toStdString();
  EXPECT_EQ(reopened.captureProject().project,before.project);EXPECT_EQ(reopened.captureProject().assets,before.assets);
  EXPECT_TRUE(reopened.layerProject().results[0].locked);EXPECT_FALSE(reopened.isDirty());EXPECT_FALSE(reopened.hasToolpaths());
  EXPECT_TRUE(std::any_of(reopened.layerProject().results.begin(),reopened.layerProject().results.end(),[](const auto &r){return r.stock&&r.stock->repeats>1;}));
  std::cout<<"G3_MIXED_FIXTURE="<<path.toStdString()<<std::endl;
}

TEST(G3Unsupported, UnimplementedRecipesNeverCoerceAndPreserveLiveProject) {
  DocumentController live;ASSERT_TRUE(live.createCircle(80,300,3));live.selectAllFeatures();
  const auto before=live.captureProject();const auto clock=live.layerProject();const auto selected=live.selectedFeatureIds();
  QTemporaryDir dir;io::QtAtomicFileStore store;QString error;
  for(int branch=0;branch<2;++branch) {
    auto file=parametric(ProfileType::Rectangular);auto &part=file.project.parts[0];
    if(branch==0)part.source.holes.push_back({false,false,100,0,10,0,0});
    if(branch==1)part.profile.seamAngleDeg=30;
    const auto path=dir.filePath(QString("unsupported-%1.ltcp").arg(branch));writeFile(path,file);
    EXPECT_FALSE(live.openProject(path,store,&error))<<"branch="<<branch;
    EXPECT_EQ(live.captureProject(),before);EXPECT_EQ(live.layerProject(),clock);
    EXPECT_EQ(live.selectedFeatureIds(),selected);
  }
}

TEST(G3Dxf, SquareAndRectangleSurfaceRecipesRoundTripWithTransforms) {
  for(auto type:{ProfileType::Square,ProfileType::Rectangular}) {
    DocumentController c;c.docMutable().profile=spec(type).profile;
    auto prepared=c.prepareDxf("tests/fixtures/ltcp/triangle-cut.dxf");ASSERT_TRUE(prepared.success);
    prepared.source.geometry.wrapAlignment={20,15,12,1.5};prepared.source.geometry.tiling={true,60,2};
    auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(prepared.source.profile);
    DxfWrapStage stage;const auto wrapped=stage.execute(prepared.source.geometry,prepared.source.profile,*mapper);ASSERT_TRUE(wrapped.success);
    prepared.source.features=wrapped.features;const auto evidence=prepared.evidence;
    prepared.evidence.insert(prepared.evidence.end(),evidence.begin(),evidence.end());
    ASSERT_TRUE(c.commitImport(prepared,{}));const auto before=c.captureProject();
    QTemporaryDir dir;const auto path=dir.filePath("rect-dxf.ltcp");io::QtAtomicFileStore store;QString error;
    ASSERT_TRUE(c.saveProject(path,store,&error))<<error.toStdString();DocumentController reopened;
    ASSERT_TRUE(reopened.openProject(path,store,&error))<<error.toStdString();EXPECT_EQ(reopened.captureProject().project,before.project);
    const auto &a=c.doc().features.features;const auto &b=reopened.doc().features.features;ASSERT_EQ(a.size(),b.size());
    for(size_t i=0;i<a.size();++i) {
      ASSERT_EQ(a[i].boundary3D.points.size(),b[i].boundary3D.points.size());
      for(size_t j=0;j<a[i].boundary3D.points.size();++j)EXPECT_NEAR((a[i].boundary3D.points[j]-b[i].boundary3D.points[j]).length(),0,1e-8);
    }
  }
}

TEST(G3Wave2A, CraftFieldsRemainStableAcrossThreeDiskCyclesAndG4) {
  QTemporaryDir dir;ASSERT_TRUE(dir.isValid());DocumentController c;QString error;
  PartDrawSpec s;s.profile.type=ProfileType::Rectangular;s.profile.width=s.profile.height=80;
  s.profile.wallThickness=2;s.profile.length=200;s.holes={{HoleSpec::Rect,100,0,0,20,30,true}};
  ASSERT_TRUE(c.createStandardPart(s,&error))<<error.toStdString();
  const auto hole=std::find_if(c.doc().features.features.begin(),c.doc().features.features.end(),[](const auto &f){return !f.isEndCut();});
  ASSERT_NE(hole,c.doc().features.features.end());const int holeId=hole->id;c.selectFeature(holeId);
  auto comp=c.beginCraft(CraftOperation::Compensation);comp.request.all=false;comp.request.cutoff=false;comp.request.hole=true;
  CompensationIntent ci;ci.distance=0;ci.corner=CompensationCorner::Round;ci.allowExtended=true;ci.extendedMode=ExtendedCompensationMode::MinCutting;comp.request.settings=ci;
  ASSERT_NO_THROW(c.commitCraft(comp));
  const ContourRef holeRef{c.layerWorkspace().partId,c.layerProject().parts.front().epoch,std::to_string(holeId)};
  ASSERT_TRUE(c.placeContourStart(holeRef,.25).changed);
  ASSERT_TRUE(c.setCraftClosure(ClosureMode::Overcut,2).changed);
  ASSERT_TRUE(c.placeContourMicrojoint(holeRef,{.62,2,false}).changed);
  ASSERT_TRUE(c.moveCraft({1,1}).changed);ASSERT_TRUE(c.reverseCraft(WindingTarget::Clockwise).changed);
  ASSERT_TRUE(c.flipLead(true).changed);
  ASSERT_TRUE(c.autoNest(NestScope::All,{},1000,2,0,&error))<<error.toStdString();
  const auto original=c.captureProject();io::QtAtomicFileStore store;
  for(int pass=0;pass<3;++pass) {
    const auto path=dir.filePath(QString("wave2a-%1.ltcp").arg(pass));
    ASSERT_TRUE(c.saveProject(path,store,&error))<<error.toStdString();
    ASSERT_TRUE(c.openProject(path,store,&error))<<error.toStdString();
    EXPECT_EQ(c.captureProject().project,original.project);EXPECT_EQ(c.captureProject().assets,original.assets);
    const auto result=QString::fromStdString(c.layerProject().results.front().id);
    auto prepared=c.prepareJobExport(ResultScope::All,result,{},&error);ASSERT_TRUE(prepared)<<error.toStdString();
    const auto out=dir.filePath(QString("wave2a-job-%1.ltcp").arg(pass));ASSERT_TRUE(c.writeJobExport(prepared,out,store,&error))<<error.toStdString();
    const auto decoded=io::readCamJobFile(store,std::filesystem::path(out.toStdWString()));const auto evaluated=evaluateCamJob(decoded.job,1000000);ASSERT_TRUE(evaluated.isOk())<<evaluated.error().message;
    for(const auto &point:evaluated.value())EXPECT_NEAR(point.normal.x,0,1e-12);
  }
}

TEST(G3Wave3A, ThreeCycleSmartDrawAndWrapping) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  DocumentController c;
  QString error;
  io::QtAtomicFileStore store;

  // 1. SmartDraw part with Branch cut, SharpVGroove, ArcEnd, PlaneCut (shortening length), hidden node, and Mark node
  PartDrawSpec smartSpec;
  smartSpec.profile.type = ProfileType::Rectangular;
  smartSpec.profile.width = 60.0;
  smartSpec.profile.height = 40.0;
  smartSpec.profile.cornerRadius = 3.0;
  smartSpec.profile.wallThickness = 2.0;
  smartSpec.profile.length = 180.0;

  SmartBranchHole cutBranch;
  cutBranch.shape = BranchShapeKind::Circle;
  cutBranch.diameterMm = 14.0;
  cutBranch.throughAll = false;
  cutBranch.extrusionLengthMm = 6.0;
  cutBranch.xMm = 50.0;
  smartSpec.smartFeatures.push_back({"sd-1", "Branch Hole", false, cutBranch});

  SmartSharpVGroove vgroove;
  vgroove.xMm = 90.0;
  vgroove.vAngleDeg = 90.0;
  vgroove.bottomClearanceMm = 1.0;
  smartSpec.smartFeatures.push_back({"sd-2", "V-Groove", false, vgroove});

  SmartArcEnd arcEnd;
  arcEnd.rightEnd = true;
  arcEnd.radiusMm = 25.0;
  arcEnd.penetrationMm = 15.0;
  smartSpec.smartFeatures.push_back({"sd-3", "Arc End", false, arcEnd});

  SmartPlaneCut planeCut;
  planeCut.xMm = 15.0;
  planeCut.rzDeg = 25.0;
  planeCut.cutLeftSide = true;
  smartSpec.smartFeatures.push_back({"sd-4", "Plane Cut", false, planeCut});

  SmartBranchHole hiddenBranch;
  hiddenBranch.shape = BranchShapeKind::Circle;
  hiddenBranch.diameterMm = 12.0;
  hiddenBranch.xMm = 70.0;
  smartSpec.smartFeatures.push_back({"sd-5", "Hidden Hole", true, hiddenBranch});

  SmartBranchHole markBranch;
  markBranch.shape = BranchShapeKind::Circle;
  markBranch.diameterMm = 10.0;
  markBranch.throughAll = false;
  markBranch.extrusionLengthMm = 6.0;
  markBranch.isMark = true;
  markBranch.xMm = 130.0;
  smartSpec.smartFeatures.push_back({"sd-6", "Mark Hole", false, markBranch});

  ASSERT_TRUE(c.createSmartDrawnPart(smartSpec, &error)) << error.toStdString();
  const std::string smartPartId = c.layerWorkspace().partId;

  // 2. WrappingPart (hasEndCutoffs == true, Cut + Mark contours)
  WrappingPartSpec wrapSpec;
  wrapSpec.sectionProfile.type = ProfileType::Rectangular;
  wrapSpec.sectionProfile.width = 90.0;
  wrapSpec.sectionProfile.height = 50.0;
  wrapSpec.sectionProfile.cornerRadius = 5.0;
  wrapSpec.sectionProfile.wallThickness = 2.0;
  wrapSpec.dxfPath = "tests/fixtures/ltcp/cv-hole-mark.dxf";
  wrapSpec.rotateAngleDeg = 90.0;
  wrapSpec.wrapStartingMm = 12.0;
  wrapSpec.leftDistanceMm = 10.0;
  wrapSpec.rightDistanceMm = 15.0;
  ASSERT_TRUE(c.createWrappingPart(wrapSpec, &error)) << error.toStdString();
  const std::string wrapPartId = c.layerWorkspace().partId;

  ASSERT_TRUE(c.autoNest(NestScope::All, {}, 1200.0, 2.0, 0.0, &error)) << error.toStdString();
  const auto original = c.captureProject();

  // Verify JSON representation includes hasEndCutoffs=true on wrapPart and authoredInSmartDraw=true on smartPart
  const auto jsonDoc = io::writeAuthoring(original.project);
  ASSERT_EQ(jsonDoc["parts"].size(), 2u);
  EXPECT_EQ(jsonDoc["parts"][0]["source"]["authoredInSmartDraw"], true);
  EXPECT_FALSE(jsonDoc["parts"][0]["source"].contains("hasEndCutoffs"));
  EXPECT_GT(jsonDoc["parts"][0]["source"]["authoredLengthMm"].get<double>(), 0.0);
  EXPECT_EQ(jsonDoc["parts"][1]["source"]["hasEndCutoffs"], true);
  EXPECT_FALSE(jsonDoc["parts"][1]["source"].contains("authoredInSmartDraw"));

  for (int pass = 0; pass < 3; ++pass) {
    SCOPED_TRACE("Cycle " + std::to_string(pass));
    const QString path = dir.filePath(QString("wave3a-cycle-%1.ltcp").arg(pass));
    ASSERT_TRUE(c.saveProject(path, store, &error)) << error.toStdString();

    DocumentController reopened;
    ASSERT_TRUE(reopened.openProject(path, store, &error)) << error.toStdString();
    EXPECT_EQ(reopened.captureProject().project, original.project);
    EXPECT_EQ(reopened.captureProject().assets, original.assets);

    ASSERT_EQ(reopened.doc().library.size(), 2u);
    const auto &reSmart = reopened.doc().library[0];
    ASSERT_TRUE(reSmart.geometry.drawSpec.has_value());
    EXPECT_TRUE(reSmart.geometry.drawSpec->authoredInSmartDraw);
    EXPECT_NEAR(reSmart.geometry.drawSpec->profile.length, 180.0, tol::coincident);
    EXPECT_EQ(reSmart.geometry.drawSpec->smartFeatures, smartSpec.smartFeatures);

    const auto &reSmartBindings = reopened.layerProject().parts[0].contours;
    EXPECT_TRUE(std::any_of(reSmartBindings.begin(), reSmartBindings.end(),
        [](const auto &b) { return b.kind == ContourKind::Mark && b.layerId == layerId(8); }));

    const auto &reWrap = reopened.doc().library[1];
    EXPECT_TRUE(reWrap.geometry.isDXF());
    EXPECT_TRUE(reWrap.geometry.hasEndCutoffs);
    EXPECT_EQ(reWrap.features.features.size(), 4u);
    const auto &reWrapBindings = reopened.layerProject().parts[1].contours;
    ASSERT_EQ(reWrapBindings.size(), 4u);
    EXPECT_EQ(reWrapBindings[0].kind, ContourKind::Cutoff);
    EXPECT_EQ(reWrapBindings[0].layerId, layerId(1));
    EXPECT_EQ(reWrapBindings[2].kind, ContourKind::Mark);
    EXPECT_EQ(reWrapBindings[2].layerId, layerId(8));
    EXPECT_EQ(reWrapBindings[3].kind, ContourKind::Cutoff);
    EXPECT_EQ(reWrapBindings[3].layerId, layerId(1));

    ASSERT_TRUE(reopened.compileCamPaths(smartPartId, &error)) << error.toStdString();
    ASSERT_TRUE(reopened.compileCamPaths(wrapPartId, &error)) << error.toStdString();
    ASSERT_NE(reopened.camPaths(smartPartId), nullptr);
    ASSERT_NE(reopened.camPaths(wrapPartId), nullptr);

    for (const auto &res : reopened.layerProject().results) {
      std::string sceneReason;
      ASSERT_TRUE(buildResultScene(reopened.doc(), res.id, &sceneReason)) << sceneReason;
    }

    const QString firstRes = QString::fromStdString(reopened.layerProject().results.front().id);
    auto job = reopened.prepareJobExport(ResultScope::All, firstRes, {}, &error);
    ASSERT_NE(job, nullptr) << error.toStdString();
    const QString jobPath = dir.filePath(QString("wave3a-job-%1.ltcp").arg(pass));
    ASSERT_TRUE(reopened.writeJobExport(job, jobPath, store, &error)) << error.toStdString();
    const auto decoded = io::readCamJobFile(store, std::filesystem::path(jobPath.toStdWString()));
    const auto evaluated = evaluateCamJob(decoded.job, 1000000);
    ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
    ASSERT_FALSE(evaluated.value().empty());
    for (const auto &pt : evaluated.value()) {
      EXPECT_LT(std::abs(pt.normal.x), 1e-9);
      EXPECT_NEAR(pt.normal.length(), 1.0, 1e-6);
    }

    ASSERT_TRUE(c.openProject(path, store, &error)) << error.toStdString();
  }
}

TEST(G3Wave3A, EndToEndSmartDrawWrappingCraftCommonLineSortG3G4AndBaseLengthPreservation) {
  QTemporaryDir dir;
  ASSERT_TRUE(dir.isValid());
  DocumentController c;
  QString error;
  io::QtAtomicFileStore store;

  // 1. Verify SmartPlaneCut / SmartArcEnd shortening preserves drawSpec->profile.length == L_base
  //    while source.profile.length == L_eff BOTH before and after .ltcp G3 restore AND re-edit!
  PartDrawSpec shortenedSpec;
  shortenedSpec.profile.type = ProfileType::Rectangular;
  shortenedSpec.profile.width = 60.0;
  shortenedSpec.profile.height = 40.0;
  shortenedSpec.profile.cornerRadius = 3.0;
  shortenedSpec.profile.wallThickness = 2.0;
  shortenedSpec.profile.length = 160.0;

  SmartPlaneCut leftCut;
  leftCut.xMm = 15.0;
  leftCut.rzDeg = 0.0;
  leftCut.cutLeftSide = true;
  shortenedSpec.smartFeatures.push_back({"sd-left", "Cut--Plane cut", false, leftCut});

  SmartBranchHole cutHole;
  cutHole.shape = BranchShapeKind::Circle;
  cutHole.diameterMm = 14.0;
  cutHole.throughAll = false;
  cutHole.extrusionLengthMm = 6.0;
  cutHole.xMm = 55.0;
  shortenedSpec.smartFeatures.push_back({"sd-hole", "Extrusion cut--Circle", false, cutHole});

  SmartBranchHole markHole;
  markHole.shape = BranchShapeKind::Circle;
  markHole.diameterMm = 10.0;
  markHole.throughAll = false;
  markHole.extrusionLengthMm = 6.0;
  markHole.isMark = true;
  markHole.xMm = 125.0;
  shortenedSpec.smartFeatures.push_back({"sd-mark", "Extrusion mark--Circle", false, markHole});

  SmartSharpVGroove vgroove;
  vgroove.xMm = 90.0;
  vgroove.vAngleDeg = 90.0;
  vgroove.bottomClearanceMm = 1.0;
  shortenedSpec.smartFeatures.push_back({"sd-vg", "Sharp V-groove", false, vgroove});

  ASSERT_TRUE(c.createSmartDrawnPart(shortenedSpec, &error)) << error.toStdString();
  const std::string smartId = c.layerWorkspace().partId;
  ASSERT_TRUE(c.doc().library.front().geometry.drawSpec.has_value());
  EXPECT_DOUBLE_EQ(c.doc().library.front().geometry.drawSpec->profile.length, 160.0);
  EXPECT_NEAR(c.doc().library.front().profile.length, 145.0, tol::coincident);

  // Re-editing with the stored drawSpec must NOT double-shorten from 145 -> 130!
  ASSERT_TRUE(c.updateSmartDrawnPart(smartId, *c.doc().library.front().geometry.drawSpec, &error))
      << error.toStdString();
  EXPECT_DOUBLE_EQ(c.doc().library.front().geometry.drawSpec->profile.length, 160.0);
  EXPECT_NEAR(c.doc().library.front().profile.length, 145.0, tol::coincident);

  // Apply Craft (Lead + Compensation) on SmartDraw interior cut contours
  {
    auto lead = c.beginCraft(CraftOperation::Lead);
    lead.request.all = true;
    lead.request.cutoff = false;
    lead.request.hole = true;
    LeadIntent li;
    li.in.type = LeadType::Straight;
    li.in.length = 1.0;
    li.out.type = LeadType::None;
    li.holePosition = true;
    li.holeSide = 2; // LongSide — avoids sharp 0-width V-groove bottom tip
    lead.request.settings = li;
    ASSERT_GT(c.commitCraft(lead).changed, 0u);

    auto comp = c.beginCraft(CraftOperation::Compensation);
    comp.request.all = true;
    comp.request.cutoff = false;
    comp.request.hole = true;
    CompensationIntent ci;
    ci.distance = 0.0;
    ci.side = CompensationSide::Inward;
    ci.corner = CompensationCorner::Round;
    ci.allowExtended = true;
    ci.extendedMode = ExtendedCompensationMode::MaxCutting;
    comp.request.settings = ci;
    ASSERT_GT(c.commitCraft(comp).changed, 0u);
  }

  // 2. WrappingPart on the exact same Rectangle 60x40 R3 t2 section
  WrappingPartSpec wrapSpec;
  wrapSpec.sectionProfile = shortenedSpec.profile;
  wrapSpec.dxfPath = "tests/fixtures/ltcp/triangle-cut.dxf";
  wrapSpec.leftDistanceMm = 10.0;
  wrapSpec.rightDistanceMm = 10.0;
  ASSERT_TRUE(c.createWrappingPart(wrapSpec, &error)) << error.toStdString();
  const std::string wrapId = c.layerWorkspace().partId;

  {
    auto lead = c.beginCraft(CraftOperation::Lead);
    lead.request.all = true;
    lead.request.cutoff = false;
    lead.request.hole = true;
    LeadIntent li;
    li.in.type = LeadType::Straight;
    li.in.length = 1.0;
    li.out.type = LeadType::None;
    li.holePosition = true;
    li.holeSide = 2; // LongSide — avoids sharp 0-width V-groove bottom tip
    lead.request.settings = li;
    ASSERT_GT(c.commitCraft(lead).changed, 0u);

    auto comp = c.beginCraft(CraftOperation::Compensation);
    comp.request.all = true;
    comp.request.cutoff = false;
    comp.request.hole = true;
    CompensationIntent ci;
    ci.distance = 0.0;
    ci.side = CompensationSide::Inward;
    ci.corner = CompensationCorner::Round;
    ci.allowExtended = true;
    ci.extendedMode = ExtendedCompensationMode::MaxCutting;
    comp.request.settings = ci;
    ASSERT_GT(c.commitCraft(comp).changed, 0u);
  }

  // 3. Auto Nest onto shared 6000 mm bar with identicalCommonLine = true + Sort by face (100 mm)
  ASSERT_TRUE(c.setPartDemand(smartId, 2));
  ASSERT_TRUE(c.setPartDemand(wrapId, 2));
  NestRequest nestReq;
  nestReq.scope = NestScope::All;
  nestReq.stockLengthMm = 6000.0;
  nestReq.gapMm = 2.0;
  nestReq.reservedTailMm = 0.0;
  nestReq.identicalCommonLine = true;
  nestReq.stockRows = {{c.layerProject().parts.front().sectionKey, 6000.0, 999}};
  ASSERT_TRUE(c.autoNest(std::move(nestReq), &error)) << error.toStdString();
  ASSERT_EQ(c.layerProject().results.size(), 1u);
  const std::string resId = c.layerProject().results.front().id;
  ASSERT_TRUE(c.sortResultByFace(resId, 100.0, &error)) << error.toStdString();

  const auto original = c.captureProject();

  // 4. 3-cycle .ltcp G3 Save/Open + G4 evaluateCamJob
  for (int pass = 0; pass < 3; ++pass) {
    SCOPED_TRACE("Cycle " + std::to_string(pass));
    const QString path = dir.filePath(QString("e2e-cl-sort-%1.ltcp").arg(pass));
    ASSERT_TRUE(c.saveProject(path, store, &error)) << error.toStdString();
    ASSERT_TRUE(c.openProject(path, store, &error)) << error.toStdString();
    EXPECT_EQ(c.captureProject().project, original.project);
    EXPECT_EQ(c.captureProject().assets, original.assets);

    const auto &reSmart = c.doc().library.front();
    ASSERT_TRUE(reSmart.geometry.drawSpec.has_value());
    EXPECT_TRUE(reSmart.geometry.drawSpec->authoredInSmartDraw);
    EXPECT_DOUBLE_EQ(reSmart.geometry.drawSpec->profile.length, 160.0);
    EXPECT_NEAR(reSmart.profile.length, 145.0, tol::coincident);

    auto job = c.prepareJobExport(ResultScope::All, QString::fromStdString(resId), {}, &error);
    ASSERT_NE(job, nullptr) << error.toStdString();
    const QString jobPath = dir.filePath(QString("e2e-cl-sort-job-%1.ltcp").arg(pass));
    ASSERT_TRUE(c.writeJobExport(job, jobPath, store, &error)) << error.toStdString();
    const auto decoded = io::readCamJobFile(store, std::filesystem::path(jobPath.toStdWString()));
    const auto evaluated = evaluateCamJob(decoded.job, 1000000);
    ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
    ASSERT_FALSE(evaluated.value().empty());
    for (const auto &pt : evaluated.value()) {
      EXPECT_LT(std::abs(pt.normal.x), 1e-9);
      EXPECT_NEAR(pt.normal.length(), 1.0, 1e-6);
    }
  }
}
