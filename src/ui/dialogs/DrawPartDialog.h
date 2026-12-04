#pragma once

#include <QDialog>
#include <QString>
#include <core/part_draw_spec.h>
#include <core/system_config.h>
#include <optional>
#include <string>
#include <vector>

class QAction;
class QCheckBox;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QMenu;
class QPushButton;
class QScrollArea;
class QShowEvent;
class QSpinBox;
class QStackedWidget;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;
class QVBoxLayout;
class QWidget;

namespace ltc {

class DocumentController;
class TubeViewerWidget;

class DrawPartDialog : public QDialog {
    Q_OBJECT

public:
    explicit DrawPartDialog(DocumentController &controller, QWidget *parent = nullptr);
    DrawPartDialog(DocumentController &controller,
                   const std::string &editPartId,
                   const PartDrawSpec &existingSpec,
                   QWidget *parent = nullptr);
    ~DrawPartDialog() override;

    void beginMainTube(ProfileType type);
    void beginBranchHole(BranchShapeKind shape);
    void beginNestedHoles();
    void editActiveNestedHoles();
    void beginNestedHolesWithItems(const std::vector<SmartNestedHoleItem> &items);
    void beginVGroove(VGrooveKind kind);
    void beginSharpVGroove() { beginVGroove(VGrooveKind::Sharp); }
    void beginPlaneCut();
    void beginArcEnd();

    bool selectTreeFeature(int featureIndex);
    bool copyFeatureAt(int featureIndex);
    bool deleteFeatureAt(int featureIndex);
    bool toggleHideFeatureAt(int featureIndex);

    void editorNew();
    bool saveEedfFile(const QString &filePath, QString *error = nullptr) const;
    bool loadEedfFile(const QString &filePath, QString *error = nullptr);
    void editorUndo();
    void editorRedo();

    bool hasCommittedBase() const { return hasCommittedBase_; }
    const PartDrawSpec &committedSpec() const { return committedSpec_; }
    TubeViewerWidget *previewViewer() const { return previewViewer_; }

protected:
    void showEvent(QShowEvent *event) override;

private:
    enum class EditMode {
        None,
        PendingNewBase,
        EditingBase,
        PendingNewFeature,
        EditingFeature
    };

    struct EditorState {
        bool hasBase = false;
        PartDrawSpec spec;
    };

    struct ParaRow {
        QLabel *label = nullptr;
        QWidget *editor = nullptr;
    };

    void initUi();
    void rebuildResourceTree();
    void updateRibbonState();
    void setParaPage(int pageIndex);
    void resetParaScrollToTop();
    void updateMainTubeRowVisibility(ProfileType type);
    void updateBranchRowVisibility(BranchShapeKind shape);
    void updateBranchArrayRowVisibility();
    void updateVGrooveRowVisibility(VGrooveKind kind);
    void populateMainTubeFields(const TubeProfile &profile);
    void populateFeatureFields(const SmartDrawFeature &feature);
    bool parseMainTubeProfile(TubeProfile &outProfile, QString *error) const;
    bool parseActiveFeature(SmartDrawFeature &outFeature, QString *error) const;
    void refreshLivePreview();
    void refreshDiagram();
    void pushUndoState();
    void onApplyClicked();
    void onConfirmClicked();
    void onQatNewClicked();
    void onQatOpenClicked();
    void onQatSaveClicked();
    void onTreeItemClicked(QTreeWidgetItem *item, int column);
    void onTreeContextMenu(const QPoint &pos);
    int resolveTargetFeatureIndex() const;
    SystemUnitMode activeUnitMode() const;
    bool isRadiusExpression() const;
    QString fmtLinear(double mmVal) const;
    bool parseLinearMm(const QLineEdit *edit, double &outMm) const;
    double computeVGrooveNearHalfSpan() const;
    void syncVGrooveNearStartFromCenter();
    void syncVGrooveCenterFromNearStart();
    bool validateCandidateExtraction(const PartDrawSpec &candidate, QString *error) const;

    DocumentController &controller_;
    std::string editPartId_;
    bool isReEditMode_ = false;
    bool hasCommittedBase_ = false;
    PartDrawSpec committedSpec_;
    int nextFeatureSeq_ = 1;

    EditMode editMode_ = EditMode::None;
    ProfileType activeBaseType_ = ProfileType::Rectangular;
    SmartFeatureKind activeFeatureKind_ = SmartFeatureKind::BranchHole;
    BranchShapeKind activeBranchShape_ = BranchShapeKind::Circle;
    VGrooveKind activeVGrooveKind_ = VGrooveKind::Sharp;
    std::vector<SmartNestedHoleItem> activeNestedHoles_;
    int editingFeatureIndex_ = -1;
    int contextFeatureIndex_ = -1;
    bool suppressLivePreview_ = false;
    bool suppressVGrooveSync_ = false;

    std::vector<EditorState> undoStack_;
    std::vector<EditorState> redoStack_;

    // QAT & Ribbon controls
    QToolButton *qatNewBtn_ = nullptr;
    QToolButton *qatOpenBtn_ = nullptr;
    QToolButton *qatSaveBtn_ = nullptr;
    QToolButton *undoBtn_ = nullptr;
    QToolButton *redoBtn_ = nullptr;

    QToolButton *mainTubeBtn_ = nullptr;
    QToolButton *branchBtn_ = nullptr;
    QToolButton *vGrooveBtn_ = nullptr;
    QToolButton *cutBtn_ = nullptr;
    QToolButton *confirmBtn_ = nullptr;
    QToolButton *viewBtn_ = nullptr;

    QMenu *mainTubeMenu_ = nullptr;
    QMenu *branchMenu_ = nullptr;
    QMenu *vGrooveMenu_ = nullptr;
    QMenu *cutMenu_ = nullptr;
    QMenu *viewMenu_ = nullptr;

    // Left dock
    QTreeWidget *resourceTree_ = nullptr;
    QMenu *treeContextMenu_ = nullptr;
    QAction *treeCopyAction_ = nullptr;
    QAction *treeDeleteAction_ = nullptr;
    QAction *treeToggleHideAction_ = nullptr;

    QFrame *paraPanel_ = nullptr;
    QLabel *paraTitle_ = nullptr;
    QScrollArea *paraScroll_ = nullptr;
    QStackedWidget *paraStack_ = nullptr;
    QLabel *errorLabel_ = nullptr;
    QPushButton *applyBtn_ = nullptr;
    QFrame *diagramCard_ = nullptr;
    QWidget *diagramPreview_ = nullptr;

    // Right 3D viewport
    TubeViewerWidget *previewViewer_ = nullptr;

    // MainTube PropertyGrid inputs
    QComboBox *mainTypeCombo_ = nullptr;
    QVBoxLayout *mainSectionLayout_ = nullptr;
    ParaRow baseDiameterRow_{};
    ParaRow baseWidthRow_{};
    ParaRow baseHeightRow_{};
    ParaRow baseRadiusRow_{};
    ParaRow baseTipRadiusRow_{};
    ParaRow baseFlangeSlopeRow_{};
    ParaRow baseFlangeLenRow_{};
    ParaRow baseWallRow_{};
    ParaRow baseWebRow_{};
    ParaRow baseLengthRow_{};
    QLineEdit *baseDiameterEdit_ = nullptr;
    QLineEdit *baseWidthEdit_ = nullptr;
    QLineEdit *baseHeightEdit_ = nullptr;
    QLineEdit *baseRadiusEdit_ = nullptr;
    QLineEdit *baseTipRadiusEdit_ = nullptr;
    QLineEdit *baseFlangeSlopeEdit_ = nullptr;
    QLineEdit *baseFlangeLenEdit_ = nullptr;
    QLineEdit *baseWallEdit_ = nullptr;
    QLineEdit *baseWebEdit_ = nullptr;
    QLineEdit *baseLengthEdit_ = nullptr;

    // Branch PropertyGrid inputs
    QComboBox *branchTypeCombo_ = nullptr;
    QWidget *branchNestedBar_ = nullptr;
    QPushButton *editNestedHolesBtn_ = nullptr;
    QLabel *nestedHoleSummaryLabel_ = nullptr;
    QWidget *branchSectionHeader_ = nullptr;
    QVBoxLayout *branchSectionLayout_ = nullptr;
    ParaRow branchDiameterRow_{};
    ParaRow branchPolySidesRow_{};
    ParaRow branchPolyRotRow_{};
    ParaRow branchWidthRow_{};
    ParaRow branchHeightRow_{};
    ParaRow branchRadiusRow_{};
    ParaRow branchDepthRow_{};
    ParaRow branchReverseCutRow_{};
    ParaRow branchArrayOffXRow_{};
    ParaRow branchArrayCntXRow_{};
    ParaRow branchArrayOffYRow_{};
    ParaRow branchArrayCntYRow_{};
    ParaRow branchAxialPitchRow_{};
    ParaRow branchAxialCountRow_{};
    ParaRow branchRotaryStepRow_{};
    ParaRow branchRotaryCountRow_{};

    QCheckBox *branchMarkCheck_ = nullptr;
    QCheckBox *branchThroughAllCheck_ = nullptr;
    QLineEdit *branchDepthEdit_ = nullptr;
    QCheckBox *branchReverseCheck_ = nullptr;
    QCheckBox *branchReverseCutCheck_ = nullptr;
    QLineEdit *branchXEdit_ = nullptr;
    QLineEdit *branchYEdit_ = nullptr;
    QLineEdit *branchZEdit_ = nullptr;
    QLineEdit *branchRxEdit_ = nullptr;
    QLineEdit *branchRyEdit_ = nullptr;
    QLineEdit *branchRzEdit_ = nullptr;
    QCheckBox *branchArrayCheck_ = nullptr;
    QCheckBox *branchArrangeXYCheck_ = nullptr;
    QLineEdit *branchArrayOffsetXEdit_ = nullptr;
    QSpinBox *branchArrayCountXSpin_ = nullptr;
    QLineEdit *branchArrayOffsetYEdit_ = nullptr;
    QSpinBox *branchArrayCountYSpin_ = nullptr;
    QSpinBox *branchAxialCountSpin_ = nullptr;
    QLineEdit *branchAxialPitchEdit_ = nullptr;
    QSpinBox *branchRotaryCountSpin_ = nullptr;
    QLineEdit *branchRotaryStepEdit_ = nullptr;
    QLineEdit *branchDiameterEdit_ = nullptr;
    QSpinBox *branchPolySidesSpin_ = nullptr;
    QLineEdit *branchPolyRotEdit_ = nullptr;
    QLineEdit *branchRadiusEdit_ = nullptr;
    QLineEdit *branchWidthEdit_ = nullptr;
    QLineEdit *branchHeightEdit_ = nullptr;

    // V-groove PropertyGrid inputs
    QComboBox *vgrooveTypeCombo_ = nullptr;
    ParaRow vgBendRadiusRow_{};
    ParaRow vgAngleRow_{};
    ParaRow vgKFactorRow_{};
    ParaRow vgDefaultKRow_{};
    ParaRow vgOffsetCutRow_{};
    ParaRow vgFmJointRow_{};
    ParaRow vgBottomCutRow_{};
    ParaRow vgLeftAngleRow_{};
    ParaRow vgRightAngleRow_{};
    ParaRow vgInnerXRow_{};
    ParaRow vgInnerYRow_{};
    ParaRow vgSideWRow_{};
    ParaRow vgSideDRow_{};
    ParaRow vgArcReleaseRow_{};
    ParaRow vgReleaseWRow_{};
    ParaRow vgReleaseHRow_{};
    ParaRow vgChamferRRow_{};
    ParaRow vgNearStartRow_{};

    QCheckBox *vgrooveMarkCheck_ = nullptr;
    QLineEdit *vgrooveBendRadiusEdit_ = nullptr;
    QLineEdit *vgrooveAngleEdit_ = nullptr;
    QLineEdit *vgrooveKFactorEdit_ = nullptr;
    QCheckBox *vgrooveDefaultKCheck_ = nullptr;
    QCheckBox *vgrooveOffsetCutCheck_ = nullptr;
    QCheckBox *vgrooveFmJointCheck_ = nullptr;
    QCheckBox *vgrooveBottomCutCheck_ = nullptr;
    QLineEdit *vgrooveLeftAngleEdit_ = nullptr;
    QLineEdit *vgrooveRightAngleEdit_ = nullptr;
    QLineEdit *vgrooveInnerXEdit_ = nullptr;
    QLineEdit *vgrooveInnerYEdit_ = nullptr;
    QLineEdit *vgrooveSideWEdit_ = nullptr;
    QLineEdit *vgrooveSideDEdit_ = nullptr;
    QCheckBox *vgrooveArcReleaseCheck_ = nullptr;
    QLineEdit *vgrooveReleaseWEdit_ = nullptr;
    QLineEdit *vgrooveReleaseHEdit_ = nullptr;
    QLineEdit *vgrooveChamferREdit_ = nullptr;
    QLineEdit *vgrooveClearanceEdit_ = nullptr;
    QLineEdit *vgrooveXEdit_ = nullptr;
    QLineEdit *vgrooveNearStartEdit_ = nullptr;
    QLineEdit *vgrooveRotEdit_ = nullptr;
    QCheckBox *vgrooveArrayCheck_ = nullptr;
    QLineEdit *vgrooveAxialPitchEdit_ = nullptr;
    QSpinBox *vgrooveAxialCountSpin_ = nullptr;

    // Plane cut PropertyGrid inputs
    QComboBox *planeTypeCombo_ = nullptr;
    QLineEdit *planeXEdit_ = nullptr;
    QLineEdit *planeYEdit_ = nullptr;
    QLineEdit *planeZEdit_ = nullptr;
    QLineEdit *planeRxEdit_ = nullptr;
    QLineEdit *planeRyEdit_ = nullptr;
    QLineEdit *planeRzEdit_ = nullptr;
    QCheckBox *planeCutLeftCheck_ = nullptr;

    // Arc tube top PropertyGrid inputs
    QComboBox *arcTypeCombo_ = nullptr;
    QWidget *arcRightEndRow_ = nullptr;
    QComboBox *arcRightEndCombo_ = nullptr;
    QLineEdit *arcOffsetEdit_ = nullptr;
    QLineEdit *arcPenetrationEdit_ = nullptr;
    QLineEdit *arcRadiusEdit_ = nullptr;
    QLineEdit *arcRotateXEdit_ = nullptr;
    QCheckBox *arcReverseAxisCheck_ = nullptr;
};

} // namespace ltc
