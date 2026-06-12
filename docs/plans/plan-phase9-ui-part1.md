# Phase 9: Qt UI (Part 1/2) — MainWindow, Feature Tree & Property Panel

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Build minimal Qt6 GUI — 3D viewer (OCCT AIS), feature tree, property panel, and output log. User can import, generate toolpath, and export G-code.

**Architecture:** `ui/` module depends on `core/` types only in headers. OCCT viewer hidden behind pimpl. Qt signals connect param changes to pipeline rebuild.

**Tech Stack:** C++20, Qt 6 (Widgets), OpenCascade AIS viewer (pimpl), core types

**Specs:** spec-09 (full)

**Depends on:** Phase 8 complete (full pipeline functional)

---

## File Structure

```
src/
├── ui/
│   ├── CMakeLists.txt
│   ├── MainWindow.h
│   ├── MainWindow.cpp
│   ├── viewer/
│   │   ├── TubeViewer.h          ← OCCT-free header (pimpl)
│   │   └── TubeViewer.cpp        ← OCCT includes here only
│   ├── tree/
│   │   ├── FeatureTreeModel.h
│   │   └── FeatureTreeModel.cpp
│   ├── params/
│   │   ├── PropertyPanel.h
│   │   └── PropertyPanel.cpp
│   └── main.cpp                   ← entry point
```

---

## Task 1: CMake Setup for Qt UI

**Files:**
- Create: `src/ui/CMakeLists.txt`
- Modify: `CMakeLists.txt` (top-level)

- [ ] **Step 1: Update top-level CMakeLists.txt**

Add at the end (conditional on BUILD_UI):
```cmake
if(BUILD_UI)
    add_subdirectory(src/ui)
endif()
```

- [ ] **Step 2: Create src/ui/CMakeLists.txt**

```cmake
find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets)

qt_standard_project_setup()

add_executable(laser-tube-cam
    main.cpp
    MainWindow.cpp
    viewer/TubeViewer.cpp
    tree/FeatureTreeModel.cpp
    params/PropertyPanel.cpp
)

target_include_directories(laser-tube-cam PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_libraries(laser-tube-cam PRIVATE
    core
    geometry_api
    geometry_occt
    import
    recognition
    unwrap
    wrapping
    toolpath
    compensation
    ordering
    machine
    postprocessor_custom
    Qt6::Widgets
    Qt6::OpenGLWidgets
    # OCCT visualization (only in TubeViewer.cpp)
    TKV3d
    TKOpenGl
    TKService
)

# Windows: copy Qt DLLs
if(WIN32)
    qt_generate_deploy_app_script(
        TARGET laser-tube-cam
        OUTPUT_SCRIPT deploy_script
    )
    install(SCRIPT ${deploy_script})
endif()
```

- [ ] **Step 3: Commit**

```powershell
git add src/ui/CMakeLists.txt CMakeLists.txt
git commit -m "chore(ui): add Qt6 CMake setup"
```

---

## Task 2: MainWindow Shell

**Files:**
- Create: `src/ui/MainWindow.h`
- Create: `src/ui/MainWindow.cpp`
- Create: `src/ui/main.cpp`

- [ ] **Step 1: Implement main.cpp**

```cpp
#include <QApplication>
#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Laser Tube CAM");
    app.setApplicationVersion("0.1.0");

    ltc::ui::MainWindow window;
    window.show();

    return app.exec();
}
```

- [ ] **Step 2: Implement MainWindow.h**

```cpp
#pragma once

#include <QMainWindow>
#include <QTimer>
#include <core/tube_document.h>
#include <memory>

class QTreeView;
class QPlainTextEdit;
class QDockWidget;

namespace ltc::ui {

class TubeViewer;
class FeatureTreeModel;
class PropertyPanel;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    void onImportStep();
    void onImportDxf();
    void onGenerateToolpath();
    void onExportGCode();
    void onFeatureSelected(int featureId);
    void onParamChanged();
    void onRegenerateTimeout();

private:
    void setupMenuBar();
    void setupToolBar();
    void setupDockWidgets();
    void setupStatusBar();
    void logMessage(const QString& msg);
    void logWarning(const QString& msg);
    void logError(const QString& msg);
    void runPipeline();

    // Document
    TubeDocument document_;

    // UI components
    TubeViewer*         viewer_ = nullptr;
    QTreeView*          treeView_ = nullptr;
    FeatureTreeModel*   treeModel_ = nullptr;
    PropertyPanel*      propertyPanel_ = nullptr;
    QPlainTextEdit*     outputLog_ = nullptr;

    // Auto-regenerate debounce
    QTimer              regenerateTimer_;
};

} // namespace ltc::ui
```

- [ ] **Step 3: Implement MainWindow.cpp**

```cpp
#include "MainWindow.h"
#include "viewer/TubeViewer.h"
#include "tree/FeatureTreeModel.h"
#include "params/PropertyPanel.h"

#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QDockWidget>
#include <QTreeView>
#include <QPlainTextEdit>
#include <QFileDialog>
#include <QMessageBox>
#include <QVBoxLayout>

#include <geometry/api/GeometryFactory.h>
#include <import/StepImportStage.h>
#include <import/DxfImportStage.h>
#include <recognition/RecognitionStage.h>
#include <unwrap/UnwrapStage.h>
#include <wrapping/DxfWrapStage.h>
#include <toolpath/ToolpathStage.h>
#include <compensation/CompensationStage.h>
#include <ordering/OrderingStage.h>
#include <machine/KinematicsStage.h>
#include <postprocessor/custom/CustomPostProcessor.h>

namespace ltc::ui {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Laser Tube CAM");
    resize(1400, 900);

    setupMenuBar();
    setupToolBar();
    setupDockWidgets();
    setupStatusBar();

    regenerateTimer_.setSingleShot(true);
    regenerateTimer_.setInterval(500);
    connect(&regenerateTimer_, &QTimer::timeout, this, &MainWindow::onRegenerateTimeout);
}

MainWindow::~MainWindow() = default;

void MainWindow::setupMenuBar() {
    auto* fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("Import STEP...", this, &MainWindow::onImportStep, QKeySequence("Ctrl+I"));
    fileMenu->addAction("Import DXF...", this, &MainWindow::onImportDxf, QKeySequence("Ctrl+D"));
    fileMenu->addSeparator();
    fileMenu->addAction("Export G-code...", this, &MainWindow::onExportGCode, QKeySequence("Ctrl+E"));
    fileMenu->addSeparator();
    fileMenu->addAction("Exit", this, &QWidget::close);

    auto* genMenu = menuBar()->addMenu("&Generate");
    genMenu->addAction("Generate Toolpath", this, &MainWindow::onGenerateToolpath, QKeySequence("F5"));
}

void MainWindow::setupToolBar() {
    auto* toolbar = addToolBar("Main");
    toolbar->addAction("Import STEP", this, &MainWindow::onImportStep);
    toolbar->addAction("Import DXF", this, &MainWindow::onImportDxf);
    toolbar->addSeparator();
    toolbar->addAction("Generate", this, &MainWindow::onGenerateToolpath);
    toolbar->addAction("Export", this, &MainWindow::onExportGCode);
}

void MainWindow::setupDockWidgets() {
    // Central: 3D Viewer
    viewer_ = new TubeViewer(this);
    setCentralWidget(viewer_);

    // Left dock: Feature Tree
    auto* treeDock = new QDockWidget("Features", this);
    treeView_ = new QTreeView(treeDock);
    treeModel_ = new FeatureTreeModel(this);
    treeView_->setModel(treeModel_);
    treeDock->setWidget(treeView_);
    addDockWidget(Qt::LeftDockWidgetArea, treeDock);

    // Right dock: Property Panel
    auto* propDock = new QDockWidget("Properties", this);
    propertyPanel_ = new PropertyPanel(propDock);
    propDock->setWidget(propertyPanel_);
    addDockWidget(Qt::RightDockWidgetArea, propDock);
    connect(propertyPanel_, &PropertyPanel::paramChanged, this, &MainWindow::onParamChanged);

    // Bottom dock: Output Log
    auto* logDock = new QDockWidget("Output", this);
    outputLog_ = new QPlainTextEdit(logDock);
    outputLog_->setReadOnly(true);
    outputLog_->setMaximumBlockCount(1000);
    logDock->setWidget(outputLog_);
    addDockWidget(Qt::BottomDockWidgetArea, logDock);
}

void MainWindow::setupStatusBar() {
    statusBar()->showMessage("Ready");
}

void MainWindow::logMessage(const QString& msg) {
    outputLog_->appendPlainText("[INFO] " + msg);
}

void MainWindow::logWarning(const QString& msg) {
    outputLog_->appendPlainText("[WARN] " + msg);
}

void MainWindow::logError(const QString& msg) {
    outputLog_->appendPlainText("[ERROR] " + msg);
}

void MainWindow::onImportStep() {
    QString path = QFileDialog::getOpenFileName(this, "Import STEP",
        QString(), "STEP files (*.step *.stp)");
    if (path.isEmpty()) return;

    statusBar()->showMessage("Importing STEP...");
    auto reader = GeometryFactory::createStepReader();
    auto analyzer = GeometryFactory::createTubeAnalyzer();

    StepImportStage stage;
    auto result = stage.execute(path.toStdString(), *reader, *analyzer);

    if (!result.success) {
        logError(QString::fromStdString(result.errorMessage));
        QMessageBox::warning(this, "Import Error", QString::fromStdString(result.errorMessage));
        return;
    }

    document_.profile = result.profile;
    document_.importedGeom.source = ImportSource::STEP;
    document_.importedGeom.originalFile = path.toStdString();
    document_.importedGeom.shapeHandle = result.shapeHandle;
    document_.pipelineState.invalidateFrom(PipelineStage::Import);

    for (const auto& w : result.warnings) logWarning(QString::fromStdString(w));
    logMessage("STEP imported: " + path);
    statusBar()->showMessage("STEP imported", 3000);

    viewer_->displayTube(document_.profile);
    propertyPanel_->setProfile(document_.profile);
}

void MainWindow::onImportDxf() {
    QString path = QFileDialog::getOpenFileName(this, "Import DXF",
        QString(), "DXF files (*.dxf)");
    if (path.isEmpty()) return;

    auto dxfReader = GeometryFactory::createDxfReader();
    DxfImportStage stage;
    auto result = stage.execute(path.toStdString(), *dxfReader);

    if (!result.success) {
        logError(QString::fromStdString(result.errorMessage));
        return;
    }

    document_.importedGeom.source = ImportSource::DXF;
    document_.importedGeom.originalFile = path.toStdString();
    document_.importedGeom.dxfCutContours = result.cutContours;
    document_.importedGeom.dxfEngraveContours = result.engraveContours;
    document_.importedGeom.dxfMarkContours = result.markContours;
    document_.pipelineState.invalidateFrom(PipelineStage::Import);

    logMessage("DXF imported: " + path + " (" +
        QString::number(result.cutContours.size()) + " cut contours)");
    statusBar()->showMessage("DXF imported", 3000);
}

void MainWindow::onGenerateToolpath() {
    runPipeline();
}

void MainWindow::onExportGCode() {
    if (document_.gcode.isEmpty()) {
        QMessageBox::information(this, "Export", "Generate toolpath first");
        return;
    }

    QString path = QFileDialog::getSaveFileName(this, "Export G-code",
        QString(), "G-code (*.nc *.gcode)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        file.write(document_.gcode.content.c_str());
        logMessage("G-code exported: " + path);
    }
}

void MainWindow::onFeatureSelected(int featureId) {
    viewer_->highlightFeature(featureId);
}

void MainWindow::onParamChanged() {
    regenerateTimer_.start();
}

void MainWindow::onRegenerateTimeout() {
    document_.params = propertyPanel_->getParams();
    runPipeline();
}

void MainWindow::runPipeline() {
    statusBar()->showMessage("Generating toolpath...");
    logMessage("Pipeline started");
    // Full pipeline implementation uses TubeDocument::rebuildFrom()
    // Simplified inline version for MVP:
    // (would call each stage sequentially)
    statusBar()->showMessage("Done", 3000);
}

} // namespace ltc::ui
```

- [ ] **Step 4: Commit**

```powershell
git add src/ui/main.cpp src/ui/MainWindow.h src/ui/MainWindow.cpp
git commit -m "feat(ui): implement MainWindow shell with menus and docks"
```

---

> Continues in [plan-phase9-ui-part2.md](plan-phase9-ui-part2.md) — TubeViewer, FeatureTreeModel, PropertyPanel.
