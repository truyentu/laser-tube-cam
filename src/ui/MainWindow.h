#pragma once

#include "AnimationController.h"
#include "DocumentController.h"
#include "IndustrialHmiTheme.h"
#include "FeatureTreeWidget.h"
#include "LayerPanelWidget.h"
#include "LogWidget.h"
#include "NestingResultsWidget.h"
#include "ParamsPanel.h"
#include "PartsListWidget.h"
#include "RibbonToolbar.h"
#include "PartCorrectionFlow.h"
#include "SimulationTrajectory.h"
#include "dialogs/PartCorrectionDialogs.h"
#include "TubeViewerWidget.h"
#include <QAction>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QPointer>
#include <QShortcut>
#include <QSlider>
#include <QTimer>
#include <QTabWidget>
#include <QToolButton>
#include <vector>
#ifdef LTC_ENABLE_MACHINE_MODE
#include "AlarmBar.h"
#include "LinuxCncComm.h"
#include "MachineControlPanel.h"
#include "MachineStatusBar.h"
#endif

namespace ltc {
class ProjectSessionFlow;
class PlacementStripWidget;
class PartCorrectionDialog;
class PartCorrectionSelectionStrip;
class PartCorrectionPalette;
struct ViewInventory;

class MainWindow : public QMainWindow {
    Q_OBJECT

  public:
    explicit MainWindow(QWidget *parent = nullptr);
    // Opt-in presentation evidence only; never called by normal startup.
    void prepareReviewCapture(const QString &state);
    void refreshWave2BDiagnostic();
    void openWave2BResultSort(const QString &resultId);
    void openWave2BFaceSort(const QString &resultId);
    void openWave3AAddMenu();
    void applyUiLanguage(UiLanguage lang);
    UiLanguage uiLanguage() const { return uiLanguage_; }
    bool handleDroppedFilePaths(const QStringList &filePaths, QString *errorOut = nullptr);
    void setViewportFullscreen(bool enabled);
    bool isViewportFullscreen() const { return viewportFullscreen_; }

  public slots:
    void onCreateWrappingPart();
    void onCreateDrawPart();
    void onEditDrawnPart(const QString &partId);
    void onCreateRailingPart();
    void onCreateQuickPart();
    void onCreateStairRailing();
    void onOpenTwoDEditing();

  protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

  private slots:
    void onOpenDxf();
    void onOpenStep();
    void onAddPart();
    void showAuthoringScopeNotice(const QString &branchName = QString());
    void onCreateStandardPart();
    void onGenerate();
    void onExport();
    void onLegacyExport();
#ifdef LTC_ENABLE_MACHINE_MODE
    void onConnectMachine();
    void toggleMachineMode();
#endif

  private:
    void setupUi();
    void setupMenuBar();
    void setupRibbonToolbar();
    void setupViewTools();
    void setupManualMerge();
    void beginManualMerge();
    void pickManualMerge(const QString&,const QString&,Qt::KeyboardModifiers);
    void updateManualMerge();
    void exitManualMerge(bool restore=true,bool committed=false);
    void commitManualMerge();
    void openMergeContextMenu(const QPoint&);
    bool filterManualMergeEvent(QObject*,QEvent*);
    void refreshViewTools();
    bool applyViewKeys(const ViewInventory&,const std::set<std::string>&,QString*);
    void setupCenterPanel();
    void setupPartsListPanel();
    void setupLayerPanel();
    void setupNestingPanel();
    void setupAnimationPanel();
    void applyViewportChromeStyle(bool lightViewport);
#ifdef LTC_ENABLE_MACHINE_MODE
    void setupMachineWidgets();
#endif
    void setupControllerConnections();
    void setupCraftPicking();
    void beginCraftPicking(CraftOperation);
    void beginTwoPointCraftPick(CraftPickMode mode, double maxDistanceMm = 10.0, double widthMm = 1.0);
    void refreshCraftPickContext();
    void beginPartCorrection(PartCorrectionOperation);
    void refreshPartCorrectionAvailability();
    void updateStatus();
    void refreshLayerBindings();
    void openProjectLayers();
    void openUserParaConfig();
    void openCuttingHeadPara();
    void openAboutTubekit();
    void openQuotationConfig();
    void syncSystemConfigPresentation();
    void openAssignLayer();
    void openResultExport(const QString &currentId);
    void openCurrentResultExport(const QString &currentId);
    void openReports(bool quotation=false);
    void openResultSortMenu(const QString &resultId);
    void openFaceSort(const QString &resultId);
    void appendLog(const QString &msg);
    void refreshViewport(bool preserveCamera = false);
    void refreshResultViewport();
    void onPipelineComplete(bool success, const QStringList &warnings);
    void configureResultPlayback();
    void stopResultPlayback(bool resetPosition);
    void updateResultReviewMarker(bool redraw = true);
    void updateDynamicSimFrame(double exactPct);
    void triggerWorkspaceSimulation();
    void beginManualSort(const QString &resultId);
    void finishManualSort(bool commit);
    void pickResultContour(const QString &resultId, const QString &contourId);

    // Controller (owns document + pipeline)
    DocumentController *controller_ = nullptr;
    ProjectSessionFlow *sessionFlow_ = nullptr;
    std::uint64_t displayedGeneration_ = 1;
    std::shared_ptr<const CamPathScene> displayedCamScene_;
    QString displayedSourceFallbackKey_;

    // Widgets — CAM mode (new TubeKit-inspired)
    RibbonToolbar *ribbonToolbar_ = nullptr;
    PartCorrectionFlow *partCorrectionFlow_ = nullptr;
    QPointer<PartCorrectionDialog> partCorrectionDialog_;
    QPointer<PartCorrectionSelectionStrip> partCorrectionSelectionStrip_;
    QPointer<PartCorrectionPalette> partCorrectionPalette_;
    PartsListWidget *partsListWidget_ = nullptr;
    LayerPanelWidget *layerPanel_ = nullptr;
    NestingResultsWidget *nestingResults_ = nullptr;
    QDockWidget *partsListDock_ = nullptr;
    QDockWidget *layerDock_ = nullptr;
    QDockWidget *nestingDock_ = nullptr;

    // Widgets — kept hidden (internal use for params)
    ParamsPanel *paramsPanel_ = nullptr;

    // Widgets — shared
    LogWidget *logWidget_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QLabel *statusUnitsLabel_ = nullptr;
    QToolButton *statusLangToggleBtn_ = nullptr;
    QToolButton *statusUnitToggleBtn_ = nullptr;
    UiLanguage uiLanguage_ = UiLanguage::English;
    QToolButton *qatUndoButton_ = nullptr;
    QToolButton *qatRedoButton_ = nullptr;
    QToolButton *qatSettingsButton_ = nullptr;
    TubeViewerWidget *viewer_ = nullptr;
    QWidget *shell_ = nullptr;
    QWidget *titleBar_ = nullptr;
    QWidget *workspace_ = nullptr;
    QWidget *center_ = nullptr;
    QWidget *viewportRegion_ = nullptr;
    QWidget *bottomPanes_ = nullptr;
    QWidget *statusBarWidget_ = nullptr;
    QWidget *libraryFooter_ = nullptr;
    QLabel *projectState_ = nullptr;
    bool viewportFullscreen_ = false;
    bool preFullscreenMaximized_ = false;
    bool preFullscreenCompanionToolBarVisible_ = false;
    QRect preFullscreenGeometry_;

    // Task 2.3: Select dropdown in status bar
    QToolButton *selectButton_ = nullptr;

    // Task 5.1: Sort dropdown in status bar
    QToolButton *sortButton_ = nullptr;

    // Display dropdown toggles (dùng chung giữa View menu và ribbon)
    QAction *showTubeBodyAction_ = nullptr;
    QAction *showOriginAxesAction_ = nullptr;
    QAction *showFeatureLabelsAction_ = nullptr; // Serial number

    // Widgets — Machine mode
#ifdef LTC_ENABLE_MACHINE_MODE
    LinuxCncComm *linuxCnc_ = nullptr;
    MachineControlPanel *machinePanel_ = nullptr;
    MachineStatusBar *machineStatusBar_ = nullptr;
    AlarmBar *alarmBar_ = nullptr;
    QDockWidget *machinePanelDock_ = nullptr;
    bool machineMode_ = false;
#endif
    bool autoGenerateEnabled_ = false;
    bool layerReviewCapture_ = false;
    bool viewportResultMode_ = false;
    QString displayedResultKey_;

    // Animation
    AnimationController *animController_ = nullptr;
    QWidget *animToolbar_ = nullptr;
    PlacementStripWidget *placementStrip_ = nullptr;
    QPushButton *playBtn_ = nullptr;
    QPushButton *stopBtn_ = nullptr;
    QSlider *speedSlider_ = nullptr;
    QSlider *progressSlider_ = nullptr;
    QLabel *animStatus_ = nullptr;
    QTimer resultPlaybackTimer_;
    QElapsedTimer simFrameClock_;
    SimTrajectory4Axis activeSimTrajectory_{};
    double simExactPct_ = 0.0;
    double simSliderSyncAccumSec_ = 0.0;
    bool simInternalSliderUpdate_ = false;
    int lastSimStatusPct_ = -1;
    bool partSimMode_ = false;
    bool lastLoggedSimCollision_ = false;
    QString simTrajectoryKey_;
    bool resultPlaybackMode_ = false;
    QString resultPlaybackResultId_;
    std::vector<std::string> resultPlaybackOrder_;
    std::vector<std::string> resultPlaybackAllOrder_;
    std::set<std::string> resultContourSelection_;
    std::uint64_t resultPlaybackGeneration_ = 0;
    int resultPlaybackIndex_ = 0;
    QWidget *manualSortBar_ = nullptr;
    QLabel *manualSortStatus_ = nullptr;
    bool manualSortActive_ = false;
    bool manualMergeActive_ = false;
    LayerToken manualMergeToken_;
    QString manualMergeResultId_;
    std::vector<std::string> manualMergeOrder_,manualMergeRange_;
    int manualMergeAnchor_ = -1;
    bool manualMergeHasEnd_ = false;
    std::set<std::string> manualMergePriorSelection_;
    std::optional<MergeDraft> manualMergeDraft_;
    QWidget *manualMergeBar_ = nullptr;
    QLabel *manualMergeStatus_ = nullptr,*manualMergeGuidance_ = nullptr,*manualMergeExportWarning_ = nullptr;
    QAction *manualMergeCommit_ = nullptr,*manualMergeUndo_ = nullptr,*manualMergeRedo_ = nullptr;
    std::vector<std::pair<QPointer<QAction>,bool>> manualMergeActionStates_;
    QString manualSortResultId_;
    LayerToken manualSortToken_;
    std::vector<std::string> manualSortOriginal_, manualSortPicks_;

    // Actions
    QAction *generateAction_ = nullptr;
    QAction *connectAction_ = nullptr;
    QPushButton *modeBadge_ = nullptr;
    double pendingBridgeMaxDistanceMm_ = 10.0;
    double pendingBridgeWidthMm_ = 1.0;
    std::optional<DrawTextPlacementDraft> pendingDrawTextDraft_;
};

} // namespace ltc
