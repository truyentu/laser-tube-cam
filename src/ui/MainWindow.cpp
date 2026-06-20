#include "MainWindow.h"
#include <QToolBar>
#include <QDockWidget>
#include <QFileDialog>
#include <QMessageBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QSplitter>
#include <fstream>
#include <geometry/api/GeometryFactory.h>
#include <import/DxfImportStage.h>
#include <import/StepImportStage.h>

namespace ltc {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle("Laser Tube CAM — MVP");
    resize(1200, 700);

    // Default tube profile
    doc_.profile.type = ProfileType::Round;
    doc_.profile.outerRadius = 30.0;
    doc_.profile.length = 1000.0;
    doc_.profile.wallThickness = 2.0;
    doc_.machine.type = MachineType::XA;
    doc_.machine.xAxis.maxVelocity = 20000.0;
    doc_.machine.aAxis.maxVelocity = 36000.0;
    doc_.selectedPostName = "custom";

    setupUi();
}

void MainWindow::setupUi() {
    setupToolbar();
    setupFeatureTree();
    setupCenterPanel();
    setupParamsPanel();
    setupAnimationPanel();

    statusLabel_ = new QLabel("Ready");
    statusBar()->addWidget(statusLabel_, 1);
}

void MainWindow::setupToolbar() {
    auto* toolbar = addToolBar("Main");
    toolbar->setMovable(false);

    auto* openAction = toolbar->addAction("Open DXF");
    connect(openAction, &QAction::triggered, this, &MainWindow::onOpenDxf);

    auto* openStepAction = toolbar->addAction("Open STEP");
    connect(openStepAction, &QAction::triggered, this, &MainWindow::onOpenStep);

    auto* genAction = toolbar->addAction("Generate");
    connect(genAction, &QAction::triggered, this, &MainWindow::onGenerate);

    auto* exportAction = toolbar->addAction("Export G-code");
    connect(exportAction, &QAction::triggered, this, &MainWindow::onExport);
}

void MainWindow::setupFeatureTree() {
    auto* dock = new QDockWidget("Features", this);
    dock->setAllowedAreas(Qt::LeftDockWidgetArea);

    featureTree_ = new QTreeWidget();
    featureTree_->setHeaderLabels({"ID", "Type", "X (mm)", "A (°)"});
    featureTree_->setColumnCount(4);

    dock->setWidget(featureTree_);
    addDockWidget(Qt::LeftDockWidgetArea, dock);
}

void MainWindow::setupCenterPanel() {
    // Splitter: 3D viewer (top) + tabs (bottom)
    auto* splitter = new QSplitter(Qt::Vertical);

    viewer_ = new TubeViewerWidget();
    splitter->addWidget(viewer_);

    centerTabs_ = new QTabWidget();

    gcodeView_ = new QPlainTextEdit();
    gcodeView_->setReadOnly(true);
    gcodeView_->setFont(QFont("Consolas", 9));
    centerTabs_->addTab(gcodeView_, "G-code");

    logView_ = new QPlainTextEdit();
    logView_->setReadOnly(true);
    logView_->setFont(QFont("Consolas", 9));
    centerTabs_->addTab(logView_, "Log");

    splitter->addWidget(centerTabs_);
    splitter->setStretchFactor(0, 7);  // viewer 70%
    splitter->setStretchFactor(1, 3);  // tabs 30%

    setCentralWidget(splitter);
}

void MainWindow::setupParamsPanel() {
    auto* dock = new QDockWidget("Parameters", this);
    dock->setAllowedAreas(Qt::RightDockWidgetArea);

    auto* container = new QWidget();
    auto* layout = new QFormLayout(container);

    // Tube params
    tubeRadius_ = new QDoubleSpinBox();
    tubeRadius_->setRange(1.0, 500.0);
    tubeRadius_->setValue(doc_.profile.outerRadius);
    tubeRadius_->setSuffix(" mm");
    layout->addRow("Tube Radius:", tubeRadius_);

    tubeLength_ = new QDoubleSpinBox();
    tubeLength_->setRange(10.0, 12000.0);
    tubeLength_->setValue(doc_.profile.length);
    tubeLength_->setSuffix(" mm");
    layout->addRow("Tube Length:", tubeLength_);

    // Process params
    kerfWidth_ = new QDoubleSpinBox();
    kerfWidth_->setRange(0.0, 2.0);
    kerfWidth_->setValue(doc_.params.kerf.width);
    kerfWidth_->setSingleStep(0.01);
    kerfWidth_->setDecimals(3);
    kerfWidth_->setSuffix(" mm");
    layout->addRow("Kerf Width:", kerfWidth_);

    feedrate_ = new QDoubleSpinBox();
    feedrate_->setRange(100.0, 50000.0);
    feedrate_->setValue(doc_.params.cutting.feedrate);
    feedrate_->setSuffix(" mm/min");
    layout->addRow("Feedrate:", feedrate_);

    power_ = new QDoubleSpinBox();
    power_->setRange(0.0, 10000.0);
    power_->setValue(doc_.params.cutting.power);
    power_->setSuffix(" W");
    layout->addRow("Power:", power_);

    dock->setWidget(container);
    addDockWidget(Qt::RightDockWidgetArea, dock);
}

void MainWindow::setupAnimationPanel() {
    animController_ = new AnimationController(this);

    auto* animBar = addToolBar("Animation");
    animBar->setMovable(false);

    playBtn_ = new QPushButton("▶ Play");
    stopBtn_ = new QPushButton("⏹ Stop");
    speedSlider_ = new QSlider(Qt::Horizontal);
    speedSlider_->setRange(1, 100);
    speedSlider_->setValue(10);
    speedSlider_->setMaximumWidth(100);
    progressSlider_ = new QSlider(Qt::Horizontal);
    progressSlider_->setMinimumWidth(200);
    animStatus_ = new QLabel("Ready");

    animBar->addWidget(playBtn_);
    animBar->addWidget(stopBtn_);
    animBar->addWidget(new QLabel(" Speed:"));
    animBar->addWidget(speedSlider_);
    animBar->addWidget(new QLabel(" "));
    animBar->addWidget(progressSlider_);
    animBar->addWidget(animStatus_);

    playBtn_->setEnabled(false);
    stopBtn_->setEnabled(false);

    // Connections
    connect(playBtn_, &QPushButton::clicked, this, [this]{
        if (animController_->isPlaying()) {
            animController_->pause();
            playBtn_->setText(QString::fromUtf8("▶ Play"));
        } else {
            animController_->play();
            playBtn_->setText(QString::fromUtf8("⏸ Pause"));
        }
    });

    connect(stopBtn_, &QPushButton::clicked, this, [this]{
        animController_->stop();
        playBtn_->setText(QString::fromUtf8("▶ Play"));
    });

    connect(speedSlider_, &QSlider::valueChanged, this, [this](int val){
        animController_->setSpeed(val / 10.0);
    });

    connect(progressSlider_, &QSlider::sliderMoved, this, [this](int val){
        animController_->seekTo(val);
    });

    connect(animController_, &AnimationController::positionChanged,
        this, [this](double x, double a, bool laserOn){
            viewer_->updateFrame(x, a, laserOn);
        });

    connect(animController_, &AnimationController::progressChanged,
        this, [this](int index, int total){
            progressSlider_->setRange(0, total);
            progressSlider_->setValue(index);
            animStatus_->setText(animController_->statusText());
        });

    connect(animController_, &AnimationController::animationFinished,
        this, [this]{
            playBtn_->setText(QString::fromUtf8("▶ Play"));
        });

    // Keyboard shortcuts
    new QShortcut(QKeySequence(Qt::Key_Space), this, [this]{ playBtn_->click(); });
    new QShortcut(QKeySequence(Qt::Key_Left), this, [this]{
        animController_->seekTo(animController_->currentIndex() - 1);
    });
    new QShortcut(QKeySequence(Qt::Key_Right), this, [this]{
        animController_->seekTo(animController_->currentIndex() + 1);
    });
    new QShortcut(QKeySequence(Qt::Key_Home), this, [this]{ animController_->stop(); });
    new QShortcut(QKeySequence(Qt::Key_End), this, [this]{
        animController_->seekTo(animController_->totalPoints() - 1);
    });
}

void MainWindow::onOpenDxf() {
    QString path = QFileDialog::getOpenFileName(this, "Open DXF File",
        QString(), "DXF Files (*.dxf);;All Files (*)");
    if (path.isEmpty()) return;

    appendLog("Opening: " + path);

    auto dxfReader = GeometryFactory::createDxfReader();
    DxfImportStage importStage;
    auto result = importStage.execute(path.toStdString(), *dxfReader);

    if (!result.success) {
        QMessageBox::warning(this, "Import Failed", QString::fromStdString(result.errorMessage));
        appendLog("ERROR: " + QString::fromStdString(result.errorMessage));
        return;
    }

    // Store in document
    doc_.importedGeom.source = ImportSource::DXF;
    doc_.importedGeom.originalFile = path.toStdString();
    doc_.importedGeom.dxfCutContours = result.cutContours;
    doc_.importedGeom.dxfEngraveContours = result.engraveContours;
    doc_.importedGeom.dxfMarkContours = result.markContours;
    doc_.pipelineState.invalidateFrom(PipelineStage::Import);
    doc_.pipelineState.stageValid[0] = true;

    appendLog(QString("Imported: %1 cut contours, %2 engrave, %3 mark")
        .arg(result.cutContours.size())
        .arg(result.engraveContours.size())
        .arg(result.markContours.size()));

    for (const auto& w : result.warnings) {
        appendLog("WARN: " + QString::fromStdString(w));
    }

    updateStatus();
}

void MainWindow::onOpenStep() {
    QString path = QFileDialog::getOpenFileName(this, "Open STEP File",
        QString(), "STEP Files (*.step *.stp);;All Files (*)");
    if (path.isEmpty()) return;

    appendLog("Opening STEP: " + path);

    auto stepReader = GeometryFactory::createStepReader();
    auto analyzer = GeometryFactory::createTubeAnalyzer();

    StepImportStage importStage;
    auto result = importStage.execute(path.toStdString(), *stepReader, *analyzer);

    if (!result.success) {
        QMessageBox::warning(this, "STEP Import Failed",
            QString::fromStdString(result.errorMessage));
        appendLog("ERROR: " + QString::fromStdString(result.errorMessage));
        return;
    }

    // Store in document
    doc_.importedGeom.source = ImportSource::STEP;
    doc_.importedGeom.originalFile = path.toStdString();
    doc_.importedGeom.shapeHandle = result.shapeHandle;
    doc_.profile = result.profile;
    doc_.pipelineState.invalidateFrom(PipelineStage::Import);
    doc_.pipelineState.stageValid[0] = true;

    // Update UI params from detected profile
    tubeRadius_->setValue(doc_.profile.outerRadius);
    tubeLength_->setValue(doc_.profile.length);

    appendLog(QString("STEP imported: %1 tube, R=%2mm, L=%3mm")
        .arg(doc_.profile.isRound() ? "Round" : "Rect")
        .arg(doc_.profile.outerRadius, 0, 'f', 1)
        .arg(doc_.profile.length, 0, 'f', 1));

    for (const auto& w : result.warnings) {
        appendLog("WARN: " + QString::fromStdString(w));
    }

    // Show tube in 3D viewer (normalized shape from analyzer)
    if (doc_.importedGeom.isSTEP()) {
        // Load + normalize (same as pipeline) → display normalized
        auto viewReader = GeometryFactory::createStepReader();
        auto viewAnalyzer = GeometryFactory::createTubeAnalyzer();
        auto viewResult = viewReader->import(doc_.importedGeom.originalFile);
        if (viewResult.success) {
            int idx = viewResult.tubeIndices.empty() ? 0 : viewResult.tubeIndices[0];
            viewReader->transferToAnalyzer(*viewAnalyzer, idx);
            viewAnalyzer->healTopology(0.001);  // calls normalizeOrientation inside
            // Display normalized shape via viewer
            viewer_->displayStepShape(doc_.importedGeom.originalFile);
            // TODO: use getNormalizedShape() when viewer supports TopoDS_Shape directly
        }
    } else {
        viewer_->displayTube(doc_.profile);
    }

    // Setup animation with generated machine paths
    if (!doc_.machinePaths.paths.empty()) {
        animController_->setData(doc_.machinePaths, doc_.profile.outerRadius);
        viewer_->createLaserMarker(doc_.profile.outerRadius, doc_.machine.defaultStandoff);
        playBtn_->setEnabled(true);
        stopBtn_->setEnabled(true);
        progressSlider_->setRange(0, animController_->totalPoints());
        appendLog(QString("Animation ready: %1 points").arg(animController_->totalPoints()));
    }

    updateStatus();
}

void MainWindow::onGenerate() {
    if (!doc_.importedGeom.hasGeometry()) {
        QMessageBox::information(this, "No File", "Open a DXF file first.");
        return;
    }

    // Sync params from UI
    doc_.profile.outerRadius = tubeRadius_->value();
    doc_.profile.length = tubeLength_->value();
    doc_.params.kerf.width = kerfWidth_->value();
    doc_.params.cutting.feedrate = feedrate_->value();
    doc_.params.cutting.power = power_->value();

    appendLog("Generating toolpath...");
    appendLog(QString("Profile: R=%1 L=%2 type=%3")
        .arg(doc_.profile.outerRadius).arg(doc_.profile.length)
        .arg(doc_.profile.isRound() ? "Round" : "Rect"));

    // Debug: run analyzer separately to get classification info
    if (doc_.importedGeom.isSTEP()) {
        auto dbgReader = GeometryFactory::createStepReader();
        auto dbgAnalyzer = GeometryFactory::createTubeAnalyzer();
        auto dbgResult = dbgReader->import(doc_.importedGeom.originalFile);
        if (dbgResult.success) {
            int idx = dbgResult.tubeIndices.empty() ? 0 : dbgResult.tubeIndices[0];
            dbgReader->transferToAnalyzer(*dbgAnalyzer, idx);
            dbgAnalyzer->healTopology(0.001);

            // Write debug log to file
            std::ofstream dbgLog("E:/DEV_CONTEXT_PROJECTs/general_asking/laser_asking/debug_output/debug_log.txt");

            auto faces = dbgAnalyzer->getFaces();
            int cylCount = 0, planeCount = 0, otherCount = 0;
            for (const auto& f : faces) {
                if (f.surfaceType == SurfaceType::Cylindrical) cylCount++;
                else if (f.surfaceType == SurfaceType::Planar) planeCount++;
                else otherCount++;
            }
            dbgLog << "Faces: " << faces.size() << " total (" << cylCount << " cyl, "
                   << planeCount << " plane, " << otherCount << " other)\n";

            // Log each face details
            for (const auto& f : faces) {
                dbgLog << "  Face " << f.faceId << ": type=";
                switch (f.surfaceType) {
                    case SurfaceType::Cylindrical: dbgLog << "Cyl"; break;
                    case SurfaceType::Planar: dbgLog << "Plane"; break;
                    default: dbgLog << "Other"; break;
                }
                dbgLog << " bbox=[" << f.bbox.min.x << "," << f.bbox.max.x << "] "
                       << "isMain=" << f.isMainTubeFace << "\n";
            }

            auto cutLoops = dbgAnalyzer->getCutLoops();
            dbgLog << "\ngetCutLoops: " << cutLoops.size() << " boundary-edge loops\n";
            for (const auto& l : cutLoops) {
                dbgLog << "  Loop " << l.loopId << ": edges=" << l.edgeCount
                       << " bbox=[" << l.bbox.min.x << ".." << l.bbox.max.x << "]\n";
            }

            // Inner wire check on ALL cylindrical faces
            dbgLog << "\nInner wires per cylindrical face:\n";
            for (const auto& f : faces) {
                if (f.surfaceType == SurfaceType::Cylindrical) {
                    auto inner = dbgAnalyzer->getInnerLoops(f.faceId);
                    if (!inner.empty()) {
                        dbgLog << "  Face " << f.faceId << " (isMain=" << f.isMainTubeFace
                               << "): " << inner.size() << " inner loops\n";
                    }
                }
            }

            // Check faces at tube ends (X near 0 or X near length)
            dbgLog << "\nFaces near tube ends (X<50 or X>950):\n";
            for (const auto& f : faces) {
                if (f.bbox.min.x < 50.0 || f.bbox.max.x > 950.0) {
                    dbgLog << "  Face " << f.faceId << ": type=";
                    switch (f.surfaceType) {
                        case SurfaceType::Cylindrical: dbgLog << "Cyl"; break;
                        case SurfaceType::Planar: dbgLog << "Plane"; break;
                        default: dbgLog << "Other"; break;
                    }
                    dbgLog << " X=[" << f.bbox.min.x << ".." << f.bbox.max.x << "]"
                           << " Y=[" << f.bbox.min.y << ".." << f.bbox.max.y << "]"
                           << " Z=[" << f.bbox.min.z << ".." << f.bbox.max.z << "]\n";
                }
            }

            dbgLog.close();
            appendLog("Debug log written to debug_output/debug_log.txt");
        }
    }

    // Invalidate all stages after import
    doc_.pipelineState.invalidateFrom(PipelineStage::Recognition);

    runner_.rebuildFrom(doc_, PipelineStage::Import);

    // Log recognition results
    appendLog(QString("Features detected: %1").arg(doc_.features.features.size()));
    for (const auto& f : doc_.features.features) {
        appendLog(QString("  Feature %1: type=%2 pts=%3")
            .arg(f.id).arg(static_cast<int>(f.type))
            .arg(f.boundary3D.points.size()));
    }

    // Update UI
    updateFeatureTree();

    if (!doc_.gcode.isEmpty()) {
        gcodeView_->setPlainText(QString::fromStdString(doc_.gcode.content));
        centerTabs_->setCurrentIndex(0);
        appendLog(QString("G-code generated: %1 lines").arg(doc_.gcode.lineCount));
    } else {
        appendLog("WARNING: G-code generation produced empty output");
    }

    // Display in 3D viewer — show detected boundaries directly on normalized shape
    viewer_->clearAll();
    if (doc_.importedGeom.isSTEP()) {
        // Load normalized shape (same as pipeline uses)
        auto viewReader = GeometryFactory::createStepReader();
        auto viewAnalyzer = GeometryFactory::createTubeAnalyzer();
        auto viewResult = viewReader->import(doc_.importedGeom.originalFile);
        if (viewResult.success) {
            int idx = viewResult.tubeIndices.empty() ? 0 : viewResult.tubeIndices[0];
            viewReader->transferToAnalyzer(*viewAnalyzer, idx);
            viewAnalyzer->healTopology(0.001);  // normalizes to X-axis
            // Display normalized tube shape
            viewer_->displayTube(doc_.profile);
        }
    } else {
        viewer_->displayTube(doc_.profile);
    }

    // Display raw boundary3D points directly (NOT toolpath)
    // These points are already in 3D on the normalized tube surface
    viewer_->displayFeatureBoundaries(doc_.features);

    updateStatus();
}

void MainWindow::onExport() {
    if (doc_.gcode.isEmpty()) {
        QMessageBox::information(this, "No G-code", "Generate G-code first.");
        return;
    }

    QString path = QFileDialog::getSaveFileName(this, "Export G-code",
        "output.nc", "NC Files (*.nc);;G-code (*.gcode);;All Files (*)");
    if (path.isEmpty()) return;

    std::ofstream file(path.toStdString());
    if (!file.is_open()) {
        QMessageBox::warning(this, "Export Failed", "Cannot write to: " + path);
        return;
    }

    file << doc_.gcode.content;
    file.close();

    appendLog("Exported: " + path);
    updateStatus();
}

void MainWindow::updateFeatureTree() {
    featureTree_->clear();

    for (const auto& f : doc_.features.features) {
        auto* item = new QTreeWidgetItem();
        item->setText(0, QString::number(f.id));

        // Feature type name
        QString typeName;
        switch (f.type) {
            case FeatureType::CircularHole:    typeName = "Hole"; break;
            case FeatureType::OvalHole:        typeName = "Oval"; break;
            case FeatureType::RectSlot:        typeName = "Slot"; break;
            case FeatureType::FreeformCutout:  typeName = "Cutout"; break;
            case FeatureType::CopeCut:         typeName = "Cope"; break;
            case FeatureType::StraightEndCut:  typeName = "EndCut"; break;
            case FeatureType::AngledEndCut:    typeName = "AngledEnd"; break;
            case FeatureType::Engrave:         typeName = "Engrave"; break;
            case FeatureType::Mark:            typeName = "Mark"; break;
            default:                           typeName = "Other"; break;
        }
        item->setText(1, typeName);
        item->setText(2, QString::number(f.axialPosition, 'f', 1));
        item->setText(3, QString::number(f.angularPosition, 'f', 1));

        featureTree_->addTopLevelItem(item);
    }

    featureTree_->resizeColumnToContents(0);
    featureTree_->resizeColumnToContents(1);
}

void MainWindow::updateStatus() {
    QString status;
    if (doc_.importedGeom.hasGeometry()) {
        status = QString("File: %1 | Features: %2 | G-code: %3 lines")
            .arg(QString::fromStdString(doc_.importedGeom.originalFile.filename().string()))
            .arg(doc_.features.features.size())
            .arg(doc_.gcode.lineCount);
    } else {
        status = "No file loaded";
    }
    statusLabel_->setText(status);
}

void MainWindow::appendLog(const QString& msg) {
    logView_->appendPlainText(msg);
}

} // namespace ltc
