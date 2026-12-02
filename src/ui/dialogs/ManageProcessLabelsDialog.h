#pragma once
#include <QDialog>
#include <core/process_labels.h>
#include <cstdint>
class QLineEdit;class QRadioButton;class QLabel;
namespace ltc {
class DocumentController;
class ManageProcessLabelsDialog : public QDialog {
public:explicit ManageProcessLabelsDialog(DocumentController &,QWidget *owner=nullptr);
private:DocumentController &controller_;QLineEdit *fields_[7];QRadioButton *custom_;QLabel *error_;QWidget *diagram_;
  std::uint64_t generation_=0,revision_=0;void confirm();
};
}
