#include <gtest/gtest.h>
#include <core/source_curve.h>
#include <core/tolerances.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <import/ContourBuilder.h>
#include <import/DxfImportStage.h>
#include <import/SourceEntityCurves.h>
#include <pipeline/SourceGeometry.h>
#include <ui/DocumentController.h>
#include <io/QtAtomicFileStore.h>
#include <wrapping/DxfWrapStage.h>
#include <QFile>
#include <QTemporaryDir>
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

using namespace ltc;
namespace {
const QString closedDxf = "tests/fixtures/ltcp/g4-line-arc-circle.dxf";
const QString openDxf = "tests/fixtures/ltcp/g4-open-engrave.dxf";
const QString stepFile = "tests/fixtures/ltcp/g4-D50-t2-L200-hole.step";
void profile(DocumentController &c) {
    auto &p = c.docMutable().profile;
    p.outerRadius = 25; p.length = 200; p.wallThickness = 2;
}
void expectPoint(Vec2 actual, Vec2 expected) {
    EXPECT_NEAR(actual.x, expected.x, tol::roundTrip);
    EXPECT_NEAR(actual.y, expected.y, tol::roundTrip);
}
void rewrap(PreparedLayerImport &p) {
    auto mapper = GeometryFactory::createSurfaceMapper();
    mapper->setTubeProfile(p.source.profile);
    const auto wrapped = DxfWrapStage{}.execute(p.source.geometry, p.source.profile, *mapper);
    ASSERT_TRUE(wrapped.success) << wrapped.errorMessage;
    p.source.features = wrapped.features;
}
}

TEST(CamCurve, DxfArcSurvivesImportAndOpen) {
    DocumentController c; profile(c);
    const auto p = c.prepareDxf(closedDxf); ASSERT_TRUE(p.success);
    ASSERT_TRUE(c.commitImport(p, {}));
    const auto &first = c.doc().library[0].features.features[0].sourceCurves;
    ASSERT_EQ(first.curves.size(), 3u);
    ASSERT_TRUE(std::holds_alternative<SourceArc2D>(first.curves[0].geometry));
    const auto arc = std::get<SourceArc2D>(first.curves[0].geometry);
    expectPoint(arc.center, {20,30}); EXPECT_DOUBLE_EQ(arc.radiusMm, 5);
    EXPECT_DOUBLE_EQ(arc.sweepDeg, 90); EXPECT_EQ(first.curves[0].sourceKey, "dxf:A1");
    EXPECT_EQ(first.curves[0].layer, "CUT");
    QTemporaryDir dir; io::QtAtomicFileStore store; QString error;
    const auto path = dir.filePath("analytic.ltcp");
    ASSERT_TRUE(c.saveProject(path, store, &error)) << error.toStdString();
    DocumentController reopened;
    ASSERT_TRUE(reopened.openProject(path, store, &error)) << error.toStdString();
    const auto &after = reopened.doc().library[0].features.features[0].sourceCurves;
    EXPECT_EQ(after.contour, first.contour); EXPECT_EQ(after.sourceDigest, first.sourceDigest);
    ASSERT_EQ(after.curves.size(), 3u);
    EXPECT_DOUBLE_EQ(std::get<SourceArc2D>(after.curves[0].geometry).sweepDeg, 90);
    EXPECT_EQ(after.curves[0].sourceKey, "dxf:A1");
}

TEST(CamCurve, CircleRemainsOneCanonicalAnalyticPrimitive) {
    DocumentController c; profile(c);
    const auto p = c.prepareDxf(closedDxf); ASSERT_TRUE(p.success);
    ASSERT_EQ(p.source.features.features.size(), 2u);
    const auto &circle = p.source.features.features[1]; EXPECT_TRUE(circle.isClosed);
    ASSERT_EQ(circle.sourceCurves.curves.size(), 1u);
    const auto &arc = std::get<SourceArc2D>(circle.sourceCurves.curves[0].geometry);
    expectPoint(arc.center, {60,30}); expectPoint(arc.start, arc.end);
    EXPECT_DOUBLE_EQ(arc.radiusMm, 4); EXPECT_DOUBLE_EQ(arc.sweepDeg, 360);
}

TEST(CamCurve, TransformsCenterAndSweep) {
    DocumentController c; profile(c);
    auto p = c.prepareDxf(openDxf); ASSERT_TRUE(p.success);
    p.source.geometry.wrapAlignment = {100,10,90,2}; rewrap(p);
    const auto &curves = p.source.features.features[0].sourceCurves.curves;
    ASSERT_EQ(curves.size(), 1u);
    const auto &arc = std::get<SourceArc2D>(curves[0].geometry);
    expectPoint(arc.center, {40,50}); expectPoint(arc.start, {40,60}); expectPoint(arc.end, {30,50});
    EXPECT_DOUBLE_EQ(arc.radiusMm, 10); EXPECT_DOUBLE_EQ(arc.sweepDeg, 90);
    EXPECT_EQ(curves[0].sourceKey, "dxf:E1");
}

TEST(CamCurve, TilingHasQualifiedIdentity) {
    DocumentController c; profile(c);
    auto p = c.prepareDxf(closedDxf); ASSERT_TRUE(p.success);
    p.source.geometry.tiling = {true,70,2}; rewrap(p);
    const auto evidence = p.evidence; p.evidence.insert(p.evidence.end(), evidence.begin(), evidence.end());
    ASSERT_TRUE(c.commitImport(p, {}));
    const auto &source = c.doc().library[0]; const auto &binding = c.layerProject().parts[0];
    const auto snapshot = sourceCurveSnapshot(source, binding); ASSERT_TRUE(snapshot.isOk());
    ASSERT_EQ(snapshot.value().size(), 4u);
    std::set<ContourRef> refs;
    for (const auto &chain : snapshot.value()) {
        EXPECT_EQ(chain.contour.partId, source.id); EXPECT_EQ(chain.contour.epoch, binding.epoch);
        EXPECT_TRUE(refs.insert(chain.contour).second);
    }
    const auto &a = snapshot.value()[0].curves[0]; const auto &b = snapshot.value()[2].curves[0];
    EXPECT_EQ(a.sourceKey, b.sourceKey);
    EXPECT_NEAR(std::get<SourceArc2D>(b.geometry).center.x - std::get<SourceArc2D>(a.geometry).center.x, 70, tol::roundTrip);
}

TEST(CamCurve, DigestIsAcceptedBytesAndOriginalPathIsNotAuthority) {
    DocumentController c; profile(c);
    auto p = c.prepareDxf(openDxf); ASSERT_TRUE(p.success);
    p.source.geometry.originalFile = "Z:/missing/original.dxf";
    ASSERT_TRUE(c.commitImport(p, {}));
    const auto &source = c.doc().library[0];
    ASSERT_TRUE(source.acceptedAsset);
    ASSERT_FALSE(source.features.features[0].sourceCurves.curves.empty());
    EXPECT_EQ(source.features.features[0].sourceCurves.sourceDigest, io::sha256Hex(source.acceptedAsset->bytes));
    QTemporaryDir dir; io::QtAtomicFileStore store; QString error;
    ASSERT_TRUE(c.saveProject(dir.filePath("portable.ltcp"), store, &error));
    DocumentController reopened;
    ASSERT_TRUE(reopened.openProject(dir.filePath("portable.ltcp"), store, &error)) << error.toStdString();
    EXPECT_EQ(reopened.doc().library[0].features.features[0].sourceCurves.sourceDigest,
              source.features.features[0].sourceCurves.sourceDigest);
}

TEST(CamCurve, RejectsMixedSourceContour) {
    DocumentController c; profile(c);
    ASSERT_TRUE(c.commitImport(c.prepareDxf(closedDxf), {}));
    auto source = c.doc().library[0];
    source.features.features[0].sourceCurves.contour.partId = "another-part";
    const auto result = sourceCurveSnapshot(source, c.layerProject().parts[0]);
    ASSERT_TRUE(result.isErr()); EXPECT_EQ(result.error().code, CamPathIssue::InvalidIdentity);
}

TEST(CamCurve, SameLocalIdsInDifferentPartsAndEpochsStayQualified) {
    DocumentController c; profile(c);
    ASSERT_TRUE(c.commitImport(c.prepareDxf(openDxf), {}));
    ASSERT_TRUE(c.commitImport(c.prepareDxf(openDxf), {}));
    const auto &a = c.doc().library[0].features.features[0].sourceCurves.contour;
    const auto &b = c.doc().library[1].features.features[0].sourceCurves.contour;
    EXPECT_EQ(a.localId, b.localId); EXPECT_NE(a.partId, b.partId);
    auto stale = c.doc().library[0]; ++stale.features.features[0].sourceCurves.contour.epoch;
    EXPECT_TRUE(sourceCurveSnapshot(stale, c.layerProject().parts[0]).isErr());
}

TEST(CamCurve, ReversedArcKeepsSignedSweepAndEntityKey) {
    auto reader = GeometryFactory::createDxfReader();
    const auto parsed = reader->import(closedDxf.toStdWString()); ASSERT_TRUE(parsed.success);
    auto arc = parsed.entities[0]; auto line = parsed.entities[1]; auto closing = parsed.entities[2];
    std::reverse(line.points.begin(), line.points.end()); std::reverse(closing.points.begin(), closing.points.end());
    const auto built = ContourBuilder{}.buildContours({closing,line,arc});
    ASSERT_EQ(built.closedContours.size(), 1u);
    const auto &curves = built.closedContours[0].sourceCurves; ASSERT_EQ(curves.size(), 3u);
    const auto &reverse = std::get<SourceArc2D>(curves[2].geometry);
    EXPECT_DOUBLE_EQ(reverse.sweepDeg, -90); expectPoint(reverse.start, {20,35});
    EXPECT_EQ(curves[2].sourceKey, "dxf:A1");
}

TEST(CamCurve, StepUsesEmbeddedEdges) {
    DocumentController c; c.importStep(stepFile); ASSERT_EQ(c.doc().library.size(), 1u);
    const auto &source = c.doc().library[0];
    ASSERT_FALSE(source.features.features[0].sourceCurves.curves.empty());
    const auto digest = io::sha256Hex(source.acceptedAsset->bytes);
    QTemporaryDir dir; io::QtAtomicFileStore store; QString error;
    ASSERT_TRUE(c.saveProject(dir.filePath("step.ltcp"), store, &error));
    auto file = c.captureProject(); file.assets[0].originalName = "missing-original.step";
    io::writeAtomically(store, dir.filePath("step.ltcp").toStdWString(), io::encodeProject(file));
    DocumentController reopened; ASSERT_TRUE(reopened.openProject(dir.filePath("step.ltcp"), store, &error));
    const auto &restored = reopened.doc().library[0];
    EXPECT_TRUE(restored.geometry.originalFile.empty());
    for (const auto &f : restored.features.features) {
        const auto original=std::find_if(source.features.features.begin(),source.features.features.end(),
            [&](const auto &before){return before.id==f.id;});
        ASSERT_NE(original,source.features.features.end());
        EXPECT_EQ(f.sourceCurves.contour,original->sourceCurves.contour);
        ASSERT_EQ(f.sourceCurves.curves.size(),original->sourceCurves.curves.size());
        ASSERT_FALSE(f.sourceCurves.curves.empty()); EXPECT_EQ(f.sourceCurves.sourceDigest, digest);
        for (std::size_t i=0;i<f.sourceCurves.curves.size();++i) {
            const auto &edge=f.sourceCurves.curves[i];
            EXPECT_TRUE(edge.sourceKey.starts_with("occt:edge:"));
            EXPECT_TRUE(std::holds_alternative<SourceEdge3D>(edge.geometry));
            const auto &before=original->sourceCurves.curves[i]; EXPECT_EQ(edge.sourceKey,before.sourceKey);
            const auto &a=std::get<SourceEdge3D>(edge.geometry), &b=std::get<SourceEdge3D>(before.geometry);
            EXPECT_EQ(a.parameters,b.parameters); EXPECT_EQ(a.curveKind,b.curveKind);
            EXPECT_DOUBLE_EQ(a.approximationBoundMm,b.approximationBoundMm);
            ASSERT_EQ(a.samples.size(),b.samples.size());
            for(std::size_t j=0;j<a.samples.size();++j)
                EXPECT_LE((a.samples[j]-b.samples[j]).length(),tol::roundTrip);
        }
    }
}

TEST(CamCurve, StepSamplesMatchIndependentCylinderIntersection) {
    DocumentController c; c.importStep(stepFile); ASSERT_EQ(c.doc().library.size(), 1u);
    for (const auto &f : c.doc().library[0].features.features) {
        ASSERT_FALSE(f.sourceCurves.curves.empty());
        for (const auto &curve : f.sourceCurves.curves) {
            const auto &edge = std::get<SourceEdge3D>(curve.geometry);
            ASSERT_GE(edge.samples.size(), 2u); EXPECT_EQ(edge.parameters.size(), edge.samples.size());
            EXPECT_GT(edge.approximationBoundMm, 0); EXPECT_LE(edge.approximationBoundMm, tol::chordCut);
            for (std::size_t i = 0; i < edge.samples.size(); ++i) {
                const auto p = edge.samples[i];
                EXPECT_NEAR(std::hypot(p.y,p.z), 25, tol::roundTrip);
                EXPECT_NEAR(std::hypot(p.x-100,p.y), 5, tol::roundTrip);
                if (!i) continue;
                const auto previous = edge.samples[i-1];
                EXPECT_LE((p-previous).length(), tol::maxSegment + tol::roundTrip);
                const auto mid = (p+previous)*.5; const double t = std::atan2(mid.y,mid.x-100);
                const double y = 5*std::sin(t);
                const Vec3 oracle{100+5*std::cos(t),y,std::copysign(std::sqrt(625-y*y),mid.z)};
                EXPECT_LE((mid-oracle).length(), edge.approximationBoundMm + tol::roundTrip);
            }
        }
    }
}

TEST(CamCurve, ParametricEndsAreAnalyticAndDoNotInventAssetDigest) {
    DocumentController c; ASSERT_TRUE(c.createCircle(50,200,2));
    for (const auto &f : c.doc().library[0].features.features) {
        EXPECT_FALSE(f.sourceCurves.sourceDigest);
        ASSERT_EQ(f.sourceCurves.curves.size(), 1u);
        const auto &line = std::get<SourceLine2D>(f.sourceCurves.curves[0].geometry);
        EXPECT_NEAR(line.end.y-line.start.y, 50*std::acos(-1.), tol::roundTrip);
        EXPECT_EQ(f.sourceCurves.contour.localId, std::to_string(f.id));
    }
}

TEST(CamCurve, AnalyzerRejectsInvalidLoopAndSamplingLimits) {
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    const auto out = analyzer->sourceLoopEdges(-1, tol::chordCut, tol::maxSegment);
    ASSERT_TRUE(out.isErr()); EXPECT_EQ(out.error().code, CamPathIssue::InvalidGeometry);
    EXPECT_TRUE(analyzer->sourceLoopEdges(1, std::nan(""), tol::maxSegment).isErr());
    EXPECT_TRUE(analyzer->sourceLoopEdges(1, tol::chordCut, 0).isErr());
}

TEST(CamCurve, ImportedSnapshotRejectsMissingAcceptedBytesAndForgedDigest) {
    DocumentController c; profile(c); ASSERT_TRUE(c.commitImport(c.prepareDxf(openDxf), {}));
    const auto binding = c.layerProject().parts[0]; const auto original = c.doc().library[0];
    auto source = original;
    for (auto &f : source.features.features) f.sourceCurves.sourceDigest = std::string(64,'a');
    EXPECT_TRUE(sourceCurveSnapshot(source, binding).isErr());
    source = original; source.acceptedAsset->bytes[0] ^= 1;
    EXPECT_TRUE(sourceCurveSnapshot(source, binding).isErr());
    source = original; source.acceptedAsset.reset();
    for (auto &f : source.features.features) f.sourceCurves.sourceDigest.reset();
    EXPECT_TRUE(sourceCurveSnapshot(source, binding).isErr());
    source = original; source.acceptedAsset->bytes.clear();
    EXPECT_TRUE(sourceCurveSnapshot(source, binding).isErr());
}

TEST(CamCurve, UnsupportedDxfGeometryCannotBecomeAnAnalyticLine) {
    class Reader : public IDxfReader {
    public:
        DxfImportResult import(const std::filesystem::path &) override {
            DxfImportResult result; result.success=true;
            DxfEntity e; e.type=DxfEntityType::Spline; e.layer="ENGRAVE"; e.points={{0,0},{5,3},{10,0}};
            result.entities.push_back(e); result.layerMap[e.layer]=DxfLayerPurpose::Engrave; return result;
        }
        DxfLayerPurpose classifyLayer(const std::string &) override {return DxfLayerPurpose::Engrave;}
    } reader;
    const auto result = DxfImportStage{}.execute("unused.dxf",reader);
    EXPECT_FALSE(result.success);
    DxfEntity spline; spline.type=DxfEntityType::Spline; spline.points={{0,0},{5,3},{10,0}};
    EXPECT_TRUE(entitySourceCurves(spline,"spline").empty());
}

TEST(CamCurve, BulgedPolylineIsNotSilentlyConvertedToStraightSegments) {
    QTemporaryDir dir; QFile file(dir.filePath("bulge.dxf"));
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("0\nSECTION\n2\nENTITIES\n0\nLWPOLYLINE\n8\nENGRAVE\n10\n0\n20\n0\n42\n1\n10\n10\n20\n0\n0\nENDSEC\n0\nEOF\n");
    file.close();
    auto reader = GeometryFactory::createDxfReader();
    const auto result = DxfImportStage{}.execute(file.fileName().toStdWString(),*reader);
    EXPECT_FALSE(result.success);
}

TEST(CamCurve, TransformedTiledArcsSurvivePortableOpen) {
    DocumentController c; profile(c); auto p = c.prepareDxf(closedDxf); ASSERT_TRUE(p.success);
    p.source.geometry.wrapAlignment={100,10,90,2}; p.source.geometry.tiling={true,70,2}; rewrap(p);
    const auto evidence=p.evidence; p.evidence.insert(p.evidence.end(),evidence.begin(),evidence.end());
    ASSERT_TRUE(c.commitImport(p,{})); QTemporaryDir dir; io::QtAtomicFileStore store; QString error;
    const auto path=dir.filePath("transformed.ltcp"); ASSERT_TRUE(c.saveProject(path,store,&error));
    DocumentController reopened; ASSERT_TRUE(reopened.openProject(path,store,&error)) << error.toStdString();
    const auto &source=reopened.doc().library[0]; ASSERT_EQ(source.features.features.size(),4u);
    for (std::size_t i=0;i<4;++i) {
        const auto &after=source.features.features[i].sourceCurves;
        const auto &before=c.doc().library[0].features.features[i].sourceCurves;
        EXPECT_EQ(after.contour,before.contour); EXPECT_EQ(after.sourceDigest,before.sourceDigest);
        ASSERT_EQ(after.curves.size(),before.curves.size());
        for (std::size_t j=0;j<after.curves.size();++j) {
            EXPECT_EQ(after.curves[j].sourceKey,before.curves[j].sourceKey);
            EXPECT_EQ(after.curves[j].geometry.index(),before.curves[j].geometry.index());
        }
        const auto &arc=std::get<SourceArc2D>(after.curves[0].geometry);
        expectPoint(arc.center,i%2==0?Vec2{40+70.*(i/2),50}:Vec2{40+70.*(i/2),130});
        EXPECT_DOUBLE_EQ(arc.radiusMm,i%2==0?10:8);
    }
}

TEST(CamCurve, MixedRealDxfCannotSilentlyDropUnsupportedEntity) {
    QTemporaryDir dir; QFile file(dir.filePath("mixed.dxf"));
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("0\nSECTION\n2\nENTITIES\n0\nLINE\n8\nENGRAVE\n10\n0\n20\n0\n11\n10\n21\n0\n"
               "0\nSPLINE\n8\nENGRAVE\n10\n20\n20\n0\n10\n25\n20\n3\n10\n30\n20\n0\n0\nENDSEC\n0\nEOF\n");
    file.close(); auto reader=GeometryFactory::createDxfReader();
    const auto result=DxfImportStage{}.execute(file.fileName().toStdWString(),*reader);
    EXPECT_FALSE(result.success);
}

TEST(CamCurve, ClosedLinearPolylineKeepsItsClosingSourceSegment) {
    QTemporaryDir dir; QFile file(dir.filePath("closed.dxf"));
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write("0\nSECTION\n2\nENTITIES\n0\nLWPOLYLINE\n5\nP1\n8\nCUT\n70\n1\n"
               "10\n0\n20\n0\n10\n10\n20\n0\n10\n0\n20\n10\n0\nENDSEC\n0\nEOF\n");
    file.close(); auto reader=GeometryFactory::createDxfReader();
    const auto result=DxfImportStage{}.execute(file.fileName().toStdWString(),*reader);
    ASSERT_TRUE(result.success); ASSERT_EQ(result.cutContours.size(),1u);
    const auto &curves=result.cutContours[0].sourceCurves; ASSERT_EQ(curves.size(),3u);
    const auto &closing=std::get<SourceLine2D>(curves.back().geometry);
    expectPoint(closing.start,{0,10}); expectPoint(closing.end,{0,0});
    EXPECT_EQ(curves.back().sourceKey,"dxf:P1/segment:3");
}
