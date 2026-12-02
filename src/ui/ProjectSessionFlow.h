#pragma once
#include <QObject>
#include <QPointer>
#include "DocumentController.h"
#include <io/QtAtomicFileStore.h>
class QDialog;
class QWidget;
namespace ltc {
class DocumentController;
// Coordinates staged editable-project disk transactions and the dirty boundary.
class ProjectSessionFlow : public QObject {
public:
  explicit ProjectSessionFlow(DocumentController &, QObject *parent=nullptr,io::IAtomicFileStore *store=nullptr);
  void requestNew(QWidget *owner);
  void requestOpen(QWidget *owner);
  void requestSave(QWidget *owner);
  QDialog *activeDialog() const;
private:
  enum class Destination { None, New, Open };
  DocumentController &controller_;
  io::QtAtomicFileStore defaultStore_;
  io::IAtomicFileStore &store_;
  QPointer<QDialog> active_;
  Destination pending_=Destination::None;
  QString pendingOpenPath_;
  void clearPending();
  void transition(Destination, QWidget *);
  void continueTransition(QWidget *);
  void showSave(QWidget *);
  void showOpen(QWidget *);
  void track(QDialog *);
};
}
