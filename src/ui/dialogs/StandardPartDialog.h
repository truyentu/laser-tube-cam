#pragma once
#include <QDialog>
class QLabel;
class QLineEdit;
class QComboBox;
class QPushButton;
class QRadioButton;
namespace ltc {
class DocumentController;
class StandardPartDialog : public QDialog {
public:
  explicit StandardPartDialog(DocumentController &, QWidget *owner=nullptr);
private:
  DocumentController &controller_;
  int page_=0;
  int profileKind_=0;
  QWidget *pages_, *chooser_, *diameterPage_, *parameterPage_, *footer_;
  QWidget *profileSection_, *profileEnds_, *profileSketch_, *profileEndSketch_;
  QWidget *circleSketch_ = nullptr, *circleEndSketch_ = nullptr;
  QLabel *profileDimensionLabels_[3], *profileUnits_[3];
  QLabel *circleSizeLabel_ = nullptr, *circleSizeUnit_ = nullptr;
  QLabel *circleLenUnit_ = nullptr, *circleWallUnit_ = nullptr;
  QLabel *profileLenUnit_ = nullptr, *profileWallUnit_ = nullptr;
  QLineEdit *profileDimensions_[3], *profileLength_, *profileWall_, *profileAngles_[2][2];
  QRadioButton *profileAxes_[2][2];
  QRadioButton *circleAxes_[2][2]{};
  QLineEdit *circleAnglesX_[2]{};
  QLabel *title_, *heading_, *note_, *error_;
  QLineEdit *diameter_, *length_, *wall_, *angles_[2];
  QComboBox *axes_[2]{};
  QPushButton *back_, *next_;
  void showPage(int);
  void advance();
  void showCircleError(const QString &);
  void setupProfilePages();
  void chooseProfile(int);
  void advanceProfile();
};
}
