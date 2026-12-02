#pragma once

#include <QCheckBox>
#include <QPainter>
#include <QPainterPath>

namespace ltc {
// Browser-style presentation only. Native checkbox state, input and accessible
// role remain owned by QCheckBox / the existing table model.
inline void paintLibraryCheck(QPainter& p, const QRectF& bounds, Qt::CheckState state,
                              bool enabled=true, qreal radius=2) {
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    const bool checked=state!=Qt::Unchecked;
    p.setPen(QPen(QColor(enabled?(checked?"#0075ff":"#767676"):"#aaa"),1));
    p.setBrush(QColor(checked?(enabled?"#0075ff":"#aaa"):"white"));
    p.drawRoundedRect(bounds.adjusted(.5,.5,-.5,-.5),radius,radius);
    if(checked) {
        QPainterPath mark;
        const qreal x=bounds.x(),y=bounds.y(),w=bounds.width(),h=bounds.height();
        if(state==Qt::PartiallyChecked) {
            mark.moveTo(x+w*.24,y+h*.5);mark.lineTo(x+w*.76,y+h*.5);
        } else {
            mark.moveTo(x+w*.22,y+h*.51);mark.lineTo(x+w*.43,y+h*.72);
            mark.lineTo(x+w*.80,y+h*.25);
        }
        p.setPen(QPen(Qt::white,1.7,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.drawPath(mark);
    }
    p.restore();
}

class LibraryCheckBox final : public QCheckBox {
public:
    using QCheckBox::QCheckBox;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        paintLibraryCheck(p,QRectF(0,(height()-13)/2.,13,13),checkState(),isEnabled());
        if(hasFocus()) {
            p.setPen(QPen(QColor("#777"),1,Qt::DotLine));
            p.drawRect(rect().adjusted(0,0,-1,-1));
        }
    }
};
}
