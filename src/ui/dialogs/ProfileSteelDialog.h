#pragma once
#include <QDialog>
#include <core/part_draw_spec.h>
class QComboBox;class QLineEdit;class QLabel;class QPushButton;
namespace ltc {
class DocumentController;
class ProfileSteelDialog : public QDialog {
public:
  explicit ProfileSteelDialog(DocumentController &,QWidget *owner=nullptr);
private:
  DocumentController &controller_;int page_=0;
  QComboBox *kind_,*axes_[2];QLineEdit *width_,*height_,*radius_,*wall_,*web_,*length_,*angles_[2];
  QWidget *section_,*ends_,*diagram_;QLabel *error_,*subtitle_;QPushButton *next_,*back_;
  void choose(int);void showPage(int);void advance();PartDrawSpec recipe() const;
};
}
