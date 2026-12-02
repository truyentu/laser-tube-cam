#pragma once

#include <QDialog>
#include <core/cam_part.h>
#include <core/cut_feature.h>
#include <core/tube_profile.h>
#include <set>
#include <string>
#include <utility>
#include <vector>

class QAction;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QShowEvent;
class QToolButton;
class QWidget;

namespace ltc {

class DocumentController;
class TubeViewerWidget;
class UnfoldedTwoDCanvas;

class TwoDEditingDialog : public QDialog {
    Q_OBJECT

public:
    explicit TwoDEditingDialog(DocumentController &controller, QWidget *parent = nullptr);
    ~TwoDEditingDialog() override;

    enum class ToolMode {
        Select,
        Measure,
        Line,
        Rectangle,
        Circle,
        Polyline
    };

    // Programmatic API for deterministic unit / E2E tests & UI actions
    void setToolMode(ToolMode mode);
    ToolMode toolMode() const { return toolMode_; }

    void addLineContour(Vec2 p0, Vec2 p1, int layerSlot = 8);
    void addRectContour(Vec2 cornerA, Vec2 cornerB, int layerSlot = 1);
    void addCircleContour(Vec2 center, double radiusMm, int layerSlot = 1);
    void addPolylineContour(const std::vector<Vec2> &pts, bool closed, int layerSlot = 8);

    void selectEditContour(int editIdx, bool append = false);
    bool deleteSelectedContours();
    bool applySizeToSelected(double newWidthXMm, double newHeightSMm);
    bool applyArrayToSelected(int countX, int countY, double pitchXMm, double pitchYMm);
    bool applyMirrorToSelected(bool mirrorAlongX);
    bool applyRotateToSelected(double angleDeg);
    bool applyTranslateToSelected(double dxMm, double dsMm);
    bool assignSelectedToLayer(int layerSlot);

    void editorUndo();
    void editorRedo();
    bool canEditorUndo() const { return !undoStack_.empty(); }
    bool canEditorRedo() const { return !redoStack_.empty(); }

    bool saveAndClose(QString *errorOut = nullptr);
    bool importDxfFromPath(const QString &path, QString *errorOut = nullptr);
    std::size_t editContourCount() const { return edits_.size(); }
    const std::vector<CamTwoDContour> &editContours() const { return edits_; }
    TubeViewerWidget *previewViewer() const { return previewViewer_; }

protected:
    void showEvent(QShowEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    friend class UnfoldedTwoDCanvas;

    struct EditorSnapshot {
        std::vector<CamTwoDContour> edits;
        std::vector<std::pair<std::string, std::string>> baseLayerOverrides;
    };

    void setupUi();
    void loadActivePart();
    void pushEditorUndo();
    void updateUndoRedoButtons();
    void refreshAllViews();
    void appendCommandLog(const QString &line, bool isError = false);

    void openImportDxfInto2D();
    void openSizeDialog();
    void openArrayDialog();
    void openTransformDialog(int initialMode);
    void openPositionSettingsDialog();
    void openSnapSettingsDialog();
    bool reverseSelectedContours();
    bool moveSelectedContourFirstInSort();

    DocumentController &controller_;
    std::string targetPartId_;
    TubeProfile partProfile_;
    double perimeterMm_ = 100.0;
    FeatureList baseFeatures_;
    std::vector<std::pair<std::string, std::string>> baseContourLayers_;

    std::vector<CamTwoDContour> edits_;
    std::vector<std::pair<std::string, std::string>> baseLayerOverrides_;
    std::set<int> selectedEditIndices_;
    std::set<int> selectedBaseIndices_;

    std::vector<EditorSnapshot> undoStack_;
    std::vector<EditorSnapshot> redoStack_;

    ToolMode toolMode_ = ToolMode::Select;
    int activeLayerSlot_ = 1;
    bool snapEnabled_ = true;
    double snapGridMm_ = 1.0;
    bool show2DSerials_ = true;
    bool show2DDirection_ = true;

    // UI widgets
    QPushButton *undoBtn_ = nullptr;
    QPushButton *redoBtn_ = nullptr;
    QToolButton *toolLineBtn_ = nullptr;
    QToolButton *toolRectBtn_ = nullptr;
    QToolButton *toolCircleBtn_ = nullptr;
    QToolButton *toolPolyBtn_ = nullptr;
    QToolButton *measureBtn_ = nullptr;
    QToolButton *transformBtn_ = nullptr;
    QLineEdit *moveStepEdit_ = nullptr;
    QToolButton *completeBtn_ = nullptr;
    std::vector<QPushButton *> layerSwatchBtns_;

    TubeViewerWidget *previewViewer_ = nullptr;
    UnfoldedTwoDCanvas *canvas_ = nullptr;
    QPlainTextEdit *commandLog_ = nullptr;
};

} // namespace ltc
