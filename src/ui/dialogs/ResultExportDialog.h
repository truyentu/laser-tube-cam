#pragma once
#include <QDialog>
#include <QStringList>
#include <QPointer>
#include <functional>
#include <optional>
#include "../JobExportFlow.h"
#include <core/result_workflow.h>
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTextEdit;
class QScrollArea;
namespace ltc {
class DocumentController;
// B06 staged review plus approved G4 machine-neutral atomic export delta.
class ResultExportDialog final : public QDialog {
public:
  using DestinationChooser = std::function<QString(QWidget *, const QString &)>;
  ResultExportDialog(DocumentController &, const QString &currentId,
                     const QStringList &checkedIds, QWidget *owner = nullptr,
                     DestinationChooser chooser = {},
                     io::IAtomicFileStore *store = nullptr);
  void done(int result) override;
private:
  QPointer<DocumentController> controller_;
  QString currentId_;
  QStringList checkedIds_;
  LayerToken token_;
  std::function<QString(QWidget *, const QString &)> chooser_;
  io::IAtomicFileStore *store_ = nullptr;
  std::shared_ptr<const PreparedJobExport> prepared_;
  QWidget *header_, *footer_, *form_;
  QLabel *title_, *subtitle_, *caption_, *error_;
  QComboBox *scope_;
  QLineEdit *filename_;
  QPushButton *confirm_, *cancel_, *close_;
  QPushButton *write_;
  QLabel *writeError_, *receipt_;
  QScrollArea *receiptArea_;
  QLabel *footnote_;
  QTextEdit *preview_;
  QString requestedName_;
  bool writing_ = false;
  void buildForm();
  void buildFooter();
  QString summaryText() const;
  void setWriting(bool);
  void refreshContext();
  void completeWrite(const QString &);
  void buildPreview();
  void writeExport();
  void showError(const QString &);
  void arrange();
};
}
