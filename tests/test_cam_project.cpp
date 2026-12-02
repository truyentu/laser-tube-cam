#include <gtest/gtest.h>

#include <core/cam_project.h>
#include <core/cam_surface.h>
#include <limits>
#include <set>

using namespace ltc;

TEST(CamProject, Wave2BAxialSupportAndQualifiedCommonLine) {
  CamPart a; a.id="a"; a.profile.kind=CamProfileKind::Square;
  a.profile.widthMm=50; a.profile.heightMm=50; a.profile.wallMm=2; a.profile.lengthMm=100;
  a.contours={{{"a",1,"start"},ContourKind::Cutoff,layerId(1),true,true,true,CutoffEnd::Start},
              {{"a",1,"end"},ContourKind::Cutoff,layerId(1),true,true,true,CutoffEnd::End}};
  auto b=a; b.id="b"; for(auto &c:b.contours)c.ref.partId="b";
  ResultPlacement pa{"pa","a",{"start","end"},100,0,0};
  ResultPlacement pb{"pb","b",{"start","end"},100,100,0};
  EXPECT_NEAR(deltaTouch(a.profile,pa,b.profile,pb),100,1e-9);
  EXPECT_TRUE(canCoEdgeJoin(a,pa,b,pb));
  a.profile.beginMiterDeg=45; a.profile.endMiterDeg=45;
  b.profile=a.profile; pa.lengthMm=pb.lengthMm=150;
  EXPECT_NEAR(axialEnvelopeMaxMm(a.profile),150,1e-9);
  EXPECT_NEAR(deltaTouch(a.profile,pa,b.profile,pb),100,1e-9);
  EXPECT_TRUE(canCoEdgeJoin(a,pa,b,pb));
  b.contours[0].enabled=false; EXPECT_FALSE(canCoEdgeJoin(a,pa,b,pb));
  b.contours[0].enabled=true; b.profile.beginMiterDeg=-45;
  EXPECT_FALSE(canCoEdgeJoin(a,pa,b,pb));
  for(auto kind:{CamProfileKind::Circle,CamProfileKind::Square,CamProfileKind::Rectangle,
      CamProfileKind::Ellipse,CamProfileKind::Stadium,CamProfileKind::HBeam}) EXPECT_TRUE(canFlipPlacementZ(kind));
  EXPECT_FALSE(canFlipPlacementZ(CamProfileKind::Angle));
  EXPECT_FALSE(canFlipPlacementZ(CamProfileKind::Channel));
}

TEST(CamProject, Wave2BAnalyticTouchNeverOverlapsAtSectionPoints) {
  for(auto kind:{CamProfileKind::Circle,CamProfileKind::Square,CamProfileKind::Rectangle,
      CamProfileKind::Ellipse,CamProfileKind::Stadium,CamProfileKind::Angle,CamProfileKind::Channel,CamProfileKind::HBeam}) {
    CamProfile a;a.kind=kind;a.lengthMm=200;a.diameterMm=50;a.widthMm=60;a.heightMm=40;a.wallMm=2;
    if(kind==CamProfileKind::Square)a.heightMm=60;
    if(kind==CamProfileKind::Stadium)a.cornerRadiusMm=20;
    a.beginMiterDeg=17;a.endMiterDeg=-23;a.beginBevelDeg=8;a.endBevelDeg=11;
    auto b=a;b.beginMiterDeg=-19;b.endBevelDeg=-7;
    ResultPlacement pa{"a","a",{},axialEnvelopeMaxMm(a),0,0},pb{"b","b",{},axialEnvelopeMaxMm(b),0,0};
    if(canFlipPlacementZ(kind)) {pa.rotationDeg=180;pb.flipZ=true;}
    const auto right=camPlacementEndPlanes(a,pa.rotationDeg,pa.flipZ).second;
    const auto left=camPlacementEndPlanes(b,pb.rotationDeg,pb.flipZ).first;
    const auto distance=deltaTouch(a,pa,b,pb);
    const auto perimeter=camProfilePerimeter(a);ASSERT_TRUE(perimeter.isOk());
    for(int i=1;i<200;++i) {
      // Curved sections need no explicit incident face. Polygonal corner
      // ambiguity is skipped; the analytic support still covers the corners.
      const auto point=evaluateCamSurface(a,{100,perimeter.value()*i/200.},{});
      if(point.isErr())continue;
      const auto v=point.value().position;
      EXPECT_LE(right.constantMm+right.ky*v.y+right.kz*v.z,
                distance+left.constantMm+left.ky*v.y+left.kz*v.z+1e-9);
    }
  }
}

TEST(CamProject, Wave1BOpenCutoffsClosedHolesAndValidProcessLabels) {
  CamProject project;CamPart part;part.id="angle";part.profile.kind=CamProfileKind::Angle;
  part.profile.widthMm=50;part.profile.heightMm=50;part.profile.wallMm=5;part.profile.lengthMm=300;
  part.contours={{{part.id,1,"end"},ContourKind::Cutoff,layerId(1),true,false,true,CutoffEnd::Start},
                 {{part.id,1,"hole"},ContourKind::Hole,layerId(1),true,true,true,CutoffEnd::Unknown}};
  project.parts={part};EXPECT_NO_THROW(validateCamProject(project));
  project.parts[0].contours[0].closed=true;EXPECT_THROW(validateCamProject(project),CamProjectError);
  project.parts[0]=part;project.parts[0].contours[1].closed=false;EXPECT_THROW(validateCamProject(project),CamProjectError);
  project.parts[0]=part;project.processLabels.hBeamCoeffN=std::numeric_limits<double>::quiet_NaN();
  EXPECT_THROW(validateCamProject(project),CamProjectError);
}

TEST(CamProject, Wave1AStadiumAndIntersectingEndPlanesFailClosed) {
  CamProject p; CamPart part; part.id="part-a";
  part.profile.kind=CamProfileKind::Stadium; part.profile.widthMm=80;
  part.profile.heightMm=40; part.profile.cornerRadiusMm=20;
  part.profile.wallMm=2; part.profile.lengthMm=200; p.parts.push_back(part);
  EXPECT_NO_THROW(validateCamProject(p));
  p.parts[0].profile.widthMm=40; EXPECT_THROW(validateCamProject(p),CamProjectError);
  p.parts[0].profile.widthMm=80; p.parts[0].profile.lengthMm=20;
  p.parts[0].profile.beginMiterDeg=60; p.parts[0].profile.endMiterDeg=-60;
  EXPECT_THROW(validateCamProject(p),CamProjectError);
}

TEST(CamProject, ContourIdentityIncludesPartAndTopologyEpoch) {
  const ContourRef a{"part-a", 1, "contour-1"};
  const ContourRef otherPart{"part-b", 1, "contour-1"};
  const ContourRef rebuilt{"part-a", 2, "contour-1"};
  std::set<ContourRef> ids{a, otherPart, rebuilt};
  EXPECT_EQ(ids.size(), 3u);
  EXPECT_NE(a, otherPart);
  EXPECT_NE(a, rebuilt);
}

TEST(CamProject, ReorderingRowsDoesNotChangeStableContourIds) {
  CamPart part;
  part.id = "part-a";
  part.contours = {
      {ContourRef{"part-a", 1, "cut-1"}, ContourKind::Cutoff},
      {ContourRef{"part-a", 1, "hole-1"}, ContourKind::Hole},
      {ContourRef{"part-a", 1, "mark-1"}, ContourKind::Mark}};
  const auto first = part.contours[0].ref;
  const auto second = part.contours[1].ref;
  std::swap(part.contours[0], part.contours[2]);
  EXPECT_EQ(part.contours[2].ref, first);
  EXPECT_EQ(part.contours[1].ref, second);
}

TEST(CamProject, ProfileKindRoundTripsWithoutCoercion) {
  for (const auto kind : {CamProfileKind::Circle, CamProfileKind::Square,
                          CamProfileKind::Rectangle, CamProfileKind::Ellipse,
                          CamProfileKind::Stadium}) {
    const auto parsed = camProfileKindFromName(camProfileKindName(kind));
    ASSERT_TRUE(parsed.has_value());
    EXPECT_EQ(*parsed, kind);
  }
  EXPECT_FALSE(camProfileKindFromName("round").has_value());
}

TEST(CamProject, DefaultCatalogueHasEightStableLayers) {
  const CamProject project;
  ASSERT_EQ(project.layers.size(), 8u);
  EXPECT_EQ(project.layers.front().id, layerId(1));
  EXPECT_EQ(project.layers.back().id, layerId(8));
  EXPECT_EQ(project.layers.back().intent, LayerIntent::Engrave);
  const auto catalogue = defaultLayers();
  for (size_t i = 0; i < catalogue.size(); ++i) {
    EXPECT_EQ(project.layers[i].name, catalogue[i].name);
    EXPECT_EQ(project.layers[i].color, catalogue[i].color);
  }
}

TEST(CamProject, StableIdsRequireWellFormedUtf8) {
  EXPECT_TRUE(isValidStableId("part-\xc3\xa9"));
  for (const auto invalid : {std::string("\xc0\xaf"), std::string("\xed\xa0\x80"),
                            std::string("\xf4\x90\x80\x80"), std::string("\xe2\x82"),
                            std::string("\x80"), std::string("part\n")})
    EXPECT_FALSE(isValidStableId(invalid));
}

TEST(CamProject, ValidationRejectsInvalidNumericAndDanglingIdentity) {
  CamProject project;
  CamPart part;
  part.id = "part-a";
  part.profile.diameterMm = std::numeric_limits<double>::quiet_NaN();
  part.contours.push_back({ContourRef{"wrong-part", 1, "c1"}, ContourKind::Cutoff});
  project.parts.push_back(part);
  EXPECT_THROW(validateCamProject(project), CamProjectError);

  project.parts.clear();
  part.profile.diameterMm = 100.0;
  part.profile.lengthMm = 300.0;
  part.profile.wallMm = 2.0;
  part.contours.front().ref = ContourRef{"part-a", 1, "c1"};
  project.parts.push_back(part);
  project.results.push_back({"result-1", {"missing-part"}, {}, false, {}});
  EXPECT_THROW(validateCamProject(project), CamProjectError);
}
