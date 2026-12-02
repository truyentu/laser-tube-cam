#pragma once

#include <QDialog>
#include <core/craft_intent.h>

class QLineEdit;
class QComboBox;
class QCheckBox;
class QRadioButton;
class QSpinBox;
class QLabel;
class QPushButton;

namespace ltc {
class DocumentController;

// Compact Wave 2A & Wave 5 process dialogs. They deliberately keep their own staged
// values; the document changes only after the Confirm button succeeds.
class MoveGraphicDialog final : public QDialog {
public:
  MoveGraphicDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QLineEdit *x_ = nullptr, *y_ = nullptr;
  QLabel *error_ = nullptr;
};

class OvercutGapDialog final : public QDialog {
public:
  OvercutGapDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QComboBox *mode_ = nullptr;
  QLineEdit *length_ = nullptr;
  QLabel *error_ = nullptr;
};

class LeadOutsidePlateDialog final : public QDialog {
public:
  LeadOutsidePlateDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QLineEdit *in_ = nullptr, *out_ = nullptr;
  QLabel *error_ = nullptr;
};

class CheckLeadDialog final : public QDialog {
public:
  CheckLeadDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QLabel *status_ = nullptr;
  QPushButton *autoAdjust_ = nullptr;
};

class MaleFemaleSplicingDialog final : public QDialog {
public:
  MaleFemaleSplicingDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QRadioButton *male_ = nullptr;
  QRadioButton *female_ = nullptr;
  QRadioButton *halfMale_ = nullptr;
  QRadioButton *halfFemale_ = nullptr;
  QComboBox *offsetCombo_ = nullptr;
  QLabel *error_ = nullptr;
};

class WeldseamAvoidanceDialog final : public QDialog {
public:
  WeldseamAvoidanceDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QLineEdit *angle_ = nullptr;
  QLineEdit *width_ = nullptr;
  QLineEdit *depth_ = nullptr;
  QCheckBox *applyAll_ = nullptr;
  QLabel *error_ = nullptr;
};

class GridCutoffDialog final : public QDialog {
public:
  GridCutoffDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QRadioButton *coincide_ = nullptr;
  QRadioButton *offset_ = nullptr;
  QLineEdit *offsetEdit_ = nullptr;
  QSpinBox *countX_ = nullptr;
  QSpinBox *countY_ = nullptr;
  QLabel *error_ = nullptr;
};

class CornerCutoffDialog final : public QDialog {
public:
  CornerCutoffDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QRadioButton *coincide_ = nullptr;
  QRadioButton *offset_ = nullptr;
  QLineEdit *offsetEdit_ = nullptr;
  QRadioButton *single_ = nullptr;
  QRadioButton *double_ = nullptr;
  QLineEdit *distanceEdit_ = nullptr;
  QLabel *error_ = nullptr;
};

class ArcFlycutDialog final : public QDialog {
public:
  ArcFlycutDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QLineEdit *accuracy_ = nullptr;
  QLineEdit *maxInterval_ = nullptr;
  QRadioButton *dirX_ = nullptr;
  QRadioButton *dirY_ = nullptr;
  QCheckBox *bySegment_ = nullptr;
  QLineEdit *segmentLen_ = nullptr;
  QCheckBox *bySurface_ = nullptr;
  QLabel *error_ = nullptr;
};

class SquareFlycutDialog final : public QDialog {
public:
  SquareFlycutDialog(DocumentController &, QWidget *owner = nullptr);
private:
  DocumentController &controller_;
  QLineEdit *deviation_ = nullptr;
  QRadioButton *dirX_ = nullptr;
  QRadioButton *dirY_ = nullptr;
  QCheckBox *bySegment_ = nullptr;
  QLineEdit *segmentLen_ = nullptr;
  QCheckBox *bySurface_ = nullptr;
  QLabel *error_ = nullptr;
};

class BridgeDialog final : public QDialog {
public:
  BridgeDialog(DocumentController &, QWidget *owner = nullptr);
  double maxDistanceMm() const { return confirmedMaxDist_; }
  double widthMm() const { return confirmedWidth_; }
  bool appliedDirectly() const { return appliedDirectly_; }
private:
  DocumentController &controller_;
  QLineEdit *maxDist_ = nullptr;
  QLineEdit *width_ = nullptr;
  QLabel *error_ = nullptr;
  double confirmedMaxDist_ = 10.0;
  double confirmedWidth_ = 1.0;
  bool appliedDirectly_ = false;
};
} // namespace ltc
