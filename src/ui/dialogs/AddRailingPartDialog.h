#pragma once

#include <QDialog>
#include <core/railing_authoring.h>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QShowEvent;
class QSpinBox;
class QWidget;

namespace ltc {

class DocumentController;
class TubeViewerWidget;

class AddRailingPartDialog : public QDialog {
    Q_OBJECT

public:
    explicit AddRailingPartDialog(DocumentController &controller, QWidget *parent = nullptr);
    ~AddRailingPartDialog() override;

    RailingPartSpec currentSpec() const;
    TubeViewerWidget *previewViewer() const { return previewViewer_; }

protected:
    void showEvent(QShowEvent *event) override;

private:
    void setupUi();
    void syncControlEnablement();
    void readSpecFromUi();
    void refreshPreview();
    void onConfirmClicked();

    DocumentController &controller_;
    RailingPartSpec spec_;
    bool syncing_ = false;

    // Select part
    QRadioButton *compHorizRadio_ = nullptr;
    QRadioButton *compColRadio_ = nullptr;
    QRadioButton *compPostRadio_ = nullptr;
    QRadioButton *compFaceRadio_ = nullptr;

    // Part para
    QComboBox *mainShapeCombo_ = nullptr;
    QLineEdit *measureLenEdit_ = nullptr;
    QLineEdit *wallEdit_ = nullptr;
    QLabel *mainDiaLbl_ = nullptr;
    QLineEdit *mainDiaEdit_ = nullptr;
    QWidget *mainRectWidget_ = nullptr;
    QLineEdit *mainWidthEdit_ = nullptr;
    QLineEdit *mainHeightEdit_ = nullptr;
    QLineEdit *mainCornerREdit_ = nullptr;

    // Angle config
    QRadioButton *angleRadio_ = nullptr;
    QLineEdit *angleEdit_ = nullptr;
    QRadioButton *ratioRadio_ = nullptr;
    QLineEdit *ratioWEdit_ = nullptr;
    QLineEdit *ratioHEdit_ = nullptr;

    // End surface para
    QComboBox *endShapeCombo_ = nullptr;
    QLabel *endDiaLbl_ = nullptr;
    QLineEdit *endDiaEdit_ = nullptr;
    QLabel *endDiaUnitLbl_ = nullptr;

    // Tube surface hole
    QGroupBox *surfaceHoleGroup_ = nullptr;
    QComboBox *splicingCombo_ = nullptr;
    QWidget *splicingRectWidget_ = nullptr;
    QLineEdit *splicingCornerREdit_ = nullptr;
    QLineEdit *sideAEdit_ = nullptr;
    QLineEdit *sideBEdit_ = nullptr;
    QWidget *splicingCircWidget_ = nullptr;
    QLineEdit *splicingDiaEdit_ = nullptr;

    QRadioButton *maxIntRadio_ = nullptr;
    QLineEdit *maxIntEdit_ = nullptr;
    QRadioButton *holeCntRadio_ = nullptr;
    QSpinBox *holeCntSpin_ = nullptr;

    QRadioButton *distGapRadio_ = nullptr;
    QRadioButton *custGapRadio_ = nullptr;
    QLineEdit *custGapEdit_ = nullptr;

    QRadioButton *oneSideRadio_ = nullptr;
    QRadioButton *twoSideRadio_ = nullptr;

    QRadioButton *markAssyRadio_ = nullptr;
    QRadioButton *insertAssyRadio_ = nullptr;
    QLabel *holeSummaryLbl_ = nullptr;

    // Right preview
    QWidget *assemblyHighlight_ = nullptr;
    TubeViewerWidget *previewViewer_ = nullptr;

    // Footer
    QLabel *errorLabel_ = nullptr;
    QPushButton *confirmBtn_ = nullptr;
    QPushButton *cancelBtn_ = nullptr;
};

} // namespace ltc
