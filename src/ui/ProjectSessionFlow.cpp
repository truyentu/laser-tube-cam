#include "ProjectSessionFlow.h"
#include "DocumentController.h"
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QWidget>
namespace ltc {
namespace {
QLabel *label(QWidget *owner,const QString &text,QRect bounds) {
  auto *l=new QLabel(text,owner); l->setGeometry(bounds); return l;
}
class DirtyProjectDialog final : public QDialog {
public:
  explicit DirtyProjectDialog(QWidget *owner,bool toNew)
    :QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint) {
    setObjectName("dirtyProjectDialog");setWindowTitle("Unsaved changes");
    setFixedSize(430,266);setWindowModality(Qt::WindowModal);
    setStyleSheet("QDialog {background:#efefef;border:1px solid #9aadb9;} QLabel {color:#173d65;} "
      "QPushButton {background:#fafafa;color:#163b65;border:1px solid #aaa;padding:4px;} "
      "QPushButton[primary=true] {background:#e6effa;border-color:#668cbd;}");
    label(this,"Unsaved changes",{10,0,360,31});
    auto *close=new QPushButton(QStringLiteral("\u00d7"),this);close->setObjectName("dirtyClose");close->setGeometry(390,1,38,29);
    close->setStyleSheet("border:0;background:transparent;color:#555;font-size:18px;");
    close->setAutoDefault(false);connect(close,&QPushButton::clicked,this,&QDialog::reject);
    label(this,"Unsaved changes",{10,38,410,20})->setStyleSheet("font-weight:bold;color:#222;");
    label(this,"Save changes before changing the project?",{10,61,410,21});
    auto *rule=new QFrame(this);rule->setGeometry(1,94,428,1);rule->setStyleSheet("background:#aaa;");
    label(this,toNew?"Unsaved project changes. Destination: New project":"Unsaved project changes. Destination: Open project",{15,110,400,36});
    auto *discard=new QPushButton("Discard changes and continue",this);
    discard->setObjectName("dirtyDiscard");discard->setGeometry(15,162,400,42);discard->setAutoDefault(false);
    auto *footer=new QWidget(this);footer->setGeometry(1,218,428,47);footer->setStyleSheet("border-top:1px solid #aaa;");
    label(footer,"Staged until confirmed",{14,10,185,27})->setStyleSheet("color:#777;border:0;");
    auto *save=new QPushButton("Save project",footer);save->setObjectName("dirtySave");
    save->setProperty("primary",true);save->setGeometry(211,10,129,28);save->setDefault(true);
    auto *cancel=new QPushButton("Cancel",footer);cancel->setObjectName("dirtyCancel");
    cancel->setGeometry(349,10,65,28);cancel->setAutoDefault(false);
    connect(discard,&QPushButton::clicked,this,[this]{done(1);});
    connect(save,&QPushButton::clicked,this,[this]{done(2);});
    connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
    if(owner) {
      move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
      auto *shade=new QWidget(owner);shade->setGeometry(owner->rect());shade->setObjectName("processModalShade");
      shade->setStyleSheet("background:rgba(20,35,49,20);");shade->show();shade->raise();
      connect(this,&QDialog::finished,shade,&QWidget::hide);connect(this,&QObject::destroyed,shade,&QObject::deleteLater);
    }
  }
};
class SnapshotDialog final : public QDialog {
public:
  QPushButton *confirm;
  QLabel *message;
  QWidget *footer;
  bool save_;
  SnapshotDialog(QWidget *owner,bool save):QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),save_(save) {
    setObjectName(save?"saveSnapshotDialog":"openSnapshotDialog");
    setFixedSize(620,save?382:292);setWindowModality(Qt::WindowModal);
    const QString title=save?"Save project":"Open project";setWindowTitle(title);
    setStyleSheet("QDialog {background:#efefef;border:1px solid #9aadb9;} QLabel {color:#173d65;} "
      "QLineEdit {background:white;border:1px solid #aaa;padding:4px;} "
      "QPushButton {background:#fafafa;color:#163b65;border:1px solid #aaa;padding:4px;} "
      "QPushButton:disabled {color:#999;} QPushButton[primary=true] {background:#e6effa;border-color:#668cbd;}");
    label(this,title,{10,0,550,31});
    auto *close=new QPushButton(QStringLiteral("\u00d7"),this);close->setGeometry(580,1,38,29);
    close->setStyleSheet("border:0;background:transparent;color:#555;font-size:18px;");
    connect(close,&QPushButton::clicked,this,&QDialog::reject);
    label(this,title,{10,38,590,20})->setStyleSheet("font-weight:bold;color:#222;");
    label(this,save?"Editable project (.ltcp)":"Choose an editable project (.ltcp)",{10,61,590,21});
    auto *rule=new QFrame(this);rule->setGeometry(1,94,618,1);rule->setStyleSheet("background:#aaa;");
    message=label(this,"",{15,height()-94,590,37});message->setWordWrap(true);message->setObjectName("snapshotMessage");
    footer=new QWidget(this);footer->setGeometry(1,height()-48,618,47);
    footer->setStyleSheet("border-top:1px solid #aaa;");
    label(footer,"Staged until confirmed",{14,10,300,27})->setStyleSheet("color:#777;border:0;");
    confirm=new QPushButton(save?"Save project":"Open",footer);confirm->setObjectName("snapshotConfirm");
    confirm->setProperty("primary",true);confirm->setGeometry(save?425:465,10,save?105:65,28);confirm->setDefault(true);
    auto *cancel=new QPushButton("Cancel",footer);cancel->setObjectName("snapshotCancel");cancel->setGeometry(540,10,65,28);
    cancel->setAutoDefault(false);connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
    if(owner) {
      move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
      auto *shade=new QWidget(owner);shade->setObjectName("processModalShade");shade->setGeometry(owner->rect());shade->setStyleSheet("background:rgba(20,35,49,20);");shade->show();shade->raise();
      connect(this,&QDialog::finished,shade,&QWidget::hide);connect(this,&QObject::destroyed,shade,&QObject::deleteLater);
    }
  }
  void showError(const QString &error) {
    if(save_) {
      setFixedSize(620,424);footer->move(1,height()-48);
      message->setGeometry(15,334,590,31);
      message->setStyleSheet("background:#ffebe3;color:#a43f21;border-left:3px solid #cf653b;padding:6px;");
      if(auto *owner=parentWidget())move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
    }else {
      setFixedSize(620,336);footer->move(1,height()-48);
      message->setGeometry(15,244,590,33);
      message->setStyleSheet("background:#ffebe3;color:#a43f21;border-left:3px solid #cf653b;padding:6px;");
      if(auto *owner=parentWidget())move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
    }
    message->setText(error);message->show();message->raise();
  }
};
}
ProjectSessionFlow::ProjectSessionFlow(DocumentController &controller,QObject *parent,io::IAtomicFileStore *store)
  :QObject(parent),controller_(controller),store_(store?*store:defaultStore_) {}
QDialog *ProjectSessionFlow::activeDialog() const { return active_; }
void ProjectSessionFlow::clearPending() {pending_=Destination::None;pendingOpenPath_.clear();}
void ProjectSessionFlow::track(QDialog *dialog) {
  active_=dialog;dialog->setAttribute(Qt::WA_DeleteOnClose);
  connect(dialog,&QDialog::finished,this,[this,dialog]{if(active_==dialog)active_=nullptr;});
}
void ProjectSessionFlow::requestNew(QWidget *owner) { transition(Destination::New,owner); }
void ProjectSessionFlow::requestOpen(QWidget *owner) { transition(Destination::Open,owner); }
void ProjectSessionFlow::requestSave(QWidget *owner) {
  if(active_||controller_.layerWorkspace().busy)return;
  clearPending();showSave(owner);
}
void ProjectSessionFlow::transition(Destination to,QWidget *owner) {
  if(active_||controller_.layerWorkspace().busy)return;
  clearPending();pending_=to;
  if(to==Destination::Open)pendingOpenPath_=controller_.projectFilename();
  if(!controller_.isDirty()) {continueTransition(owner);return;}
  auto *dialog=new DirtyProjectDialog(owner,to==Destination::New);track(dialog);
  connect(dialog,&QDialog::finished,this,[this,owner](int choice){
    if(choice==2)showSave(owner);
    else if(choice==1)continueTransition(owner);
    else clearPending();
  });dialog->open();
}
void ProjectSessionFlow::continueTransition(QWidget *owner) {
  const auto to=pending_;pending_=Destination::None;
  if(to==Destination::New) {clearPending();controller_.newProject(true);}
  else if(to==Destination::Open) {showOpen(owner);clearPending();}
}
void ProjectSessionFlow::showSave(QWidget *owner) {
  auto *dialog=new SnapshotDialog(owner,true);track(dialog);
  const bool toNew=pending_==Destination::New;
  auto *intent=label(dialog,pending_==Destination::None?"Save the editable project.":
    toNew?"Continue with New project after saving.":"Continue with Open project after saving.",{15,107,590,28});
  label(dialog,"Project path (.ltcp)",{15,145,590,20});
  auto *filename=new QLineEdit(controller_.projectFilename().isEmpty()?"tube-job.ltcp":controller_.projectFilename(),dialog);
  filename->setObjectName("snapshotFilename");filename->setGeometry(15,166,590,31);
  auto *summary=label(dialog,QString("%1 part types\n%2 nesting results\nIncludes sources / demand / layers / revisions / order\nEmbedded source assets; editable project")
      .arg(controller_.doc().library.size()).arg(controller_.layerProject().results.size()),{15,215,590,102});
  summary->setStyleSheet("background:white;border:1px solid #bbb;padding:12px;");
  dialog->message->hide();
  const auto token=layerToken(controller_.layerProject(),controller_.layerWorkspace());
  connect(dialog->confirm,&QPushButton::clicked,this,[this,dialog,filename,owner,token,intent]{
    QString error;
    if(controller_.layerProject().generation!=token.generation||controller_.layerProject().contentRevision!=token.revision)
      error="Context changed - reopen this dialog";
    else if(controller_.saveProject(filename->text(),store_,&error)) {
      dialog->accept();continueTransition(owner);return;
    }
    clearPending();intent->setText("Save the editable project. Pending destination canceled.");
    dialog->showError(error);filename->setFocus();
  });
  connect(dialog,&QDialog::rejected,this,[this]{clearPending();});dialog->open();
}
void ProjectSessionFlow::showOpen(QWidget *owner) {
  auto *dialog=new SnapshotDialog(owner,false);track(dialog);
  label(dialog,"Project path (.ltcp)",{15,106,590,18});
  auto *filename=new QLineEdit(pendingOpenPath_,dialog);filename->setObjectName("snapshotFilename");filename->setGeometry(15,126,590,31);
  auto *summary=label(dialog,"Sources / demand / layers / revisions / order\nEmbedded assets are validated before replacing this workspace.",{15,169,590,64});
  summary->setStyleSheet("background:white;border:1px solid #bbb;padding:10px;");
  dialog->message->setGeometry(15,241,590,33);dialog->message->hide();
  const auto token=layerToken(controller_.layerProject(),controller_.layerWorkspace());
  connect(dialog->confirm,&QPushButton::clicked,this,[this,dialog,token,filename]{
    QString error;
    if(controller_.layerProject().generation!=token.generation||controller_.layerProject().contentRevision!=token.revision)
      error="Context changed - reopen this dialog";
    else if(controller_.openProject(filename->text(),store_,&error)) {dialog->accept();return;}
    clearPending();dialog->showError(error);
  });dialog->open();
}
}
