#pragma once
#include <QDialog>
#include <QMap>
#include <core/craft_intent.h>
class QLineEdit;
class QComboBox;
class QCheckBox;
class QGroupBox;
class QLabel;
class QFrame;
namespace ltc {
class DocumentController;
class BasicCraftDialog : public QDialog {
public:
  BasicCraftDialog(DocumentController &,CraftOperation,QWidget *owner);
private:
  DocumentController &controller_;
  CraftOperation operation_;
  CraftDraft draft_;
  QMap<QString,QLineEdit *> numbers_;
  QMap<QString,QComboBox *> choices_;
  QMap<QString,QCheckBox *> flags_;
  std::array<StartPriority,4> priority_{};
  std::array<QCheckBox *,4> priorityChecks_{};
  QGroupBox *leadIn_ = nullptr,*leadOut_ = nullptr,*leadPosition_ = nullptr,*scope_ = nullptr;
  QFrame *footer_ = nullptr;
  QLabel *error_ = nullptr;
  int baseHeight_ = 0;
  QLineEdit *number(QWidget *,const QString &,const QString &,const QString &,double,int,int);
  QComboBox *choice(QWidget *,const QString &,const QString &,const QStringList &,int,int,int);
  QCheckBox *flag(QWidget *,const QString &,const QString &,bool,int,int);
  QGroupBox *group(const QString &,const QRect &);
  void makeScope(const QRect &);
  void refreshConditional();
  void commit();
};
// Direct placement enters the persistent viewport tool; each click is atomic.
class BasicCraftMenu : public QDialog {
  Q_OBJECT
public:
  BasicCraftMenu(DocumentController &,CraftOperation,QWidget *owner);
signals:
  void directPlacementRequested(ltc::CraftOperation);
};
} // namespace ltc
