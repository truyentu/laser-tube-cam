#pragma once

#include <QMainWindow>
#include <QTabWidget>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QShortcut>
#include <QDockWidget>
#include "TubeViewerWidget.h"
#include "AnimationController.h"
#include "DocumentController.h"
#include "FeatureTreeWidget.h"
#include "ParamsPanel.h"
#include "LogWidget.h"
#include "LinuxCncComm.h"
#include "MachineStatusBar.h"
#include "MachineControlPanel.h"
#include "AlarmBar.h"

namespace ltc {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onOpenDxf();
    void onOpenStep();
    void onGenerate();
    void onExport();
    void onConnectMachine();
    void toggleMachineMode();

private:
    void setupUi();
    void setupMenuBar();
    void setupToolbar();
    void setupFeatureTree();
    void setupCenterPanel();
    void setupParamsPanel();
    void setupAnimationPanel();
    void setupMachineWidgets();
    void setupControllerConnections();
    void updateFeatureTree();
    void updateStatus();
    void appendLog(const QString& msg);
    void refreshViewport();
    void onPipelineComplete(bool success, const QStringList& warnings);

    // Controller (owns document + pipeline)
    DocumentController* controller_ = nullptr;

    // Widgets — CAM mode
    FeatureTreeWidget* featureTree_ = nullptr;
    ParamsPanel* paramsPanel_ = nullptr;
    QDockWidget* featureTreeDock_ = nullptr;
    QDockWidget* paramsDock_ = nullptr;

    // Widgets — shared
    LogWidget* logWidget_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    TubeViewerWidget* viewer_ = nullptr;

    // Widgets — Machine mode
    LinuxCncComm* linuxCnc_ = nullptr;
    MachineControlPanel* machinePanel_ = nullptr;
    MachineStatusBar* machineStatusBar_ = nullptr;
    AlarmBar* alarmBar_ = nullptr;
    QDockWidget* machinePanelDock_ = nullptr;
    bool machineMode_ = false;

    // Animation
    AnimationController* animController_ = nullptr;
    QToolBar* animToolbar_ = nullptr;
    QPushButton* playBtn_ = nullptr;
    QPushButton* stopBtn_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QSlider* progressSlider_ = nullptr;
    QLabel* animStatus_ = nullptr;

    // Actions
    QAction* generateAction_ = nullptr;
    QAction* connectAction_ = nullptr;
    QPushButton* modeBadge_ = nullptr;
};

} // namespace ltc
