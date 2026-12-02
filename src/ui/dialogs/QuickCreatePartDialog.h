#pragma once

#include <QDialog>
#include <core/railing_authoring.h>
#include <vector>

class QCheckBox;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QShowEvent;
class QSpinBox;
class QTabBar;
class QTableWidget;
class QWidget;

namespace ltc {

class DocumentController;
class TubeViewerWidget;

class QuickCreatePartDialog : public QDialog {
    Q_OBJECT

public:
    explicit QuickCreatePartDialog(DocumentController &controller, QWidget *parent = nullptr);
    ~QuickCreatePartDialog() override;

    // Programmatic helpers for CTest verification
    int tabCount() const;
    int currentTabIndex() const;
    void addNewPartTab();
    void copyCurrentPartTab();
    void addHoleRow();
    void addTextRow();
    QuickCreateTubeSpec currentTubeSpec() const;
    QuickPartTabSpec currentTabSpec() const;
    TubeViewerWidget *previewViewer() const { return previewViewer_; }

protected:
    void showEvent(QShowEvent *event) override;

private:
    void setupUi();
    void saveActiveWidgetsToModel();
    void loadModelToActiveWidgets();
    void rebuildHoleTable();
    void rebuildTextTable();
    void syncHoleRowWidgets(int rowIdx);
    void openHoleSizePopup(int rowIdx);
    void openUnequalIntervalsPopup(int rowIdx);
    void syncEndSurfaceControls(bool isRight, bool changedKind);
    void syncLengthsFromUi(int editedMode);
    void refreshPreview();
    void onConfirmClicked();

    DocumentController &controller_;
    QuickCreateTubeSpec tubeSpec_;
    std::vector<QuickPartTabSpec> tabs_;
    int activeTab_ = 0;
    bool syncingUi_ = false;
    bool previewExpanded_ = true;

    // Tube para controls
    QComboBox *sectionCombo_ = nullptr;
    QLabel *cornerRLabel_ = nullptr;
    QLineEdit *cornerREdit_ = nullptr;
    QLabel *heightLabel_ = nullptr;
    QLineEdit *heightEdit_ = nullptr;
    QLabel *widthLabel_ = nullptr;
    QLineEdit *widthEdit_ = nullptr;
    QLineEdit *stockLenEdit_ = nullptr;
    QLineEdit *wallEdit_ = nullptr;
    QComboBox *interfCombo_ = nullptr;
    QComboBox *markLayerCombo_ = nullptr;

    // Part para tab bar & controls
    QTabBar *partTabBar_ = nullptr;
    QPushButton *addTabBtn_ = nullptr;
    QPushButton *copyTabBtn_ = nullptr;

    QRadioButton *lenBasicRadio_ = nullptr;
    QLineEdit *basicLenEdit_ = nullptr;
    QRadioButton *lenSingleRadio_ = nullptr;
    QLineEdit *singleLenEdit_ = nullptr;
    QRadioButton *lenTotalRadio_ = nullptr;
    QLineEdit *totalLenEdit_ = nullptr;
    QSpinBox *tubeCountSpin_ = nullptr;

    QComboBox *leftEndCombo_ = nullptr;
    QCheckBox *leftBevelXCheck_ = nullptr;
    QLineEdit *leftBevelXEdit_ = nullptr;
    QCheckBox *leftBevelZCheck_ = nullptr;
    QLineEdit *leftBevelZEdit_ = nullptr;
    QLineEdit *leftDepthEdit_ = nullptr;
    QLabel *leftArcDiaLabel_ = nullptr;
    QLineEdit *leftArcDiaEdit_ = nullptr;
    QLabel *leftArcDiaUnit_ = nullptr;

    QComboBox *rightEndCombo_ = nullptr;
    QCheckBox *rightBevelXCheck_ = nullptr;
    QLineEdit *rightBevelXEdit_ = nullptr;
    QCheckBox *rightBevelZCheck_ = nullptr;
    QLineEdit *rightBevelZEdit_ = nullptr;
    QLineEdit *rightDepthEdit_ = nullptr;
    QLabel *rightArcDiaLabel_ = nullptr;
    QLineEdit *rightArcDiaEdit_ = nullptr;
    QLabel *rightArcDiaUnit_ = nullptr;

    QCheckBox *weldseamCheck_ = nullptr;
    QLineEdit *weldseamEdit_ = nullptr;
    QCheckBox *nestedHoleCheck_ = nullptr;

    // Tables
    QPushButton *addHoleRowBtn_ = nullptr;
    QTableWidget *holeTable_ = nullptr;
    QPushButton *addTextRowBtn_ = nullptr;
    QTableWidget *textTable_ = nullptr;

    // Right preview pane
    QPushButton *previewToggleBtn_ = nullptr;
    QFrame *previewPane_ = nullptr;
    TubeViewerWidget *previewViewer_ = nullptr;
    QWidget *schematicStrip_ = nullptr;

    // Footer
    QLabel *errorLabel_ = nullptr;
    QPushButton *confirmBtn_ = nullptr;
    QPushButton *cancelBtn_ = nullptr;
};

} // namespace ltc
