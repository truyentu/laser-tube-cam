#pragma once

#include <QDialog>
#include <QString>
#include <core/tube_profile.h>
#include <array>

class QCheckBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QWidget;

namespace ltc {

class DocumentController;

class WrappingPartDialog : public QDialog {
    Q_OBJECT

public:
    explicit WrappingPartDialog(DocumentController &controller, QWidget *parent = nullptr);

    void chooseProfile(ProfileType type);
    void setDxfFilePath(const QString &path);
    int currentPage() const { return page_; }
    ProfileType selectedProfileType() const { return profileType_; }

private:
    void showPage(int page);
    void updateSectionFields();
    void syncStadiumRadius();
    void refreshDxfSizeLabel();
    void onSelectDxfClicked();
    void onNextOrConfirm();
    bool buildValidatedOuterSection(TubeProfile &outProfile, QString *error) const;
    bool buildValidatedSectionProfile(TubeProfile &outProfile, QString *error) const;

    DocumentController &controller_;
    int page_ = 0;
    ProfileType profileType_ = ProfileType::Rectangular;
    QString dxfPath_;

    QLabel *heading_ = nullptr;
    QLabel *subtitle_ = nullptr;
    QWidget *chooserPage_ = nullptr;
    QWidget *sectionPage_ = nullptr;
    QWidget *paramsPage_ = nullptr;

    std::array<QPushButton *, 5> profileButtons_{};
    QWidget *sectionSketch_ = nullptr;
    QWidget *sectionPreview_ = nullptr;

    struct FieldRow {
        QLabel *label = nullptr;
        QLineEdit *edit = nullptr;
        QLabel *unit = nullptr;
    };
    FieldRow diameterRow_{};
    FieldRow widthRow_{};
    FieldRow heightRow_{};
    FieldRow cornerRadiusRow_{};

    QPushButton *selectDxfBtn_ = nullptr;
    QLineEdit *dxfPathEdit_ = nullptr;
    QLabel *dxfSizeLabel_ = nullptr;
    QLineEdit *rotateAngleEdit_ = nullptr;
    QGroupBox *wrapParaGroup_ = nullptr;
    QLineEdit *wrapStartingEdit_ = nullptr;
    QLineEdit *leftDistanceEdit_ = nullptr;
    QLineEdit *rightDistanceEdit_ = nullptr;
    QCheckBox *nestedHoleCheck_ = nullptr;
    QGroupBox *partParaGroup_ = nullptr;
    QLineEdit *wallThicknessEdit_ = nullptr;

    QLabel *errorLabel_ = nullptr;
    QPushButton *backBtn_ = nullptr;
    QPushButton *nextBtn_ = nullptr;
    QPushButton *cancelBtn_ = nullptr;
};

} // namespace ltc
