#include "MainWindow.h"
#include <QToolBar>
#include <QDockWidget>
#include <QFileDialog>
#include <QMessageBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QStatusBar>
#include <QMenuBar>
#include <QVBoxLayout>
#include <QSplitter>
#include <QDir>
#include <QFile>
#include "dialogs/MachineConfigDialog.h"
#include "dialogs/PreferencesDialog.h"
#include "dialogs/PostProcessorDialog.h"

namespace ltc {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle("laser_asking");
    resize(1080, 1920);

    controller_ = new DocumentController(this);

    // Default tube profile
    auto& doc = controller_->docMutable();
    doc.profile.type = ProfileType::Round;
    doc.profile.outerRadius = 30.0;
    doc.profile.length = 1000.0;
    doc.profile.wallThickness = 2.0;
    doc.machine.type = MachineType::XA;
    doc.machine.xAxis.maxVelocity = 20000.0;
    doc.machine.aAxis.maxVelocity = 36000.0;
    doc.selectedPostName = "custom";

    setupUi();
    setupControllerConnections();
}

void MainWindow::setupUi() {
    setupMenuBar();       // menu bar first
    setupCenterPanel();   // creates viewer_
    setupToolbar();       // toolbar connects to viewer_
    setupFeatureTree();
    setupParamsPanel();
    setupMachineWidgets();
    setupAnimationPanel();

    statusLabel_ = new QLabel("Ready");
    statusBar()->addWidget(statusLabel_, 1);
}

void MainWindow::setupMenuBar() {
    // File menu
    auto* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("Open &DXF", this, &MainWindow::onOpenDxf, QKeySequence("Ctrl+O"));
    fileMenu->addAction("Open &STEP", this, &MainWindow::onOpenStep);
    fileMenu->addSeparator();
    fileMenu->addAction("&Generate", this, &MainWindow::onGenerate, QKeySequence("Ctrl+G"));
    fileMenu->addAction("&Export G-code", this, &MainWindow::onExport, QKeySequence("Ctrl+E"));
    fileMenu->addSeparator();
    fileMenu->addAction("E&xit", this, &QWidget::close, QKeySequence("Ctrl+Q"));

    // Edit menu
    auto* editMenu = menuBar()->addMenu("&Edit");
    editMenu->addAction("&Preferences...", this, [this]() {
        PreferencesDialog dlg(this);
        dlg.exec();
    });

    // View menu
    auto* viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction("Fit &All", this, [this]() { viewer_->fitAll(); }, QKeySequence("F3"));
    viewMenu->addSeparator();
    viewMenu->addAction("Toggle &Machine Mode", this, &MainWindow::toggleMachineMode);

    // Tools menu
    auto* toolsMenu = menuBar()->addMenu("&Tools");
    toolsMenu->addAction("&PostProcessor Settings...", this, [this]() {
        PostProcessorDialog dlg(this);
        dlg.exec();
    });

    // Machine menu
    auto* machineMenu = menuBar()->addMenu("&Machine");
    machineMenu->addAction("&Connect", this, &MainWindow::onConnectMachine);
    machineMenu->addAction("Machine &Config...", this, [this]() {
        MachineConfigDialog dlg(this);
        if (dlg.exec() == QDialog::Accepted) {
            logWidget_->appendLog("Machine config saved", LogWidget::Success);
        }
    });
    machineMenu->addSeparator();
    machineMenu->addAction("&Home All", this, [this]() {
        QMetaObject::invokeMethod(linuxCnc_, "home", Qt::QueuedConnection, Q_ARG(int, -1));
    });

    // Help menu
    auto* helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("&About", this, [this]() {
        QMessageBox::about(this, "laser_asking",
            "Laser Tube Cutting CAM + Controller\nv0.1.0\n\n"
            "LinuxCNC integration via linuxcncrsh");
    });
}

void MainWindow::setupToolbar() {
    auto* toolbar = addToolBar("Main");
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
    toolbar->setIconSize(QSize(32, 32));

    // Use standard icons as placeholders
    auto style = this->style();

    auto* openAction = toolbar->addAction(
        style->standardIcon(QStyle::SP_DialogOpenButton), "Open");
    connect(openAction, &QAction::triggered, this, &MainWindow::onOpenStep);

    auto* genAction = toolbar->addAction(
        style->standardIcon(QStyle::SP_MediaPlay), "Generate");
    connect(genAction, &QAction::triggered, this, &MainWindow::onGenerate);
    generateAction_ = genAction;

    auto* exportAction = toolbar->addAction(
        style->standardIcon(QStyle::SP_DialogSaveButton), "Export");
    connect(exportAction, &QAction::triggered, this, &MainWindow::onExport);

    toolbar->addSeparator();

    // Display toggles
    auto* showTube = toolbar->addAction(
        style->standardIcon(QStyle::SP_DesktopIcon), "Tube");
    showTube->setCheckable(true);
    showTube->setChecked(true);
    connect(showTube, &QAction::toggled, viewer_, &TubeViewerWidget::setShowTube);

    auto* showBounds = toolbar->addAction(
        style->standardIcon(QStyle::SP_FileDialogDetailedView), "Bounds");
    showBounds->setCheckable(true);
    showBounds->setChecked(true);
    connect(showBounds, &QAction::toggled, viewer_, &TubeViewerWidget::setShowBoundaries);

    auto* showCone = toolbar->addAction(
        style->standardIcon(QStyle::SP_CommandLink), "Laser");
    showCone->setCheckable(true);
    showCone->setChecked(true);
    connect(showCone, &QAction::toggled, viewer_, &TubeViewerWidget::setShowLaserCone);

    toolbar->addSeparator();

    // Machine actions
    connectAction_ = toolbar->addAction(
        style->standardIcon(QStyle::SP_ComputerIcon), "Connect");
    connect(connectAction_, &QAction::triggered, this, &MainWindow::onConnectMachine);

    // Mode badge as styled widget in toolbar
    auto* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolbar->addWidget(spacer);

    auto* modeBadge = new QPushButton("CAM");
    modeBadge->setStyleSheet(
        "QPushButton { background: #2196F3; color: white; border-radius: 10px; "
        "padding: 4px 16px; font-weight: bold; font-size: 11px; }"
        "QPushButton:hover { background: #1976D2; }");
    modeBadge->setFixedHeight(28);
    connect(modeBadge, &QPushButton::clicked, this, &MainWindow::toggleMachineMode);
    toolbar->addWidget(modeBadge);
    modeBadge_ = modeBadge;
}

void MainWindow::setupFeatureTree() {
    featureTreeDock_ = new QDockWidget("Features", this);
    featureTreeDock_->setAllowedAreas(Qt::LeftDockWidgetArea);
    featureTreeDock_->setMaximumWidth(180);

    featureTree_ = new FeatureTreeWidget();
    featureTreeDock_->setWidget(featureTree_);
    addDockWidget(Qt::LeftDockWidgetArea, featureTreeDock_);
}

void MainWindow::setupCenterPanel() {
    // Main central layout: AlarmBar + Splitter(Viewer + Log)
    auto* central = new QWidget();
    auto* centralLayout = new QVBoxLayout(central);
    centralLayout->setContentsMargins(0, 0, 0, 0);
    centralLayout->setSpacing(0);

    // Alarm bar (hidden by default, shows on alarm)
    alarmBar_ = new AlarmBar();
    centralLayout->addWidget(alarmBar_);

    // Splitter: 3D viewer (top) + LogWidget (bottom)
    auto* splitter = new QSplitter(Qt::Vertical);

    viewer_ = new TubeViewerWidget();
    splitter->addWidget(viewer_);

    logWidget_ = new LogWidget();
    splitter->addWidget(logWidget_);

    splitter->setStretchFactor(0, 7);  // viewer 70%
    splitter->setStretchFactor(1, 3);  // log 30%

    centralLayout->addWidget(splitter, 1);

    setCentralWidget(central);
}

void MainWindow::setupParamsPanel() {
    paramsDock_ = new QDockWidget("Parameters", this);
    paramsDock_->setAllowedAreas(Qt::RightDockWidgetArea);
    paramsDock_->setMaximumWidth(220);

    paramsPanel_ = new ParamsPanel();
    paramsPanel_->setDocument(controller_->doc());

    paramsDock_->setWidget(paramsPanel_);
    addDockWidget(Qt::RightDockWidgetArea, paramsDock_);
}

void MainWindow::setupMachineWidgets() {
    // LinuxCNC communication (lives on its own thread)
    linuxCnc_ = new LinuxCncComm();

    // Machine control panel (right dock, hidden by default)
    machinePanelDock_ = new QDockWidget("Machine Control", this);
    machinePanelDock_->setAllowedAreas(Qt::RightDockWidgetArea);
    machinePanelDock_->setFixedWidth(240);
    machinePanel_ = new MachineControlPanel();
    machinePanelDock_->setWidget(machinePanel_);
    addDockWidget(Qt::RightDockWidgetArea, machinePanelDock_);
    machinePanelDock_->hide();

    // Machine status bar (bottom, hidden by default)
    machineStatusBar_ = new MachineStatusBar();
    machineStatusBar_->hide();

    // Wire LinuxCNC signals
    connect(linuxCnc_, &LinuxCncComm::connected, this, [this]() {
        logWidget_->appendLog("Connected to LinuxCNC", LogWidget::Success);
        connectAction_->setText("Disconnect");
    });
    connect(linuxCnc_, &LinuxCncComm::disconnected, this, [this]() {
        logWidget_->appendLog("Disconnected from LinuxCNC", LogWidget::Info);
        connectAction_->setText("Connect");
        if (machineMode_) toggleMachineMode();
    });
    connect(linuxCnc_, &LinuxCncComm::connectionFailed, this, [this](const QString& reason) {
        logWidget_->appendLog("Connection failed: " + reason, LogWidget::Error);
    });
    connect(linuxCnc_, &LinuxCncComm::statusUpdated,
            machineStatusBar_, &MachineStatusBar::updateStatus);

    // Wire machine panel → LinuxCNC
    connect(machinePanel_, &MachineControlPanel::jogRequested,
            linuxCnc_, &LinuxCncComm::jog);
    connect(machinePanel_, &MachineControlPanel::jogStopRequested,
            linuxCnc_, &LinuxCncComm::jogStop);
    connect(machinePanel_, &MachineControlPanel::homeRequested,
            linuxCnc_, [this]() { linuxCnc_->home(-1); });
    connect(machinePanel_, &MachineControlPanel::startRequested,
            this, [this]() { linuxCnc_->runProgram(0); });
    connect(machinePanel_, &MachineControlPanel::pauseRequested,
            linuxCnc_, &LinuxCncComm::pause);
    connect(machinePanel_, &MachineControlPanel::resumeRequested,
            linuxCnc_, &LinuxCncComm::resume);
    connect(machinePanel_, &MachineControlPanel::stopRequested,
            linuxCnc_, &LinuxCncComm::stop);
    connect(machinePanel_, &MachineControlPanel::feedOverrideChanged,
            linuxCnc_, &LinuxCncComm::setFeedOverride);

    // Laser/Gas via digital outputs
    connect(machinePanel_, &MachineControlPanel::shutterToggled, this, [this](bool on) {
        QMetaObject::invokeMethod(linuxCnc_, "shutter", Qt::QueuedConnection, Q_ARG(bool, on));
    });
    connect(machinePanel_, &MachineControlPanel::aimingToggled, this, [this](bool on) {
        QMetaObject::invokeMethod(linuxCnc_, "aiming", Qt::QueuedConnection, Q_ARG(bool, on));
    });
    connect(machinePanel_, &MachineControlPanel::laserToggled, this, [this](bool on) {
        if (on) QMetaObject::invokeMethod(linuxCnc_, "laserPulse", Qt::QueuedConnection,
            Q_ARG(int, 50), Q_ARG(int, 100));
    });
    connect(machinePanel_, &MachineControlPanel::followToggled, this, [this](bool on) {
        QMetaObject::invokeMethod(linuxCnc_, "follow", Qt::QueuedConnection, Q_ARG(bool, on));
    });
    connect(machinePanel_, &MachineControlPanel::blowToggled, this, [this](bool on) {
        QMetaObject::invokeMethod(linuxCnc_, "blow", Qt::QueuedConnection, Q_ARG(bool, on));
    });
    connect(machinePanel_, &MachineControlPanel::o2Toggled, this, [this](bool on) {
        QMetaObject::invokeMethod(linuxCnc_, "o2", Qt::QueuedConnection, Q_ARG(bool, on));
    });

    // Actions
    connect(machinePanel_, &MachineControlPanel::frameRequested, this, [this]() {
        const auto& doc = controller_->doc();
        if (doc.machinePaths.paths.empty()) {
            logWidget_->appendLog("No machine paths — Generate first", LogWidget::Warning);
            return;
        }
        double xMin = 1e9, xMax = -1e9, aMin = 1e9, aMax = -1e9;
        for (const auto& mpath : doc.machinePaths.paths) {
            for (const auto& pt : mpath.points) {
                xMin = std::min(xMin, pt.X);
                xMax = std::max(xMax, pt.X);
                aMin = std::min(aMin, pt.A);
                aMax = std::max(aMax, pt.A);
            }
        }
        QMetaObject::invokeMethod(linuxCnc_, "frame", Qt::QueuedConnection,
            Q_ARG(double, xMin), Q_ARG(double, xMax),
            Q_ARG(double, aMin), Q_ARG(double, aMax));
        logWidget_->appendLog("Frame: tracing bounding box", LogWidget::Info);
    });

    connect(machinePanel_, &MachineControlPanel::dryRunRequested, this, [this]() {
        const auto& doc = controller_->doc();
        if (doc.gcode.isEmpty()) {
            logWidget_->appendLog("No G-code — Generate first", LogWidget::Warning);
            return;
        }
        // Strip laser/gas commands
        QString stripped;
        QStringList laserCmds = {"M62", "M63", "M64", "M65", "M67", "M68"};
        for (const auto& line : QString::fromStdString(doc.gcode.content).split('\n')) {
            QString trimmed = line.trimmed();
            if (trimmed.isEmpty() || trimmed.startsWith(';')) {
                stripped += line + "\n";
                continue;
            }
            bool skip = false;
            for (const auto& cmd : laserCmds) {
                if (trimmed.startsWith(cmd)) { skip = true; break; }
            }
            if (trimmed.startsWith("G4")) skip = true;  // skip dwells (pierce)
            if (!skip) stripped += line + "\n";
        }
        QString dryPath = QDir::tempPath() + "/laser_asking_dryrun.ngc";
        QFile f(dryPath);
        if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            f.write(stripped.toUtf8());
            f.close();
            QMetaObject::invokeMethod(linuxCnc_, "dryRun", Qt::QueuedConnection,
                Q_ARG(QString, dryPath));
            logWidget_->appendLog("DryRun started (no laser/gas)", LogWidget::Info);
        }
    });

    connect(machinePanel_, &MachineControlPanel::returnZeroRequested, this, [this]() {
        QMetaObject::invokeMethod(linuxCnc_, "returnZero", Qt::QueuedConnection);
    });

    connect(machinePanel_, &MachineControlPanel::returnMidRequested, this, [this]() {
        double len = controller_->doc().profile.length;
        QMetaObject::invokeMethod(linuxCnc_, "returnMid", Qt::QueuedConnection, Q_ARG(double, len));
    });

    connect(machinePanel_, &MachineControlPanel::ptLocRequested, this, [this]() {
        QMetaObject::invokeMethod(linuxCnc_, "ptLoc", Qt::QueuedConnection);
    });

    connect(machinePanel_, &MachineControlPanel::forwardRequested, this, [this]() {
        QMetaObject::invokeMethod(linuxCnc_, "stepForward", Qt::QueuedConnection);
    });
}

void MainWindow::onConnectMachine() {
    if (linuxCnc_->isConnected()) {
        linuxCnc_->disconnect();
    } else {
        ConnectionConfig cfg;
        cfg.ip = "127.0.0.1";
        cfg.port = 5007;
        logWidget_->appendLog("Connecting to LinuxCNC at " + cfg.ip + ":" + QString::number(cfg.port), LogWidget::Info);
        QMetaObject::invokeMethod(linuxCnc_, "connectToMachine",
            Qt::QueuedConnection, Q_ARG(ltc::ConnectionConfig, cfg));
    }
}

void MainWindow::toggleMachineMode() {
    machineMode_ = !machineMode_;

    if (machineMode_) {
        // Switch to Machine Mode
        featureTreeDock_->hide();
        paramsDock_->hide();
        animToolbar_->hide();
        machinePanelDock_->show();
        machineStatusBar_->show();
        statusBar()->addWidget(machineStatusBar_, 1);
        statusLabel_->hide();
        modeBadge_->setText("MACHINE");
        modeBadge_->setStyleSheet(
            "QPushButton { background: #4CAF50; color: white; border-radius: 10px; "
            "padding: 4px 16px; font-weight: bold; font-size: 11px; }"
            "QPushButton:hover { background: #388E3C; }");
    } else {
        // Switch to CAM Mode
        featureTreeDock_->show();
        paramsDock_->show();
        animToolbar_->show();
        machinePanelDock_->hide();
        machineStatusBar_->hide();
        statusBar()->removeWidget(machineStatusBar_);
        statusLabel_->show();
        modeBadge_->setText("CAM");
        modeBadge_->setStyleSheet(
            "QPushButton { background: #2196F3; color: white; border-radius: 10px; "
            "padding: 4px 16px; font-weight: bold; font-size: 11px; }"
            "QPushButton:hover { background: #1976D2; }");
    }
}

void MainWindow::setupAnimationPanel() {
    animController_ = new AnimationController(this);

    auto* animBar = addToolBar("Animation");
    animBar->setMovable(false);
    animToolbar_ = animBar;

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
    controller_->importDxf(path);
}

void MainWindow::onOpenStep() {
    QString path = QFileDialog::getOpenFileName(this, "Open STEP File",
        QString(), "STEP Files (*.step *.stp);;All Files (*)");
    if (path.isEmpty()) return;

    appendLog("Opening STEP: " + path);
    controller_->importStep(path);
}

void MainWindow::onGenerate() {
    if (!controller_->doc().importedGeom.hasGeometry()) {
        QMessageBox::information(this, "No File", "Open a DXF or STEP file first.");
        return;
    }

    // Sync params from panel to document
    auto& doc = controller_->docMutable();
    doc.params = paramsPanel_->getProcessParams();
    auto tubeProfile = paramsPanel_->getTubeProfile();
    doc.profile.type = tubeProfile.type;
    doc.profile.outerRadius = tubeProfile.outerRadius;
    doc.profile.length = tubeProfile.length;
    doc.profile.wallThickness = tubeProfile.wallThickness;

    appendLog("Generating toolpath...");
    appendLog(QString("Profile: R=%1 L=%2 type=%3")
        .arg(doc.profile.outerRadius).arg(doc.profile.length)
        .arg(doc.profile.isRound() ? "Round" : "Rect"));

    // Delegate to controller
    controller_->generate();
}

void MainWindow::onPipelineComplete(bool success, const QStringList& warnings) {
    const auto& doc = controller_->doc();

    if (success) {
        appendLog(QString("Features detected: %1").arg(doc.features.features.size()));
        for (const auto& f : doc.features.features) {
            appendLog(QString("  Feature %1: type=%2 pts=%3")
                .arg(f.id).arg(static_cast<int>(f.type))
                .arg(f.boundary3D.points.size()));
        }

        updateFeatureTree();
        paramsPanel_->setDocument(doc);

        if (!doc.gcode.isEmpty()) {
            logWidget_->setGcodePreview(QString::fromStdString(doc.gcode.content));
            appendLog(QString("G-code generated: %1 lines").arg(doc.gcode.lineCount));
        } else {
            logWidget_->appendLog("G-code generation produced empty output", LogWidget::Warning);
        }

        refreshViewport();

        // Setup animation with generated machine paths
        if (!doc.machinePaths.paths.empty()) {
            animController_->setData(doc.machinePaths, doc.profile.outerRadius);
            viewer_->createLaserMarker(doc.profile.outerRadius, doc.machine.defaultStandoff);
            playBtn_->setEnabled(true);
            stopBtn_->setEnabled(true);
            progressSlider_->setRange(0, animController_->totalPoints());
            appendLog(QString("Animation ready: %1 points").arg(animController_->totalPoints()));
        }

        logWidget_->appendLog(QString("Generated: %1 features")
            .arg(doc.features.features.size()), LogWidget::Success);
    } else {
        logWidget_->appendLog("Generate failed", LogWidget::Error);
    }

    for (const auto& w : warnings) {
        logWidget_->appendLog(w, LogWidget::Warning);
    }

    updateStatus();
}

void MainWindow::refreshViewport() {
    const auto& doc = controller_->doc();

    viewer_->clearAll();
    viewer_->displayTube(doc.profile);

    viewer_->displayFeatureBoundaries(doc.features);

    viewer_->setSeamAngle(doc.seamAngle);
    if (!doc.toolpaths.paths.empty()) {
        viewer_->displayToolpath(doc.toolpaths, doc.profile);
    }
}

void MainWindow::setupControllerConnections() {
    connect(controller_, &DocumentController::generateStarted,
            this, [this]() {
        appendLog(QString::fromUtf8("⚙ Generating..."));
        generateAction_->setEnabled(false);
    });

    connect(controller_, &DocumentController::stageProgress,
            this, [this](int stageIndex, const QString& stageName) {
        appendLog(QString("  Stage %1/8: %2").arg(stageIndex + 1).arg(stageName));
    });

    connect(controller_, &DocumentController::generateComplete,
            this, [this](bool success, const QStringList& warnings) {
        generateAction_->setEnabled(true);
        onPipelineComplete(success, warnings);
    });

    connect(controller_, &DocumentController::importComplete,
            this, [this](bool ok, const QString& msg) {
        if (ok) {
            appendLog(QString::fromUtf8("✓ Imported: ") + msg);

            // Update params panel from detected profile
            paramsPanel_->setDocument(controller_->doc());

            // Show tube in 3D viewer
            const auto& doc = controller_->doc();
            if (doc.importedGeom.isSTEP()) {
                viewer_->displayStepShape(doc.importedGeom.originalFile);
            } else {
                viewer_->displayTube(doc.profile);
            }

            updateStatus();
        } else {
            appendLog(QString::fromUtf8("✗ Import failed: ") + msg);
            QMessageBox::warning(this, "Import Failed", msg);
        }
    });

    connect(controller_, &DocumentController::exportComplete,
            this, [this](bool ok, const QString& msg) {
        if (ok) {
            appendLog(QString::fromUtf8("✓ Exported: ") + msg);
        } else {
            appendLog(QString::fromUtf8("✗ Export failed: ") + msg);
            QMessageBox::warning(this, "Export Failed", msg);
        }
        updateStatus();
    });

    connect(controller_, &DocumentController::dirtyStateChanged,
            this, [this](bool dirty) {
        setWindowTitle(QString("laser_asking%1").arg(dirty ? " *" : ""));
    });

    // Dirty tracking: ParamsPanel changes mark document dirty
    connect(paramsPanel_, &ParamsPanel::paramChanged,
            this, [this]() { controller_->markDirty(); });

    // Feature selection: Tree → Controller → Viewport (+ reverse sync)
    connect(featureTree_, &FeatureTreeWidget::featureClicked,
            controller_, &DocumentController::selectFeature);
    connect(featureTree_, &FeatureTreeWidget::featureToggled,
            controller_, &DocumentController::setFeatureEnabled);

    connect(controller_, &DocumentController::featureSelected,
            viewer_, &TubeViewerWidget::highlightFeature);
    connect(controller_, &DocumentController::featureDeselected,
            viewer_, &TubeViewerWidget::clearHighlight);

    connect(controller_, &DocumentController::featureSelected,
            featureTree_, &FeatureTreeWidget::selectFeature);

    // Feature selection → ParamsPanel
    connect(controller_, &DocumentController::featureSelected,
            paramsPanel_, &ParamsPanel::showFeatureParams);
    connect(controller_, &DocumentController::featureDeselected,
            paramsPanel_, &ParamsPanel::clearFeatureParams);

    // Viewport click → Controller
    connect(viewer_, &TubeViewerWidget::featureClicked,
            controller_, &DocumentController::selectFeature);
    connect(viewer_, &TubeViewerWidget::emptyClicked,
            controller_, &DocumentController::deselectFeature);
}

void MainWindow::onExport() {
    if (controller_->isDirty()) {
        appendLog(QString::fromUtf8("⚠ Params changed since last Generate — re-generate recommended"));
    }

    QString path = QFileDialog::getSaveFileName(this, "Export G-code",
        "output.nc", "NC Files (*.nc);;G-code (*.gcode);;All Files (*)");
    if (path.isEmpty()) return;

    controller_->exportGcode(path);
}

void MainWindow::updateFeatureTree() {
    featureTree_->setFeatures(controller_->doc().features);
}

void MainWindow::updateStatus() {
    const auto& doc = controller_->doc();
    QString status;
    if (doc.importedGeom.hasGeometry()) {
        status = QString("File: %1 | Features: %2 | G-code: %3 lines")
            .arg(QString::fromStdString(doc.importedGeom.originalFile.filename().string()))
            .arg(doc.features.features.size())
            .arg(doc.gcode.lineCount);
    } else {
        status = "No file loaded";
    }
    statusLabel_->setText(status);
}

void MainWindow::appendLog(const QString& msg) {
    logWidget_->appendLog(msg);
}

} // namespace ltc
