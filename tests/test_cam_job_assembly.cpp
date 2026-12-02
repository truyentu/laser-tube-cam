#include "g4_job_fixture.h"
#include <gtest/gtest.h>
using namespace ltc;
using namespace ltc::g4jobtest;

TEST(CamJob, CurrentCheckedAllIndependent) {
    auto f=fixture(); auto b=f.project.results[0]; b.id="result-b";
    f.project.results.push_back(b);
    auto current=assembleCamJob(f.project,JobPreviewScope::Current,b.id,{"result-a"},f.paths);
    ASSERT_TRUE(current.isOk()); ASSERT_EQ(current.value().results.size(),1u);
    EXPECT_EQ(current.value().results[0].id,b.id);
    auto checked=assembleCamJob(f.project,JobPreviewScope::Checked,b.id,{"result-a","result-a"},f.paths);
    ASSERT_TRUE(checked.isOk()); EXPECT_EQ(checked.value().results[0].id,"result-a");
    auto all=assemble(f); ASSERT_TRUE(all.isOk()); ASSERT_EQ(all.value().results.size(),2u);
    EXPECT_EQ(all.value().results[1].id,b.id);
    f.project.results[0].staleReasons={"GeometryChanged"};
    EXPECT_TRUE(assembleCamJob(f.project,JobPreviewScope::Current,b.id,{},f.paths).isOk());
    EXPECT_TRUE(assemble(f).isErr());
    EXPECT_TRUE(assembleCamJob(f.project,JobPreviewScope::Checked,b.id,{},f.paths).isErr());
    EXPECT_TRUE(assembleCamJob(f.project,JobPreviewScope::Current,"missing",{},f.paths).isErr());
}
TEST(CamJob, SameLocalIdDifferentParts) {
    auto f=fixture(); secondSource(f); auto j=assemble(f);
    ASSERT_TRUE(j.isOk()) << j.error().message;
    ASSERT_EQ(j.value().paths.size(),2u);
    EXPECT_EQ(j.value().paths[0].paths[0].contour.localId,"1");
    EXPECT_EQ(j.value().paths[1].paths[0].contour.localId,"1");
    EXPECT_NE(j.value().paths[0].partId,j.value().paths[1].partId);
}
TEST(CamJob, OrderIsPermutation) {
    auto f=fixture(); EXPECT_TRUE(assemble(f).isOk());
    f.project.results[0].order.pop_back(); EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.project.results[0].order[1]=f.project.results[0].order[0];
    EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.project.results[0].placementItems[0].contourIds.clear();
    f.project.results[0].order.pop_back(); EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.project.parts[0].contours[0].enabled=false;
    EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.project.results[0].order[0].contour.partId="other";
    EXPECT_TRUE(assemble(f).isErr());
}
TEST(CamJob, RejectsStaleMissingPath) {
    auto f=fixture(); f.paths.clear(); EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths[0].stamp.craftRevision++; EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths[0].stamp.demand++; EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths[0].profile.lengthMm++; EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths[0].layerRevision++; EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths[0].paths.clear(); EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths.push_back(f.paths[0]); EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths[0].producerSignature="fake"; EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths[0].paths[0].segments[0].sourceKey.clear(); EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths[0].paths[0].segments[0].curve=ChartLine{}; EXPECT_TRUE(assemble(f).isErr());
}
TEST(CamJob, AssignedLayerUnits) {
    auto f=fixture(); f.project.layers[0].suggested={123.,456.,7.};
    const auto j=assemble(f); ASSERT_TRUE(j.isOk()); ASSERT_EQ(j.value().layers.size(),1u);
    EXPECT_EQ(j.value().layers[0].suggested,f.project.layers[0].suggested);
    f.project.layers[0].suggested={}; const auto optional=assemble(f);
    ASSERT_TRUE(optional.isOk()); EXPECT_FALSE(optional.value().layers[0].suggested.powerW);
    f.project.layers[7].intent=LayerIntent::Engrave;
    f.project.parts[0].contours[0].layerId=layerId(8);
    f.paths[0].paths[0].intent=LayerIntent::Engrave;
    f.paths[0].paths[0].layerId=layerId(8);
    f.paths[0].paths[0].segments[0].role=CamPathRole::Engrave;
    EXPECT_TRUE(assemble(f).isOk()) << assemble(f).error().message;
    f.project.layers[7].suggested.pierceMs=1.; EXPECT_TRUE(assemble(f).isErr());
    f=fixture(); f.paths[0].paths[0].layerId=layerId(2); EXPECT_TRUE(assemble(f).isErr());
}
TEST(CamJob, SnapshotOnlyReferencedRecords) {
    auto f=fixture(); auto unused=f.project.parts[0]; unused.id="unused";
    unused.contours[0].ref.partId=unused.id; f.project.parts.push_back(unused);
    auto extra=f.paths[0]; extra.partId="unused"; f.paths.push_back(extra);
    auto j=assemble(f); ASSERT_TRUE(j.isOk()); EXPECT_EQ(j.value().sources.size(),1u);
    EXPECT_EQ(j.value().paths.size(),1u); EXPECT_EQ(j.value().layers.size(),1u);
    f.paths[0].paths[0].segments.clear(); EXPECT_FALSE(j.value().paths[0].paths[0].segments.empty());
}
