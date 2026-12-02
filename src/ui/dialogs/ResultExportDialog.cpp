#include "ResultExportDialog.h"
#include "../DocumentController.h"
#include <io/QtAtomicFileStore.h>
#include <QComboBox>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QTextEdit>
#include <QStyle>
#include <QTimer>
#include <algorithm>

namespace ltc {
namespace {
QLabel *label(QWidget *owner,const QString &text,QRect bounds) {
  auto *item=new QLabel(text,owner);item->setGeometry(bounds);return item;
}
const char *errorStyle="background:#ffebe3;color:#a43f21;border-left:3px solid #cf653b;padding:7px 10px;";
}
ResultExportDialog::ResultExportDialog(DocumentController &controller,const QString &currentId,
    const QStringList &checkedIds,QWidget *owner,DestinationChooser chooser,io::IAtomicFileStore *store)
    :QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),controller_(&controller),currentId_(currentId),checkedIds_(checkedIds),
     token_(layerToken(controller.layerProject(),controller.layerWorkspace())),chooser_(std::move(chooser)),store_(store) {
  setObjectName("resultExportDialog");setWindowTitle("Export processing package");
  setWindowModality(Qt::WindowModal);setFixedSize(620,400);
  setStyleSheet("QDialog {background:#efefef;border:1px solid #9aadb9;} QLabel {color:#173d65;} "
    "QLineEdit,QComboBox {background:white;border:1px solid #aaa;padding:4px;} "
    "QPushButton {background:#fafafa;color:#163b65;border:1px solid #aaa;padding:4px;} "
    "QPushButton[primary=true] {background:#e6effa;border-color:#668cbd;} "
    "QPushButton:disabled {background:#eee;color:#929292;border-color:#c4c4c4;}");
  buildForm();buildFooter();
  connect(&controller,&QObject::destroyed,this,[this]{writing_=false;QDialog::reject();});
  const auto refresh=[this]{refreshContext();};
  connect(&controller,&DocumentController::documentChanged,this,refresh);
  connect(&controller,&DocumentController::selectionChanged,this,refresh);
  connect(&controller,&DocumentController::currentPartChanged,this,refresh);
  connect(&controller,&DocumentController::layersChanged,this,refresh);
  if(owner) {
    auto *shade=new QWidget(owner);shade->setObjectName("processModalShade");shade->setGeometry(owner->rect());
    shade->setStyleSheet("background:rgba(20,35,49,20);");shade->show();shade->raise();
    connect(this,&QDialog::finished,shade,&QWidget::hide);
    connect(this,&QObject::destroyed,shade,&QObject::deleteLater);
  }
  arrange();
}
void ResultExportDialog::buildForm() {
  caption_=label(this,"Export processing package",{10,0,550,31});
  close_=new QPushButton(QStringLiteral("×"),this);close_->setObjectName("exportClose");close_->setAutoDefault(false);
  close_->setStyleSheet("border:0;background:transparent;color:#555;font-size:18px;");
  connect(close_,&QPushButton::clicked,this,&QDialog::reject);
  header_=new QWidget(this);header_->setGeometry(1,31,618,65);
  header_->setStyleSheet("border-top:1px solid #ccc;border-bottom:1px solid #aaa;");
  title_=label(header_,"Export processing package",{10,7,590,20});title_->setStyleSheet("font-weight:bold;color:#222;border:0;");
  subtitle_=label(header_,"Machine-neutral CAM job · .ltcp",{10,31,590,21});subtitle_->setStyleSheet("border:0;");
  form_=new QWidget(this);form_->setGeometry(1,96,618,256);
  label(form_,"Results",{14,17,400,30});scope_=new QComboBox(form_);scope_->setObjectName("exportScope");
  scope_->setGeometry(444,20,160,24);scope_->addItems({"Current result","Checked results","All results"});
  label(form_,"File name",{14,65,590,20});filename_=new QLineEdit("tube-job.ltcp",form_);
  filename_->setObjectName("exportFilename");filename_->setGeometry(14,87,590,31);
  auto *info=label(form_,QString("%1 available results\nMachine-neutral CAM job\nBuild preview does not write a file\nNo machine connection")
    .arg(controller_->layerProject().results.size()),{14,136,590,106});
  info->setObjectName("exportInfo");info->setStyleSheet("background:white;border:1px solid #bbb;padding:12px;");
  error_=label(this,"",{15,350,590,48});error_->setObjectName("exportError");error_->setWordWrap(true);error_->setStyleSheet(errorStyle);error_->hide();
  preview_=new QTextEdit(this);preview_->setObjectName("exportPreviewText");preview_->setReadOnly(true);
  preview_->setStyleSheet("background:white;border:1px solid #bbb;color:#173d65;padding:12px;");preview_->hide();
  writeError_=label(this,"",{15,376,790,48});writeError_->setObjectName("exportWriteError");
  writeError_->setWordWrap(true);writeError_->setStyleSheet(errorStyle);writeError_->hide();
  receiptArea_=new QScrollArea(this);receiptArea_->setObjectName("exportReceiptArea");
  receiptArea_->setGeometry(15,376,790,48);receiptArea_->setFrameShape(QFrame::NoFrame);
  receiptArea_->setWidgetResizable(true);
  receipt_=label(nullptr,"",{});receipt_->setObjectName("exportReceipt");receipt_->setWordWrap(true);
  receipt_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  receipt_->setStyleSheet("background:#e8f4e9;color:#225e30;border-left:3px solid #509563;padding:7px 10px;");
  receiptArea_->setWidget(receipt_);receipt_->hide();receiptArea_->hide();
}
void ResultExportDialog::buildFooter() {
  footer_=new QWidget(this);footer_->setStyleSheet("border-top:1px solid #aaa;");
  footnote_=label(footer_,"Staged until confirmed",{14,10,450,27});footnote_->setObjectName("exportFootnote");
  footnote_->setStyleSheet("color:#777;border:0;");
  write_=new QPushButton("Export .ltcp…",footer_);write_->setObjectName("exportWrite");
  write_->setProperty("primary",true);write_->setAutoDefault(false);write_->hide();
  confirm_=new QPushButton("Build review preview",footer_);confirm_->setObjectName("exportBuildPreview");
  confirm_->setProperty("primary",true);confirm_->setDefault(true);
  cancel_=new QPushButton("Cancel",footer_);cancel_->setObjectName("exportCancel");cancel_->setAutoDefault(false);
  connect(confirm_,&QPushButton::clicked,this,[this]{buildPreview();});
  connect(cancel_,&QPushButton::clicked,this,&QDialog::reject);
  connect(write_,&QPushButton::clicked,this,[this]{writeExport();});
}
void ResultExportDialog::arrange() {
  const int w=width();close_->setGeometry(w-40,1,38,29);caption_->resize(w-60,31);
  header_->resize(w-2,65);title_->resize(w-25,20);subtitle_->resize(w-25,21);
  footer_->setGeometry(1,height()-48,w-2,47);const bool preview=bool(prepared_);
  confirm_->setGeometry(w-(preview?154:215),10,preview?65:127,27);
  cancel_->setGeometry(w-80,10,65,27);write_->setGeometry(w-254,10,90,27);
  if(prepared_)preview_->setGeometry(15,110,790,(writeError_->isHidden()&&receipt_->isHidden())?316:254);
  receiptArea_->setVisible(!receipt_->isHidden());
  if(!receipt_->isHidden()) {
    const int textWidth=receiptArea_->width()-style()->pixelMetric(QStyle::PM_ScrollBarExtent);
    receipt_->setMinimumHeight(std::max(48,receipt_->heightForWidth(textWidth)));
  }
  if(auto *owner=parentWidget())move(owner->mapToGlobal(QPoint((owner->width()-w)/2,(owner->height()-height())/2)));
}
void ResultExportDialog::showError(const QString &message) {
  setFixedSize(620,456);error_->setText(message);error_->show();arrange();
}
void ResultExportDialog::buildPreview() {
  if(writing_)return;if(prepared_){accept();return;}
  const auto name=filename_->text().trimmed();
  static const QRegularExpression valid(QStringLiteral(R"(^[^<>:"/\\|?*\x00-\x1f]+\.ltcp$)"),QRegularExpression::CaseInsensitiveOption);
  if(!valid.match(name).hasMatch()){showError("Use a filename ending in .ltcp (no path).");filename_->setFocus();return;}
  if(!controller_||token_!=layerToken(controller_->layerProject(),controller_->layerWorkspace())) {
    showError("Context changed - reopen this dialog");return;
  }
  const auto scope=static_cast<ResultScope>(scope_->currentIndex());QString error;
  QString guardSummary;
  if(!controller_->buildResultExportSummary(scope,currentId_,checkedIds_,&guardSummary,&error)){showError(error);return;}
  prepared_=controller_->prepareJobExport(scope,currentId_,checkedIds_,&error);
  if(!prepared_){showError(error);return;}
  requestedName_=name;preview_->setPlainText(summaryText());form_->hide();error_->hide();
  setFixedSize(820,488);caption_->setText("Export review preview");title_->setText("Export review preview");
  subtitle_->setText("Validated machine-neutral CAM job · no file written yet");preview_->show();write_->show();
  confirm_->setObjectName("exportDone");confirm_->setText("Done");confirm_->setProperty("primary",false);
  confirm_->setDefault(false);confirm_->style()->unpolish(confirm_);confirm_->style()->polish(confirm_);
  footnote_->setText("Preview only · no file written");arrange();
}
QString ResultExportDialog::summaryText() const {
  const auto &job=prepared_->document.job;
  QStringList lines{"MACHINE-NEUTRAL CAM JOB — .ltcp","Requested name: "+requestedName_,
    QString("Scope: %1").arg(job.scope==JobPreviewScope::All?"All results":job.scope==JobPreviewScope::Checked?"Checked results":"Current result"),
    QString("Results: %1").arg(job.results.size()),""};
  for(const auto &result:job.results) {
    QStringList order;
    for(const auto &entry:result.order)
      order<<QString::fromStdString(entry.placementId+"/"+entry.contour.localId);
    const auto &stock=*result.stock;
    lines<<QString("Result %1 · %2").arg(QString::fromStdString(result.id),QString::fromStdString(stock.name));
    lines<<QString("%1 placements × %2 repeat; contour order: %3").arg(result.placementItems.size()).arg(stock.repeats).arg(order.join(QStringLiteral(" → ")));
    lines<<QString("Stock: %1 mm · Spacing: %2 mm · Reserved tail: %3 mm").arg(stock.lengthMm).arg(stock.gapMm).arg(stock.reservedTailMm);
    lines<<QString("Used span: %1 mm · Remnant: %2 mm").arg(stock.usedSpanMm).arg(stock.lengthMm-stock.usedSpanMm)<<"";
  }
  lines<<"Includes validated chart paths, surface normals and layer intent."<<"No machine connection.";
  return lines.join('\n');
}
void ResultExportDialog::setWriting(bool busy) {
  writing_=busy;for(auto *button:{write_,confirm_,cancel_,close_})button->setEnabled(!busy);
  write_->setText(busy?"Writing…":"Export .ltcp…");
  if(busy)footnote_->setText("Writing the validated snapshot");
}
void ResultExportDialog::refreshContext() {
  if(writing_||!prepared_||!controller_||controller_->isJobExportCurrent(prepared_))return;
  write_->setEnabled(false);receipt_->hide();writeError_->setText("Context changed — reopen this dialog. No new file was written.");
  writeError_->show();arrange();
}
void ResultExportDialog::writeExport() {
  if(writing_||!prepared_||!controller_)return;refreshContext();if(!write_->isEnabled())return;
  QPointer<ResultExportDialog> alive(this);
  const auto path=chooser_?chooser_(this,requestedName_):QFileDialog::getSaveFileName(this,"Choose export destination",requestedName_,"CAM job (*.ltcp)");
  if(!alive)return;if(path.isEmpty()){refreshContext();return;}
  if(!controller_||!controller_->isJobExportCurrent(prepared_)){refreshContext();return;}
  setWriting(true);
  QTimer::singleShot(0,this,[this,path]{completeWrite(path);});
}
void ResultExportDialog::completeWrite(const QString &path) {
  if(!controller_){writing_=false;QDialog::reject();return;}
  io::QtAtomicFileStore actual;QString error;
  QPointer<ResultExportDialog> alive(this);
  const auto result=controller_->writeJobExport(prepared_,path,store_?*store_:actual,&error);
  if(!alive)return;
  if(!controller_){writing_=false;QDialog::reject();return;}
  setWriting(false);
  if(!result) {
    receipt_->hide();writeError_->setText(error+"\nExisting file was preserved. Choose another destination or retry.");
    writeError_->show();footnote_->setText("Preview only · no file written");arrange();refreshContext();return;
  }
  writeError_->hide();receipt_->setText(QString("File: %1\nBytes: %2 · Project save state unchanged.").arg(result->path).arg(result->bytes));
  receipt_->show();subtitle_->setText("Wrote machine-neutral CAM job");footnote_->setText("Export complete");arrange();
  // A late receipt belongs to the original snapshot. Do not acknowledge/replay
  // any newer document action. Retain this truthful receipt but disable rewrite.
  if(!controller_->isJobExportCurrent(prepared_))write_->setEnabled(false);
}
void ResultExportDialog::done(int result) {
  if(writing_)return;if(controller_)controller_->cancelJobExport(prepared_);QDialog::done(result);
}
} // namespace ltc
