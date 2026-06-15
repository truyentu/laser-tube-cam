#pragma once

#include <QMainWindow>
#include <QTreeWidget>
#include <QPlainTextEdit>
#include <QDoubleSpinBox>
#include <QTabWidget>
#include <QLabel>
#include <core/tube_document.h>
#include <pipeline/PipelineRunner.h>
#include "TubeViewerWidget.h"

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

private:
    void setupUi();
    void setupToolbar();
    void setupFeatureTree();
    void setupCenterPanel();
    void setupParamsPanel();
    void updateFeatureTree();
    void updateStatus();
    void appendLog(const QString& msg);

    // Document
    TubeDocument doc_;
    PipelineRunner runner_;

    // Widgets
    QTreeWidget* featureTree_ = nullptr;
    QPlainTextEdit* gcodeView_ = nullptr;
    QPlainTextEdit* logView_ = nullptr;
    QTabWidget* centerTabs_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    TubeViewerWidget* viewer_ = nullptr;

    // Params
    QDoubleSpinBox* kerfWidth_ = nullptr;
    QDoubleSpinBox* feedrate_ = nullptr;
    QDoubleSpinBox* power_ = nullptr;
    QDoubleSpinBox* tubeRadius_ = nullptr;
    QDoubleSpinBox* tubeLength_ = nullptr;
};

} // namespace ltc
