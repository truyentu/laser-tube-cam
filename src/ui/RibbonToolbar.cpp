#include "RibbonToolbar.h"
#include "IndustrialHmiTheme.h"
#include <QGuiApplication>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QStyleOptionToolButton>
#include <QWidgetAction>
#include <QPushButton>
#include <QShowEvent>
#include <QPointer>
#include <QActionGroup>
#include <algorithm>

namespace ltc {
namespace {
// Display is the approved compact dropdown below its ribbon button.
// Other workspace menus retain their separately reviewed centered surfaces.
class RibbonDisplayMenu : public QMenu {
  public:
    explicit RibbonDisplayMenu(QWidget *parent,QString name="displayMenu",QString anchor="tool-display",int width=254) : QMenu(parent),anchor_(anchor) {
        setObjectName(name); setWindowTitle(name=="displayMenu"?"Display":name=="selectMenu"?"Select":name=="helpMenu"?"Help":"View");
        setFixedWidth(width);
        setStyleSheet("QMenu {background:#fff;border:1px solid #9aadb9;padding:3px 0;}"
                      "QMenu::item {height:24px;padding:0 14px;color:#222;}"
                      "QMenu::item:disabled {color:#929292;}"
                      "QMenu::item:selected {background:#dce8f4;}"
                      "QMenu::indicator {width:12px;height:12px;}");
    }
  protected:
    void showEvent(QShowEvent *event) override {
        QMenu::showEvent(event);
        if (auto *button = parentWidget()->findChild<QToolButton*>(anchor_)) {
            const int offset=anchor_=="tool-display"?1:anchor_=="tool-view"?-1:0;
            QPoint pos = button->mapToGlobal(QPoint(offset, button->height()+7));
            const int menuW = std::max(width(), sizeHint().width());
            const int menuH = std::max(height(), sizeHint().height());
            QRect bounds(0, 0, 1366, 768);
            if (QScreen *scr = button->screen() ? button->screen() : QGuiApplication::primaryScreen()) {
                bounds = scr->availableGeometry();
            }
            if (QWidget *win = button->window()) {
                const QRect winRect = win->frameGeometry();
                if (winRect.width() >= 320) {
                    bounds.setLeft(std::max(bounds.left(), winRect.left()));
                    bounds.setRight(std::min(bounds.right(), winRect.right()));
                }
            }
            pos.setX(std::clamp(pos.x(), bounds.left(), std::max(bounds.left(), bounds.right() - menuW - 4)));
            pos.setY(std::clamp(pos.y(), bounds.top(), std::max(bounds.top(), bounds.bottom() - menuH - 4)));
            move(pos);
        }
    }
    QString anchor_;
};

// Retain QMenu input/keyboard/action dispatch, with the approved centered surface.
class WorkspaceMenu : public QMenu {
  public:
    WorkspaceMenu(const QString &title, const QString &name, QWidget *parent) : QMenu(parent) {
        setObjectName(name);
        setWindowTitle(title);
        setFixedWidth(250);
        setStyleSheet("QMenu {background:#efefef;border:1px solid #9aadb9;padding:0 6px 6px;}"
                      "QMenu::item {height:39px;padding:0 10px;color:#222;}"
                      "QMenu::item:selected {background:#dce8f4;}"
                      "QMenu::indicator {width:12px;height:12px;}");
        auto *header = new QWidget(this);
        header->setFixedSize(236,31);
        auto *label = new QLabel(title,header);
        label->setGeometry(3,0,190,31);
        label->setStyleSheet("color:#234b80;");
        auto *close = new QPushButton(QStringLiteral("×"),header);
        close->setObjectName(name+"Close");
        close->setAccessibleName("Close");
        close->setGeometry(207,0,28,30);
        close->setStyleSheet("border:0;background:transparent;color:#555;");
        connect(close,&QPushButton::clicked,this,&QMenu::close);
        auto *heading = new QWidgetAction(this);
        heading->setDefaultWidget(header);
        addAction(heading);
        connect(this,&QMenu::aboutToShow,this,[this]{
            auto *owner=parentWidget()->window();
            if(!shade_) {
                shade_=new QWidget(owner);shade_->setObjectName("workspaceMenuShade");
                shade_->setStyleSheet("background:rgba(0,0,0,20);");
            }
            shade_->setGeometry(owner->rect());shade_->show();shade_->raise();
        });
        connect(this,&QMenu::aboutToHide,this,[this]{if(shade_)shade_->hide();});
    }
    ~WorkspaceMenu() override {delete shade_;}
  protected:
    void showEvent(QShowEvent *event) override {
        QMenu::showEvent(event);
        auto *owner=parentWidget()->window();
        move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
    }
  private:
    QPointer<QWidget> shade_;
};

QIcon approvedIcon(const QString &name, bool small = false) {
    return makeIndustrialRibbonIcon(name, small);
}

// Qt owns input, accessibility, action availability and popup behavior. Only the
// button's painting follows the reviewed icon/text/caret geometry.
class ApprovedToolButton : public QToolButton {
  public:
    ApprovedToolButton(QAction *action, bool small, bool caret, int width, QWidget *parent)
        : QToolButton(parent), small_(small), caret_(caret) {
        setDefaultAction(action);
        setObjectName(action->objectName());
        setAccessibleName(action->text().replace('\n', ' '));
        setToolTip(action->toolTip());
        setFixedSize(width, small ? 23 : 67);
        setAutoRaise(true);
        setMouseTracking(true);
        if (action->menu())
            setPopupMode(action->property("directProcess").toBool()?QToolButton::DelayedPopup:QToolButton::InstantPopup);
    }

  protected:
    void mousePressEvent(QMouseEvent *event) override {
        const bool caretHit=small_?event->position().x()>=width()-24:event->position().y()>=50;
        if(defaultAction()->property("directProcess").toBool()&&event->button()==Qt::LeftButton&&caretHit) {
            if(event->spontaneous()) {
                if(auto *popup=defaultAction()->menu()) {
                    const auto saved=popupMode();
                    setPopupMode(QToolButton::InstantPopup);
                    QObject::connect(popup,&QMenu::aboutToHide,this,[this,saved]{
                        setPopupMode(saved);
                    },Qt::SingleShotConnection);
                    QToolButton::mousePressEvent(event);
                    return;
                }
            }
            menuPressed_=true;
            if(auto *popup=defaultAction()->menu())popup->popup(mapToGlobal(QPoint(0,height())));
            event->accept();
            return;
        }
        QToolButton::mousePressEvent(event);
    }
    void mouseReleaseEvent(QMouseEvent *event) override {
        if(menuPressed_) {
            menuPressed_=false;
            event->accept();
            return;
        }
        QToolButton::mouseReleaseEvent(event);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const bool dark=window()->property("viewTheme").toString()=="dark";
        if (isEnabled() && (underMouse() || isDown())) {
            p.setPen(QColor(dark ? "#60A5FA" : "#60A5FA"));
            p.setBrush(QColor(dark ? "#334155" : "#DBEAFE"));
            p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 4, 4);
            if (small_ && defaultAction() && defaultAction()->menu() &&
                defaultAction()->property("directProcess").toBool()) {
                p.drawLine(width() - 22, 3, width() - 22, height() - 4);
            }
        }
        p.setRenderHint(QPainter::Antialiasing, false);
        const int size = small_ ? 16 : 28;
        const QPixmap pm = icon().pixmap(QSize(size, size), isEnabled() ? QIcon::Normal : QIcon::Disabled);
        p.drawPixmap(small_ ? 5 : (width() - size) / 2, small_ ? 3 : 3, size, size, pm);
        QFont font("Segoe UI");
        font.setPixelSize(11);
        if (isEnabled() && !small_) font.setWeight(QFont::Medium);
        p.setFont(font);
        p.setPen(QColor(isEnabled() ? (dark?"#F1F5F9":"#0F172A") : (dark?"#94A3B8":"#5B6472")));
        if (small_)
            p.drawText(QRect(25, 0, width() - 26, 23), Qt::AlignVCenter | Qt::AlignLeft, text());
        else
            p.drawText(QRect(1, 35, width() - 2, 28), Qt::AlignHCenter | Qt::AlignTop, text());
        if (caret_ && !small_) {
            font.setPixelSize(9);
            font.setWeight(QFont::Normal);
            p.setFont(font);
            p.setPen(QColor(isEnabled() ? (dark?"#CBD5E1":"#475569") : (dark?"#64748B":"#7C8594")));
            p.drawText(QRect(0, 58, width(), 9), Qt::AlignCenter, QString::fromUtf8("⌄"));
        }
    }

  private:
    bool small_, caret_,menuPressed_=false;
};

QAction *makeAction(RibbonToolbar *owner, const QString &id, const QString &text, const QString &icon,
                    bool supported, bool small = false) {
    auto *a = new QAction(approvedIcon(icon, small), text, owner);
    a->setObjectName(id);
    a->setEnabled(supported);
    if (!supported)
        a->setToolTip(QString(text).replace('\n', ' ') +
                      " — unavailable until its CAM binding is implemented");
    return a;
}
} // namespace

RibbonToolbar::RibbonToolbar(QWidget *parent) : QWidget(parent) {
    setObjectName("camRibbon");
    setFixedHeight(105);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setStyleSheet("RibbonToolbar { background: qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #EAEFF5,stop:1 #DCE3EC); border-bottom:1px solid #94A3B8; }");
    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->setSpacing(0);
    ribbonScroll_ = new QScrollArea(this);
    ribbonScroll_->setObjectName("camRibbonScroll");
    ribbonScroll_->setFrameShape(QFrame::NoFrame);
    ribbonScroll_->setWidgetResizable(true);
    ribbonScroll_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ribbonScroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    ribbonScroll_->setStyleSheet("QScrollArea,QScrollArea>QWidget>QWidget {background:transparent;border:0;}");
    ribbonContent_ = new QWidget;
    ribbonContent_->setFixedHeight(105);
    mainLayout_ = new QHBoxLayout(ribbonContent_);
    mainLayout_->setContentsMargins(3, 3, 3, 0);
    mainLayout_->setSpacing(2);
    setupViewGroup();
    setupPartCorrectionGroup();
    setupGraphicProcessGroup();
    setupNestGroup();
    setupSortGroup();
    setupProcessGroup();
    setupFileGroup();
    setupHelpGroup();
    mainLayout_->addStretch(1);
    ribbonScroll_->setWidget(ribbonContent_);
    outer->addWidget(ribbonScroll_);
}

QWidget *RibbonToolbar::createLargeGroup(const QString &label, const QList<QAction *> &actions) {
    const QHash<QString, int> widths{{"View", 199},
                                     {"Part correction", 190},
                                     {"Graphic process", 636},
                                     {"Nest", 53},
                                     {"Sort", 58},
                                     {"Process", 86},
                                     {"File", 57},
                                     {"Help", 54}};
    auto *group = new QWidget(ribbonContent_);
    group->setObjectName("ribbonGroup-" + label);
    group->setFixedSize(widths.value(label), 102);
    group->setStyleSheet("QWidget#ribbonGroup-" + label + " {border-right:1px solid #CBD5E1;}");
    auto *line = new QFrame(group);
    line->setGeometry(group->width() - 1, 6, 1, 90);
    line->setStyleSheet("background:#CBD5E1");
    const bool singleCenteredColumn = (label == "Sort" || label == "File" || label == "Help");
    const int defaultWidth = (group->width() - 11 - qMax(0, static_cast<int>(actions.size()) - 1)) /
                             qMax(1, static_cast<int>(actions.size()));
    const QVector<int> pcWidths{58, 46, 75};
    int x = (label == "Part correction" && actions.size() == 3) ? 4 : 5;
    for (int i = 0; i < actions.size(); ++i) {
        auto *action = actions[i];
        const int buttonWidth = (label == "Part correction" && actions.size() == 3)
                                    ? pcWidths[i]
                                    : defaultWidth;
        auto *button =
            new ApprovedToolButton(action, false, action->property("caret").toBool(), buttonWidth, group);
        button->move(x, singleCenteredColumn ? 15 : 4);
        x += buttonWidth + 1;
    }
    auto *caption = new QLabel(label, group);
    caption->setObjectName("ribbonCaption-" + label);
    caption->setAlignment(Qt::AlignCenter);
    caption->setGeometry(0, 81, group->width() - 1, 17);
    caption->setStyleSheet("font:10px 'Segoe UI';color:#475569;border:0;background:transparent;");
    if (singleCenteredColumn) {
        caption->hide();
    }
    mainLayout_->addWidget(group);
    return group;
}

void RibbonToolbar::setupViewGroup() {
    auto *select = makeAction(this, "tool-select", "Select", "select", false);
    auto *menu = new RibbonDisplayMenu(this,"selectMenu","tool-select",206);
    select->setMenu(menu);
    const QStringList selectionIds{"all","reverse","deselect","up","bottom","left","right","cutoff","pseudo","hole","layer","similar","advanced"};
    const QStringList selectionLabels{"Select all","Reverse","Deselect","Select graphic (up)","Select graphic (bottom)","Select graphic (left)","Select graphic (right)","Select all cutting line","Select pseudo-cutting line","Select all hole","Select layer","Selecting similar graphic","Advanced"};
    for(int i=0;i<selectionIds.size();++i) {
        auto* choice=menu->addAction(selectionLabels[i]);choice->setObjectName("select-"+selectionIds[i]);actions_.insert(choice->objectName(),choice);
        if(selectionIds[i]=="layer") {
            auto* layers=new QMenu(menu);layers->setObjectName("viewLayerMenu");layers->setFixedWidth(126);choice->setMenu(layers);
            for(int n=1;n<=8;++n){auto* a=layers->addAction(QString("Layer %1").arg(n));a->setObjectName(QString("select-layer-%1").arg(n));actions_.insert(a->objectName(),a);}
        }
    }
    select->setProperty("caret", true);
    displayAction_ = makeAction(this, "tool-display", "Display", "display", true);
    auto *displayMenu=new RibbonDisplayMenu(this);
    displayAction_->setMenu(displayMenu);
    const QStringList displayIds{"display-rendering","display-serial","display-starts","display-normals","display-processing","display-travel","display-section","display-axes","display-unclosed","display-lead","display-layout","display-adapt","display-theme","display-language"};
    const QStringList displayLabels{"Rendering mode","Serial number","Path starting","Normal vector","Display processing path","Travel path","Section","Origin display coordinate system","Highlight unclosed graphic","Highlight lead","Display layout part information","Adapt to the window","Modify theme","Select language"};
    for(int i=0;i<displayIds.size();++i) {
        auto *choice=displayMenu->addAction(displayLabels[i]);
        choice->setObjectName(displayIds[i]);choice->setCheckable(i<11);choice->setChecked(i<3||i==7);
        actions_.insert(displayIds[i],choice);
    }
    auto* themes=new QMenu(displayMenu);themes->setObjectName("viewThemeMenu");themes->setFixedWidth(258);auto* group=new QActionGroup(themes);
    for(const auto& name:{QString("Light"),QString("Dark")}){auto* a=themes->addAction(name+" color");a->setObjectName("theme-"+name.toLower());a->setCheckable(true);a->setChecked(name=="Light");group->addAction(a);actions_.insert(a->objectName(),a);}
    themes->addSeparator();
    auto* vpIce=themes->addAction(QString::fromUtf8("Ice-Steel Light (#B8C7D9 → #E2E8F0)"));
    vpIce->setObjectName("vp-bg-ice-steel");
    vpIce->setCheckable(true);
    vpIce->setChecked(true);
    actions_.insert(vpIce->objectName(),vpIce);
    auto* vpHorizon=themes->addAction(QString::fromUtf8("CAD Steel Horizon (#2B3D54 → #4B627E)"));
    vpHorizon->setObjectName("vp-bg-horizon");
    vpHorizon->setCheckable(true);
    vpHorizon->setChecked(false);
    actions_.insert(vpHorizon->objectName(),vpHorizon);
    auto* vpSlate=themes->addAction(QString::fromUtf8("Soft Slate (#334155 → #52637A)"));
    vpSlate->setObjectName("vp-bg-slate");
    vpSlate->setCheckable(true);
    vpSlate->setChecked(false);
    actions_.insert(vpSlate->objectName(),vpSlate);
    auto* classicBlack=themes->addAction("Classic black viewport (#000000)");
    classicBlack->setObjectName("viewport-classic-black");
    classicBlack->setCheckable(true);
    classicBlack->setChecked(false);
    actions_.insert(classicBlack->objectName(),classicBlack);
    themes->addSeparator();
    auto* chuckToggle=themes->addAction("Show 3D chuck && dead-zone");
    chuckToggle->setObjectName("display-chuck");
    chuckToggle->setCheckable(true);
    chuckToggle->setChecked(true);
    actions_.insert(chuckToggle->objectName(),chuckToggle);
    actions_["display-theme"]->setMenu(themes);
    actions_["display-adapt"]->setToolTip("Adapt to the window (F)");
    auto* languages=new QMenu(displayMenu);languages->setObjectName("viewLanguageMenu");languages->setFixedWidth(198);
    auto* langGroup=new QActionGroup(languages);langGroup->setExclusive(true);
    auto* english=languages->addAction("English (en-US)");english->setCheckable(true);english->setChecked(true);english->setObjectName("language-en");
    langGroup->addAction(english);actions_.insert(english->objectName(),english);
    auto* vietnamese=languages->addAction(QString::fromUtf8("Tiếng Việt (vi-VN)"));vietnamese->setCheckable(true);vietnamese->setChecked(false);vietnamese->setObjectName("language-vi");
    langGroup->addAction(vietnamese);actions_.insert(vietnamese->objectName(),vietnamese);
    actions_["display-language"]->setMenu(languages);
    displayAction_->setProperty("caret", true);
    auto *view = makeAction(this, "tool-view", "View", "view", false);
    auto *viewMenu=new RibbonDisplayMenu(this,"viewMenu","tool-view",144);
    view->setMenu(viewMenu);
    const QStringList presets{"front","rear","left","right","top","bottom","full"};
    for(auto preset:presets) {
        const auto id="view-"+preset;
        preset[0]=preset[0].toUpper();
        auto *choice=viewMenu->addAction(preset+" view");
        choice->setObjectName(id);actions_.insert(id,choice);
    }
    view->setProperty("caret", true);
    auto *measure = makeAction(this, "tool-measure", "Measure", "measure", false);
    measure->setCheckable(true);
    for (auto *a : {select, displayAction_, view, measure})
        actions_.insert(a->objectName(), a);
    createLargeGroup("View", {select, displayAction_, view, measure});
}
void RibbonToolbar::setupPartCorrectionGroup() {
    QList<QAction *> list;
    const QStringList ids{"section", "curve", "collision"};
    const QStringList labels{"Section\ncorrection", "Curve\ntools", "Toolpath\nanti-collision"};
    auto addCorrectionEntry = [this](QMenu *menu, const QString &id,
                                      const QString &label, const QString &reason) {
        auto *entry = menu->addAction(label);
        entry->setObjectName(id);
        entry->setEnabled(false);
        entry->setToolTip(reason);
        actions_.insert(id, entry);
        return entry;
    };
    const QString producerReason = QStringLiteral("Unavailable until its Part correction producer is implemented");
    const QString surfaceReason = QStringLiteral("Unavailable: surface mapper/placement producer is not implemented");
    const QString topologyReason = QStringLiteral("Unavailable: curve topology producer is not implemented");
    const QString longHoleReason = QStringLiteral("Unavailable: long-hole segmentation producer is not implemented");
    const QString specialReason = QStringLiteral("Unavailable: special toolpath producer is not implemented");
    const QString collisionReason = QStringLiteral("Unavailable: cutting-head envelope/collision solver is not implemented");
    for (int i = 0; i < ids.size(); ++i) {
        auto *a = makeAction(this, "tool-" + ids[i], labels[i], ids[i], false);
        a->setProperty("caret", true);
        auto *menu = new QMenu(this);
        menu->setObjectName(ids[i] + "CorrectionMenu");
        menu->setToolTipsVisible(true);
        menu->setFixedWidth(ids[i] == "curve" ? 238 : 222);
        menu->setStyleSheet("QMenu { background:#fafafa; border:1px solid #9aadb9; padding:4px; }"
                            "QMenu::item { height:25px; padding:0 14px; color:#123b64; }"
                            "QMenu::item:selected { background:#dce8f4; }"
                            "QMenu::item:disabled { color:#929292; }");
        if (ids[i] == "section") {
            addCorrectionEntry(menu, "pc-r-corner", "R corner adjust.", producerReason);
            addCorrectionEntry(menu, "pc-mirror", "Mirror", producerReason);
            addCorrectionEntry(menu, "pc-rotate", "Rotate section", producerReason);
            addCorrectionEntry(menu, "pc-rerotate", "Re-rotate", producerReason);
        } else if (ids[i] == "curve") {
            addCorrectionEntry(menu, "pc-quick-special", "Quick set special toolpath", specialReason);
            addCorrectionEntry(menu, "pc-draw-text", "Draw text", surfaceReason);
            addCorrectionEntry(menu, "pc-wrapping-line", "Drawing wrapping line", surfaceReason);
            addCorrectionEntry(menu, "pc-curve-segment", "Curve segment", topologyReason);
            addCorrectionEntry(menu, "pc-merge-line", "Merge connecting line", topologyReason);
            addCorrectionEntry(menu, "pc-break-curve", "Break up the curve", topologyReason);
            addCorrectionEntry(menu, "pc-split-long-hole", "Split long hole", longHoleReason);
            addCorrectionEntry(menu, "pc-replace-line", "Replace as line", topologyReason);
        } else {
            addCorrectionEntry(menu, "pc-auto-collision", "Auto anti-collision", collisionReason);
            addCorrectionEntry(menu, "pc-manual-vector", "Manual modify contour vector", collisionReason);
        }
        a->setMenu(menu);
        actions_.insert(a->objectName(), a);
        list << a;
    }
    createLargeGroup("Part correction", list);
}
void RibbonToolbar::setupGraphicProcessGroup() {
    auto *group = createLargeGroup("Graphic process", {});

    struct SmallSpec {
        const char *id;
        const char *label;
        const char *icon;
        bool direct;
    };

    // Col 0 (x = 4, w = 84): 2 small rows matching EmpowerTubekit 1:1
    const QVector<SmallSpec> col0{
        {"edit", "2D editing", "edit", true},
        {"clear", "Clear \xe2\x96\xbe", "clear", false}};
    for (int row = 0; row < col0.size(); ++row) {
        const auto &sp = col0[row];
        auto *a = makeAction(this, QString("tool-") + sp.id, QString::fromUtf8(sp.label), sp.icon, false, true);
        if (sp.direct) a->setProperty("directProcess", true);
        actions_.insert(a->objectName(), a);
        auto *b = new ApprovedToolButton(a, true, false, 84, group);
        b->move(4, 11 + 29 * row);
    }

    // Col 1 (x = 90, w = 62) & Col 2 (x = 154, w = 84): 2 Large Special-Process buttons matching EmpowerTubekit 1:1
    auto *holeAct = makeAction(this, "tool-hole", "Intersect\nhole", "hole", false, false);
    holeAct->setProperty("caret", true);
    actions_.insert(holeAct->objectName(), holeAct);
    auto *holeBtn = new ApprovedToolButton(holeAct, false, true, 62, group);
    holeBtn->move(90, 4);

    auto *weldAct = makeAction(this, "tool-weldseam", "Weldseam\ncompensation", "weld", false, false);
    weldAct->setProperty("caret", true);
    actions_.insert(weldAct->objectName(), weldAct);
    auto *weldBtn = new ApprovedToolButton(weldAct, false, true, 84, group);
    weldBtn->move(154, 4);

    // Col 3..6: 4 three-row sub-columns matching EmpowerTubekit 1:1
    const QVector<QVector<SmallSpec>> cols{
        {{"start", "Starting point", "start", false},
         {"comp", "Compensate", "comp", false},
         {"inner", "Inner contour \xe2\x96\xbe", "inner", true}},
        {{"lead", "Lead \xe2\x96\xbe", "lead", true},
         {"outer-inner", "Outer/Inner", "lead", false},
         {"overcut", "Overcut \xe2\x96\xbe", "cutoff", true}},
        {{"reverse", "Reverse \xe2\x96\xbe", "reverse", true},
         {"micro", "Microjoint \xe2\x96\xbe", "micro", false},
         {"cutoff", "Cutoff \xe2\x96\xbe", "cutoff", false}},
        {{"fly", "Flycut \xe2\x96\xbe", "fly", false},
         {"move", "Move", "move", false},
         {"bridge", "Bridge", "bridge", false}}};
    const int colWidths[]{112, 92, 98, 82};

    int x = 240;
    for (int col = 0; col < cols.size(); ++col) {
        for (int row = 0; row < cols[col].size(); ++row) {
            const auto &sp = cols[col][row];
            auto *a = makeAction(this, QString("tool-") + sp.id, QString::fromUtf8(sp.label), sp.icon, false, true);
            if (QString::fromLatin1(sp.id) == "outer-inner") {
                a->setIcon(QIcon(":/icons/resources/icons/CutType.png"));
            }
            if (sp.direct) a->setProperty("directProcess", true);
            actions_.insert(a->objectName(), a);
            auto *b = new ApprovedToolButton(a, true, false, colWidths[col], group);
            b->move(x, 4 + 23 * row);
        }
        x += colWidths[col] + 2;
    }

    const QString menuStyle =
        "QMenu { background:#fafafa; border:1px solid #9aadb9; padding:4px; }"
        "QMenu::item { height:24px; padding:0 14px; color:#123b64; }"
        "QMenu::item:selected { background:#dce8f4; }"
        "QMenu::item:disabled { color:#929292; }";

    auto addMenu = [&](const QString &id, const QStringList &entries, const QStringList &objectNames) {
        auto *action = actions_.value("tool-" + id);
        if (!action) return;
        auto *menu = new QMenu(this);
        menu->setObjectName("graphic-" + id + "-menu");
        menu->setStyleSheet(menuStyle);
        for (int i = 0; i < entries.size(); ++i) {
            if (entries[i] == "---") {
                menu->addSeparator();
                continue;
            }
            auto *entry = menu->addAction(entries[i]);
            if (i < objectNames.size() && !objectNames[i].isEmpty()) {
                entry->setObjectName(objectNames[i]);
                actions_.insert(objectNames[i], entry);
            }
        }
        action->setMenu(menu);
        if (auto *button = group->findChild<QToolButton *>("tool-" + id)) {
            button->setPopupMode(action->property("directProcess").toBool()
                                     ? QToolButton::DelayedPopup
                                     : QToolButton::InstantPopup);
        }
    };

    addMenu("hole", {"Common", "Vertical", "Horizontal"},
            {"hole-common", "hole-vertical", "hole-horizontal"});
    addMenu("weldseam", {"Compensate all section", "Male and female splicing", "Weldseam avoidance..."},
            {"weld-compensate-all", "weld-splicing", "weld-avoidance"});
    addMenu("inner", {"Clear inner contour", "Clear all inner contour"},
            {"inner-clear", "inner-clear-all"});
    addMenu("cutoff", {"Conner cutoff", "Grid", "Manual cutoff"},
            {"cutoff-corner", "cutoff-grid", "cutoff-manual"});
    addMenu("fly", {"Arc flycut", "Square hole flycut"},
            {"fly-arc", "fly-square"});
    addMenu("clear",
            {"Clear intersecting hole", "Clear weldseam compensation", "Clear leadin",
             "Clear lead", "Clear compensation", "Clear cutoff", "Clear microjoint",
             "Clear arc flycut", "Clear square hole flycut", "Clear move", "Clear bridge",
             "---", "Start / closure", "Reverse", "Clear all"},
            {"clear-intersect-hole", "clear-weldseam", "clear-lead-in",
             "clear-lead-out", "clear-compensation", "clear-cutoff", "clear-microjoint",
             "clear-arc-flycut", "clear-square-flycut", "clear-move", "clear-bridge",
             "", "clear-start", "clear-reverse", "clear-all"});
    addMenu("overcut", {"Seal", "Overcut", "Gap"},
            {"closure-seal", "closure-overcut", "closure-gap"});
    addMenu("lead", {"Set lead...", "Lead outside plate...", "Outer / Inner cut", "Check lead"},
            {"lead-set", "lead-outside", "lead-flip", "lead-check"});
    addMenu("reverse", {"Toggle direction", "Clockwise", "Counter-clockwise"},
            {"reverse-toggle", "reverse-cw", "reverse-ccw"});
    addMenu("edit", {"2D editing...", "Move graphic"},
            {"open-2d-editing", "move-graphic"});
}
void RibbonToolbar::setupNestGroup() {
    auto *a = makeAction(this, "tool-nest", "Nest", "nest", false);
    actions_.insert(a->objectName(), a);
    auto* group=createLargeGroup("Nest", {a});
    if(auto* nest=group->findChild<QToolButton*>("tool-nest"))nest->setFixedHeight(54);
    auto* merge=new QToolButton(group);merge->setObjectName("tool-merge");
    merge->setText(QString::fromUtf8("Merge ▾"));merge->setGeometry(3,59,47,20);
    merge->setStyleSheet("QToolButton {border:1px solid transparent;background:transparent;color:#123b64;font:10px 'Segoe UI';padding:0;} QToolButton:hover{background:#e5eff9;border-color:#9ab4d0;} QToolButton:disabled{color:#929292;} QToolButton::menu-indicator{image:none;}");
    auto* menu=new QMenu(merge);menu->setObjectName("mergeEntryMenu");menu->setToolTipsVisible(true);
    menu->setFixedWidth(203);menu->setStyleSheet("QMenu{background:#fafafa;color:#123b64;border:1px solid #999;padding:4px;} QMenu::item{height:24px;padding:0 18px;} QMenu::item:selected{background:#dde8f2;} QMenu::item:disabled{color:#929292;}");
    auto* automatic=menu->addAction("Auto merge");automatic->setObjectName("merge-auto");actions_.insert("merge-auto",automatic);
    automatic->setToolTip("Merge eligible contiguous tail or short placements");
    auto* manual=menu->addAction("Manual merge");manual->setObjectName("merge-manual");actions_.insert("merge-manual",manual);
    merge->setMenu(menu);merge->setPopupMode(QToolButton::InstantPopup);
}
void RibbonToolbar::setupSortGroup() {
    auto *a = makeAction(this, "tool-sort", "Sort", "sort", false);
    a->setProperty("caret", true);
    actions_.insert(a->objectName(), a);
    createLargeGroup("Sort", {a});
    // Expose Simulate action in actions_ registry for both Part & Result 4-axis simulation.
    simulateAction_ = new QAction("Simulate", this);
    simulateAction_->setObjectName("tool-simulate");
    actions_.insert("tool-simulate", simulateAction_);
    connect(simulateAction_, &QAction::triggered, this, &RibbonToolbar::simulateRequested);
}
void RibbonToolbar::setupProcessGroup() {
    auto *a = makeAction(this, "tool-process", "Process\ndifferentiation", "process", true);
    a->setProperty("directProcess",true);
    a->setProperty("caret", true);
    auto* menu=new QMenu(this);
    auto *apply=menu->addAction("Apply process differentiation");apply->setObjectName("apply-process-differentiation");actions_.insert(apply->objectName(),apply);
    auto *manage=menu->addAction("Manage process labels...");manage->setObjectName("manage-process-labels");actions_.insert(manage->objectName(),manage);
    auto* assign=menu->addAction("Assign layer...");assign->setObjectName("assignLayerEntry");assign->setEnabled(false);
    actions_.insert("assign-layer",assign);a->setMenu(menu);
    actions_.insert(a->objectName(), a);
    createLargeGroup("Process", {a});
}
void RibbonToolbar::setupFileGroup() {
    auto *a = makeAction(this, "tool-file", "File", "file", true);
    a->setProperty("caret", true);
    auto *menu = new WorkspaceMenu("Files","fileMenu",this);
    a->setMenu(menu);
    auto *newProject=menu->addAction("New project");
    newProject->setObjectName("new-project");
    actions_.insert("new-project",newProject);
    auto *openSnapshot=menu->addAction("Open project (.ltcp)...");
    openSnapshot->setObjectName("open-snapshot");actions_.insert("open-snapshot",openSnapshot);
    openSnapshot->setToolTip("Validate an editable project and its embedded sources before opening");
    auto *saveSnapshot=menu->addAction("Save project (.ltcp)...");
    saveSnapshot->setObjectName("save-snapshot");actions_.insert("save-snapshot",saveSnapshot);
    saveSnapshot->setToolTip("Atomically save the editable authoring project");
    openFileAction_ = menu->addAction("Open / Import STEP…", this, &RibbonToolbar::openFileRequested);
    auto *saveAs=menu->addAction("Save project as…");
    saveAs->setObjectName("save-project-as");actions_.insert("save-project-as",saveAs);
    auto *reviewExport=menu->addAction("Export processing package...");
    reviewExport->setObjectName("review-export");reviewExport->setEnabled(false);
    reviewExport->setToolTip("Review a validated machine-neutral CAM job, then explicitly export .ltcp");
    actions_.insert("review-export",reviewExport);
    auto *report=menu->addAction("Nesting report");
    report->setObjectName("nesting-report");actions_.insert("nesting-report",report);
    auto *quotation=menu->addAction("Quotation config para");
    quotation->setObjectName("report-quotation");actions_.insert("report-quotation",quotation);
    menu->addSeparator();
    auto *legacy = menu->addMenu("Legacy pipeline preview");
    generateAction_ = legacy->addAction("Generate legacy preview", this, &RibbonToolbar::generateRequested);
    exportAction_ = legacy->addAction("Export legacy G-code…", this, &RibbonToolbar::exportRequested);
    actions_.insert(a->objectName(), a);
    createLargeGroup("File", {a});
}
void RibbonToolbar::setupHelpGroup() {
    auto *a = makeAction(this, "tool-help", "Help", "help", true);
    a->setProperty("caret", true);
    auto *menu = new RibbonDisplayMenu(this, "helpMenu", "tool-help", 196);
    menu->setWindowTitle("Help");
    a->setMenu(menu);
    auto *supportAct = menu->addAction("Support", this, &RibbonToolbar::aboutRequested);
    supportAct->setObjectName("help-support");
    actions_.insert("help-support", supportAct);
    auto *userParaAct = menu->addAction("User para config", this, &RibbonToolbar::userParaConfigRequested);
    userParaAct->setObjectName("help-user-para");
    actions_.insert("help-user-para", userParaAct);
    auto *headParaAct = menu->addAction("Cutting head para", this, &RibbonToolbar::cuttingHeadParaRequested);
    headParaAct->setObjectName("help-head-para");
    actions_.insert("help-head-para", headParaAct);
    menu->addSeparator();
    auto *prefsAct = menu->addAction("Preferences…", this, &RibbonToolbar::settingsRequested);
    prefsAct->setObjectName("help-preferences");
    actions_.insert("help-preferences", prefsAct);
    actions_.insert(a->objectName(), a);
    createLargeGroup("Help", {a});
}
void RibbonToolbar::setPartAvailable(bool available) {
    actions_.value("tool-select")->setEnabled(available);
    actions_.value("tool-view")->setEnabled(available);
    for (const auto &id : {"tool-hole", "tool-weldseam", "tool-edit", "tool-clear",
                           "tool-start", "tool-lead", "tool-outer-inner", "tool-comp", "tool-inner",
                           "tool-micro", "tool-cutoff", "tool-overcut", "tool-reverse",
                           "tool-fly", "tool-move", "tool-bridge"}) {
        if (auto *act = actions_.value(id)) act->setEnabled(available);
    }
    for (const auto &id : {"tool-section", "tool-curve", "tool-collision"})
        actions_.value(id)->setEnabled(available);
    for (const auto &id : {"pc-r-corner", "pc-mirror", "pc-rotate", "pc-rerotate",
                           "pc-quick-special", "pc-draw-text", "pc-wrapping-line",
                           "pc-curve-segment", "pc-merge-line", "pc-break-curve",
                           "pc-split-long-hole", "pc-replace-line", "pc-auto-collision",
                           "pc-manual-vector"})
        actions_.value(id)->setEnabled(available);
    generateAction_->setEnabled(available);
}

void RibbonToolbar::applyLanguage(UiLanguage lang) {
    const QList<QPair<QString, const char *>> map{
        {QStringLiteral("ribbonCaption-View"), "grp_view"},
        {QStringLiteral("ribbonCaption-Part correction"), "grp_pc"},
        {QStringLiteral("ribbonCaption-Graphic process"), "grp_gp"},
        {QStringLiteral("ribbonCaption-Nest"), "grp_nest"},
        {QStringLiteral("ribbonCaption-Process"), "grp_process"},
    };
    for (const auto &entry : map) {
        if (auto *lbl = findChild<QLabel *>(entry.first)) {
            lbl->setText(trHmi(lang, entry.second));
        }
    }
}
} // namespace ltc
