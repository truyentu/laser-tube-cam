#include "MainWindow.h"
#include "LayerReviewFixture.h"
#include "LayerReviewScene.h"
#include "ProjectSessionFlow.h"
#include "dialogs/ImportDialog.h"
#include "dialogs/MachineConfigDialog.h"
#include "dialogs/PostProcessorDialog.h"
#include "dialogs/PreferencesDialog.h"
#include "dialogs/LayerDialogs.h"
#include "dialogs/BasicCraftDialogs.h"
#include "dialogs/GraphicProcessDialogs.h"
#include "dialogs/StandardPartDialog.h"
#include "dialogs/ProfileSteelDialog.h"
#include "dialogs/WrappingPartDialog.h"
#include "dialogs/DrawPartDialog.h"
#include "dialogs/QuickCreatePartDialog.h"
#include "dialogs/TwoDEditingDialog.h"
#include "dialogs/AddRailingPartDialog.h"
#include "dialogs/StairRailingDialog.h"
#include "dialogs/ManageProcessLabelsDialog.h"
#include "dialogs/ImportLayerDialog.h"
#include "dialogs/ResultExportDialog.h"
#include "dialogs/ReportsDialog.h"
#include "dialogs/QuotationConfigDialog.h"
#include "dialogs/SystemConfigDialogs.h"
#include "dialogs/PartCorrectionDialogs.h"
#include "LayerContextWidget.h"
#include "PlacementStripWidget.h"
#include <io/QtAtomicFileStore.h>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QAbstractSpinBox>
#include <QShortcut>
#include <QRadioButton>
#include <QApplication>
#include <QComboBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QDir>
#include <QDockWidget>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMenu>
#include <QMenuBar>
#include <QWidgetAction>
#include <QMessageBox>
#include <QPainter>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QTimer>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <cmath>

namespace ltc {
namespace {
// Only the footer's live text is custom painted; QToolButton keeps menu,
// keyboard, focus and accessibility behavior without a native menu-text inset.
class FooterMenuButton final : public QToolButton {
public:
    using QToolButton::QToolButton;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        QFont f=font(); f.setHintingPreference(QFont::PreferVerticalHinting);
        const bool dark=window()->property("viewTheme").toString()=="dark";
        p.setFont(f); p.setPen(isEnabled()?QColor(dark?"#e5e9ef":"#222"):QColor("#999"));
        p.drawText(QRectF(.25,-.25,width(),height()),Qt::AlignLeft|Qt::AlignVCenter,text());
        if(hasFocus()) {
            p.setPen(QPen(QColor("#777"),1,Qt::DotLine));
            p.drawRect(rect().adjusted(0,0,-1,-1));
        }
    }
};
}

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowIcon(makeLaserTubeAppIcon());
    setWindowTitle(formatProductWindowTitle(QString(), false, uiLanguage_));
    setAcceptDrops(true);

    controller_ = new DocumentController(this);
    partCorrectionFlow_ = new PartCorrectionFlow(*controller_, this);

    // Default tube profile
    auto &doc = controller_->docMutable();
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
    setupCraftPicking();
    sessionFlow_ = new ProjectSessionFlow(*controller_,this);
    if (auto *newProject = ribbonToolbar_->action("new-project"))
        connect(newProject, &QAction::triggered, this, [this] {sessionFlow_->requestNew(this);});
    if (auto *save = ribbonToolbar_->action("save-snapshot"))
        connect(save,&QAction::triggered,this,[this]{sessionFlow_->requestSave(this);});
    if (auto *saveAs = ribbonToolbar_->action("save-project-as"))
        connect(saveAs,&QAction::triggered,this,[this]{sessionFlow_->requestSave(this);});
    if (auto *open = ribbonToolbar_->action("open-snapshot"))
        connect(open,&QAction::triggered,this,[this]{sessionFlow_->requestOpen(this);});

    // Use logical screen coordinates and leave room for the native window frame.
    const auto available = screen()->availableGeometry().size();
    resize(QSize(1280, 800).boundedTo(available - QSize(32, 64)));
}

void MainWindow::setupUi() {

    QFont font("Segoe UI");
    font.setPixelSize(11);
    setFont(font);
    setupMenuBar();
    // Keep existing actions/shortcuts, with the approved client shell owning layout.
    menuBar()->hide();
    shell_ = new QWidget(this);
    shell_->setObjectName("camShell");
    shell_->setStyleSheet("QWidget#camShell {background:#ededed;}");
    auto *root = new QVBoxLayout(shell_);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    auto *title = new QWidget(shell_);
    titleBar_ = title;
    title->setObjectName("camTitleBar");
    title->setFixedHeight(30);
    title->setStyleSheet(
        "QWidget#camTitleBar { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #3B5B8A,stop:1 #2E4A73); "
        "color:#FFFFFF; border-bottom:1px solid #1E3A5F; }"
        "QLabel { color:#FFFFFF; background:transparent; }");
    auto *titleLayout = new QHBoxLayout(title);
    titleLayout->setContentsMargins(10, 0, 10, 0);
    titleLayout->setSpacing(8);
    auto *mark = new QLabel(QString::fromUtf8("◈"), title);
    mark->setStyleSheet("color:#FF6B32;font-size:19px;font-weight:bold;");
    titleLayout->addWidget(mark);
    auto *brandLbl = new QLabel("Laser Tube CAM", title);
    brandLbl->setStyleSheet("color:#F8FAFC;font:600 12px 'Segoe UI';");
    titleLayout->addWidget(brandLbl);
    titleLayout->addSpacing(6);

    const QString qatBtnStyle = QStringLiteral(
        "QToolButton {border:0;background:transparent;color:white;padding:2px 6px;font:11px 'Segoe UI';} "
        "QToolButton:hover {background:rgba(255,255,255,34);border-radius:2px;} "
        "QToolButton:disabled {color:rgba(255,255,255,110);} "
        "QToolButton::menu-indicator {image:none;width:0;height:0;}");
    qatUndoButton_ = new QToolButton(title);
    qatUndoButton_->setObjectName("qatUndoButton");
    qatUndoButton_->setText(QString::fromUtf8("↶"));
    qatUndoButton_->setToolTip("Undo (Ctrl+Z)");
    qatUndoButton_->setStyleSheet(qatBtnStyle);
    qatUndoButton_->setEnabled(false);
    connect(qatUndoButton_, &QToolButton::clicked, controller_, [this] { controller_->undo(); });
    titleLayout->addWidget(qatUndoButton_);

    qatRedoButton_ = new QToolButton(title);
    qatRedoButton_->setObjectName("qatRedoButton");
    qatRedoButton_->setText(QString::fromUtf8("↷"));
    qatRedoButton_->setToolTip("Redo (Ctrl+Y)");
    qatRedoButton_->setStyleSheet(qatBtnStyle);
    qatRedoButton_->setEnabled(false);
    connect(qatRedoButton_, &QToolButton::clicked, controller_, [this] { controller_->redo(); });
    titleLayout->addWidget(qatRedoButton_);

    qatSettingsButton_ = new QToolButton(title);
    qatSettingsButton_->setObjectName("qatSettingsButton");
    qatSettingsButton_->setText(QString::fromUtf8("⚙ ▾"));
    qatSettingsButton_->setToolTip("User para config & Cutting head config");
    qatSettingsButton_->setPopupMode(QToolButton::InstantPopup);
    qatSettingsButton_->setStyleSheet(qatBtnStyle);
    auto *qatMenu = new QMenu(qatSettingsButton_);
    qatMenu->setObjectName("qatSettingsMenu");
    qatMenu->setStyleSheet(
        "QMenu {background:#ffffff;border:1px solid #9aadb9;padding:3px 0;color:#222;font:11px 'Segoe UI';} "
        "QMenu::item {height:24px;padding:0 16px;} "
        "QMenu::item:selected {background:#dce8f4;}");
    auto *qatUserPara = qatMenu->addAction("User para config", this, &MainWindow::openUserParaConfig);
    qatUserPara->setObjectName("qatUserParaConfigAction");
    auto *qatHeadPara = qatMenu->addAction("Cutting head para", this, &MainWindow::openCuttingHeadPara);
    qatHeadPara->setObjectName("qatCuttingHeadParaAction");
    auto *qatLayerCfg = qatMenu->addAction("Layer config", this, &MainWindow::openProjectLayers);
    qatLayerCfg->setObjectName("qatLayerConfigAction");
    qatSettingsButton_->setMenu(qatMenu);
    titleLayout->addWidget(qatSettingsButton_);

    titleLayout->addStretch();
    auto *layers = new QToolButton(title);
    layers->setObjectName("projectLayersEntry");
    layers->setText(QString::fromUtf8("⚙ Project layers"));
    layers->setEnabled(true);
    layers->setToolTip("Project layers");
    connect(layers,&QToolButton::clicked,this,&MainWindow::openProjectLayers);
    layers->setStyleSheet(
        "QToolButton {border:1px solid rgba(255,255,255,48);border-radius:4px;background:rgba(255,255,255,18);"
        "color:white;padding:2px 9px;font:600 11px 'Segoe UI';}"
        "QToolButton:hover {background:rgba(255,255,255,42);}");
    titleLayout->addWidget(layers);
    // Native OS window frame owns minimize/maximize/close; no duplicate client-side −/□/× buttons.
    root->addWidget(title);
    setupCenterPanel();
    setupRibbonToolbar();
    root->addWidget(ribbonToolbar_);
    workspace_ = new QWidget(shell_);
    auto *workspaceLayout = new QHBoxLayout(workspace_);
    workspaceLayout->setContentsMargins(0, 0, 0, 0);
    workspaceLayout->setSpacing(3);
    setupPartsListPanel();
    workspaceLayout->addWidget(partsListWidget_);
    workspaceLayout->addWidget(center_, 1);
    setupLayerPanel();
    workspaceLayout->addWidget(layerPanel_);
    setupNestingPanel();
    root->addWidget(workspace_, 1);
    setupAnimationPanel();
    auto *status = new QWidget(shell_);
    statusBarWidget_ = status;
    status->setObjectName("camStatus");
    status->setFixedHeight(24);
    status->setStyleSheet(
        "QWidget#camStatus {background:#E2E8F0;border-top:1px solid #CBD5E1;}"
        "QLabel {font:10px 'Segoe UI';color:#1E293B;background:transparent;}");
    auto *statusLayout = new QHBoxLayout(status);
    statusLayout->setContentsMargins(10, 0, 10, 0);
    statusLayout->setSpacing(6);
    statusLabel_ = new QLabel("Ready · CAM", status);
    projectState_ = new QLabel("No project loaded", status);
    projectState_->setAlignment(Qt::AlignCenter);
    statusLayout->addWidget(statusLabel_, 1);
    statusLayout->addWidget(projectState_, 1);
    statusUnitsLabel_ = new QLabel("English | mm | Offline preview", status);
    statusUnitsLabel_->setObjectName("camStatusUnits");
    statusUnitsLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusLayout->addWidget(statusUnitsLabel_, 1);

    const QString statusPillCss = QStringLiteral(
        "QToolButton { background:#FFFFFF; color:#1E3A8A; border:1px solid #94A3B8; border-radius:3px; "
        "padding:0px 6px; font:600 10px 'Segoe UI'; min-height:16px; max-height:17px; }"
        "QToolButton:hover { background:#DBEAFE; border-color:#2563EB; }");
    statusLangToggleBtn_ = new QToolButton(status);
    statusLangToggleBtn_->setObjectName("statusLangToggleBtn");
    statusLangToggleBtn_->setText("EN");
    statusLangToggleBtn_->setToolTip("Toggle UI language (English / Tiếng Việt)");
    statusLangToggleBtn_->setCursor(Qt::PointingHandCursor);
    statusLangToggleBtn_->setStyleSheet(statusPillCss);
    connect(statusLangToggleBtn_, &QToolButton::clicked, this, [this] {
        applyUiLanguage(uiLanguage_ == UiLanguage::English ? UiLanguage::Vietnamese : UiLanguage::English);
    });
    statusLayout->addWidget(statusLangToggleBtn_);

    statusUnitToggleBtn_ = new QToolButton(status);
    statusUnitToggleBtn_->setObjectName("statusUnitToggleBtn");
    statusUnitToggleBtn_->setText("mm");
    statusUnitToggleBtn_->setToolTip("Toggle system display unit (Metric mm / Imperial inch)");
    statusUnitToggleBtn_->setCursor(Qt::PointingHandCursor);
    statusUnitToggleBtn_->setStyleSheet(statusPillCss);
    connect(statusUnitToggleBtn_, &QToolButton::clicked, this, [this] {
        if (controller_->layerWorkspace().busy) return;
        SystemConfig cfg = controller_->systemConfig();
        cfg.systemUnit = (cfg.systemUnit == SystemUnitMode::Metric) ? SystemUnitMode::Imperial : SystemUnitMode::Metric;
        controller_->setSystemConfig(cfg);
    });
    statusLayout->addWidget(statusUnitToggleBtn_);
    root->addWidget(status);
    setCentralWidget(shell_);
    statusBar()->hide();

    selectButton_ = new FooterMenuButton(libraryFooter_);
    selectButton_->setObjectName("librarySelect");
    selectButton_->setFixedWidth(38);
    selectButton_->setText(QString::fromUtf8("☷ Select"));
    selectButton_->setPopupMode(QToolButton::InstantPopup);
    auto *selection = new QMenu(selectButton_);
    selection->addAction("Select all contours", controller_, &DocumentController::selectAllFeatures);
    selection->addAction("Deselect all contours", controller_, &DocumentController::clearSelection);
    selection->addAction("Reverse contour selection", controller_, &DocumentController::reverseSelection);
    selectButton_->setMenu(selection);
    sortButton_ = new FooterMenuButton(libraryFooter_);
    sortButton_->setObjectName("librarySort");
    sortButton_->setFixedWidth(30);
    sortButton_->setText(QString::fromUtf8("Sort ▾"));
    sortButton_->setPopupMode(QToolButton::InstantPopup);
    auto *sort = new QMenu(sortButton_);
    const QStringList labels{"Sort by length", "Sort by length (reverse)", "Sort by name",
                             "Sort by name (reverse)"};
    for (int i = 0; i < labels.size(); ++i)
        sort->addAction(labels[i], this, [this, i] {
            partsListWidget_->sortParts(static_cast<PartsListWidget::SortMode>(i));
        });
    sort->addAction("Restore", partsListWidget_, &PartsListWidget::restorePartOrder);
    sortButton_->setMenu(sort);
    libraryFooter_->layout()->setSpacing(13);
    libraryFooter_->layout()->addWidget(selectButton_);
    libraryFooter_->layout()->addWidget(sortButton_);
    static_cast<QHBoxLayout *>(libraryFooter_->layout())->addStretch();
    libraryFooter_->setStyleSheet(
        "QToolButton {border:0;background:transparent;color:#222;font:10px 'Segoe UI';padding:0;}"
        // R02 has one live caret after Sort; the style's native menu indicators
        // otherwise paint over both labels. The buttons still own their menus.
        "QToolButton::menu-indicator {image:none;width:0;height:0;}");

    const auto bindAddShortcut = [this](const char *keyStr, const char *objName, void (MainWindow::*slot)()) {
        auto *sc = new QShortcut(QKeySequence(QString::fromLatin1(keyStr)), this);
        sc->setObjectName(QString::fromLatin1(objName));
        sc->setContext(Qt::WindowShortcut);
        connect(sc, &QShortcut::activated, this, [this, slot] {
            QWidget *fw = QApplication::focusWidget();
            if (qobject_cast<QLineEdit *>(fw) || qobject_cast<QPlainTextEdit *>(fw) ||
                qobject_cast<QAbstractSpinBox *>(fw)) {
                return;
            }
            (this->*slot)();
        });
    };
    bindAddShortcut("U", "addPartShortcutU", &MainWindow::onOpenStep);
    bindAddShortcut("V", "addPartShortcutV", &MainWindow::onCreateStandardPart);
    bindAddShortcut("W", "addPartShortcutW", &MainWindow::onCreateWrappingPart);
    bindAddShortcut("X", "addPartShortcutX", &MainWindow::onCreateDrawPart);

    auto *fitSc = new QShortcut(QKeySequence(Qt::Key_F), this);
    fitSc->setObjectName("viewportFitShortcutF");
    fitSc->setContext(Qt::WindowShortcut);
    connect(fitSc, &QShortcut::activated, this, [this] {
        QWidget *fw = QApplication::focusWidget();
        if (qobject_cast<QLineEdit *>(fw) || qobject_cast<QPlainTextEdit *>(fw) || qobject_cast<QAbstractSpinBox *>(fw))
            return;
        if (viewer_) viewer_->fitAll();
    });
    auto *fullscreenSc = new QShortcut(QKeySequence(Qt::Key_F11), this);
    fullscreenSc->setObjectName("viewportFullscreenShortcutF11");
    fullscreenSc->setContext(Qt::WindowShortcut);
    connect(fullscreenSc, &QShortcut::activated, this, [this] {
        setViewportFullscreen(!viewportFullscreen_);
    });
    auto *nestSc = new QShortcut(QKeySequence(QStringLiteral("Ctrl+N")), this);
    nestSc->setObjectName("autoNestShortcutCtrlN");
    connect(nestSc, &QShortcut::activated, this, [this] {
        if (auto *act = ribbonToolbar_->action("tool-nest"); act && act->isEnabled()) act->trigger();
    });
    auto *gcodeSc = new QShortcut(QKeySequence(QStringLiteral("Ctrl+G")), this);
    gcodeSc->setObjectName("postExportShortcutCtrlG");
    connect(gcodeSc, &QShortcut::activated, this, [this] {
        PostProcessorDialog dlg(controller_, this,
                                nestingResults_ ? nestingResults_->checkedResultIds() : QStringList{});
        dlg.exec();
    });
}

void MainWindow::setupMenuBar() {
    // File menu
    auto *fileMenu = menuBar()->addMenu("&File");
    fileMenu->addAction("Open &DXF", this, &MainWindow::onOpenDxf, QKeySequence("Ctrl+O"));
    fileMenu->addAction("Open &STEP", this, &MainWindow::onOpenStep);
    fileMenu->addSeparator();
    auto *exportJob=fileMenu->addAction("&Export processing package...", this, &MainWindow::onExport, QKeySequence("Ctrl+E"));
    exportJob->setObjectName("menu-job-export");
    auto *legacy=fileMenu->addMenu("Legacy pipeline preview");
    legacy->addAction("Generate legacy preview", this, &MainWindow::onGenerate, QKeySequence("Ctrl+G"));
    legacy->addAction("Export legacy G-code...", this, &MainWindow::onLegacyExport);
    fileMenu->addSeparator();
    fileMenu->addAction("E&xit", this, &QWidget::close, QKeySequence("Ctrl+Q"));

    // Edit menu
    auto *editMenu = menuBar()->addMenu("&Edit");
    editMenu->addAction("&Preferences...", this, [this]() {
        PreferencesDialog dlg(this);
        dlg.exec();
    });

    // View menu
    auto *viewMenu = menuBar()->addMenu("&View");
    viewMenu->addAction("Fit &All", this, [this]() { viewer_->fitAll(); }, QKeySequence("F3"));

    // Rendering mode: shaded tube body overlay on top of the cut paths.
    // Shared with the ribbon's Display dropdown (see setupRibbonToolbar).
    showTubeBodyAction_ = viewMenu->addAction("Rendering mode");
    showTubeBodyAction_->setCheckable(true);
    // Phải khớp với showTube trong TubeViewerWidget::Impl (mặc định BẬT như TubeKit).
    // setChecked() trên action vừa tạo không phát toggled, nên lệch ở đây là menu
    // hiện một đằng viewport vẽ một nẻo.
    showTubeBodyAction_->setChecked(true);
    connect(showTubeBodyAction_, &QAction::toggled, this,
            [this](bool checked) { viewer_->setShowTube(checked); });

    // Serial number: số thứ tự cắt cạnh mỗi biên dạng. Tên lấy nguyên chuỗi của
    // TubeKit để khớp parity.
    showFeatureLabelsAction_ = viewMenu->addAction("Serial number");
    showFeatureLabelsAction_->setCheckable(true);
    showFeatureLabelsAction_->setChecked(true); // Default ON như TubeKit
    connect(showFeatureLabelsAction_, &QAction::toggled, this,
            [this](bool checked) { viewer_->setShowFeatureLabels(checked); });

    // Origin coordinate system: trục XYZ tại gốc phôi (0,0,0). Tên lấy nguyên
    // chuỗi của TubeKit để khớp parity.
    showOriginAxesAction_ = viewMenu->addAction("Origin display coordinate system");
    showOriginAxesAction_->setCheckable(true);
    showOriginAxesAction_->setChecked(true); // Default ON như TubeKit
    connect(showOriginAxesAction_, &QAction::toggled, this,
            [this](bool checked) { viewer_->setShowOriginAxes(checked); });

#ifdef LTC_ENABLE_MACHINE_MODE
    viewMenu->addSeparator();
    viewMenu->addAction("Toggle &Machine Mode", this, &MainWindow::toggleMachineMode);
#endif

    // Tools menu
    auto *toolsMenu = menuBar()->addMenu("&Tools");
    toolsMenu->addAction("&PostProcessor Settings...", this, [this]() {
        PostProcessorDialog dlg(controller_, this,
                                nestingResults_ ? nestingResults_->checkedResultIds() : QStringList{});
        dlg.exec();
    });

    // Machine menu
#ifdef LTC_ENABLE_MACHINE_MODE
    auto *machineMenu = menuBar()->addMenu("&Machine");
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
#endif

    // Help menu
    auto *helpMenu = menuBar()->addMenu("&Help");
    helpMenu->addAction("&About", this, [this]() {
        QMessageBox::about(this, "laser_asking", "Laser Tube Cutting CAM\nv0.1.0");
    });
}

void MainWindow::setupRibbonToolbar() {

    ribbonToolbar_ = new RibbonToolbar(shell_);
    connect(ribbonToolbar_, &RibbonToolbar::generateRequested, this, &MainWindow::onGenerate);
    connect(ribbonToolbar_, &RibbonToolbar::exportRequested, this, &MainWindow::onLegacyExport);
    connect(ribbonToolbar_, &RibbonToolbar::openFileRequested, this, &MainWindow::onOpenStep);
    connect(ribbonToolbar_, &RibbonToolbar::aboutRequested, this, &MainWindow::openAboutTubekit);
    connect(ribbonToolbar_, &RibbonToolbar::userParaConfigRequested, this, &MainWindow::openUserParaConfig);
    connect(ribbonToolbar_, &RibbonToolbar::cuttingHeadParaRequested, this, &MainWindow::openCuttingHeadPara);
    connect(ribbonToolbar_, &RibbonToolbar::settingsRequested, this, [this] {
        PreferencesDialog dlg(this);
        dlg.exec();
    });
    generateAction_ = ribbonToolbar_->generateAction();
    // Ribbon and legacy View menu share one view preference without document edits.
    for(const auto &entry: {qMakePair("display-rendering",showTubeBodyAction_),
                            qMakePair("display-serial",showFeatureLabelsAction_),
                            qMakePair("display-axes",showOriginAxesAction_)}) {
        auto *choice=ribbonToolbar_->action(entry.first);
        choice->setChecked(entry.second->isChecked());
        connect(choice,&QAction::toggled,entry.second,&QAction::setChecked);
        connect(entry.second,&QAction::toggled,choice,&QAction::setChecked);
    }
    connect(ribbonToolbar_->action("display-starts"),&QAction::toggled,
            viewer_,&TubeViewerWidget::setShowPathStarts);
    connect(viewer_, &TubeViewerWidget::pathStartsToggled, this, [this](bool on) {
        if (auto *act = ribbonToolbar_->action("display-starts")) {
            const QSignalBlocker blk(act);
            act->setChecked(on);
        }
    });
    const QStringList presets{"front","rear","left","right","top","bottom","full"};
    for(const auto &preset:presets)
        connect(ribbonToolbar_->action("view-"+preset),&QAction::triggered,
                this,[this,preset]{viewer_->setViewPreset(preset);});
    setupViewTools();
    auto *file = ribbonToolbar_->action("tool-file")->menu();
    connect(ribbonToolbar_->action("review-export"),&QAction::triggered,this,[this]{
        openResultExport(QString::fromStdString(controller_->layerWorkspace().resultId));
    });
    connect(ribbonToolbar_->action("nesting-report"),&QAction::triggered,this,[this]{openReports();});
    connect(ribbonToolbar_->action("report-quotation"),&QAction::triggered,this,[this]{openQuotationConfig();});
    connect(ribbonToolbar_->action("tool-sort"),&QAction::triggered,this,[this]{
        openResultSortMenu(QString::fromStdString(controller_->layerWorkspace().resultId));
    });
    connect(ribbonToolbar_,&RibbonToolbar::simulateRequested,this,&MainWindow::triggerWorkspaceSimulation);
    const std::vector<std::pair<const char *, PartCorrectionOperation>> correctionActions{
        {"pc-r-corner", PartCorrectionOperation::RCornerAdjust},
        {"pc-mirror", PartCorrectionOperation::Mirror},
        {"pc-rotate", PartCorrectionOperation::RotateSection},
        {"pc-rerotate", PartCorrectionOperation::ReRotate},
        {"pc-draw-text", PartCorrectionOperation::DrawText},
        {"pc-wrapping-line", PartCorrectionOperation::WrappingLine},
        {"pc-curve-segment", PartCorrectionOperation::CurveSegment},
        {"pc-merge-line", PartCorrectionOperation::MergeConnectingLine},
        {"pc-break-curve", PartCorrectionOperation::BreakCurve},
        {"pc-split-long-hole", PartCorrectionOperation::SplitLongHole},
        {"pc-replace-line", PartCorrectionOperation::ReplaceAsLine},
        {"pc-quick-special", PartCorrectionOperation::QuickSpecialToolpath},
        {"pc-auto-collision", PartCorrectionOperation::AutoAntiCollision},
        {"pc-manual-vector", PartCorrectionOperation::ManualContourVector},
    };
    for (const auto &[id, operation] : correctionActions)
        connect(ribbonToolbar_->action(id), &QAction::triggered, this,
                [this, operation] { beginPartCorrection(operation); });
    file->addAction("Import legacy DXF…", this, &MainWindow::onOpenDxf);
    auto *postSettingsAction = file->addAction("4-Axis postprocessor settings…", this, [this] {
        PostProcessorDialog dlg(controller_, this,
                                nestingResults_ ? nestingResults_->checkedResultIds() : QStringList{});
        dlg.exec();
    });
    postSettingsAction->setObjectName(QStringLiteral("file-postprocessor-settings"));
    ribbonToolbar_->setPartAvailable(false);
    refreshPartCorrectionAvailability();
    ribbonToolbar_->exportAction()->setEnabled(false);
}

void MainWindow::beginPartCorrection(PartCorrectionOperation operation) {
    if (partCorrectionDialog_) partCorrectionDialog_->close();
    if (partCorrectionSelectionStrip_) partCorrectionSelectionStrip_->close();
    if (partCorrectionPalette_) partCorrectionPalette_->close();
    pendingDrawTextDraft_.reset();
    if (viewer_) viewer_->setCraftPickMode(CraftPickMode::None);
    QString error;
    if (!partCorrectionFlow_->begin(operation, &error)) {
        appendLog(error);
        return;
    }

    auto collectSelectedLocalIds = [this]() -> std::vector<std::string> {
        std::vector<std::string> out;
        const auto ws = controller_->layerWorkspace();
        for (const auto &ref : ws.selected) {
            if (ref.partId == ws.partId) out.push_back(ref.localId);
        }
        if (out.empty()) {
            for (int fid : controller_->selectedFeatureIds()) {
                out.push_back(std::to_string(fid));
            }
        }
        return out;
    };

    const auto activePartIt = std::find_if(
        controller_->doc().library.begin(), controller_->doc().library.end(),
        [this](const LibraryPart &p) { return p.id == controller_->layerWorkspace().partId; });

    if (operation == PartCorrectionOperation::RCornerAdjust) {
        const auto &prof = controller_->doc().profile;
        if (prof.type != ProfileType::Rectangular && prof.type != ProfileType::Square) {
            partCorrectionFlow_->cancel();
            appendLog(QStringLiteral("Command: R corner adjust."));
            appendLog(QStringLiteral("Cancel"));
            return;
        }
        const double nominalR = (activePartIt != controller_->doc().library.end() &&
                                 activePartIt->geometry.nominalCornerRadiusMm.has_value())
                                    ? *activePartIt->geometry.nominalCornerRadiusMm
                                    : prof.cornerRadius;
        RCornerAdjustDialog dlg(prof.cornerRadius, this);
        if (dlg.exec() != QDialog::Accepted) {
            partCorrectionFlow_->cancel();
            return;
        }
        PartCorrectionStep step;
        step.kind = PartCorrectionOpKind::RCornerAdjust;
        step.targetCornerRadiusMm = dlg.selectedRadiusMm();
        step.nominalCornerRadiusMm = nominalR;
        bool noOp = false;
        if (!controller_->applyPartCorrectionToCurrentPart(step, &error, &noOp)) {
            partCorrectionFlow_->cancel();
            appendLog(error);
            return;
        }
        partCorrectionFlow_->cancel();
        appendLog(QStringLiteral("Command: R corner adjust."));
        appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
        if (!noOp) refreshViewport(false);
        return;
    }

    if (operation == PartCorrectionOperation::Mirror) {
        MirrorConfirmDialog dlg(this);
        if (dlg.exec() != QDialog::Accepted) {
            partCorrectionFlow_->cancel();
            return;
        }
        PartCorrectionStep step;
        step.kind = PartCorrectionOpKind::MirrorYoz;
        bool noOp = false;
        if (!controller_->applyPartCorrectionToCurrentPart(step, &error, &noOp)) {
            partCorrectionFlow_->cancel();
            appendLog(error);
            RotatePromptDialog prompt(error, QStringLiteral("prompt"), this);
            prompt.exec();
            return;
        }
        partCorrectionFlow_->cancel();
        appendLog(QStringLiteral("Command: Mirror"));
        appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
        if (!noOp) refreshViewport(false);
        return;
    }

    if (operation == PartCorrectionOperation::RotateSection ||
        operation == PartCorrectionOperation::ReRotate) {
        const auto &prof = controller_->doc().profile;
        if (prof.type == ProfileType::Rectangular || prof.type == ProfileType::Square) {
            partCorrectionFlow_->cancel();
            RotatePromptDialog prompt(
                QStringLiteral("Please select an irregularly shaped section part that has not been sampled!"),
                QStringLiteral("prompt"), this);
            prompt.exec();
            return;
        }
        if (operation == PartCorrectionOperation::ReRotate) {
            const double lastStep = (activePartIt != controller_->doc().library.end())
                                        ? activePartIt->geometry.lastRotateStepDeg
                                        : 0.0;
            partCorrectionFlow_->cancel();
            if (std::abs(lastStep) <= 1e-7) return;
            PartCorrectionStep step;
            step.kind = PartCorrectionOpKind::RotateSection;
            step.rotateAngleDeg = lastStep;
            bool noOp = false;
            if (!controller_->applyPartCorrectionToCurrentPart(step, &error, &noOp)) {
                appendLog(error);
                return;
            }
            appendLog(QStringLiteral("Command: Re-rotate"));
            appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
            if (!noOp) refreshViewport(false);
            return;
        }
        const QString secLabel = (activePartIt != controller_->doc().library.end())
                                     ? QString::fromStdString(activePartIt->name)
                                     : QStringLiteral("Irregular section");
        SectionRotationDialog dlg(prof, secLabel, this);
        if (dlg.exec() != QDialog::Accepted || std::abs(dlg.totalRotationDeg()) <= 1e-7) {
            partCorrectionFlow_->cancel();
            return;
        }
        PartCorrectionStep step;
        step.kind = PartCorrectionOpKind::RotateSection;
        step.rotateAngleDeg = dlg.totalRotationDeg();
        bool noOp = false;
        if (!controller_->applyPartCorrectionToCurrentPart(step, &error, &noOp)) {
            partCorrectionFlow_->cancel();
            appendLog(error);
            RotatePromptDialog prompt(error, QStringLiteral("prompt"), this);
            prompt.exec();
            return;
        }
        partCorrectionFlow_->cancel();
        appendLog(QStringLiteral("Command: Rotate section"));
        appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
        if (!noOp) refreshViewport(false);
        return;
    }

    if (operation == PartCorrectionOperation::WrappingLine) {
        partCorrectionFlow_->cancel();
        if (!controller_->compileCamPaths(controller_->layerWorkspace().partId, &error)) {
            appendLog(error);
            return;
        }
        refreshCraftPickContext();
        viewer_->setCraftPickMode(CraftPickMode::WrappingLinePick);
        appendLog(QStringLiteral("Command: Drawing wrapping line"));
        appendLog(QStringLiteral("Tip: press \"shift\" to change wrapping direction"));
        return;
    }

    if (operation == PartCorrectionOperation::CurveSegment) {
        partCorrectionFlow_->cancel();
        if (!controller_->compileCamPaths(controller_->layerWorkspace().partId, &error)) {
            appendLog(error);
            return;
        }
        refreshCraftPickContext();
        viewer_->setCraftPickMode(CraftPickMode::CurveSegmentPick);
        appendLog(QStringLiteral("Command: Curve segment"));
        return;
    }

    if (operation == PartCorrectionOperation::MergeConnectingLine) {
        MergeConnectingLineDialog dlg(this);
        if (dlg.exec() != QDialog::Accepted) {
            partCorrectionFlow_->cancel();
            return;
        }
        PartCorrectionStep step;
        step.kind = PartCorrectionOpKind::MergeConnectingLine;
        step.maxDistanceMm = dlg.maxDistanceMm();
        step.applyAll = dlg.applyToAll();
        step.onlyMergePath = dlg.onlyMergeCuttingPath();
        step.targetLocalIds = collectSelectedLocalIds();
        bool noOp = false;
        if (!controller_->applyPartCorrectionToCurrentPart(step, &error, &noOp)) {
            partCorrectionFlow_->cancel();
            appendLog(error);
            return;
        }
        partCorrectionFlow_->cancel();
        appendLog(QStringLiteral("Command: Merge connecting line"));
        appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
        if (!noOp) refreshViewport(true);
        return;
    }

    if (operation == PartCorrectionOperation::BreakCurve) {
        partCorrectionFlow_->cancel();
        PartCorrectionStep step;
        step.kind = PartCorrectionOpKind::BreakCurve;
        step.targetLocalIds = collectSelectedLocalIds();
        bool noOp = false;
        if (!controller_->applyPartCorrectionToCurrentPart(step, &error, &noOp)) {
            appendLog(error);
            return;
        }
        appendLog(QStringLiteral("Command: Break up the curve"));
        appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
        if (!noOp) refreshViewport(true);
        return;
    }

    if (operation == PartCorrectionOperation::ReplaceAsLine) {
        ReplaceAsLineDialog dlg(this);
        if (dlg.exec() != QDialog::Accepted) {
            partCorrectionFlow_->cancel();
            return;
        }
        PartCorrectionStep step;
        step.kind = PartCorrectionOpKind::ReplaceAsLine;
        step.maxWidthMm = dlg.maxWidthMm();
        step.targetLocalIds = collectSelectedLocalIds();
        bool noOp = false;
        if (!controller_->applyPartCorrectionToCurrentPart(step, &error, &noOp)) {
            partCorrectionFlow_->cancel();
            appendLog(error);
            return;
        }
        partCorrectionFlow_->cancel();
        appendLog(QStringLiteral("Command: Replace as line"));
        appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
        if (!noOp) refreshViewport(true);
        return;
    }

    if (operation == PartCorrectionOperation::QuickSpecialToolpath) {
        partCorrectionFlow_->cancel();
        PartCorrectionStep step;
        step.kind = PartCorrectionOpKind::QuickSpecialToolpath;
        step.targetLocalIds = collectSelectedLocalIds();
        bool noOp = false;
        if (!controller_->applyPartCorrectionToCurrentPart(step, &error, &noOp)) {
            appendLog(error);
            return;
        }
        appendLog(QStringLiteral("Command: Quick set special toolpath"));
        appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
        if (!noOp) refreshViewport(true);
        return;
    }

    if (operation == PartCorrectionOperation::AutoAntiCollision) {
        AutoAntiCollisionDialog dlg(this);
        dlg.setActiveHeadName(QString::fromStdString(controller_->activeCuttingHeadPreset().name));
        if (dlg.exec() != QDialog::Accepted) {
            partCorrectionFlow_->cancel();
            return;
        }
        partCorrectionFlow_->cancel();
        QStringList failedParts;
        const auto prevRev = controller_->layerProject().contentRevision;
        if (!controller_->applyAutoAntiCollisionScope(dlg.parameters(), dlg.allSectionGroups(),
                                                      &error, &failedParts)) {
            if (!failedParts.isEmpty()) {
                appendLog(QStringLiteral("Failed to modify parts: ") +
                          failedParts.join(QStringLiteral(", ")));
                appendLog(QStringLiteral("Cancel:Auto anti-collision"));
                RotatePromptDialog prompt(
                    QStringLiteral("There are parts that have failed to be modified, please confirm!"),
                    QStringLiteral("prompt"), this);
                prompt.exec();
            } else {
                appendLog(error);
            }
            return;
        }
        const bool noOp = (controller_->layerProject().contentRevision == prevRev);
        appendLog(QStringLiteral("Command: Auto anti-collision"));
        appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
        if (!noOp) {
            refreshViewport(true);
            refreshViewTools();
        }
        return;
    }

    auto *dialog = new PartCorrectionDialog(*partCorrectionFlow_, operation, this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    if (operation == PartCorrectionOperation::SplitLongHole) {
        std::vector<std::string> checkedParts;
        if (partsListWidget_) {
            for (const QString &pid : partsListWidget_->checkedPartIds())
                checkedParts.push_back(pid.toStdString());
        }
        std::vector<std::string> checkedResults;
        if (nestingResults_) {
            for (const QString &rid : nestingResults_->checkedResultIds())
                checkedResults.push_back(rid.toStdString());
        }
        dialog->setSplitLongHoleExternalLists(checkedParts, checkedResults, resultContourSelection_);
    }
    connect(dialog, &PartCorrectionDialog::drawTextPlacementRequested, this,
            [this](const DrawTextPlacementDraft &draft) {
                QString compileErr;
                if (!controller_->compileCamPaths(controller_->layerWorkspace().partId, &compileErr)) {
                    appendLog(compileErr);
                    return;
                }
                pendingDrawTextDraft_ = draft;
                refreshCraftPickContext();
                viewer_->setCraftPickMode(CraftPickMode::DrawTextPick);
                appendLog(QStringLiteral("Command: Draw text"));
            });
    connect(dialog, &PartCorrectionDialog::splitLongHoleCommitted, this,
            [this](bool noOp) {
                appendLog(QStringLiteral("Command: Split long hole"));
                appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
                if (!noOp) {
                    if (controller_->layerWorkspace().resultContext) refreshResultViewport();
                    else refreshViewport(true);
                }
            });
    if (operation == PartCorrectionOperation::ManualContourVector) {
        connect(dialog, &QDialog::accepted, this, [this] {
            appendLog(QStringLiteral("Command: Contour vector edit"));
            appendLog(QStringLiteral("Complete"));
            refreshViewport(true);
            refreshViewTools();
        });
    }
    partCorrectionDialog_ = dialog;
    connect(dialog, &QDialog::finished, this, [this] {
        partCorrectionDialog_.clear();
    });
    dialog->open();
}

void MainWindow::refreshPartCorrectionAvailability() {
    if (!ribbonToolbar_) return;
    const auto workspace = controller_->layerWorkspace();
    const auto part = std::find_if(controller_->layerProject().parts.begin(),
                                   controller_->layerProject().parts.end(),
        [&](const auto &item) { return item.id == workspace.partId; });
    const bool available = !workspace.busy && !workspace.resultContext &&
                           part != controller_->layerProject().parts.end();
    ribbonToolbar_->setPartAvailable(available);
    const bool resultSplitAvailable = !workspace.busy && workspace.resultContext &&
                                      !workspace.resultId.empty();
    if (resultSplitAvailable) {
        if (auto *curveBtn = ribbonToolbar_->action("tool-curve")) curveBtn->setEnabled(true);
        if (auto *splitAct = ribbonToolbar_->action("pc-split-long-hole")) {
            splitAct->setEnabled(true);
            splitAct->setToolTip(QStringLiteral("Split long hole across Displayed / Part list / Nest list"));
        }
    }
    QString reason;
    if (workspace.busy) reason = QStringLiteral("Unavailable while workspace is busy");
    else if (workspace.resultContext) reason = QStringLiteral("Unavailable in Result context");
    else if (part == controller_->layerProject().parts.end()) reason = QStringLiteral("Unavailable until a source Part is loaded");
    else reason = QStringLiteral("Part correction");
    for (const auto &id : {"tool-section", "tool-collision"})
        if (auto *action = ribbonToolbar_->action(id)) action->setToolTip(reason);
    if (auto *curveBtn = ribbonToolbar_->action("tool-curve"))
        curveBtn->setToolTip(resultSplitAvailable ? QStringLiteral("Curve tools (Split long hole available in Result context)") : reason);
    if (available) {
        for (const auto &id : {"pc-r-corner", "pc-mirror", "pc-rotate", "pc-rerotate",
                               "pc-quick-special", "pc-draw-text", "pc-wrapping-line",
                               "pc-curve-segment", "pc-merge-line", "pc-break-curve",
                               "pc-split-long-hole", "pc-replace-line", "pc-auto-collision",
                               "pc-manual-vector"}) {
            if (auto *act = ribbonToolbar_->action(id)) act->setToolTip(act->text());
        }
    } else if (!workspace.resultContext) {
        if (auto *dt = ribbonToolbar_->action("pc-draw-text"))
            dt->setToolTip(QStringLiteral("Unavailable until a source part surface is loaded"));
    }
}

void MainWindow::setupPartsListPanel() {

    partsListWidget_ = new PartsListWidget(workspace_);
    partsListWidget_->setObjectName("camLibrary");
    partsListWidget_->setFixedWidth(296);
    libraryFooter_ = partsListWidget_->findChild<QWidget *>("libraryFooter");
    connect(partsListWidget_, &PartsListWidget::addFromFileRequested, this, &MainWindow::onOpenStep);
    connect(partsListWidget_, &PartsListWidget::addMenuRequested, this, &MainWindow::onAddPart);
    connect(partsListWidget_, &PartsListWidget::standardPartRequested, this, &MainWindow::onCreateStandardPart);
    connect(partsListWidget_, &PartsListWidget::wrappingPartRequested, this, &MainWindow::onCreateWrappingPart);
    connect(partsListWidget_, &PartsListWidget::drawPartRequested, this, &MainWindow::onCreateDrawPart);
    connect(partsListWidget_, &PartsListWidget::editDrawnPartRequested, this, &MainWindow::onEditDrawnPart);
    connect(partsListWidget_, &PartsListWidget::railingPartRequested, this, &MainWindow::onCreateRailingPart);
    connect(partsListWidget_, &PartsListWidget::quickCreateRequested, this, &MainWindow::onCreateQuickPart);
    connect(partsListWidget_, &PartsListWidget::stairRailingRequested, this, &MainWindow::onCreateStairRailing);
    connect(partsListWidget_, &PartsListWidget::authoringScopeNoticeRequested, this, &MainWindow::showAuthoringScopeNotice);
}

void MainWindow::setupLayerPanel() { layerPanel_ = new LayerPanelWidget(workspace_); }

void MainWindow::setupNestingPanel() {

    nestingResults_ = new NestingResultsWidget(logWidget_, center_);
    bottomPanes_ = nestingResults_;
    bottomPanes_->setObjectName("camBottomPanes");
    bottomPanes_->setFixedHeight(145);
    static_cast<QVBoxLayout *>(center_->layout())->addWidget(bottomPanes_);
    paramsPanel_ = new ParamsPanel(this);
    paramsPanel_->hide();
}

void MainWindow::setupCenterPanel() {

    center_ = new QWidget(shell_);
    center_->setObjectName("camCenter");
    auto *centerLayout = new QVBoxLayout(center_);
    centerLayout->setContentsMargins(0, 0, 0, 0);
    centerLayout->setSpacing(4);
    viewportRegion_ = new QWidget(center_);
    viewportRegion_->setObjectName("camViewportRegion");
    viewportRegion_->setStyleSheet("QWidget#camViewportRegion {background:#CBD5E1;border:1px solid #94A3B8;}");
    auto *viewportLayout = new QVBoxLayout(viewportRegion_);
    viewportLayout->setContentsMargins(1, 1, 1, 1);
    viewportLayout->setSpacing(0);
    viewer_ = new TubeViewerWidget(viewportRegion_);
    viewer_->setObjectName("camViewer");
    viewer_->installEventFilter(this);
    connect(viewer_, &TubeViewerWidget::autoNestRequested, this, [this] {
        if (auto *act = ribbonToolbar_->action("tool-nest"); act && act->isEnabled()) act->trigger();
    });
    connect(viewer_, &TubeViewerWidget::fullscreenToggleRequested, this, &MainWindow::setViewportFullscreen);
    viewportLayout->addWidget(viewer_);
    centerLayout->addWidget(viewportRegion_, 1);
    logWidget_ = new LogWidget();
}

#ifdef LTC_ENABLE_MACHINE_MODE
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
        if (machineMode_)
            toggleMachineMode();
    });
    connect(linuxCnc_, &LinuxCncComm::connectionFailed, this, [this](const QString &reason) {
        logWidget_->appendLog("Connection failed: " + reason, LogWidget::Error);
    });
    connect(linuxCnc_, &LinuxCncComm::statusUpdated, machineStatusBar_, &MachineStatusBar::updateStatus);

    // Wire machine panel → LinuxCNC
    connect(machinePanel_, &MachineControlPanel::jogRequested, linuxCnc_, &LinuxCncComm::jog);
    connect(machinePanel_, &MachineControlPanel::jogStopRequested, linuxCnc_, &LinuxCncComm::jogStop);
    connect(machinePanel_, &MachineControlPanel::homeRequested, linuxCnc_, [this]() { linuxCnc_->home(-1); });
    connect(machinePanel_, &MachineControlPanel::startRequested, this,
            [this]() { linuxCnc_->runProgram(0); });
    connect(machinePanel_, &MachineControlPanel::pauseRequested, linuxCnc_, &LinuxCncComm::pause);
    connect(machinePanel_, &MachineControlPanel::resumeRequested, linuxCnc_, &LinuxCncComm::resume);
    connect(machinePanel_, &MachineControlPanel::stopRequested, linuxCnc_, &LinuxCncComm::stop);
    connect(machinePanel_, &MachineControlPanel::feedOverrideChanged, linuxCnc_,
            &LinuxCncComm::setFeedOverride);

    // Laser/Gas via digital outputs (direct cross-thread signal-slot)
    connect(machinePanel_, &MachineControlPanel::shutterToggled, linuxCnc_, &LinuxCncComm::shutter);
    connect(machinePanel_, &MachineControlPanel::aimingToggled, linuxCnc_, &LinuxCncComm::aiming);
    connect(machinePanel_, &MachineControlPanel::laserToggled, this, [this](bool on) {
        if (on)
            QMetaObject::invokeMethod(linuxCnc_, "laserPulse", Qt::QueuedConnection, Q_ARG(int, 50),
                                      Q_ARG(int, 100));
    });
    connect(machinePanel_, &MachineControlPanel::followToggled, linuxCnc_, &LinuxCncComm::follow);
    connect(machinePanel_, &MachineControlPanel::blowToggled, linuxCnc_, &LinuxCncComm::blow);
    connect(machinePanel_, &MachineControlPanel::o2Toggled, linuxCnc_, &LinuxCncComm::o2);

    // Actions
    connect(machinePanel_, &MachineControlPanel::frameRequested, this, [this]() {
        const auto &doc = controller_->doc();
        if (doc.machinePaths.paths.empty()) {
            logWidget_->appendLog("No machine paths — Generate first", LogWidget::Warning);
            return;
        }
        double xMin = 1e9, xMax = -1e9, aMin = 1e9, aMax = -1e9;
        for (const auto &mpath : doc.machinePaths.paths) {
            for (const auto &pt : mpath.points) {
                xMin = std::min(xMin, pt.X);
                xMax = std::max(xMax, pt.X);
                aMin = std::min(aMin, pt.A);
                aMax = std::max(aMax, pt.A);
            }
        }
        QMetaObject::invokeMethod(linuxCnc_, "frame", Qt::QueuedConnection, Q_ARG(double, xMin),
                                  Q_ARG(double, xMax), Q_ARG(double, aMin), Q_ARG(double, aMax));
        logWidget_->appendLog("Frame: tracing bounding box", LogWidget::Info);
    });

    connect(machinePanel_, &MachineControlPanel::dryRunRequested, this, [this]() {
        const auto &doc = controller_->doc();
        if (doc.gcode.isEmpty()) {
            logWidget_->appendLog("No G-code — Generate first", LogWidget::Warning);
            return;
        }
        // Strip laser/gas commands
        QString stripped;
        QStringList laserCmds = {"M62", "M63", "M64", "M65", "M67", "M68"};
        for (const auto &line : QString::fromStdString(doc.gcode.content).split('\n')) {
            QString trimmed = line.trimmed();
            if (trimmed.isEmpty() || trimmed.startsWith(';')) {
                stripped += line + "\n";
                continue;
            }
            bool skip = false;
            for (const auto &cmd : laserCmds) {
                if (trimmed.startsWith(cmd)) {
                    skip = true;
                    break;
                }
            }
            if (trimmed.startsWith("G4"))
                skip = true; // skip dwells (pierce)
            if (!skip)
                stripped += line + "\n";
        }
        QString dryPath = QDir::tempPath() + "/laser_asking_dryrun.ngc";
        QFile f(dryPath);
        if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
            f.write(stripped.toUtf8());
            f.close();
            QMetaObject::invokeMethod(linuxCnc_, "dryRun", Qt::QueuedConnection, Q_ARG(QString, dryPath));
            logWidget_->appendLog("DryRun started (no laser/gas)", LogWidget::Info);
        }
    });

    connect(machinePanel_, &MachineControlPanel::returnZeroRequested, this,
            [this]() { QMetaObject::invokeMethod(linuxCnc_, "returnZero", Qt::QueuedConnection); });

    connect(machinePanel_, &MachineControlPanel::returnMidRequested, this, [this]() {
        double len = controller_->doc().profile.length;
        QMetaObject::invokeMethod(linuxCnc_, "returnMid", Qt::QueuedConnection, Q_ARG(double, len));
    });

    connect(machinePanel_, &MachineControlPanel::ptLocRequested, this,
            [this]() { QMetaObject::invokeMethod(linuxCnc_, "ptLoc", Qt::QueuedConnection); });

    connect(machinePanel_, &MachineControlPanel::forwardRequested, this,
            [this]() { QMetaObject::invokeMethod(linuxCnc_, "stepForward", Qt::QueuedConnection); });
}

void MainWindow::onConnectMachine() {
    if (linuxCnc_->isConnected()) {
        linuxCnc_->disconnect();
    } else {
        // Load from QSettings (set via MachineConfigDialog)
        QSettings s("laser_asking", "machine");
        ConnectionConfig cfg;
        cfg.ip = s.value("connection/ip", "192.168.1.6").toString();
        cfg.port = s.value("connection/port", 5007).toInt();
        cfg.connectPass = s.value("connection/connectPass", "EMC").toString();
        cfg.enablePass = s.value("connection/enablePass", "EMCTOO").toString();
        cfg.pollRateMs = s.value("connection/pollRate", 100).toInt();
        logWidget_->appendLog("Connecting to LinuxCNC at " + cfg.ip + ":" + QString::number(cfg.port),
                              LogWidget::Info);
        QMetaObject::invokeMethod(linuxCnc_, "connectToMachine", Qt::QueuedConnection,
                                  Q_ARG(ltc::ConnectionConfig, cfg));
    }
}

void MainWindow::toggleMachineMode() {
    machineMode_ = !machineMode_;

    if (machineMode_) {
        // Switch to Machine Mode
        ribbonToolbar_->parentWidget()->hide(); // hide ribbon toolbar
        partsListDock_->hide();
        layerDock_->hide();
        nestingDock_->hide();
        animToolbar_->hide();
        machinePanelDock_->show();
        machineStatusBar_->show();
        statusBar()->addWidget(machineStatusBar_, 1);
        statusLabel_->hide();
        modeBadge_->setText("MACHINE");
        modeBadge_->setStyleSheet("QPushButton { background: #4CAF50; color: white; border-radius: 10px; "
                                  "padding: 4px 16px; font-weight: bold; font-size: 11px; }"
                                  "QPushButton:hover { background: #388E3C; }");
    } else {
        // Switch to CAM Mode
        ribbonToolbar_->parentWidget()->show(); // show ribbon toolbar
        partsListDock_->show();
        layerDock_->show();
        nestingDock_->show();
        machinePanelDock_->hide();
        machineStatusBar_->hide();
        statusBar()->removeWidget(machineStatusBar_);
        statusLabel_->show();
        modeBadge_->setText("CAM");
        modeBadge_->setStyleSheet("QPushButton { background: #2196F3; color: white; border-radius: 10px; "
                                  "padding: 4px 16px; font-weight: bold; font-size: 11px; }"
                                  "QPushButton:hover { background: #1976D2; }");
    }
}
#endif // LTC_ENABLE_MACHINE_MODE

void MainWindow::applyViewportChromeStyle(bool lightViewport) {
    if (viewportRegion_) {
        viewportRegion_->setStyleSheet(lightViewport
            ? QStringLiteral("QWidget#camViewportRegion {background:#CBD5E1;border:1px solid #94A3B8;}")
            : QStringLiteral("QWidget#camViewportRegion {background:#0F172A;border:1px solid #334155;}"));
    }
    if (animToolbar_) {
        animToolbar_->setStyleSheet(lightViewport
            ? QStringLiteral(
                "QWidget#camPlayback {background:#F8FAFC;border:1px solid #94A3B8;border-radius:0px;} "
                "QPushButton {font:600 11px 'Segoe UI';padding:4px 10px;background:#FFFFFF;border:1px solid #CBD5E1;border-radius:4px;color:#0F172A;} "
                "QPushButton:hover {background:#E2E8F0;border-color:#94A3B8;} "
                "QPushButton:disabled {background:#F1F5F9;color:#94A3B8;border-color:#CBD5E1;} "
                "QPushButton#reviewPlay {background:#2563EB;border-color:#1D4ED8;color:#FFFFFF;} "
                "QPushButton#reviewPlay:hover {background:#1D4ED8;} "
                "QPushButton#reviewPlay:disabled {background:#E2E8F0;color:#64748B;border-color:#CBD5E1;} "
                "QComboBox {background:#FFFFFF;color:#0F172A;border:1px solid #CBD5E1;border-radius:4px;padding:1px 4px;font:600 10px 'Segoe UI';} "
                "QComboBox:disabled {background:#F1F5F9;color:#94A3B8;border-color:#CBD5E1;} "
                "QLabel {font:600 10px 'Segoe UI';color:#334155;background:transparent;} "
                "QSlider::groove:horizontal {height:4px;background:#CBD5E1;border:0;border-radius:2px;} "
                "QSlider::sub-page:horizontal {background:#0284C7;border-radius:2px;} "
                "QSlider::handle:horizontal {width:12px;margin:-4px 0;background:#2563EB;border:1px solid #FFFFFF;border-radius:6px;} "
                "QSlider::handle:horizontal:disabled {background:#94A3B8;border-color:#F8FAFC;}")
            : QStringLiteral(
                "QWidget#camPlayback {background:#0F172A;border:1px solid #334155;border-radius:0px;} "
                "QPushButton {font:600 11px 'Segoe UI';padding:4px 10px;background:#1E293B;border:1px solid #475569;border-radius:4px;color:#F8FAFC;} "
                "QPushButton:hover {background:#334155;border-color:#64748B;} "
                "QPushButton:disabled {background:#1E293B;color:#64748B;border-color:#334155;} "
                "QPushButton#reviewPlay {background:#2563EB;border-color:#3B82F6;color:#FFFFFF;} "
                "QPushButton#reviewPlay:hover {background:#1D4ED8;} "
                "QPushButton#reviewPlay:disabled {background:#1E293B;color:#64748B;border-color:#334155;} "
                "QComboBox {background:#1E293B;color:#F8FAFC;border:1px solid #475569;border-radius:4px;padding:1px 4px;font:10px 'Segoe UI';} "
                "QComboBox:disabled {color:#64748B;border-color:#334155;} "
                "QLabel {font:10px 'Segoe UI';color:#CBD5E1;background:transparent;} "
                "QSlider::groove:horizontal {height:4px;background:#334155;border:0;border-radius:2px;} "
                "QSlider::sub-page:horizontal {background:#38BDF8;border-radius:2px;} "
                "QSlider::handle:horizontal {width:12px;margin:-4px 0;background:#38BDF8;border:1px solid #FFFFFF;border-radius:6px;} "
                "QSlider::handle:horizontal:disabled {background:#475569;border-color:#64748B;}"));
    }
    if (placementStrip_) {
        placementStrip_->setLightMode(lightViewport);
    }
}

void MainWindow::setupAnimationPanel() {
    animController_ = new AnimationController(this);

    auto *animBar = new QWidget(viewer_);
    animToolbar_ = animBar;
    animBar->setObjectName("camPlayback");
    animBar->setFixedHeight(42);
    applyViewportChromeStyle(viewer_ ? viewer_->isLightViewport() : true);
    auto *controls = new QHBoxLayout(animBar);
    controls->setContentsMargins(8, 7, 8, 7);
    controls->setSpacing(8);
    playBtn_ = new QPushButton(QString::fromUtf8("▶ Simulate"));
    stopBtn_ = new QPushButton(QString::fromUtf8("■ Stop"));
    playBtn_->setObjectName("reviewPlay");stopBtn_->setObjectName("reviewStop");
    const QList<QPair<QString,QString>> reorderButtons{{"reviewMoveFirst","|<"},{"reviewMoveEarlier","<"},{"reviewMoveLater",">"},{"reviewMoveLast",">|"}};
    for(const auto &entry:reorderButtons) {
        auto *button=new QPushButton(entry.second,animBar);button->setObjectName(entry.first);button->setFixedSize(30,24);button->setStyleSheet("padding:0 2px;");button->setEnabled(false);
        button->setToolTip(entry.first=="reviewMoveFirst"?"Move selected contour first":entry.first=="reviewMoveEarlier"?"Move selected contour earlier":entry.first=="reviewMoveLater"?"Move selected contour later":"Move selected contour last");
    }
    speedSlider_ = new QSlider(Qt::Horizontal, animBar);
    speedSlider_->setRange(1, 100);
    speedSlider_->setValue(10);
    speedSlider_->hide();
    auto *speed = new QComboBox(animBar);
    speed->setObjectName("reviewSpeed");
    for (double multiplier : {0.1, 0.25, 0.5, 1.0, 2.0, 4.0}) {
        speed->addItem(QString("%1×").arg(multiplier, 0, 'g', 4), multiplier);
    }
    speed->setCurrentIndex(3); // Default 1×
    speed->setFixedSize(56, 22);
    speed->setToolTip("Simulation speed multiplier (0.1× slow-motion to 4× fast)");
    connect(speed, &QComboBox::currentIndexChanged, this, [this, speed](int) {
        const double mult = std::max(0.05, speed->currentData().toDouble());
        speedSlider_->setValue(qBound(1, qRound(mult * 10.0), 100));
    });
    progressSlider_ = new QSlider(Qt::Horizontal);
    progressSlider_->setObjectName("reviewProgress");
    progressSlider_->setRange(0, 100);
    progressSlider_->setEnabled(false);
    progressSlider_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    animStatus_ = new QLabel("Idle · 0%");
    animStatus_->setObjectName("reviewStatus");animStatus_->setMinimumWidth(120);
    controls->addWidget(playBtn_);
    controls->addWidget(stopBtn_);
    for(const auto &entry:reorderButtons)controls->addWidget(animBar->findChild<QPushButton*>(entry.first));
    controls->addWidget(new QLabel("Speed"));
    controls->addWidget(speed);
    auto *scope = new QLabel("No preview");
    scope->setObjectName("playbackScope");
    scope->setMinimumWidth(82);
    controls->addWidget(scope);
    controls->addWidget(progressSlider_, 1);
    controls->addWidget(animStatus_);
    const QList<QPair<QString,StaticOrderStep>> reorderSteps{{"reviewMoveFirst",StaticOrderStep::MoveFirst},{"reviewMoveEarlier",StaticOrderStep::MoveEarlier},{"reviewMoveLater",StaticOrderStep::MoveLater},{"reviewMoveLast",StaticOrderStep::MoveLast}};
    for(const auto &entry:reorderSteps) {
        auto *button=animBar->findChild<QPushButton*>(entry.first);
        if(!button)continue;
        connect(button,&QPushButton::clicked,this,[this,step=entry.second,speed]{
            if(resultPlaybackTimer_.isActive()) {
                if(step==StaticOrderStep::MoveFirst){simExactPct_=0.0;simSliderSyncAccumSec_=0.0;progressSlider_->setValue(0);}
                else if(step==StaticOrderStep::MoveLast){simExactPct_=100.0;simSliderSyncAccumSec_=0.0;progressSlider_->setValue(100);}
                else if(step==StaticOrderStep::MoveEarlier)speed->setCurrentIndex(qMax(0,speed->currentIndex()-1));
                else if(step==StaticOrderStep::MoveLater)speed->setCurrentIndex(qMin(speed->count()-1,speed->currentIndex()+1));
                return;
            }
            if(partSimMode_ && !controller_->layerWorkspace().resultContext) {
                if(step==StaticOrderStep::MoveFirst)progressSlider_->setValue(0);
                else if(step==StaticOrderStep::MoveEarlier)progressSlider_->setValue(qMax(0,progressSlider_->value()-5));
                else if(step==StaticOrderStep::MoveLater)progressSlider_->setValue(qMin(100,progressSlider_->value()+5));
                else progressSlider_->setValue(100);
                return;
            }
            if(controller_->layerWorkspace().busy||resultContourSelection_.size()!=1)return;
            const auto &workspace=controller_->layerWorkspace(); if(!workspace.resultContext)return;
            QString error;const auto key=*resultContourSelection_.begin();
            if(!controller_->stepResultOrder(workspace.resultId,key,step,&error)) { appendLog(error); return; }
            appendLog("Static contour reorder committed");configureResultPlayback();refreshViewTools();
        });
    }
    animBar->setGeometry(10, viewer_->height() - 50, viewer_->width() - 20, 43);
    animBar->show();
    animBar->raise();

    manualSortBar_=new QWidget(viewer_);manualSortBar_->setObjectName("manualSortBar");
    manualSortBar_->setStyleSheet("QWidget#manualSortBar {background:#203a46;border:1px solid #51778b;} QLabel {color:white;} QPushButton {background:#fafafa;color:#163b65;border:1px solid #aaa;padding:5px;}");
    manualSortBar_->setGeometry(100,viewer_->height()-157,qMax(1,viewer_->width()-120),49);
    auto *manualLayout=new QHBoxLayout(manualSortBar_);manualLayout->setContentsMargins(10,8,10,8);
    manualSortStatus_=new QLabel(manualSortBar_);manualSortStatus_->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    manualLayout->addWidget(manualSortStatus_,1);
    auto *finish=new QPushButton("Finish order",manualSortBar_);finish->setObjectName("manualFinish");
    auto *cancel=new QPushButton("Cancel",manualSortBar_);cancel->setObjectName("manualCancel");
    manualLayout->addWidget(finish);manualLayout->addWidget(cancel);manualSortBar_->hide();
    connect(finish,&QPushButton::clicked,this,[this]{finishManualSort(true);});
    connect(cancel,&QPushButton::clicked,this,[this]{finishManualSort(false);});
    new QShortcut(QKeySequence(Qt::Key_Escape),this,[this]{
        if(manualMergeActive_)exitManualMerge();
        else if(manualSortActive_)finishManualSort(false);
        else if(viewer_->craftPickMode()!=CraftPickMode::None)viewer_->cancelOrStepBackCraftPick();
        else if(viewer_->isMeasureMode())viewer_->setMeasureMode(false);
        else if(viewportFullscreen_)setViewportFullscreen(false);
    });

    playBtn_->setEnabled(false);
    stopBtn_->setEnabled(false);
    // Single unified 60 FPS animation timer using Qt::PreciseTimer (Windows multimedia 1ms resolution)
    // with physical distance-based velocity so every hole & 90° chuck flip moves smoothly across 15–30 frames.
    resultPlaybackTimer_.setTimerType(Qt::PreciseTimer);
    resultPlaybackTimer_.setInterval(16);
    connect(&resultPlaybackTimer_, &QTimer::timeout, this, [this, speed] {
        if ((!resultPlaybackMode_ || resultPlaybackOrder_.empty()) && !partSimMode_) {
            resultPlaybackTimer_.stop();
            viewer_->setSimulationPlaying(false);
            return;
        }
        const double dtSec = simFrameClock_.isValid()
            ? std::clamp(simFrameClock_.restart() / 1000.0, 0.004, 0.05)
            : (1.0 / 60.0);
        const double mult = std::max(0.05, speed->currentData().toDouble());
        const double totalDist = activeSimTrajectory_.totalWeightedDistMm;
        // Large multi-part/multi-contour bars (>1800 mm) advance at physical speed (~250 mm/s at 1x, cap 75s)
        // so holes & rotary flips glide smoothly at 60 FPS; short single-part jobs keep 8s cadence.
        const double baseDurationSec = (totalDist > 1800.0)
            ? std::clamp(totalDist / 250.0, 8.0, 75.0)
            : 8.0;
        simExactPct_ = std::min(100.0, simExactPct_ + ((100.0 / baseDurationSec) * mult) * dtSec);
        simSliderSyncAccumSec_ += dtSec;

        int nextSliderVal = progressSlider_->value();
        const bool reachedEnd = (simExactPct_ >= 100.0 - 1e-6);
        if (reachedEnd) {
            nextSliderVal = 100;
        } else if (totalDist <= 1800.0 && mult >= 1.0 - 1e-6) {
            if (simSliderSyncAccumSec_ >= 0.160) {
                simSliderSyncAccumSec_ = std::fmod(simSliderSyncAccumSec_, 0.160);
                nextSliderVal = qMin(100, progressSlider_->value() + qMax(1, qRound(2.0 * mult)));
            }
        } else {
            nextSliderVal = qBound(0, static_cast<int>(std::floor(simExactPct_ + 1e-6)), 100);
        }

        if (reachedEnd) {
            resultPlaybackTimer_.stop();
            viewer_->setSimulationPlaying(false);
            controller_->setPlaybackBusy(false);
            playBtn_->setText(QString::fromUtf8("▶ Simulate"));
        }
        if (progressSlider_->value() != nextSliderVal) {
            simInternalSliderUpdate_ = true;
            progressSlider_->setValue(nextSliderVal);
            simInternalSliderUpdate_ = false;
        }

        const int displayPct = qBound(0, static_cast<int>(std::floor(simExactPct_ + 1e-6)), 100);
        if (resultPlaybackMode_) {
            int newIdx = resultPlaybackOrder_.empty() ? 0 :
                qBound(0, static_cast<int>(std::round(simExactPct_ * (resultPlaybackOrder_.size() - 1) / 100.0)),
                       static_cast<int>(resultPlaybackOrder_.size()) - 1);
            if (activeSimTrajectory_.valid && !activeSimTrajectory_.samples.empty()) {
                const auto it = std::lower_bound(
                    activeSimTrajectory_.samples.begin(), activeSimTrajectory_.samples.end(), simExactPct_,
                    [](const SimSample4Axis &s, double target) { return s.pct < target; });
                const auto &refSample = (it == activeSimTrajectory_.samples.end())
                    ? activeSimTrajectory_.samples.back()
                    : *it;
                newIdx = qBound(0, refSample.contourIndex, static_cast<int>(resultPlaybackOrder_.size()) - 1);
            }
            if (newIdx != resultPlaybackIndex_ || displayPct != lastSimStatusPct_) {
                resultPlaybackIndex_ = newIdx;
                lastSimStatusPct_ = displayPct;
                animStatus_->setText(QString("Review · %1% · %2/%3")
                    .arg(displayPct)
                    .arg(resultPlaybackIndex_ + 1)
                    .arg(resultPlaybackOrder_.size()));
                updateResultReviewMarker(/*redraw=*/false);
            }
        } else if (displayPct != lastSimStatusPct_) {
            lastSimStatusPct_ = displayPct;
            const int totalC = qMax(1, activeSimTrajectory_.totalContours);
            int curC = qBound(1, static_cast<int>(std::round(simExactPct_ * (totalC - 1) / 100.0)) + 1, totalC);
            if (activeSimTrajectory_.valid && !activeSimTrajectory_.samples.empty()) {
                const auto it = std::lower_bound(
                    activeSimTrajectory_.samples.begin(), activeSimTrajectory_.samples.end(), simExactPct_,
                    [](const SimSample4Axis &s, double target) { return s.pct < target; });
                const auto &refSample = (it == activeSimTrajectory_.samples.end())
                    ? activeSimTrajectory_.samples.back()
                    : *it;
                curC = qBound(1, refSample.contourIndex + 1, totalC);
            }
            animStatus_->setText(QString("Part sim · %1% · %2/%3").arg(displayPct).arg(curC).arg(totalC));
        }
        updateDynamicSimFrame(simExactPct_);
        if (reachedEnd) {
            animStatus_->setText("Complete · 100%");
            configureResultPlayback();
        }
    });

    // Connections
    connect(playBtn_, &QPushButton::clicked, this, [this] {
        if (resultPlaybackMode_ || partSimMode_) {
            if (resultPlaybackTimer_.isActive()) {
                resultPlaybackTimer_.stop();
                viewer_->setSimulationPlaying(false);
                controller_->setPlaybackBusy(false);
                playBtn_->setText(QString::fromUtf8("▶ Simulate"));
                configureResultPlayback();
            } else {
                if (progressSlider_->value() >= 100) {
                    simExactPct_ = 0.0;
                    simInternalSliderUpdate_ = true;
                    progressSlider_->setValue(0);
                    simInternalSliderUpdate_ = false;
                } else {
                    simExactPct_ = static_cast<double>(progressSlider_->value());
                }
                simSliderSyncAccumSec_ = 0.0;
                lastLoggedSimCollision_ = false;
                lastSimStatusPct_ = -1;
                simFrameClock_.start();
                viewer_->setSimulationPlaying(true);
                resultPlaybackTimer_.start();
                controller_->setPlaybackBusy(true);
                playBtn_->setText(QString::fromUtf8("⏸ Pause"));
                updateDynamicSimFrame(simExactPct_);
                configureResultPlayback();
            }
            return;
        }
        if (animController_->isPlaying()) {
            animController_->pause();
            controller_->setPlaybackBusy(false);
            playBtn_->setText(QString::fromUtf8("▶ Simulate"));
        } else {
            animController_->play();
            controller_->setPlaybackBusy(animController_->isPlaying());
            playBtn_->setText(QString::fromUtf8("⏸ Pause"));
        }
    });

    connect(stopBtn_, &QPushButton::clicked, this, [this] {
        if (resultPlaybackMode_ || partSimMode_) {
            stopResultPlayback(true);
            configureResultPlayback();
            return;
        }
        animController_->stop();
        viewer_->clearDynamicSimulationPose();
        controller_->setPlaybackBusy(false);
        playBtn_->setText(QString::fromUtf8("▶ Simulate"));
    });

    connect(speedSlider_, &QSlider::valueChanged, this,
            [this](int val) { animController_->setSpeed(val / 10.0); });

    connect(progressSlider_, &QSlider::valueChanged, this, [this](int val) {
        if (simInternalSliderUpdate_) return;
        if (resultPlaybackMode_ || partSimMode_) {
            simExactPct_ = static_cast<double>(val);
            simSliderSyncAccumSec_ = 0.0;
            lastSimStatusPct_ = val;
            const bool renderDynamic = (val > 0 || resultPlaybackTimer_.isActive());
            if (resultPlaybackMode_) {
                resultPlaybackIndex_ = resultPlaybackOrder_.empty() ? 0 :
                    static_cast<int>(std::round(val * (resultPlaybackOrder_.size() - 1) / 100.0));
                animStatus_->setText(QString("Review · %1% · %2/%3").arg(val).arg(resultPlaybackOrder_.empty() ? 0 : resultPlaybackIndex_ + 1).arg(resultPlaybackOrder_.size()));
                updateResultReviewMarker(/*redraw=*/!renderDynamic);
            } else {
                const int totalC = qMax(1, activeSimTrajectory_.totalContours);
                const int curC = qBound(1, static_cast<int>(std::round(val * (totalC - 1) / 100.0)) + 1, totalC);
                animStatus_->setText(val == 0 && !resultPlaybackTimer_.isActive()
                    ? QStringLiteral("Idle · 0%")
                    : QString("Part sim · %1% · %2/%3").arg(val).arg(curC).arg(totalC));
            }
            if (renderDynamic) {
                updateDynamicSimFrame(simExactPct_);
            } else {
                viewer_->clearDynamicSimulationPose();
            }
        }
    });
    connect(progressSlider_,&QSlider::sliderMoved,this,[this](int val){
        if(!resultPlaybackMode_ && !partSimMode_)animController_->seekTo(val);
    });

    connect(animController_, &AnimationController::positionChanged, this,
            [this](double x, double a, bool laserOn) { viewer_->updateFrame(x, a, laserOn); });

    connect(animController_, &AnimationController::progressChanged, this, [this](int index, int total) {
        progressSlider_->setRange(0, total);
        progressSlider_->setValue(index);
        animStatus_->setText(animController_->statusText());
    });

    connect(animController_, &AnimationController::animationFinished, this,
            [this] { controller_->setPlaybackBusy(false);playBtn_->setText(QString::fromUtf8("▶ Simulate")); });

    // Keyboard shortcuts
    new QShortcut(QKeySequence(Qt::Key_Space), this, [this] { playBtn_->click(); });
    new QShortcut(QKeySequence(Qt::Key_Left), this,
                  [this] {if(!progressSlider_->isEnabled())return;if(resultPlaybackMode_||partSimMode_)progressSlider_->setValue(progressSlider_->value()-1);else animController_->seekTo(animController_->currentIndex() - 1); });
    new QShortcut(QKeySequence(Qt::Key_Right), this,
                  [this] {if(!progressSlider_->isEnabled())return;if(resultPlaybackMode_||partSimMode_)progressSlider_->setValue(progressSlider_->value()+1);else animController_->seekTo(animController_->currentIndex() + 1); });
    new QShortcut(QKeySequence(Qt::Key_Home), this, [this] {if(!progressSlider_->isEnabled())return;if(resultPlaybackMode_||partSimMode_)progressSlider_->setValue(0);else animController_->stop(); });
    new QShortcut(QKeySequence(Qt::Key_End), this,
                  [this] {if(!progressSlider_->isEnabled())return;if(resultPlaybackMode_||partSimMode_)progressSlider_->setValue(100);else animController_->seekTo(animController_->totalPoints() - 1); });
}

namespace {
QIcon makePopupAddIcon(int index) {
    QPixmap pm(20, 20);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    switch (index) {
    case 0:
        p.setPen(QPen(QColor("#c2410c"), 1.2));
        p.setBrush(QColor("#fb923c"));
        p.drawPolygon(QPolygonF{{2, 4}, {13, 2}, {18, 5}, {7, 7}});
        p.drawRect(QRectF(7.5, 6, 4.5, 9));
        p.drawPolygon(QPolygonF{{2, 16}, {13, 13.5}, {18, 16.5}, {7, 18.5}});
        break;
    case 1:
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor("#16a34a"), 1.7));
        p.drawRect(QRectF(2, 2, 6.5, 6.5));
        p.setPen(QPen(QColor("#2563eb"), 1.7));
        p.drawEllipse(QRectF(11, 2, 7, 7));
        p.setPen(QPen(QColor("#dc2626"), 1.7));
        p.drawRoundedRect(QRectF(2, 11.5, 7.5, 5.5), 2.5, 2.5);
        p.setPen(QPen(QColor("#ea580c"), 1.7));
        p.drawPolygon(QPolygonF{{12, 17.5}, {12, 11.5}, {18, 17.5}});
        break;
    case 2:
        p.setPen(QPen(QColor("#64748b"), 1.2));
        p.setBrush(QColor("#cbd5e1"));
        p.drawRoundedRect(QRectF(4.5, 2, 11, 16), 3, 3);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor("#16a34a"), 1.8));
        p.drawArc(QRectF(4, 4.5, 12, 5.5), -20 * 16, 200 * 16);
        p.drawArc(QRectF(4, 10, 12, 5.5), 160 * 16, 200 * 16);
        break;
    case 3:
        p.translate(10, 10);
        p.rotate(-38);
        p.setPen(QPen(QColor("#b45309"), 1.1));
        p.setBrush(QColor("#facc15"));
        p.drawRect(QRectF(-2.8, -6.5, 5.6, 10));
        p.setBrush(QColor("#fde68a"));
        p.drawPolygon(QPolygonF{{-2.8, 3.5}, {2.8, 3.5}, {0, 8}});
        p.setBrush(QColor("#ef4444"));
        p.drawRect(QRectF(-2.8, -8.8, 5.6, 2.3));
        break;
    case 4:
        p.setPen(QPen(QColor("#1d4ed8"), 1.5));
        p.drawLine(2, 4.5, 18, 4.5);
        p.drawLine(2, 15.5, 18, 15.5);
        for (int x : {4, 8, 12, 16}) p.drawLine(x, 4.5, x, 17.5);
        break;
    case 5:
        p.setPen(QPen(QColor("#b91c1c"), 1.0));
        p.setBrush(QColor("#ef4444"));
        p.drawPolygon(QPolygonF{{11, 1.5}, {4.5, 11}, {9.5, 11}, {7.5, 18.5}, {15.5, 9}, {10.5, 9}});
        break;
    default:
        p.setPen(QPen(QColor("#0284c7"), 1.5));
        p.drawLine(2.5, 13.5, 17.5, 4.5);
        p.drawLine(4.5, 13.5, 4.5, 17.5);
        p.drawLine(10, 9.5, 10, 15);
        p.drawLine(15.5, 5.5, 15.5, 12);
        p.drawPolyline(QPolygonF{{2.5, 17.5}, {8, 17.5}, {8, 15}, {13.5, 15}, {13.5, 12}, {18, 12}});
        break;
    }
    return QIcon(pm);
}
} // namespace

void MainWindow::onAddPart() {
    if (controller_->isGenerating() || controller_->layerWorkspace().busy) return;
    if (auto *existing = findChild<QMenu *>("addPartMenu"); existing && existing->isVisible()) {
        existing->close();
        return;
    }
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName("addPartMenu");
    menu->setWindowTitle("Add part");
    menu->setStyleSheet(
        "QMenu#addPartMenu { background:#ffffff; border:1px solid #9aa5b1; padding:3px 0; }"
        "QMenu#addPartMenu::item { padding:6px 18px 6px 8px; color:#1e293b; font:12px 'Segoe UI'; }"
        "QMenu#addPartMenu::item:selected { background:#e6f0fa; color:#0f172a; }"
        "QMenu#addPartMenu::icon { padding-left:6px; }");

    const QStringList labels{
        "Add from file(U)",
        "Add standard part(V)",
        "Add wrapping part(W)",
        "Draw part (X)",
        "Add railing part",
        "Quick create part",
        "Dismantling of stair railings"
    };
    for (int i = 0; i < labels.size(); ++i) {
        auto *act = menu->addAction(makePopupAddIcon(i), labels[i]);
        act->setObjectName(QString("addPartAction%1").arg(i));
        if (i == 0) {
            connect(act, &QAction::triggered, this, &MainWindow::onOpenStep);
        } else if (i == 1) {
            connect(act, &QAction::triggered, this, &MainWindow::onCreateStandardPart);
        } else if (i == 2) {
            connect(act, &QAction::triggered, this, &MainWindow::onCreateWrappingPart);
        } else if (i == 3) {
            connect(act, &QAction::triggered, this, &MainWindow::onCreateDrawPart);
        } else if (i == 4) {
            connect(act, &QAction::triggered, this, &MainWindow::onCreateRailingPart);
        } else if (i == 5) {
            connect(act, &QAction::triggered, this, &MainWindow::onCreateQuickPart);
        } else {
            connect(act, &QAction::triggered, this, &MainWindow::onCreateStairRailing);
        }
    }

    QPoint anchorPos = mapToGlobal(QPoint(4, 163));
    if (auto *addBtn = findChild<QToolButton *>("addPart")) {
        anchorPos = addBtn->mapToGlobal(QPoint(0, addBtn->height() + 1));
    }
    menu->popup(anchorPos);
}
void MainWindow::openWave3AAddMenu() { onAddPart(); }
void MainWindow::showAuthoringScopeNotice(const QString &branchName) {
    QDialog dialog(this,Qt::Dialog|Qt::FramelessWindowHint);
    dialog.setObjectName("authoringScopeNotice");dialog.setWindowTitle("Review scope");
    dialog.setFixedSize(430,228);
    dialog.setStyleSheet("QDialog {background:#efefef;border:1px solid #9aadb9;}"
        "QLabel {color:#173d65;} QPushButton {background:#fafafa;border:1px solid #aaa;padding:4px;color:#173d65;}");
    auto *title=new QLabel("Review scope",&dialog);title->setGeometry(10,0,360,31);
    auto *close=new QPushButton(QStringLiteral("×"),&dialog);close->setGeometry(391,0,38,31);
    close->setStyleSheet("border:0;background:transparent;color:#555;");
    connect(close,&QPushButton::clicked,&dialog,&QDialog::reject);
    auto *heading=new QLabel("Review scope",&dialog);heading->setGeometry(10,38,400,20);
    heading->setStyleSheet("font-weight:bold;color:#222;");
    auto *subtitle=new QLabel(branchName.isEmpty()?QStringLiteral("Selected branch"):branchName,&dialog);subtitle->setGeometry(10,61,400,21);
    for(int y:{94,180}) {auto *line=new QFrame(&dialog);line->setGeometry(1,y,428,1);line->setStyleSheet("background:#aaa;");}
    auto *body=new QLabel("Railing, Quick create and Stair are separate future scopes. Document preserved.",&dialog);
    body->setWordWrap(true);body->setGeometry(14,110,402,55);
    auto *note=new QLabel("Document preserved",&dialog);note->setGeometry(14,191,240,27);
    note->setStyleSheet("color:#777;");
    auto *ok=new QPushButton("OK",&dialog);ok->setGeometry(275,191,65,28);
    auto *cancel=new QPushButton("Cancel",&dialog);cancel->setGeometry(350,191,65,28);
    connect(ok,&QPushButton::clicked,&dialog,&QDialog::accept);
    connect(cancel,&QPushButton::clicked,&dialog,&QDialog::reject);
    dialog.move(mapToGlobal(QPoint((width()-430)/2,(height()-228)/2)));
    dialog.exec();
}
void MainWindow::onCreateStandardPart() {
    if(controller_->isGenerating()||controller_->layerWorkspace().busy)return;
    StandardPartDialog dialog(*controller_,this);
    if(dialog.exec()==QDialog::Accepted) {
        controller_->compileCamPaths(controller_->layerWorkspace().partId);
        appendLog("Circle source appended; no automatic Craft/Nest/Sort");
    }
}
void MainWindow::onCreateWrappingPart() {
    if(controller_->isGenerating()||controller_->layerWorkspace().busy)return;
    WrappingPartDialog dialog(*controller_,this);
    if(dialog.exec()==QDialog::Accepted) {
        controller_->compileCamPaths(controller_->layerWorkspace().partId);
        appendLog("Wrapping part appended; no automatic Craft/Nest/Sort");
    }
}
void MainWindow::onCreateDrawPart() {
    if(controller_->isGenerating()||controller_->layerWorkspace().busy)return;
    DrawPartDialog dialog(*controller_,this);
    dialog.move(mapToGlobal(QPoint((width()-dialog.width())/2,(height()-dialog.height())/2)));
    if(dialog.exec()==QDialog::Accepted) {
        controller_->compileCamPaths(controller_->layerWorkspace().partId);
        appendLog("Drawn part appended; no automatic Craft/Nest/Sort");
    }
}
void MainWindow::onEditDrawnPart(const QString &partId) {
    if(controller_->isGenerating()||controller_->layerWorkspace().busy)return;
    const std::string id=partId.toStdString();
    const auto &doc=controller_->doc();
    const auto srcIt=std::find_if(doc.library.begin(),doc.library.end(),
        [&](const LibraryPart &p){return p.id==id;});
    if(srcIt==doc.library.end()||!srcIt->geometry.isDrawn()||
       !srcIt->geometry.drawSpec||!srcIt->geometry.drawSpec->authoredInSmartDraw)return;
    const PartDrawSpec existingSpec=
        (id==controller_->layerWorkspace().partId&&!controller_->layerWorkspace().resultContext&&
         doc.importedGeom.isDrawn()&&doc.importedGeom.drawSpec&&
         doc.importedGeom.drawSpec->authoredInSmartDraw)
            ?*doc.importedGeom.drawSpec
            :*srcIt->geometry.drawSpec;
    DrawPartDialog dialog(*controller_,id,existingSpec,this);
    if (viewer_ && !viewer_->bendExclusionZones().empty() && dialog.previewViewer()) {
        dialog.previewViewer()->setBendExclusionZones(viewer_->bendExclusionZones(), viewer_->bendExclusionRadiusMm());
    }
    dialog.move(mapToGlobal(QPoint((width()-dialog.width())/2,(height()-dialog.height())/2)));
    if(dialog.exec()==QDialog::Accepted) {
        controller_->compileCamPaths(controller_->layerWorkspace().partId);
        appendLog("Drawn part updated; affected unlocked Results marked stale");
    }
}
void MainWindow::onCreateRailingPart() {
    if(controller_->isGenerating()||controller_->layerWorkspace().busy)return;
    AddRailingPartDialog dialog(*controller_,this);
    if(dialog.exec()==QDialog::Accepted) {
        controller_->compileCamPaths(controller_->layerWorkspace().partId);
        appendLog("Command: Add railing part -> Complete");
    }
}
void MainWindow::onCreateQuickPart() {
    if(controller_->isGenerating()||controller_->layerWorkspace().busy)return;
    QuickCreatePartDialog dialog(*controller_,this);
    if(dialog.exec()==QDialog::Accepted) {
        controller_->compileCamPaths(controller_->layerWorkspace().partId);
        appendLog("Command: Quick create part -> Complete");
    }
}
void MainWindow::onCreateStairRailing() {
    if(controller_->isGenerating()||controller_->layerWorkspace().busy)return;
    StairRailingDialog dialog(*controller_,this);
    if(dialog.exec()==QDialog::Accepted) {
        controller_->compileCamPaths(controller_->layerWorkspace().partId);
        appendLog("Command: Dismantling of stair railings -> Complete");
    }
}
void MainWindow::onOpenTwoDEditing() {
    if(!controller_->canUseBasicCraft())return;
    TwoDEditingDialog dialog(*controller_,this);
    if(dialog.exec()==QDialog::Accepted) {
        controller_->compileCamPaths(controller_->layerWorkspace().partId);
        appendLog("Command: 2D editing -> Saved");
    }
}
void MainWindow::onOpenDxf() {
    QString path =
        QFileDialog::getOpenFileName(this, "Open DXF File", QString(), "DXF Files (*.dxf);;All Files (*)");
    if (path.isEmpty())
        return;

    appendLog("Opening: " + path);
    ImportLayerDialog dialog(*controller_,controller_->prepareDxf(path),this);
    if (dialog.exec() == QDialog::Accepted) {
        controller_->compileCamPaths(controller_->layerWorkspace().partId);
    }
}

void MainWindow::onOpenStep() {
    // Task 3.1: Use ImportDialog with preview
    ImportDialog dlg(this);
    dlg.setCommitHandler([this,&dlg]() {
        const QString sel = dlg.selectedFilePath();
        if (sel.endsWith(".eedf", Qt::CaseInsensitive) || sel.endsWith(".modelpart", Qt::CaseInsensitive)) {
            QString err;
            if (controller_->importProjectEedf(sel, &err)) {
                appendLog(QString::fromUtf8("✓ Imported model part: ") + sel);
                return QString();
            }
            return err.isEmpty() ? QStringLiteral("Failed to import part file") : err;
        }
        bool success=false;
        QString message="Wait until the workspace is stopped";
        auto receipt=connect(controller_,&DocumentController::importComplete,&dlg,
            [&](bool ok,const QString &result){success=ok;message=result;});
        controller_->importStep(sel,dlg.options());
        disconnect(receipt);
        return success?QString():message;
    });

    // Connect preview signal to load STEP in preview viewer
    connect(&dlg, &ImportDialog::previewRequested, this, [this, &dlg](const QString &path) {
        // Load STEP file in preview viewer
        dlg.previewViewer()->displayStepShape(path.toStdString());
    });

    dlg.exec();
}

void MainWindow::onGenerate() {
    if (!controller_->doc().importedGeom.hasGeometry()) {
        QMessageBox::information(this, "No File", "Open a DXF or STEP file first.");
        return;
    }

    // Sync params from panel to document
    auto &doc = controller_->docMutable();
    doc.params = paramsPanel_->getProcessParams();
    auto tubeProfile = paramsPanel_->getTubeProfile();
    doc.profile.type = tubeProfile.type;
    doc.profile.outerRadius = tubeProfile.outerRadius;
    doc.profile.length = tubeProfile.length;
    doc.profile.wallThickness = tubeProfile.wallThickness;

    appendLog("Generating toolpath...");
    appendLog(QString("Profile: R=%1 L=%2 type=%3")
                  .arg(doc.profile.outerRadius)
                  .arg(doc.profile.length)
                  .arg(doc.profile.isRound() ? "Round" : "Rect"));

    // Delegate to controller
    controller_->generate();
}

void MainWindow::onPipelineComplete(bool success, const QStringList &warnings) {
    const auto &doc = controller_->doc();

    if (success) {
        appendLog(QString("Features detected: %1").arg(doc.features.features.size()));
        for (const auto &f : doc.features.features) {
            appendLog(QString("  Feature %1: type=%2 pts=%3")
                          .arg(f.id)
                          .arg(static_cast<int>(f.type))
                          .arg(f.boundary3D.points.size()));
        }

        partsListWidget_->setDocument(doc);
        paramsPanel_->setDocument(doc);

        if (!doc.gcode.isEmpty()) {
            nestingResults_->setGcodePreview(QString::fromStdString(doc.gcode.content));
            appendLog(QString("G-code generated: %1 lines").arg(doc.gcode.lineCount));
        } else {
            logWidget_->appendLog("G-code generation produced empty output", LogWidget::Warning);
        }

        refreshViewport();
        ribbonToolbar_->exportAction()->setEnabled(!doc.gcode.isEmpty());

        // Setup animation with generated machine paths
        if (!doc.machinePaths.paths.empty()) {
            animController_->setData(doc.machinePaths, doc.profile.outerRadius);
            viewer_->createLaserMarker(doc.profile.outerRadius, doc.machine.defaultStandoff);
            playBtn_->setEnabled(true);
            stopBtn_->setEnabled(true);
            progressSlider_->setEnabled(true);
            progressSlider_->setRange(0, animController_->totalPoints());
            appendLog(QString("Animation ready: %1 points").arg(animController_->totalPoints()));
        }

        logWidget_->appendLog(QString("Generated: %1 features").arg(doc.features.features.size()),
                              LogWidget::Success);
    } else {
        logWidget_->appendLog("Generate failed", LogWidget::Error);
    }

    for (const auto &w : warnings) {
        logWidget_->appendLog(w, LogWidget::Warning);
    }

    updateStatus();
}

void MainWindow::refreshViewport(bool preserveCamera) {
    if (viewportResultMode_) preserveCamera = false;
    viewportResultMode_=false;displayedResultKey_.clear();
    const auto &doc = controller_->doc();

    if (!preserveCamera) {
        displayedCamScene_.reset(); displayedSourceFallbackKey_.clear();
        viewer_->clearAll();
        if (!doc.importedGeom.hasGeometry()) {viewer_->setTubeInfo(TubeProfile{});return;}
        const auto source=std::find_if(doc.library.begin(),doc.library.end(),[&](const auto &p){return p.id==controller_->layerWorkspace().partId;});
        const bool hasSectionCorrection = std::any_of(
            doc.importedGeom.partCorrections.begin(), doc.importedGeom.partCorrections.end(),
            [](const PartCorrectionStep &s) {
                return s.kind == PartCorrectionOpKind::RCornerAdjust ||
                       s.kind == PartCorrectionOpKind::MirrorYoz ||
                       s.kind == PartCorrectionOpKind::RotateSection;
            });
        const std::optional<double> nominalR = (source != doc.library.end())
                                                   ? source->geometry.nominalCornerRadiusMm
                                                   : doc.importedGeom.nominalCornerRadiusMm;
        if(!hasSectionCorrection &&
           (doc.importedGeom.isSTEP()||(doc.importedGeom.isDrawn()&&doc.importedGeom.drawSpec)||(doc.importedGeom.isDXF()&&doc.importedGeom.hasEndCutoffs))) {
            if(source==doc.library.end()||!viewer_->displaySourceGeometry(doc.importedGeom,source->acceptedAsset))
                viewer_->showResultUnavailable("Source geometry could not be reconstructed");
        }else if(hasSectionCorrection||!doc.importedGeom.isDXF()||source==doc.library.end()||!viewer_->displaySourceGeometry(doc.importedGeom,source->acceptedAsset)) {
            viewer_->displayTube(doc.profile);
        }
        viewer_->setTubeInfo(doc.profile, nominalR);
        viewer_->setOriginAxes(doc.profile);
        viewer_->setSeamAngle(doc.seamAngle);
    }

    // Source/current-part presentation is always derived from the committed,
    // typed cache. When unavailable, keep source geometry and show recognized
    // boundaries; never draw a partial or implicitly regenerate CAM.
    const auto presentation = controller_->camPathPresentation();
    if (presentation.scene) {
        if (displayedCamScene_ != presentation.scene) {
            if (viewer_->displayCamPathScene(*presentation.scene)) displayedCamScene_ = presentation.scene;
            else {
                displayedCamScene_.reset(); displayedSourceFallbackKey_.clear();
                viewer_->displayFeatureBoundaries(doc.features);
                viewer_->showCamSceneStatus("CAM scene could not be rendered. Source boundaries only.", false);
            }
        }
        if (displayedCamScene_) viewer_->showCamSceneStatus(QString(), true);
        if (doc.importedGeom.hasGeometry()) {
            TubeProfile infoProf = doc.profile;
            if (!controller_->layerWorkspace().partId.empty())
                infoProf.length = controller_->effectivePartLengthMm(controller_->layerWorkspace().partId);
            const auto srcIt = std::find_if(doc.library.begin(), doc.library.end(),
                                            [&](const auto &p) { return p.id == controller_->layerWorkspace().partId; });
            const std::optional<double> nominalR = (srcIt != doc.library.end())
                                                       ? srcIt->geometry.nominalCornerRadiusMm
                                                       : doc.importedGeom.nominalCornerRadiusMm;
            viewer_->setTubeInfo(infoProf, nominalR);
        }
    } else if (doc.importedGeom.hasGeometry()) {
        const auto key = QString("%1/%2/%3").arg(controller_->layerProject().generation)
            .arg(controller_->layerProject().contentRevision)
            .arg(QString::fromStdString(controller_->layerWorkspace().partId));
        if (displayedCamScene_ || displayedSourceFallbackKey_ != key) {
            displayedCamScene_.reset(); displayedSourceFallbackKey_ = key;
            viewer_->displayFeatureBoundaries(doc.features);
        }
        viewer_->showCamSceneStatus(presentation.unavailableReason + ". Source boundaries only.", false);
    } else {
        viewer_->clearPathOverlay();
    }

    // A layer/selection refresh passes preserveCamera and must not reframe the
    // existing viewport. Source/geometry changes still fit after first paint.
    if (!preserveCamera) {
        const auto token=layerToken(controller_->layerProject(),controller_->layerWorkspace());
        QTimer::singleShot(50, viewer_, [this,token]() {
            // Undo/Open may briefly present a source before restoring a Result.
            // A delayed source fit must never run against that replacement scene.
            if(viewer_->isVisible()&&token==layerToken(controller_->layerProject(),controller_->layerWorkspace()))
                viewer_->fitAll();
        });
    }
}
void MainWindow::refreshResultViewport() {
    const auto workspace=controller_->layerWorkspace();
    if(!workspace.resultContext) {
        if(viewportResultMode_)refreshViewport();
        return;
    }
    const auto &project=controller_->layerProject();
    const QString key=QString("%1/%2/%3").arg(project.generation).arg(project.contentRevision)
        .arg(QString::fromStdString(workspace.resultId));
    if(viewportResultMode_ && displayedResultKey_==key)return;
    viewportResultMode_=true;displayedResultKey_=key;
    displayedCamScene_.reset(); displayedSourceFallbackKey_.clear();
    std::string error;
    const auto scene=buildResultScene(controller_->doc(),workspace.resultId,&error);
    if(scene)viewer_->displayResultScene(*scene);
    else viewer_->showResultUnavailable(QString::fromStdString(error));
}

void MainWindow::setupControllerConnections() {
    connect(controller_, &DocumentController::documentChanged, this,
            &MainWindow::refreshPartCorrectionAvailability);
    connect(controller_, &DocumentController::layersChanged, this,
            &MainWindow::refreshPartCorrectionAvailability);
    connect(controller_, &DocumentController::currentPartChanged, this,
            &MainWindow::refreshPartCorrectionAvailability);
    connect(controller_, &DocumentController::generateStarted, this,
            &MainWindow::refreshPartCorrectionAvailability);
    connect(controller_, &DocumentController::generateComplete, this,
            [this](bool, const QStringList &) { refreshPartCorrectionAvailability(); });
    connect(viewer_,&TubeViewerWidget::resultContourClicked,this,&MainWindow::pickResultContour);
    placementStrip_=new PlacementStripWidget(viewer_);
    placementStrip_->setGeometry(18,viewer_->height()-87,qMax(1,viewer_->width()-36),29);
    applyViewportChromeStyle(viewer_->isLightViewport());
    connect(placementStrip_,&PlacementStripWidget::placementRequested,this,[this](const QString &resultId,const QString &placementId){
        if(manualMergeActive_){pickManualMerge(resultId,placementId,QApplication::keyboardModifiers());return;}
        if(controller_->layerWorkspace().busy)return;
        auto *dialog=new PlacementMenuDialog(*controller_,resultId,placementId,this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
    });
    connect(viewer_,&TubeViewerWidget::resultPlacementClicked,this,[this](const QString &resultId,const QString &placementId){
        if(manualMergeActive_){pickManualMerge(resultId,placementId,QApplication::keyboardModifiers());return;}
        const auto workspace=controller_->layerWorkspace();
        if(workspace.busy || !workspace.resultContext || workspace.resultId!=resultId.toStdString() ||
           !controller_->canUseResult(workspace.resultId,ResultAction::ManualEdit))return;
        if(auto *old=findChild<QDialog*>("placementMenuDialog");old && old->isVisible())return;
        auto *dialog=new PlacementMenuDialog(*controller_,resultId,placementId,this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
    });
    for(const auto &pair:{std::make_pair("tool-start",CraftOperation::Start),std::make_pair("tool-lead",CraftOperation::Lead),std::make_pair("tool-comp",CraftOperation::Compensation),std::make_pair("tool-micro",CraftOperation::Microjoint)}) {
      connect(ribbonToolbar_->action(pair.first),&QAction::triggered,this,[this,op=pair.second] {
        if(!controller_->canUseBasicCraft())return;
        try {
          QDialog *dialog=(op==CraftOperation::Start||op==CraftOperation::Microjoint)
            ?static_cast<QDialog *>(new BasicCraftMenu(*controller_,op,this))
            :static_cast<QDialog *>(new BasicCraftDialog(*controller_,op,this));
          if(auto *menu=qobject_cast<BasicCraftMenu*>(dialog))connect(menu,&BasicCraftMenu::directPlacementRequested,this,&MainWindow::beginCraftPicking);
          dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
        } catch(const LayerError &error) {appendLog(QString::fromUtf8(error.what()));}
      });
    }
    auto openDialog=[this](QDialog *dialog){dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();};
    connect(ribbonToolbar_->action("tool-edit"),&QAction::triggered,this,&MainWindow::onOpenTwoDEditing);
    connect(ribbonToolbar_->action("open-2d-editing"),&QAction::triggered,this,&MainWindow::onOpenTwoDEditing);
    connect(ribbonToolbar_->action("tool-overcut"),&QAction::triggered,this,[this,openDialog]{openDialog(new OvercutGapDialog(*controller_,this));});
    connect(ribbonToolbar_->action("move-graphic"),&QAction::triggered,this,[this,openDialog]{openDialog(new MoveGraphicDialog(*controller_,this));});
    connect(ribbonToolbar_->action("lead-outside"),&QAction::triggered,this,[this,openDialog]{openDialog(new LeadOutsidePlateDialog(*controller_,this));});
    connect(ribbonToolbar_->action("lead-check"),&QAction::triggered,this,[this,openDialog]{openDialog(new CheckLeadDialog(*controller_,this));});
    connect(ribbonToolbar_->action("lead-flip"),&QAction::triggered,this,[this]{try {controller_->flipLead(true);} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("tool-outer-inner"),&QAction::triggered,this,[this]{try {if(controller_->flipLead(true).changed)appendLog("Command: Switch outer/inner cut");} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("tool-inner"),&QAction::triggered,this,[this]{try {if(controller_->applyInnerContour().changed)appendLog("Command: Inner contour");else{appendLog("Command: Inner contour");appendLog("Cancel");}} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("inner-clear"),&QAction::triggered,this,[this]{try {if(controller_->clearInnerContour(false).changed)appendLog("Command: Clear inner contour");else{appendLog("Command: Clear inner contour");appendLog("Cancel");}} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("inner-clear-all"),&QAction::triggered,this,[this]{try {if(controller_->clearInnerContour(true).changed)appendLog("Command: Clear all inner contour");else{appendLog("Command: Clear all inner contour");appendLog("Cancel");}} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("tool-hole"),&QAction::triggered,this,[this]{try {if(controller_->applyIntersectHole(IntersectHoleMode::Common).changed)appendLog("Command: Set common intersecting hole");else{appendLog("Command: Set common intersecting hole");appendLog("Cancel");}} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("hole-common"),&QAction::triggered,this,[this]{try {if(controller_->applyIntersectHole(IntersectHoleMode::Common).changed)appendLog("Command: Set common intersecting hole");else{appendLog("Command: Set common intersecting hole");appendLog("Cancel");}} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("hole-vertical"),&QAction::triggered,this,[this]{try {if(controller_->applyIntersectHole(IntersectHoleMode::Vertical).changed)appendLog("Command: Set vertical intersecting hole");else{appendLog("Command: Set vertical intersecting hole");appendLog("Cancel");}} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("hole-horizontal"),&QAction::triggered,this,[this]{try {if(controller_->applyIntersectHole(IntersectHoleMode::Horizontal).changed)appendLog("Command: Set horizontal intersecting hole");else{appendLog("Command: Set horizontal intersecting hole");appendLog("Cancel");}} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("weld-compensate-all"),&QAction::triggered,this,[this]{try {if(controller_->compensateAllSections(false).changed)appendLog("Command: Compensate all section");else{appendLog("Command: Compensate all section");appendLog("Cancel");}} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("weld-splicing"),&QAction::triggered,this,[this,openDialog]{openDialog(new MaleFemaleSplicingDialog(*controller_,this));});
    connect(ribbonToolbar_->action("weld-avoidance"),&QAction::triggered,this,[this,openDialog]{openDialog(new WeldseamAvoidanceDialog(*controller_,this));});
    connect(ribbonToolbar_->action("tool-cutoff"),&QAction::triggered,this,[this,openDialog]{openDialog(new CornerCutoffDialog(*controller_,this));});
    connect(ribbonToolbar_->action("cutoff-grid"),&QAction::triggered,this,[this,openDialog]{openDialog(new GridCutoffDialog(*controller_,this));});
    connect(ribbonToolbar_->action("cutoff-corner"),&QAction::triggered,this,[this,openDialog]{openDialog(new CornerCutoffDialog(*controller_,this));});
    connect(ribbonToolbar_->action("cutoff-manual"),&QAction::triggered,this,[this]{controller_->clearSelection();beginTwoPointCraftPick(CraftPickMode::ManualCutoffPick);});
    connect(ribbonToolbar_->action("tool-fly"),&QAction::triggered,this,[this,openDialog]{openDialog(new ArcFlycutDialog(*controller_,this));});
    connect(ribbonToolbar_->action("fly-arc"),&QAction::triggered,this,[this,openDialog]{openDialog(new ArcFlycutDialog(*controller_,this));});
    connect(ribbonToolbar_->action("fly-square"),&QAction::triggered,this,[this,openDialog]{openDialog(new SquareFlycutDialog(*controller_,this));});
    connect(ribbonToolbar_->action("tool-move"),&QAction::triggered,this,[this,openDialog]{openDialog(new MoveGraphicDialog(*controller_,this));});
    connect(ribbonToolbar_->action("lead-set"),&QAction::triggered,this,[this]{if(!controller_->canUseBasicCraft())return;try {auto *d=new BasicCraftDialog(*controller_,CraftOperation::Lead,this);d->setAttribute(Qt::WA_DeleteOnClose);d->open();} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("tool-bridge"),&QAction::triggered,this,[this]{
        auto *dlg = new BridgeDialog(*controller_, this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        connect(dlg, &QDialog::accepted, this, [this, dlg] {
            if (!dlg->appliedDirectly())
                beginTwoPointCraftPick(CraftPickMode::BridgePick, dlg->maxDistanceMm(), dlg->widthMm());
            else
                appendLog("Command: Bridge");
        });
        dlg->open();
    });
    connect(ribbonToolbar_->action("tool-reverse"),&QAction::triggered,this,[this]{try {controller_->reverseCraft(WindingTarget::Toggle);} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("reverse-toggle"),&QAction::triggered,this,[this]{try {controller_->reverseCraft(WindingTarget::Toggle);} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("reverse-cw"),&QAction::triggered,this,[this]{try {controller_->reverseCraft(WindingTarget::Clockwise);} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("reverse-ccw"),&QAction::triggered,this,[this]{try {controller_->reverseCraft(WindingTarget::CounterClockwise);} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    const std::vector<std::pair<const char *,CraftClearKind>> clearActions{
        {"clear-start",CraftClearKind::StartClosure},
        {"clear-lead-in",CraftClearKind::LeadIn},
        {"clear-lead-out",CraftClearKind::LeadOut},
        {"clear-compensation",CraftClearKind::Compensation},
        {"clear-microjoint",CraftClearKind::Microjoint},
        {"clear-cutoff",CraftClearKind::Cutoff},
        {"clear-arc-flycut",CraftClearKind::ArcFlycut},
        {"clear-square-flycut",CraftClearKind::SquareHoleFlycut},
        {"clear-reverse",CraftClearKind::Reverse},
        {"clear-move",CraftClearKind::Move},
        {"clear-bridge",CraftClearKind::Bridge},
        {"clear-intersect-hole",CraftClearKind::IntersectHole},
        {"clear-weldseam",CraftClearKind::WeldseamCompensation},
        {"clear-all",CraftClearKind::All}};
    for(const auto &[id,kind]:clearActions)connect(ribbonToolbar_->action(id),&QAction::triggered,this,[this,kind]{try {controller_->clearCraft(kind);} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("closure-seal"),&QAction::triggered,this,[this]{try {controller_->setCraftClosure(ClosureMode::Seal,0);} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("closure-overcut"),&QAction::triggered,this,[this]{try {controller_->setCraftClosure(ClosureMode::Overcut,3);} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("closure-gap"),&QAction::triggered,this,[this]{try {controller_->setCraftClosure(ClosureMode::Gap,3);} catch(const LayerError &e){appendLog(QString::fromUtf8(e.what()));}});
    connect(ribbonToolbar_->action("tool-nest"), &QAction::triggered, this, [this] {
        if (controller_->layerProject().parts.empty() || controller_->layerWorkspace().busy) return;
        auto *dialog = new NestDialog(*controller_, partsListWidget_->checkedPartIds(), this);
        dialog->setAttribute(Qt::WA_DeleteOnClose); dialog->open();
    });
        connect(partsListWidget_, &PartsListWidget::manualStockRequested, this, [this](const QString &partId) {
            if(controller_->layerWorkspace().busy)return;
            auto *dialog = new ManualStockDialog(*controller_, partId, this);
            dialog->setAttribute(Qt::WA_DeleteOnClose); dialog->open();
        });
        connect(partsListWidget_, &PartsListWidget::placeCurrentRequested, this, [this](const QString &resultId) {
            const auto ids = partsListWidget_->checkedPartIds();
            if (ids.size() != 1) { appendLog("Check exactly one source part to place"); return; }
            QString error;
            if (!controller_->placeManualResult(resultId.toStdString(), ids.front().toStdString(), &error)) appendLog(error);
        });
    connect(ribbonToolbar_->action("assign-layer"),&QAction::triggered,this,&MainWindow::openAssignLayer);
    const auto differentiate=[this]{QString error;if(controller_->applyProcessDifferentiation(&error))appendLog("Process differentiation complete");else appendLog(error.isEmpty()?"Process differentiation unchanged":error);};
    connect(ribbonToolbar_->action("tool-process"),&QAction::triggered,this,differentiate);
    connect(ribbonToolbar_->action("apply-process-differentiation"),&QAction::triggered,this,differentiate);
    connect(ribbonToolbar_->action("manage-process-labels"),&QAction::triggered,this,[this]{ManageProcessLabelsDialog dialog(*controller_,this);dialog.exec();});
    connect(controller_,&DocumentController::layersChanged,this,[this]{
        refreshLayerBindings();
    });
    connect(controller_,&DocumentController::selectionChanged,this,&MainWindow::refreshLayerBindings);
    connect(partsListWidget_,&PartsListWidget::checkedPartsChanged,this,&MainWindow::refreshLayerBindings);
    connect(controller_,&DocumentController::documentChanged,this,&MainWindow::refreshLayerBindings);
    connect(controller_, &DocumentController::camPresentationChanged, this, [this] {
        if (!layerReviewCapture_) partsListWidget_->setDocument(controller_->doc());
        refreshLayerBindings();
    });
    connect(controller_,&DocumentController::generateStarted,this,&MainWindow::refreshLayerBindings);
    connect(layerPanel_,&LayerPanelWidget::layerSelected,this,[this](int index){controller_->setActiveViewLayer(index+1);refreshLayerBindings();});
    connect(partsListWidget_, &PartsListWidget::partActivated, this, [this](const QString &id) {
        controller_->activatePart(id.toStdString());
    });
    connect(partsListWidget_, &PartsListWidget::demandChanged, this, [this](const QString &id, int demand) {
        if (!controller_->setPartDemand(id.toStdString(), demand))
            partsListWidget_->setDocument(controller_->doc());
    });
    connect(controller_, &DocumentController::libraryChanged, this, [this] {
        if(displayedGeneration_!=controller_->layerProject().generation) {
            partsListWidget_->clearParts();nestingResults_->clearResults();
            displayedGeneration_=controller_->layerProject().generation;
        }
        partsListWidget_->setDocument(controller_->doc());
    });
    connect(controller_, &DocumentController::currentPartChanged, this, [this] {
        animController_->stop();
        playBtn_->setEnabled(false); stopBtn_->setEnabled(false); progressSlider_->setEnabled(false);
        ribbonToolbar_->exportAction()->setEnabled(false);
        paramsPanel_->setDocument(controller_->doc());
        ribbonToolbar_->setPartAvailable(controller_->doc().importedGeom.hasGeometry());
        if(controller_->layerProject().results.empty())nestingResults_->clearResults();
        refreshViewport();
        refreshLayerBindings();
        updateStatus();
    });
    connect(nestingResults_,&NestingResultsWidget::resultSelected,this,[this](int index){
        if(index>=0 && index<static_cast<int>(controller_->layerProject().results.size()))controller_->setLayerResultContext(controller_->layerProject().results[index].id);
    });
    connect(nestingResults_,&NestingResultsWidget::resultLockToggled,this,[this](const QString &id,bool locked){
        const auto generation=controller_->layerProject().generation;
        // Let Qt finish the checkbox event before an authoritative refresh.
        // A pending click must not target a replacement document with reused IDs.
        QTimer::singleShot(0,this,[this,id,locked,generation]{
            if(generation!=controller_->layerProject().generation)return;
            QString error;
            if(!controller_->setResultLocked(id.toStdString(),locked,&error)) {
                appendLog(error);nestingResults_->refreshLayerState(controller_->layerProject());
            }
        });
    });
    connect(partsListWidget_, &PartsListWidget::exportCurrentResultRequested,
            this,&MainWindow::openCurrentResultExport);
    connect(partsListWidget_, &PartsListWidget::sortCurrentResultRequested,
            this,&MainWindow::openResultSortMenu);
    layerPanel_->setCatalogue(controller_->layerProject().layers);
    connect(controller_, &DocumentController::generateStarted, this, [this]() {
        appendLog(QString::fromUtf8("⚙ Generating..."));
        generateAction_->setEnabled(false);
    });

    connect(controller_, &DocumentController::stageProgress, this,
            [this](int stageIndex, const QString &stageName) {
                appendLog(QString("  Stage %1/8: %2").arg(stageIndex + 1).arg(stageName));
            });

    connect(controller_, &DocumentController::generateComplete, this,
            [this](bool success, const QStringList &warnings) {
                generateAction_->setEnabled(true);
                onPipelineComplete(success, warnings);
            });

    connect(controller_, &DocumentController::importComplete, this, [this](bool ok, const QString &msg) {
        if (ok) {
            appendLog(QString::fromUtf8("✓ Imported: ") + msg);

            // Update panels from detected profile
            const auto &doc = controller_->doc();
            paramsPanel_->setDocument(doc);
            partsListWidget_->setDocument(doc);

            // Show tube in 3D viewer
            refreshViewport();
            viewer_->setTubeInfo(doc.profile); // Task 1.1: Tube info overlay

            ribbonToolbar_->setPartAvailable(true);
            viewer_->displayFeatureBoundaries(doc.features);
            refreshLayerBindings();
            updateStatus();

            // Import commits source data only; downstream operations are explicit.
        } else {
            appendLog(QString::fromUtf8("✗ Import failed: ") + msg);
            if(!findChild<ImportDialog*>())QMessageBox::warning(this, "Import Failed", msg);
        }
    });

    connect(controller_, &DocumentController::exportComplete, this, [this](bool ok, const QString &msg) {
        if (ok) {
            appendLog(QString::fromUtf8("✓ Exported: ") + msg);
        } else {
            appendLog(QString::fromUtf8("✗ Export failed: ") + msg);
            QMessageBox::warning(this, "Export Failed", msg);
        }
        updateStatus();
    });

    connect(controller_, &DocumentController::projectNotice, this, [this](const QString &msg) {
        if (!msg.isEmpty()) {
            logWidget_->appendLog(msg, LogWidget::Warning);
        }
    });

    connect(controller_, &DocumentController::dirtyStateChanged, this, [this](bool dirty) {
        setWindowTitle(formatProductWindowTitle(controller_->projectFilename(), dirty, uiLanguage_));
    });

    // Dirty tracking: ParamsPanel changes mark document dirty
    connect(paramsPanel_, &ParamsPanel::paramChanged, this, [this]() { controller_->markDirty(); });

    // Feature selection: Viewport click → Controller → Viewport highlight
    // Task 2.2: Multi-select support
    connect(controller_, &DocumentController::selectionChanged, this, [this]() {
        if(controller_->layerWorkspace().resultContext)return;
        const auto presentation = controller_->camPathPresentation();
        if (presentation.scene) {
            const auto selected = controller_->layerWorkspace().selected;
            viewer_->highlightContours(std::set<ContourRef>(selected.begin(), selected.end()));
            return;
        }
        auto ids = controller_->selectedFeatureIds();
        std::set<int> idSet(ids.begin(), ids.end());
        viewer_->highlightFeatures(idSet);
    });

    // Feature selection → ParamsPanel (hidden, for internal param tracking)
    // Task 2.2: Show params for first selected feature (legacy behavior)
    connect(controller_, &DocumentController::selectionChanged, this, [this]() {
        int firstId = controller_->selectedFeatureId();
        if (firstId >= 0) {
            paramsPanel_->showFeatureParams(firstId);
        } else {
            paramsPanel_->clearFeatureParams();
        }
    });

    // Viewport click → Controller
    // Task 2.2: Shift+click = toggle (multi-select), regular click = single select
    connect(viewer_, &TubeViewerWidget::featureClicked, this, [this](int featureId) {
        if(controller_->layerWorkspace().resultContext)return;
        if (QApplication::keyboardModifiers() & Qt::ShiftModifier) {
            controller_->toggleFeature(featureId); // Multi-select
        } else {
            controller_->selectFeature(featureId); // Single select
        }
    });
    connect(viewer_, &TubeViewerWidget::contourClicked, this, [this](const ContourRef& ref) {
        const auto workspace = controller_->layerWorkspace();
        if (workspace.busy || workspace.resultContext || ref.partId != workspace.partId) return;
        const auto part = std::find_if(controller_->layerProject().parts.begin(), controller_->layerProject().parts.end(),
            [&](const auto& p) { return p.id == ref.partId && p.epoch == ref.epoch; });
        if (part == controller_->layerProject().parts.end()) return;
        const auto& features = controller_->doc().features.features;
        const auto feature = std::find_if(features.begin(), features.end(),
            [&](const auto& f) { return f.enabled && std::to_string(f.id) == ref.localId; });
        if (feature == features.end()) return;
        if (QApplication::keyboardModifiers() & Qt::ShiftModifier) controller_->toggleFeature(feature->id);
        else controller_->selectFeature(feature->id);
    });
    connect(viewer_, &TubeViewerWidget::emptyClicked,this,[this]{
        if(manualMergeActive_)return;
        if(controller_->layerWorkspace().busy)return;
        if(controller_->layerWorkspace().resultContext) {resultContourSelection_.clear();configureResultPlayback();refreshViewTools();}
        else controller_->clearSelection();
    });
    // Click vào thân ống → chọn toàn bộ biên dạng, ghi đè selection hiện tại (TubeKit).
    connect(viewer_, &TubeViewerWidget::tubeClicked,this,[this]{if(!controller_->layerWorkspace().resultContext)controller_->selectAllFeatures();});
    connect(controller_, &DocumentController::systemConfigChanged, this, &MainWindow::syncSystemConfigPresentation);
    connect(controller_, &DocumentController::reportQuotationChanged, this, [this] {
        if (auto *rep = findChild<ReportsDialog *>("reportsDialog"); rep && rep->isVisible()) {
            rep->refreshFromController();
        }
        updateStatus();
    });
    connect(controller_, &DocumentController::reportTemplatesChanged, this, [this] {
        if (auto *rep = findChild<ReportsDialog *>("reportsDialog"); rep && rep->isVisible()) {
            rep->refreshFromController();
        }
        updateStatus();
    });
    setupManualMerge();
    syncSystemConfigPresentation();
}

void MainWindow::onExport() {
    openResultExport(QString::fromStdString(controller_->layerWorkspace().resultId));
}
void MainWindow::onLegacyExport() {
    if (controller_->isDirty()) {
        appendLog(QString::fromUtf8("⚠ Params changed since last Generate — re-generate recommended"));
    }

    QString path = QFileDialog::getSaveFileName(this, "Export G-code", "output.nc",
                                                "NC Files (*.nc);;G-code (*.gcode);;All Files (*)");
    if (path.isEmpty())
        return;

    controller_->exportGcode(path);
}

void MainWindow::updateStatus() {

    const auto &doc = controller_->doc();
    setWindowTitle(formatProductWindowTitle(controller_->projectFilename(), controller_->isDirty(), uiLanguage_));
    statusLabel_->setText(trHmi(uiLanguage_, "ready_cam"));
    if (qatUndoButton_) qatUndoButton_->setEnabled(controller_->canUndo() && !controller_->layerWorkspace().busy);
    if (qatRedoButton_) qatRedoButton_->setEnabled(controller_->canRedo() && !controller_->layerWorkspace().busy);
    if (qatSettingsButton_) qatSettingsButton_->setEnabled(!controller_->layerWorkspace().busy);
    if (!layerReviewCapture_ && ribbonToolbar_ && ribbonToolbar_->exportAction()) {
        const bool hasFreshUnmergedResult = std::any_of(
            doc.layerProject.results.begin(), doc.layerProject.results.end(),
            [](const auto &r) { return r.stale.empty() && r.mergeGroups.empty(); });
        ribbonToolbar_->exportAction()->setEnabled(
            !controller_->layerWorkspace().busy && (!doc.gcode.isEmpty() || hasFreshUnmergedResult));
    }
    const QString unitSuffix = QString::fromLatin1(systemUnitSuffix(doc.systemConfig.systemUnit));
    const QString langName = (uiLanguage_ == UiLanguage::Vietnamese)
        ? QStringLiteral("Tiếng Việt")
        : QStringLiteral("English");
    if (statusUnitsLabel_) {
        statusUnitsLabel_->setText(QStringLiteral("%1 | %2 | Offline preview").arg(langName, unitSuffix));
    }
    if (statusLangToggleBtn_) {
        statusLangToggleBtn_->setText(uiLanguage_ == UiLanguage::Vietnamese ? QStringLiteral("VI") : QStringLiteral("EN"));
    }
    if (statusUnitToggleBtn_) {
        statusUnitToggleBtn_->setText(unitSuffix);
    }
    if (uiLanguage_ == UiLanguage::Vietnamese) {
        projectState_->setText(controller_->isDirty() ? trHmi(uiLanguage_, "project_modified")
                               : !controller_->projectFilename().isEmpty() ? QStringLiteral("Đã lưu dự án")
                               : !doc.library.empty() ? QStringLiteral("Phiên hiện tại · chưa lưu file")
                               : trHmi(uiLanguage_, "no_project"));
    } else {
        projectState_->setText(controller_->isDirty()?"Project modified / unsaved":!controller_->projectFilename().isEmpty()?"Project saved":layerReviewCapture_?"Review fixture / clean":!doc.library.empty()?"Project clean · session only":doc.importedGeom.hasGeometry() ? "Legacy document · offline preview"
                                                              : "No project loaded");
    }
}

void MainWindow::openProjectLayers() {
    if(auto* old=findChild<QDialog*>("projectLayersDialog");old && old->isVisible()){old->raise();return;}
    auto* dialog=new ProjectLayersDialog(*controller_,this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
}

void MainWindow::openUserParaConfig() {
    if (controller_->layerWorkspace().busy) return;
    UserParaConfigDialog dlg(*controller_, this);
    dlg.exec();
}

void MainWindow::openCuttingHeadPara() {
    if (controller_->layerWorkspace().busy) return;
    CuttingHeadParaDialog dlg(controller_->systemConfig(), this);
    if (dlg.exec() == QDialog::Accepted) {
        QString err;
        if (!controller_->setSystemConfig(dlg.resultConfig(), &err)) {
            appendLog(err);
        }
    }
}

void MainWindow::openAboutTubekit() {
    AboutTubekitDialog dlg(this);
    dlg.exec();
}

void MainWindow::openQuotationConfig() {
    if (controller_->layerWorkspace().busy) return;
    QuotationConfigDialog dlg(*controller_, this);
    dlg.exec();
}

void MainWindow::syncSystemConfigPresentation() {
    if (!controller_) return;
    const auto &cfg = controller_->systemConfig();
    if (viewer_) {
        viewer_->setActiveCuttingHeadPreset(controller_->activeCuttingHeadPreset());
        viewer_->setSystemDisplayPrefs(cfg.circleExpression, cfg.systemUnit);
    }
    if (nestingResults_) {
        nestingResults_->setSystemUnitMode(cfg.systemUnit);
        const auto ws = controller_->layerWorkspace();
        nestingResults_->refreshLayerState(
            controller_->layerProject(),
            ws.resultContext ? QString::fromStdString(ws.resultId) : QString());
    }
    if (partsListWidget_ && !layerReviewCapture_) {
        partsListWidget_->setDocument(controller_->doc());
        partsListWidget_->setLayerContext(controller_->layerProject(), controller_->layerWorkspace(), bool(displayedCamScene_));
    }
    simTrajectoryKey_.clear();
    configureResultPlayback();
    updateStatus();
}
void MainWindow::openAssignLayer() {
    if(!controller_->canAssignLayers())return;
    try {auto* dialog=new AssignLayerDialog(*controller_,this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();}
    catch(const LayerError& error){appendLog(QString::fromStdString(error.what()));}
}
void MainWindow::refreshLayerBindings() {
    refreshCraftPickContext();
    if(manualMergeExportWarning_)manualMergeExportWarning_->hide();
    if(manualSortActive_ && manualSortToken_!=layerToken(controller_->layerProject(),controller_->layerWorkspace()))
        finishManualSort(false);
    refreshResultViewport();
    if (!controller_->layerWorkspace().resultContext) refreshViewport(true);
    layerPanel_->setCatalogue(controller_->layerProject().layers);
    const auto workspace=controller_->layerWorkspace();
    ribbonToolbar_->setEnabled(!workspace.busy);
    partsListWidget_->setEnabled(!workspace.busy);
    nestingResults_->setEnabled(!workspace.busy);
    for (const auto &id : {"tool-hole", "tool-weldseam", "tool-edit", "tool-clear",
                           "tool-start", "tool-lead", "tool-outer-inner", "tool-comp", "tool-inner",
                           "tool-micro", "tool-cutoff", "tool-overcut", "tool-reverse",
                           "tool-fly", "tool-move", "tool-bridge"})
        ribbonToolbar_->action(id)->setEnabled(controller_->canUseBasicCraft());
    if(placementStrip_)placementStrip_->setContext(controller_->layerProject(),workspace);
    ribbonToolbar_->action("review-export")->setEnabled(!workspace.busy && !controller_->layerProject().results.empty());
    ribbonToolbar_->action("nesting-report")->setEnabled(!workspace.busy);
    ribbonToolbar_->action("report-quotation")->setEnabled(!workspace.busy);
    ribbonToolbar_->action("tool-sort")->setEnabled(!workspace.busy && workspace.resultContext &&
        controller_->canUseResult(workspace.resultId,ResultAction::Sort));
    layerPanel_->setEnabled(!workspace.busy);
    partsListWidget_->setLayerContext(controller_->layerProject(),workspace, bool(displayedCamScene_));
    nestingResults_->refreshLayerState(controller_->layerProject(),workspace.resultContext?QString::fromStdString(workspace.resultId):QString());
    const auto &parts=controller_->layerProject().parts;
    const auto active=std::find_if(parts.begin(),parts.end(),[&](const auto &part){return part.id==workspace.partId;});
    if(!workspace.resultContext && !displayedCamScene_ && active!=parts.end() && (!controller_->hasToolpaths() || controller_->layerPreviewBlocked())) {
        std::map<int,QColor> colors;
        std::set<int> layer1FeatureIds;
        const auto& part=*active;
        const auto& layers=controller_->layerProject().layers;
        for(const auto& f:controller_->doc().features.features) {
            const auto ref=std::find_if(part.contours.begin(),part.contours.end(),[&](const auto& c){return c.localId==std::to_string(f.id);});
            if(ref==part.contours.end())continue;
            if(ref->layerId==layerId(1))layer1FeatureIds.insert(f.id);
            const auto layer=std::find_if(layers.begin(),layers.end(),[&](const auto& l){return l.id==ref->layerId;});
            if(layer!=layers.end())colors[f.id]=QColor(QString::fromStdString(layer->color));
        }
        viewer_->setSourceLayerColors(colors);
        const auto libIt = std::find_if(controller_->doc().library.begin(), controller_->doc().library.end(),
            [&](const auto &lp) { return lp.id == workspace.partId; });
        if (layers[1].intent == LayerIntent::Cut &&
            (libIt == controller_->doc().library.end() || !libIt->appliedProcessLabels.has_value())) {
            viewer_->applyHBeamRootLayer2VisualSplit(
                controller_->doc().profile, controller_->doc().features, colors,
                controller_->doc().processLabels, layer1FeatureIds,
                QColor(QString::fromStdString(layers[1].color)));
        }
    }
    if (!workspace.resultContext && displayedCamScene_)
        viewer_->highlightContours(std::set<ContourRef>(workspace.selected.begin(), workspace.selected.end()));
    ribbonToolbar_->action("assign-layer")->setEnabled(controller_->canAssignLayers());
    ribbonToolbar_->action("apply-process-differentiation")->setEnabled(controller_->canDifferentiateProcess());
    ribbonToolbar_->action("manage-process-labels")->setEnabled(!workspace.busy);
    ribbonToolbar_->action("tool-process")->setEnabled(!workspace.busy);
    ribbonToolbar_->action("tool-nest")->setEnabled(!workspace.busy && !controller_->layerProject().parts.empty());
    if(!workspace.resultContext && !displayedCamScene_ && controller_->layerPreviewBlocked() && !controller_->layerProject().parts.empty()) {
        animController_->stop();playBtn_->setEnabled(false);stopBtn_->setEnabled(false);progressSlider_->setEnabled(false);
        viewer_->findChild<QLabel*>("playbackScope")->setText("Preview unavailable");
    } else if (controller_->layerProject().parts.empty()) {
        viewer_->findChild<QLabel*>("playbackScope")->setText("No preview");
    }
    configureResultPlayback();
    refreshViewTools();
    updateStatus();
    updateManualMerge();
}

void MainWindow::stopResultPlayback(bool resetPosition) {
    resultPlaybackTimer_.stop();
    viewer_->setSimulationPlaying(false);
    lastSimStatusPct_ = -1;
    if (resetPosition) {
        resultPlaybackIndex_ = 0;
        simExactPct_ = 0.0;
        simSliderSyncAccumSec_ = 0.0;
        progressSlider_->setValue(0);
        animStatus_->setText("Idle · 0%");
        viewer_->clearDynamicSimulationPose();
    }
    controller_->setPlaybackBusy(false);
    playBtn_->setText(QString::fromUtf8("▶ Simulate"));
}

void MainWindow::configureResultPlayback() {
    const auto workspace = controller_->layerWorkspace();
    auto *scope=viewer_->findChild<QLabel*>("playbackScope");
    auto *speed=viewer_->findChild<QComboBox*>("reviewSpeed");
    const auto updateReorder=[this](bool enabled) {
        const bool isSimulating = resultPlaybackTimer_.isActive();
        const bool allow = isSimulating ||
            (partSimMode_ && !controller_->layerWorkspace().resultContext && !controller_->layerWorkspace().busy) ||
            (enabled && !controller_->layerWorkspace().busy && resultContourSelection_.size() == 1);
        for(const auto *name:{"reviewMoveFirst","reviewMoveEarlier","reviewMoveLater","reviewMoveLast"})
            if(auto *button=animToolbar_->findChild<QPushButton*>(name))button->setEnabled(allow);
    };
    const QString currentOwner = workspace.resultContext
        ? (QStringLiteral("R:") + QString::fromStdString(workspace.resultId))
        : (QStringLiteral("P:") + QString::fromStdString(workspace.partId));
    if(resultPlaybackGeneration_!=controller_->layerProject().generation ||
       currentOwner!=resultPlaybackResultId_) {
        const bool wasPlaying=resultPlaybackTimer_.isActive();
        resultPlaybackTimer_.stop();
        viewer_->setSimulationPlaying(false);
        viewer_->clearDynamicSimulationPose();
        resultPlaybackMode_=false;partSimMode_=false;
        resultPlaybackOrder_.clear();resultPlaybackAllOrder_.clear();
        resultContourSelection_.clear();resultPlaybackIndex_=0;simExactPct_=0.0;simSliderSyncAccumSec_=0.0;lastSimStatusPct_=-1;
        simTrajectoryKey_.clear();activeSimTrajectory_={};
        resultPlaybackResultId_=currentOwner;
        resultPlaybackGeneration_=controller_->layerProject().generation;
        progressSlider_->setRange(0,100);progressSlider_->setValue(0);animStatus_->setText("Idle · 0%");
        if(wasPlaying)controller_->setPlaybackBusy(false);
    }
    if(manualSortActive_) {
        playBtn_->setEnabled(false);stopBtn_->setEnabled(false);progressSlider_->setEnabled(false);speed->setEnabled(false);
        scope->setText("Manual order");updateReorder(false);return;
    }
    if(workspace.busy) {
        const bool reviewing=resultPlaybackTimer_.isActive();
        playBtn_->setEnabled(reviewing);stopBtn_->setEnabled(reviewing);progressSlider_->setEnabled(reviewing);speed->setEnabled(reviewing);
        updateReorder(false);return;
    }
    if(!workspace.resultContext) {
        resultPlaybackMode_=false;
        const auto activeCamScene = displayedCamScene_
            ? displayedCamScene_
            : controller_->camPathPresentation().scene;
        partSimMode_=bool(activeCamScene);
        const bool available=partSimMode_||(controller_->hasToolpaths()&&!controller_->layerPreviewBlocked());
        playBtn_->setEnabled(available);stopBtn_->setEnabled(available);progressSlider_->setEnabled(available);speed->setEnabled(available);
        if (activeCamScene) {
            std::set<ContourRef> contours;
            for (const auto& segment : activeCamScene->segments)
                if (!segment.rawReference) contours.insert(segment.contour);
            scope->setText(workspace.selected.empty()
                ? QString("Part · %1 contours").arg(contours.size())
                : QString("Selected %1 / %2 · Part").arg(workspace.selected.size()).arg(contours.size()));
            scope->setToolTip("4-axis XYZA BC.BM03E.1002 dynamic cutting simulation ready");
            progressSlider_->setRange(0, 100);
            QString selKey;
            for (const auto &r : workspace.selected) selKey += QString::fromStdString(r.localId) + ",";
            const QString key = QString("P:%1:%2:%3:%4")
                .arg(QString::fromStdString(workspace.partId))
                .arg(controller_->layerProject().contentRevision)
                .arg(reinterpret_cast<quintptr>(activeCamScene.get()))
                .arg(selKey);
            if (key != simTrajectoryKey_) {
                simTrajectoryKey_ = key;
                activeSimTrajectory_ = buildPartSimTrajectory(*controller_, workspace.selected);
                simExactPct_ = 0.0;
                progressSlider_->setValue(0);
                viewer_->clearDynamicSimulationPose();
                animStatus_->setText("Idle · 0%");
            }
        } else {
            simTrajectoryKey_.clear();
            activeSimTrajectory_ = {};
            viewer_->clearDynamicSimulationPose();
            scope->setText(available?"Toolpath preview":controller_->layerProject().parts.empty()?"No preview":"Preview unavailable");
            scope->setToolTip(QString());
        }
        updateReorder(false);return;
    }
    partSimMode_=false;
    std::vector<std::string> order; QString error;
    if(!controller_->prepareResultPlayback(workspace.resultId,&order,&error)||order.empty()) {
        resultPlaybackMode_=false;resultPlaybackOrder_.clear();resultPlaybackAllOrder_.clear();resultContourSelection_.clear();
        simTrajectoryKey_.clear();activeSimTrajectory_={};viewer_->clearDynamicSimulationPose();
        playBtn_->setEnabled(false);stopBtn_->setEnabled(false);progressSlider_->setEnabled(false);speed->setEnabled(false);
        scope->setText("Review unavailable");scope->setToolTip(error);animStatus_->setText("Idle · 0%");
        progressSlider_->setRange(0,100);progressSlider_->setValue(0);updateReorder(false);return;
    }
    for(auto it=resultContourSelection_.begin();it!=resultContourSelection_.end();)
        if(std::find(order.begin(),order.end(),*it)==order.end())it=resultContourSelection_.erase(it);else ++it;
    std::vector<std::string> subset;
    for(const auto &id:order)if(resultContourSelection_.empty()||resultContourSelection_.contains(id))subset.push_back(id);
    const bool changed=!resultPlaybackMode_ || order!=resultPlaybackAllOrder_ || subset!=resultPlaybackOrder_;
    resultPlaybackMode_=true;resultPlaybackAllOrder_=std::move(order);resultPlaybackOrder_=std::move(subset);
    playBtn_->setEnabled(true); stopBtn_->setEnabled(true); progressSlider_->setEnabled(true);
    speed->setEnabled(true);scope->setToolTip("4-axis XYZA BC.BM03E.1002 dynamic cutting simulation ready");
    scope->setText(resultContourSelection_.empty()?QString("All %1 · ordinal").arg(resultPlaybackOrder_.size()):
        QString("Selected %1 / %2 · ordinal").arg(resultPlaybackOrder_.size()).arg(resultPlaybackAllOrder_.size()));
    progressSlider_->setRange(0,100);
    QString rKey = QString("R:%1:%2:").arg(QString::fromStdString(workspace.resultId)).arg(controller_->layerProject().contentRevision);
    for (const auto &k : resultPlaybackOrder_) rKey += QString::fromStdString(k) + ",";
    if (changed || rKey != simTrajectoryKey_) {
        simTrajectoryKey_ = rKey;
        activeSimTrajectory_ = buildResultSimTrajectory(*controller_, workspace.resultId, resultContourSelection_);
    }
    if(changed){resultPlaybackIndex_=0;simExactPct_=0.0;progressSlider_->setValue(0);viewer_->clearDynamicSimulationPose();animStatus_->setText("Idle · 0%");}
    updateReorder(true);
    updateResultReviewMarker();
}

void MainWindow::updateResultReviewMarker(bool redraw) {
    if(!resultPlaybackMode_||resultPlaybackOrder_.empty())return;
    const auto index=qBound(0,resultPlaybackIndex_,static_cast<int>(resultPlaybackOrder_.size())-1);
    viewer_->showResultContourState(resultPlaybackAllOrder_,resultContourSelection_,
        progressSlider_->value()>0||resultPlaybackTimer_.isActive()?QString::fromStdString(resultPlaybackOrder_[index]):QString(),false,redraw);
}

void MainWindow::updateDynamicSimFrame(double exactPct) {
    if (!activeSimTrajectory_.valid) return;
    const SimPose4Axis pose = evaluateSimPose(activeSimTrajectory_, exactPct, /*includeCompletedTrails=*/false);
    if (!pose.valid) return;
    viewer_->applyDynamicSimulationPose(
        activeSimTrajectory_,
        pose,
        QString::fromStdString(activeSimTrajectory_.headModel));
    if (pose.headCollision) {
        animStatus_->setText(QStringLiteral("⚠ Collision · %1%").arg(static_cast<int>(std::round(exactPct))));
        if (!lastLoggedSimCollision_) {
            lastLoggedSimCollision_ = true;
            appendLog(QStringLiteral("⚠ Dynamic 4-axis head collision (%1): %2")
                          .arg(QString::fromStdString(activeSimTrajectory_.headModel),
                               QString::fromStdString(pose.collisionDetail)));
        }
    } else {
        lastLoggedSimCollision_ = false;
    }
}

void MainWindow::triggerWorkspaceSimulation() {
    const auto ws = controller_->layerWorkspace();
    if (!ws.resultContext && !ws.partId.empty() && !displayedCamScene_ && !controller_->layerPreviewBlocked()) {
        controller_->compileCamPaths(ws.partId);
        refreshViewport(true);
        refreshLayerBindings();
    }
    if (playBtn_ && playBtn_->isEnabled()) {
        playBtn_->click();
    }
}

void MainWindow::pickResultContour(const QString &resultId,const QString &contourId) {
    if(manualMergeActive_)return;
    const auto w=controller_->layerWorkspace();
    if(!w.resultContext||w.resultId!=resultId.toStdString())return;
    const auto id=contourId.toStdString();
    if(manualSortActive_) {
        if(resultId!=manualSortResultId_ || manualSortToken_!=layerToken(controller_->layerProject(),w)) {finishManualSort(false);return;}
        if(std::find(manualSortOriginal_.begin(),manualSortOriginal_.end(),id)==manualSortOriginal_.end() ||
           std::find(manualSortPicks_.begin(),manualSortPicks_.end(),id)!=manualSortPicks_.end())return;
        manualSortPicks_.push_back(id);QStringList ordinals;
        for(const auto &pick:manualSortPicks_)ordinals<<QString::number(std::distance(manualSortOriginal_.begin(),std::find(manualSortOriginal_.begin(),manualSortOriginal_.end(),pick))+1);
        manualSortStatus_->setText("Manual sort: click contours in order · "+ordinals.mid(0,10).join(" → ")+(ordinals.size()>10?" …":""));
        manualSortStatus_->setToolTip(ordinals.join(" → "));
        viewer_->showResultContourState(manualSortPicks_,{},QString(),true);return;
    }
    if(w.busy||!controller_->canUseResult(w.resultId,ResultAction::Playback))return;
    std::vector<std::string> all;if(!controller_->prepareResultPlayback(w.resultId,&all)||std::find(all.begin(),all.end(),id)==all.end())return;
    if(!resultContourSelection_.erase(id))resultContourSelection_.insert(id);
    configureResultPlayback();
    refreshViewTools();
}

void MainWindow::beginManualSort(const QString &resultId) {
    if(controller_->layerWorkspace().busy || !controller_->canUseResult(resultId.toStdString(),ResultAction::Sort))return;
    std::vector<std::string> order;if(!controller_->prepareResultPlayback(resultId.toStdString(),&order))return;
    const auto w=controller_->layerWorkspace();if(!w.resultContext||w.resultId!=resultId.toStdString())return;
    manualSortToken_=layerToken(controller_->layerProject(),w);manualSortOriginal_=std::move(order);manualSortPicks_.clear();
    manualSortResultId_=resultId;manualSortActive_=true;
    manualSortStatus_->setText("Manual sort: click contours in order");manualSortStatus_->setToolTip({});
    manualSortBar_->setGeometry(100,viewer_->height()-157,qMax(1,viewer_->width()-120),49);manualSortBar_->show();manualSortBar_->raise();
    viewer_->showResultContourState({}, {},QString(),true);controller_->setPlaybackBusy(true);
}

void MainWindow::finishManualSort(bool commit) {
    if(!manualSortActive_)return;
    const bool valid=manualSortToken_==layerToken(controller_->layerProject(),controller_->layerWorkspace());
    auto order=manualSortPicks_;
    for(const auto &id:manualSortOriginal_)if(std::find(order.begin(),order.end(),id)==order.end())order.push_back(id);
    const auto resultId=manualSortResultId_;manualSortActive_=false;manualSortBar_->hide();
    manualSortPicks_.clear();manualSortOriginal_.clear();manualSortResultId_.clear();
    viewer_->showResultContourState(resultPlaybackAllOrder_,resultContourSelection_,QString(),false);
    controller_->setPlaybackBusy(false);
    QString error;
    if(commit&&valid) {if(!controller_->sortResult(resultId.toStdString(),order,&error))appendLog(error);}
    else if(commit)appendLog("Context changed - manual order discarded");
    configureResultPlayback();
}

void MainWindow::openReports(bool quotation) {
    if(controller_->layerWorkspace().busy)return;
    if(auto *existing=findChild<ReportsDialog*>("reportsDialog");existing && existing->isVisible()) {
        existing->raise();
        if(quotation)openQuotationConfig();
        return;
    }
    auto *dialog=new ReportsDialog(*controller_,this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    connect(dialog,&QDialog::finished,this,[this]{
        if(auto *opener=findChild<QToolButton*>("tool-file")) {activateWindow();opener->setFocus(Qt::OtherFocusReason);}
    });
    dialog->open();
    if(quotation)openQuotationConfig();
}
void MainWindow::openResultExport(const QString &currentId) {
    if(controller_->layerWorkspace().busy)return;
    if(auto *old=findChild<QDialog*>("resultExportDialog");old && old->isVisible()){old->raise();return;}
    auto *dialog=new ResultExportDialog(*controller_,currentId,nestingResults_->checkedResultIds(),this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
}
void MainWindow::openResultSortMenu(const QString &resultId) {
    if(controller_->layerWorkspace().busy || !controller_->canUseResult(resultId.toStdString(),ResultAction::Sort))return;
    auto *menu=new QMenu(this);menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setObjectName("resultSortMenu");menu->setToolTipsVisible(true);
    menu->setWindowTitle("Sort");menu->setFixedSize(250,159);
    menu->setStyleSheet("QMenu {background:#efefef;border:1px solid #9aadb9;padding:0;}"
        "QMenu::item {height:39px;padding:0 16px;color:#222;}"
        "QMenu::item:selected {background:#dde8f2;} QMenu::item:disabled {color:#999;}");
    auto *header=new QWidget(menu);header->setFixedSize(248,31);
    auto *heading=new QLabel("Sort",header);heading->setGeometry(9,0,190,31);
    heading->setStyleSheet("color:#234b80;");
    auto *rule=new QFrame(header);rule->setGeometry(0,30,248,1);rule->setStyleSheet("background:#ccc;");
    auto *close=new QPushButton(QStringLiteral("×"),header);close->setObjectName("resultSortMenuClose");
    close->setAccessibleName("Close");close->setGeometry(210,0,37,30);
    close->setStyleSheet("border:0;background:transparent;color:#555;");
    connect(close,&QPushButton::clicked,menu,&QMenu::close);
    auto *headerAction=new QWidgetAction(menu);headerAction->setDefaultWidget(header);menu->addAction(headerAction);
    auto *shade=new QWidget(this);shade->setObjectName("workspaceMenuShade");
    shade->setGeometry(rect());shade->setStyleSheet("background:rgba(0,0,0,20);");shade->show();shade->raise();
    connect(menu,&QMenu::aboutToHide,shade,&QWidget::hide);
    connect(menu,&QObject::destroyed,shade,&QObject::deleteLater);
    for(const auto &name:{"Sort along Y axis","Sort by face...","Manual sort"}) {
        auto *action=menu->addAction(name);
        const bool manual = QString::fromUtf8(name) == QStringLiteral("Manual sort");
        const bool face=QString::fromUtf8(name)==QStringLiteral("Sort by face...");
        action->setEnabled(true);
        if (manual) {
            connect(action, &QAction::triggered, this, [this, resultId] {
                beginManualSort(resultId);
            });
        } else if(face)connect(action,&QAction::triggered,this,[this,resultId]{openFaceSort(resultId);});
        else connect(action,&QAction::triggered,this,[this,resultId]{
            QString error;
            if(!controller_->sortResultAlongY(resultId.toStdString(),&error)) { appendLog(error); return; }
            appendLog("Sort along Y Axis");configureResultPlayback();refreshViewTools();
        });
    }
    menu->popup(mapToGlobal(QPoint((width()-menu->width())/2,(height()-menu->height())/2)));
}

void MainWindow::openFaceSort(const QString &resultId) {
    const auto workspace=controller_->layerWorkspace();
    if(workspace.busy||!workspace.resultContext||workspace.resultId!=resultId.toStdString()||
       !controller_->canUseResult(workspace.resultId,ResultAction::Sort))return;
    const auto token=layerToken(controller_->layerProject(),workspace);
    auto *dialog=new QDialog(this,Qt::Dialog|Qt::FramelessWindowHint);
    dialog->setObjectName("faceSortDialog");dialog->setWindowTitle("Sort by face");
    dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setWindowModality(Qt::WindowModal);dialog->setFixedSize(430,240);
    dialog->setStyleSheet("QDialog {background:#efefef;border:1px solid #9aadb9;} QLabel {color:#173d65;} QLineEdit {background:white;border:1px solid #aaa;padding:4px;} QPushButton {background:#fafafa;color:#163b65;border:1px solid #aaa;padding:4px;}");
    auto label=[dialog](const QString &text,QRect rect){auto *item=new QLabel(text,dialog);item->setGeometry(rect);return item;};
    label("Sort by face",{10,0,360,31});
    auto *close=new QPushButton(QStringLiteral("×"),dialog);close->setGeometry(390,1,38,29);close->setAutoDefault(false);
    close->setStyleSheet("border:0;background:transparent;color:#555;");connect(close,&QPushButton::clicked,dialog,&QDialog::reject);
    label("Sort by face",{10,38,400,20})->setStyleSheet("font-weight:bold;color:#222;");
    label("Group contours by face within each segment",{10,61,400,21});
    label("Segment length",{15,112,250,30});label("mm",{396,112,30,30});
    auto *length=new QDoubleSpinBox(dialog);length->setObjectName("faceSegmentLength");length->setRange(0,1e9);length->setDecimals(3);length->setValue(100);length->setGeometry(295,116,94,24);
    if(auto *edit=length->findChild<QLineEdit*>())edit->setObjectName("faceSegmentLength");
    label("S-form face optimization uses the active result producer.",{15,155,400,20})->setStyleSheet("color:#777;");
    auto *error=label("",{15,178,400,37});error->setObjectName("faceError");error->setWordWrap(true);error->hide();
    error->setStyleSheet("background:#ffebe3;color:#a43f21;border-left:3px solid #cf653b;padding:6px;");
    auto *footer=new QWidget(dialog);footer->setGeometry(1,192,428,47);footer->setStyleSheet("border-top:1px solid #aaa;");
    auto *staged=new QLabel("Staged until confirmed",footer);staged->setGeometry(14,10,220,27);staged->setStyleSheet("color:#777;border:0;");
    auto *confirm=new QPushButton("Confirm",footer);confirm->setObjectName("faceConfirm");confirm->setGeometry(273,10,65,28);confirm->setDefault(true);
    auto *cancel=new QPushButton("Cancel",footer);cancel->setObjectName("faceCancel");cancel->setGeometry(348,10,65,28);cancel->setAutoDefault(false);
    connect(cancel,&QPushButton::clicked,dialog,&QDialog::reject);
    auto *shade=new QWidget(this);shade->setGeometry(rect());shade->setStyleSheet("background:rgba(20,35,49,20);");shade->show();shade->raise();
    connect(dialog,&QDialog::finished,shade,&QWidget::hide);connect(dialog,&QObject::destroyed,shade,&QObject::deleteLater);
    connect(confirm,&QPushButton::clicked,dialog,[this,dialog,length,error,footer,token,resultId]{
        bool ok=false;const auto text=length->findChild<QLineEdit*>()->text();const auto number=text.toDouble(&ok);
        error->setText(!ok||!std::isfinite(number)||number<=0?"Segment length must be a positive finite number.":
            token!=layerToken(controller_->layerProject(),controller_->layerWorkspace())?"Context changed - reopen this dialog":
            controller_->layerWorkspace().busy?"Workspace is busy - wait until stopped":
            QString());
        if(error->text().isEmpty()) {
            QString sortError;
            if(controller_->sortResultByFace(resultId.toStdString(),number,&sortError)) { dialog->accept();configureResultPlayback();refreshViewTools();return; }
            error->setText(sortError);
        }
        dialog->setFixedHeight(282);footer->move(1,234);error->show();
        dialog->move(mapToGlobal(QPoint((width()-dialog->width())/2,(height()-dialog->height())/2)));
    });
    dialog->move(mapToGlobal(QPoint((width()-430)/2,(height()-240)/2)));dialog->open();
}

void MainWindow::refreshWave2BDiagnostic() {
    if(partsListWidget_)partsListWidget_->setDocument(controller_->doc());
    refreshLayerBindings();
    if(auto *scene=createLayerReviewScene(*controller_,viewer_))scene->raise();
    if(placementStrip_)placementStrip_->raise();
    if(animToolbar_)animToolbar_->raise();
    configureResultPlayback();refreshViewTools();updateStatus();updateManualMerge();
}
void MainWindow::openWave2BResultSort(const QString &resultId) { openResultSortMenu(resultId); }
void MainWindow::openWave2BFaceSort(const QString &resultId) { openFaceSort(resultId); }

void MainWindow::appendLog(const QString &msg) { logWidget_->appendLog(msg); }

bool MainWindow::eventFilter(QObject *watched, QEvent *event) {
    if(filterManualMergeEvent(watched,event))return true;
    if (watched == viewer_ && event->type() == QEvent::Resize && animToolbar_) {
        if(placementStrip_)placementStrip_->setGeometry(18,viewer_->height()-87,qMax(1,viewer_->width()-36),29);
        if(manualSortBar_)manualSortBar_->setGeometry(100,viewer_->height()-157,qMax(1,viewer_->width()-120),49);
        animToolbar_->setGeometry(10, viewer_->height() - 50, qMax(200, viewer_->width() - 20), 43);
        animToolbar_->raise();
        if(manualSortActive_)manualSortBar_->raise();
        if(auto* scene=viewer_->findChild<QWidget*>("layerReviewScene"))scene->setGeometry(viewer_->rect());
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::prepareReviewCapture(const QString &state) {
    if (qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty() || state == "empty")
        return;
    if(state.startsWith("reports-")) {
        // Opt-in, closed diagnostic only. Ordinary report/workspace captures use
        // real Circle, manual-stock and length-Nest commands. Exact partial
        // repeats/weighted examples are detached model fixtures, not producers.
        QString error;
        auto check=[&](bool ok){if(!ok)qCritical("Reports fixture: %s",qPrintable(error));return ok;};
        const bool diagnostic=state=="reports-repeats"||state=="reports-weighted";
        if(state!="reports-empty") {
            if(!check(controller_->createCircle(100,100,2,&error)))return;
            const auto a=controller_->layerWorkspace().partId;
            if(diagnostic) {
                std::string weightedSource;
                // Add every source before creating results: appending a source
                // correctly invalidates existing results in the real product.
                if(state=="reports-weighted") {
                    if(!check(controller_->createCircle(100,1000,2,&error)))return;
                    weightedSource=controller_->layerWorkspace().partId;
                }
                if(!check(controller_->setPartDemand(a,7)) || !check(controller_->createManualStock(a,6000,2,0,&error)))return;
                const auto first=controller_->layerProject().results.back().id;
                if(!check(controller_->placeManualResult(first,a,&error))||!check(controller_->placeManualResult(first,a,&error)))return;
                if(state=="reports-weighted") {
                    if(!check(controller_->createManualStock(weightedSource,2000,2,0,&error)))return;
                    if(!check(controller_->placeManualResult(controller_->layerProject().results.back().id,weightedSource,&error)))return;
                }
            } else {
                if(!check(controller_->createCircle(100,200,2,&error)))return;
                const auto b=controller_->layerWorkspace().partId;
                if(state=="reports-shared") {
                    if(!check(controller_->autoNest(NestScope::All,{},6000,2,0,&error)))return;
                } else {
                    if(!check(controller_->createCircle(80,200,2,&error)))return;
                    if(!check(controller_->setPartDemand(a,3))||!check(controller_->setPartDemand(b,2))||
                       !check(controller_->createManualStock(a,6000,2,0,&error)))return;
                    const auto first=controller_->layerProject().results.back().id;
                    if(!check(controller_->placeManualResult(first,a,&error))||!check(controller_->placeManualResult(first,b,&error))||
                       !check(controller_->placeManualResult(first,a,&error))||!check(controller_->setResultLocked(first,true,&error))||
                       !check(controller_->autoNest(NestScope::All,{},6000,2,0,&error)))return;
                }
                controller_->setLayerResultContext(controller_->layerProject().results.back().id);
                if(state=="reports-stale")controller_->setPartDemand(a,4);
                if(state=="reports-no-current")controller_->activatePart(a);
            }
            partsListWidget_->setDocument(controller_->doc());refreshLayerBindings();
            if(state=="reports-checked")nestingResults_->findChild<QTableWidget*>("nestingTable")->item(0,0)->setCheckState(Qt::Checked);
        }
        if(state=="reports-workspace")return;
        if(state=="reports-file-menu"||state=="reports-busy") {
            if(state=="reports-busy")controller_->setPlaybackBusy(true);
            auto *file=ribbonToolbar_->action("tool-file");
            file->menu()->popup(findChild<QToolButton*>("tool-file")->mapToGlobal(QPoint(0,85)));return;
        }
        if(diagnostic) {
            auto project=controller_->layerProject();project.results.front().stock->repeats=3;
            const auto sourceSnapshot=controller_->reportSnapshot();std::vector<ReportSource> sources;
            for(const auto &part:sourceSnapshot.parts)sources.push_back(part.source);
            auto *dialog=new ReportsDialog(buildReportSnapshot(sources,project),this);
            dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->setProperty("diagnosticContext","Detached repeats/weighted model fixture; no producer claim");dialog->open();
        } else {
            auto *dialog=new ReportsDialog(controller_->reportSnapshot(),this);
            dialog->setAttribute(Qt::WA_DeleteOnClose);
            dialog->open();
            if(state=="reports-quotation")dialog->showScopeNotice("Quotation config");
        }
        auto *dialog=findChild<ReportsDialog*>("reportsDialog");if(!dialog)return;
        if(state.contains("detailed")||state=="reports-summary-right")dialog->findChild<QPushButton*>("reportDetailed")->click();
        if(state=="reports-output")dialog->showScopeNotice("Export pdf file");
        // open() establishes the fixed canvas/ranges synchronously. A delayed
        // scroll can run after the already-due diagnostic capture on slow OCCT
        // startup, incorrectly producing a top-of-paper Summary image.
        if(state=="reports-totals"||state=="reports-repeats"||state=="reports-weighted"||state=="reports-shared")dialog->scrollToSection("totals");
        else if(state=="reports-detailed-summary"||state=="reports-summary-right")dialog->scrollToSection("summary",state.endsWith("right"));
        else if(state.contains("list"))dialog->scrollToSection("list",state.endsWith("right"));
        else if(state=="reports-simple-right")dialog->scrollToSection("top",true);
        return;
    }
    if(state.startsWith("workflow-")) {
        // F-C uses real Circle/stock commands. The optional schematic is only
        // a presentation renderer; no result or geometry is injected here.
        QString error;
        if(!controller_->createCircle(100,100,2,&error)) {qCritical("Workflow source: %s",qPrintable(error));return;}
        const auto source=controller_->layerWorkspace().partId;
        if(!controller_->setPartDemand(source,3)||!controller_->createManualStock(source,6000,2,0,&error))return;
        const auto first=controller_->layerProject().results.back().id;
        if(!controller_->placeManualResult(first,source,&error)||!controller_->setResultLocked(first,true,&error)||
           !controller_->autoNest(NestScope::All,{},6000,2,0,&error)) {qCritical("Workflow results: %s",qPrintable(error));return;}
        const auto current=QString::fromStdString(controller_->layerProject().results.back().id);
        partsListWidget_->setDocument(controller_->doc());
        controller_->setLayerResultContext(current.toStdString());refreshLayerBindings();
        if(auto *scene=createLayerReviewScene(*controller_,viewer_))scene->raise();
        placementStrip_->raise();animToolbar_->raise();
        if(state=="workflow-result")return;
        if(state.startsWith("workflow-manual")) {
            beginManualSort(current);
            if(state!="workflow-manual-empty")pickResultContour(current,QString::fromStdString(manualSortOriginal_.back()));
            if(state=="workflow-manual-cancel")finishManualSort(false);return;
        }
        if(state=="workflow-sort-menu") {openResultSortMenu(current);return;}
        if(state.startsWith("workflow-face")) {
            openFaceSort(current);
            auto *dialog=findChild<QDialog*>("faceSortDialog");
            if(dialog&&state!="workflow-face") {
                if(state=="workflow-face-invalid")dialog->findChild<QLineEdit*>("faceSegmentLength")->setText("0");
                dialog->findChild<QPushButton*>("faceConfirm")->click();
            }return;
        }
        if(state.startsWith("workflow-review")) {
            if(state=="workflow-review-selected")pickResultContour(current,QString::fromStdString(resultPlaybackAllOrder_.back()));
            progressSlider_->setValue(state=="workflow-review-complete"?100:35);
            if(state=="workflow-review-playing") {
                playBtn_->click();resultPlaybackTimer_.stop(); // freeze presentation at35%, never a desktop timing receipt
            }return;
        }
        if(state=="workflow-stale"||state=="workflow-export-stale")controller_->setPartDemand(source,4);
        if(state=="workflow-stale")return;
        if(state.startsWith("workflow-export")) {
            if(state=="workflow-export-selected")nestingResults_->findChild<QTableWidget*>("nestingTable")->item(0,0)->setCheckState(Qt::Checked);
            if(state=="workflow-export-empty") {controller_->newProject(true);}
            // Exercise the dialog's empty guard directly in this capture-only
            // state; the normal command remains disabled without any results.
            if(state=="workflow-export-empty") {auto *dialog=new ResultExportDialog(*controller_,{}, {},this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();}
            else openResultExport(current);
            auto *dialog=findChild<QDialog*>("resultExportDialog");if(!dialog)return;
            auto *scope=dialog->findChild<QComboBox*>("exportScope");
            if(state=="workflow-export-selected"||state=="workflow-export-unchecked")scope->setCurrentIndex(1);
            if(state=="workflow-export-all"||state=="workflow-export-preview"||state=="workflow-export-empty")scope->setCurrentIndex(2);
            if(state=="workflow-export-invalid")dialog->findChild<QLineEdit*>("exportFilename")->setText("bad.epf");
            if(state=="workflow-export-preview"||state=="workflow-export-invalid"||state=="workflow-export-stale"||state=="workflow-export-empty"||state=="workflow-export-unchecked")
                dialog->findChild<QPushButton*>("exportBuildPreview")->click();
            return;
        }
        if(state=="workflow-new") {controller_->newProject(true);return;}
        if(state=="workflow-open-retained") {
            // Capture-only staged disk dialog; no file read or dirty discard is
            // committed unless Open succeeds. The old retained-copy fixture is
            // separate from editable disk persistence.
            sessionFlow_->requestOpen(this);
            if(auto *dialog=sessionFlow_->activeDialog())
                if(auto *discard=dialog->findChild<QPushButton*>("dirtyDiscard"))discard->click();
            if(auto *dialog=sessionFlow_->activeDialog())
                if(auto *path=dialog->findChild<QLineEdit*>("snapshotFilename"))path->setText("tube-job.ltcp");
            return;
        }
        if(state.startsWith("workflow-dirty")) {
            sessionFlow_->requestNew(this);
            if(state=="workflow-dirty-save")sessionFlow_->activeDialog()->findChild<QPushButton*>("dirtySave")->click();return;
        }
        sessionFlow_->requestSave(this);
        if(state=="workflow-save-invalid") {
            sessionFlow_->activeDialog()->findChild<QLineEdit*>("snapshotFilename")->setText("bad.epf");
            sessionFlow_->activeDialog()->findChild<QPushButton*>("snapshotConfirm")->click();
        }return;
    }
    if(state.startsWith("craft-")) {
        // Diagnostic geometry is produced through the real controller. It is
        // deliberately different from B03's schematic library, not parity proof.
        QString error;
        if(!controller_->createCircle(50,200,2,&error)) {qCritical("Craft source: %s",qPrintable(error));return;}
        controller_->selectFeature(controller_->doc().features.features.front().id);
        partsListWidget_->setDocument(controller_->doc());refreshLayerBindings();
        if(state=="craft-start-menu"||state=="craft-start-tool"||state=="craft-micro-tool") {
            auto *menu=new BasicCraftMenu(*controller_,state=="craft-micro-tool"?CraftOperation::Microjoint:CraftOperation::Start,this);menu->setAttribute(Qt::WA_DeleteOnClose);menu->open();
            if(state!="craft-start-menu")menu->findChild<QPushButton*>("craftDirect")->click();return;
        }
        const auto operation=state.contains("lead")?CraftOperation::Lead:state.contains("micro")||state=="craft-filter-empty"?CraftOperation::Microjoint:state=="craft-comp"?CraftOperation::Compensation:CraftOperation::Start;
        if(state=="craft-no-selection")controller_->clearSelection();
        auto *dialog=new BasicCraftDialog(*controller_,operation,this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
        if(state=="craft-start-priority")dialog->findChild<QComboBox*>("craftStartMethod")->setCurrentIndex(1);
        if(state=="craft-lead-arc"||state=="craft-invalid-lead")dialog->findChild<QComboBox*>("craftInType")->setCurrentIndex(2);
        if(state=="craft-lead-none")dialog->findChild<QComboBox*>("craftInType")->setCurrentIndex(0);
        if(state=="craft-micro-interval")dialog->findChild<QComboBox*>("craftJointMethod")->setCurrentIndex(1);
        if(state=="craft-invalid-lead")dialog->findChild<QLineEdit*>("craftInRadius")->setText("0");
        if(state=="craft-invalid-micro")dialog->findChild<QLineEdit*>("craftCount")->setText("1.5");
        if(state=="craft-filter-empty")dialog->findChild<QCheckBox*>("craftCutoff")->setChecked(false);
        if(state=="craft-no-selection"||state.startsWith("craft-invalid-")||state=="craft-filter-empty")dialog->findChild<QPushButton*>("craftApply")->click();
        return;
    }
    if(state.startsWith("shared-") || state.startsWith("scene-")) {
        // Diagnostic-only native-survey context; exercise real controller APIs.
        // No precomputed result/stock fixture or production solver is injected.
        QString error;
        if(!controller_->createCircle(100,100,2,&error)) { qCritical("Shared source: %s",qPrintable(error));return; }
        const auto a=controller_->layerWorkspace().partId;
        if(!controller_->createCircle(100,200,2,&error)) { qCritical("Shared source: %s",qPrintable(error));return; }
        const auto b=controller_->layerWorkspace().partId;
        if(!controller_->createCircle(80,200,2,&error)) { qCritical("Shared source: %s",qPrintable(error));return; }
        controller_->setPartDemand(a,3);controller_->setPartDemand(b,2);
        partsListWidget_->setDocument(controller_->doc());refreshLayerBindings();
        for(auto *row:partsListWidget_->findChildren<QWidget*>("partRow"))
            if(auto *check=row->findChild<QCheckBox*>())check->setChecked(false);
        if(state=="shared-dialog" || state=="shared-manual") {
            NestDialog *dialog=state=="shared-manual" ? new ManualStockDialog(*controller_,QString::fromStdString(b),this)
                : new NestDialog(*controller_,{},this);
            dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();return;
        }
        if(!controller_->createManualStock(a,6000,2,0,&error)) { qCritical("Shared stock: %s",qPrintable(error));return; }
        const auto resultId=controller_->layerProject().results.back().id;
        if(state=="scene-empty") {controller_->setLayerResultContext(resultId);return;}
        if(!controller_->placeManualResult(resultId,a,&error) || !controller_->placeManualResult(resultId,b,&error) ||
           !controller_->setResultLocked(resultId,true,&error) || !controller_->placeManualResult(resultId,a,&error)) {
            qCritical("Shared placement: %s",qPrintable(error));return;
        }
        if(state=="shared-auto" || state.startsWith("scene-")) {
            if(!controller_->autoNest(NestScope::All,{},6000,2,0,&error)) { qCritical("Shared auto: %s",qPrintable(error));return; }
            controller_->setLayerResultContext(controller_->layerProject().results[1].id);
        } else controller_->setLayerResultContext(resultId);
        if(state.startsWith("scene-")) {
            const auto current=controller_->layerWorkspace().resultId;
            const auto placement=controller_->layerProject().results[1].placementItems[0].id;
            if(state=="scene-moved")controller_->moveManualPlacement(current,placement,1,&error);
            if(state=="scene-removed")controller_->removeManualPlacement(current,placement,&error);
            if(state=="scene-stale") {
                controller_->setPartDemand(a,4);
                partsListWidget_->setDocument(controller_->doc());
            }
            if(state=="scene-source")controller_->activatePart(b);
            if(state=="scene-menu") {
                auto *dialog=new PlacementMenuDialog(*controller_,QString::fromStdString(current),QString::fromStdString(placement),this);
                dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
            }
        }
        refreshLayerBindings();if(placementStrip_)placementStrip_->raise();
        if(state=="shared-placement-menu") {
            const auto id=controller_->layerProject().results[0].placementItems[0].id;
            auto *dialog=new PlacementMenuDialog(*controller_,QString::fromStdString(resultId),QString::fromStdString(id),this);
            dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
        }
        return;
    }
    if(state=="nest-dialog" || state=="nest-selected" || state=="nest-invalid" || state=="nest-insufficient" ||
       state=="manual-stock" || state=="manual-place" || state=="placement-menu" || state=="placement-moved" || state=="placement-removed") {
        // Diagnostic B04-length fixture. The historical Stadium-named source
        // uses the supported Rectangle profile; this is a documented context
        // mismatch, not Stadium geometry or geometric solver acceptance.
        auto &doc=controller_->docMutable();doc.layerProject=LayerProject{};doc.library.clear();
        const std::array<std::string,3> names={"Circle D100","Stadium W80 × H40","straight-D50-t2-L200-X"};
        for(int i=0;i<3;++i) {
            const auto id=std::string("p")+char('A'+i);
            doc.layerProject.parts.push_back({id,1,0,{{"1",ContourKind::Cutoff,layerId(1)},{"2",ContourKind::Cutoff,layerId(1)}}});
            LibraryPart source;source.id=id;source.name=names[i];source.demand=1;
            source.profile.type=i==1?ProfileType::Rectangular:ProfileType::Round;
            source.profile.outerRadius=i==0?50:25;source.profile.width=80;source.profile.height=40;
            source.profile.wallThickness=2;source.profile.length=i==2?200:100;
            doc.library.push_back(source);
        }
        doc.profile=doc.library[0].profile;doc.features.features.clear();
        for(int i=1;i<=2;++i){CutFeature f;f.id=i;doc.features.features.push_back(f);}
        controller_->setLayerPartContext();controller_->clearSelection();
        partsListWidget_->setDocument(doc);refreshLayerBindings();
        const bool checkLast=state=="nest-selected"||state=="manual-place"||state.startsWith("placement-");
        for(auto *row:partsListWidget_->findChildren<QWidget*>("partRow"))
            if(auto *check=row->findChild<QCheckBox*>())check->setChecked(checkLast&&row->property("partId").toString()=="pC");
        if(auto *scene=createLayerReviewScene(*controller_,viewer_))scene->raise();
        animToolbar_->raise();
        if(state=="manual-place" || state.startsWith("placement-")) {
            QString error;controller_->createManualStock("pC",6000,2,0,&error);
            const auto resultId=controller_->layerProject().results.back().id;
            controller_->placeManualResult(resultId,"pC",&error);
            if(state=="placement-moved") {
                doc.library[2].demand=2;controller_->placeManualResult(resultId,"pC",&error);
                const auto id=controller_->layerProject().results.back().placementItems.back().id;
                controller_->moveManualPlacement(resultId,id,-1,&error);
            }
            controller_->setLayerResultContext(resultId);refreshLayerBindings();
            if(placementStrip_)placementStrip_->raise();
            if(state=="placement-menu") {
                const auto id=controller_->layerProject().results.back().placementItems.front().id;
                auto *dialog=new PlacementMenuDialog(*controller_,QString::fromStdString(resultId),QString::fromStdString(id),this);
                dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
            }
            if(state=="placement-removed")controller_->removeManualPlacement(resultId,controller_->layerProject().results.back().placementItems.front().id);
        } else if(state=="manual-stock") {
            auto *dialog=new ManualStockDialog(*controller_,"pC",this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
        } else {
            auto *dialog=new NestDialog(*controller_,{"pC"},this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
            if(state=="nest-selected")dialog->findChild<QComboBox*>("nestScope")->setCurrentIndex(1);
            if(state=="nest-invalid")dialog->findChild<QDoubleSpinBox*>("nestTail")->setValue(6000);
            if(state=="nest-insufficient")dialog->findChild<QTableWidget*>("nestPartsTable")->item(2,2)->setText("0");
            if(state=="nest-invalid" || state=="nest-insufficient")dialog->findChild<QPushButton*>("nestConfirm")->click();
        }
        return;
    }
    if(state.startsWith("session-")) {
        QString error; controller_->createCircle(100,100,2,&error);
        if(state=="session-open") {
            controller_->retainSnapshot("tube-job.review.json");controller_->newProject(true);
            sessionFlow_->requestOpen(this);
        } else if(state=="session-restored") {
            controller_->retainSnapshot("tube-job.review.json");controller_->newProject(true);
            controller_->openRetainedSnapshot();
        } else if(state=="session-save"||state=="session-save-invalid") {
            sessionFlow_->requestSave(this);
            if(state=="session-save-invalid") {
                auto *dialog=sessionFlow_->activeDialog();
                dialog->findChild<QLineEdit*>("snapshotFilename")->setText("wrong.epf");
                dialog->findChild<QPushButton*>("snapshotConfirm")->click();
            }
        } else sessionFlow_->requestNew(this);
        return;
    }
    if(state=="new-after-circle") {
        QString error;
        controller_->createCircle(100,100,2,&error);
        controller_->newProject(true,&error);
        partsListWidget_->clearParts(); nestingResults_->clearResults();
        ribbonToolbar_->setPartAvailable(false); refreshViewport(); updateStatus();
        return;
    }
    if(state.startsWith("circle-")) {
        // Opt-in app-owned diagnostic: real controller/widgets and source
        // preparation, never native desktop input or machine output.
        auto *dialog=new StandardPartDialog(*controller_,this);
        dialog->setAttribute(Qt::WA_DeleteOnClose); dialog->show();
        if(state!="circle-chooser")dialog->findChild<QPushButton*>("profileCircle")->click();
        if(state=="circle-parameters"||state=="circle-parameter-error"||state=="circle-created")
            dialog->findChild<QPushButton*>("circleNext")->click();
        if(state=="circle-diameter-error") {
            dialog->findChild<QLineEdit*>("circleDiameter")->setText("0");
            dialog->findChild<QPushButton*>("circleNext")->click();
        }
        if(state=="circle-parameter-error") {
            dialog->findChild<QLineEdit*>("circleWall")->setText("50");
            dialog->findChild<QPushButton*>("circleNext")->click();
        }
        if(state=="circle-created")dialog->findChild<QPushButton*>("circleNext")->click();
        return;
    }
    if(state.startsWith("profile-")) {
        auto *dialog=new StandardPartDialog(*controller_,this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->show();
        const auto parts=state.split('-');
        const auto name=parts.value(1);
        const auto key=name.left(1).toUpper()+name.mid(1);
        if(auto *button=dialog->findChild<QPushButton*>("profile"+key))button->click();
        if(parts.value(2)=="ends"||parts.value(2)=="unavailable")dialog->findChild<QPushButton*>("circleNext")->click();
        if(parts.value(2)=="unavailable")dialog->findChild<QPushButton*>("circleNext")->click();
        return;
    }
    if(state=="import-empty"||state=="import-preview"||state=="import-failure"||state=="import-preview-off"||state=="import-ready") {
        auto *dialog=new ImportDialog(this);
        dialog->setAttribute(Qt::WA_DeleteOnClose); dialog->open();
        const auto directory=QDir::currentPath()+(state=="import-ready"?"/debug_output/qt-workflow-v1-20261113/fixtures":"/debug_output/tubekit-b02/fixtures");
        dialog->findChild<QLineEdit*>("importLookIn")->setText(directory);
        QMetaObject::invokeMethod(dialog->findChild<QLineEdit*>("importLookIn"),"returnPressed",Qt::DirectConnection);
        if(state!="import-empty") {
            const auto path=directory+"/"+(state=="import-ready"?"round-hole.step":
                state=="import-failure"?"ong25_segments4.step":"straight-D50-t2-L200-X.step");
            QMetaObject::invokeMethod(dialog,"onFileSelected",Qt::DirectConnection,Q_ARG(QString,path));
        }
        if(state=="import-preview-off")dialog->findChild<QCheckBox*>("importPreview")->setChecked(false);
        return;
    }
    if(state=="import-mapping"||state=="import-blocked") {
        auto *dialog=new ImportLayerDialog(*controller_,
            controller_->prepareDxf(qEnvironmentVariable("LTC_UI_REVIEW_SOURCE")),this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();return;
    }
    // In-memory review fixture only. No solver invocation or file import/save.
    const auto fixture=layerReviewFixture();
    layerReviewCapture_=true;
    if(state=="layers-empty-workspace") {
        // Plain empty diagnostic, distinct from layers-empty editor inspection.
        // Leave the normal empty document and unavailable capabilities intact.
        partsListWidget_->clearParts();
        nestingResults_->clearResults();
        refreshLayerBindings();
        if(auto* scene=createLayerReviewScene(*controller_,viewer_)) {
            scene->raise();animToolbar_->raise();
        }
        return;
    }
    controller_->docMutable().profile=fixture.profile;
    const bool exportReview=state.startsWith("result-export-");
    const bool sortReview=state=="result-sort-menu";
    const bool lockReview=state=="result-lock-toggle";
    const bool manualSortReview=state=="manual-sort";
    const bool playbackReview=state=="result-playback";
    const bool nestReview=state=="nest-dialog" || state=="nest-invalid";
    const bool manualStockReview=state=="manual-stock";
    const bool manualPlaceReview=state=="manual-place";
    const bool shellReview=state.startsWith("shell-");
    const bool result=state=="result" || state=="layers-result" || state=="layers-workspace-result" || exportReview || sortReview || lockReview || manualSortReview || playbackReview || manualPlaceReview || (shellReview && state!="shell-source" && state!="shell-selected");
    partsListWidget_->setReviewPresentation(result);
    nestingResults_->setReviewPresentation(result);
    const auto& profile=fixture.profile;
    viewer_->displayTube(profile);
    viewer_->setTubeInfo(profile);
    viewer_->setOriginAxes(profile);
    viewer_->fitAll();
    auto *label = new QLabel("REVIEW FIXTURE · real OCCT scene · no solver run", viewer_);
    label->setStyleSheet("color:#999;background:transparent;font:9px 'Segoe UI';");
    label->adjustSize();
    label->move(360, 12);
    label->show();
    updateStatus();
    viewer_->findChild<QLabel *>("playbackScope")
        ->setText(result ? "Result source contours" : "Part · 3 contours");
    if(!state.startsWith("layers-") && !shellReview && !exportReview && !sortReview && !lockReview && !manualSortReview && !playbackReview && !nestReview && !manualStockReview && !manualPlaceReview)return;
    // Opt-in command fixture: actual core state and Qt commands, no solver run.
    auto& p=controller_->docMutable().layerProject;
    p=fixture.project;
    controller_->docMutable().library.clear();
    for (const auto &fixturePart : fixture.parts) {
        LibraryPart source;
        source.id=fixturePart.id.toStdString(); source.name=fixturePart.name.toStdString();
        source.demand=fixturePart.demand; source.profile=fixture.profile;
        if(source.id=="pB") source.profile.length=150;
        controller_->docMutable().library.push_back(std::move(source));
    }
    controller_->docMutable().importedGeom.originalFile=fixture.parts[0].name.toStdString();
    auto& features=controller_->docMutable().features.features;
    features.clear();
    for(const auto& binding:p.parts[0].contours){CutFeature f;f.id=std::stoi(binding.localId);features.push_back(f);}
    controller_->setLayerPartContext();controller_->selectFeature(1);
    if(result) {controller_->clearSelection();controller_->setLayerResultContext(state=="layers-result"?"rA":"rB");}
    if(state=="layers-empty") {p.parts.clear();p.results.clear();controller_->clearSelection();partsListWidget_->clearParts();nestingResults_->clearResults();}
    if(state=="layers-no-selection")controller_->clearSelection();
    refreshLayerBindings();
    if(shellReview) {
        if(state=="shell-source")controller_->clearSelection();
        if(auto *scene=createLayerReviewScene(*controller_,viewer_)) {scene->raise();animToolbar_->raise();}
        if(state=="shell-display" || state=="shell-view") {
            auto *menu=ribbonToolbar_->action(state=="shell-display"?"tool-display":"tool-view")->menu();
            menu->popup(mapToGlobal(rect().center()));
        }
        if(state=="shell-add")QTimer::singleShot(0,this,[this]{onAddPart();});
        if(state=="shell-notice")QTimer::singleShot(0,this,[this]{showAuthoringScopeNotice();});
        return;
    }
    if(exportReview || sortReview || lockReview || manualSortReview || playbackReview || nestReview || manualStockReview || manualPlaceReview) {
        // Closed app-owned diagnostic matrix. These are real result commands
        // over the explicitly labeled in-memory fixture, never solver output.
        if(auto *scene=createLayerReviewScene(*controller_,viewer_)) {scene->raise();animToolbar_->raise();}
        if(sortReview) {openResultSortMenu("rB");return;}
        if(lockReview) {nestingResults_->findChild<QTableWidget*>("nestingTable")->item(0,6)->setCheckState(Qt::Unchecked);return;}
        if(manualSortReview) {
            beginManualSort("rB");
            if(!manualSortOriginal_.empty())pickResultContour("rB",QString::fromStdString(manualSortOriginal_.back()));
            return;
        }
        if(playbackReview) {
            configureResultPlayback();
            if (resultPlaybackMode_) {
                resultPlaybackIndex_=1;
                progressSlider_->setValue(35);
                animStatus_->setText(QString("Result-only · 2/%1").arg(resultPlaybackOrder_.size()));
            }
            return;
        }
        if(nestReview) {
            auto *dialog = new NestDialog(*controller_, {"pA"}, this);
            dialog->setAttribute(Qt::WA_DeleteOnClose); dialog->open();
            if(state=="nest-invalid") dialog->findChild<QDoubleSpinBox*>("nestTail")->setValue(6000);
            if(state=="nest-invalid") dialog->findChild<QPushButton*>("nestConfirm")->click();
            return;
        }
        if(manualStockReview) {
            auto *dialog = new ManualStockDialog(*controller_, "pA", this);
            dialog->setAttribute(Qt::WA_DeleteOnClose); dialog->open();
            return;
        }
        if(manualPlaceReview) {
            if(auto *scene=createLayerReviewScene(*controller_,viewer_)) {
                scene->raise(); animToolbar_->raise();
            }
            refreshLayerBindings();
            return;
        }
        if(state=="result-export-selected")nestingResults_->findChild<QTableWidget*>("nestingTable")->item(0,0)->setCheckState(Qt::Checked);
        if(state=="result-export-stale") {p.results[1].stale.insert("LayerAssignmentChanged");refreshLayerBindings();}
        if(state=="result-export-empty") {p.results.clear();nestingResults_->clearResults();refreshLayerBindings();}
        openResultExport("rB");
        auto *dialog=findChild<QDialog*>("resultExportDialog");if(!dialog)return;
        auto *scope=dialog->findChild<QComboBox*>("exportScope");
        if(state=="result-export-selected" || state=="result-export-unchecked")scope->setCurrentIndex(1);
        if(state=="result-export-all" || state=="result-export-preview" || state=="result-export-empty")scope->setCurrentIndex(2);
        if(state=="result-export-invalid")dialog->findChild<QLineEdit*>("exportFilename")->setText("bad.epf");
        if(state=="result-export-preview" || state=="result-export-invalid" || state=="result-export-unchecked" || state=="result-export-stale" || state=="result-export-empty")
            dialog->findChild<QPushButton*>("exportBuildPreview")->click();
        return;
    }
    // Opt-in diagnostic contexts without a modal: audit the inherited shell
    // against the same part/result identities; these are not solver outputs.
    if(state=="layers-workspace" || state=="layers-workspace-result") {
        if(auto* scene=createLayerReviewScene(*controller_,viewer_)) {
            scene->raise();animToolbar_->raise();
        }
        return;
    }
    if(state=="layers-assign" || state=="layers-all" || state=="layers-mixed" || state=="layers-no-selection" || state=="layers-stale") {
        openAssignLayer();auto* d=findChild<QDialog*>("assignLayerDialog");if(!d)return;
        d->findChild<QComboBox*>("assignTarget")->setCurrentIndex(1);
        if(state=="layers-all") {d->findChild<QRadioButton*>("assignAll")->click();d->findChild<QComboBox*>("assignFilter")->setCurrentIndex(2);d->findChild<QComboBox*>("assignTarget")->setCurrentIndex(2);}
        if(state=="layers-mixed")d->findChild<QRadioButton*>("assignAll")->click();
        if(state=="layers-stale") {
            d->findChild<QPushButton*>("assignApply")->click();
            controller_->setLayerResultContext("rA");
            partsListWidget_->setReviewPresentation(true);
            nestingResults_->setReviewPresentation(false);
            // Capture-only fixture: show the selected rA row matching the
            // actual controller context, so selected-stale paint is exercised.
            nestingResults_->findChild<QTableWidget*>("nestingTable")->selectRow(0);
            refreshLayerBindings();
        }
    }else {
        openProjectLayers();auto* d=findChild<QDialog*>("projectLayersDialog");
        if(state=="layers-engrave")d->findChild<QPushButton*>("layerRow8")->click();
        if(state=="layers-result")d->findChild<QPushButton*>("layerRow1")->click();
        if(state=="layers-invalid") {d->findChild<QLineEdit*>("layerName")->clear();d->findChild<QPushButton*>("layerApply")->click();}
        if(state=="layers-metadata") {d->findChild<QLineEdit*>("layerName")->setText("Fine cut");d->findChild<QLineEdit*>("layerColor")->setText("#55BBEE");}
        if(state=="layers-suggestions" || state=="layers-intent") {
            d->findChild<QLineEdit*>("layerFeed")->setText("1200");d->findChild<QLineEdit*>("layerPower")->setText("500");d->findChild<QLineEdit*>("layerPierce")->setText("0");
            if(state=="layers-intent")d->findChild<QComboBox*>("layerIntent")->setCurrentIndex(1);
        }
    }
}

void MainWindow::applyUiLanguage(UiLanguage lang) {
    if (uiLanguage_ == lang) return;
    uiLanguage_ = lang;
    if (ribbonToolbar_) {
        ribbonToolbar_->applyLanguage(lang);
        if (auto *enAct = ribbonToolbar_->action("language-en")) {
            const QSignalBlocker b(enAct);
            enAct->setChecked(lang == UiLanguage::English);
        }
        if (auto *viAct = ribbonToolbar_->action("language-vi")) {
            const QSignalBlocker b(viAct);
            viAct->setChecked(lang == UiLanguage::Vietnamese);
        }
    }
    if (partsListWidget_) {
        partsListWidget_->applyLanguage(lang);
    }
    updateStatus();
}

void MainWindow::setViewportFullscreen(bool enabled) {
    if (viewportFullscreen_ == enabled) {
        if (viewer_) viewer_->setViewportFullscreenState(enabled);
        return;
    }
    if (enabled) {
        preFullscreenMaximized_ = isMaximized();
        if (!preFullscreenMaximized_) {
            preFullscreenGeometry_ = geometry();
        }
        viewportFullscreen_ = true;
        preFullscreenCompanionToolBarVisible_ = false;
        if (auto *companionTb = findChild<QToolBar *>(QStringLiteral("companionToolBar"))) {
            preFullscreenCompanionToolBarVisible_ = !companionTb->isHidden();
            companionTb->hide();
        }
        if (titleBar_) titleBar_->hide();
        if (ribbonToolbar_) ribbonToolbar_->hide();
        if (partsListWidget_) partsListWidget_->hide();
        if (layerPanel_) layerPanel_->hide();
        if (bottomPanes_) bottomPanes_->hide();
        if (statusBarWidget_) statusBarWidget_->hide();
        if (workspace_ && workspace_->layout()) workspace_->layout()->setSpacing(0);
        if (center_ && center_->layout()) center_->layout()->setSpacing(0);
        if (viewportRegion_ && viewportRegion_->layout()) {
            viewportRegion_->layout()->setContentsMargins(0, 0, 0, 0);
        }
        if (isVisible()) {
            showFullScreen();
        } else {
            setWindowState(windowState() | Qt::WindowFullScreen);
        }
    } else {
        viewportFullscreen_ = false;
        if (workspace_ && workspace_->layout()) workspace_->layout()->setSpacing(3);
        if (center_ && center_->layout()) center_->layout()->setSpacing(4);
        if (viewportRegion_ && viewportRegion_->layout()) {
            viewportRegion_->layout()->setContentsMargins(1, 1, 1, 1);
        }
        if (auto *companionTb = findChild<QToolBar *>(QStringLiteral("companionToolBar"))) {
            if (preFullscreenCompanionToolBarVisible_) companionTb->show();
        }
        preFullscreenCompanionToolBarVisible_ = false;
        if (titleBar_) titleBar_->show();
        if (ribbonToolbar_) ribbonToolbar_->show();
        if (partsListWidget_) partsListWidget_->show();
        if (layerPanel_) layerPanel_->show();
        if (bottomPanes_) bottomPanes_->show();
        if (statusBarWidget_) statusBarWidget_->show();
        if (isVisible()) {
            if (preFullscreenMaximized_) {
                showMaximized();
            } else {
                showNormal();
                if (preFullscreenGeometry_.isValid()) setGeometry(preFullscreenGeometry_);
            }
        } else {
            setWindowState(windowState() & ~Qt::WindowFullScreen);
        }
    }
    if (viewer_) {
        viewer_->setViewportFullscreenState(enabled);
        if (placementStrip_ && placementStrip_->isVisible()) placementStrip_->raise();
        if (animToolbar_) animToolbar_->raise();
        viewer_->update();
    }
}

namespace {
bool isSupportedDropExtension(const QString &path) {
    const QString lower = path.trimmed().toLower();
    return lower.endsWith(QStringLiteral(".ltcp")) ||
           lower.endsWith(QStringLiteral(".step")) ||
           lower.endsWith(QStringLiteral(".stp")) ||
           lower.endsWith(QStringLiteral(".dxf")) ||
           lower.endsWith(QStringLiteral(".eedf")) ||
           lower.endsWith(QStringLiteral(".modelpart"));
}
} // namespace

void MainWindow::dragEnterEvent(QDragEnterEvent *event) {
    if (!event || !event->mimeData() || !event->mimeData()->hasUrls()) return;
    if (controller_ && (controller_->isGenerating() || controller_->layerWorkspace().busy)) return;
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile() && isSupportedDropExtension(url.toLocalFile())) {
            event->acceptProposedAction();
            return;
        }
    }
}

void MainWindow::dropEvent(QDropEvent *event) {
    if (!event || !event->mimeData() || !event->mimeData()->hasUrls()) return;
    QStringList localPaths;
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile() && isSupportedDropExtension(url.toLocalFile())) {
            localPaths << url.toLocalFile();
        }
    }
    if (localPaths.isEmpty()) return;
    QString err;
    if (handleDroppedFilePaths(localPaths, &err)) {
        event->acceptProposedAction();
    } else if (!err.isEmpty()) {
        appendLog(err);
    }
}

bool MainWindow::handleDroppedFilePaths(const QStringList &filePaths, QString *errorOut) {
    if (!controller_ || controller_->isGenerating() || controller_->layerWorkspace().busy) {
        if (errorOut) *errorOut = QStringLiteral("Workspace is busy");
        return false;
    }
    bool anyHandled = false;
    for (const QString &rawPath : filePaths) {
        const QString path = rawPath.trimmed();
        const QString lower = path.toLower();
        if (lower.endsWith(QStringLiteral(".ltcp"))) {
            io::QtAtomicFileStore store;
            QString err;
            if (!controller_->openProject(path, store, &err)) {
                if (errorOut) *errorOut = err;
                return false;
            }
            appendLog(QStringLiteral("✓ Opened project via Drag & Drop: ") + path);
            anyHandled = true;
        } else if (lower.endsWith(QStringLiteral(".step")) || lower.endsWith(QStringLiteral(".stp"))) {
            bool okImport = false;
            QString importMsg;
            auto conn = connect(controller_, &DocumentController::importComplete, this,
                                [&](bool ok, const QString &msg) { okImport = ok; importMsg = msg; });
            ImportOptions opts;
            controller_->importStep(path, opts);
            disconnect(conn);
            if (!okImport) {
                if (errorOut) *errorOut = importMsg;
                return false;
            }
            controller_->compileCamPaths(controller_->layerWorkspace().partId);
            anyHandled = true;
        } else if (lower.endsWith(QStringLiteral(".eedf")) || lower.endsWith(QStringLiteral(".modelpart"))) {
            QString err;
            if (!controller_->importProjectEedf(path, &err)) {
                if (errorOut) *errorOut = err;
                return false;
            }
            controller_->compileCamPaths(controller_->layerWorkspace().partId);
            appendLog(QStringLiteral("✓ Imported model part via Drag & Drop: ") + path);
            anyHandled = true;
        } else if (lower.endsWith(QStringLiteral(".dxf"))) {
            ImportLayerDialog dialog(*controller_, controller_->prepareDxf(path), this);
            if (dialog.exec() == QDialog::Accepted) {
                controller_->compileCamPaths(controller_->layerWorkspace().partId);
                anyHandled = true;
            }
        }
    }
    if (anyHandled) {
        refreshViewport(false);
        refreshLayerBindings();
        updateStatus();
    }
    return anyHandled;
}

} // namespace ltc
