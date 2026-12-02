#include <ui/MainWindow.h>
#include <ui/DocumentController.h>
#include <ui/TubeViewerWidget.h>
#include <ui/RibbonToolbar.h>
#include <ui/dialogs/BasicCraftDialogs.h>
#include <core/cam_surface.h>
#include <compensation/CamCraftGeometry.h>
#include <toolpath/CamContourPointPicker.h>
#include <QApplication>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QKeyEvent>
#include <QContextMenuEvent>
#include <gtest/gtest.h>
using namespace ltc;
namespace {
void seedPickedHole(DocumentController &c) {
    PartDrawSpec s;s.profile.type=ProfileType::Rectangular;s.profile.width=s.profile.height=80;
    s.profile.wallThickness=2;s.profile.length=200;s.holes={{HoleSpec::Rect,100,0,0,12,20,true}};
    QString error;ASSERT_TRUE(c.createStandardPart(s,&error))<<error.toStdString();
    ASSERT_TRUE(c.compileCamPaths(c.layerWorkspace().partId,&error))<<error.toStdString();
}
const CamContourPath &holePath(const CamPathPresentation &p) {
    return *std::find_if(p.cache->raw->paths.begin(),p.cache->raw->paths.end(),[&](const auto &path){
        return std::any_of(p.cache->part.contours.begin(),p.cache->part.contours.end(),[&](const auto &c){return c.ref==path.contour&&c.kind==ContourKind::Hole;});
    });
}
Vec3 midpoint(const CamPathPresentation &p,const CamPathSegment &s) {
    return evaluateCamSurface(p.cache->part.profile,craftdetail::chart(craftdetail::point(s.curve,.5)),camdetail::first(s.curve).face).value().position;
}
void openPick(MainWindow &window,CraftOperation op) {
    window.findChild<RibbonToolbar*>()->action(op==CraftOperation::Start?"tool-start":"tool-micro")->trigger();QApplication::processEvents();
    auto *menu=window.findChild<BasicCraftMenu*>();ASSERT_NE(menu,nullptr);
    ASSERT_EQ(menu->size(),QSize(240,120));menu->findChild<QPushButton*>("craftDirect")->click();QApplication::processEvents();
}
}
TEST(CamPickWave2AUi, StartPlacementStaysActiveAndEachPickHasUndo) {
    MainWindow window;window.resize(1366,768);window.show();QApplication::processEvents();
    auto *c=window.findChild<DocumentController*>();auto *v=window.findChild<TubeViewerWidget*>();ASSERT_NE(c,nullptr);ASSERT_NE(v,nullptr);
    seedPickedHole(*c);const auto initial=c->camPathPresentation();ASSERT_TRUE(initial.available());const auto path=holePath(initial);
    ASSERT_GE(path.segments.size(),4u);const auto a=midpoint(initial,path.segments[1]),b=midpoint(initial,path.segments[3]);
    EXPECT_NEAR((a-b).length(),12,1e-6);
    openPick(window,CraftOperation::Start);EXPECT_EQ(v->craftPickMode(),CraftPickMode::StartPick);
    auto *strip=v->findChild<QWidget*>("craftPickStrip");ASSERT_NE(strip,nullptr);EXPECT_TRUE(strip->isVisible());
    ASSERT_TRUE(v->acceptCraftPoint(a,path.contour));const auto first=c->doc().library[0].craft;
    ASSERT_TRUE(v->acceptCraftPoint(b,path.contour));EXPECT_NE(c->doc().library[0].craft,first);EXPECT_EQ(v->craftPickMode(),CraftPickMode::StartPick);
    const auto revision=c->layerProject().contentRevision;ASSERT_TRUE(v->acceptCraftPoint(b,path.contour));EXPECT_EQ(c->layerProject().contentRevision,revision);
    QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);QApplication::sendEvent(v,&escape);
    EXPECT_EQ(v->craftPickMode(),CraftPickMode::None);EXPECT_FALSE(strip->isVisible());
    QString error;ASSERT_TRUE(c->undo(&error))<<error.toStdString();EXPECT_EQ(c->doc().library[0].craft,first);
    EXPECT_TRUE(c->camPathPresentation().available());
    ASSERT_TRUE(c->undo(&error))<<error.toStdString();EXPECT_TRUE(c->doc().library[0].craft.contours.empty());
    ASSERT_TRUE(c->redo(&error))<<error.toStdString();EXPECT_EQ(c->doc().library[0].craft,first);
}
TEST(CamPickWave2AUi, TwoPickedJointsRetainOnRightClickUndoRedoAndContextExit) {
    MainWindow window;window.resize(1366,768);window.show();QApplication::processEvents();
    auto *c=window.findChild<DocumentController*>();auto *v=window.findChild<TubeViewerWidget*>();seedPickedHole(*c);
    const auto p=c->camPathPresentation();const auto path=holePath(p);
    openPick(window,CraftOperation::Microjoint);EXPECT_EQ(v->craftPickMode(),CraftPickMode::MicrojointPick);
    auto *width=v->findChild<QLineEdit*>("craftPickJointWidth");ASSERT_NE(width,nullptr);width->setText("4");
    ASSERT_TRUE(v->acceptCraftPoint(midpoint(p,path.segments[1]),path.contour));
    ASSERT_TRUE(v->acceptCraftPoint(midpoint(p,path.segments[3]),path.contour));
    auto joints=[&] {const auto &craft=c->doc().library[0].craft;const auto it=craft.contours.find(path.contour.localId);return it==craft.contours.end()||!it->second.microjoint?0u:it->second.microjoint->manualJoints.size();};
    ASSERT_EQ(joints(),2u);double gap=0;for(const auto &s:c->camPaths(path.contour.partId)->paths)if(s.contour==path.contour)
        for(const auto &segment:s.segments)if(segment.role==CamPathRole::MicrojointGap)gap+=craftdetail::length(segment.curve);
    EXPECT_NEAR(gap,8,1e-7);
    QContextMenuEvent right(QContextMenuEvent::Mouse,QPoint(20,20));QApplication::sendEvent(v,&right);
    EXPECT_EQ(v->craftPickMode(),CraftPickMode::None);EXPECT_EQ(joints(),2u);
    QString error;ASSERT_TRUE(c->undo(&error))<<error.toStdString();EXPECT_EQ(joints(),1u);
    ASSERT_TRUE(c->undo(&error))<<error.toStdString();EXPECT_EQ(joints(),0u);
    ASSERT_TRUE(c->redo(&error))<<error.toStdString();ASSERT_TRUE(c->redo(&error))<<error.toStdString();EXPECT_EQ(joints(),2u);
    openPick(window,CraftOperation::Start);c->setLayerResultContext("other");QApplication::processEvents();EXPECT_EQ(v->craftPickMode(),CraftPickMode::None);
}
TEST(CamPickWave2AUi, RepeatPicksUseCompositionStageCoordinatesAfterMoveOffsetAndReverse) {
    MainWindow window;window.resize(1366,768);window.show();QApplication::processEvents();
    auto *c=window.findChild<DocumentController*>();auto *v=window.findChild<TubeViewerWidget*>();seedPickedHole(*c);
    const auto original=c->camPathPresentation();const auto rawPath=holePath(original);
    auto &intent=c->docMutable().library.front().craft.contours[rawPath.contour.localId];
    intent.move=MoveIntent{3,5};intent.reverse=ReverseIntent{true,{}};
    CompensationIntent comp;comp.distance=1;comp.side=CompensationSide::Outward;comp.corner=CompensationCorner::Round;intent.compensation=comp;
    ++c->docMutable().layerProject.parts.front().craftRevision;++c->docMutable().layerProject.contentRevision;
    QString error;ASSERT_TRUE(c->compileCamPaths(rawPath.contour.partId,&error))<<error.toStdString();
    auto pre=c->camPathPresentation();auto referencePart=pre.cache->part;auto reference=applyCamCraft(referencePart,*pre.cache->raw);ASSERT_TRUE(reference.isOk());
    const auto path=*std::find_if(reference.value().paths.begin(),reference.value().paths.end(),[&](const auto &p){return p.contour==rawPath.contour;});
    openPick(window,CraftOperation::Start);
    for(double ratio:{.23,.61}) {
        const double total=craftdetail::length(path);double at=0;Vec3 point;
        for(const auto &segment:path.segments){const double n=craftdetail::length(segment.curve);if(at+n>=ratio*total){point=evaluateCamSurface(pre.cache->part.profile,craftdetail::chart(craftdetail::point(segment.curve,(ratio*total-at)/n)),camdetail::first(segment.curve).face).value().position;break;}at+=n;}
        ASSERT_TRUE(v->acceptCraftPoint(point,path.contour));
        const auto stored=c->doc().library.front().craft.contours.at(path.contour.localId).start;
        ASSERT_TRUE(stored&&stored->manualPositionRatio);EXPECT_NEAR(*stored->manualPositionRatio,ratio,1e-7);
    }
    v->setCraftPickMode(CraftPickMode::None);openPick(window,CraftOperation::Microjoint);
    const auto current=c->camPathPresentation();referencePart=current.cache->part;
    for(auto &[id,i]:referencePart.craft.contours){i.microjoint.reset();i.lead.reset();}
    reference=applyCamCraft(referencePart,*current.cache->raw);ASSERT_TRUE(reference.isOk());
    const auto &jointPath=*std::find_if(reference.value().paths.begin(),reference.value().paths.end(),[&](const auto &p){return p.contour==path.contour;});
    const auto &segment=jointPath.segments[1];const auto point=evaluateCamSurface(referencePart.profile,craftdetail::chart(craftdetail::point(segment.curve,.5)),camdetail::first(segment.curve).face).value().position;
    const auto hit=projectPointToCamContours(referencePart,reference.value(),point,.01,path.contour);ASSERT_TRUE(hit);
    ASSERT_TRUE(v->acceptCraftPoint(point,path.contour));
    const auto &stored=c->doc().library.front().craft.contours.at(path.contour.localId).microjoint;ASSERT_TRUE(stored);ASSERT_EQ(stored->manualJoints.size(),1u);
    EXPECT_NEAR(stored->manualJoints[0].positionRatio,hit->normalizedRatio,1e-7);
}
