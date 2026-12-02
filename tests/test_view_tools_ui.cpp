#include <ui/MainWindow.h>
#include <ui/DocumentController.h>
#include <ui/TubeViewerWidget.h>
#include <ui/RibbonToolbar.h>
#include <QApplication>
#include <QMenu>
#include <QJsonArray>
#include <ui/ViewTools.h>
#include <ui/ViewPathScene.h>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QRadioButton>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QJsonDocument>
#include <limits>
#include <cmath>
#include <gtest/gtest.h>
using namespace ltc;

TEST(ViewTools, LengthIsThreeDimensionalAndBoundariesAreStrictOrInclusive) {
    ViewInventory inventory;
    ViewContour c;c.key="a";c.kind=ContourKind::Cutoff;c.layer=layerId(1);
    c.boundary.points={{0,0,0},{3,4,12}};inventory.contours={c};
    ViewFilter f;f.minMm=13;f.maxMm=13;f.range=ViewRange::Between;
    EXPECT_EQ(queryViewSelection(inventory,f),std::set<std::string>{"a"});
    f.range=ViewRange::Smaller;EXPECT_TRUE(queryViewSelection(inventory,f).empty());
    f.range=ViewRange::Larger;EXPECT_TRUE(queryViewSelection(inventory,f).empty());
    f.range=ViewRange::Smaller;f.minMm=14;f.maxMm=20;EXPECT_EQ(queryViewSelection(inventory,f),std::set<std::string>{"a"});
    f.range=ViewRange::Larger;f.minMm=1;f.maxMm=12;EXPECT_EQ(queryViewSelection(inventory,f),std::set<std::string>{"a"});
    f.minMm=13;f.maxMm=13;
    f.minMm=14;EXPECT_THROW(queryViewSelection(inventory,f),LayerError);
    f.minMm=std::numeric_limits<double>::quiet_NaN();EXPECT_THROW(queryViewSelection(inventory,f),LayerError);
}

TEST(ViewTools, ClosedLengthIncludesClosingEdgeAndGroupsComposeWithoutAssignment) {
    ViewInventory inventory;ViewContour c;c.key="a";c.layer=layerId(2);c.kind=ContourKind::Hole;
    c.boundary.points={{0,0,0},{3,0,0},{3,4,0}};c.boundary.isClosed=true;
    auto other=c;other.key="b";other.layer=layerId(8);other.kind=ContourKind::Mark;
    inventory.contours={c,other};inventory.selected={"b"};
    ViewFilter f;f.layers={layerId(2)};f.types={ContourKind::Cutoff,ContourKind::Hole};
    f.range=ViewRange::Between;f.minMm=f.maxMm=12;
    EXPECT_EQ(queryViewSelection(inventory,f),std::set<std::string>{"a"});
    f.keep=true;EXPECT_EQ(queryViewSelection(inventory,f),(std::set<std::string>{"a","b"}));
    f.keep=false;f.face="up";EXPECT_TRUE(queryViewSelection(inventory,f).empty());
    EXPECT_EQ(inventory.contours.front().layer,layerId(2));
}

TEST(ViewTools, AtomicPartSelectionRejectsContextChangesAndPreservesSerializedState) {
    DocumentController c;QString error;ASSERT_TRUE(c.createCircle(50,200,2,&error));
    const auto project=c.captureProject().project;const auto inventory=inspectView(c);
    ASSERT_EQ(inventory.contours.size(),2);ViewFilter f;f.types={ContourKind::Cutoff};
    ASSERT_TRUE(applyPartViewSelection(c,inventory,queryViewSelection(inventory,f),&error));
    EXPECT_EQ(c.selectedFeatureIds().size(),2);EXPECT_EQ(c.captureProject().project,project);
    const auto changed=inspectView(c);ASSERT_TRUE(c.createCircle(60,100,2,&error));
    EXPECT_FALSE(applyPartViewSelection(c,changed,{},&error));EXPECT_TRUE(c.selectedFeatureIds().empty());
}

TEST(ViewTools, ResultInventoryUsesPlacementQualifiedKeysAndTransformOnce) {
    DocumentController c;QString error;ASSERT_TRUE(c.createCircle(50,200,2,&error));
    const auto part=c.layerWorkspace().partId;ASSERT_TRUE(c.setPartDemand(part,2));ASSERT_TRUE(c.createManualStock(part,6000,2,0,&error));
    const auto result=c.layerProject().results.back().id;
    ASSERT_TRUE(c.placeManualResult(result,part,&error));ASSERT_TRUE(c.placeManualResult(result,part,&error));
    c.setLayerResultContext(result);const auto inventory=inspectView(c);
    ASSERT_EQ(inventory.contours.size(),4);
    EXPECT_NE(inventory.contours[0].key,inventory.contours[2].key);
    EXPECT_NEAR(inventory.contours[2].boundary.points.front().x-inventory.contours[0].boundary.points.front().x,202,1e-6);
    ASSERT_TRUE(c.setPartDemand(part,3));EXPECT_FALSE(inspectView(c).available());
}

TEST(ViewTools, MeasureUsesMillimetersSignedDeltasAndRejectsNonfiniteOrOverflow) {
    const auto m=measureViewPoints({10,20,30},{7,16,18});ASSERT_TRUE(m);
    EXPECT_NEAR(m->distance,13,1e-12);EXPECT_DOUBLE_EQ(m->delta.x,-3);
    EXPECT_DOUBLE_EQ(m->delta.y,-4);EXPECT_DOUBLE_EQ(m->delta.z,-12);
    EXPECT_TRUE(measureViewPoints({1,2,3},{1,2,3}));
    EXPECT_FALSE(measureViewPoints({NAN,0,0},{0,0,0}));
    EXPECT_FALSE(measureViewPoints({-1e308,0,0},{1e308,0,0}));
}

TEST(ViewTools, AdvancedCancelAndRejectedConfirmPreserveSelectionAndDocument) {
    DocumentController c;QString error;ASSERT_TRUE(c.createCircle(50,200,2,&error));c.selectAllFeatures();
    const auto project=c.captureProject().project;const auto selected=c.selectedFeatureIds();
    AdvancedSelectionDialog dialog([&]{return inspectView(c);},[&](const auto& i,const auto& s,QString* e){return applyPartViewSelection(c,i,s,e);},c.layerProject().layers,nullptr);
    dialog.findChild<QLineEdit*>("filter-min")->setText("200");
    dialog.findChild<QLineEdit*>("filter-max")->setText("100");
    dialog.findChild<QPushButton*>("advanced-confirm")->click();
    EXPECT_FALSE(dialog.findChild<QLabel*>("advanced-error")->text().isEmpty());
    EXPECT_EQ(c.selectedFeatureIds(),selected);
    dialog.findChild<QPushButton*>("advanced-cancel")->click();
    EXPECT_EQ(c.selectedFeatureIds(),selected);EXPECT_EQ(c.captureProject().project,project);
}

TEST(ViewToolsUi, ApprovedMenusExposeCompleteOrderedControls) {
    MainWindow w;
    auto* r=w.findChild<RibbonToolbar*>(); ASSERT_NE(r,nullptr);
    const auto select=r->action("tool-select")->menu()->actions();
    ASSERT_EQ(select.size(),13);
    EXPECT_EQ(select.front()->text(),"Select all");
    EXPECT_EQ(select.back()->text(),"Advanced");
    const auto display=r->displayAction()->menu()->actions();
    ASSERT_EQ(display.size(),14);
    EXPECT_EQ(display.front()->text(),"Rendering mode");
    EXPECT_EQ(display.back()->text(),"Select language");
    EXPECT_EQ(r->action("tool-view")->menu()->actions().size(),7);
}

TEST(ViewToolsUi, MeasureAvailabilityTracksRealSourceWithoutMutatingDocument) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();
    EXPECT_FALSE(r->action("tool-measure")->isEnabled());
    for(const auto& id:{"display-rendering","display-serial","display-starts","display-axes","display-adapt"})
        EXPECT_TRUE(r->action(id)->isEnabled())<<id;
    QString error;ASSERT_TRUE(c->createCircle(50,200,2,&error));
    ASSERT_TRUE(r->action("tool-measure")->isEnabled());
    const auto project=c->captureProject().project;
    r->action("tool-measure")->trigger();
    EXPECT_TRUE(r->action("tool-measure")->isChecked());
    EXPECT_EQ(c->captureProject().project,project);
    ASSERT_TRUE(c->newProject(true));
    for(const auto& id:{"display-rendering","display-serial","display-starts","display-axes","display-adapt"})
        EXPECT_TRUE(r->action(id)->isEnabled())<<id;
}

TEST(ViewToolsUi, AvailableOverlaysAndThemePreserveProjectAndStaleClearsGeometry) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* v=w.findChild<TubeViewerWidget*>();auto* r=w.findChild<RibbonToolbar*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));EXPECT_FALSE(r->action("display-normals")->isEnabled());
    ASSERT_TRUE(c->compileCamPaths(c->layerWorkspace().partId,&error));
    const auto before=c->captureProject().project;const auto scene=c->camPathPresentation().scene;
    const auto ribbonSize=r->size();
    for(const auto& id:{"display-normals","display-processing","display-lead"}){ASSERT_TRUE(r->action(id)->isEnabled());r->action(id)->trigger();}
    EXPECT_GT(v->viewToolDiagnostics().value("overlayCount").toInt(),0);
    EXPECT_TRUE(r->action("select-pseudo")->isEnabled());
    EXPECT_FALSE(r->action("select-similar")->isEnabled());
    EXPECT_FALSE(r->action("select-similar")->toolTip().isEmpty());
    EXPECT_TRUE(r->action("display-travel")->isEnabled());
    EXPECT_TRUE(r->action("display-section")->isEnabled());
    r->action("theme-dark")->trigger();EXPECT_EQ(w.property("viewTheme").toString(),"dark");
    r->action("theme-light")->trigger();EXPECT_EQ(w.property("viewTheme").toString(),"light");
    EXPECT_EQ(r->size(),ribbonSize);EXPECT_EQ(c->captureProject().project,before);EXPECT_EQ(c->camPathPresentation().scene,scene);
    auto assign=c->beginLayerAssign();assign.all=true;assign.target=layerId(2);c->commitAssign(assign);
    EXPECT_FALSE(r->action("display-normals")->isEnabled());EXPECT_EQ(v->viewToolDiagnostics().value("overlayCount").toInt(),0);
}

TEST(ViewToolsUi, FrontCameraLooksAlongTubePositiveXAndRetainsSelection) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* v=w.findChild<TubeViewerWidget*>();
    QString error;ASSERT_TRUE(c->createCircle(50,200,2,&error));c->selectAllFeatures();
    const auto project=c->captureProject().project;const auto selected=c->selectedFeatureIds();
    v->setViewPreset("front");
    const auto camera=v->camSceneDiagnostics().value("camera").toObject();
    const auto eye=camera.value("eye").toArray(),center=camera.value("center").toArray();
    ASSERT_EQ(eye.size(),3);ASSERT_EQ(center.size(),3);
    EXPECT_GT(center[0].toDouble()-eye[0].toDouble(),1);
    EXPECT_NEAR(center[1].toDouble()-eye[1].toDouble(),0,1e-6);
    EXPECT_NEAR(center[2].toDouble()-eye[2].toDouble(),0,1e-6);
    EXPECT_EQ(c->selectedFeatureIds(),selected);EXPECT_EQ(c->captureProject().project,project);
}

TEST(ViewTools, AdvancedPreviewTracksUnionAndLateContextRejectsWithoutCommit) {
    DocumentController c;QString error;ASSERT_TRUE(c.createCircle(50,200,2,&error));c.selectAllFeatures();
    AdvancedSelectionDialog d([&]{return inspectView(c);},[&](const auto& i,const auto& s,QString* e){return applyPartViewSelection(c,i,s,e);},c.layerProject().layers,nullptr);
    auto* preview=d.findChild<QLabel*>("advanced-preview");ASSERT_NE(preview,nullptr);
    EXPECT_TRUE(preview->text().contains("Matched: 0"));
    d.findChild<QRadioButton*>("filter-keep")->setChecked(true);
    EXPECT_TRUE(preview->text().contains("Selected: 2"));
    d.findChild<QRadioButton*>("range-3")->setChecked(true);
    EXPECT_TRUE(preview->text().contains("Matched: 2"));
    ASSERT_TRUE(c.createCircle(60,100,2,&error));const auto before=c.captureProject().project;
    d.findChild<QPushButton*>("advanced-confirm")->click();
    EXPECT_TRUE(d.findChild<QLabel*>("advanced-error")->text().contains("Context changed"));
    EXPECT_TRUE(c.selectedFeatureIds().empty());EXPECT_EQ(c.captureProject().project,before);
}

TEST(ViewToolsUi, MenusReplaceReverseClearAndResultSelectionIsQualifiedAndViewOnly) {
    MainWindow w;auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));const auto part=c->layerWorkspace().partId;
    auto before=c->captureProject().project;
    r->action("select-all")->trigger();EXPECT_EQ(c->selectedFeatureIds().size(),2);
    r->action("select-up")->trigger();EXPECT_TRUE(c->selectedFeatureIds().empty());
    r->action("select-reverse")->trigger();EXPECT_EQ(c->selectedFeatureIds().size(),2);
    r->action("select-layer-8")->trigger();EXPECT_TRUE(c->selectedFeatureIds().empty());
    r->action("select-layer-1")->trigger();EXPECT_EQ(c->selectedFeatureIds().size(),2);
    EXPECT_EQ(c->captureProject().project,before);
    ASSERT_TRUE(c->setPartDemand(part,2));ASSERT_TRUE(c->createManualStock(part,6000,2,0,&error));const auto id=c->layerProject().results.back().id;
    ASSERT_TRUE(c->placeManualResult(id,part,&error));ASSERT_TRUE(c->placeManualResult(id,part,&error));
    c->setLayerResultContext(id);before=c->captureProject().project;
    r->action("select-all")->trigger();
    auto* scope=w.findChild<QLabel*>("playbackScope");ASSERT_NE(scope,nullptr);
    EXPECT_TRUE(scope->text().contains("Selected 4 / 4"))<<scope->text().toStdString();
    r->action("select-reverse")->trigger();EXPECT_TRUE(scope->text().startsWith("All 4"));
    r->action("select-layer-1")->trigger();EXPECT_TRUE(scope->text().contains("Selected 4 / 4"));
    EXPECT_EQ(c->captureProject().project,before);
    c->setPartDemand(part,3);EXPECT_FALSE(r->action("tool-measure")->isEnabled());EXPECT_FALSE(r->action("tool-select")->isEnabled());
}

namespace {
void mouse(TubeViewerWidget* v,QEvent::Type type,QPoint p,Qt::MouseButton b,Qt::MouseButtons held,Qt::KeyboardModifiers mods=Qt::NoModifier) {
    QMouseEvent e(type,QPointF(p),QPointF(v->mapToGlobal(p)),b,held,mods);QApplication::sendEvent(v,&e);
}
void click(TubeViewerWidget* v,QPoint p) {
    mouse(v,QEvent::MouseButtonPress,p,Qt::LeftButton,Qt::LeftButton);
    mouse(v,QEvent::MouseButtonRelease,p,Qt::LeftButton,Qt::NoButton);
}
void drag(TubeViewerWidget* v,Qt::KeyboardModifiers mods) {
    mouse(v,QEvent::MouseButtonPress,{300,220},Qt::MiddleButton,Qt::MiddleButton,mods);
    mouse(v,QEvent::MouseMove,{350,245},Qt::NoButton,Qt::MiddleButton,mods);
    mouse(v,QEvent::MouseButtonRelease,{350,245},Qt::MiddleButton,Qt::NoButton,mods);
}
}

TEST(ViewToolsUi, ActualOcctTwoPointPickingUsesModelMmAndBackgroundDoesNotComplete) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* v=w.findChild<TubeViewerWidget*>();auto* r=w.findChild<RibbonToolbar*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));auto draft=c->beginCraft(CraftOperation::Start);draft.request.all=true;
    StartIntent start;start.angle=90;draft.request.settings=start;c->commitCraft(draft);v->setViewPreset("full");QApplication::processEvents();
    // Expose both actual contour points. In shaded mode a back-facing wire's
    // projection can hit a different visible body point in front of that wire.
    r->action("display-rendering")->trigger();
    const auto before=c->captureProject().project;const auto entries=v->camSceneDiagnostics().value("starts").toArray();ASSERT_EQ(entries.size(),2);
    const auto pixel=[&](int i){const auto p=entries[i].toObject().value("pixel").toArray();return QPoint(p[0].toInt(),p[1].toInt());};
    r->action("tool-measure")->trigger();click(v,{2,2});EXPECT_FALSE(v->viewToolDiagnostics().contains("first"));
    click(v,pixel(0));ASSERT_TRUE(v->viewToolDiagnostics().contains("first"))<<QJsonDocument(v->viewToolDiagnostics()).toJson().toStdString();
    click(v,{2,2});EXPECT_TRUE(v->viewToolDiagnostics().value("measuring").toBool());
    click(v,pixel(1));const auto info=v->viewToolDiagnostics();
    ASSERT_TRUE(info.contains("distanceMm"))<<QJsonDocument(info).toJson().toStdString();
    EXPECT_NEAR(info.value("distanceMm").toDouble(),200,1.0);
    EXPECT_NEAR(std::abs(info.value("delta").toArray()[0].toDouble()),200,1.0);
    EXPECT_FALSE(r->action("tool-measure")->isChecked());EXPECT_EQ(c->captureProject().project,before);
    ASSERT_TRUE(c->newProject(true));EXPECT_FALSE(v->viewToolDiagnostics().contains("distanceMm"));
}

TEST(ViewToolsUi, GesturesAndAllSixDirectionsAreCameraOnlyAndMeasureBlocksNavigation) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();auto* c=w.findChild<DocumentController*>();auto* v=w.findChild<TubeViewerWidget*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));c->selectAllFeatures();const auto before=c->captureProject().project;const auto selected=c->selectedFeatureIds();
    for(const auto& spec: {std::pair{"front",0}, {"rear",0},{"left",1},{"right",1},{"top",2},{"bottom",2}}) {
        v->setViewPreset(spec.first);const auto cam=v->camSceneDiagnostics().value("camera").toObject();
        const auto eye=cam.value("eye").toArray(),center=cam.value("center").toArray();
        for(int axis=0;axis<3;++axis)if(axis!=spec.second)EXPECT_NEAR(center[axis].toDouble()-eye[axis].toDouble(),0,1e-6);
        const bool positive=QStringList{"front","left","bottom"}.contains(spec.first);
        EXPECT_GT((center[spec.second].toDouble()-eye[spec.second].toDouble())*(positive?1:-1),1);
    }
    v->setViewPreset("full");
    for(auto mod:{Qt::NoModifier,Qt::ControlModifier,Qt::ShiftModifier}) {
        const auto camera=v->camSceneDiagnostics().value("camera");drag(v,mod);EXPECT_NE(v->camSceneDiagnostics().value("camera"),camera);
    }
    v->setMeasureMode(true);const auto camera=v->camSceneDiagnostics().value("camera");
    drag(v,Qt::NoModifier);drag(v,Qt::ControlModifier);drag(v,Qt::ShiftModifier);
    QWheelEvent wheel(QPointF(400,200),QPointF(v->mapToGlobal(QPoint(400,200))),QPoint(),QPoint(0,120),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
    QApplication::sendEvent(v,&wheel);EXPECT_EQ(v->camSceneDiagnostics().value("camera"),camera);
    QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);QApplication::sendEvent(v,&escape);EXPECT_FALSE(v->viewToolDiagnostics().value("measuring").toBool());
    EXPECT_EQ(c->selectedFeatureIds(),selected);EXPECT_EQ(c->captureProject().project,before);
}

TEST(ViewToolsUi, MeasureIgnoresCoordinateTrihedronWithoutModelGeometry) {
    TubeViewerWidget v;v.resize(600,400);v.show();QApplication::processEvents();
    TubeProfile p;p.outerRadius=25;p.length=200;p.wallThickness=2;
    v.setOriginAxes(p);v.setViewPreset("full");v.setViewContext("axes-only",true);v.setMeasureMode(true);
    for(int y=100;y<300;y+=10)for(int x=150;x<450;x+=10) {
        click(&v,{x,y});
        ASSERT_FALSE(v.viewToolDiagnostics().contains("first"))<<"Coordinate axes are not model points: "<<x<<","<<y;
    }
}

TEST(ViewToolsUi, MeasurePromptsTrackPickStageAndCancelClearsBothSurfaces) {
    TubeViewerWidget v;v.resize(1020,450);v.show();QApplication::processEvents();
    v.setViewContext("prompt-fixture",true);v.setMeasureMode(true);
    auto* note=v.findChild<QLabel*>("viewMeasureNote");
    auto* tip=v.findChild<QLabel*>("viewMeasureTooltip");
    ASSERT_NE(note,nullptr);ASSERT_NE(tip,nullptr);
    EXPECT_TRUE(note->isVisible());EXPECT_EQ(note->pos(),QPoint(14,60));
    EXPECT_TRUE(note->text().contains("Pick starting point"));EXPECT_FALSE(tip->isVisible());
    ASSERT_TRUE(v.acceptMeasurePoint({0,25,0}));
    EXPECT_TRUE(note->text().contains("Pick end point"));EXPECT_TRUE(tip->isVisible());
    ASSERT_TRUE(v.acceptMeasurePoint({200,25,0}));
    EXPECT_FALSE(note->isVisible());EXPECT_TRUE(tip->isVisible());
    QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);
    QApplication::sendEvent(&v,&escape);EXPECT_FALSE(note->isVisible());EXPECT_FALSE(tip->isVisible());
    v.setMeasureMode(true);v.acceptMeasurePoint({0,25,0});v.setViewContext("changed",false);
    EXPECT_FALSE(note->isVisible());EXPECT_FALSE(tip->isVisible());
}

TEST(ViewToolsUi, MeasurementTooltipRemainsReadableWhenSelectedSerialOverlapsAfterRepaint) {
    MainWindow w;w.resize(1366,705);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* v=w.findChild<TubeViewerWidget*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));
    ASSERT_TRUE(c->compileCamPaths(c->layerWorkspace().partId,&error));
    c->selectAllFeatures();v->setViewPreset("full");QApplication::processEvents();
    auto* serial=v->findChild<QLabel*>("camSerial-1");ASSERT_NE(serial,nullptr);ASSERT_TRUE(serial->isVisible());
    v->setMeasureMode(true);ASSERT_TRUE(v->acceptMeasurePoint({0,25,0}));
    auto* tip=v->findChild<QLabel*>("viewMeasureTooltip");ASSERT_TRUE(tip->isVisible());
    tip->move(serial->pos()-QPoint(20,20));v->repaint();QApplication::processEvents();
    const auto pixels=v->grab(tip->geometry()).toImage();
    int selectedSerialPixels=0;
    for(int y=4;y<pixels.height()-4;++y)for(int x=4;x<pixels.width()-4;++x) {
        const auto color=pixels.pixelColor(x,y);
        if(color.red()>200&&color.blue()>180&&color.green()<150)++selectedSerialPixels;
    }
    EXPECT_EQ(selectedSerialPixels,0)<<"Selected contour serial must not cover measurement values";
}

TEST(ViewToolsUi, DarkThemeKeepsLibrarySummaryReadableAndRestoresLightLayout) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));
    QLabel* summary=nullptr;
    for(auto* label:w.findChild<QWidget*>("camLibrary")->findChildren<QLabel*>())
        if(label->text().contains("demand and stock repeats are separate"))summary=label;
    ASSERT_NE(summary,nullptr);
    const auto originalStyle=summary->styleSheet();const auto originalRect=summary->geometry();
    const auto before=c->captureProject().project;
    r->action("theme-dark")->trigger();QApplication::processEvents();
    EXPECT_GT(summary->palette().color(QPalette::WindowText).lightness(),180)
        <<"Library summary must remain readable against the dark shell";
    EXPECT_EQ(summary->geometry(),originalRect);
    r->action("theme-light")->trigger();QApplication::processEvents();
    EXPECT_EQ(summary->styleSheet(),originalStyle);EXPECT_EQ(summary->geometry(),originalRect);
    EXPECT_EQ(c->captureProject().project,before);
}

TEST(ViewCompletionUi, SimilarRequiresOneSeedAndSelectsCongruentEndContours) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));
    const auto before=c->captureProject().project;
    EXPECT_FALSE(r->action("select-similar")->isEnabled());
    c->selectFeature(c->doc().features.features.front().id);
    ASSERT_TRUE(r->action("select-similar")->isEnabled());
    r->action("select-similar")->trigger();
    EXPECT_EQ(c->selectedFeatureIds().size(),2);
    EXPECT_FALSE(r->action("select-similar")->isEnabled());
    EXPECT_EQ(c->captureProject().project,before);
}

TEST(ViewCompletionUi, SectionUsesActualProfileWithoutCraftAndClearsOnNew) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();
    auto* v=w.findChild<TubeViewerWidget*>();QString error;
    EXPECT_FALSE(r->action("display-section")->isEnabled());
    ASSERT_TRUE(c->createCircle(50,200,2,&error));
    const auto before=c->captureProject().project;
    ASSERT_TRUE(r->action("display-section")->isEnabled());
    r->action("display-section")->trigger();
    EXPECT_GT(v->viewToolDiagnostics().value("sectionEdgeCount").toInt(),0);
    EXPECT_EQ(c->captureProject().project,before);
    r->action("display-section")->trigger();
    EXPECT_EQ(v->viewToolDiagnostics().value("sectionEdgeCount").toInt(),0);
    ASSERT_TRUE(c->newProject(true));
    EXPECT_FALSE(r->action("display-section")->isEnabled());
    EXPECT_EQ(v->viewToolDiagnostics().value("sectionEdgeCount").toInt(),0);
}

TEST(ViewCompletion, SimilarRejectsSamePerimeterDifferentShapeAndKeepsSizeTypeLayer) {
    ViewInventory inv;ViewContour a;a.key="a";a.layer=layerId(1);a.kind=ContourKind::Hole;
    a.boundary={{{0,0,0},{0,4,0},{0,4,4},{0,0,4}},true};
    auto translated=a;translated.key="translated";
    for(auto& p:translated.boundary.points)p.x+=100;
    std::reverse(translated.boundary.points.begin(),translated.boundary.points.end());
    auto rectangle=a;rectangle.key="rectangle";rectangle.boundary.points={{0,0,0},{0,2,0},{0,2,6},{0,0,6}};
    auto layer=a;layer.key="other-layer";layer.layer=layerId(2);
    auto kind=a;kind.key="other-type";kind.kind=ContourKind::Cutoff;
    auto size=a;size.key="size";for(auto& p:size.boundary.points)p=p*2;
    auto open=a;open.key="open";open.boundary.isClosed=false;
    inv.contours={a,translated,rectangle,layer,kind,size,open};inv.selected={"a"};
    EXPECT_EQ(querySimilarViewSelection(inv),(std::set<std::string>{"a","translated"}));
    inv.selected={"missing"};EXPECT_THROW(querySimilarViewSelection(inv),LayerError);
    inv.selected={"a","translated"};EXPECT_THROW(querySimilarViewSelection(inv),LayerError);
}

TEST(ViewCompletionWave1B, SectionUsesClosedMaterialWireWithoutWrappingOpenMoldFaces) {
    for(auto kind:{ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam}) {
        ViewInventory inv;inv.contours.push_back(ViewContour{});TubeProfile p;p.type=kind;p.width=100;p.height=80;p.wallThickness=8;
        p.webThickness=6;p.cornerRadius=4;p.length=200;inv.profile=p;
        SCOPED_TRACE(static_cast<int>(kind));ASSERT_TRUE(inv.available());ASSERT_FALSE(stockSectionKey(p).empty());
        const auto section=viewSectionBoundary(inv);ASSERT_TRUE(section.isClosed);ASSERT_GT(section.points.size(),12u);
        double twiceArea=0;
        for(std::size_t i=0;i<section.points.size();++i) {
            const auto a=section.points[i],b=section.points[(i+1)%section.points.size()];
            EXPECT_NEAR(a.x,-5,1e-9);twiceArea+=a.y*b.z-a.z*b.y;
            if(kind==ProfileType::Angle)EXPECT_TRUE(a.y<=-28+1e-7||a.z<=-38+1e-7); // include the concave root fillet
        }
        const double roots=kind==ProfileType::Angle?1:kind==ProfileType::Channel?2:4;
        const double sharp=kind==ProfileType::Angle?8*(100+80-8):kind==ProfileType::Channel?8*(100+2*80-16):2*100*8+(80-16)*6;
        EXPECT_NEAR(std::abs(twiceArea)/2,sharp+roots*16*(1-M_PI/4),.1);
    }
}
TEST(ViewCompletion, SectionGeometryUsesRealCircleAndRoundedRectangleDimensions) {
    ViewInventory inv;ViewContour c;c.key="a";inv.contours={c};
    TubeProfile p;p.type=ProfileType::Round;p.outerRadius=25;p.wallThickness=2;p.length=200;inv.profile=p;
    auto section=viewSectionBoundary(inv);ASSERT_TRUE(section.isClosed);ASSERT_GE(section.points.size(),64);
    for(const auto& v:section.points){EXPECT_NEAR(v.x,-5,1e-9);EXPECT_NEAR(std::hypot(v.y,v.z),25,1e-9);}
    p.type=ProfileType::Rectangular;p.width=80;p.height=40;p.cornerRadius=5;inv.profile=p;
    section=viewSectionBoundary(inv);ASSERT_GT(section.points.size(),4);
    double maxY=0,maxZ=0;for(const auto& v:section.points){maxY=std::max(maxY,std::abs(v.y));maxZ=std::max(maxZ,std::abs(v.z));}
    EXPECT_NEAR(maxY,20,1e-6);EXPECT_NEAR(maxZ,40,1e-6);
    p.width=NAN;inv.profile=p;EXPECT_TRUE(viewSectionBoundary(inv).points.empty());
    inv.profile.reset();EXPECT_TRUE(viewSectionBoundary(inv).points.empty());
}

TEST(ViewCompletionUi, RawPathStartingMarkersAreRealAndToggleWithoutProjectChanges) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* v=w.findChild<TubeViewerWidget*>();
    auto* r=w.findChild<RibbonToolbar*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));const auto before=c->captureProject().project;
    r->action("select-cutoff")->trigger();EXPECT_EQ(c->selectedFeatureIds().size(),2);
    auto starts=v->camSceneDiagnostics().value("starts").toArray();ASSERT_EQ(starts.size(),2);
    EXPECT_NEAR(starts[0].toObject()["position"].toArray()[0].toDouble(),0,1e-9);
    EXPECT_NEAR(starts[1].toObject()["position"].toArray()[0].toDouble(),200,1e-9);
    r->action("display-starts")->trigger();QApplication::processEvents();
    for(const auto& s:v->camSceneDiagnostics().value("starts").toArray())EXPECT_FALSE(s.toObject()["visible"].toBool());
    r->action("display-starts")->trigger();QApplication::processEvents();
    EXPECT_EQ(c->captureProject().project,before);
}

TEST(ViewCompletionUi, TravelUsesCurrentCommittedEntriesAndResultOverlaysUsePlacedPaths) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* v=w.findChild<TubeViewerWidget*>();
    auto* r=w.findChild<RibbonToolbar*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));const auto part=c->layerWorkspace().partId;
    ASSERT_TRUE(c->setPartDemand(part,2));
    auto draft=c->beginCraft(CraftOperation::Start);draft.request.all=true;
    StartIntent start;start.angle=90;draft.request.settings=start;c->commitCraft(draft);
    ASSERT_TRUE(r->action("display-travel")->isEnabled());
    auto before=c->captureProject().project;r->action("display-travel")->trigger();
    EXPECT_EQ(v->viewToolDiagnostics().value("travelLinkCount").toInt(),1);
    EXPECT_EQ(c->captureProject().project,before);
    ASSERT_TRUE(c->createManualStock(part,6000,2,0,&error));const auto result=c->layerProject().results.back().id;
    ASSERT_TRUE(c->placeManualResult(result,part,&error));ASSERT_TRUE(c->placeManualResult(result,part,&error));
    const auto second=c->layerProject().results.back().placementItems.back().id;
    ASSERT_TRUE(c->rotateManualPlacement(result,second,90,&error));
    c->setLayerResultContext(result);before=c->captureProject().project;
    ASSERT_TRUE(r->action("display-normals")->isEnabled());
    ASSERT_TRUE(r->action("display-processing")->isEnabled());
    ASSERT_TRUE(r->action("display-lead")->isEnabled());
    EXPECT_EQ(v->viewToolDiagnostics().value("travelLinkCount").toInt(),3);
    EXPECT_EQ(v->camSceneDiagnostics().value("placedPathCount").toInt(),4);
    EXPECT_EQ(v->camSceneDiagnostics().value("starts").toArray().size(),4);
    r->action("display-normals")->trigger();r->action("display-processing")->trigger();
    EXPECT_GT(v->viewToolDiagnostics().value("overlayCount").toInt(),0);
    EXPECT_EQ(c->captureProject().project,before);
    ASSERT_TRUE(c->setPartDemand(part,3));
    EXPECT_FALSE(r->action("display-normals")->isEnabled());
    EXPECT_FALSE(r->action("display-travel")->isEnabled());
    EXPECT_EQ(v->camSceneDiagnostics().value("placedPathCount").toInt(),0);
    EXPECT_EQ(v->viewToolDiagnostics().value("travelLinkCount").toInt(),0);
}

TEST(ViewPathScene, RealCacheOrderTransformAndNormalsAreAppliedOnceWithoutMutation) {
    DocumentController c;QString error;ASSERT_TRUE(c.createCircle(50,200,2,&error));
    const auto part=c.layerWorkspace().partId;ASSERT_TRUE(c.setPartDemand(part,2));
    ASSERT_TRUE(c.compileCamPaths(part,&error));
    const auto local=inspectViewPaths(c,inspectView(c));ASSERT_TRUE(local.available())<<local.unavailable.toStdString();
    ASSERT_EQ(local.paths.size(),2);ASSERT_EQ(local.travel.size(),1);
    ASSERT_TRUE(c.createManualStock(part,6000,2,0,&error));const auto result=c.layerProject().results.back().id;
    ASSERT_TRUE(c.placeManualResult(result,part,&error));ASSERT_TRUE(c.placeManualResult(result,part,&error));
    const auto placement=c.layerProject().results.back().placementItems.back();
    ASSERT_TRUE(c.rotateManualPlacement(result,placement.id,90,&error));c.setLayerResultContext(result);
    const auto before=c.captureProject().project;const auto scene=inspectViewPaths(c,inspectView(c));
    ASSERT_TRUE(scene.available())<<scene.unavailable.toStdString();ASSERT_EQ(scene.paths.size(),4);ASSERT_EQ(scene.travel.size(),3);
    EXPECT_EQ(scene.paths[2].key,c.layerProject().results.back().order[2]);
    EXPECT_EQ(scene.paths[2].placementId,placement.id);
    const auto& p=scene.paths[2].segments.front().nodes.front();const auto& q=local.paths[0].segments.front().nodes.front();
    EXPECT_NEAR(p.position.x,q.position.x+placement.offsetMm,1e-6);
    EXPECT_NEAR(p.position.y,-q.position.z,1e-6);EXPECT_NEAR(p.position.z,q.position.y,1e-6);
    EXPECT_NEAR(p.normal.x,q.normal.x,1e-6);EXPECT_NEAR(p.normal.y,-q.normal.z,1e-6);EXPECT_NEAR(p.normal.z,q.normal.y,1e-6);
    EXPECT_EQ(c.captureProject().project,before);
    const auto bounded=inspectViewPaths(c,inspectView(c),3);EXPECT_FALSE(bounded.available());EXPECT_TRUE(bounded.paths.empty());
    ASSERT_TRUE(c.setPartDemand(part,3));const auto stale=inspectViewPaths(c,inspectView(c));
    EXPECT_FALSE(stale.available());EXPECT_TRUE(stale.paths.empty());EXPECT_TRUE(stale.travel.empty());
}

TEST(ViewPathScene, MissingSourceCachePublishesNoPartialPlacedSceneOrGeneratedPaths) {
    DocumentController c;QString error;ASSERT_TRUE(c.createCircle(50,200,2,&error));
    const auto first=c.layerWorkspace().partId;ASSERT_TRUE(c.compileCamPaths(first,&error));
    ASSERT_TRUE(c.createCircle(50,100,2,&error));const auto second=c.layerWorkspace().partId;
    ASSERT_TRUE(c.createManualStock(first,6000,2,0,&error));const auto result=c.layerProject().results.back().id;
    ASSERT_TRUE(c.placeManualResult(result,first,&error));ASSERT_TRUE(c.placeManualResult(result,second,&error));
    c.setLayerResultContext(result);const auto before=c.captureProject().project;
    const auto scene=inspectViewPaths(c,inspectView(c));
    EXPECT_FALSE(scene.available());EXPECT_TRUE(scene.paths.empty());EXPECT_TRUE(scene.travel.empty());
    EXPECT_FALSE(c.camPaths(second));EXPECT_EQ(c.captureProject().project,before);
}

TEST(ViewCompletionUi, EveryFaceAndTypeActionUsesAcceptedRectangularGeometryIncludingRotatedResult) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();
    auto& profile=c->docMutable().profile;profile.type=ProfileType::Rectangular;
    profile.width=60;profile.height=40;profile.wallThickness=2;profile.length=200;
    auto prepared=c->prepareDxf("tests/fixtures/ltcp/view-rect-faces.dxf");ASSERT_TRUE(prepared.success);
    LayerImportOptions mapping;mapping.recognize=true;
    mapping.targets={{"BOTTOM",layerId(1)},{"RIGHT",layerId(2)},{"UP",layerId(3)},{"LEFT",layerId(4)}};
    QString error;ASSERT_TRUE(c->commitImport(prepared,mapping,&error))<<error.toStdString();
    auto before=c->captureProject().project;
    for(const auto& spec:{std::pair{"bottom",1},{"right",2},{"up",3},{"left",4}}) {
        r->action("select-"+QString(spec.first))->trigger();
        const auto inv=inspectView(*c);ASSERT_EQ(inv.selected.size(),1)<<spec.first;
        const auto selected=std::find_if(inv.contours.begin(),inv.contours.end(),[&](const auto& v){return inv.selected.contains(v.key);});
        ASSERT_NE(selected,inv.contours.end());EXPECT_EQ(selected->layer,layerId(spec.second));
    }
    r->action("select-cutoff")->trigger();EXPECT_TRUE(c->selectedFeatureIds().empty());
    r->action("select-hole")->trigger();EXPECT_EQ(c->selectedFeatureIds().size(),4);
    r->action("select-deselect")->trigger();EXPECT_TRUE(c->selectedFeatureIds().empty());
    r->action("select-reverse")->trigger();EXPECT_EQ(c->selectedFeatureIds().size(),4);
    EXPECT_EQ(c->captureProject().project,before);
    const auto part=c->layerWorkspace().partId;ASSERT_TRUE(c->createManualStock(part,6000,2,0,&error));
    const auto result=c->layerProject().results.back().id;ASSERT_TRUE(c->placeManualResult(result,part,&error));
    const auto placement=c->layerProject().results.back().placementItems.front().id;
    // Rectangle follows the Wave 2B symmetry law: only 0°/180° axial rolls.
    ASSERT_TRUE(c->rotateManualPlacement(result,placement,180,&error));c->setLayerResultContext(result);
    const auto bodies=w.findChild<TubeViewerWidget*>()->camSceneDiagnostics()["resultBodies"].toArray();
    const auto body=std::find_if(bodies.begin(),bodies.end(),[&](const auto& item){return item.toObject()["placement"].toString().toStdString()==placement;});
    ASSERT_NE(body,bodies.end());const auto bounds=body->toObject()["bounds"].toArray();
    EXPECT_NEAR(bounds[4].toDouble()-bounds[1].toDouble(),40,1e-5);
    EXPECT_NEAR(bounds[5].toDouble()-bounds[2].toDouble(),60,1e-5);
    const auto inventory=inspectView(*c);ASSERT_EQ(inventory.contours.size(),4);
    // World +Y comes from local +Z after the 180° roll about +X.
    ViewFilter filter;filter.face="up";
    const auto selected=queryViewSelection(inventory,filter);ASSERT_EQ(selected.size(),1);
    const auto match=std::find_if(inventory.contours.begin(),inventory.contours.end(),[&](const auto& v){return selected.contains(v.key);});
    EXPECT_EQ(match->layer,layerId(1));
}

TEST(ViewCompletionUi, AllEightLayerActionsAndCameraActionsKeepDocumentAndSelectionContracts) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();
    auto* v=w.findChild<TubeViewerWidget*>();QString error;ASSERT_TRUE(c->createCircle(50,200,2,&error));
    for(int slot=1;slot<=8;++slot) {
        auto assign=c->beginLayerAssign();assign.all=true;assign.target=layerId(slot);c->commitAssign(assign);
        const auto before=c->captureProject().project;
        r->action(QString("select-layer-%1").arg(slot))->trigger();EXPECT_EQ(c->selectedFeatureIds().size(),2);
        r->action(QString("select-layer-%1").arg(slot%8+1))->trigger();EXPECT_TRUE(c->selectedFeatureIds().empty());
        EXPECT_EQ(c->captureProject().project,before);
    }
    const auto before=c->captureProject().project;c->selectAllFeatures();const auto selected=c->selectedFeatureIds();
    for(const auto& name:{"front","rear","left","right","top","bottom","full"}) {
        ASSERT_TRUE(r->action("view-"+QString(name))->isEnabled());r->action("view-"+QString(name))->trigger();
        const auto camera=v->camSceneDiagnostics().value("camera").toObject();
        const auto eye=camera["eye"].toArray(),center=camera["center"].toArray();
        r->action("display-adapt")->trigger();const auto fit=v->camSceneDiagnostics().value("camera").toObject();
        const auto fitEye=fit["eye"].toArray(),fitCenter=fit["center"].toArray();
        for(int axis=0;axis<3;++axis)EXPECT_NEAR(center[axis].toDouble()-eye[axis].toDouble(),fitCenter[axis].toDouble()-fitEye[axis].toDouble(),1e-5);
    }
    EXPECT_EQ(c->selectedFeatureIds(),selected);EXPECT_EQ(c->captureProject().project,before);
}

TEST(ViewCompletionUi, RealLeadAndJointRolesStaySeparateInResultAndAllDisplayFlagsAreViewOnly) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();
    auto* v=w.findChild<TubeViewerWidget*>();QString error;ASSERT_TRUE(c->createCircle(50,200,2,&error));
    const auto part=c->layerWorkspace().partId;
    auto lead=c->beginCraft(CraftOperation::Lead);lead.request.all=true;lead.request.settings=LeadIntent{};c->commitCraft(lead);
    auto joint=c->beginCraft(CraftOperation::Microjoint);joint.request.all=true;joint.request.settings=MicrojointIntent{};c->commitCraft(joint);
    ASSERT_TRUE(c->createManualStock(part,6000,2,0,&error));const auto result=c->layerProject().results.back().id;
    ASSERT_TRUE(c->placeManualResult(result,part,&error));c->setLayerResultContext(result);
    const auto before=c->captureProject().project;ASSERT_EQ(v->camSceneDiagnostics()["placedPathCount"].toInt(),2);
    int leads=0,gaps=0;
    for(const auto& value:v->camSceneDiagnostics()["wires"].toArray()) {
        const auto wire=value.toObject();const auto role=static_cast<CamPathRole>(wire["role"].toInt());
        if(role==CamPathRole::LeadIn||role==CamPathRole::LeadOut){++leads;EXPECT_FALSE(wire["pickable"].toBool());EXPECT_DOUBLE_EQ(wire["width"].toDouble(),2);}
        if(role==CamPathRole::MicrojointGap){++gaps;EXPECT_FALSE(wire["pickable"].toBool());EXPECT_NE(wire["lineType"].toInt(),0);}
    }
    EXPECT_EQ(leads,4);EXPECT_EQ(gaps,10);
    r->action("display-lead")->trigger();
    for(const auto& value:v->camSceneDiagnostics()["wires"].toArray()) {
        const auto wire=value.toObject();const auto role=static_cast<CamPathRole>(wire["role"].toInt());
        if(role==CamPathRole::LeadIn||role==CamPathRole::LeadOut)EXPECT_DOUBLE_EQ(wire["width"].toDouble(),5);
    }
    r->action("display-lead")->trigger();
    for(const auto& id:{"rendering","serial","starts","normals","processing","travel","section","axes","unclosed","layout"}) {
        auto* action=r->action("display-"+QString(id));ASSERT_TRUE(action->isEnabled())<<id;
        const bool checked=action->isChecked();action->trigger();EXPECT_NE(action->isChecked(),checked);
        action->trigger();EXPECT_EQ(action->isChecked(),checked);EXPECT_EQ(c->captureProject().project,before)<<id;
    }
    r->action("select-all")->trigger();EXPECT_EQ(v->property("resultReviewSelection").toStringList().size(),2);
    r->action("select-deselect")->trigger();EXPECT_TRUE(v->property("resultReviewSelection").toStringList().isEmpty());
    EXPECT_EQ(c->captureProject().project,before);
}

TEST(ViewCompletionUi, OpenAcceptedDxfHasRealUnclosedHighlightAndAdvancedEscapeCancels) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();auto* v=w.findChild<TubeViewerWidget*>();
    auto& profile=c->docMutable().profile;profile.outerRadius=25;profile.length=200;profile.wallThickness=2;
    auto prepared=c->prepareDxf("tests/fixtures/ltcp/cv-hole-mark.dxf");ASSERT_TRUE(prepared.success);
    LayerImportOptions mapping;mapping.recognize=true;mapping.targets={{"CUT",layerId(2)},{"MARK",layerId(8)}};
    QString error;ASSERT_TRUE(c->commitImport(prepared,mapping,&error));
    EXPECT_EQ(v->camSceneDiagnostics()["starts"].toArray().size(),2)
        <<"Every accepted raw contour, including a two-point open mark, needs its own entry marker";
    const auto before=c->captureProject().project;r->action("select-hole")->trigger();EXPECT_EQ(c->selectedFeatureIds().size(),1);
    r->action("display-unclosed")->trigger();EXPECT_GT(v->viewToolDiagnostics()["overlayCount"].toInt(),0);
    r->action("display-unclosed")->trigger();EXPECT_EQ(v->viewToolDiagnostics()["overlayCount"].toInt(),0);
    const auto selected=c->selectedFeatureIds();r->action("select-advanced")->trigger();
    auto* dialog=w.findChild<QDialog*>("viewAdvancedDialog");ASSERT_NE(dialog,nullptr);ASSERT_TRUE(dialog->isVisible());
    dialog->findChild<QRadioButton*>("range-3")->setChecked(true);
    QKeyEvent escape(QEvent::KeyPress,Qt::Key_Escape,Qt::NoModifier);QApplication::sendEvent(dialog,&escape);
    EXPECT_FALSE(dialog->isVisible());EXPECT_EQ(c->selectedFeatureIds(),selected);EXPECT_EQ(c->captureProject().project,before);
}

TEST(ViewCompletionUi, ResultLayoutAndMeasureCaptionsRemainReadableBelowSummary) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();
    auto* v=w.findChild<TubeViewerWidget*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));
    const auto part=c->layerWorkspace().partId;
    ASSERT_TRUE(c->createManualStock(part,6000,2,0,&error));
    const auto result=c->layerProject().results.back().id;
    ASSERT_TRUE(c->placeManualResult(result,part,&error));c->setLayerResultContext(result);
    const auto before=c->captureProject().project;
    r->action("display-layout")->trigger();r->action("tool-measure")->trigger();
    QApplication::processEvents();
    auto* summary=v->findChild<QLabel*>("tubeInfoOverlay");
    auto* layout=v->findChild<QLabel*>("viewLayoutInfo");
    auto* prompt=v->findChild<QLabel*>("viewMeasureNote");
    ASSERT_TRUE(summary&&layout&&prompt);
    for(const auto& size:{QSize(1366,768),QSize(1024,768)}) {
        w.resize(size);QApplication::processEvents();
        ASSERT_TRUE(summary->isVisible());ASSERT_TRUE(layout->isVisible());ASSERT_TRUE(prompt->isVisible());
        EXPECT_GT(layout->y(),summary->geometry().bottom());
        EXPECT_GT(prompt->y(),layout->geometry().bottom());
        EXPECT_TRUE(v->rect().contains(layout->geometry()));
        EXPECT_TRUE(v->rect().contains(prompt->geometry()));
    }
    r->action("display-layout")->trigger();QApplication::processEvents();
    EXPECT_FALSE(layout->isVisible());EXPECT_GT(prompt->y(),summary->geometry().bottom());
    EXPECT_EQ(c->captureProject().project,before);
}

TEST(ViewCompletionUi, ResultFitKeepsActualEntryPointsAbovePlacementAndPlaybackOverlays) {
    MainWindow w;w.resize(1366,768);w.show();QApplication::processEvents();
    auto* c=w.findChild<DocumentController*>();auto* r=w.findChild<RibbonToolbar*>();
    auto* v=w.findChild<TubeViewerWidget*>();QString error;
    ASSERT_TRUE(c->createCircle(50,200,2,&error));const auto part=c->layerWorkspace().partId;
    ASSERT_TRUE(c->setPartDemand(part,3));
    auto craft=c->beginCraft(CraftOperation::Start);craft.request.all=true;
    StartIntent start;start.angle=90;craft.request.settings=start;c->commitCraft(craft);
    ASSERT_TRUE(c->createManualStock(part,6000,2,0,&error));const auto result=c->layerProject().results.back().id;
    for(int i=0;i<3;++i)ASSERT_TRUE(c->placeManualResult(result,part,&error));
    c->setLayerResultContext(result);QApplication::processEvents();
    auto* strip=v->findChild<QWidget*>("placementStrip");ASSERT_NE(strip,nullptr);ASSERT_TRUE(strip->isVisible());
    const auto before=c->captureProject().project;
    for(const auto& id:{"view-full","display-adapt"}) {
        r->action(id)->trigger();QApplication::processEvents();
        const auto entries=v->camSceneDiagnostics()["starts"].toArray();ASSERT_EQ(entries.size(),6);
        for(const auto& entry:entries) {
            const auto pixel=entry.toObject()["pixel"].toArray();
            EXPECT_GT(pixel[1].toInt(),60) << id;
            EXPECT_LT(pixel[1].toInt()+4,strip->y()) << id << " " << QJsonDocument(entry.toObject()).toJson().toStdString();
        }
    }
    EXPECT_EQ(c->captureProject().project,before);
}
