#pragma once
#include "LayerDialogs.h"
#include "../DocumentController.h"
class QCheckBox;
namespace ltc {
class ImportLayerDialog : public LayerDialog {
public:
  ImportLayerDialog(DocumentController &,PreparedLayerImport,QWidget *owner=nullptr);
private:
  DocumentController &controller_;
  PreparedLayerImport prepared_;
  LayerImportOptions options_;
  QCheckBox *recognize_, *acknowledge_;
  QComboBox *source_, *target_;
  QLabel *preview_;
  void refresh();
};
}
