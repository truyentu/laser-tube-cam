"""One-shot source authoring for the approved R02 shell; not a resume command."""
from pathlib import Path
root = Path(__file__).resolve().parent.parent
p = root/'src/ui/MainWindow.cpp'
s = p.read_text(encoding='utf8')
def replace_method(name, body):
    global s
    start = s.index('void MainWindow::'+name+'() {')
    opening = s.index('{', start)
    depth, i = 1, opening+1
    while depth:
        depth += (s[i] == '{') - (s[i] == '}')
        i += 1
    s = s[:opening+1]+'\n'+body+'\n'+s[i-1:]

s = s.replace('#include <QScrollBar>', '#include <QScrollBar>\n#include <QComboBox>\n#include <QEvent>\n#include <QHBoxLayout>')
replace_method('setupUi', r'''
    QFont font("Segoe UI"); font.setPixelSize(11); setFont(font);
    setupMenuBar();
    // Keep existing actions/shortcuts, with the approved client shell owning layout.
    menuBar()->hide();
    shell_ = new QWidget(this);
    shell_->setStyleSheet("background:#ededed;");
    auto* root = new QVBoxLayout(shell_);
    root->setContentsMargins(0,0,0,0); root->setSpacing(0);
    auto* title = new QWidget(shell_); title->setObjectName("camTitleBar");
    title->setFixedHeight(27); title->setStyleSheet("background:#516f97;color:white;");
    auto* titleLayout = new QHBoxLayout(title); titleLayout->setContentsMargins(9,0,9,0); titleLayout->setSpacing(9);
    auto* mark = new QLabel(QString::fromUtf8("◈"),title); mark->setStyleSheet("color:#ff6b32;font-size:21px;");
    titleLayout->addWidget(mark); titleLayout->addWidget(new QLabel("Laser Tube CAM",title)); titleLayout->addStretch();
    auto* layers = new QToolButton(title); layers->setObjectName("projectLayersEntry");
    layers->setText(QString::fromUtf8("⚙ Project layers")); layers->setEnabled(false);
    layers->setToolTip("Project layers — editor binding pending");
    layers->setStyleSheet("QToolButton {border:0;background:transparent;color:white;padding:3px 9px;}");
    titleLayout->addWidget(layers);
    auto control = [&](const QString& text) { auto* b=new QToolButton(title); b->setText(text); b->setFixedSize(20,23); b->setStyleSheet("border:0;color:white;background:transparent;"); titleLayout->addWidget(b); return b; };
    connect(control(QString::fromUtf8("−")),&QToolButton::clicked,this,&QWidget::showMinimized);
    connect(control(QString::fromUtf8("□")),&QToolButton::clicked,this,[this]{ isMaximized()?showNormal():showMaximized(); });
    connect(control(QString::fromUtf8("×")),&QToolButton::clicked,this,&QWidget::close);
    root->addWidget(title);
    setupCenterPanel();
    setupRibbonToolbar(); root->addWidget(ribbonToolbar_);
    workspace_ = new QWidget(shell_); auto* workspaceLayout = new QHBoxLayout(workspace_);
    workspaceLayout->setContentsMargins(0,0,0,0); workspaceLayout->setSpacing(3);
    setupPartsListPanel(); workspaceLayout->addWidget(partsListWidget_);
    workspaceLayout->addWidget(center_,1);
    setupLayerPanel(); workspaceLayout->addWidget(layerPanel_);
    setupNestingPanel();
    root->addWidget(workspace_,1);
    setupAnimationPanel();
    auto* status = new QWidget(shell_); status->setObjectName("camStatus"); status->setFixedHeight(23);
    status->setStyleSheet("background:#eee;border-top:1px solid #bcbcbc;font-size:10px;color:#234b80;");
    auto* statusLayout = new QHBoxLayout(status); statusLayout->setContentsMargins(9,0,9,0);
    statusLabel_=new QLabel("Ready · CAM",status);
    projectState_=new QLabel("No project loaded",status); projectState_->setAlignment(Qt::AlignCenter);
    statusLayout->addWidget(statusLabel_,1); statusLayout->addWidget(projectState_,1);
    auto* units=new QLabel("English | mm | Offline preview",status); units->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    statusLayout->addWidget(units,1); root->addWidget(status);
    setCentralWidget(shell_);
    statusBar()->hide();

    selectButton_ = new QToolButton(libraryFooter_); selectButton_->setText(QString::fromUtf8("☷ Select"));
    selectButton_->setPopupMode(QToolButton::InstantPopup); auto* selection = new QMenu(selectButton_);
    selection->addAction("Select all contours",controller_,&DocumentController::selectAllFeatures);
    selection->addAction("Deselect all contours",controller_,&DocumentController::clearSelection);
    selection->addAction("Reverse contour selection",controller_,&DocumentController::reverseSelection);
    selectButton_->setMenu(selection);
    sortButton_=new QToolButton(libraryFooter_); sortButton_->setText("Sort"); sortButton_->setPopupMode(QToolButton::InstantPopup);
    auto* sort=new QMenu(sortButton_);
    const QStringList labels{"Sort by length","Sort by length (reverse)","Sort by name","Sort by name (reverse)"};
    for(int i=0;i<labels.size();++i) sort->addAction(labels[i],this,[this,i]{ partsListWidget_->sortParts(static_cast<PartsListWidget::SortMode>(i)); });
    sort->addAction("Restore",partsListWidget_,&PartsListWidget::restorePartOrder); sortButton_->setMenu(sort);
    libraryFooter_->layout()->addWidget(selectButton_); libraryFooter_->layout()->addWidget(sortButton_);
    static_cast<QHBoxLayout*>(libraryFooter_->layout())->addStretch();
    libraryFooter_->setStyleSheet("QToolButton {border:0;background:transparent;font-size:10px;padding:2px;}");
''')
replace_method('setupRibbonToolbar', r'''
    ribbonToolbar_ = new RibbonToolbar(shell_);
    connect(ribbonToolbar_,&RibbonToolbar::generateRequested,this,&MainWindow::onGenerate);
    connect(ribbonToolbar_,&RibbonToolbar::exportRequested,this,&MainWindow::onExport);
    connect(ribbonToolbar_,&RibbonToolbar::openFileRequested,this,&MainWindow::onOpenStep);
    connect(ribbonToolbar_,&RibbonToolbar::aboutRequested,this,[this]{ QMessageBox::about(this,"Laser Tube CAM","Laser Tube CAM\nCAM workspace · offline preview"); });
    connect(ribbonToolbar_,&RibbonToolbar::settingsRequested,this,[this]{ PreferencesDialog dlg(this); dlg.exec(); });
    generateAction_=ribbonToolbar_->generateAction();
    auto* display=ribbonToolbar_->displayAction()->menu();
    display->addAction(showTubeBodyAction_); display->addAction(showOriginAxesAction_); display->addAction(showFeatureLabelsAction_);
    auto* view=ribbonToolbar_->action("tool-view")->menu(); view->addAction("Fit all",viewer_,&TubeViewerWidget::fitAll);
    auto* select=ribbonToolbar_->action("tool-select")->menu();
    select->addAction("Select all contours",controller_,&DocumentController::selectAllFeatures);
    select->addAction("Deselect all contours",controller_,&DocumentController::clearSelection);
    select->addAction("Reverse contour selection",controller_,&DocumentController::reverseSelection);
    ribbonToolbar_->setPartAvailable(false);
    ribbonToolbar_->exportAction()->setEnabled(false);
''')
replace_method('setupPartsListPanel', r'''
    partsListWidget_ = new PartsListWidget(workspace_);
    partsListWidget_->setObjectName("camLibrary"); partsListWidget_->setFixedWidth(296);
    libraryFooter_=partsListWidget_->findChild<QWidget*>("libraryFooter");
    connect(partsListWidget_,&PartsListWidget::addFromFileRequested,this,&MainWindow::onOpenStep);
''')
replace_method('setupLayerPanel', r'''
    layerPanel_=new LayerPanelWidget(workspace_);
''')
replace_method('setupNestingPanel', r'''
    nestingResults_=new NestingResultsWidget(logWidget_,center_);
    bottomPanes_=nestingResults_; bottomPanes_->setObjectName("camBottomPanes"); bottomPanes_->setFixedHeight(145);
    static_cast<QVBoxLayout*>(center_->layout())->addWidget(bottomPanes_);
    paramsPanel_=new ParamsPanel(this); paramsPanel_->hide();
''')
replace_method('setupCenterPanel', r'''
    center_=new QWidget(shell_); center_->setObjectName("camCenter");
    auto* centerLayout=new QVBoxLayout(center_); centerLayout->setContentsMargins(0,0,0,0); centerLayout->setSpacing(4);
    viewportRegion_=new QWidget(center_); viewportRegion_->setObjectName("camViewportRegion");
    viewportRegion_->setStyleSheet("QWidget#camViewportRegion {background:#000;border:1px solid #888;}");
    auto* viewportLayout=new QVBoxLayout(viewportRegion_); viewportLayout->setContentsMargins(1,1,1,1); viewportLayout->setSpacing(0);
    viewer_=new TubeViewerWidget(viewportRegion_); viewer_->setObjectName("camViewer");
    viewer_->installEventFilter(this); viewportLayout->addWidget(viewer_);
    centerLayout->addWidget(viewportRegion_,1);
    logWidget_=new LogWidget();
''')
start=s.index('    auto* animBar = addToolBar("Animation");')
end=s.index('    playBtn_->setEnabled(false);',start)
s=s[:start]+r'''
    auto* animBar = new QToolBar(viewer_); animToolbar_=animBar;
    animBar->setObjectName("camPlayback"); animBar->setMovable(false); animBar->setFloatable(false);
    animBar->setFixedHeight(43);
    animBar->setStyleSheet("QToolBar {background:#ededed;border:1px solid #aaa;padding:6px;spacing:8px;color:#12385e;} QPushButton {font:11px 'Segoe UI';padding:5px 8px;background:white;border:1px solid #aaa;color:#12385e;} QPushButton:disabled {color:#929292;} QLabel {font:10px 'Segoe UI';color:#12385e;}");
    playBtn_=new QPushButton(QString::fromUtf8("▶ Simulate")); stopBtn_=new QPushButton(QString::fromUtf8("■ Stop"));
    speedSlider_=new QSlider(Qt::Horizontal,animBar); speedSlider_->setRange(1,100); speedSlider_->setValue(10); speedSlider_->hide();
    auto* speed=new QComboBox(animBar); speed->addItems({"0.5×","1×","2×","5×","10×"}); speed->setCurrentIndex(1); speed->setFixedSize(35,18);
    connect(speed,&QComboBox::currentIndexChanged,this,[this](int i){ const int values[]{5,10,20,50,100};speedSlider_->setValue(values[i]); });
    progressSlider_=new QSlider(Qt::Horizontal); progressSlider_->setRange(0,100); progressSlider_->setEnabled(false);
    progressSlider_->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    animStatus_=new QLabel("Idle · 0%"); animStatus_->setMinimumWidth(100);
    animBar->addWidget(playBtn_); animBar->addWidget(stopBtn_); animBar->addWidget(new QLabel("Speed")); animBar->addWidget(speed);
    auto* scope=new QLabel("No preview"); scope->setObjectName("playbackScope"); scope->setMinimumWidth(82); animBar->addWidget(scope);
    animBar->addWidget(progressSlider_); animBar->addWidget(animStatus_);
    animBar->setGeometry(10,viewer_->height()-50,viewer_->width()-20,43); animBar->show(); animBar->raise();

''' +s[end:]
s=s.replace('"▶ Play"','"▶ Simulate"')
s=s.replace('            stopBtn_->setEnabled(true);','            stopBtn_->setEnabled(true);\n            progressSlider_->setEnabled(true);')
s=s.replace('            updateStatus();\n\n            // Auto-generate', '            ribbonToolbar_->setPartAvailable(true);\n            updateStatus();\n\n            // Auto-generate')
s=s.replace('        refreshViewport();\n\n        // Setup animation', '        refreshViewport();\n        ribbonToolbar_->exportAction()->setEnabled(!doc.gcode.isEmpty());\n\n        // Setup animation')
# Fidelity work must not silently invoke the legacy full pipeline on Import.
s=s.replace('bool autoGenerateEnabled_ = true','bool autoGenerateEnabled_ = false')
before=s.index('    const auto& doc = controller_->doc();',s.index('void MainWindow::updateStatus()'))
after=s.index('\n}\n',before)
s=s[:before]+r'''
    const auto& doc=controller_->doc();
    statusLabel_->setText("Ready · CAM");
    projectState_->setText(doc.importedGeom.hasGeometry()?"Legacy document · offline preview":"No project loaded");'''+s[after:]
s=s.replace('\n} // namespace ltc',r'''
bool MainWindow::eventFilter(QObject* watched,QEvent* event) {
    if(watched==viewer_ && event->type()==QEvent::Resize && animToolbar_) {
        animToolbar_->setGeometry(10,viewer_->height()-50,qMax(200,viewer_->width()-20),43);
        animToolbar_->raise();
    }
    return QMainWindow::eventFilter(watched,event);
}

void MainWindow::prepareReviewCapture(const QString& state) {
    if(qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty() || state=="empty") return;
    // Presentation-only rows. No document edits, solver invocation or file import.
    partsListWidget_->setReviewPresentation(state=="result");
    nestingResults_->setReviewPresentation(state=="result");
    TubeProfile profile; profile.type=ProfileType::Round; profile.outerRadius=50;
    profile.wallThickness=2; profile.length=100;
    viewer_->displayTube(profile); viewer_->setTubeInfo(profile); viewer_->setOriginAxes(profile); viewer_->fitAll();
    auto* label=new QLabel("PRESENTATION FIXTURE · real OCCT scene · context differs",viewer_);
    label->setStyleSheet("color:#999;background:transparent;font:9px 'Segoe UI';"); label->adjustSize(); label->move(360,12); label->show();
    projectState_->setText("Review fixture · no project edits");
    viewer_->findChild<QLabel*>("playbackScope")->setText(state=="result"?"Result preview":"Part preview");
}

} // namespace ltc''')
p.write_text(s,encoding='utf8')
p=root/'src/ui/MainWindow.h'
s=p.read_text(encoding='utf8').replace('bool autoGenerateEnabled_ = true','bool autoGenerateEnabled_ = false')
p.write_text(s,encoding='utf8')
