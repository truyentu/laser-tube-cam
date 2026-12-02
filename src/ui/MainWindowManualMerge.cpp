#include "MainWindow.h"
#include "PlacementStripWidget.h"
#include "dialogs/LayerDialogs.h"
#include <QApplication>
#include <QContextMenuEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QHBoxLayout>
#include <QWidgetAction>
#include <algorithm>

namespace ltc {
void MainWindow::setupManualMerge() {
    installEventFilter(this);
    setProperty("manualMergeActive",false);
    manualMergeBar_=new QWidget(viewer_);manualMergeBar_->setObjectName("manualMergeBar");
    auto* row=new QHBoxLayout(manualMergeBar_);row->setContentsMargins(10,5,10,5);row->setSpacing(10);
    auto* title=new QLabel("Manual merge",manualMergeBar_);title->setStyleSheet("font-weight:bold;");row->addWidget(title);
    manualMergeStatus_=new QLabel(manualMergeBar_);manualMergeStatus_->setObjectName("manualMergeStatus");row->addWidget(manualMergeStatus_,1);
    auto* exit=new QPushButton("Exit",manualMergeBar_);exit->setObjectName("manualMergeExit");exit->setFixedSize(39,24);row->addWidget(exit);
    connect(exit,&QPushButton::clicked,this,[this]{exitManualMerge();});manualMergeBar_->hide();
    manualMergeGuidance_=new QLabel("Click first, then last. Ctrl/Shift extends the range.\nRight-click → Merge to commit · Exit / Escape cancels",viewer_);
    manualMergeGuidance_->setObjectName("manualMergeGuidance");manualMergeGuidance_->setStyleSheet("background:#fffff4;border:1px solid #aeb3b8;padding:7px 10px;color:#123b64;font:11px 'Segoe UI';");
    manualMergeGuidance_->setAttribute(Qt::WA_TransparentForMouseEvents);manualMergeGuidance_->adjustSize();manualMergeGuidance_->hide();
    manualMergeExportWarning_=new QLabel(viewer_);manualMergeExportWarning_->setObjectName("manualMergeExportWarning");
    manualMergeExportWarning_->setWordWrap(true);manualMergeExportWarning_->setAttribute(Qt::WA_TransparentForMouseEvents);
    manualMergeExportWarning_->setStyleSheet("background:#fff0e6;color:#923d1e;border:1px solid #ba7652;font:12px 'Segoe UI';padding:12px;");
    manualMergeExportWarning_->hide();
    manualMergeCommit_=new QAction("Merge",this);manualMergeCommit_->setObjectName("manualMergeCommit");
    connect(manualMergeCommit_,&QAction::triggered,this,&MainWindow::commitManualMerge);
    connect(ribbonToolbar_->action("merge-manual"),&QAction::triggered,this,&MainWindow::beginManualMerge);
    connect(ribbonToolbar_->action("merge-auto"),&QAction::triggered,this,[this]{
        if(controller_->layerWorkspace().busy)return;
        auto *dialog=new AutoMergeDialog(*controller_,this);dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
    });
    if(auto* menu=ribbonToolbar_->findChild<QMenu*>("mergeEntryMenu")) {
        auto* reason=new QLabel(menu);reason->setObjectName("manualMergeEntryReason");reason->setWordWrap(true);reason->setFixedWidth(193);
        reason->setStyleSheet("color:#777;font:10px 'Segoe UI';padding:5px 8px;");
        auto* note=new QWidgetAction(menu);note->setDefaultWidget(reason);menu->addAction(note);
        connect(menu,&QMenu::aboutToShow,this,[this,reason,note]{
            updateManualMerge();auto* a=ribbonToolbar_->action("merge-manual");reason->setText(a->toolTip());
            note->setVisible(!a->isEnabled());reason->adjustSize();
        });
    }
    connect(placementStrip_,&PlacementStripWidget::mergePlacementRequested,this,[this](const QString& result,const QString& id,int modifiers){pickManualMerge(result,id,Qt::KeyboardModifiers(modifiers));});
    const auto history=[this](bool redo) {
        if(manualMergeActive_||manualSortActive_)return;QString error;
        if(!(redo?controller_->redo(&error):controller_->undo(&error)))appendLog(error);
        else appendLog(redo?"Redo document change":"Undo document change");
        resultContourSelection_.clear();refreshLayerBindings();
    };
    manualMergeUndo_=new QAction("Undo",this);manualMergeUndo_->setObjectName("manualMergeUndo");
    manualMergeRedo_=new QAction("Redo",this);manualMergeRedo_->setObjectName("manualMergeRedo");
    manualMergeUndo_->setShortcut(QKeySequence::Undo);manualMergeRedo_->setShortcut(QKeySequence("Ctrl+Y"));
    addAction(manualMergeUndo_);addAction(manualMergeRedo_);
    connect(manualMergeUndo_,&QAction::triggered,this,[history]{history(false);});
    connect(manualMergeRedo_,&QAction::triggered,this,[history]{history(true);});
    updateManualMerge();
}
void MainWindow::beginManualMerge() {
    updateManualMerge();if(manualMergeActive_||!ribbonToolbar_->action("merge-manual")->isEnabled()||QApplication::activeModalWidget())return;
    manualMergeExportWarning_->hide();
    const auto& w=controller_->layerWorkspace();const auto& p=controller_->layerProject();
    const auto r=std::find_if(p.results.begin(),p.results.end(),[&](const auto& r){return r.id==w.resultId;});if(r==p.results.end())return;
    viewer_->setMeasureMode(false);manualMergeToken_=layerToken(p,w);manualMergeResultId_=QString::fromStdString(w.resultId);
    manualMergeOrder_.clear();for(const auto& item:r->placementItems)manualMergeOrder_.push_back(item.id);
    manualMergeRange_.clear();manualMergeAnchor_=-1;manualMergeHasEnd_=false;manualMergeDraft_.reset();
    setProperty("manualMergeInvalidReason",QString());
    manualMergePriorSelection_=resultContourSelection_;manualMergeActive_=true;setProperty("manualMergeActive",true);
    setProperty("manualMergeSessionId",property("manualMergeSessionId").toULongLong()+1);
    for(auto* a:findChildren<QAction*>()) {
        manualMergeActionStates_.emplace_back(a,a->isEnabled());
    }
    updateManualMerge();viewer_->setFocus();
}
void MainWindow::pickManualMerge(const QString& result,const QString& id,Qt::KeyboardModifiers modifiers) {
    if(!manualMergeActive_||result!=manualMergeResultId_)return;
    if(manualMergeToken_!=layerToken(controller_->layerProject(),controller_->layerWorkspace())||controller_->layerWorkspace().busy||!property("manualMergeInvalidReason").toString().isEmpty()){updateManualMerge();return;}
    const auto it=std::find(manualMergeOrder_.begin(),manualMergeOrder_.end(),id.toStdString());if(it==manualMergeOrder_.end())return;
    const int index=static_cast<int>(std::distance(manualMergeOrder_.begin(),it));
    if(manualMergeAnchor_<0||(manualMergeHasEnd_&&!(modifiers&(Qt::ControlModifier|Qt::ShiftModifier)))) {
        manualMergeAnchor_=index;manualMergeHasEnd_=false;manualMergeRange_={*it};
    } else {
        int low=std::min(index,manualMergeAnchor_),high=std::max(index,manualMergeAnchor_);
        if((modifiers&(Qt::ControlModifier|Qt::ShiftModifier))&&!manualMergeRange_.empty()) {
            const auto first=std::find(manualMergeOrder_.begin(),manualMergeOrder_.end(),manualMergeRange_.front());
            const auto last=std::find(manualMergeOrder_.begin(),manualMergeOrder_.end(),manualMergeRange_.back());
            low=std::min(low,static_cast<int>(std::distance(manualMergeOrder_.begin(),first)));high=std::max(high,static_cast<int>(std::distance(manualMergeOrder_.begin(),last)));
        }
        manualMergeRange_.assign(manualMergeOrder_.begin()+low,manualMergeOrder_.begin()+high+1);manualMergeHasEnd_=true;
    }
    updateManualMerge();
}
void MainWindow::updateManualMerge() {
    if(!manualMergeCommit_)return;
    const auto& p=controller_->layerProject();const auto& w=controller_->layerWorkspace();
    if(manualMergeActive_) {
        const auto fresh=layerToken(p,w);
        if(fresh.generation!=manualMergeToken_.generation||fresh.resultContext!=manualMergeToken_.resultContext||fresh.resultId!=manualMergeToken_.resultId||fresh.partId!=manualMergeToken_.partId) {exitManualMerge(false);return;}
        if(fresh!=manualMergeToken_||w.busy)setProperty("manualMergeInvalidReason",w.busy?"Workspace is busy. Exit and reopen Manual merge when stopped.":"Result or source changed. Exit and reopen Manual merge.");
    }
    QString reason="Select a fresh, unlocked Result with at least two placements";
    const auto r=std::find_if(p.results.begin(),p.results.end(),[&](const auto& r){return r.id==w.resultId;});
    const auto eligibility=checkResultAction(p,w.resultId,ResultAction::ManualEdit);
    if(!eligibility.allowed&&!eligibility.reason.empty())reason=QString::fromStdString(eligibility.reason);
    const bool eligible=w.resultContext&&!w.busy&&!manualSortActive_&&!resultPlaybackTimer_.isActive()&&!animController_->isPlaying()&&
        r!=p.results.end()&&!r->locked&&r->placementItems.size()>=2&&eligibility.allowed;
    if(r!=p.results.end()&&r->locked)reason="Unlock this result before merging";
    auto* entry=ribbonToolbar_->action("merge-manual");entry->setEnabled(eligible&&!manualMergeActive_);entry->setToolTip(eligible?"Choose first and last placement; right-click Merge":reason);
    if(auto *automatic=ribbonToolbar_->action("merge-auto")) {
        const bool autoEligible=eligible&&!manualMergeActive_;
        automatic->setEnabled(autoEligible);automatic->setToolTip(autoEligible?"Auto merge eligible tail/short placements":reason);
    }
    if(auto* b=ribbonToolbar_->findChild<QToolButton*>("tool-merge"))b->setToolTip(entry->toolTip());
    manualMergeUndo_->setEnabled(!manualMergeActive_&&!manualSortActive_&&controller_->canUndo());
    manualMergeRedo_->setEnabled(!manualMergeActive_&&!manualSortActive_&&controller_->canRedo());
    manualMergeCommit_->setEnabled(false);manualMergeDraft_.reset();
    if(!manualMergeActive_)return;
    const auto invalid=property("manualMergeInvalidReason").toString();
    if(!invalid.isEmpty())reason=invalid;
    else if(manualMergeRange_.size()<2)reason=manualMergeRange_.empty()?"Choose the first placement":"Choose the last placement · at least two required";
    else {manualMergeDraft_=controller_->prepareManualMerge(w.resultId,manualMergeRange_,&reason);}
    const bool valid=manualMergeDraft_.has_value();manualMergeCommit_->setEnabled(valid);
    if(valid) {
        const auto first=std::find(manualMergeOrder_.begin(),manualMergeOrder_.end(),manualMergeRange_.front())-manualMergeOrder_.begin()+1;
        const auto last=std::find(manualMergeOrder_.begin(),manualMergeOrder_.end(),manualMergeRange_.back())-manualMergeOrder_.begin()+1;
        reason=QString("Range P%1–P%2 · %3 placements · %4 internal contours").arg(first).arg(last).arg(manualMergeRange_.size()).arg(2*(manualMergeRange_.size()-1));
    }
    manualMergeStatus_->setText(reason);manualMergeStatus_->setToolTip(reason);
    manualMergeBar_->setStyleSheet(valid||(invalid.isEmpty()&&manualMergeRange_.size()<2)?"QWidget#manualMergeBar{background:#f0f4f8;border:1px solid #9daebd;} QLabel{color:#123b64;border:0;background:transparent;} QPushButton{background:white;color:#123b64;border:1px solid #a0a8af;}":"QWidget#manualMergeBar{background:#fff0e6;border:1px solid #be744e;} QLabel{color:#8d381b;border:0;background:transparent;} QPushButton{background:white;color:#123b64;}");
    manualMergeBar_->setGeometry(14,55,qMax(1,viewer_->width()-28),39);manualMergeBar_->show();manualMergeBar_->raise();
    manualMergeGuidance_->move(20,104);manualMergeGuidance_->show();manualMergeGuidance_->raise();
    statusLabel_->setText("Manual merge · range is staged until Merge");
    viewer_->setMergePlacementRange(true,manualMergeRange_);placementStrip_->setMergeRange(true,manualMergeRange_);
    ribbonToolbar_->setEnabled(false);partsListWidget_->setEnabled(false);nestingResults_->setEnabled(false);layerPanel_->setEnabled(false);animToolbar_->setEnabled(false);
    if(auto* layers=findChild<QToolButton*>("projectLayersEntry"))layers->setEnabled(false);
    // Also cover hidden menu shortcuts/programmatic triggers; context actions are separate.
    for(const auto& state:manualMergeActionStates_)if(state.first&&state.first!=manualMergeCommit_)state.first->setEnabled(false);
}
void MainWindow::exitManualMerge(bool restore,bool committed) {
    if(!manualMergeActive_)return;
    const bool same=manualMergeToken_==layerToken(controller_->layerProject(),controller_->layerWorkspace());
    manualMergeActive_=false;setProperty("manualMergeActive",false);manualMergeDraft_.reset();manualMergeRange_.clear();
    manualMergeBar_->hide();manualMergeGuidance_->hide();viewer_->setMergePlacementRange(false,{});placementStrip_->setMergeRange(false,{});
    for(const auto& state:manualMergeActionStates_)if(state.first)state.first->setEnabled(state.second);manualMergeActionStates_.clear();
    if(restore&&same)resultContourSelection_=manualMergePriorSelection_;else resultContourSelection_.clear();manualMergePriorSelection_.clear();
    if(auto* menu=findChild<QMenu*>("manualMergeContextMenu"))menu->close();
    animToolbar_->setEnabled(true);if(auto* layers=findChild<QToolButton*>("projectLayersEntry"))layers->setEnabled(true);
    refreshLayerBindings();
    if(!committed) {
        appendLog(same?"Manual merge exited":"Context changed - Manual merge range discarded");
        statusLabel_->setText(same?"Manual merge cancelled · project retained":"Manual merge range discarded · context changed");
    }
}
void MainWindow::commitManualMerge() {
    if(!manualMergeActive_||!manualMergeDraft_)return;
    if(manualMergeToken_!=layerToken(controller_->layerProject(),controller_->layerWorkspace())){exitManualMerge(false);return;}
    const auto candidate=*manualMergeDraft_;const auto priorSelection=manualMergePriorSelection_;QString error;
    // Synchronous controller signals invalidate the session after the atomic write.
    if(controller_->commitManualMerge(candidate,&error)) {
        exitManualMerge(false,true);
        const auto& workspace=controller_->layerWorkspace();
        if(workspace.resultContext&&workspace.resultId==candidate.token.resultId&&controller_->layerProject().generation==candidate.token.generation)
            resultContourSelection_=priorSelection;
        QStringList members;for(const auto& id:candidate.group.placementIds)members<<QString::fromStdString(id);
        appendLog(QString("Manual merge: %1 · %2 Pseudo contours").arg(members.join(" – ")).arg(candidate.group.internalCutoffs.size()));
        refreshLayerBindings();statusLabel_->setText(QString("Manual merge complete · %1 placements / %2 Pseudo contours").arg(candidate.group.placementIds.size()).arg(candidate.group.internalCutoffs.size()));
    }else{manualMergeDraft_.reset();manualMergeCommit_->setEnabled(false);manualMergeStatus_->setText(error);appendLog(error);}
}
void MainWindow::openMergeContextMenu(const QPoint& global) {
    if(controller_->layerWorkspace().busy&&!manualMergeActive_)return;
    auto* menu=new QMenu(this);menu->setAttribute(Qt::WA_DeleteOnClose);menu->setObjectName("manualMergeContextMenu");menu->setFixedWidth(235);
    menu->setToolTipsVisible(true);menu->setStyleSheet("QMenu{background:#fafafa;color:#123b64;border:1px solid #999;padding:4px;} QMenu::item{height:24px;padding:0 28px;} QMenu::item:selected{background:#dde8f2;} QMenu::item:disabled{color:#929292;}");
    if(manualMergeActive_) {
        const auto session=property("manualMergeSessionId").toULongLong();const auto captured=manualMergeDraft_;
        auto* merge=menu->addAction("Merge");merge->setObjectName("manualMergeCommitMenu");merge->setEnabled(manualMergeCommit_->isEnabled());
        connect(merge,&QAction::triggered,this,[this,session,captured]{
            if(!manualMergeActive_||session!=property("manualMergeSessionId").toULongLong()||!captured||!manualMergeDraft_||
               captured->token!=manualMergeDraft_->token||captured->group!=manualMergeDraft_->group)return;
            commitManualMerge();
        });
        auto* layer=menu->addAction("Change cutoff line layer");layer->setEnabled(false);
        layer->setToolTip("Original layers retained · optional layer override deferred");
        auto* note=new QLabel("Original layers retained · optional layer override\ndeferred",menu);note->setStyleSheet("color:#777;font:10px 'Segoe UI';padding:4px 6px;");
        auto* item=new QWidgetAction(menu);item->setDefaultWidget(note);menu->addAction(item);
        menu->addAction("Exit",this,[this]{exitManualMerge();});
    } else {menu->addAction(manualMergeUndo_);menu->addAction(manualMergeRedo_);menu->addSeparator();}
    menu->addAction("Zoom → View all",viewer_,&TubeViewerWidget::fitAll);menu->popup(global);
}
void MainWindow::openCurrentResultExport(const QString& resultId) {
    const auto& workspace=controller_->layerWorkspace();
    if(workspace.busy||manualMergeActive_||!workspace.resultContext||workspace.resultId!=resultId.toStdString())return;
    const auto& results=controller_->layerProject().results;
    const auto result=std::find_if(results.begin(),results.end(),[&](const auto& r){return r.id==workspace.resultId;});
    if(result==results.end())return;
    if(result->mergeGroups.empty()){openResultExport(resultId);return;}
    // The current-only entry rejects in place, as reviewed in MM-R02-P2. File
    // Export keeps its existing scope selector so other Results remain available.
    const QString reason="Export blocked: grouped Result is not supported by the current output schema. No file was written.";
    manualMergeExportWarning_->setText(reason);
    manualMergeExportWarning_->setGeometry(24,viewer_->height()-147,qMax(1,viewer_->width()-48),42);
    manualMergeExportWarning_->show();manualMergeExportWarning_->raise();
    statusLabel_->setText("Grouped Result export is unsupported by the current output schema.");appendLog(reason);
}
bool MainWindow::filterManualMergeEvent(QObject* watched,QEvent* event) {
    if(watched==this&&event->type()==QEvent::Close){exitManualMerge(false);return false;}
    if(watched!=viewer_)return false;
    if(event->type()==QEvent::Resize&&manualMergeExportWarning_&&!manualMergeExportWarning_->isHidden())
        manualMergeExportWarning_->setGeometry(24,viewer_->height()-147,qMax(1,viewer_->width()-48),42);
    if(event->type()==QEvent::ContextMenu&&!manualMergeActive_&&ribbonToolbar_->action("tool-measure")->isChecked())return false;
    if(event->type()==QEvent::ContextMenu&&(manualMergeActive_||controller_->layerWorkspace().resultContext)) {
        openMergeContextMenu(static_cast<QContextMenuEvent*>(event)->globalPos());return true;
    }
    if(manualMergeActive_&&event->type()==QEvent::KeyPress&&static_cast<QKeyEvent*>(event)->key()==Qt::Key_Escape) {
        if(auto* popup=QApplication::activePopupWidget())popup->close();else exitManualMerge();return true;
    }
    if(event->type()==QEvent::Resize&&manualMergeActive_) {
        manualMergeBar_->setGeometry(14,55,qMax(1,viewer_->width()-28),39);manualMergeBar_->raise();manualMergeGuidance_->raise();
    }
    return false;
}
}
