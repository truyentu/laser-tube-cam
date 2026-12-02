#include "BasicCraftDialogs.h"
#include "../DocumentController.h"
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QFontMetrics>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QRegularExpression>
#include <limits>
namespace ltc {
namespace {
QLabel *label(QWidget *p,const QString &text,QRect rect,bool note=false) {
  auto *l=new QLabel(text,p);l->setGeometry(rect);
  if(note)l->setStyleSheet("color:#777;font-size:10px;");
  return l;
}
void center(QDialog *dialog,QWidget *owner) {
  if(owner)dialog->move(owner->mapToGlobal(QPoint((owner->width()-dialog->width())/2,(owner->height()-dialog->height())/2)));
}
const QStringList priorityLabels{"Near end","Far end","Long-side midpoint","Maximum Z coordinate"};
const QString dialogStyle=
  "QDialog {background:#f0f0f0;border:1px solid #97a7ba;}"
  "QLabel,QGroupBox,QCheckBox {color:#123b64;font:11px 'Segoe UI';background:transparent;}"
  "QGroupBox {border:1px solid #b9b9b9;margin-top:7px;} QGroupBox::title {subcontrol-origin:margin;left:10px;padding:0 5px;}"
  "QLineEdit,QComboBox {color:#123b64;font:11px 'Segoe UI';background:white;border:1px solid #aaa;padding:2px 4px;}"
  "QLineEdit:disabled,QComboBox:disabled {color:#8c9eb1;background:#fafafa;border-color:#d5d5d5;}"
  "QCheckBox {spacing:5px;} QPushButton {color:#222;font:11px 'Segoe UI';background:#fafafa;border:1px solid #aaa;}"
  "QPushButton:hover {background:#e5effa;} QPushButton:disabled {color:#999;}";
}
QGroupBox *BasicCraftDialog::group(const QString &title,const QRect &rect) {
  auto *box=new QGroupBox(title,this);box->setGeometry(rect);return box;
}
QLineEdit *BasicCraftDialog::number(QWidget *parent,const QString &id,const QString &caption,const QString &unit,double value,int y,int inputWidth) {
  auto *row=new QWidget(parent);row->setObjectName(id+"Row");row->setGeometry(10,y,parent->width()-20,25);
  const int inputX=row->width()-inputWidth-26;
  label(row,caption,{0,0,inputX-4,24});
  auto *edit=new QLineEdit(QString::number(value,'g',12),row);edit->setObjectName(id);edit->setGeometry(inputX,1,inputWidth,23);
  label(row,unit,{inputX+inputWidth+6,0,24,24},true);numbers_[id]=edit;return edit;
}
QComboBox *BasicCraftDialog::choice(QWidget *parent,const QString &id,const QString &caption,const QStringList &items,int value,int y,int comboWidth) {
  auto *row=new QWidget(parent);row->setObjectName(id+"Row");row->setGeometry(10,y,parent->width()-20,25);
  label(row,caption,{0,0,row->width()-comboWidth-4,24});
  auto *combo=new QComboBox(row);combo->setObjectName(id);combo->setGeometry(row->width()-comboWidth,1,comboWidth,23);
  combo->addItems(items);combo->setCurrentIndex(value);choices_[id]=combo;
  connect(combo,&QComboBox::currentIndexChanged,this,[this]{refreshConditional();});return combo;
}
QCheckBox *BasicCraftDialog::flag(QWidget *parent,const QString &id,const QString &caption,bool value,int x,int y) {
  auto *check=new QCheckBox(caption,parent);check->setObjectName(id);check->setGeometry(x,y,parent->width()-x-8,24);
  check->setChecked(value);flags_[id]=check;
  connect(check,&QCheckBox::toggled,this,[this]{refreshConditional();});return check;
}
void BasicCraftDialog::makeScope(const QRect &rect) {
  scope_=group("Applied to",rect);
  label(scope_,"Scope",{10,23,100,20});
  auto *scope=new QComboBox(scope_);scope->setObjectName("craftScope");
  scope->setGeometry(10,47,operation_==CraftOperation::Lead?165:rect.width()-20,23);
  scope->addItems({"Selected graphics","All current-part graphics"});scope->setCurrentIndex(draft_.request.all?1:0);choices_["craftScope"]=scope;
  flag(scope_,"craftCutoff","Cutoff lines",draft_.request.cutoff,10,78)->setFixedWidth(80);
  flag(scope_,"craftHole","Surface holes",draft_.request.hole,92,78);
  label(scope_,"Current part only; never the whole library.",{10,106,rect.width()-20,17},true);
}
BasicCraftDialog::BasicCraftDialog(DocumentController &c,CraftOperation op,QWidget *owner)
  :QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint),controller_(c),operation_(op),draft_(c.beginCraft(op)) {
  const QStringList titles{"Batch set starting point","Lead","Cutting seam compensation","Batch set microjoints"};
  const QStringList subtitles{"Position starts using the selected settings","Lead-in / lead-out parameters and application scope","Current part only - validated contour offsets on Apply","Retain small uncut connections on matching contours"};
  const int index=static_cast<int>(op);const auto title=titles[index];
  setObjectName("basicCraftDialog");setWindowTitle(title);setWindowModality(Qt::WindowModal);setStyleSheet(dialogStyle);
  const QSize sizes[]{QSize(576,606),QSize(390,638),QSize(620,444),QSize(800,464)};
  setFixedSize(sizes[index]);baseHeight_=height();
  auto *bar=new QFrame(this);bar->setObjectName("craftTitleBar");bar->setGeometry(1,1,width()-2,31);
  bar->setStyleSheet("QFrame#craftTitleBar {background:#f4f4f4;border-bottom:1px solid #ccc;}");
  label(bar,QStringLiteral("▪ ")+title,{9,0,width()-60,30});
  auto *close=new QPushButton(QStringLiteral("×"),bar);close->setObjectName("craftClose");close->setGeometry(width()-41,0,37,29);
  close->setStyleSheet("border:0;background:transparent;font-size:20px;color:#666;");connect(close,&QPushButton::clicked,this,&QDialog::reject);
  auto *heading=new QFrame(this);heading->setObjectName("craftHeading");heading->setGeometry(1,32,width()-2,64);
  heading->setStyleSheet("QFrame#craftHeading {border-bottom:1px solid #bbb;}");
  if(op==CraftOperation::Lead)heading->setFixedHeight(44);
  label(heading,title,{10,7,width()-20,21})->setStyleSheet("font-weight:bold;font-size:14px;color:#111;");
  label(heading,subtitles[index],op==CraftOperation::Lead?QRect(10,28,width()-20,16):QRect(10,30,width()-20,22));
  if(op==CraftOperation::Start) {
    const auto &s=std::get<StartIntent>(draft_.request.settings);priority_=s.priority;
    makeScope({10,110,271,138});
    auto *accuracy=group("Accuracy",{293,110,271,69});number(accuracy,"craftAccuracy","Same-point tolerance","mm",s.accuracy,28,84);
    auto *cutoff=group("Cutoff start",{10,260,271,112});
    choice(cutoff,"craftStartMethod","Method",{"Angle with Z-axis","Priority order"},static_cast<int>(s.method),29,130);
    number(cutoff,"craftStartAngle","Section angle",QStringLiteral("°"),s.angle,57,84);
    label(cutoff,"Manual: near / far is relative to Y=0.",{10,87,250,20},true);
    auto *priority=group("Surface-hole priority",{293,260,271,239});
    auto *box=new QFrame(priority);box->setGeometry(10,32,249,134);box->setStyleSheet("QFrame {background:white;border:1px solid #aaa;}");
    for(int i=0;i<4;++i) {
      auto *check=new QCheckBox(priorityLabels[static_cast<int>(priority_[i])],box);check->setGeometry(6,7+31*i,209,24);
      check->setObjectName(QString("craftPriority%1").arg(i));check->setChecked(s.enabled[static_cast<int>(priority_[i])]);priorityChecks_[i]=check;
      auto *up=new QPushButton(QStringLiteral("↑"),box);up->setObjectName(QString("craftPriorityUp%1").arg(i));up->setGeometry(219,8+31*i,24,23);up->setEnabled(i>0);
      connect(up,&QPushButton::clicked,this,[this,i] {
        std::array<bool,4> enabled{};for(int n=0;n<4;++n)enabled[static_cast<int>(priority_[n])]=priorityChecks_[n]->isChecked();
        std::swap(priority_[i],priority_[i-1]);
        for(int n=0;n<4;++n){priorityChecks_[n]->setText(priorityLabels[static_cast<int>(priority_[n])]);priorityChecks_[n]->setChecked(enabled[static_cast<int>(priority_[n])]);}
      });
    }
    flag(priority,"craftAvoidCorner","Corner avoidance",s.avoidCorner,10,173);flag(priority,"craftAvoidVertex","Avoid vertices",s.avoidVertex,10,200);
    auto *note=label(this,"Apply calculates supported contour starts; invalid settings preserve committed paths. Cutoff priority uses the same reviewed list.",{10,510,554,40},true);note->setWordWrap(true);
  } else if(op==CraftOperation::Lead) {
    const auto &s=std::get<LeadIntent>(draft_.request.settings);
    auto makeLead=[&](bool incoming) {
      auto *box=group(incoming?"Lead-in parameters":"Lead-out parameters",{10,90,368,112});
      const auto &end=incoming?s.in:s.out;const QString prefix=incoming?"craftIn":"craftOut";
      choice(box,prefix+"Type","Type",{"None (N/A)","Straight","Straight + Arc"},static_cast<int>(end.type),24,164);
      number(box,prefix+"Angle","Angle",QStringLiteral("°"),end.angle,51,84);
      number(box,prefix+"Length","Length","mm",end.length,77,84);
      number(box,prefix+"Radius","Arc radius","mm",end.radius,103,84);return box;
    };
    leadIn_=makeLead(true);leadOut_=makeLead(false);
    leadPosition_=group("Lead position",{10,320,368,131});
    flag(leadPosition_,"craftSectionPosition","Set cutoff start position",s.sectionPosition,10,23);
    number(leadPosition_,"craftSectionAngle","Clockwise from Z",QStringLiteral("°"),s.sectionAngle,49,84);
    flag(leadPosition_,"craftHolePosition","Change surface-hole position",s.holePosition,10,73);
    choice(leadPosition_,"craftHoleSide","Hole start",{"Near end","Far end","Long side","Vertex"},s.holeSide,99,164);
    makeScope({10,466,368,138});
  } else if(op==CraftOperation::Compensation) {
    const auto &s=std::get<CompensationIntent>(draft_.request.settings);
    number(this,"craftDistance","Compensation","mm",s.distance,116,94);
    numbers_["craftDistance"]->parentWidget()->setGeometry(15,116,590,25);
    numbers_["craftDistance"]->move(470,1);
    for(auto *unit:numbers_["craftDistance"]->parentWidget()->findChildren<QLabel*>())
      if(unit->text()=="mm")unit->setGeometry(568,0,22,24);
    choice(this,"craftDirection","Style",{"Automatic","Inward","Outward"},static_cast<int>(s.side),164,160);
    choices_["craftDirection"]->parentWidget()->setGeometry(15,164,590,25);
    choices_["craftDirection"]->move(430,1);
    choice(this,"craftCorner","Corner processing",{"Sharp 90°","Round"},static_cast<int>(s.corner),260,160);
    choices_["craftCorner"]->parentWidget()->setGeometry(300,260,305,25);
    choices_["craftCorner"]->parentWidget()->findChild<QLabel*>()->setGeometry(0,0,140,24);
    choices_["craftCorner"]->setGeometry(145,1,160,23);
    flag(this,"craftExtended","Allow extended style",s.allowExtended,300,292);
    choice(this,"craftExtendedMode","Extended style",{"Max cutting","Min cutting"},static_cast<int>(s.extendedMode),320,160);
    choices_["craftExtendedMode"]->parentWidget()->setGeometry(300,320,305,25);
    choices_["craftExtendedMode"]->parentWidget()->findChild<QLabel*>()->setGeometry(0,0,140,24);
    choices_["craftExtendedMode"]->setGeometry(145,1,160,23);
    choice(this,"craftScope","Applied to",{"Selected graphics","All contours in current part"},draft_.request.all?1:0,212,160);
    choices_["craftScope"]->parentWidget()->setGeometry(15,212,590,25);
    auto *scope=choices_["craftScope"];scope->ensurePolished();
    const int scopeWidth=qMax(160,scope->fontMetrics().horizontalAdvance(scope->itemText(1))+36);
    scope->setGeometry(590-scopeWidth,1,scopeWidth,23);
    flag(this,"craftCutoff","Apply to cutoff lines",draft_.request.cutoff,15,260);
    flag(this,"craftHole","Apply to holes",draft_.request.hole,15,308);
    flags_["craftCutoff"]->setFixedWidth(270);flags_["craftHole"]->setFixedWidth(270);
    auto *note=label(this,"Apply commits changed settings and paths once; dependent results become stale. Cancel and no-op preserve revisions.",{15,350,590,36},true);note->setWordWrap(true);
  } else {
    const auto &s=std::get<MicrojointIntent>(draft_.request.settings);
    makeScope({10,110,383,138});
    auto *range=group("Contour path-length range",{10,260,383,140});
    choice(range,"craftRange","Apply to",{"Any size","Below minimum","Above maximum","Between min / max"},static_cast<int>(s.range),28,130);
    number(range,"craftMinimum","Minimum path length","mm",s.minimum,56,84);
    number(range,"craftMaximum","Maximum path length","mm",s.maximum,84,84);
    label(range,"Path length along contour, not bounding-box size.",{10,111,363,20},true);
    auto *filter=group("Type filter",{405,110,383,82});
    flag(filter,"craftPseudo","Pseudo-cutoff lines",draft_.request.pseudo,10,25);
    label(filter,"Pseudo-cutoff producer unavailable for current sources.",{10,52,363,20},true);
    auto *settings=group("Microjoint settings",{405,206,383,164});
    choice(settings,"craftJointMethod","Method",{"By count","By interval"},static_cast<int>(s.method),28,130);
    number(settings,"craftCount","Joint count","",s.count,56,84);number(settings,"craftInterval","Joint interval","mm",s.interval,56,84);
    number(settings,"craftWidth","Uncut width","mm",s.width,84,84);
    flag(settings,"craftMoveStart","Move start to a microjoint",s.moveStart,10,110);
    label(settings,"Apply calculates gaps on supported closed Cut contours.",{10,137,363,20},true);
  }
  error_=label(this,"",{10,height()-49,width()-20,33});error_->setObjectName("craftError");error_->setWordWrap(true);
  error_->setStyleSheet("background:#ffebe2;color:#9b3215;border-left:3px solid #c65b36;padding:4px;font-size:10px;");error_->hide();
  footer_=new QFrame(this);footer_->setObjectName("craftFooter");footer_->setGeometry(1,height()-49,width()-2,48);
  footer_->setStyleSheet("QFrame#craftFooter {border-top:1px solid #aaa;}");
  label(footer_,"Staged until Apply",{14,13,150,24},true);
  auto *apply=new QPushButton("Apply",footer_);apply->setObjectName("craftApply");apply->setGeometry(width()-155,11,65,27);apply->setDefault(true);
  apply->setStyleSheet("background:#e8f0fc;border:1px solid #7497c5;color:#123b64;");
  auto *cancel=new QPushButton("Cancel",footer_);cancel->setObjectName("craftCancel");cancel->setGeometry(width()-81,11,65,27);
  connect(apply,&QPushButton::clicked,this,[this]{commit();});connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
  refreshConditional();center(this,owner);
  if(owner) {
    auto *shade=new QWidget(owner);shade->setObjectName("craftModalShade");shade->setGeometry(owner->rect());shade->setStyleSheet("background:rgba(0,0,0,45);");shade->show();shade->raise();
    connect(this,&QDialog::finished,shade,&QObject::deleteLater);connect(this,&QObject::destroyed,shade,&QObject::deleteLater);
  }
}
void BasicCraftDialog::refreshConditional() {
  auto row=[&](const QString &id,bool on){if(auto *widget=findChild<QWidget*>(id+"Row"))widget->setVisible(on);};
  if(operation_==CraftOperation::Start&&choices_.contains("craftStartMethod"))row("craftStartAngle",choices_["craftStartMethod"]->currentIndex()==0);
  if(operation_==CraftOperation::Lead&&leadIn_&&leadOut_&&leadPosition_&&scope_&&footer_) {
    int top=84;
    for(const auto &pair:{std::make_pair(QString("craftIn"),leadIn_),std::make_pair(QString("craftOut"),leadOut_)}) {
      const auto &prefix=pair.first;const int type=choices_[prefix+"Type"]->currentIndex();
      row(prefix+"Angle",type!=0);row(prefix+"Length",type!=0);row(prefix+"Radius",type==2);
      const int boxHeight=type==0?60:type==2?138:112;pair.second->setGeometry(10,top,368,boxHeight);top+=boxHeight+6;
    }
    leadPosition_->move(10,top);top+=137;scope_->setGeometry(10,top,368,126);top+=132;
    baseHeight_=top+49;setFixedHeight(baseHeight_+(error_&&error_->isVisible()?42:0));footer_->move(1,height()-49);
    if(error_)error_->move(10,baseHeight_-50);
    numbers_["craftSectionAngle"]->setEnabled(flags_["craftSectionPosition"]->isChecked());
    choices_["craftHoleSide"]->setEnabled(flags_["craftHolePosition"]->isChecked());
    center(this,parentWidget());
  }
  if(operation_==CraftOperation::Microjoint&&choices_.contains("craftJointMethod")&&numbers_.contains("craftMaximum")) {
    row("craftCount",choices_["craftJointMethod"]->currentIndex()==0);row("craftInterval",choices_["craftJointMethod"]->currentIndex()==1);
    const bool range=choices_["craftRange"]->currentIndex()!=0;numbers_["craftMinimum"]->setEnabled(range);numbers_["craftMaximum"]->setEnabled(range);
  }
  if(operation_==CraftOperation::Compensation&&choices_.contains("craftExtendedMode"))
    choices_["craftExtendedMode"]->setEnabled(flags_["craftExtended"]->isChecked());
}
void BasicCraftDialog::commit() {
  auto value=[&](const QString &id) {
    static const QRegularExpression syntax(QStringLiteral(R"(^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?$)"));
    const auto text=numbers_[id]->text().trimmed();bool ok=false;const auto n=QLocale::c().toDouble(text,&ok);
    return ok&&syntax.match(text).hasMatch()?n:std::numeric_limits<double>::quiet_NaN();
  };
  auto index=[&](const QString &id){return choices_[id]->currentIndex();};
  auto checked=[&](const QString &id){return flags_[id]->isChecked();};
  draft_.request.all=index("craftScope")==1;draft_.request.cutoff=checked("craftCutoff");draft_.request.hole=checked("craftHole");
  if(operation_==CraftOperation::Start) {
    auto &s=std::get<StartIntent>(draft_.request.settings);s.accuracy=value("craftAccuracy");s.angle=value("craftStartAngle");s.method=static_cast<StartMethod>(index("craftStartMethod"));s.priority=priority_;
    for(int i=0;i<4;++i)s.enabled[static_cast<int>(priority_[i])]=priorityChecks_[i]->isChecked();
    s.avoidCorner=checked("craftAvoidCorner");s.avoidVertex=checked("craftAvoidVertex");
  } else if(operation_==CraftOperation::Lead) {
    auto &s=std::get<LeadIntent>(draft_.request.settings);
    auto read=[&](const QString &p,LeadEndIntent &end){end.type=static_cast<LeadType>(index(p+"Type"));end.angle=value(p+"Angle");end.length=value(p+"Length");end.radius=value(p+"Radius");};
    read("craftIn",s.in);read("craftOut",s.out);s.sectionPosition=checked("craftSectionPosition");s.holePosition=checked("craftHolePosition");s.sectionAngle=value("craftSectionAngle");s.holeSide=index("craftHoleSide");
  } else if(operation_==CraftOperation::Compensation) {
    auto &s=std::get<CompensationIntent>(draft_.request.settings);s.distance=value("craftDistance");s.side=static_cast<CompensationSide>(index("craftDirection"));
    s.corner=static_cast<CompensationCorner>(index("craftCorner"));s.allowExtended=checked("craftExtended");
    s.extendedMode=static_cast<ExtendedCompensationMode>(index("craftExtendedMode"));
  } else {
    auto &s=std::get<MicrojointIntent>(draft_.request.settings);s.method=static_cast<JointMethod>(index("craftJointMethod"));s.count=value("craftCount");s.interval=value("craftInterval");s.width=value("craftWidth");s.range=static_cast<PathRange>(index("craftRange"));s.minimum=value("craftMinimum");s.maximum=value("craftMaximum");s.moveStart=checked("craftMoveStart");draft_.request.pseudo=checked("craftPseudo");
  }
  try {controller_.commitCraft(draft_);accept();}
  catch(const LayerError &error) {
    setFixedHeight(baseHeight_+42);error_->setGeometry(10,baseHeight_-50,width()-20,33);error_->setText(QString::fromUtf8(error.what()));error_->show();footer_->move(1,height()-49);center(this,parentWidget());
  }
}
BasicCraftMenu::BasicCraftMenu(DocumentController &c,CraftOperation op,QWidget *owner)
    :QDialog(owner,Qt::Dialog|Qt::FramelessWindowHint) {
  const bool start=op==CraftOperation::Start;const auto title=start?QString("Starting point"):QString("Microjoints");
  setObjectName("basicCraftMenu");setWindowTitle(title);setFixedSize(240,120);setWindowModality(Qt::WindowModal);setStyleSheet(dialogStyle);
  auto *bar=new QFrame(this);bar->setGeometry(1,1,238,31);bar->setStyleSheet("background:#f4f4f4;border-bottom:1px solid #ccc;");label(bar,title,{9,0,198,30});
  auto *close=new QPushButton(QStringLiteral("×"),bar);close->setGeometry(201,0,36,30);close->setStyleSheet("border:0;font-size:20px;background:transparent;");connect(close,&QPushButton::clicked,this,&QDialog::reject);
  auto *direct=new QPushButton("Place on contour",this);direct->setObjectName("craftDirect");direct->setGeometry(1,32,238,44);direct->setStyleSheet("border:0;text-align:left;padding-left:20px;background:transparent;");
  auto *batch=new QPushButton(start?"Batch set starting point":"Batch set microjoints",this);batch->setObjectName("craftBatch");batch->setGeometry(1,76,238,43);batch->setStyleSheet("border:0;text-align:left;padding-left:20px;background:transparent;");
  connect(batch,&QPushButton::clicked,this,[this,&c,op,owner]{accept();try {auto *dialog=new BasicCraftDialog(c,op,owner);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();}catch(const LayerError &){}});
  connect(direct,&QPushButton::clicked,this,[this,op] {accept();emit directPlacementRequested(op);});
  center(this,owner);
}
}
