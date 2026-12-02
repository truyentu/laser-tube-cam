#pragma once
#include <QDialog>
#include <array>
#include <QStringList>
#include <core/project_layers.h>
#include <vector>
class QLabel;
class QLineEdit;
class QComboBox;
class QPushButton;
class QRadioButton;
class QFrame;
class QScrollArea;
class QTableWidget;
class QDoubleSpinBox;
class QSpinBox;
class QCheckBox;
class QListWidget;
namespace ltc {
class DocumentController;
class ProjectLayerFields;
class LayerDialog : public QDialog {
public:
  LayerDialog(QWidget *owner, const QString &objectName, const QString &eyebrow,
              const QString &title, QSize size);

protected:
  QLabel *footer_ = nullptr;
  QPushButton *apply_ = nullptr;
  QPushButton *cancel_ = nullptr;
};
class ProjectLayersDialog : public LayerDialog {
public:
  ProjectLayersDialog(DocumentController &, QWidget *owner);

private:
  DocumentController &controller_;
  LayersDraft draft_;
  int row_ = 1;
  bool loading_ = false;
  ProjectLayerFields *fields_ = nullptr;
  QScrollArea *scroll_ = nullptr;
  std::array<QPushButton *, 8> rows_{};
  std::array<QLabel *, 8> rowColors_{}, rowNames_{};
  QLabel *heading_, *role_, *colorPreview_, *roleDescription_, *readiness_,
      *error_, *impact_, *pierceNote_, *intentNotice_;
  std::set<int> intentChanged_;
  QFrame* impactRule_ = nullptr;
  QLineEdit *name_, *color_, *feed_, *power_, *pierce_;
  QComboBox *intent_;
  void loadRow(int);
  void storeRow();
  void refresh();
  void commit();
  void showError(const LayerError &);
};
class AssignLayerDialog : public LayerDialog {
public:
  AssignLayerDialog(DocumentController &, QWidget *owner);

private:
  DocumentController &controller_;
  AssignDraft draft_;
  QRadioButton *selected_, *all_;
  QComboBox *filter_, *target_;
  QLabel *matched_, *changed_, *before_, *impact_;
  void refresh();
  void commit();
};
class NestDialog : public QDialog {
public:
  NestDialog(DocumentController &, const QStringList &checkedPartIds, QWidget *owner,
             const QString &manualPartId = {});
private:
  DocumentController &controller_;
  QStringList checkedPartIds_;
  QString manualPartId_;
  std::uint64_t generation_, revision_;
  QComboBox *scope_ = nullptr;
  QTableWidget *parts_ = nullptr;
  QDoubleSpinBox *gap_ = nullptr;
  QDoubleSpinBox *tail_ = nullptr;
  QSpinBox *repeats_ = nullptr;
  QLabel *error_ = nullptr;
  QPushButton *apply_ = nullptr;
  void confirm();
};
class ManualSortDialog : public LayerDialog {
public:
  ManualSortDialog(DocumentController &, const QString &resultId, QWidget *owner);
private:
  DocumentController &controller_;
  QString resultId_;
  QListWidget *order_ = nullptr;
  QLabel *error_ = nullptr;
  void moveItem(int delta);
  void commit();
};
class ManualStockDialog : public NestDialog {
public:
  ManualStockDialog(DocumentController &c, const QString &partId, QWidget *owner)
      : NestDialog(c, {}, owner, partId) {}
};
class PlacementMenuDialog : public QDialog {
public:
  PlacementMenuDialog(DocumentController &, const QString &resultId,
                      const QString &placementId, QWidget *owner);
private:
  DocumentController &controller_;
  QString resultId_, placementId_;
  std::uint64_t generation_, revision_;
  double rotationStepDeg_ = 0;
  QLabel *error_ = nullptr;
  void perform(int action);
};
class AutoMergeDialog : public QDialog {
public:
  AutoMergeDialog(DocumentController &, QWidget *owner);
private:
  DocumentController &controller_;
  QComboBox *scope_ = nullptr;
  QCheckBox *tailEnabled_ = nullptr, *shortEnabled_ = nullptr;
  QDoubleSpinBox *tailThreshold_ = nullptr, *minLength_ = nullptr;
  QCheckBox *changeCutoffLayer_ = nullptr, *autoMicrojoint_ = nullptr;
  QComboBox *cutoffLayerCombo_ = nullptr, *microjointMode_ = nullptr;
  QDoubleSpinBox *microjointValue_ = nullptr, *microjointSize_ = nullptr;
  QLabel *error_ = nullptr;
  void confirm();
};
} // namespace ltc
