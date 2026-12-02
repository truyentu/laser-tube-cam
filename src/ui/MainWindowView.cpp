#include "MainWindow.h"
#include "ViewTools.h"
#include "ViewPathScene.h"
#include <QMenu>
#include <QSignalBlocker>
#include <QPixmap>
#include <QLabel>
#include <QScrollArea>
#include <algorithm>

namespace ltc {
bool MainWindow::applyViewKeys(const ViewInventory& initial,const std::set<std::string>& keys,QString* error) {
    const auto fresh=inspectView(*controller_,resultContourSelection_);
    if(!fresh.available()||fresh.token!=initial.token||fresh.selected!=initial.selected||manualSortActive_||manualMergeActive_) {
        if(error)*error="Context changed - selection was not applied";return false;
    }
    if(!initial.token.resultContext)return applyPartViewSelection(*controller_,initial,keys,error);
    for(const auto& key:keys)if(std::none_of(fresh.contours.begin(),fresh.contours.end(),[&](const auto& c){return c.key==key;})) {
        if(error)*error="Result contour is unavailable";return false;
    }
    resultContourSelection_=keys;configureResultPlayback();refreshViewTools();return true;
}
void MainWindow::setupViewTools() {
    const auto run=[this](const QString& id) {
        const auto inventory=inspectView(*controller_,resultContourSelection_);if(!inventory.available()||manualSortActive_||manualMergeActive_)return;
        std::set<std::string> keys;QString error;
        try {
            if(id=="deselect")keys={};
            else if(id=="similar")keys=querySimilarViewSelection(inventory);
            else if(id=="reverse") {for(const auto& c:inventory.contours)if(!inventory.selected.contains(c.key))keys.insert(c.key);}
            else {ViewFilter f;
                if(id=="cutoff")f.types.insert(ContourKind::Cutoff);
                if(id=="pseudo")f.pseudo=true;
                if(id=="hole")f.types.insert(ContourKind::Hole);
                if(QStringList{"up","bottom","left","right"}.contains(id))f.face=id.toStdString();
                if(id.startsWith("layer-"))f.layers.insert(layerId(id.mid(6).toInt()));
                keys=queryViewSelection(inventory,f);
            }
            if(!applyViewKeys(inventory,keys,&error))appendLog(error);
        }catch(const std::exception& e){appendLog(QString::fromUtf8(e.what()));}
    };
    for(const auto& id:{"all","reverse","deselect","up","bottom","left","right","cutoff","pseudo","hole","similar"})
        connect(ribbonToolbar_->action("select-"+QString(id)),&QAction::triggered,this,[=]{run(id);});
    for(int n=1;n<=8;++n)connect(ribbonToolbar_->action(QString("select-layer-%1").arg(n)),&QAction::triggered,this,[=]{run(QString("layer-%1").arg(n));});
    connect(ribbonToolbar_->action("select-advanced"),&QAction::triggered,this,[this]{
        if(!inspectView(*controller_,resultContourSelection_).available()||manualSortActive_||manualMergeActive_)return;
        auto* dialog=new AdvancedSelectionDialog([this]{return inspectView(*controller_,resultContourSelection_);},
            [this](const auto& i,const auto& s,QString* e){return applyViewKeys(i,s,e);},controller_->layerProject().layers,this);
        dialog->setAttribute(Qt::WA_DeleteOnClose);dialog->open();
    });
    connect(ribbonToolbar_->action("display-adapt"),&QAction::triggered,viewer_,&TubeViewerWidget::fitAll);
    for(const auto& id:{"normals","processing","unclosed","lead","layout","section","travel"})
        connect(ribbonToolbar_->action("display-"+QString(id)),&QAction::toggled,this,[this,id](bool on){viewer_->setViewOverlay(id,on);});
    connect(viewer_, &TubeViewerWidget::rapidOverlayToggled, this, [this](bool on) {
        if (auto *act = ribbonToolbar_->action("display-travel")) {
            const QSignalBlocker blk(act);
            act->setChecked(on);
        }
    });
    const auto syncRibbonPresetChecks = [this](ViewportBgPreset preset) {
        const std::pair<const char *, ViewportBgPreset> items[4]{
            {"vp-bg-ice-steel",        ViewportBgPreset::IceSteelLight},
            {"vp-bg-horizon",          ViewportBgPreset::SteelHorizon},
            {"vp-bg-slate",            ViewportBgPreset::SoftSlate},
            {"viewport-classic-black", ViewportBgPreset::ClassicBlack},
        };
        for (const auto &[id, p] : items) {
            if (auto *act = ribbonToolbar_->action(QString::fromLatin1(id))) {
                const QSignalBlocker blk(act);
                act->setChecked(p == preset);
            }
        }
    };
    connect(viewer_, &TubeViewerWidget::viewportPresetChanged, this,
            [this, syncRibbonPresetChecks](ViewportBgPreset preset, bool isLight) {
                syncRibbonPresetChecks(preset);
                applyViewportChromeStyle(isLight);
            });
    for (const auto &[id, preset] : {
             std::make_pair("vp-bg-ice-steel", ViewportBgPreset::IceSteelLight),
             std::make_pair("vp-bg-horizon",   ViewportBgPreset::SteelHorizon),
             std::make_pair("vp-bg-slate",     ViewportBgPreset::SoftSlate)}) {
        if (auto *act = ribbonToolbar_->action(QString::fromLatin1(id))) {
            connect(act, &QAction::triggered, this, [this, preset] {
                viewer_->setViewportBgPreset(preset);
            });
        }
    }
    if (auto *classicAct = ribbonToolbar_->action("viewport-classic-black")) {
        connect(classicAct, &QAction::toggled, this, [this](bool classicBlack) {
            viewer_->setViewportGradientEnabled(!classicBlack);
        });
    }
    if (auto *chuckAct = ribbonToolbar_->action("display-chuck")) {
        connect(chuckAct, &QAction::toggled, viewer_, &TubeViewerWidget::setShowChuckDeadZone);
        connect(viewer_, &TubeViewerWidget::chuckDisplayToggled, this, [chuckAct](bool on) {
            const QSignalBlocker blk(chuckAct);
            chuckAct->setChecked(on);
        });
    }
    if (auto *enAct = ribbonToolbar_->action("language-en")) {
        connect(enAct, &QAction::triggered, this, [this] { applyUiLanguage(UiLanguage::English); });
    }
    if (auto *viAct = ribbonToolbar_->action("language-vi")) {
        connect(viAct, &QAction::triggered, this, [this] { applyUiLanguage(UiLanguage::Vietnamese); });
    }
    for(const auto& theme:{"light","dark"})connect(ribbonToolbar_->action("theme-"+QString(theme)),&QAction::triggered,this,[this,theme]{
        const bool dark=QString(theme)=="dark";
        viewer_->setViewportBgPreset(dark ? ViewportBgPreset::SteelHorizon : ViewportBgPreset::IceSteelLight);
        shell_->setStyleSheet(dark?"QWidget#camShell {background:#273341;color:#f1f1f1;}":"QWidget#camShell {background:#ededed;}");
        setProperty("viewTheme",dark?"dark":"light");
        // Keep the original light styles byte-for-byte when returning from the
        // session theme. Child scroll surfaces own their styles independently.
        const auto style=[dark](QWidget* widget,const QString& css) {
            if(!widget)return;
            if(!widget->property("viewLightStyle").isValid())widget->setProperty("viewLightStyle",widget->styleSheet());
            widget->setStyleSheet(dark?css:widget->property("viewLightStyle").toString());widget->update();
        };
        style(ribbonToolbar_,"RibbonToolbar {background:#30343a;border-bottom:1px solid #aaa;}");
        style(ribbonToolbar_->findChild<QScrollArea*>("camRibbonScroll"),"QScrollArea,QScrollArea>QWidget>QWidget {background:#30343a;border:0;}");
        for(auto* caption:ribbonToolbar_->findChildren<QLabel*>())if(caption->objectName().startsWith("ribbonCaption-"))
            style(caption,"color:#e5e9ef;border:0;background:transparent;");
        for(auto* menu:ribbonToolbar_->findChildren<QMenu*>())if(QStringList{"selectMenu","displayMenu","viewMenu","viewLayerMenu","viewThemeMenu","viewLanguageMenu"}.contains(menu->objectName()))
            style(menu,menu->styleSheet()+"QMenu {background:#30343a;color:#e5e9ef;} QMenu::item {color:#e5e9ef;} QMenu::item:disabled{color:#a3a9b0;} QMenu::item:selected {background:#475567;}");
        // The footer uses custom-painted labels; its containing surface remains
        // explicit so text contrast does not depend on the shell background.
        style(libraryFooter_,libraryFooter_->styleSheet()+"QWidget{background:#30343a;} QToolButton{background:transparent;color:#e5e9ef;border:0;}");
        for(auto* label:partsListWidget_->findChildren<QLabel*>())
            if(label->text().contains("demand and stock repeats are separate"))
                style(label,label->styleSheet()+"color:#e5e9ef;");
        ribbonToolbar_->update();
    });
    connect(ribbonToolbar_->action("tool-measure"),&QAction::toggled,viewer_,&TubeViewerWidget::setMeasureMode);
    connect(viewer_,&TubeViewerWidget::measureModeChanged,this,[this](bool on){const QSignalBlocker block(ribbonToolbar_->action("tool-measure"));ribbonToolbar_->action("tool-measure")->setChecked(on);});
    connect(viewer_,&TubeViewerWidget::measurementCompleted,this,&MainWindow::appendLog);
    connect(controller_,&DocumentController::selectionChanged,this,&MainWindow::refreshViewTools);
    refreshViewTools();
}
void MainWindow::refreshViewTools() {
    auto inventory=inspectView(*controller_,resultContourSelection_);const bool available=inventory.available()&&!manualSortActive_&&!manualMergeActive_;
    if(inventory.token.resultContext)if(auto* label=partsListWidget_->findChild<QLabel*>("contextViewState"))
        label->setText(QString("%1 selected · %2 Result contours\nActive view: L%3 · view only")
            .arg(inventory.selected.size()).arg(inventory.contours.size())
            .arg(QString::fromStdString(controller_->layerWorkspace().activeLayerId).right(2).toInt()));
    inventory.paths=std::make_shared<const ViewPathScene>(inspectViewPaths(*controller_,inventory));
    const auto& token=inventory.token;
    const auto context=QString("%1/%2/%3/%4/%5").arg(token.generation).arg(token.revision)
        .arg(token.resultContext).arg(QString::fromStdString(token.partId),QString::fromStdString(token.resultId));
    viewer_->setViewContext(context,available);
    for(const auto& id:{"tool-select","tool-view","tool-measure"})ribbonToolbar_->action(id)->setEnabled(available);
    auto* pseudoAction=ribbonToolbar_->action("select-pseudo");
    const bool hasPseudo=std::any_of(inventory.contours.begin(),inventory.contours.end(),[](const auto& c){return c.pseudo;});
    pseudoAction->setEnabled(available);
    pseudoAction->setToolTip(hasPseudo?"Select Result-owned qualified internal cutoffs":"No matching Pseudo cutoffs - clears the current contour selection");
    ribbonToolbar_->action("select-similar")->setEnabled(available&&inventory.selected.size()==1);
    ribbonToolbar_->action("select-similar")->setToolTip("Select one contour to find the same shape, size, type and layer");
    ribbonToolbar_->action("display-section")->setEnabled(available&&!viewSectionBoundary(inventory).points.empty());
    ribbonToolbar_->action("display-section")->setToolTip("View the current tube profile; source geometry is unchanged");
    ribbonToolbar_->action("display-travel")->setEnabled(available&&inventory.paths->available()&&!inventory.paths->travel.empty());
    ribbonToolbar_->action("display-travel")->setToolTip(inventory.paths->available()?"Directed preview links between committed path exits and entries":inventory.paths->unavailable);
    const auto scene=token.resultContext?std::shared_ptr<const CamPathScene>{}:controller_->camPathPresentation().scene;
    viewer_->setViewOverlayData(inventory,scene);
    for(const auto& id:{"normals","processing","lead"}) {
        auto* a=ribbonToolbar_->action("display-"+QString(id));a->setEnabled(available&&inventory.paths->available());
        a->setToolTip(inventory.paths->available()?"View only - committed CAM geometry":inventory.paths->unavailable);
    }
    ribbonToolbar_->action("display-unclosed")->setEnabled(available);
    ribbonToolbar_->action("display-layout")->setEnabled(available&&token.resultContext);
    for(const auto& id:{"display-serial","display-starts","display-axes","display-adapt"})ribbonToolbar_->action(id)->setEnabled(true);
    for(int n=1;n<=8;++n) {
        QPixmap swatch(15,15);swatch.fill(QColor(QString::fromStdString(controller_->layerProject().layers[n-1].color)));
        ribbonToolbar_->action(QString("select-layer-%1").arg(n))->setIcon(QIcon(swatch));
    }
}
}
