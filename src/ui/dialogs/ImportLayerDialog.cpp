#include "ImportLayerDialog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <algorithm>
namespace ltc {
ImportLayerDialog::ImportLayerDialog(DocumentController &controller,PreparedLayerImport prepared,QWidget *owner)
    :LayerDialog(owner,"importLayerDialog","IMPORT · LAYER MAPPING",
                 "Import "+QString::fromStdString(prepared.source.name),{664,375}),
      controller_(controller),prepared_(std::move(prepared)) {
  auto label=[&](const QString &text,QRect bounds) {
    auto *l=new QLabel(text,this);l->setGeometry(bounds);return l;
  };
  auto *evidence=label(prepared_.success?"Source keys read from DXF; marking intent is not inferred from names.":"Source validation failed; no part has been appended.",{24,86,616,25});
  evidence->setWordWrap(true);
  recognize_=new QCheckBox("Recognize marking layer",this);recognize_->setObjectName("importRecognize");recognize_->setGeometry(24,113,580,28);
  const bool supported=std::any_of(prepared_.evidence.begin(),prepared_.evidence.end(),[](const auto &e){return !e.sourceKeys.empty();});
  recognize_->setChecked(supported); recognize_->setEnabled(supported&&prepared_.success);
  recognize_->setToolTip(supported?"Explicit source-key mapping is supported; verified marking evidence alone can select L8 by default":"Reader provides no supported layer/marking capability; all new contours use L1");
  label("Reader evidence / source key",{24,151,325,23});
  label("Explicit supported mapping",{367,151,271,23});
  source_=new QComboBox(this);source_->setObjectName("importSourceKey");source_->setGeometry(24,177,325,32);
  std::set<std::string> keys;
  for(const auto &contour:prepared_.evidence)keys.insert(contour.sourceKeys.begin(),contour.sourceKeys.end());
  for(const auto &key:keys)source_->addItem(QString::fromStdString(key));
  if(keys.empty())source_->addItem("No supported source key");
  source_->setEnabled(supported&&prepared_.success);
  target_=new QComboBox(this);target_->setObjectName("importTarget");target_->setGeometry(367,177,271,32);
  target_->addItem("Use recognized default",QString());
  for(size_t i=0;i<controller.layerProject().layers.size();++i) {
    const auto &layer=controller.layerProject().layers[i];
    target_->addItem(QString("L%1 · %2").arg(i+1).arg(QString::fromStdString(layer.name)),QString::fromStdString(layer.id));
  }
  preview_=label("",{24,227,615,38});preview_->setObjectName("importMappingPreview");preview_->setWordWrap(true);
  preview_->setStyleSheet("background:#edf4f8;border:1px solid #cedde6;color:#395d73;padding:6px;");
  label("Append only after Import. Existing parts and their bindings are retained.",{24,270,615,22});
  acknowledge_=new QCheckBox("Use default mapping for unsupported source keys",this);acknowledge_->setObjectName("importAcknowledge");acknowledge_->setGeometry(24,291,615,22);
  const bool unknown=std::any_of(prepared_.evidence.begin(),prepared_.evidence.end(),[](const auto &e){return !e.supportedKey&&!e.sourceKeys.empty();});
  acknowledge_->setVisible(unknown);
  footer_->setText("New part only · no automatic CAM stages");apply_->setText("Import");apply_->setObjectName("importCommit");cancel_->setObjectName("importCancel");
  connect(recognize_,&QCheckBox::toggled,this,[this]{refresh();});
  connect(acknowledge_,&QCheckBox::toggled,this,[this]{refresh();});
  connect(source_,&QComboBox::currentIndexChanged,this,[this]{
    const auto found=options_.targets.find(source_->currentText().toStdString());
    const QSignalBlocker blocker(target_);
    target_->setCurrentIndex(found==options_.targets.end()?0:target_->findData(QString::fromStdString(found->second)));
    refresh();
  });
  connect(target_,&QComboBox::currentIndexChanged,this,[this]{
    const auto key=source_->currentText().toStdString();
    if(target_->currentIndex()==0)options_.targets.erase(key);
    else options_.targets[key]=target_->currentData().toString().toStdString();
    refresh();
  });
  connect(apply_,&QPushButton::clicked,this,[this]{
    QString error;
    if(controller_.commitImport(prepared_,options_,&error))accept();
    else {preview_->setText(error);apply_->setEnabled(false);}
  });
  refresh();
}
void ImportLayerDialog::refresh() {
  options_.recognize=recognize_->isChecked();options_.acknowledgeFallback=acknowledge_->isChecked();
  target_->setEnabled(recognize_->isEnabled()&&options_.recognize);
  acknowledge_->setEnabled(options_.recognize);
  if(!prepared_.success) {preview_->setText(prepared_.message);apply_->setEnabled(false);return;}
  try {
    const auto targets=resolveImportLayers(controller_.layerProject(),prepared_.evidence,options_);
    QStringList rows;
    for(size_t i=0;i<targets.size();++i) {
      const auto &e=prepared_.evidence[i];
      if(e.sourceKeys.contains(source_->currentText().toStdString()))
        rows<<QString("L%1").arg(QString::fromStdString(targets[i]).right(2).toInt());
    }
    rows.removeDuplicates();
    preview_->setText(options_.recognize?
      QString("Source %1 → %2. Explicit mapping overrides verified defaults. Existing parts are unchanged.").arg(source_->currentText(),rows.join(", ")):
      "Recognize marking layer is OFF: all new contours → L1. Source semantics and mapping are ignored.");
    apply_->setEnabled(!targets.empty()&&!controller_.layerWorkspace().busy);
  } catch(const LayerError &e) {preview_->setText(QString::fromUtf8(e.what()));apply_->setEnabled(false);}
}
}
