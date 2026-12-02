#pragma once

#include <QDialog>
#include <QStringList>
#include <QWidget>
#include <core/part_correction.h>
#include <core/system_config.h>
#include <core/tube_profile.h>
#include <functional>
#include <set>
#include <ui/PartCorrectionFlow.h>
#include <vector>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QVBoxLayout;

namespace ltc {

struct DrawTextPlacementDraft {
  QString fontFamily = QStringLiteral("Arial");
  QString text;
  double heightMm = 20.0;
  std::string layerId = "layer-1";
  bool rotate90 = false;
  bool disruptText = false;
};

// PC-01: R corner adjust. (386 x 258)
class RCornerAdjustDialog final : public QDialog {
  Q_OBJECT
public:
  explicit RCornerAdjustDialog(double currentRadiusMm, QWidget *parent = nullptr);
  double selectedRadiusMm() const;

private:
  QComboBox *radiusCombo_ = nullptr;
};

// PC-02: Mirror confirmation modal ("Confirm", Yes / No)
class MirrorConfirmDialog final : public QDialog {
  Q_OBJECT
public:
  explicit MirrorConfirmDialog(QWidget *parent = nullptr);
};

// PC-03 / PC-12: Native "prompt" modal (Confirm button)
class RotatePromptDialog final : public QDialog {
  Q_OBJECT
public:
  RotatePromptDialog(const QString &message,
                     const QString &title = QStringLiteral("prompt"),
                     QWidget *parent = nullptr);
};

// PC-03: Section rotation (588 x 498, interactive 2D thumbnail + CW/CCW + Total rotation angle)
class SectionRotationDialog final : public QDialog {
  Q_OBJECT
public:
  SectionRotationDialog(const TubeProfile &profile,
                        const QString &sectionLabel,
                        QWidget *parent = nullptr);
  double totalRotationDeg() const;
  void setStepAngleDeg(double deg);
  void applyClockwise();
  void applyAnticlockwise();
  void selectThumbnailEdge(int edgeIndex);

private:
  void syncTotalDisplay();

  TubeProfile profile_;
  double totalDeg_ = 0.0;
  QComboBox *stepCombo_ = nullptr;
  QComboBox *totalCombo_ = nullptr;
  QWidget *thumbnailCanvas_ = nullptr;
};

// PC-07: Merge connecting line (444 x 304)
class MergeConnectingLineDialog final : public QDialog {
  Q_OBJECT
public:
  explicit MergeConnectingLineDialog(QWidget *parent = nullptr);
  double maxDistanceMm() const;
  bool applyToAll() const;
  bool onlyMergeCuttingPath() const;
  void setMaxDistanceMm(double v);
  void setApplyToAll(bool all);
  void setOnlyMergeCuttingPath(bool on);

private:
  QComboBox *distCombo_ = nullptr;
  QComboBox *scopeCombo_ = nullptr;
  QCheckBox *onlyMergeCheck_ = nullptr;
};

// PC-10: Replace as line ("Form_ReplaceWithLine", 386 x 258)
class ReplaceAsLineDialog final : public QDialog {
  Q_OBJECT
public:
  explicit ReplaceAsLineDialog(QWidget *parent = nullptr);
  double maxWidthMm() const;
  void setMaxWidthMm(double v);

private:
  QComboBox *widthCombo_ = nullptr;
};

// PC-12: Auto anti-collision (444 x 372)
class AutoAntiCollisionDialog final : public QDialog {
  Q_OBJECT
public:
  explicit AutoAntiCollisionDialog(QWidget *parent = nullptr);
  ContourVectorProfile parameters() const;
  bool allSectionGroups() const;
  void setAllowanceMm(double v);
  void setFollowHeightMm(double v);
  void setDeviationDistanceMm(double v);
  void setAllSectionGroups(bool all);
  void setActiveHeadName(const QString &headName);

private:
  QLabel *headNameLabel_ = nullptr;
  QString activeHeadName_ = QStringLiteral("BC.BM03E.1002");
  QComboBox *followCombo_ = nullptr;
  QComboBox *allowanceCombo_ = nullptr;
  QComboBox *deviationCombo_ = nullptr;
  QRadioButton *currentGroupRadio_ = nullptr;
  QRadioButton *allGroupRadio_ = nullptr;
};

// Interactive 2D vector comb canvas for PC-13 Manual modify contour vector
class ContourVectorCanvas final : public QWidget {
  Q_OBJECT
public:
  explicit ContourVectorCanvas(const TubeProfile &profile,
                               const ContourVectorProfile &initialProfile,
                               QWidget *parent = nullptr);

  const ContourVectorProfile &vectorProfile() const { return vp_; }
  void setActiveCuttingHeadPreset(const CuttingHeadPreset &preset);
  void setFollowAndAllowance(double followMm, double allowanceMm);
  void setAxialTiltDeg(double axialDeg);
  bool runInterferenceDetection(QString *outError = nullptr);
  void restoreDefault(const TubeProfile &profile);
  bool hasRunFreshDetection() const { return detectionFresh_; }

  // Programmatic helpers for deterministic UI testing
  void dragNodeAngle(int nodeIndex, double newAngleDeg);
  void addNodeAtRatio(double sRatio, double angleDeg);
  void removeNodeAt(int nodeIndex);

signals:
  void modified();
  void detectionCompleted(bool hasInterference, const QString &axialError);

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;

private:
  QPointF sectionPointToPixel(double yMm, double zMm) const;
  void sectionPointAtRatio(double ratio, double &yMm, double &zMm, double &nx, double &ny) const;

  TubeProfile profile_;
  ContourVectorProfile vp_;
  CuttingHeadPreset headPreset_ = builtinCuttingHeadPresets().front();
  bool detectionFresh_ = false;
  QString statusText_;
  bool statusInterference_ = false;
  int draggingNode_ = -1;
};

class PartCorrectionDialog final : public QDialog {
  Q_OBJECT

public:
  PartCorrectionDialog(PartCorrectionFlow &, PartCorrectionOperation,
                       QWidget *parent = nullptr);

  void setSplitLongHoleExternalLists(
      const std::vector<std::string> &checkedParts,
      const std::vector<std::string> &checkedResults,
      const std::set<std::string> &selectedResultContours);

  ContourVectorCanvas *vectorCanvas() const { return vectorCanvas_; }

signals:
  void drawTextPlacementRequested(const ltc::DrawTextPlacementDraft &draft);
  void splitLongHoleCommitted(bool noOp);

private:
  void addFooter(QVBoxLayout *layout);
  void addCapabilityReason(QVBoxLayout *layout);
  void buildDrawText(QVBoxLayout *layout);
  void buildSplitLongHole(QVBoxLayout *layout);
  void buildManualVector(QVBoxLayout *layout);
  void buildGeneric(QVBoxLayout *layout);

  PartCorrectionFlow &flow_;
  PartCorrectionOperation operation_;
  QPushButton *confirm_ = nullptr;

  // PC-04 DrawText controls
  QComboBox *drawFont_ = nullptr;
  QLineEdit *drawText_ = nullptr;
  QDoubleSpinBox *drawHeight_ = nullptr;
  QComboBox *drawLayer_ = nullptr;
  QCheckBox *drawRotate90_ = nullptr;
  QCheckBox *drawDisrupt_ = nullptr;
  QWidget *drawPreviewCanvas_ = nullptr;

  // PC-09 SplitLongHole controls
  QCheckBox *longApplyCurrent_ = nullptr;
  QCheckBox *longApplyPart_ = nullptr;
  QCheckBox *longApplyNest_ = nullptr;
  QComboBox *longScopeCompat_ = nullptr;
  QComboBox *longCurrentSel_ = nullptr;
  QComboBox *longPartSel_ = nullptr;
  QComboBox *longNestSel_ = nullptr;
  QRadioButton *longEqual_ = nullptr;
  QRadioButton *longMax_ = nullptr;
  QDoubleSpinBox *longSegLen_ = nullptr;
  QDoubleSpinBox *longTol_ = nullptr;
  std::vector<std::string> extCheckedParts_;
  std::vector<std::string> extCheckedResults_;
  std::set<std::string> extSelectedResultContours_;

  // PC-13 ManualContourVector controls
  ContourVectorCanvas *vectorCanvas_ = nullptr;
  QDoubleSpinBox *vecFollowSpin_ = nullptr;
  QDoubleSpinBox *vecAllowanceSpin_ = nullptr;
  QDoubleSpinBox *vecAxialTiltSpin_ = nullptr;
};

class PartCorrectionSelectionStrip final : public QWidget {
  Q_OBJECT

public:
  explicit PartCorrectionSelectionStrip(QWidget *parent = nullptr);
  void setPromptText(const QString &text);

signals:
  void finished();
  void cancelled();

private:
  QLabel *hint_ = nullptr;
};

class PartCorrectionPalette final : public QWidget {
  Q_OBJECT

public:
  explicit PartCorrectionPalette(QWidget *parent = nullptr);

signals:
  void cancelled();
};

} // namespace ltc
