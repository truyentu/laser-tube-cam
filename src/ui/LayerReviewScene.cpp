#include "LayerReviewScene.h"
#include "LayerReviewFixture.h"
#include "DocumentController.h"
#include <QPainter>
#include <algorithm>

namespace ltc {
namespace {
class ReviewScene final : public QWidget {
public:
    ReviewScene(DocumentController& controller,QWidget* parent):QWidget(parent),controller_(controller) {
        setObjectName("layerReviewScene");
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAutoFillBackground(false);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);p.fillRect(rect(),Qt::black);p.setRenderHint(QPainter::Antialiasing);
        const auto fixture=layerReviewFixture();const auto& project=controller_.layerProject();
        const auto workspace=controller_.layerWorkspace();
        const auto result=std::find_if(project.results.begin(),project.results.end(),[&](const auto& r){return r.id==workspace.resultId;});
        const auto part=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto& a){return a.id==workspace.partId;});
        const bool empty=part==project.parts.end();
        auto font=[&](int size,int weight=400,const char* family="Segoe UI") {QFont f(family);f.setPixelSize(size);f.setWeight(QFont::Weight(weight));p.setFont(f);};
        QString title=empty?QString("Empty project"):fixture.parts[0].name.section(QStringLiteral(" · "),0,0);
        QString spec=empty?QString("Create / Import → Craft → Nest → Sort → Export"):
            fixture.parts[0].name+QString(" · %1 source contours").arg(part->contours.size());
        if(workspace.resultContext && result!=project.results.end()) {
            if(result->stock) {const auto &s=*result->stock;title=QString::fromStdString(s.name);spec=QString("%1 placements × %2 repeats · stock %3 mm").arg(result->placements).arg(s.repeats).arg(s.lengthMm);}
            else {title=QString::fromStdString(result->id);spec=QString("%1 placements · stock accounting unavailable").arg(result->placements);}
        }
        p.setPen(Qt::white);font(16,700);p.drawText(QPointF(20,29),title);
        font(13);p.drawText(QPointF(20,53),spec);
        p.setPen(QColor("#999999"));font(9);p.drawText(QRectF(0,12,width()-10,14),Qt::AlignRight,"SCHEMATIC · REVIEW FIXTURES");
        const bool workflowResult=qEnvironmentVariable("LTC_UI_REVIEW_STATE").startsWith("workflow-")&&workspace.resultContext&&result!=project.results.end();
        if(workflowResult) {
            const bool manual=parentWidget()->property("resultReviewManual").toBool();
            const auto picks=parentWidget()->property("resultReviewOrder").toStringList();
            const auto selected=parentWidget()->property("resultReviewSelection").toStringList();
            const auto active=parentWidget()->property("resultReviewActive").toString();
            std::vector<std::string> identities;
            for(const auto &placement:result->placementItems)for(const auto &contour:placement.contourIds)identities.push_back(placement.id+"/"+contour);
            const int count=static_cast<int>(identities.size());
            for(int i=0;i<count;++i) {
                const auto id=QString::fromStdString(identities[i]);
                const int committed=static_cast<int>(std::distance(result->order.begin(),std::find(result->order.begin(),result->order.end(),identities[i])))+1;
                const int ordinal=manual&&!picks.contains(id)?0:committed;
                const QPointF center(width()*(.24+.169*i),height()*.373);
                QPen pen(manual&&ordinal==0?QColor("#888888"):selected.contains(id)?QColor("#b5ef48"):QColor("#00ed00"),1.7);
                if(selected.contains(id))pen.setDashPattern({1,2});
                p.setPen(pen);p.setBrush(Qt::NoBrush);p.save();p.translate(center);p.rotate(-25);p.drawEllipse(QRectF(-33,-55,66,110));p.restore();
                if(ordinal>0) {p.setPen(Qt::white);font(18);p.drawText(center+QPointF(-20,-62),QString::number(ordinal));}
                if(id==active) {
                    p.setPen(Qt::NoPen);p.setBrush(QColor("#ff3b30"));
                    p.drawPolygon(QPolygonF{center+QPointF(-30,-95),center+QPointF(-10,-105),center+QPointF(2,-50)});
                }
            }
        }
        p.save();
        const double scale=std::min(width()/1000.,height()/500.);
        p.translate((width()-1000*scale)/2,(height()-500*scale)/2);p.scale(scale,scale);
        const QPointF centers[]={{330,285},{670,140},{520,230}};
        if(!empty&&!workflowResult)for(size_t i=0;i<part->contours.size()&&i<3;++i) {
            const auto& binding=part->contours[i];
            auto layer=std::find_if(project.layers.begin(),project.layers.end(),[&](const auto& l){return l.id==binding.layerId;});
            if(layer==project.layers.end())continue;
            QPen pen(QColor(QString::fromStdString(layer->color)),1.7);
            const bool selected=!workspace.resultContext&&std::any_of(workspace.selected.begin(),workspace.selected.end(),[&](const auto& r){return r.partId==part->id&&r.epoch==part->epoch&&r.localId==binding.localId;});
            if(selected)pen.setDashPattern({2/1.7,3/1.7});
            p.setPen(pen);p.setBrush(Qt::NoBrush);const auto c=centers[i];
            p.save();p.translate(c);
            if(binding.kind==ContourKind::Mark) {p.drawLine(QPointF(-25,-22),QPointF(25,22));p.drawLine(QPointF(25,-22),QPointF(-25,22));}
            else {p.rotate(-25);const bool hole=binding.kind==ContourKind::Hole;p.drawEllipse(QRectF(hole?-30:-49,hole?-44:-80,hole?60:98,hole?88:160));}
            p.restore();p.setPen(Qt::white);font(18,400,"Arial");p.drawText(c+QPointF(-20,-85),QString::number(i+1));
        }
        p.restore();
        if(workspace.resultContext && result!=project.results.end() && result->placementItems.empty()) {
            QRectF strip(100,height()-86,width()-120,26);p.setPen(QColor("#555555"));p.fillRect(strip,QColor("#333333"));p.drawRect(strip);font(9);
            double x=strip.x();for(int i=0;i<result->placements;++i){QRectF cell(x,strip.y(),strip.width()*.03,26);p.fillRect(cell,QColor("#72549e"));p.setPen(QColor("#8b6db4"));p.drawRect(cell);p.setPen(Qt::white);p.drawText(cell,Qt::AlignCenter,QString("P%1").arg(i+1));x+=cell.width()+2;}
            p.setPen(QColor("#aaaaaa"));p.drawText(QRectF(x,strip.y(),strip.right()-x,26),Qt::AlignCenter,"Remnant · schematic");
        }
        p.save();p.translate(15,height()-148);p.scale(60/70.,60/70.);font(10,400,"Arial");
        p.setPen(QPen(Qt::blue,1.6));p.drawLine(15,49,15,10);p.drawText(11,9,"Z");
        p.setPen(QPen(Qt::red,1.6));p.drawLine(15,49,51,65);p.drawText(54,68,"X");
        p.setPen(QPen(QColor("#00ee00"),1.6));p.drawLine(15,49,43,28);p.drawText(44,28,"Y");p.restore();
    }
private:
    DocumentController& controller_;
};
}
QWidget *createLayerReviewScene(DocumentController& controller,QWidget* parent) {
    // A caller cannot enable the schematic in the normal, non-capture product.
    if(qEnvironmentVariable("LTC_UI_CAPTURE_DIR").isEmpty()||qEnvironmentVariable("LTC_UI_REVIEW_SCENE")!="schematic")return nullptr;
    auto* scene=new ReviewScene(controller,parent);scene->setGeometry(parent->rect());scene->show();return scene;
}
}
