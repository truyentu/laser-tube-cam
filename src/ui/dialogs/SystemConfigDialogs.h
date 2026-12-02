#pragma once

#include <QDialog>
#include <core/system_config.h>

class QCheckBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QRadioButton;
class QSpinBox;
class QTableWidget;
class QTabWidget;

namespace ltc {

class DocumentController;

class CuttingHeadDiagramWidget final : public QWidget {
    Q_OBJECT
public:
    explicit CuttingHeadDiagramWidget(QWidget *parent = nullptr);
    void setPreset(const CuttingHeadPreset &preset);
    const CuttingHeadPreset &preset() const { return preset_; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    CuttingHeadPreset preset_;
};

class CuttingHeadParaDialog final : public QDialog {
    Q_OBJECT
public:
    explicit CuttingHeadParaDialog(const SystemConfig &initialConfig, QWidget *parent = nullptr);

    const SystemConfig &resultConfig() const { return working_; }

    // Programmatic helpers for deterministic UI & E2E verification
    bool selectPresetByName(const QString &name);
    bool setActivePresetByName(const QString &name);
    QString selectedPresetName() const;
    QString activePresetName() const { return QString::fromStdString(working_.activeCuttingHeadName); }
    int tierRowCount() const;
    bool setTierCellValue(int row, int col, double valueMm);
    void addCustomPreset();
    void copySelectedPreset();
    void deleteSelectedPreset();
    void setAssociated3DFilePath(const QString &filePath);
    void clearAssociated3DFilePath();
    bool exportConfigToPath(const QString &filePath, QString *error = nullptr) const;
    bool importConfigFromPath(const QString &filePath, QString *error = nullptr);

private:
    void rebuildCatalogFromWorking();
    void syncWorkingFromCatalog();
    void refreshPresetList(const QString &selectName);
    void loadSelectedIntoEditor(int index);
    void rebuildTierTable(const CuttingHeadPreset &preset);
    void onTierCellEdited(int row, int col);
    void insertTierAfter(int row);
    void removeTierAt(int row);
    bool validateAllBeforeAccept(QString *errorOut);

    SystemConfig working_;
    std::vector<CuttingHeadPreset> catalog_;
    int currentIndex_ = -1;
    bool syncingUi_ = false;

    QPushButton *addPresetBtn_ = nullptr;
    QPushButton *delPresetBtn_ = nullptr;
    QPushButton *copyPresetBtn_ = nullptr;
    QListWidget *presetList_ = nullptr;
    QPushButton *importBtn_ = nullptr;
    QPushButton *exportBtn_ = nullptr;

    QLineEdit *nameEdit_ = nullptr;
    CuttingHeadDiagramWidget *diagram_ = nullptr;
    QTableWidget *tierTable_ = nullptr;
    QLineEdit *assocPathEdit_ = nullptr;
    QPushButton *assocSelectBtn_ = nullptr;
    QPushButton *assocClearBtn_ = nullptr;
    QLabel *warningLabel_ = nullptr;
    QLabel *errorLabel_ = nullptr;
    QPushButton *confirmBtn_ = nullptr;
    QPushButton *cancelBtn_ = nullptr;
};

class UserParaConfigDialog final : public QDialog {
    Q_OBJECT
public:
    explicit UserParaConfigDialog(DocumentController &controller, QWidget *parent = nullptr);

    SystemConfig stagedConfig() const;
    void openCuttingHeadConfigModal();

private:
    void loadFromDraft();
    void pullControlsIntoDraft();

    DocumentController &controller_;
    SystemConfig draft_;

    QTabWidget *tabs_ = nullptr;
    QCheckBox *thicknessDiffCheck_ = nullptr;
    QRadioButton *circleDiaRadio_ = nullptr;
    QRadioButton *circleRadiusRadio_ = nullptr;
    QRadioButton *unitMetricRadio_ = nullptr;
    QRadioButton *unitImperialRadio_ = nullptr;

    QSpinBox *nonLinePointsSpin_ = nullptr;
    QDoubleSpinBox *curveAngleSpin_ = nullptr;
    QDoubleSpinBox *identicalCoEdgeSpin_ = nullptr;
    QDoubleSpinBox *islandCoEdgeSpin_ = nullptr;
    QDoubleSpinBox *minCoEdgeSpin_ = nullptr;

    QCheckBox *simInterferenceCheck_ = nullptr;
    QLabel *activeHeadSummaryLabel_ = nullptr;
    QPushButton *headConfigBtn_ = nullptr;
    QLabel *errorLabel_ = nullptr;
    QPushButton *confirmBtn_ = nullptr;
    QPushButton *cancelBtn_ = nullptr;
};

class AboutTubekitDialog final : public QDialog {
    Q_OBJECT
public:
    explicit AboutTubekitDialog(QWidget *parent = nullptr);
};

} // namespace ltc
