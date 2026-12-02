#include <ui/MainWindow.h>
#include <ui/TubeViewerWidget.h>
#include <ui/DocumentController.h>
#include <ui/RibbonToolbar.h>
#include <QApplication>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QRegularExpression>
#include <limits>
#include <algorithm>
#include <QMouseEvent>
#include <QMenu>
#include <QToolButton>
#include <QWidgetAction>
#include <gtest/gtest.h>

using namespace ltc;

TEST(CamViewerUi, ClosedContourSerialUsesVisibleSurfaceWithoutMovingPathEntry) {
    MainWindow window; window.resize(1366,768); window.show(); QApplication::processEvents();
    auto* c=window.findChild<DocumentController*>(); auto* viewer=window.findChild<TubeViewerWidget*>();
    ASSERT_NE(c,nullptr); ASSERT_NE(viewer,nullptr);
    QString error; ASSERT_TRUE(c->createCircle(50,200,2,&error));
    auto draft=c->beginCraft(CraftOperation::Start); draft.request.all=true;
    StartIntent start; start.angle=180; draft.request.settings=start; c->commitCraft(draft);
    ASSERT_TRUE(c->camPathPresentation().scene);
    const auto project=c->captureProject().project;
    const auto entries=viewer->camSceneDiagnostics().value("starts").toArray();
    auto* serialAction=window.findChild<RibbonToolbar*>()->action("display-serial");
    // These must be side views of the cylinder: VW-04 now defines Front/Rear
    // along +/-X, where radial surface normals are tangent to the view. Keep
    // the original four-sided visibility regression using the approved names.
    for (const auto& preset : {"top","bottom","left","right"}) {
        viewer->setViewPreset(preset); QApplication::processEvents();
        const auto serials=viewer->findChildren<QLabel*>(QRegularExpression("camSerial-.*"));
        ASSERT_EQ(serials.size(),2);
        for (auto* label:serials) EXPECT_TRUE(label->isVisible()) << preset;
        serialAction->trigger();
        for (auto* label:serials) EXPECT_FALSE(label->isVisible());
        serialAction->trigger();
        for (auto* label:serials) EXPECT_TRUE(label->isVisible()) << preset;
        const auto moved=viewer->camSceneDiagnostics().value("starts").toArray();
        ASSERT_EQ(moved.size(),entries.size());
        for(qsizetype i=0;i<moved.size();++i)
            EXPECT_EQ(moved[i].toObject().value("position"),entries[i].toObject().value("position"));
    }
    EXPECT_EQ(c->captureProject().project,project);
}

TEST(CamViewerUi, TypedSerialsFaceTheCameraAndFollowDisplayAndSelection) {
    MainWindow window;window.resize(1366,768);window.show();QApplication::processEvents();
    auto* c=window.findChild<DocumentController*>();auto* viewer=window.findChild<TubeViewerWidget*>();
    ASSERT_NE(c,nullptr);ASSERT_NE(viewer,nullptr);
    auto& profile=c->docMutable().profile;profile.outerRadius=25;profile.length=200;profile.wallThickness=2;
    const auto source=c->prepareDxf("tests/fixtures/ltcp/cv-hole-mark.dxf");ASSERT_TRUE(source.success);
    LayerImportOptions mapping;mapping.recognize=true;mapping.targets={{"CUT",layerId(2)},{"MARK",layerId(8)}};
    QString error;ASSERT_TRUE(c->commitImport(source,mapping,&error))<<error.toStdString();
    ASSERT_TRUE(c->compileCamPaths(c->layerWorkspace().partId,&error))<<error.toStdString();
    viewer->setViewPreset("top");QApplication::processEvents();
    auto* hole=viewer->findChild<QLabel*>("camSerial-1");auto* mark=viewer->findChild<QLabel*>("camSerial-2");
    ASSERT_NE(hole,nullptr);ASSERT_NE(mark,nullptr);
    EXPECT_TRUE(hole->isVisible());EXPECT_TRUE(mark->isVisible());
    const auto unselectedStyle=hole->styleSheet();
    c->selectFeature(c->doc().features.features.front().id);
    EXPECT_NE(hole->styleSheet(),unselectedStyle);
    const auto project=c->captureProject().project;
    auto* display=window.findChild<RibbonToolbar*>()->action("display-serial");
    display->trigger();EXPECT_FALSE(hole->isVisible());EXPECT_FALSE(mark->isVisible());
    display->trigger();EXPECT_TRUE(hole->isVisible());EXPECT_TRUE(mark->isVisible());
    viewer->setViewPreset("bottom");QApplication::processEvents();
    EXPECT_FALSE(hole->isVisible());EXPECT_FALSE(mark->isVisible());
    EXPECT_EQ(c->captureProject().project,project);
}

TEST(CamViewerUi, DisplayDropdownUsesApprovedRibbonAnchorWithoutHeadingOrShade) {
    MainWindow window; window.resize(1366, 768); window.show(); QApplication::processEvents();
    auto *ribbon = window.findChild<RibbonToolbar*>(); ASSERT_NE(ribbon, nullptr);
    auto *button = ribbon->findChild<QToolButton*>("tool-display"); ASSERT_NE(button, nullptr);
    auto *menu = ribbon->displayAction()->menu(); ASSERT_NE(menu, nullptr);
    menu->popup(button->mapToGlobal(QPoint(0, button->height())));
    QApplication::processEvents();
    EXPECT_EQ(menu->pos(), button->mapToGlobal(QPoint(1, button->height()+7)));
    EXPECT_EQ(menu->width(), 254);
    EXPECT_EQ(menu->actions().size(), 14);
    EXPECT_LE(menu->height(), 346);
    for (auto *action : menu->actions()) EXPECT_EQ(qobject_cast<QWidgetAction*>(action), nullptr);
    auto *shade = window.findChild<QWidget*>("workspaceMenuShade");
    EXPECT_TRUE(!shade || !shade->isVisible());
    menu->close();
}

TEST(CamViewerUi, DisplayRenderingModeSharesViewPreferenceWithoutEditingProject) {
    MainWindow window;
    auto *c = window.findChild<DocumentController*>();
    auto *ribbon = window.findChild<RibbonToolbar*>();
    ASSERT_NE(c, nullptr); ASSERT_NE(ribbon, nullptr);
    auto *rendering = ribbon->action("display-rendering");
    ASSERT_NE(rendering, nullptr);
    QList<QAction*> choices;
    for (auto *action : ribbon->displayAction()->menu()->actions())
        if (action->isCheckable()) choices.push_back(action);
    ASSERT_EQ(choices.size(), 11);
    EXPECT_EQ(choices.front(), rendering);
    EXPECT_EQ(rendering->text(), "Rendering mode");
    EXPECT_TRUE(rendering->isCheckable()); EXPECT_TRUE(rendering->isChecked());
    QAction *legacy = nullptr;
    for (auto *action : window.findChildren<QAction*>())
        if (action != rendering && action->text() == "Rendering mode") legacy = action;
    ASSERT_NE(legacy, nullptr);
    QString error; ASSERT_TRUE(c->createCircle(50, 200, 2, &error));
    ASSERT_TRUE(c->compileCamPaths(c->layerWorkspace().partId, &error));
    const auto project = c->captureProject().project;
    const auto scene = c->camPathPresentation().scene;
    rendering->trigger();
    EXPECT_FALSE(rendering->isChecked()); EXPECT_FALSE(legacy->isChecked());
    legacy->trigger();
    EXPECT_TRUE(rendering->isChecked()); EXPECT_TRUE(legacy->isChecked());
    EXPECT_TRUE(ribbon->action("display-starts")->isChecked());
    EXPECT_TRUE(ribbon->action("display-serial")->isChecked());
    EXPECT_TRUE(ribbon->action("display-axes")->isChecked());
    EXPECT_EQ(c->captureProject().project, project);
    EXPECT_EQ(c->camPathPresentation().scene, scene);
}

TEST(CamViewerUi, ApplyPublishesTypedSceneAndViewChangesPreserveCameraAndProject) {
    MainWindow window;
    window.resize(1000, 720); window.show(); QApplication::processEvents();
    auto *controller = window.findChild<DocumentController*>();
    auto *viewer = window.findChild<TubeViewerWidget*>();
    auto *ribbon = window.findChild<RibbonToolbar*>();
    ASSERT_NE(controller, nullptr); ASSERT_NE(viewer, nullptr); ASSERT_NE(ribbon, nullptr);
    QString error;
    ASSERT_TRUE(controller->createCircle(50, 200, 2, &error));
    auto draft = controller->beginCraft(CraftOperation::Start);
    auto start = StartIntent{}; start.angle = 90;
    draft.request.all = true; draft.request.settings = start;
    controller->commitCraft(draft);
    const auto scene = controller->camPathPresentation().scene;
    ASSERT_TRUE(scene);
    const auto info = viewer->camSceneDiagnostics();
    EXPECT_EQ(info.value("partId").toString().toStdString(), scene->partId);
    EXPECT_EQ(info.value("rawWireCount").toInt(), 0);
    EXPECT_EQ(info.value("pickableContourCount").toInt(), 2);
    EXPECT_TRUE(window.findChild<QLabel*>("contextPreviewStatus")->text().contains("CAM geometry current"));
    EXPECT_EQ(viewer->findChild<QLabel*>("playbackScope")->text(), "Part · 2 contours");
    EXPECT_EQ(viewer->findChildren<QLabel*>(QRegularExpression("camPathStart-.*")).size(), 2);
    const auto project = controller->captureProject().project;
    viewer->setViewPreset("front");
    const auto camera = viewer->camSceneDiagnostics().value("camera");
    controller->selectAllFeatures(); controller->setActiveViewLayer(8);
    ribbon->action("display-starts")->trigger();
    ribbon->action("display-serial")->trigger();
    EXPECT_EQ(controller->captureProject().project, project);
    EXPECT_EQ(viewer->camSceneDiagnostics().value("camera"), camera);
    EXPECT_EQ(viewer->camSceneDiagnostics().value("partId"), info.value("partId"));
    auto assign = controller->beginLayerAssign(); assign.all = true; assign.target = layerId(2);
    controller->commitAssign(assign);
    EXPECT_TRUE(viewer->camSceneDiagnostics().value("partId").toString().isEmpty());
    EXPECT_FALSE(window.findChild<QLabel*>("contextPreviewStatus")->text().contains("CAM geometry current"));
    EXPECT_TRUE(viewer->findChildren<QLabel*>(QRegularExpression("camPathStart-.*")).isEmpty());
}

TEST(CamViewerUi, FitAllKeepsPathEntriesClearOfPlaybackAndStatusOverlays) {
    TubeViewerWidget viewer; viewer.resize(1036, 462); viewer.show(); QApplication::processEvents();
    DocumentController c; QString error;
    ASSERT_TRUE(c.createCircle(50, 200, 2, &error));
    auto draft = c.beginCraft(CraftOperation::Start); draft.request.all = true;
    StartIntent start; start.angle = 180; draft.request.settings = start; c.commitCraft(draft);
    const auto presentation = c.camPathPresentation(); ASSERT_TRUE(presentation.scene);
    viewer.displayTube(c.doc().profile);
    ASSERT_TRUE(viewer.displayCamPathScene(*presentation.scene));
    viewer.setViewPreset("full"); viewer.fitAll(); QApplication::processEvents();
    const auto markers = viewer.camSceneDiagnostics().value("starts").toArray(); ASSERT_EQ(markers.size(), 2);
    for (const auto& marker : markers) {
        const auto pixel = marker.toObject().value("pixel").toArray(); ASSERT_EQ(pixel.size(), 2);
        EXPECT_GE(pixel[0].toInt(), 18); EXPECT_LE(pixel[0].toInt(), viewer.width()-18);
        EXPECT_GE(pixel[1].toInt(), 32); EXPECT_LE(pixel[1].toInt(), viewer.height()-105);
    }
}

TEST(CamViewerUi, SourceOnlyBoundariesDoNotAdvertiseCraftPathStarts) {
    TubeViewerWidget viewer; viewer.resize(640, 480); viewer.show(); QApplication::processEvents();
    DocumentController c; QString error;
    ASSERT_TRUE(c.createCircle(50, 200, 2, &error));
    viewer.displayTube(c.doc().profile);
    viewer.displayFeatureBoundaries(c.doc().features);
    EXPECT_TRUE(viewer.findChildren<QLabel*>(QRegularExpression("pathStart-.*")).isEmpty());
    EXPECT_FALSE(viewer.findChildren<QLabel*>(QRegularExpression("boundarySerial-.*")).isEmpty());
}

TEST(CamViewerUi, MalformedSceneClearsPriorCamObjectsAndDoesNotPublishPartialWire) {
    TubeViewerWidget viewer;
    viewer.resize(640, 480); viewer.show(); QApplication::processEvents();
    DocumentController controller; QString error;
    ASSERT_TRUE(controller.createCircle(50, 200, 2, &error));
    ASSERT_TRUE(controller.compileCamPaths(controller.layerWorkspace().partId, &error));
    auto presentation = controller.camPathPresentation(); ASSERT_TRUE(presentation.scene);
    ASSERT_TRUE(viewer.displayCamPathScene(*presentation.scene));
    auto invalid = *presentation.scene;
    invalid.segments.back().nodes.back().position.x = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(viewer.displayCamPathScene(invalid));
    EXPECT_TRUE(viewer.camSceneDiagnostics().value("partId").toString().isEmpty());
    EXPECT_EQ(viewer.camSceneDiagnostics().value("wireCount").toInt(), 0);
}

TEST(CamViewerUi, RoleObjectsKeepEntryRawReferenceAndBeamOffSemantics) {
    TubeViewerWidget viewer; viewer.resize(640, 480); viewer.show(); QApplication::processEvents();
    DocumentController c; QString error;
    ASSERT_TRUE(c.createCircle(50, 200, 2, &error));
    auto lead = c.beginCraft(CraftOperation::Lead); lead.request.all = true;
    lead.request.settings = LeadIntent{}; c.commitCraft(lead);
    auto presentation = c.camPathPresentation(); ASSERT_TRUE(presentation.scene);
    ASSERT_TRUE(viewer.displayCamPathScene(*presentation.scene));
    auto info = viewer.camSceneDiagnostics();
    EXPECT_EQ(info.value("rawWireCount").toInt(), 0);
    const auto firstMotion = std::find_if(presentation.scene->segments.begin(), presentation.scene->segments.end(),
        [](const auto& s) { return !s.rawReference; });
    ASSERT_NE(firstMotion, presentation.scene->segments.end());
    const auto position = info.value("starts").toArray().first().toObject().value("position").toArray();
    EXPECT_NEAR(position[0].toDouble(), firstMotion->nodes.front().position.x, 1e-9);
    EXPECT_NEAR(position[1].toDouble(), firstMotion->nodes.front().position.y, 1e-9);
    EXPECT_NEAR(position[2].toDouble(), firstMotion->nodes.front().position.z, 1e-9);
    for (const auto& value : info.value("wires").toArray()) {
        const auto wire = value.toObject(); const auto role = wire.value("role").toInt();
        if (role == static_cast<int>(CamPathRole::LeadIn) || role == static_cast<int>(CamPathRole::LeadOut)) {
            EXPECT_FALSE(wire.value("pickable").toBool());
            EXPECT_EQ(wire.value("lineType").toInt() == 0, role == static_cast<int>(CamPathRole::LeadIn));
        }
    }
    viewer.setShowPathStarts(false);
    for (auto* marker : viewer.findChildren<QLabel*>(QRegularExpression("camPathStart-.*")))
        EXPECT_TRUE(marker->isHidden());

    auto compensation = c.beginCraft(CraftOperation::Compensation); compensation.request.all = true;
    compensation.request.settings = CompensationIntent{.2, CompensationSide::Outward}; c.commitCraft(compensation);
    presentation = c.camPathPresentation(); ASSERT_TRUE(presentation.scene);
    ASSERT_TRUE(viewer.displayCamPathScene(*presentation.scene)); info = viewer.camSceneDiagnostics();
    EXPECT_GT(info.value("rawWireCount").toInt(), 0);
    for (const auto& value : info.value("wires").toArray()) if (value.toObject().value("raw").toBool()) {
        const auto wire = value.toObject(); EXPECT_FALSE(wire.value("pickable").toBool());
        const auto color = wire.value("color").toArray();
        EXPECT_NEAR(color[0].toDouble(), 1, 1e-6); EXPECT_NEAR(color[1].toDouble(), 1, 1e-6);
        EXPECT_NEAR(color[2].toDouble(), 1, 1e-6);
    }

    DocumentController jointSource; ASSERT_TRUE(jointSource.createCircle(50, 200, 2, &error));
    auto joint = jointSource.beginCraft(CraftOperation::Microjoint); joint.request.all = true;
    joint.request.settings = MicrojointIntent{}; jointSource.commitCraft(joint);
    presentation = jointSource.camPathPresentation(); ASSERT_TRUE(presentation.scene);
    ASSERT_TRUE(viewer.displayCamPathScene(*presentation.scene)); info = viewer.camSceneDiagnostics();
    int gaps = 0;
    for (const auto& value : info.value("wires").toArray()) {
        const auto wire = value.toObject();
        if (wire.value("role").toInt() == static_cast<int>(CamPathRole::MicrojointGap)) {
            ++gaps; EXPECT_FALSE(wire.value("pickable").toBool()); EXPECT_NE(wire.value("lineType").toInt(), 0);
        }
    }
    EXPECT_EQ(gaps, 10); EXPECT_EQ(info.value("pickableContourCount").toInt(), 2);
}

TEST(CamViewerUi, NativePickingAndResultTransitionsRetainQualifiedCurrentPartScope) {
    MainWindow window; window.resize(1000, 720); window.show(); QApplication::processEvents();
    auto *c = window.findChild<DocumentController*>(); auto *viewer = window.findChild<TubeViewerWidget*>();
    ASSERT_NE(c, nullptr); ASSERT_NE(viewer, nullptr); QString error;
    ASSERT_TRUE(c->createCircle(50, 200, 2, &error)); const auto first = c->layerWorkspace().partId;
    auto start = c->beginCraft(CraftOperation::Start); start.request.all = true;
    StartIntent settings; settings.angle = 90; start.request.settings = settings; c->commitCraft(start);
    viewer->setViewPreset("front"); viewer->fitAll(); QApplication::processEvents();
    const auto markers = viewer->camSceneDiagnostics().value("starts").toArray(); ASSERT_FALSE(markers.isEmpty());
    const auto pixel = markers.first().toObject().value("pixel").toArray();
    ASSERT_EQ(pixel.size(), 2) << QJsonDocument(viewer->camSceneDiagnostics()).toJson().toStdString();
    int contourHits = 0, tubeHits = 0, emptyHits = 0;
    QObject::connect(viewer, &TubeViewerWidget::contourClicked, [&](const ContourRef&) { ++contourHits; });
    QObject::connect(viewer, &TubeViewerWidget::tubeClicked, [&] { ++tubeHits; });
    QObject::connect(viewer, &TubeViewerWidget::emptyClicked, [&] { ++emptyHits; });
    const QPointF local(pixel[0].toInt(), pixel[1].toInt()); const QPointF global(viewer->mapToGlobal(local.toPoint()));
    QMouseEvent press(QEvent::MouseButtonPress, local, global, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease, local, global, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(viewer, &press); QApplication::sendEvent(viewer, &release);
    SCOPED_TRACE(QJsonDocument(viewer->camSceneDiagnostics()).toJson().toStdString());
    EXPECT_EQ(contourHits, 1) << "tube=" << tubeHits << " empty=" << emptyHits;
    EXPECT_EQ(c->selectedFeatureIds().size(), 1u);
    ASSERT_TRUE(c->autoNest(NestScope::All, {}, 6000, 2, 0, &error));
    const auto result = c->layerProject().results.front().id;
    c->setLayerResultContext(result);
    EXPECT_TRUE(viewer->camSceneDiagnostics().value("partId").toString().isEmpty());
    EXPECT_TRUE(viewer->findChildren<QLabel*>(QRegularExpression("camPathStart-.*")).isEmpty());
    ASSERT_TRUE(c->activatePart(first));
    EXPECT_EQ(viewer->camSceneDiagnostics().value("partId").toString().toStdString(), first);
    ASSERT_TRUE(c->createCircle(80, 100, 2, &error));
    EXPECT_TRUE(viewer->camSceneDiagnostics().value("partId").toString().isEmpty());
    ASSERT_TRUE(c->activatePart(first));
    EXPECT_EQ(viewer->camSceneDiagnostics().value("partId").toString().toStdString(), first);
    ASSERT_TRUE(c->newProject(true));
    EXPECT_TRUE(viewer->camSceneDiagnostics().value("partId").toString().isEmpty());
}
