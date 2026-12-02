#include "ImportDialog.h"
#include "TubeViewerWidget.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHeaderView>
#include <QStandardPaths>
#include <QListWidget>
#include <QShowEvent>
#include <QSignalBlocker>

#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <geometry/api/IStepReader.h>
#include <import/StepImportStage.h>
#include <io/LtcpAuthoring.h>
#include <pipeline/SourceGeometry.h>
#include <recognition/RecognitionStage.h>

namespace ltc {

ImportDialog::ImportDialog(QWidget* parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint)
{
    setWindowTitle("Import parts");
    setObjectName("importDialog");
    setFixedSize(1034, 708);
    setStyleSheet("QDialog {background:#f0f0f0;border:1px solid #9aadb9;} "
                  "QLineEdit,QComboBox {background:white;border:1px solid #aaa;} "
                  "QPushButton {background:#fafafa;border:1px solid #aaa;} "
                  "QPushButton:disabled {color:#999;}");
    setupUi();
    setDirectory(QDir::homePath());
}

ImportDialog::~ImportDialog() {
}

void ImportDialog::showEvent(QShowEvent* event) {
    QDialog::showEvent(event);
    if (parentWidget()) move(parentWidget()->mapToGlobal(
        QPoint((parentWidget()->width()-width())/2, (parentWidget()->height()-height())/2)));
}

void ImportDialog::setupUi() {
    auto *title = new QLabel("Import parts", this);
    title->setGeometry(10, 0, 960, 31);
    title->setStyleSheet("background:#fafafa;color:#173d65;");
    auto *close = new QPushButton(QStringLiteral("×"), this);
    close->setObjectName("importClose");
    close->setAutoDefault(false);
    close->setGeometry(992, 1, 40, 29);
    close->setStyleSheet("border:0;background:#fafafa;");
    connect(close, &QPushButton::clicked, this, &QDialog::reject);

    auto *lookLabel = new QLabel("Look in:", this);
    lookLabel->setGeometry(52, 36, 48, 23);
    directoryEdit_ = new QLineEdit(this);
    directoryEdit_->setObjectName("importLookIn");
    directoryEdit_->setGeometry(102, 36, 275, 23);
    directoryEdit_->setToolTip("Enter a directory, then press Enter. Full path remains in this field.");
    connect(directoryEdit_, &QLineEdit::returnPressed, this, [this] {
        setDirectory(directoryEdit_->text());
    });
    setupFileBrowser();
    setupPreviewPanel();
    connect(fileList_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* item) {
        const auto path = item->data(0, Qt::UserRole).toString();
        if (QFileInfo(path).isDir()) setDirectory(path);
    });
    connect(fileList_, &QTreeWidget::currentItemChanged, this, [this](QTreeWidgetItem* item) {
        if (!item) return;
        const auto path = item->data(0, Qt::UserRole).toString();
        if (QFileInfo(path).isFile()) onFileSelected(path);
    });
    connect(previewCheckbox_, &QCheckBox::toggled, this, &ImportDialog::onPreviewToggled);
    connect(filePathEdit_, &QLineEdit::textEdited, this, [this] {
        selectedFile_.clear(); clearRecognition(); errorLabel_->hide();
    });
    connect(okBtn_, &QPushButton::clicked, this, [this] {
        const auto name = filePathEdit_->text().trimmed();
        if (name.isEmpty()) { showSourceError("Select a STEP file before Open"); return; }
        const auto path = QDir(directory_).absoluteFilePath(name);
        if (QFileInfo(path).isDir()) { setDirectory(path); return; }
        if (QFileInfo(path).absoluteFilePath() != selectedFile_) onFileSelected(path);
        if (!recognitionReady_) return;
        const auto error = commitHandler_ ? commitHandler_() : QString("Import commit adapter unavailable");
        if(error.isEmpty())accept();
        else showSourceError(error);
    });
    connect(cancelBtn_, &QPushButton::clicked, this, &QDialog::reject);

    // Connect extension direction radio buttons
    connect(extAuto_, &QRadioButton::toggled, this, &ImportDialog::onExtensionDirectionChanged);
    connect(extX_, &QRadioButton::toggled, this, &ImportDialog::onExtensionDirectionChanged);
    connect(extY_, &QRadioButton::toggled, this, &ImportDialog::onExtensionDirectionChanged);
    connect(extZ_, &QRadioButton::toggled, this, &ImportDialog::onExtensionDirectionChanged);
    connect(extManual_, &QRadioButton::toggled, this, &ImportDialog::onExtensionDirectionChanged);
}

void ImportDialog::setupFileBrowser() {
    fileBrowserWidget_ = new QWidget(this);
    fileBrowserWidget_->setObjectName("importFileBrowser");
    fileBrowserWidget_->setGeometry(1, 65, 567, 639);
    fileList_ = new QTreeWidget(fileBrowserWidget_);
    fileList_->setObjectName("importFileList");
    fileList_->setGeometry(104, 0, 458, 573);
    fileList_->setColumnCount(2);
    fileList_->setHeaderLabels({"Name", "Type"});
    fileList_->setRootIsDecorated(false);
    fileList_->setSelectionMode(QAbstractItemView::SingleSelection);
    fileList_->header()->setStretchLastSection(false);
    fileList_->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    fileList_->header()->setSectionResizeMode(1, QHeaderView::Fixed);
    fileList_->setColumnWidth(1, 60);
    fileList_->setStyleSheet("QTreeWidget {background:white;border:1px solid #ddd;} "
                             "QTreeWidget::item:selected {background:#cee8ff;color:#163b65;} "
                             "QHeaderView::section {background:white;border:0;border-bottom:1px solid #ddd;padding:5px;}");

    auto* navigation = new QListWidget(fileBrowserWidget_);
    navigation->setObjectName("importNavigation");
    navigation->setGeometry(0, 0, 98, 573);
    navigation->setFrameShape(QFrame::NoFrame);
    navigation->addItems({"Quick access", "Desktop", "Libraries", "This PC"});
    navigation->setStyleSheet("QListWidget {background:#f5f5f5;border:0;color:#234b80;} "
                              "QListWidget::item {height:68px;}");
    connect(navigation, &QListWidget::currentRowChanged, this, [this](int row) {
        const QStringList paths {QDir::homePath(),
            QStandardPaths::writableLocation(QStandardPaths::DesktopLocation),
            QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), QDir::rootPath()};
        if (row >= 0 && row < paths.size()) setDirectory(paths[row]);
    });

    fileFooter_ = new QWidget(fileBrowserWidget_);
    fileFooter_->setObjectName("importFileFooter");
    fileFooter_->setGeometry(98, 573, 464, 66);
    auto *nameLabel = new QLabel("File name:", fileFooter_);
    nameLabel->setGeometry(0, 8, 91, 23);
    auto *typeLabel = new QLabel("Files of type:", fileFooter_);
    typeLabel->setGeometry(0, 37, 91, 23);
    filePathEdit_ = new QLineEdit(fileFooter_);
    filePathEdit_->setObjectName("importFileName");
    filePathEdit_->setPlaceholderText("Select a STEP file...");
    filePathEdit_->setGeometry(100, 8, 282, 23);
    fileTypeCombo_ = new QComboBox(fileFooter_);
    fileTypeCombo_->setObjectName("importFileType");
    fileTypeCombo_->addItem("All files");
    fileTypeCombo_->addItem("STEP files (*.step *.stp)");
    fileTypeCombo_->addItem("TubeKit part files (*.eedf *.modelpart)");
    fileTypeCombo_->setGeometry(100, 37, 282, 23);
    connect(fileTypeCombo_, &QComboBox::currentIndexChanged, this, [this] {
        selectedFile_.clear(); filePathEdit_->clear(); clearRecognition(); errorLabel_->hide(); refreshFiles();
    });
    okBtn_ = new QPushButton("Open", fileFooter_);
    okBtn_->setObjectName("importOpen");
    okBtn_->setGeometry(391, 8, 73, 23);
    okBtn_->setStyleSheet("border:1px solid #347bc5;background:#e5f0fc;");
    cancelBtn_ = new QPushButton("Cancel", fileFooter_);
    cancelBtn_->setObjectName("importCancel");
    cancelBtn_->setGeometry(391, 37, 73, 23);
    // Enter in Look in or File name stages navigation/recognition, never commits.
    okBtn_->setAutoDefault(false); cancelBtn_->setAutoDefault(false);
    connect(filePathEdit_, &QLineEdit::returnPressed, this, [this] {
        const auto path = QDir(directory_).absoluteFilePath(filePathEdit_->text().trimmed());
        if (QFileInfo(path).isDir()) setDirectory(path); else onFileSelected(path);
    });
}

void ImportDialog::setupPreviewPanel() {
    previewPanel_ = new QWidget(this);
    previewPanel_->setObjectName("importPreviewPanel");
    previewPanel_->setGeometry(569, 65, 464, 639);
    previewPanel_->setStyleSheet("background:white;");

    previewCheckbox_ = new QCheckBox("Preview", this);
    previewCheckbox_->setObjectName("importPreview");
    previewCheckbox_->setChecked(true);
    previewCheckbox_->setGeometry(951, 36, 78, 23);

    errorLabel_=new QLabel(previewPanel_);errorLabel_->setObjectName("importSourceError");
    errorLabel_->setGeometry(0, 0, 464, 42);
    errorLabel_->setWordWrap(true);errorLabel_->setStyleSheet("color:#b42318;background:#f0f0f0;padding:3px;");errorLabel_->hide();

    previewViewer_ = new TubeViewerWidget(previewPanel_);
    previewViewer_->setObjectName("importPreviewViewer");
    previewViewer_->setBackgroundColor(Qt::white);
    previewViewer_->setShowTubeInfo(false);
    previewViewer_->setShowFeatureLabels(false);
    // Keep the recognition line outside the native OCCT child surface, so a
    // failed source cannot be hidden by its previous framebuffer.
    previewViewer_->setGeometry(0, 42, 464, 506);
    // OCCT owns a native PaintOnScreen surface. Hiding it alone can expose the
    // main viewport through an unpainted native-parent area on Windows.
    previewBlank_ = new QWidget(previewPanel_);
    previewBlank_->setObjectName("importPreviewBlank");
    previewBlank_->setGeometry(previewViewer_->geometry());
    previewBlank_->setAttribute(Qt::WA_NativeWindow);
    previewBlank_->setAutoFillBackground(true);
    auto blankPalette = previewBlank_->palette();
    blankPalette.setColor(QPalette::Window, Qt::white);
    previewBlank_->setPalette(blankPalette);
    previewBlank_->hide();

    setupOptionsPanel();
    optionsGroupBox_->setParent(previewPanel_);
    optionsGroupBox_->setGeometry(0, 548, 464, 91);
    errorLabel_->raise();
}

void ImportDialog::setupOptionsPanel() {
    optionsGroupBox_ = new QGroupBox(this);
    optionsGroupBox_->setObjectName("importOptions");
    optionsGroupBox_->setStyleSheet("QGroupBox {background:#f0f0f0;border:0;} "
        "QLabel,QCheckBox,QRadioButton {background:transparent;} "
        "QCheckBox:disabled,QRadioButton:disabled,QDoubleSpinBox:disabled {color:#888;}");
    auto *extension = new QLabel("Tube extension", optionsGroupBox_);
    extension->setGeometry(3, 1, 99, 20);
    extAuto_ = new QRadioButton("Auto", optionsGroupBox_);
    extX_ = new QRadioButton("X", optionsGroupBox_);
    extY_ = new QRadioButton("Y", optionsGroupBox_);
    extZ_ = new QRadioButton("Z", optionsGroupBox_);
    extManual_ = new QRadioButton("Manual", optionsGroupBox_);
    extManual_->setObjectName("importManualAxis");
    extAuto_->setGeometry(96, 1, 49, 20);
    extX_->setGeometry(145, 1, 32, 20);
    extY_->setGeometry(177, 1, 32, 20);
    extZ_->setGeometry(209, 1, 32, 20);
    extManual_->setGeometry(241, 1, 78, 20);
    extAuto_->setChecked(true);
    profileSteelCheck_ = new QCheckBox("Profile / section steel", optionsGroupBox_);
    profileSteelCheck_->setObjectName("importProfileSteel");
    profileSteelCheck_->setGeometry(3, 23, 154, 20);
    auto *inLabel = new QLabel("Lead-in", optionsGroupBox_); inLabel->setGeometry(158, 23, 44, 20);
    leadInSpin_ = new QDoubleSpinBox(optionsGroupBox_);
    leadInSpin_->setRange(0.0, 100.0);
    leadInSpin_->setValue(0.0);
    leadInSpin_->setGeometry(202, 23, 47, 20);
    leadInSpin_->setButtonSymbols(QAbstractSpinBox::NoButtons);
    auto *inUnit = new QLabel("mm", optionsGroupBox_); inUnit->setGeometry(252, 23, 25, 20);
    auto *outLabel = new QLabel("Lead-out", optionsGroupBox_); outLabel->setGeometry(282, 23, 50, 20);
    leadOutSpin_ = new QDoubleSpinBox(optionsGroupBox_);
    leadOutSpin_->setRange(0.0, 100.0);
    leadOutSpin_->setValue(0.0);
    leadOutSpin_->setGeometry(333, 23, 47, 20);
    leadOutSpin_->setButtonSymbols(QAbstractSpinBox::NoButtons);
    auto *outUnit = new QLabel("mm", optionsGroupBox_); outUnit->setGeometry(383, 23, 25, 20);
    nestedHoleCheck_ = new QCheckBox("Nested hole recognition", optionsGroupBox_);
    nestedHoleCheck_->setObjectName("importNestedHole");
    nestedHoleCheck_->setGeometry(3, 46, 170, 20);
    onlyOuterWallCheck_ = new QCheckBox("Only recognize outer wall", optionsGroupBox_);
    onlyOuterWallCheck_->setObjectName("importOnlyOuterWall");
    onlyOuterWallCheck_->setGeometry(177, 46, 215, 20);
    auto *mapping = new QLabel("Layer mapping", optionsGroupBox_); mapping->setGeometry(3, 68, 91, 20);
    markingLayerCheck_ = new QCheckBox("Identify marking layer", optionsGroupBox_);
    markingLayerCheck_->setObjectName("importMarkingLayer");
    markingLayerCheck_->setGeometry(96, 68, 245, 20);
    connect(profileSteelCheck_, &QCheckBox::toggled, this, [this](bool steelOn) {
        for (auto *control : {nestedHoleCheck_, onlyOuterWallCheck_, markingLayerCheck_}) {
            control->setEnabled(!steelOn);
        }
        updatePreview();
    });
    for (auto *control : {nestedHoleCheck_, onlyOuterWallCheck_, markingLayerCheck_}) {
        control->setEnabled(true);
        connect(control, &QCheckBox::toggled, this, [this] { updatePreview(); });
    }
    for(auto *spin : {leadInSpin_,leadOutSpin_}) {
        spin->setEnabled(false);spin->setToolTip("Lead is a separate explicit Craft operation");
    }
    manualPrevious_=new QPushButton("<",optionsGroupBox_);manualNext_=new QPushButton(">",optionsGroupBox_);
    manualPrevious_->setObjectName("importManualPrevious");manualNext_->setObjectName("importManualNext");
    manualPrevious_->setGeometry(319,1,23,20);manualNext_->setGeometry(345,1,23,20);
    manualPrevious_->setAutoDefault(false);manualNext_->setAutoDefault(false);
    manualPrevious_->setEnabled(false);manualNext_->setEnabled(false);
    const auto cycle=[this](int delta) {
      if(!extManual_->isChecked()||manualAxisCount_<1)return;
      manualAxisIndex_=(manualAxisIndex_+delta+manualAxisCount_)%manualAxisCount_;updatePreview();
    };
    connect(manualPrevious_,&QPushButton::clicked,this,[cycle]{cycle(-1);});
    connect(manualNext_,&QPushButton::clicked,this,[cycle]{cycle(1);});
}

void ImportDialog::setDirectory(const QString& path) {
    const QFileInfo directory(QDir(directory_.isEmpty() ? QDir::homePath() : directory_).absoluteFilePath(path));
    if (!directory.isDir() || !directory.isReadable()) {
        selectedFile_.clear(); filePathEdit_->clear(); clearRecognition();
        showSourceError("Directory is unavailable"); return;
    }
    directory_ = directory.absoluteFilePath();
    directoryEdit_->setText(QDir::toNativeSeparators(directory_));
    selectedFile_.clear(); filePathEdit_->clear(); clearRecognition(); errorLabel_->hide();
    refreshFiles();
}

void ImportDialog::refreshFiles() {
    fileList_->clear();
    const QDir dir(directory_);
    auto entries = dir.entryInfoList(QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot,
                                    QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    if (!dir.isRoot()) {
        auto *up = new QTreeWidgetItem(fileList_, {"..", "Folder"});
        up->setData(0, Qt::UserRole, dir.absoluteFilePath(".."));
    }
    for (const auto &entry : entries) {
        const auto suffix = entry.suffix().toLower();
        if (fileTypeCombo_->currentIndex() == 1 && !entry.isDir() && suffix != "step" && suffix != "stp") continue;
        if (fileTypeCombo_->currentIndex() == 2 && !entry.isDir() && suffix != "eedf" && suffix != "modelpart") continue;
        const QString typeLabel = entry.isDir() ? "Folder" :
            (suffix == "step" || suffix == "stp") ? "STEP file" :
            (suffix == "eedf" || suffix == "modelpart") ? "Part file" : "File";
        auto *item = new QTreeWidgetItem(fileList_, {entry.fileName(), typeLabel});
        item->setData(0, Qt::UserRole, entry.absoluteFilePath());
    }
}

void ImportDialog::clearRecognition() {
    recognitionReady_ = false;
    currentProfile_ = TubeProfile{}; currentFeatures_ = FeatureList{};
    previewViewer_->clearAll();
    manualPrevious_->setEnabled(false);manualNext_->setEnabled(false);
}

void ImportDialog::showSourceError(const QString& error) {
    errorLabel_->setText(error); errorLabel_->show(); errorLabel_->raise();
}

void ImportDialog::onFileSelected(const QString& path) {
    const QFileInfo file(path);
    if (file.absolutePath()!=directory_ && QFileInfo(file.absolutePath()).isDir()) setDirectory(file.absolutePath());
    const auto absolute=QFileInfo(path).absoluteFilePath();
    if(selectedFile_!=absolute)manualAxisIndex_=0;
    selectedFile_ = absolute;
    filePathEdit_->setText(QDir(directory_).relativeFilePath(selectedFile_));
    const QSignalBlocker blockSelection(fileList_);
    for (int i=0;i<fileList_->topLevelItemCount();++i) {
        auto *item=fileList_->topLevelItem(i);
        if(item->data(0,Qt::UserRole).toString()==selectedFile_) {fileList_->setCurrentItem(item);break;}
    }
    updatePreview();

    emit fileSelected(path);
}

void ImportDialog::onPreviewToggled(bool enabled) {
    previewViewer_->setVisible(enabled);
    previewBlank_->setVisible(!enabled);
    if (!enabled) previewBlank_->raise();
}

void ImportDialog::onExtensionDirectionChanged() {
    if (auto *radio = qobject_cast<QRadioButton*>(sender()); radio && !radio->isChecked()) return;
    // Re-run recognition with new direction and update preview
    updatePreview();
}

void ImportDialog::updatePreview() {
    clearRecognition(); errorLabel_->hide();
    if (selectedFile_.isEmpty()) return;
    const QFileInfo file(selectedFile_);
    if (!file.isFile() || !file.isReadable()) { showSourceError("Selected file is unavailable"); return; }
    const bool isStep = (file.suffix().compare("step", Qt::CaseInsensitive) == 0 ||
                         file.suffix().compare("stp", Qt::CaseInsensitive) == 0);
    const bool isEedf = (file.suffix().compare("eedf", Qt::CaseInsensitive) == 0 ||
                         file.suffix().compare("modelpart", Qt::CaseInsensitive) == 0);
    if (!isStep && !isEedf) {
        showSourceError("Unsupported source format: this reader accepts STEP/STP or project .eedf/.modelpart");
        return;
    }

    if (isEedf) {
        QFile in(selectedFile_);
        if (!in.open(QIODevice::ReadOnly)) { showSourceError("Cannot open part file"); return; }
        const QByteArray bytes = in.readAll();
        const QByteArray trimmed = bytes.trimmed();
        if (trimmed.isEmpty() || trimmed.front() != '{') {
            showSourceError("BY_DESIGN_4AXIS: Proprietary OEM binary .eedf is unsupported; use STEP or project .eedf/.modelpart");
            return;
        }
        PartDrawSpec spec;
        std::string decodeErr;
        if (!io::readSmartDrawEedf(bytes.toStdString(), &spec, &decodeErr)) {
            showSourceError(QString::fromStdString(
                decodeErr.empty() ? "BY_DESIGN_4AXIS: Unsupported .eedf format" : decodeErr));
            return;
        }
        try {
            spec.authoredInSmartDraw = true;
            auto builder = GeometryFactory::createPartBuilder();
            auto analyzer = GeometryFactory::createTubeAnalyzer();
            auto extracted = builder->buildAndExtractSmartDraw(spec, 0.0, *analyzer);
            if (extracted.isErr()) {
                showSourceError(QString::fromStdString(extracted.error()));
                return;
            }
            previewViewer_->setShowTube(true);
            previewViewer_->displayAnalyzerShape(*analyzer);
            currentProfile_ = extracted.value().effectiveProfile;
            currentFeatures_ = std::move(extracted.value().features);
            recognitionReady_ = true;
            previewViewer_->displayFeatureBoundaries(currentFeatures_);
        } catch (const std::exception &e) {
            showSourceError(QString::fromUtf8(e.what()));
        }
        return;
    }

    // Run STEP import + recognition
    const ImportOptions activeOpts = options();
    auto stepReader = GeometryFactory::createStepReader();
    auto analyzer = GeometryFactory::createTubeAnalyzer();

    StepImportStage importStage;
    auto importResult = importStage.execute(selectedFile_.toStdWString(), *stepReader, *analyzer, activeOpts);
    manualAxisCount_=static_cast<int>(analyzer->candidateAxes().size());
    manualPrevious_->setEnabled(extManual_->isChecked()&&manualAxisCount_>1);
    manualNext_->setEnabled(extManual_->isChecked()&&manualAxisCount_>1);

    if (!importResult.success) {
        showSourceError(QString::fromStdString(importResult.errorMessage)); return;
    }

    // Section recognition is useful even when cut-feature recognition has no
    // supported contours. Show this selected source, but keep Open uncommittable.
    previewViewer_->setShowTube(true);
    previewViewer_->displayAnalyzerShape(*analyzer);

    // Run recognition to extract features (cut paths)
    RecognitionStage recogStage;
    auto recogResult = importResult.profile.isOpenProfile()?RecognitionOutput{}:recogStage.execute(*analyzer, importResult.profile, activeOpts);
    if(importResult.profile.isOpenProfile()) {
        const auto open=analyzer->openProfileGeometry(importResult.profile);
        if(open.isErr()){showSourceError(QString::fromStdString(open.error()));return;}
        recogResult.success=true;recogResult.features=open.value().features;
    }
    if (!recogResult.success) { showSourceError(QString::fromStdString(recogResult.errorMessage)); return; }
    currentProfile_ = importResult.profile;
    currentFeatures_ = std::move(recogResult.features);
    recognitionReady_ = true;
    previewViewer_->displayFeatureBoundaries(currentFeatures_);
}

QString ImportDialog::selectedFilePath() const {
    return selectedFile_;
}

ImportOptions ImportDialog::options() const {
    ImportOptions opts;

    // Extension direction
    if (extX_->isChecked()) opts.extensionDirection = ImportOptions::ExtensionDirection::X;
    else if (extY_->isChecked()) opts.extensionDirection = ImportOptions::ExtensionDirection::Y;
    else if (extZ_->isChecked()) opts.extensionDirection = ImportOptions::ExtensionDirection::Z;
    else if (extManual_->isChecked()) opts.extensionDirection = ImportOptions::ExtensionDirection::Manual;
    else opts.extensionDirection = ImportOptions::ExtensionDirection::Auto;

    // Options
    opts.isProfileSteel = profileSteelCheck_->isChecked();
    opts.leadInLength = leadInSpin_->value();
    opts.leadOutLength = leadOutSpin_->value();
    opts.nestedHoleRecognition = !opts.isProfileSteel && nestedHoleCheck_->isChecked();
    opts.onlyOuterWall = !opts.isProfileSteel && onlyOuterWallCheck_->isChecked();
    opts.identifyMarkingLayer = !opts.isProfileSteel && !opts.onlyOuterWall && markingLayerCheck_->isChecked();
    opts.previewEnabled = previewCheckbox_->isChecked();
    opts.manualAxisIndex = manualAxisIndex_;

    return opts;
}

} // namespace ltc
