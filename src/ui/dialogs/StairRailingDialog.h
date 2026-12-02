#pragma once

#include <QDialog>
#include <array>
#include <core/railing_authoring.h>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QShowEvent;
class QSpinBox;
class QStackedWidget;
class QTableWidget;
class QWidget;

namespace ltc {

class DocumentController;
class TubeViewerWidget;

class StairRailingDialog : public QDialog {
    Q_OBJECT

public:
    explicit StairRailingDialog(DocumentController &controller, QWidget *parent = nullptr);
    ~StairRailingDialog() override;

    static void resetSessionPreferences();

    int currentPage() const;
    void setCurrentPage(int pageIdx);
    StairRailingSpec currentSpec() const;
    StairAssemblyMetrics currentMetrics() const;
    void setAllBomChecked(bool checked);
    bool triggerGeneratePart(QString *errorOut = nullptr);
    TubeViewerWidget *previewViewer() const { return previewViewer_; }

protected:
    void showEvent(QShowEvent *event) override;

private:
    struct MemberSectionControls {
        QComboBox *shapeCombo = nullptr;
        QLabel *diaLabel = nullptr;
        QLineEdit *diaEdit = nullptr;
        QWidget *rectBox = nullptr;
        QLineEdit *widthEdit = nullptr;
        QLineEdit *heightEdit = nullptr;
        QLineEdit *cornerREdit = nullptr;
        QLineEdit *wallEdit = nullptr;
    };

    void setupUi();
    QWidget *buildPageStyle(QWidget *parent);
    QWidget *buildPageArmrest(QWidget *parent);
    QWidget *buildPageRelative(QWidget *parent);
    QWidget *buildPageProcessing(QWidget *parent);

    void loadSpecToUi();
    void readSpecFromUi();
    void syncEnablementAndMetrics();
    void refreshBomTable(const StairAssemblyMetrics &m);
    void updatePageButtons();

    DocumentController &controller_;
    StairRailingSpec spec_;
    StairAssemblyMetrics metrics_;
    bool syncing_ = false;

    // Stepper & pages
    std::array<QPushButton *, 4> stepTabBtns_{};
    QStackedWidget *pageStack_ = nullptr;

    // Page 0: Appearance style
    QRadioButton *styleHandrailRadio_ = nullptr;
    QRadioButton *styleGuardrailRadio_ = nullptr;
    QRadioButton *styleAntiTheftRadio_ = nullptr;
    QRadioButton *singleBarRadio_ = nullptr;
    QRadioButton *doubleBarRadio_ = nullptr;
    QRadioButton *sec1Radio_ = nullptr;
    QRadioButton *sec2Radio_ = nullptr;
    QRadioButton *sec3Radio_ = nullptr;
    QWidget *midPillarBox_ = nullptr;
    QRadioButton *midSingleRadio_ = nullptr;
    QRadioButton *midDoubleSameRadio_ = nullptr;
    QRadioButton *midDoubleDiffRadio_ = nullptr;
    QLineEdit *midGapEdit_ = nullptr;

    // Page 1: Armrest param
    QWidget *slopeConfigBox_ = nullptr;
    QRadioButton *slopeAngleRadio_ = nullptr;
    QLineEdit *slopeAngleEdit_ = nullptr;
    QRadioButton *slopeStepRadio_ = nullptr;
    QLineEdit *stepWEdit_ = nullptr;
    QLineEdit *stepHEdit_ = nullptr;
    MemberSectionControls faceCtrl_;
    MemberSectionControls colCtrl_;
    MemberSectionControls railCtrl_;
    MemberSectionControls postCtrl_;

    // Page 2: Relative position
    QLineEdit *faceLenEdit_ = nullptr;
    QCheckBox *manualSecCheck_ = nullptr;
    QLineEdit *leftLightEdit_ = nullptr;
    QLineEdit *rightLightEdit_ = nullptr;
    std::array<QLineEdit *, 3> secLenEdits_{};
    std::array<QWidget *, 3> secLenRows_{};
    QLineEdit *colLenEdit_ = nullptr;
    QRadioButton *postMaxGapRadio_ = nullptr;
    QLineEdit *postMaxGapEdit_ = nullptr;
    QRadioButton *postQtyRadio_ = nullptr;
    QSpinBox *postQtySpin_ = nullptr;
    QCheckBox *postCustomEndCheck_ = nullptr;
    QLineEdit *postEndGapEdit_ = nullptr;
    QLineEdit *upperSpacingEdit_ = nullptr;
    QLineEdit *lowerSpacingEdit_ = nullptr;

    // Page 3: Processing List
    QRadioButton *locAMarkRadio_ = nullptr;
    QRadioButton *locAInsertRadio_ = nullptr;
    QLineEdit *colTenonEdit_ = nullptr;

    QRadioButton *locBMarkRadio_ = nullptr;
    QRadioButton *locBInsertRadio_ = nullptr;
    QLineEdit *railTenonEdit_ = nullptr;

    QRadioButton *locCMarkRadio_ = nullptr;
    QRadioButton *locCInsertRadio_ = nullptr;
    QLineEdit *postTenonEdit_ = nullptr;

    QCheckBox *extFaceCheck_ = nullptr;
    QLineEdit *extFaceEdit_ = nullptr;
    QCheckBox *extColCheck_ = nullptr;
    QLineEdit *extColEdit_ = nullptr;
    QComboBox *cutLineProcCombo_ = nullptr;
    QComboBox *pipeFaceProcCombo_ = nullptr;
    QSpinBox *armrestNumSpin_ = nullptr;

    QCheckBox *bomCheckAll_ = nullptr;
    QTableWidget *bomTable_ = nullptr;
    std::array<QCheckBox *, 4> bomRowChecks_{};
    std::array<QLineEdit *, 4> bomNameEdits_{};

    // Right preview column
    QLabel *headerAngleLbl_ = nullptr;
    QCheckBox *annotationCheck_ = nullptr;
    QPushButton *initPosBtn_ = nullptr;
    QWidget *assemblyCanvas_ = nullptr;
    TubeViewerWidget *previewViewer_ = nullptr;

    // Footer
    QPushButton *prevStepBtn_ = nullptr;
    QPushButton *nextStepBtn_ = nullptr;
    QLabel *errorLabel_ = nullptr;
    QPushButton *generateBtn_ = nullptr;
};

} // namespace ltc
