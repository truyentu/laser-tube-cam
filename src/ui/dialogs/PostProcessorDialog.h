#pragma once

#include <postprocessor/custom/CustomPostProcessor.h>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>

namespace ltc {

class DocumentController;

class PostProcessorDialog : public QDialog {
    Q_OBJECT

public:
    explicit PostProcessorDialog(QWidget *parent = nullptr);
    explicit PostProcessorDialog(DocumentController *controller,
                                 QWidget *parent = nullptr,
                                 const QStringList &checkedResultIds = {});

    void loadSettings();
    void saveSettings();

    PostProcessorOptions options() const;
    void setOptions(const PostProcessorOptions &opts);
    static PostProcessorOptions loadStoredOptions();

    bool refreshG4Preview(QString *error = nullptr);
    bool exportG4GcodeToPath(const QString &path, QString *error = nullptr);

private:
    void buildUi();
    bool validateCurrentOptions(QString *error = nullptr) const;
    void updateSafetyBadges(bool valid, int collapsedMoves = -1, double maxDeltaDeg = 0.0);

    DocumentController *controller_ = nullptr;
    QStringList checkedResultIds_;
    bool loadingSettings_ = false;
    PostProcessorOptions baseOpts_{};

    // 4-Axis XYZA / Empower YXZU mapping (ADR-001: 5-axis B/C/W prohibited)
    QComboBox *dialectCombo_ = nullptr;
    QComboBox *axialAxis_ = nullptr;
    QComboBox *heightAxis_ = nullptr;
    QComboBox *transverseAxis_ = nullptr;
    QComboBox *rotaryAxis_ = nullptr;
    QComboBox *rotarySignCombo_ = nullptr;

    // Safety & optimization controls
    QDoubleSpinBox *tailDeadZoneSpin_ = nullptr;
    QCheckBox *rotaryLimitCheck_ = nullptr;
    QCheckBox *collinearFilterCheck_ = nullptr;
    QCheckBox *enableMergedExportCheck_ = nullptr;
    QLineEdit *probingMacroEdit_ = nullptr;

    // M-codes
    QLineEdit *laserOn_ = nullptr;
    QLineEdit *laserOff_ = nullptr;
    QLineEdit *gas1On_ = nullptr;
    QLineEdit *gas2On_ = nullptr;
    QLineEdit *gasOff_ = nullptr;
    QLineEdit *gasMarkOff_ = nullptr;

    // Format
    QSpinBox *decimals_ = nullptr;
    QCheckBox *includeComments_ = nullptr;
    QCheckBox *includeLineNumbers_ = nullptr;
    QLineEdit *programEnd_ = nullptr;

    // Standoff / Z heights
    QDoubleSpinBox *cuttingHeight_ = nullptr;
    QDoubleSpinBox *pierceHeight_ = nullptr;
    QDoubleSpinBox *safeHeight_ = nullptr;

    // Validation + G4 preview/export controls
    QComboBox *scopeCombo_ = nullptr;
    QLabel *errorLabel_ = nullptr;
    QLabel *safetyBadge4Axis_ = nullptr;
    QLabel *safetyBadgeChuck_ = nullptr;
    QLabel *safetyBadgeRotary_ = nullptr;
    QLabel *safetyBadgeCompress_ = nullptr;
    QLabel *auditSummaryLabel_ = nullptr;
    QPlainTextEdit *previewEdit_ = nullptr;
    QPushButton *refreshPreviewBtn_ = nullptr;
    QPushButton *exportGcodeBtn_ = nullptr;
};

} // namespace ltc
