#include "LayerContextWidget.h"
#include <core/result_workflow.h>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QTextLayout>
#include <QToolButton>
#include <QtMath>
#include <algorithm>
#include <unordered_map>

namespace ltc {
namespace {
class ContextDisclosure final : public QToolButton {
public:
    using QToolButton::QToolButton;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this); p.setPen(Qt::NoPen); p.setBrush(QColor("#222"));
        p.setRenderHint(QPainter::Antialiasing);
        // Match the reviewed seven-pixel disclosure bounds, retaining the
        // QToolButton's native checked, keyboard and accessibility behavior.
        if(isChecked())p.drawPolygon(QPolygonF({{0,4.75},{7,4.75},{3.5,11.75}}));
        else p.drawPolygon(QPolygonF({{1,4},{8,7.5},{1,11}}));
        p.setRenderHint(QPainter::Antialiasing,false);
        p.setPen(QColor("#222"));p.setFont(font());
        p.drawText(QRect(12,0,width()-12,height()),Qt::AlignLeft|Qt::AlignVCenter,text());
        if(hasFocus()) { p.setPen(QPen(QColor("#777"),1,Qt::DotLine));p.setBrush(Qt::NoBrush);p.drawRect(rect().adjusted(0,0,-1,-1)); }
    }
};
}
// Explicit line boxes keep browser paragraph spacing independent of Qt rich-text
// paragraph/table heuristics. Text stays live and accessible through QLabel.
class ContextText final : public QLabel {
public:
    ContextText(int pixels, qreal lineHeight, const char* color, QWidget* parent,
                int weight = QFont::Normal) : QLabel(parent), lineHeight_(lineHeight) {
        QFont f("Segoe UI"); f.setPixelSize(pixels); f.setWeight(QFont::Weight(weight));
        // Preserve fractional horizontal advances in the reviewed small text.
        // A five-string Windows-font probe verified this local hint/origin pair.
        f.setHintingPreference(QFont::PreferVerticalHinting);
        setFont(f); setTextFormat(Qt::PlainText);
        setStyleSheet(QString("font:%1 %2px 'Segoe UI';color:%3;background:transparent;border:0;")
                          .arg(weight).arg(pixels).arg(color));
    }
    qreal textHeight(int width) const { return layoutText(nullptr, width); }
protected:
    void paintEvent(QPaintEvent*) override { QPainter p(this); p.setPen(palette().color(QPalette::WindowText)); layoutText(&p, width()); }
private:
    qreal layoutText(QPainter* painter, int width) const {
        if(text().isEmpty()) return 0;
        qreal y = 0;
        for(const QString& paragraph : text().split('\n')) {
            QTextLayout layout(paragraph, font());
            QTextOption option; option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
            layout.setTextOption(option); layout.beginLayout();
            for(;;) {
                auto line = layout.createLine(); if(!line.isValid()) break;
                line.setLineWidth(std::max(1,width));
                line.setPosition(QPointF(0, y + (lineHeight_ - line.height()) / 2));
                y += lineHeight_;
            }
            layout.endLayout();
            if(painter) layout.draw(painter, QPointF(.25,-.25));
            if(paragraph.isEmpty()) y += lineHeight_;
        }
        return y;
    }
    qreal lineHeight_;
};

LayerContextWidget::LayerContextWidget(QWidget* parent) : QWidget(parent) {
    setObjectName("layerContextContent");
    setStyleSheet("QWidget#layerContextContent {background:#fafafa;}");
    heading_ = new ContextText(11,15,"#222",this,QFont::Bold); heading_->setText("Current context");
    summary_ = new ContextText(11,17.6,"#222",this);
    view_ = new ContextText(10,16,"#777",this);
    reason_ = new ContextText(10,15,"#777",this);
    preview_ = new ContextText(10,15,"#777",this);
    identity_ = new ContextText(10,16,"#222",this); identity_->setObjectName("contextIdentity");
    heading_->setObjectName("contextHeading"); summary_->setObjectName("contextSummary");
    view_->setObjectName("contextViewState"); reason_->setObjectName("contextAssignReason");
    preview_->setObjectName("contextPreviewStatus");
    disclosure_ = new ContextDisclosure(this); disclosure_->setObjectName("contextIdentityToggle");
    disclosure_->setCheckable(true); disclosure_->setChecked(true);
    disclosure_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    disclosure_->setStyleSheet("QToolButton {font:11px 'Segoe UI';color:#222;border:0;background:transparent;text-align:left;padding:0;} QToolButton:focus {border:1px dotted #777;}");
    connect(disclosure_, &QToolButton::toggled, this, [this] {
        identity_->setVisible(disclosure_->isChecked());
        arrange();
    });
    export_ = new QPushButton("Export current result",this); export_->setObjectName("contextExportCurrent");
    sort_ = new QPushButton("Sort current",this); sort_->setObjectName("contextSortCurrent");
    manualStock_ = new QPushButton("Manual stock",this); manualStock_->setObjectName("contextManualStock");
    place_ = new QPushButton("Place part",this); place_->setObjectName("contextPlacePart");
    for(auto* button : {export_,sort_,manualStock_,place_}) {
        button->setEnabled(false);
        button->setStyleSheet("QPushButton {font:10px 'Segoe UI';color:#222;border:1px solid #aaa;background:white;padding:5px;} QPushButton:disabled {color:#929292;}");
        button->hide();
    }
    connect(export_, &QPushButton::clicked, this, [this] {
        emit exportCurrentRequested(export_->property("resultId").toString());
    });
    connect(sort_, &QPushButton::clicked, this, [this] {
        emit sortCurrentRequested(sort_->property("resultId").toString());
    });
    connect(manualStock_, &QPushButton::clicked, this, [this] {
        emit manualStockRequested(manualStock_->property("partId").toString());
    });
    connect(place_, &QPushButton::clicked, this, [this] {
        emit placeCurrentRequested(place_->property("resultId").toString());
    });
}

void LayerContextWidget::setPlaceAvailable(bool allowed) {
    place_->setEnabled(allowed);
    place_->setToolTip(allowed ? "Place one checked compatible source part; lock retained"
        : "Check one compatible source with remaining demand and capacity in fresh stock");
}
void LayerContextWidget::setContext(const LayerProject& project, const LayerWorkspace& workspace, bool review, bool camGeometryCurrent) {
    const auto part = std::find_if(project.parts.begin(),project.parts.end(),[&](const auto& p){return p.id==workspace.partId;});
    const auto result = std::find_if(project.results.begin(),project.results.end(),[&](const auto& r){return r.id==workspace.resultId;});
    resultContext_ = workspace.resultContext;
    const bool hasResult = resultContext_ && result!=project.results.end();
    const bool hasPart = !resultContext_ && part!=project.parts.end();
    export_->setVisible(hasResult); sort_->setVisible(hasResult); place_->setVisible(hasResult); manualStock_->setVisible(hasPart);
    const QString resultId = hasResult ? QString::fromStdString(result->id) : QString();
    export_->setProperty("resultId", resultId); sort_->setProperty("resultId", resultId);
    place_->setProperty("resultId", resultId); manualStock_->setProperty("partId", hasPart ? QString::fromStdString(part->id) : QString());
    const bool exportAllowed = !workspace.busy && hasResult && checkResultAction(project, result->id, ResultAction::Export).allowed;
    const bool sortAllowed = !workspace.busy && hasResult && checkResultAction(project, result->id, ResultAction::Sort).allowed;
    const bool placeAllowed = !workspace.busy && hasResult && checkResultAction(project, result->id, ResultAction::ManualEdit).allowed;
    export_->setEnabled(exportAllowed); sort_->setEnabled(sortAllowed);
    place_->setEnabled(placeAllowed); manualStock_->setEnabled(!workspace.busy && hasPart);
    export_->setToolTip(exportAllowed ? "Preview a read-only summary; no file is written"
                                      : "Unavailable until this result is fresh and non-empty");
    sort_->setToolTip(sortAllowed ? "Choose a result sorting strategy; unavailable geometry operations stay disabled"
                                  : "Unavailable until this result is fresh and unlocked");
    place_->setToolTip(placeAllowed ? "Place one checked compatible source part in this stock (lock retained)" : "Unavailable until this stock is fresh and valid");
    auto alias = [review](const std::string& id){return (review?QString("c"):QString()) + QString::fromStdString(id);};
    auto caption = review?QString("Review identity / Craft"):QString("Part Info & Craft");
    disclosure_->setText(caption);
    identity_->setVisible(disclosure_->isChecked());
    for(auto& row : bindings_) { delete row.swatch; delete row.label; delete row.layer; }
    bindings_.clear();
    if(resultContext_ && result!=project.results.end()) {
        // Display compact contour numbers while commands retain the complete
        // producer identity. Derive numbers from placement contours, never from
        // the current sorted order (which would hide a reordered permutation).
        std::unordered_map<std::string,int> ordinals;
        int ordinal=0;
        for(const auto& placement:result->placementItems)
            for(const auto& contour:placement.contourIds)
                ordinals.emplace(placement.id+"/"+contour,++ordinal);
        QStringList order;
        for(const auto& id:result->order) {
            const auto found=ordinals.find(id);
            order << (found==ordinals.end()?alias(id):QString::number(found->second));
        }
        const bool stockReady=result->stock && validResultStock(*result->stock);
        QStringList summary{QString("%1 placements / stock").arg(result->placements),
            stockReady?QString("%1 stock repeats").arg(result->stock->repeats):QString("Stock repeats unavailable")};
        if(stockReady) {
            const auto& stock=*result->stock;
            summary << QString("Reserved tail: %1 mm").arg(stock.reservedTailMm,0,'g',12)
                    << "Remnant includes reserved tail"
                    << QString("Used span: %1 mm (includes spacing)").arg(stock.usedSpanMm,0,'g',12);
        } else summary << "Stock accounting unavailable";
        summary << "Order: "+order.join(QStringLiteral(" → "));
        summary_->setText(summary.join('\n'));
        identity_->setText(QString("Result %1 · %2").arg(QString::fromStdString(result->id),
            result->stale.empty()?(review?"Fresh fixture":"Fresh"):"Stale"));
        std::size_t internal=0;for(const auto& group:result->mergeGroups)internal+=group.internalCutoffs.size();
        identity_->setText(identity_->text()+QString("\n%1 Merge %2 · %3 internal cutoff refs%4")
            .arg(result->mergeGroups.size()).arg(result->mergeGroups.size()==1?"group":"groups").arg(internal)
            .arg(result->stale.empty()?"":" (historical)"));
    } else {
        summary_->setText(resultContext_?"Result context · unavailable":part==project.parts.end()?"No source part":"Part context · no result selected");
        identity_->setText(part==project.parts.end()?"No part":QString("Part %1 · Craft revision %2").arg(QString::fromStdString(part->id)).arg(part->craftRevision));
    }
    view_->setText(QString("%1\nActive view: L%2 · view only")
        .arg(resultContext_||part==project.parts.end()?QString("No source contour selection"):QString("%1 selected · %2 source contours").arg(workspace.selected.size()).arg(part->contours.size()))
        .arg(QString::fromStdString(workspace.activeLayerId).right(2).toInt()));
    reason_->setText(workspace.busy?"Workspace is busy — wait until stopped":resultContext_||part==project.parts.end()?"Activate a source part to assign layers":"Assign layer… is in Process.");
    QString readiness=camGeometryCurrent && !resultContext_
        ? "CAM geometry current · recipe / timed playback unavailable"
        : "Preview unavailable · select a source contour";
    if(hasResult) {
        readiness="Grouped membership is Result-owned";
        reason_->setText("Source layer assignments retained");
    }
    if(part!=project.parts.end() && !resultContext_) {
        for(const auto& binding : part->contours) {
            const auto layer=std::find_if(project.layers.begin(),project.layers.end(),[&](const auto& l){return l.id==binding.layerId;});
            if(layer==project.layers.end())continue;
            const bool selected=std::any_of(workspace.selected.begin(),workspace.selected.end(),[&](const auto& ref){return ref.partId==part->id&&ref.epoch==part->epoch&&ref.localId==binding.localId;});
            auto* swatch=new QLabel(this); swatch->setStyleSheet(QString("background:%1;border:1px solid #89959d;").arg(QString::fromStdString(layer->color)));
            auto* label=new ContextText(10,14,selected?"#166795":"#222",this,selected?QFont::DemiBold:QFont::Normal);
            const char* kind=binding.kind==ContourKind::Cutoff?"cutoff":binding.kind==ContourKind::Hole?"hole":"mark";
            label->setText(alias(binding.localId)+" · "+kind);
            auto* slot=new ContextText(10,14,"#222",this); slot->setText(QString("L%1").arg(std::distance(project.layers.begin(),layer)+1));
            bindings_.push_back({swatch,label,slot}); swatch->show();label->show();slot->show();
        }
        if(!camGeometryCurrent && !workspace.selected.empty()) {
            const auto& ref=workspace.selected.front();
            const auto binding=std::find_if(part->contours.begin(),part->contours.end(),[&](const auto& b){return ref.partId==part->id&&ref.epoch==part->epoch&&ref.localId==b.localId;});
            if(binding!=part->contours.end()) {
                const auto layer=std::find_if(project.layers.begin(),project.layers.end(),[&](const auto& l){return l.id==binding->layerId;});
                if(layer!=project.layers.end()) readiness=QString("L%1 · %2").arg(std::distance(project.layers.begin(),layer)+1).arg(QString::fromStdString(layerReadiness(*layer)).replace(" - ",QStringLiteral(" · ")));
            }
        }
    }
    preview_->setText(readiness); arrange();
}

void LayerContextWidget::resizeEvent(QResizeEvent* event) { QWidget::resizeEvent(event); arrange(); }
void LayerContextWidget::arrange() {
    const int x=8,w=std::max(1,width()-16);
    auto block=[&](ContextText* label,qreal y){const qreal h=label->textHeight(w);label->setGeometry(x,qRound(y),w,qCeil(h));return y+h;};
    block(heading_,8);
    const qreal summaryEnd=block(summary_,34);
    qreal y=summaryEnd+11;
    if(resultContext_&&!export_->isHidden()) {
        // Keep the approved Export/Sort labels readable after adding Place.
        // The context column is too narrow for three full labels in one row;
        // stage the placement action on a second row instead of clipping text.
        export_->setGeometry(x,qRound(y+3),104,26);
        sort_->setGeometry(x+108,qRound(y+3),78,26);
        y+=39;
        place_->setGeometry(x,qRound(y+3),104,26);
        y+=39;
    } else if (!manualStock_->isHidden()) {
        manualStock_->setGeometry(x,qRound(y+3),100,26); y+=39;
    }
    y=block(view_,y)+10;
    y=block(reason_,y)+10;
    for(auto& row:bindings_) {
        row.swatch->setGeometry(x,qRound(y+4),10,10);
        row.label->setGeometry(x+16,qRound(y+2),std::max(1,w-40),14);
        row.layer->setGeometry(x+w-10,qRound(y+2),16,14);
        y+=18;
    }
    if(!bindings_.empty())y+=10;
    y=block(preview_,y)+10;
    disclosure_->setGeometry(x,qRound(y),w,15);y+=15;
    if(disclosure_->isChecked())y=block(identity_,y+10)+10;
    setMinimumHeight(qCeil(y+8));
}
}
