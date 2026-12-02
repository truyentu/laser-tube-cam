#include <gtest/gtest.h>
#include "g4_producer_fixtures.h"
#include <core/cam_job_assembly.h>
#include <core/cam_job_consumer.h>
#include <io/CamJobCodec.h>
#include <io/JobFile.h>
#include <io/QtAtomicFileStore.h>
#include <core/result_scene.h>
#include <compensation/CamCraftProducer.h>
#include <ui/PortableProjectRestore.h>
#include <QTemporaryDir>

using namespace ltc;
using namespace ltc::g4test;

TEST(CamJobActual, ProducerPathsAssembleAndEvaluateThroughResults) {
    auto input=single();
    input.part.contours[0].kind=ContourKind::Mark;
    input.part.contours[0].layerId=layerId(8);
    const auto raw=produceCamPaths(input.part,input.layers,input.curves,4);
    ASSERT_TRUE(raw.isOk()) << raw.error().message;
    CamProject project; project.id="actual-job"; project.layerRevision=4;
    project.parts={input.part};
    CamResult result; result.id="actual-result"; result.partIds={input.part.id};
    result.sectionPartId=input.part.id; result.sectionKey="actual-section";
    result.engineSignature="producer-fixture-v1";
    result.layerRevision=4;
    result.inputStamps={raw.value().stamp};
    result.stock=ResultStock{"actual-stock",1,500,2,20,200};
    result.placementItems={{"actual-placement",input.part.id,{"loop"},200,0,0}};
    result.order={{"actual-placement",input.part.contours[0].ref}};
    project.results={result};
    project.parts[0].sectionKey="actual-section";
    const auto job=assembleCamJob(project,JobPreviewScope::Current,result.id,{}, {raw.value()});
    ASSERT_TRUE(job.isOk()) << job.error().message;
    const auto points=evaluateCamJob(job.value(),10000);
    ASSERT_TRUE(points.isOk()) << points.error().message;
    ASSERT_FALSE(points.value().empty());
    EXPECT_EQ(points.value().front().contour,input.part.contours[0].ref);
    EXPECT_NEAR(points.value().front().position.x,10,tol::roundTrip);
    const auto decoded=io::decodeCamJob(io::encodeCamJob({job.value(),{}}));
    EXPECT_EQ(decoded.job.layers[0].intent,LayerIntent::Engrave);
    const auto restored=evaluateCamJob(decoded.job,10000); ASSERT_TRUE(restored.isOk());
    ASSERT_EQ(restored.value().size(),points.value().size());
    EXPECT_NEAR(restored.value().front().position.x,10,tol::roundTrip);
}

namespace {
CamProject resultProject(const ProducerInput &input,const CamSourcePaths &paths) {
    CamProject p; p.id="codec-actual"; p.parts={input.part}; p.layers=input.layers;
    auto &part=p.parts[0]; part.sectionKey="codec-section";
    CamResult r; r.id="codec-result"; r.partIds={part.id}; r.sectionPartId=part.id;
    r.sectionKey=part.sectionKey; r.engineSignature="codec-test-v1"; r.inputStamps={paths.stamp};
    r.stock=ResultStock{"stock",2,1000,2,20,part.profile.lengthMm};
    ResultPlacement placement{"placement",part.id,{},part.profile.lengthMm,0,0};
    for(const auto &c:part.contours)if(c.enabled) {
        placement.contourIds.push_back(c.ref.localId); r.order.push_back({placement.id,c.ref});
    }
    r.placementItems={placement}; p.results={r}; return p;
}
void assertCodecConsumer(const ProducerInput &input,const CamSourcePaths &paths) {
    const auto p=resultProject(input,paths);
    const auto job=assembleCamJob(p,JobPreviewScope::Current,p.results[0].id,{}, {paths});
    ASSERT_TRUE(job.isOk())<<job.error().message;
    const auto decoded=io::decodeCamJob(io::encodeCamJob({job.value(),{}}));
    const auto before=evaluateCamJob(job.value(),100000),after=evaluateCamJob(decoded.job,100000);
    ASSERT_TRUE(before.isOk()); ASSERT_TRUE(after.isOk()); ASSERT_EQ(before.value().size(),after.value().size());
    for(std::size_t i=0;i<before.value().size();++i) {
        EXPECT_NEAR((before.value()[i].position-after.value()[i].position).length(),0,tol::roundTrip);
        EXPECT_NEAR((before.value()[i].normal-after.value()[i].normal).length(),0,tol::parallel);
        EXPECT_EQ(before.value()[i].repeatIndex,after.value()[i].repeatIndex);
    }
    EXPECT_EQ(decoded.job.sources[0].sourceDigest,paths.sourceDigest);
    for(std::size_t p=0;p<paths.paths.size();++p) {
        const auto &expected=paths.paths[p].segments;
        const auto &actual=decoded.job.paths[0].paths[p].segments;
        ASSERT_EQ(expected.size(),actual.size());
        for(std::size_t s=0;s<expected.size();++s) {
            EXPECT_EQ(actual[s].curve.index(),expected[s].curve.index());
            EXPECT_EQ(start(actual[s].curve).face,start(expected[s].curve).face);
            EXPECT_EQ(end(actual[s].curve).normalLocal,end(expected[s].curve).normalLocal);
        }
    }
}
}
TEST(CamJobActual, ImportedDxfAfterDiskOpenKeepsAnalyticArcsThroughCodec) {
    DocumentController c; auto &profile=c.docMutable().profile;
    profile.outerRadius=25; profile.width=60; profile.height=40; profile.length=200; profile.wallThickness=2;
    const auto prepared=c.prepareDxf("tests/fixtures/ltcp/g4-line-arc-circle.dxf"); ASSERT_TRUE(prepared.success);
    ASSERT_TRUE(c.commitImport(prepared,{}));
    QTemporaryDir dir; io::QtAtomicFileStore store; QString error;
    ASSERT_TRUE(c.saveProject(dir.filePath("source.ltcp"),store,&error))<<error.toStdString();
    DocumentController reopened; ASSERT_TRUE(reopened.openProject(dir.filePath("source.ltcp"),store,&error));
    const auto input=captured(reopened); const auto paths=produceCamPaths(input.part,input.layers,input.curves,0);
    ASSERT_TRUE(paths.isOk())<<paths.error().message;
    bool arc=false; for(const auto &p:paths.value().paths)for(const auto &s:p.segments)arc|=std::holds_alternative<ChartArc>(s.curve);
    ASSERT_TRUE(arc); ASSERT_TRUE(paths.value().sourceDigest);
    assertCodecConsumer(input,paths.value());
}
TEST(CamJobWave2A, GapAndMoveReverseOnlyReachConsumerWithVerticalNormals) {
    DocumentController c;auto &profile=c.docMutable().profile;profile.outerRadius=25;profile.length=200;profile.wallThickness=2;
    const auto source=c.prepareDxf("tests/fixtures/ltcp/g4-line-arc-circle.dxf");ASSERT_TRUE(source.success);ASSERT_TRUE(c.commitImport(source,{}));
    for(int mode=0;mode<4;++mode) {
        auto input=captured(c);
        for(const auto &contour:input.part.contours) {
            if(contour.kind!=ContourKind::Hole)continue;
            auto &i=input.part.craft.contours[contour.ref.localId];
            if(mode<2){i.start=StartIntent{};i.start->closureMode=mode==0?ClosureMode::Gap:ClosureMode::Overcut;i.start->closureLengthMm=1;}
            else if(mode==2)i.move=MoveIntent{1,0};
            else i.reverse=ReverseIntent{true,{}};
        }
        const auto raw=produceCamPaths(input.part,input.layers,input.curves,0);ASSERT_TRUE(raw.isOk());
        const auto paths=applyCamCraft(input.part,raw.value());ASSERT_TRUE(paths.isOk())<<paths.error().message;
        const auto p=resultProject(input,paths.value());
        const auto job=assembleCamJob(p,JobPreviewScope::Current,p.results[0].id,{}, {paths.value()});ASSERT_TRUE(job.isOk())<<job.error().message;
        const auto out=evaluateCamJob(job.value(),100000);ASSERT_TRUE(out.isOk())<<out.error().message;
        for(const auto &point:out.value()){EXPECT_LT(std::abs(point.normal.x),1e-9);EXPECT_NEAR(point.normal.length(),1,1e-6);}
    }
}
TEST(CamJobActual, SharpSquareAndRectangleFacesSurviveProducerCodecConsumer) {
    for(const auto kind:{CamProfileKind::Square,CamProfileKind::Rectangle}) {
        DocumentController seed; ASSERT_TRUE(seed.createCircle(50,200,2));
        auto file=seed.captureProject(); auto &part=file.project.parts[0];
        part.profile=rectangleProfile(); part.profile.kind=kind;
        if(kind==CamProfileKind::Square)part.profile.heightMm=60;
        TubeProfile profile; profile.type=kind==CamProfileKind::Square?ProfileType::Square:ProfileType::Rectangular;
        profile.width=part.profile.widthMm; profile.height=part.profile.heightMm;
        profile.length=200; profile.wallThickness=2; part.sectionKey=stockSectionKey(profile);
        const auto reconstructed=reconstructPortableProject(file);
        const auto curves=sourceCurveSnapshot(reconstructed.library[0],reconstructed.layerProject.parts[0]);
        ASSERT_TRUE(curves.isOk());
        ProducerInput input{part,file.project.layers,curves.value()};
        const auto paths=produceCamPaths(part,input.layers,input.curves,0); ASSERT_TRUE(paths.isOk());
        assertCodecConsumer(input,paths.value());
    }
}

TEST(CamJobWave1A, MiterEnvelopeIsPlacementSpanAndConsumerKeepsVerticalHead) {
    PartDrawSpec s;s.profile.type=ProfileType::Ellipse;s.profile.width=60;s.profile.height=30;
    s.profile.wallThickness=2;s.profile.length=200;s.beginMiterDeg=45;s.endMiterDeg=30;
    const auto in=wave1aInput(s);const auto raw=produceCamPaths(in.part,in.layers,in.curves,0);
    ASSERT_TRUE(raw.isOk())<<raw.error().message;
    auto project=resultProject(in,raw.value());const double span=axialEnvelopeMaxMm(in.part.profile);
    project.results[0].stock->usedSpanMm=span;project.results[0].placementItems[0].lengthMm=span;
    const auto job=assembleCamJob(project,JobPreviewScope::Current,project.results[0].id,{}, {raw.value()});
    ASSERT_TRUE(job.isOk())<<job.error().message;
    const auto points=evaluateCamJob(job.value(),100000);ASSERT_TRUE(points.isOk())<<points.error().message;
    ASSERT_FALSE(points.value().empty());
    for(const auto &p:points.value()) {EXPECT_DOUBLE_EQ(p.normal.x,0);EXPECT_NEAR(p.normal.length(),1,tol::unitNormal);}
    project.results[0].stock->usedSpanMm=200;project.results[0].placementItems[0].lengthMm=200;
    EXPECT_THROW(validateCamProject(project),CamProjectError);
}

TEST(CamJobWave3A, AP05WrappingPartCreation) {
    Vec2 dxfSize{};
    QString error;
    EXPECT_FALSE(measureWrappingDxfBounds("", 0.0, &dxfSize, &error));
    EXPECT_EQ(error, "File does not exist.");
    error.clear();
    EXPECT_FALSE(measureWrappingDxfBounds("tests/fixtures/ltcp/missing-file.dxf", 0.0, &dxfSize, &error));
    EXPECT_EQ(error, "File does not exist.");

    ASSERT_TRUE(measureWrappingDxfBounds("tests/fixtures/ltcp/triangle-cut.dxf", 0.0, &dxfSize, &error))
        << error.toStdString();
    EXPECT_NEAR(dxfSize.x, 10.0, tol::coincident);
    EXPECT_NEAR(dxfSize.y, 8.0, tol::coincident);

    ASSERT_TRUE(measureWrappingDxfBounds("tests/fixtures/ltcp/triangle-cut.dxf", 90.0, &dxfSize, &error))
        << error.toStdString();
    EXPECT_NEAR(dxfSize.x, 8.0, tol::coincident);
    EXPECT_NEAR(dxfSize.y, 10.0, tol::coincident);

    DocumentController c;
    WrappingPartSpec missingSpec;
    missingSpec.sectionProfile.type = ProfileType::Rectangular;
    missingSpec.sectionProfile.width = 90.0;
    missingSpec.sectionProfile.height = 50.0;
    missingSpec.sectionProfile.cornerRadius = 5.0;
    missingSpec.sectionProfile.wallThickness = 2.0;
    missingSpec.dxfPath = "";
    EXPECT_FALSE(c.createWrappingPart(missingSpec, &error));
    EXPECT_EQ(error, "File does not exist.");
    EXPECT_TRUE(c.doc().library.empty());
    EXPECT_EQ(c.layerProject().contentRevision, 0u);

    missingSpec.dxfPath = "tests/fixtures/ltcp/nonexistent-wrap.dxf";
    error.clear();
    EXPECT_FALSE(c.createWrappingPart(missingSpec, &error));
    EXPECT_EQ(error, "File does not exist.");
    EXPECT_TRUE(c.doc().library.empty());

    // Open profile must be rejected
    WrappingPartSpec openSpec = missingSpec;
    openSpec.sectionProfile.type = ProfileType::Angle;
    openSpec.sectionProfile.width = 60.0;
    openSpec.sectionProfile.height = 40.0;
    openSpec.sectionProfile.cornerRadius = 0.0;
    openSpec.sectionProfile.wallThickness = 4.0;
    openSpec.dxfPath = "tests/fixtures/ltcp/triangle-cut.dxf";
    EXPECT_FALSE(c.createWrappingPart(openSpec, &error));
    EXPECT_TRUE(c.doc().library.empty());

    // Invalid Stadium (W <= H or wrong cornerRadius) must be rejected
    WrappingPartSpec badStadium = missingSpec;
    badStadium.sectionProfile.type = ProfileType::Stadium;
    badStadium.sectionProfile.width = 50.0;
    badStadium.sectionProfile.height = 50.0;
    badStadium.sectionProfile.cornerRadius = 25.0;
    badStadium.dxfPath = "tests/fixtures/ltcp/triangle-cut.dxf";
    EXPECT_FALSE(c.createWrappingPart(badStadium, &error));
    badStadium.sectionProfile.width = 80.0;
    badStadium.sectionProfile.height = 40.0;
    badStadium.sectionProfile.cornerRadius = 5.0;
    EXPECT_FALSE(c.createWrappingPart(badStadium, &error));
    EXPECT_TRUE(c.doc().library.empty());

    // Rectangle 90x50 R5 t2 + triangle-cut.dxf (10x8), left=10, right=10, rot=0 -> L = 30.0
    WrappingPartSpec rectSpec;
    rectSpec.sectionProfile.type = ProfileType::Rectangular;
    rectSpec.sectionProfile.width = 90.0;
    rectSpec.sectionProfile.height = 50.0;
    rectSpec.sectionProfile.cornerRadius = 5.0;
    rectSpec.sectionProfile.wallThickness = 2.0;
    rectSpec.dxfPath = "tests/fixtures/ltcp/triangle-cut.dxf";
    rectSpec.rotateAngleDeg = 0.0;
    rectSpec.wrapStartingMm = 0.0;
    rectSpec.leftDistanceMm = 10.0;
    rectSpec.rightDistanceMm = 10.0;

    ASSERT_TRUE(c.createWrappingPart(rectSpec, &error)) << error.toStdString();
    ASSERT_EQ(c.doc().library.size(), 1u);
    const std::string partId = c.layerWorkspace().partId;
    EXPECT_NEAR(c.doc().profile.length, 30.0, tol::coincident);
    EXPECT_TRUE(c.doc().importedGeom.isDXF());
    EXPECT_TRUE(c.doc().importedGeom.hasEndCutoffs);
    ASSERT_EQ(c.doc().features.features.size(), 3u);
    ASSERT_EQ(c.layerProject().parts.front().contours.size(), 3u);

    const auto &contours = c.layerProject().parts.front().contours;
    EXPECT_EQ(contours[0].localId, "1");
    EXPECT_EQ(contours[0].kind, ContourKind::Cutoff);
    EXPECT_EQ(contours[0].cutoffEnd, CutoffEnd::Start);
    EXPECT_TRUE(contours[0].planar);
    EXPECT_TRUE(contours[0].closed);
    EXPECT_EQ(contours[0].layerId, layerId(1));

    EXPECT_EQ(contours[1].localId, "2");
    EXPECT_EQ(contours[1].kind, ContourKind::Hole);
    EXPECT_EQ(contours[1].cutoffEnd, CutoffEnd::Unknown);
    EXPECT_TRUE(contours[1].closed);
    EXPECT_EQ(contours[1].layerId, layerId(1));

    EXPECT_EQ(contours[2].localId, "3");
    EXPECT_EQ(contours[2].kind, ContourKind::Cutoff);
    EXPECT_EQ(contours[2].cutoffEnd, CutoffEnd::End);
    EXPECT_TRUE(contours[2].planar);
    EXPECT_TRUE(contours[2].closed);
    EXPECT_EQ(contours[2].layerId, layerId(1));

    EXPECT_GE(c.doc().features.features[0].boundary3D.points.size(), 3u);
    EXPECT_GE(c.doc().features.features[2].boundary3D.points.size(), 3u);
    for (const auto &pt : c.doc().features.features[1].boundary3D.points) {
        EXPECT_GE(pt.x, 10.0 - tol::roundTrip);
        EXPECT_LE(pt.x, 20.0 + tol::roundTrip);
    }

    ASSERT_TRUE(c.compileCamPaths(partId, &error)) << error.toStdString();
    ASSERT_NE(c.camPaths(partId), nullptr);
    EXPECT_EQ(c.camPaths(partId)->paths.size(), 3u);

    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 1000.0, 2.0, 0.0, &error)) << error.toStdString();
    ASSERT_EQ(c.layerProject().results.size(), 1u);
    const std::string resId = c.layerProject().results.front().id;
    std::string sceneErr;
    ASSERT_TRUE(buildResultScene(c.doc(), resId, &sceneErr)) << sceneErr;

    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    io::QtAtomicFileStore store;
    auto preparedJob = c.prepareJobExport(ResultScope::All, QString::fromStdString(resId), {}, &error);
    ASSERT_NE(preparedJob, nullptr) << error.toStdString();
    const QString jobPath = dir.filePath("ap05-rect.ltcp");
    ASSERT_TRUE(c.writeJobExport(preparedJob, jobPath, store, &error)) << error.toStdString();
    const auto decoded = io::readCamJobFile(store, std::filesystem::path(jobPath.toStdWString()));
    const auto evaluated = evaluateCamJob(decoded.job, 100000);
    ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
    ASSERT_FALSE(evaluated.value().empty());
    for (const auto &pt : evaluated.value()) {
        EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        EXPECT_NEAR(pt.normal.length(), 1.0, 1e-6);
    }

    // Undo / Redo across nest and wrapping part creation
    ASSERT_TRUE(c.undo(&error)) << error.toStdString();
    EXPECT_TRUE(c.layerProject().results.empty());
    ASSERT_EQ(c.doc().library.size(), 1u);
    ASSERT_TRUE(c.undo(&error)) << error.toStdString();
    EXPECT_TRUE(c.doc().library.empty());
    ASSERT_TRUE(c.redo(&error)) << error.toStdString();
    ASSERT_EQ(c.doc().library.size(), 1u);
    EXPECT_NEAR(c.doc().profile.length, 30.0, tol::coincident);
    EXPECT_EQ(c.doc().features.features.size(), 3u);
    ASSERT_TRUE(c.redo(&error)) << error.toStdString();
    EXPECT_EQ(c.layerProject().results.size(), 1u);

    // Rotated 90 deg: axial span becomes 8.0 -> length = 10 + 8 + 10 = 28.0
    DocumentController rotCtrl;
    WrappingPartSpec rotSpec = rectSpec;
    rotSpec.rotateAngleDeg = 90.0;
    ASSERT_TRUE(rotCtrl.createWrappingPart(rotSpec, &error)) << error.toStdString();
    EXPECT_NEAR(rotCtrl.doc().profile.length, 28.0, tol::coincident);
    for (const auto &pt : rotCtrl.doc().features.features[1].boundary3D.points) {
        EXPECT_GE(pt.x, 10.0 - tol::roundTrip);
        EXPECT_LE(pt.x, 18.0 + tol::roundTrip);
    }

    // Mark/Engrave layer binding check using cv-hole-mark.dxf
    DocumentController markCtrl;
    WrappingPartSpec markSpec = rectSpec;
    markSpec.dxfPath = "tests/fixtures/ltcp/cv-hole-mark.dxf";
    ASSERT_TRUE(markCtrl.createWrappingPart(markSpec, &error)) << error.toStdString();
    const auto &markContours = markCtrl.layerProject().parts.front().contours;
    ASSERT_EQ(markContours.size(), 4u);
    EXPECT_EQ(markContours[0].kind, ContourKind::Cutoff);
    EXPECT_EQ(markContours[0].layerId, layerId(1));
    EXPECT_EQ(markContours[1].kind, ContourKind::Hole);
    EXPECT_EQ(markContours[1].layerId, layerId(1));
    EXPECT_EQ(markContours[2].kind, ContourKind::Mark);
    EXPECT_EQ(markContours[2].layerId, layerId(8));
    EXPECT_EQ(markContours[3].kind, ContourKind::Cutoff);
    EXPECT_EQ(markContours[3].layerId, layerId(1));

    // All 5 closed profiles (including sharp Square r=0 and rounded Square r=5)
    std::vector<TubeProfile> closedProfiles;
    {
        TubeProfile p; p.type = ProfileType::Round; p.outerRadius = 25.0; p.wallThickness = 2.0;
        closedProfiles.push_back(p);
    }
    {
        TubeProfile p; p.type = ProfileType::Square; p.width = 60.0; p.height = 60.0; p.cornerRadius = 0.0; p.wallThickness = 2.0;
        closedProfiles.push_back(p);
    }
    {
        TubeProfile p; p.type = ProfileType::Square; p.width = 60.0; p.height = 60.0; p.cornerRadius = 5.0; p.wallThickness = 2.0;
        closedProfiles.push_back(p);
    }
    {
        TubeProfile p; p.type = ProfileType::Rectangular; p.width = 90.0; p.height = 50.0; p.cornerRadius = 5.0; p.wallThickness = 2.0;
        closedProfiles.push_back(p);
    }
    {
        TubeProfile p; p.type = ProfileType::Ellipse; p.width = 70.0; p.height = 40.0; p.cornerRadius = 0.0; p.wallThickness = 2.0;
        closedProfiles.push_back(p);
    }
    {
        TubeProfile p; p.type = ProfileType::Stadium; p.width = 80.0; p.height = 40.0; p.cornerRadius = 20.0; p.wallThickness = 2.0;
        closedProfiles.push_back(p);
    }

    for (std::size_t idx = 0; idx < closedProfiles.size(); ++idx) {
        SCOPED_TRACE("Profile index " + std::to_string(idx));
        DocumentController pc;
        WrappingPartSpec ws;
        ws.sectionProfile = closedProfiles[idx];
        ws.dxfPath = "tests/fixtures/ltcp/triangle-cut.dxf";
        ws.rotateAngleDeg = 0.0;
        ws.wrapStartingMm = 0.0;
        ws.leftDistanceMm = 10.0;
        ws.rightDistanceMm = 10.0;
        ASSERT_TRUE(pc.createWrappingPart(ws, &error)) << error.toStdString();
        const std::string pid = pc.layerWorkspace().partId;
        ASSERT_TRUE(pc.compileCamPaths(pid, &error)) << error.toStdString();
        ASSERT_TRUE(pc.autoNest(NestScope::All, {}, 1000.0, 2.0, 0.0, &error)) << error.toStdString();
        const std::string rid = pc.layerProject().results.front().id;
        auto job = pc.prepareJobExport(ResultScope::All, QString::fromStdString(rid), {}, &error);
        ASSERT_NE(job, nullptr) << error.toStdString();
        const QString outPath = dir.filePath(QString("ap05-prof-%1.ltcp").arg(idx));
        ASSERT_TRUE(pc.writeJobExport(job, outPath, store, &error)) << error.toStdString();
        const auto dec = io::readCamJobFile(store, std::filesystem::path(outPath.toStdWString()));
        const auto pts = evaluateCamJob(dec.job, 100000);
        ASSERT_TRUE(pts.isOk()) << pts.error().message;
        ASSERT_FALSE(pts.value().empty());
        for (const auto &pt : pts.value()) {
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
            EXPECT_NEAR(pt.normal.length(), 1.0, 1e-6);
        }
    }
}

TEST(CamJobWave3A, SmartDrawCreateAndReEditController) {
    DocumentController c;
    QString error;

    PartDrawSpec spec;
    spec.profile.type = ProfileType::Rectangular;
    spec.profile.width = 60.0;
    spec.profile.height = 40.0;
    spec.profile.cornerRadius = 3.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 160.0;

    SmartBranchHole cutBranch;
    cutBranch.shape = BranchShapeKind::Circle;
    cutBranch.diameterMm = 14.0;
    cutBranch.throughAll = false;
    cutBranch.extrusionLengthMm = 6.0;
    cutBranch.xMm = 45.0;
    spec.smartFeatures.push_back({"feat-1", "Branch Cut", false, cutBranch});

    SmartBranchHole markBranch;
    markBranch.shape = BranchShapeKind::Rectangle;
    markBranch.widthMm = 16.0;
    markBranch.heightMm = 10.0;
    markBranch.throughAll = false;
    markBranch.extrusionLengthMm = 6.0;
    markBranch.isMark = true;
    markBranch.xMm = 110.0;
    spec.smartFeatures.push_back({"feat-2", "Branch Mark", false, markBranch});

    ASSERT_TRUE(c.createSmartDrawnPart(spec, &error)) << error.toStdString();
    ASSERT_EQ(c.doc().library.size(), 1u);
    const std::string partId = c.layerWorkspace().partId;
    ASSERT_TRUE(c.doc().importedGeom.drawSpec.has_value());
    EXPECT_TRUE(c.doc().importedGeom.drawSpec->authoredInSmartDraw);

    const auto &initialPart = c.layerProject().parts.front();
    ASSERT_EQ(initialPart.contours.size(), 4u);
    int markCount = 0;
    std::string markLocalId;
    for (const auto &binding : initialPart.contours) {
        if (binding.kind == ContourKind::Mark) {
            ++markCount;
            markLocalId = binding.localId;
            EXPECT_EQ(binding.layerId, layerId(8));
        } else {
            EXPECT_EQ(binding.layerId, layerId(1));
        }
    }
    EXPECT_EQ(markCount, 1);

    const auto paths = c.camPaths(partId);
    ASSERT_NE(paths, nullptr);
    bool foundMarkEngrave = false;
    for (const auto &cp : paths->paths) {
        if (cp.contour.localId == markLocalId) {
            EXPECT_EQ(cp.intent, LayerIntent::Engrave);
            for (const auto &seg : cp.segments) {
                EXPECT_EQ(seg.role, CamPathRole::Engrave);
                EXPECT_LT(std::abs(start(seg.curve).normalLocal.x), 1e-9);
                EXPECT_LT(std::abs(end(seg.curve).normalLocal.x), 1e-9);
            }
            foundMarkEngrave = true;
        }
    }
    EXPECT_TRUE(foundMarkEngrave);

    ASSERT_TRUE(c.setPartDemand(partId, 3));
    ASSERT_TRUE(c.autoNest(NestScope::All, {}, 1000.0, 2.0, 0.0, &error)) << error.toStdString();
    ASSERT_EQ(c.layerProject().results.size(), 1u);
    const std::string resultId = c.layerProject().results.front().id;
    EXPECT_TRUE(c.layerProject().results.front().stale.empty());

    // Build updated spec: add SharpVGroove + PlaneCut (shortening length) + ArcEnd, and remove/keep features
    PartDrawSpec updatedSpec = spec;
    SmartSharpVGroove vgroove;
    vgroove.xMm = 80.0;
    vgroove.vAngleDeg = 90.0;
    vgroove.bottomClearanceMm = 1.0;
    updatedSpec.smartFeatures.push_back({"feat-3", "V-Groove", false, vgroove});

    SmartArcEnd arcEnd;
    arcEnd.rightEnd = true;
    arcEnd.radiusMm = 25.0;
    arcEnd.penetrationMm = 15.0;
    updatedSpec.smartFeatures.push_back({"feat-4", "Arc End", false, arcEnd});

    SmartPlaneCut leftTrim;
    leftTrim.xMm = 10.0;
    leftTrim.rzDeg = 0.0;
    leftTrim.cutLeftSide = true;
    updatedSpec.smartFeatures.push_back({"feat-5", "Left Trim", false, leftTrim});

    // Lock result -> updateSmartDrawnPart must reject with "locked" and zero mutation
    ASSERT_TRUE(c.setResultLocked(resultId, true, &error)) << error.toStdString();
    const auto lockedRev = c.layerProject().contentRevision;
    const auto lockedEpoch = c.layerProject().parts.front().epoch;
    const auto lockedGeomRev = c.doc().library.front().geometryRevision;
    EXPECT_FALSE(c.updateSmartDrawnPart(partId, updatedSpec, &error));
    EXPECT_TRUE(error.contains("locked", Qt::CaseInsensitive)) << error.toStdString();
    EXPECT_EQ(c.layerProject().contentRevision, lockedRev);
    EXPECT_EQ(c.layerProject().parts.front().epoch, lockedEpoch);
    EXPECT_EQ(c.doc().library.front().geometryRevision, lockedGeomRev);
    EXPECT_EQ(c.doc().library.front().geometry.drawSpec->smartFeatures.size(), 2u);

    // Unlock result -> invalid spec still leaves zero mutation
    ASSERT_TRUE(c.setResultLocked(resultId, false, &error)) << error.toStdString();
    PartDrawSpec badSpec = updatedSpec;
    std::get<SmartBranchHole>(badSpec.smartFeatures[0].data).diameterMm = -5.0;
    const auto unlockedRev = c.layerProject().contentRevision;
    EXPECT_FALSE(c.updateSmartDrawnPart(partId, badSpec, &error));
    EXPECT_EQ(c.layerProject().contentRevision, unlockedRev);

    // Valid updateSmartDrawnPart succeeds in-place
    const std::string originalName = c.doc().library.front().name;
    ASSERT_TRUE(c.updateSmartDrawnPart(partId, updatedSpec, &error)) << error.toStdString();
    EXPECT_EQ(c.doc().library.size(), 1u);
    EXPECT_EQ(c.doc().library.front().id, partId);
    EXPECT_EQ(c.doc().library.front().demand, 3);
    EXPECT_EQ(c.doc().library.front().name, originalName);
    EXPECT_EQ(c.layerProject().parts.front().epoch, lockedEpoch + 1);
    EXPECT_EQ(c.doc().library.front().geometryRevision, lockedGeomRev + 1);
    EXPECT_LT(c.doc().profile.length, 160.0 - 5.0);
    EXPECT_TRUE(c.layerProject().results.front().stale.contains("GeometryChanged"));
    ASSERT_TRUE(c.compileCamPaths(partId, &error)) << error.toStdString();
    ASSERT_NE(c.camPaths(partId), nullptr);

    // Undo restores prior geometry AND fresh Result
    ASSERT_TRUE(c.undo(&error)) << error.toStdString();
    EXPECT_EQ(c.doc().library.front().id, partId);
    EXPECT_EQ(c.doc().library.front().demand, 3);
    EXPECT_EQ(c.layerProject().parts.front().epoch, lockedEpoch);
    EXPECT_NEAR(c.doc().profile.length, 160.0, tol::gapClose);
    EXPECT_EQ(c.doc().library.front().geometry.drawSpec->smartFeatures.size(), 2u);
    EXPECT_TRUE(c.layerProject().results.front().stale.empty());
    ASSERT_NE(c.camPaths(partId), nullptr);

    // Redo reapplies updated geometry AND stale Result
    ASSERT_TRUE(c.redo(&error)) << error.toStdString();
    EXPECT_EQ(c.layerProject().parts.front().epoch, lockedEpoch + 1);
    EXPECT_LT(c.doc().profile.length, 160.0 - 5.0);
    EXPECT_EQ(c.doc().library.front().geometry.drawSpec->smartFeatures.size(), 5u);
    EXPECT_TRUE(c.layerProject().results.front().stale.contains("GeometryChanged"));
    ASSERT_TRUE(c.compileCamPaths(partId, &error)) << error.toStdString();
    ASSERT_NE(c.camPaths(partId), nullptr);
}
