#pragma once

#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QComboBox>
#include <QRadioButton>
#include <QDoubleSpinBox>
#include <QTreeWidget>
#include <QGroupBox>
#include <core/import_options.h>
#include <core/cut_feature.h>
#include <core/tube_profile.h>
#include <functional>

namespace ltc {

class TubeViewerWidget;

class ImportDialog : public QDialog {
    Q_OBJECT

public:
    explicit ImportDialog(QWidget* parent = nullptr);
    ~ImportDialog();

    // Get selected file path
    QString selectedFilePath() const;

    // Get import options
    ImportOptions options() const;
    void setCommitHandler(std::function<QString()> handler) { commitHandler_=std::move(handler); }

    // Get preview viewer (for loading STEP preview)
    TubeViewerWidget* previewViewer() const { return previewViewer_; }

signals:
    void fileSelected(const QString& path);
    void previewRequested(const QString& path);

private slots:
    void onFileSelected(const QString& path);
    void onPreviewToggled(bool enabled);
    void onExtensionDirectionChanged();

private:
    void showEvent(QShowEvent*) override;
    void setupUi();
    void setupFileBrowser();
    void setupPreviewPanel();
    void setupOptionsPanel();
    void updatePreview();
    void setDirectory(const QString& path);
    void refreshFiles();
    void clearRecognition();
    void showSourceError(const QString& error);

    // File browser (left side)
    QWidget* fileBrowserWidget_ = nullptr;
    QTreeWidget* fileList_ = nullptr;
    QLineEdit* directoryEdit_ = nullptr;
    QLineEdit* filePathEdit_ = nullptr;
    QComboBox* fileTypeCombo_ = nullptr;
    QWidget* fileFooter_ = nullptr;

    // Preview (right side)
    TubeViewerWidget* previewViewer_ = nullptr;
    QCheckBox* previewCheckbox_ = nullptr;
    QWidget* previewPanel_ = nullptr;
    QWidget* previewBlank_ = nullptr;

    // Options (bottom)
    QGroupBox* optionsGroupBox_ = nullptr;
    QRadioButton* extAuto_ = nullptr;
    QRadioButton* extX_ = nullptr;
    QRadioButton* extY_ = nullptr;
    QRadioButton* extZ_ = nullptr;
    QRadioButton* extManual_ = nullptr;

    QCheckBox* profileSteelCheck_ = nullptr;
    QDoubleSpinBox* leadInSpin_ = nullptr;
    QDoubleSpinBox* leadOutSpin_ = nullptr;
    QCheckBox* nestedHoleCheck_ = nullptr;
    QCheckBox* onlyOuterWallCheck_ = nullptr;
    QCheckBox* markingLayerCheck_ = nullptr;

    // Dialog buttons
    QPushButton* okBtn_ = nullptr;
    QPushButton* cancelBtn_ = nullptr;
    QLabel* errorLabel_ = nullptr;
    std::function<QString()> commitHandler_;

    // State
    QString selectedFile_;
    QString directory_;
    bool recognitionReady_ = false;
    int manualAxisIndex_ = 0, manualAxisCount_ = 0;
    QPushButton *manualPrevious_ = nullptr, *manualNext_ = nullptr;
    FeatureList currentFeatures_;  // Cache for preview
    TubeProfile currentProfile_;   // Cache for preview
};

} // namespace ltc
