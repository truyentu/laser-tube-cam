#include "DrawPartDialog.h"
#include "CreateNestedHolesDialog.h"
#include "../DocumentController.h"
#include "../TubeViewerWidget.h"
#include <io/LtcpAuthoring.h>
#include <pipeline/SourceGeometry.h>
#ifdef LTC_HAS_OCCT
#include <geometry/occt/OcctPartBuilder.h>
#endif
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QSaveFile>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QShowEvent>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStackedWidget>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWindow>
#include <algorithm>
#include <cmath>

namespace ltc {
namespace {

bool parseDoubleField(const QLineEdit *edit, double &outVal) {
    if (!edit) return false;
    QString s = edit->text().trimmed();
    if (s.endsWith("inch", Qt::CaseInsensitive)) s.chop(4);
    else if (s.endsWith("in", Qt::CaseInsensitive)) s.chop(2);
    else if (s.endsWith("mm", Qt::CaseInsensitive)) s.chop(2);
    if (s.endsWith("deg", Qt::CaseInsensitive)) s.chop(3);
    if (s.endsWith(QStringLiteral("°"))) s.chop(1);
    s = s.trimmed();
    if (s.isEmpty()) return false;
    bool ok = false;
    double v = QLocale::c().toDouble(s, &ok);
    if (!ok) v = s.toDouble(&ok);
    if (!ok || !std::isfinite(v)) return false;
    outVal = v;
    return true;
}

QString fmtNum(double v) {
    return QString::number(v, 'g', 10);
}

QString profileDisplayName(ProfileType type) {
    switch (type) {
    case ProfileType::Round: return "Circle";
    case ProfileType::Square: return "Square";
    case ProfileType::Rectangular: return "Rectangle";
    case ProfileType::Stadium: return "Waist shape";
    case ProfileType::Ellipse: return "Ellipse";
    case ProfileType::Angle: return "Angle steel";
    case ProfileType::Channel: return "U steel";
    case ProfileType::HotRolledAngle: return "Hot-rolled angle steel";
    case ProfileType::HotRolledChannel: return "Hot-rolled U steel";
    case ProfileType::FlatSteel: return "Flat steel";
    case ProfileType::HBeam: return "H steel";
    case ProfileType::CSteel: return "C steel";
    case ProfileType::TSteel: return "T steel";
    }
    return "Rectangle";
}

QString descriptiveTubeTitle(const TubeProfile &p) {
    switch (p.type) {
    case ProfileType::Round:
        return QString("Circular tube Dia%1").arg(fmtNum(p.outerRadius * 2.0));
    case ProfileType::Square:
        return QString("Square tube Width%1 X R%2").arg(fmtNum(p.width), fmtNum(p.cornerRadius));
    case ProfileType::Rectangular:
        return QString("Rectangular tube Width%1 X Height%2 X R%3")
            .arg(fmtNum(p.width), fmtNum(p.height), fmtNum(p.cornerRadius));
    case ProfileType::Stadium:
        return QString("Oblate tube Width%1 X Height%2").arg(fmtNum(p.width), fmtNum(p.height));
    case ProfileType::Ellipse:
        return QString("Ellipse tube Width%1 X Height%2").arg(fmtNum(p.width), fmtNum(p.height));
    default:
        return QString("%1 Width%2 X Height%3").arg(profileDisplayName(p.type), fmtNum(p.width), fmtNum(p.height));
    }
}

QString branchDisplayName(BranchShapeKind kind) {
    switch (kind) {
    case BranchShapeKind::Circle: return "Circle";
    case BranchShapeKind::Rectangle: return "Rectangle";
    case BranchShapeKind::Waist: return "Waist shape";
    case BranchShapeKind::Ellipse: return "Ellipse";
    case BranchShapeKind::NestedHole: return "Nested hole";
    case BranchShapeKind::RegularPolygon: return "Regular polygon";
    }
    return "Circle";
}

QString vgrooveDisplayName(VGrooveKind kind) {
    switch (kind) {
    case VGrooveKind::Sharp: return "Sharp V-groove";
    case VGrooveKind::Round: return "Round V-groove";
    case VGrooveKind::Left90: return QStringLiteral("Left 90 °V groove");
    case VGrooveKind::Right90: return QStringLiteral("Right 90 °V groove");
    case VGrooveKind::CutBottom: return "Cut bottom V-groove";
    case VGrooveKind::BottomReleaseHole: return "Bottom release hole";
    }
    return "Sharp V-groove";
}

enum class QatGlyph {
    NewDoc,
    OpenDoc,
    SaveDoc,
    Undo,
    Redo
};

QIcon makeQatIcon(QatGlyph g) {
    QPixmap px(16, 16);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);

    switch (g) {
    case QatGlyph::NewDoc:
        p.setPen(QPen(QColor("#94a3b8"), 1.0));
        p.setBrush(QColor("#f8fafc"));
        p.drawRect(QRectF(3, 1, 9, 13));
        p.drawLine(QPointF(9, 1), QPointF(12, 4));
        break;
    case QatGlyph::OpenDoc:
        p.setPen(QPen(QColor("#d97706"), 1.0));
        p.setBrush(QColor("#fbbf24"));
        p.drawRoundedRect(QRectF(1.5, 4.0, 13.0, 9.5), 1.5, 1.5);
        p.drawRect(QRectF(1.5, 2.5, 5.5, 2.5));
        break;
    case QatGlyph::SaveDoc:
        p.setPen(QPen(QColor("#e0e7ff"), 0.9));
        p.setBrush(QColor("#6366f1"));
        p.drawRoundedRect(QRectF(2, 2, 12, 12), 1.5, 1.5);
        p.setBrush(QColor("#f8fafc"));
        p.drawRect(QRectF(4.5, 2, 6.5, 4.2));
        p.drawRect(QRectF(4, 9, 8, 5));
        break;
    case QatGlyph::Undo: {
        p.setPen(QPen(QColor("#ffffff"), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath path;
        path.moveTo(13, 11);
        path.cubicTo(13, 6.2, 8, 5.2, 4, 8);
        p.drawPath(path);
        p.drawLine(QPointF(4, 8), QPointF(4.5, 4.5));
        p.drawLine(QPointF(4, 8), QPointF(7.5, 8.8));
        break;
    }
    case QatGlyph::Redo: {
        p.setPen(QPen(QColor("#ffffff"), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        QPainterPath path;
        path.moveTo(3, 11);
        path.cubicTo(3, 6.2, 8, 5.2, 12, 8);
        p.drawPath(path);
        p.drawLine(QPointF(12, 8), QPointF(11.5, 4.5));
        p.drawLine(QPointF(12, 8), QPointF(8.5, 8.8));
        break;
    }
    }
    return QIcon(px);
}

enum class RibbonGlyph {
    MainTube,
    Branch,
    VGroove,
    Cut,
    Confirm,
    View
};

QIcon makeRibbonIcon(RibbonGlyph glyph) {
    QPixmap px(26, 26);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);

    switch (glyph) {
    case RibbonGlyph::MainTube: {
        p.setPen(QPen(QColor("#334155"), 1.4));
        p.setBrush(QColor("#cbd5e1"));
        QPolygonF poly;
        poly << QPointF(5, 18) << QPointF(16, 6) << QPointF(21, 10) << QPointF(10, 22);
        p.drawPolygon(poly);
        p.setBrush(QColor("#94a3b8"));
        p.drawEllipse(QPointF(7.5, 20.0), 3.4, 2.2);
        break;
    }
    case RibbonGlyph::Branch: {
        p.setPen(QPen(QColor("#334155"), 1.4));
        p.setBrush(QColor("#cbd5e1"));
        QPolygonF p1, p2;
        p1 << QPointF(4, 17) << QPointF(16, 5) << QPointF(19, 8) << QPointF(7, 20);
        p2 << QPointF(9, 20) << QPointF(21, 8) << QPointF(24, 11) << QPointF(12, 23);
        p.drawPolygon(p1);
        p.drawPolygon(p2);
        break;
    }
    case RibbonGlyph::VGroove: {
        p.setPen(QPen(QColor("#475569"), 1.3));
        p.setBrush(QColor("#94a3b8"));
        p.drawRect(QRectF(3, 12, 20, 9));
        p.setBrush(QColor("#16d216"));
        p.setPen(QPen(QColor("#15803d"), 1.3));
        QPolygonF vPoly;
        vPoly << QPointF(3, 7) << QPointF(23, 7) << QPointF(13, 19);
        p.drawPolygon(vPoly);
        break;
    }
    case RibbonGlyph::Cut: {
        p.setPen(QPen(QColor("#15803d"), 1.1));
        p.setBrush(QColor("#16a34a"));
        QPolygonF pl;
        pl << QPointF(4, 9) << QPointF(22, 11) << QPointF(22, 19) << QPointF(4, 17);
        p.drawPolygon(pl);
        p.setPen(QPen(QColor("#334155"), 1.3));
        p.setBrush(QColor("#94a3b8"));
        QPolygonF tb;
        tb << QPointF(8, 21) << QPointF(14, 5) << QPointF(20, 7) << QPointF(14, 23);
        p.drawPolygon(tb);
        break;
    }
    case RibbonGlyph::Confirm: {
        p.setPen(QPen(QColor("#16a34a"), 2.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(QPointF(5, 14), QPointF(11, 20));
        p.drawLine(QPointF(11, 20), QPointF(21, 7));
        break;
    }
    case RibbonGlyph::View: {
        p.setPen(QPen(QColor("#0891b2"), 1.4));
        p.setBrush(QColor("#67e8f9"));
        QPolygonF cube;
        cube << QPointF(13, 3) << QPointF(22, 8) << QPointF(22, 17)
             << QPointF(13, 22) << QPointF(4, 17) << QPointF(4, 8);
        p.drawPolygon(cube);
        p.setPen(QPen(QColor("#ffffff"), 1.2));
        p.drawLine(QPointF(13, 3), QPointF(13, 12.5));
        p.drawLine(QPointF(13, 12.5), QPointF(22, 8));
        p.drawLine(QPointF(13, 12.5), QPointF(4, 8));
        break;
    }
    }
    return QIcon(px);
}

QIcon makeProfileMenuIcon(ProfileType type) {
    QPixmap px(18, 18);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(QColor("#16a34a"), 1.7));
    p.setBrush(Qt::NoBrush);

    switch (type) {
    case ProfileType::Round:
        p.drawEllipse(QPointF(9, 9), 6, 6);
        break;
    case ProfileType::Square:
        p.drawRect(QRectF(3, 3, 12, 12));
        break;
    case ProfileType::Rectangular:
        p.drawRoundedRect(QRectF(2, 4, 14, 10), 2, 2);
        break;
    case ProfileType::Stadium:
        p.drawRoundedRect(QRectF(2, 5, 14, 8), 4, 4);
        break;
    case ProfileType::Ellipse:
        p.drawEllipse(QPointF(9, 9), 7, 4.5);
        break;
    case ProfileType::Angle:
    case ProfileType::HotRolledAngle:
        p.drawLine(QPointF(4, 3), QPointF(4, 14));
        p.drawLine(QPointF(4, 14), QPointF(15, 14));
        break;
    case ProfileType::Channel:
    case ProfileType::HotRolledChannel:
        p.drawLine(QPointF(3, 14), QPointF(3, 4));
        p.drawLine(QPointF(3, 4), QPointF(15, 4));
        p.drawLine(QPointF(15, 4), QPointF(15, 14));
        break;
    case ProfileType::FlatSteel:
        p.drawRect(QRectF(2, 7, 14, 4));
        break;
    case ProfileType::HBeam:
        p.drawLine(QPointF(3, 4), QPointF(15, 4));
        p.drawLine(QPointF(9, 4), QPointF(9, 14));
        p.drawLine(QPointF(3, 14), QPointF(15, 14));
        break;
    case ProfileType::CSteel:
        p.drawLine(QPointF(6, 14), QPointF(3, 14));
        p.drawLine(QPointF(3, 14), QPointF(3, 4));
        p.drawLine(QPointF(3, 4), QPointF(15, 4));
        p.drawLine(QPointF(15, 4), QPointF(15, 14));
        p.drawLine(QPointF(15, 14), QPointF(12, 14));
        break;
    case ProfileType::TSteel:
        p.drawLine(QPointF(3, 4), QPointF(15, 4));
        p.drawLine(QPointF(9, 4), QPointF(9, 15));
        break;
    }
    return QIcon(px);
}

QIcon makeCubeMenuIcon(const QString &preset) {
    QPixmap px(18, 18);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);
    if (preset == "adapt") {
        p.setPen(QPen(QColor("#0284c7"), 1.5));
        p.drawLine(QPointF(3, 7), QPointF(3, 3));
        p.drawLine(QPointF(3, 3), QPointF(7, 3));
        p.drawLine(QPointF(15, 7), QPointF(15, 3));
        p.drawLine(QPointF(15, 3), QPointF(11, 3));
        p.drawLine(QPointF(3, 11), QPointF(3, 15));
        p.drawLine(QPointF(3, 15), QPointF(7, 15));
        p.drawLine(QPointF(15, 11), QPointF(15, 15));
        p.drawLine(QPointF(15, 15), QPointF(11, 15));
        return QIcon(px);
    }
    p.setPen(QPen(QColor("#475569"), 1.0));
    p.setBrush(preset == "front" || preset == "full" ? QColor("#16a34a") : QColor("#ffffff"));
    p.drawRect(QRectF(3, 5, 9, 9));
    QPolygonF top;
    top << QPointF(3, 5) << QPointF(6, 2) << QPointF(15, 2) << QPointF(12, 5);
    p.setBrush(preset == "top" ? QColor("#16a34a") : QColor("#e2e8f0"));
    p.drawPolygon(top);
    QPolygonF right;
    right << QPointF(12, 5) << QPointF(15, 2) << QPointF(15, 11) << QPointF(12, 14);
    p.setBrush(preset == "right" ? QColor("#16a34a") : QColor("#cbd5e1"));
    p.drawPolygon(right);
    return QIcon(px);
}

class DrawSchematicWidget : public QWidget {
public:
    enum class Mode {
        Idle,
        BaseSection,
        BranchHole,
        VGroove,
        PlaneCut,
        ArcEnd
    };

    explicit DrawSchematicWidget(QWidget *parent) : QWidget(parent) {}

    void setSchematic(Mode mode,
                      ProfileType baseType,
                      BranchShapeKind branchShape,
                      VGrooveKind vgKind,
                      bool vgArcRelease = false,
                      const std::vector<SmartNestedHoleItem> &nestedItems = {}) {
        mode_ = mode;
        baseType_ = baseType;
        branchShape_ = branchShape;
        vgKind_ = vgKind;
        vgArcRelease_ = vgArcRelease;
        nestedItems_ = nestedItems;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#eff1f4"));

        const QPen secPen(QColor("#525866"), 1.35);
        const QPen dimPen(QColor("#1e3a8a"), 1.0);
        const QColor txtColor("#111827");

        QFont f = font();
        f.setPixelSize(11);
        p.setFont(f);

        if (mode_ == Mode::Idle || mode_ == Mode::PlaneCut) {
            return;
        }

        const double scaleFactor = std::min(1.0, static_cast<double>(std::max(80, height())) / 172.0);
        p.translate((width() - 260.0 * scaleFactor) * 0.5, 0.0);
        p.scale(scaleFactor, scaleFactor);

        if (mode_ == Mode::BaseSection) {
            p.setPen(secPen);
            p.setBrush(Qt::NoBrush);
            if (baseType_ == ProfileType::Round) {
                p.drawEllipse(QPointF(130, 88), 44, 44);
                p.drawEllipse(QPointF(130, 88), 32, 32);
                p.setPen(dimPen);
                p.drawLine(QPointF(98, 56), QPointF(162, 120));
                p.drawLine(QPointF(162, 88), QPointF(176, 88));
                p.setPen(txtColor);
                p.drawText(QRectF(122, 76, 18, 16), Qt::AlignCenter, "D");
                p.drawText(QRectF(178, 80, 18, 16), Qt::AlignLeft, "d");
            } else if (baseType_ == ProfileType::CSteel) {
                QPainterPath path;
                path.moveTo(76, 134);
                path.lineTo(100, 134);
                path.lineTo(100, 123);
                path.lineTo(83, 123);
                path.quadTo(79, 123, 79, 119);
                path.lineTo(79, 59);
                path.quadTo(79, 55, 83, 55);
                path.lineTo(177, 55);
                path.quadTo(181, 55, 181, 59);
                path.lineTo(181, 119);
                path.quadTo(181, 123, 177, 123);
                path.lineTo(160, 123);
                path.lineTo(160, 134);
                path.lineTo(184, 134);
                path.quadTo(192, 134, 192, 126);
                path.lineTo(192, 52);
                path.quadTo(192, 44, 184, 44);
                path.lineTo(76, 44);
                path.quadTo(68, 44, 68, 52);
                path.lineTo(68, 126);
                path.quadTo(68, 134, 76, 134);
                path.closeSubpath();
                p.drawPath(path);
                p.setPen(dimPen);
                p.drawLine(QPointF(68, 28), QPointF(192, 28));
                p.drawLine(QPointF(48, 44), QPointF(48, 134));
                p.drawLine(QPointF(68, 148), QPointF(100, 148));
                p.setPen(txtColor);
                p.drawText(QRectF(120, 12, 20, 14), Qt::AlignCenter, "w");
                p.drawText(QRectF(30, 82, 16, 14), Qt::AlignCenter, "h");
                p.drawText(QRectF(76, 150, 16, 14), Qt::AlignCenter, "b");
                p.drawText(QRectF(122, 120, 16, 14), Qt::AlignCenter, "d");
                p.drawText(QRectF(165, 58, 14, 14), Qt::AlignCenter, "r");
            } else if (baseType_ == ProfileType::Angle || baseType_ == ProfileType::HotRolledAngle) {
                if (baseType_ == ProfileType::HotRolledAngle) {
                    QPainterPath path;
                    path.moveTo(76, 38);
                    path.lineTo(86, 38);
                    path.quadTo(92, 38, 92, 44);
                    path.lineTo(92, 108);
                    path.quadTo(92, 118, 102, 118);
                    path.lineTo(176, 118);
                    path.quadTo(182, 118, 182, 124);
                    path.lineTo(182, 134);
                    path.lineTo(76, 134);
                    path.closeSubpath();
                    p.drawPath(path);
                } else {
                    QPolygonF poly;
                    poly << QPointF(76, 38) << QPointF(92, 38) << QPointF(92, 118)
                         << QPointF(182, 118) << QPointF(182, 134) << QPointF(76, 134);
                    p.drawPolygon(poly);
                }
                p.setPen(dimPen);
                p.drawLine(QPointF(58, 38), QPointF(58, 134));
                p.drawLine(QPointF(76, 148), QPointF(182, 148));
                p.setPen(txtColor);
                p.drawText(QRectF(40, 80, 16, 14), Qt::AlignCenter, "h");
                p.drawText(QRectF(120, 150, 20, 14), Qt::AlignCenter, "w");
                p.drawText(QRectF(76, 20, 18, 14), Qt::AlignCenter, "d");
                if (baseType_ == ProfileType::HotRolledAngle) {
                    p.drawText(QRectF(98, 98, 22, 14), Qt::AlignLeft, "r1");
                    p.drawText(QRectF(176, 100, 22, 14), Qt::AlignLeft, "r2");
                }
            } else if (baseType_ == ProfileType::Channel) {
                QPolygonF poly;
                poly << QPointF(70, 44) << QPointF(190, 44) << QPointF(190, 132)
                     << QPointF(174, 132) << QPointF(174, 60) << QPointF(86, 60)
                     << QPointF(86, 132) << QPointF(70, 132);
                p.drawPolygon(poly);
                p.setPen(dimPen);
                p.drawLine(QPointF(70, 28), QPointF(190, 28));
                p.drawLine(QPointF(52, 44), QPointF(52, 132));
                p.setPen(txtColor);
                p.drawText(QRectF(120, 12, 20, 14), Qt::AlignCenter, "w");
                p.drawText(QRectF(34, 82, 16, 14), Qt::AlignCenter, "h");
                p.drawText(QRectF(72, 136, 18, 14), Qt::AlignCenter, "d");
            } else if (baseType_ == ProfileType::HotRolledChannel) {
                QPainterPath path;
                path.moveTo(70, 44);
                path.lineTo(190, 44);
                path.lineTo(190, 132);
                path.lineTo(179, 132);
                path.quadTo(176, 132, 175, 126);
                path.lineTo(171, 68);
                path.quadTo(170, 58, 160, 58);
                path.lineTo(100, 58);
                path.quadTo(90, 58, 89, 68);
                path.lineTo(85, 126);
                path.quadTo(84, 132, 81, 132);
                path.lineTo(70, 132);
                path.closeSubpath();
                p.drawPath(path);
                p.setPen(dimPen);
                p.drawLine(QPointF(70, 28), QPointF(190, 28));
                p.drawLine(QPointF(52, 44), QPointF(52, 132));
                p.setPen(txtColor);
                p.drawText(QRectF(120, 12, 20, 14), Qt::AlignCenter, "w");
                p.drawText(QRectF(34, 82, 16, 14), Qt::AlignCenter, "h");
                p.drawText(QRectF(122, 44, 24, 14), Qt::AlignCenter, "d1");
                p.drawText(QRectF(193, 92, 24, 14), Qt::AlignLeft, "d2");
                p.drawText(QRectF(151, 88, 20, 14), Qt::AlignLeft, "fs");
                p.drawText(QRectF(94, 62, 22, 14), Qt::AlignLeft, "r1");
                p.drawText(QRectF(88, 120, 22, 14), Qt::AlignLeft, "r2");
            } else if (baseType_ == ProfileType::HBeam || baseType_ == ProfileType::TSteel) {
                QPolygonF poly;
                if (baseType_ == ProfileType::HBeam) {
                    poly << QPointF(72, 40) << QPointF(188, 40) << QPointF(188, 54)
                         << QPointF(138, 54) << QPointF(138, 118) << QPointF(188, 118)
                         << QPointF(188, 132) << QPointF(72, 132) << QPointF(72, 118)
                         << QPointF(122, 118) << QPointF(122, 54) << QPointF(72, 54);
                } else {
                    poly << QPointF(72, 42) << QPointF(188, 42) << QPointF(188, 58)
                         << QPointF(138, 58) << QPointF(138, 134) << QPointF(122, 134)
                         << QPointF(122, 58) << QPointF(72, 58);
                }
                p.drawPolygon(poly);
                p.setPen(dimPen);
                p.drawLine(QPointF(72, 26), QPointF(188, 26));
                p.drawLine(QPointF(54, 40), QPointF(54, 132));
                p.setPen(txtColor);
                p.drawText(QRectF(120, 10, 20, 14), Qt::AlignCenter, "w");
                p.drawText(QRectF(36, 80, 16, 14), Qt::AlignCenter, "h");
                if (baseType_ == ProfileType::HBeam) {
                    p.drawText(QRectF(192, 40, 22, 14), Qt::AlignLeft, "d1");
                    p.drawText(QRectF(142, 82, 22, 14), Qt::AlignLeft, "d2");
                    p.drawText(QRectF(141, 56, 16, 14), Qt::AlignLeft, "r");
                } else {
                    p.drawText(QRectF(192, 42, 22, 14), Qt::AlignLeft, "d2");
                    p.drawText(QRectF(142, 92, 22, 14), Qt::AlignLeft, "d1");
                    p.drawText(QRectF(141, 60, 16, 14), Qt::AlignLeft, "r");
                }
            } else if (baseType_ == ProfileType::FlatSteel) {
                p.drawRect(QRectF(68, 74, 124, 24));
                p.setPen(dimPen);
                p.drawLine(QPointF(68, 58), QPointF(192, 58));
                p.setPen(txtColor);
                p.drawText(QRectF(120, 42, 20, 14), Qt::AlignCenter, "w");
                p.drawText(QRectF(196, 79, 20, 14), Qt::AlignLeft, "h");
            } else {
                const double cr = (baseType_ == ProfileType::Stadium) ? 38.0 : 12.0;
                const QRectF outer(72, 48, 116, 76);
                const QRectF inner(86, 62, 88, 48);
                if (baseType_ == ProfileType::Ellipse) {
                    p.drawEllipse(outer);
                    p.drawEllipse(inner);
                } else {
                    p.drawRoundedRect(outer, cr, cr);
                    p.drawRoundedRect(inner, std::max(3.0, cr - 14.0), std::max(3.0, cr - 14.0));
                }
                p.setPen(dimPen);
                p.drawLine(QPointF(72, 32), QPointF(188, 32));
                p.drawLine(QPointF(54, 48), QPointF(54, 124));
                p.setPen(txtColor);
                p.drawText(QRectF(120, 16, 20, 14), Qt::AlignCenter, "w");
                p.drawText(QRectF(36, 80, 16, 14), Qt::AlignCenter, "h");
                p.drawText(QRectF(192, 80, 18, 14), Qt::AlignLeft, "d");
                if (baseType_ == ProfileType::Rectangular || baseType_ == ProfileType::Square) {
                    p.drawText(QRectF(158, 98, 16, 14), Qt::AlignCenter, "r");
                }
            }
            return;
        }

        if (mode_ == Mode::BranchHole) {
            p.setPen(secPen);
            p.setBrush(Qt::NoBrush);
            if (branchShape_ == BranchShapeKind::Circle) {
                p.drawEllipse(QPointF(130, 88), 44, 44);
                p.setPen(dimPen);
                p.drawLine(QPointF(99, 57), QPointF(161, 119));
                p.setPen(txtColor);
                p.drawText(QRectF(122, 78, 18, 16), Qt::AlignCenter, "D");
            } else if (branchShape_ == BranchShapeKind::RegularPolygon) {
                QPolygonF hex;
                for (int i = 0; i < 6; ++i) {
                    const double a = (2.0 * M_PI * i) / 6.0;
                    hex << QPointF(130.0 + 44.0 * std::cos(a), 88.0 + 44.0 * std::sin(a));
                }
                p.drawPolygon(hex);
                p.setPen(QPen(QColor("#94a3b8"), 1.0, Qt::DashLine));
                p.drawEllipse(QPointF(130, 88), 44, 44);
                p.setPen(dimPen);
                p.drawLine(QPointF(86, 88), QPointF(174, 88));
                p.setPen(txtColor);
                p.drawText(QRectF(112, 74, 36, 16), Qt::AlignCenter, "D (N)");
            } else if (branchShape_ == BranchShapeKind::NestedHole) {
                if (nestedItems_.empty()) {
                    p.drawRoundedRect(QRectF(74, 48, 112, 78), 10, 10);
                    p.setPen(QPen(QColor("#0891b2"), 1.4));
                    p.drawEllipse(QPointF(110, 87), 16, 16);
                    p.drawRect(QRectF(138, 73, 28, 28));
                } else {
                    double maxExt = 10.0;
                    for (const auto &it : nestedItems_) {
                        const double rx = (it.kind == NestedHoleShapeKind::Circular) ? it.diameterMm * 0.5 : it.widthMm * 0.5;
                        const double ry = (it.kind == NestedHoleShapeKind::Circular) ? it.diameterMm * 0.5 : it.heightMm * 0.5;
                        maxExt = std::max({maxExt, std::abs(it.centerXMm) + rx, std::abs(it.centerYMm) + ry});
                    }
                    const double px = 56.0 / std::max(1.0, maxExt);
                    const QPointF ctr(130.0, 88.0);
                    for (const auto &it : nestedItems_) {
                        p.save();
                        p.translate(ctr.x() + it.centerXMm * px, ctr.y() - it.centerYMm * px);
                        p.rotate(-it.rotationDeg);
                        p.setPen(QPen(it.isMark ? QColor("#ca8a04") : QColor("#0284c7"),
                                      1.5,
                                      it.isMark ? Qt::DashLine : Qt::SolidLine));
                        if (it.kind == NestedHoleShapeKind::Circular) {
                            const double r = std::max(1.5, it.diameterMm * 0.5 * px);
                            p.drawEllipse(QPointF(0, 0), r, r);
                        } else if (it.kind == NestedHoleShapeKind::Elliptical) {
                            p.drawEllipse(QPointF(0, 0),
                                          std::max(1.5, it.widthMm * 0.5 * px),
                                          std::max(1.5, it.heightMm * 0.5 * px));
                        } else {
                            const double w = std::max(3.0, it.widthMm * px);
                            const double h = std::max(3.0, it.heightMm * px);
                            const double cr = (it.kind == NestedHoleShapeKind::Stadium)
                                                  ? h * 0.5
                                                  : std::clamp(it.cornerRadiusMm * px, 0.0, 0.5 * std::min(w, h));
                            p.drawRoundedRect(QRectF(-w * 0.5, -h * 0.5, w, h), cr, cr);
                        }
                        p.restore();
                    }
                }
            } else {
                const double cr = (branchShape_ == BranchShapeKind::Waist) ? 38.0 : 12.0;
                const QRectF r(74, 48, 112, 76);
                if (branchShape_ == BranchShapeKind::Ellipse) p.drawEllipse(r);
                else p.drawRoundedRect(r, cr, cr);
                p.setPen(dimPen);
                p.drawLine(QPointF(74, 34), QPointF(186, 34));
                p.drawLine(QPointF(56, 48), QPointF(56, 124));
                p.setPen(txtColor);
                p.drawText(QRectF(120, 18, 20, 14), Qt::AlignCenter, "w");
                p.drawText(QRectF(38, 80, 16, 14), Qt::AlignCenter, "h");
                if (branchShape_ == BranchShapeKind::Rectangle) {
                    p.drawText(QRectF(160, 102, 16, 14), Qt::AlignCenter, "r");
                }
            }
            return;
        }

        if (mode_ == Mode::VGroove) {
            if (vgKind_ == VGrooveKind::CutBottom) {
                p.setPen(secPen);
                p.setBrush(Qt::NoBrush);
                p.drawRect(QRectF(64, 20, 132, 48));
                p.setPen(QPen(QColor("#94a3b8"), 1.0, Qt::DashLine));
                p.drawLine(QPointF(64, 26), QPointF(196, 26));
                p.drawLine(QPointF(64, 62), QPointF(196, 62));
                p.drawLine(QPointF(130, 10), QPointF(130, 76));
                p.setPen(QPen(QColor("#334155"), 1.4));
                QPolygonF poly;
                poly << QPointF(82, 14) << QPointF(178, 14) << QPointF(130, 60);
                p.drawPolygon(poly);
                p.setPen(secPen);
                p.drawRect(QRectF(64, 98, 132, 46));
                p.drawRect(QRectF(122, 114, 16, 14));
                p.drawRect(QRectF(120, 98, 20, 8));
                p.drawRect(QRectF(120, 136, 20, 8));
                p.setPen(txtColor);
                p.drawText(QRectF(108, 24, 44, 14), Qt::AlignCenter, "A   B");
                p.drawText(QRectF(40, 56, 16, 14), Qt::AlignCenter, "Z");
                p.drawText(QRectF(86, 70, 20, 14), Qt::AlignCenter, "Y");
                p.drawText(QRectF(140, 114, 18, 14), Qt::AlignLeft, "Y");
                p.drawText(QRectF(122, 126, 16, 12), Qt::AlignCenter, "X");
                p.drawText(QRectF(144, 96, 20, 12), Qt::AlignLeft, "D");
                p.drawText(QRectF(120, 146, 20, 14), Qt::AlignCenter, "W");
                return;
            }
            p.setPen(secPen);
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(64, 48, 132, 64));
            p.setPen(QPen(QColor("#94a3b8"), 1.0, Qt::DashLine));
            p.drawLine(QPointF(64, 55), QPointF(196, 55));
            p.drawLine(QPointF(64, 105), QPointF(196, 105));

            p.setPen(QPen(QColor("#334155"), 1.4));
            if (vgKind_ == VGrooveKind::Left90) {
                p.drawLine(QPointF(104, 26), QPointF(104, 140));
                QPainterPath path;
                path.moveTo(104, 36);
                path.lineTo(128, 36);
                path.lineTo(128, 48);
                path.quadTo(128, 98, 174, 102);
                path.lineTo(104, 102);
                path.closeSubpath();
                p.drawPath(path);
                p.setPen(dimPen);
                p.drawLine(QPointF(64, 132), QPointF(104, 132));
                p.drawLine(QPointF(50, 102), QPointF(50, 112));
                p.setPen(txtColor);
                p.drawText(QRectF(34, 98, 14, 14), Qt::AlignCenter, "Z");
                p.drawText(QRectF(76, 136, 20, 14), Qt::AlignCenter, "Y");
                return;
            }
            if (vgKind_ == VGrooveKind::Right90) {
                p.drawLine(QPointF(156, 26), QPointF(156, 140));
                QPainterPath path;
                path.moveTo(156, 36);
                path.lineTo(132, 36);
                path.lineTo(132, 48);
                path.quadTo(132, 98, 86, 102);
                path.lineTo(156, 102);
                path.closeSubpath();
                p.drawPath(path);
                p.setPen(dimPen);
                p.drawLine(QPointF(64, 132), QPointF(156, 132));
                p.drawLine(QPointF(50, 102), QPointF(50, 112));
                p.setPen(txtColor);
                p.drawText(QRectF(34, 98, 14, 14), Qt::AlignCenter, "Z");
                p.drawText(QRectF(102, 136, 20, 14), Qt::AlignCenter, "Y");
                return;
            }
            if (vgKind_ == VGrooveKind::BottomReleaseHole) {
                p.drawLine(QPointF(130, 26), QPointF(130, 140));
                QPainterPath path;
                path.moveTo(82, 36);
                path.lineTo(178, 36);
                if (vgArcRelease_) {
                    path.lineTo(138, 84);
                    path.arcTo(QRectF(120, 82, 20, 20), 30, -240);
                    path.closeSubpath();
                    p.drawPath(path);
                    p.setPen(txtColor);
                    p.drawText(QRectF(108, 48, 44, 14), Qt::AlignCenter, "A   B");
                    p.drawText(QRectF(144, 86, 18, 14), Qt::AlignLeft, "H");
                } else {
                    path.lineTo(142, 82);
                    path.lineTo(142, 102);
                    path.lineTo(118, 102);
                    path.lineTo(118, 82);
                    path.closeSubpath();
                    p.drawPath(path);
                    p.setPen(txtColor);
                    p.drawText(QRectF(108, 48, 44, 14), Qt::AlignCenter, "A   B");
                    p.drawText(QRectF(122, 104, 16, 12), Qt::AlignCenter, "W");
                    p.drawText(QRectF(145, 86, 16, 14), Qt::AlignLeft, "H");
                    p.drawText(QRectF(104, 92, 14, 14), Qt::AlignRight, "r");
                }
                p.setPen(dimPen);
                p.drawLine(QPointF(64, 134), QPointF(130, 134));
                p.drawLine(QPointF(50, 102), QPointF(50, 112));
                p.setPen(txtColor);
                p.drawText(QRectF(34, 98, 14, 14), Qt::AlignCenter, "Z");
                p.drawText(QRectF(90, 138, 20, 14), Qt::AlignCenter, "Y");
                return;
            }

            p.drawLine(QPointF(130, 26), QPointF(130, 142));
            if (vgKind_ == VGrooveKind::Round) {
                QPainterPath path;
                path.moveTo(80, 36);
                path.lineTo(180, 36);
                path.lineTo(138, 88);
                path.quadTo(142, 98, 146, 102);
                path.lineTo(114, 102);
                path.quadTo(118, 98, 122, 88);
                path.closeSubpath();
                p.drawPath(path);
                p.setPen(txtColor);
                p.drawText(QRectF(150, 88, 18, 14), Qt::AlignLeft, "R");
            } else {
                QPolygonF poly;
                poly << QPointF(78, 36) << QPointF(182, 36) << QPointF(130, 98);
                p.drawPolygon(poly);
            }
            p.setPen(dimPen);
            p.drawLine(QPointF(64, 134), QPointF(130, 134));
            p.drawLine(QPointF(50, 98), QPointF(50, 112));
            p.setPen(txtColor);
            p.drawText(QRectF(120, 54, 20, 14), Qt::AlignCenter, "A");
            p.drawText(QRectF(34, 98, 14, 14), Qt::AlignCenter, "Z");
            p.drawText(QRectF(90, 138, 20, 14), Qt::AlignCenter, "Y");
            return;
        }

        if (mode_ == Mode::ArcEnd) {
            p.setPen(secPen);
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(78, 48, 118, 72));
            QPainterPath crown;
            crown.moveTo(62, 38);
            crown.lineTo(112, 38);
            crown.lineTo(112, 58);
            crown.arcTo(QRectF(90, 58, 44, 44), 90, 180);
            crown.lineTo(112, 130);
            crown.lineTo(62, 130);
            crown.closeSubpath();
            p.drawPath(crown);
            p.setPen(QPen(QColor("#94a3b8"), 1.0, Qt::DashLine));
            p.drawLine(QPointF(54, 84), QPointF(204, 84));
            p.setPen(dimPen);
            p.drawLine(QPointF(78, 144), QPointF(112, 144));
            p.setPen(txtColor);
            p.drawText(QRectF(92, 76, 16, 14), Qt::AlignCenter, "r");
            p.drawText(QRectF(124, 68, 16, 14), Qt::AlignCenter, "x");
            p.drawText(QRectF(86, 148, 18, 14), Qt::AlignCenter, "L");
            return;
        }
    }

private:
    Mode mode_ = Mode::Idle;
    ProfileType baseType_ = ProfileType::Rectangular;
    BranchShapeKind branchShape_ = BranchShapeKind::Circle;
    VGrooveKind vgKind_ = VGrooveKind::Sharp;
    bool vgArcRelease_ = false;
    std::vector<SmartNestedHoleItem> nestedItems_;
};

class PropertyGridRow : public QFrame {
public:
    PropertyGridRow(const QString &labelText,
                    QWidget *editorWidget,
                    QLabel **outLabel,
                    QWidget *parent,
                    int labelWidth = 104)
        : QFrame(parent) {
        setFixedSize(236, 24);
        setStyleSheet("PropertyGridRow { background: #ffffff; border-bottom: 1px solid #e2e6ec; }");
        auto *lay = new QHBoxLayout(this);
        lay->setContentsMargins(6, 1, 4, 1);
        lay->setSpacing(4);

        auto *lbl = new QLabel(labelText, this);
        lbl->setFixedWidth(labelWidth);
        lbl->setStyleSheet("QLabel { color: #1e293b; font-size: 11px; border: none; background: transparent; }");
        lay->addWidget(lbl);

        auto *sep = new QFrame(this);
        sep->setFixedWidth(1);
        sep->setStyleSheet("background: #e2e6ec; border: none;");
        lay->addWidget(sep);

        editorWidget->setParent(this);
        if (qobject_cast<QCheckBox *>(editorWidget)) {
            auto *wrap = new QWidget(this);
            auto *cl = new QHBoxLayout(wrap);
            cl->setContentsMargins(0, 0, 0, 0);
            cl->addStretch(1);
            cl->addWidget(editorWidget);
            cl->addStretch(1);
            lay->addWidget(wrap, 1);
        } else {
            editorWidget->setFixedHeight(20);
            lay->addWidget(editorWidget, 1);
        }

        if (outLabel) *outLabel = lbl;
    }
};

QWidget *makeCategoryHeader(const QString &title, QWidget *parent) {
    auto *hdr = new QFrame(parent);
    hdr->setFixedSize(236, 21);
    hdr->setStyleSheet("QFrame { background: #eef1f5; border-bottom: 1px solid #dce1e7; }");
    auto *lay = new QHBoxLayout(hdr);
    lay->setContentsMargins(6, 0, 6, 0);
    auto *lbl = new QLabel(title, hdr);
    lbl->setStyleSheet("QLabel { color: #0f172a; font-weight: bold; font-size: 11px; border: none; background: transparent; }");
    auto *chev = new QLabel(QStringLiteral("∧"), hdr);
    chev->setStyleSheet("QLabel { color: #475569; font-size: 10px; border: none; background: transparent; }");
    lay->addWidget(lbl);
    lay->addStretch(1);
    lay->addWidget(chev);
    return hdr;
}

} // namespace

DrawPartDialog::DrawPartDialog(DocumentController &controller, QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint),
      controller_(controller),
      isReEditMode_(false),
      hasCommittedBase_(false) {
    committedSpec_.authoredInSmartDraw = true;
    initUi();
    rebuildResourceTree();
    updateRibbonState();
    refreshDiagram();
    refreshLivePreview();
}

DrawPartDialog::DrawPartDialog(DocumentController &controller,
                               const std::string &editPartId,
                               const PartDrawSpec &existingSpec,
                               QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint),
      controller_(controller),
      editPartId_(editPartId),
      isReEditMode_(true),
      hasCommittedBase_(true),
      committedSpec_(existingSpec) {
    committedSpec_.authoredInSmartDraw = true;
    for (std::size_t i = 0; i < committedSpec_.smartFeatures.size(); ++i) {
        auto &f = committedSpec_.smartFeatures[i];
        if (f.id.empty()) {
            f.id = "feat-" + std::to_string(i + 1);
        }
        if (f.name.empty()) {
            f.name = defaultSmartFeatureName(f.data);
        }
        if (f.id.rfind("feat-", 0) == 0) {
            bool ok = false;
            const int seq = QString::fromStdString(f.id.substr(5)).toInt(&ok);
            if (ok && seq >= nextFeatureSeq_) nextFeatureSeq_ = seq + 1;
        }
    }
    nextFeatureSeq_ = std::max(nextFeatureSeq_, static_cast<int>(committedSpec_.smartFeatures.size()) + 1);
    activeBaseType_ = committedSpec_.profile.type;

    initUi();
    rebuildResourceTree();
    updateRibbonState();
    refreshDiagram();
    refreshLivePreview();
}

DrawPartDialog::~DrawPartDialog() {
    delete previewViewer_;
    previewViewer_ = nullptr;
}

void DrawPartDialog::showEvent(QShowEvent *event) {
    QDialog::showEvent(event);
    if (!parentWidget()) {
        return;
    }
    QScreen *scr = (windowHandle() && windowHandle()->screen())
                       ? windowHandle()->screen()
                       : QGuiApplication::primaryScreen();
    if (!scr) {
        return;
    }
    const QRect avail = scr->availableGeometry();
    const int w = std::min(1366, avail.width());
    const int h = std::min(768, avail.height());
    if (w >= 1024 && h >= 680) {
        setFixedSize(w, h);
        move(avail.left() + (avail.width() - w) / 2, avail.top());
        const int diagH = std::max(140, h - 562);
        if (diagramCard_) {
            diagramCard_->setGeometry(2, 558, 262, diagH);
        }
        if (diagramPreview_) {
            diagramPreview_->setGeometry(1, 24, 260, diagH - 25);
        }
        if (previewViewer_) {
            previewViewer_->setGeometry(266, 114, w - 268, h - 118);
        }
    }
}

void DrawPartDialog::initUi() {
    setObjectName("drawPartDialog");
    setWindowTitle("Draw part");
    setFixedSize(1366, 768);
    setStyleSheet(
        "QDialog#drawPartDialog { background: #e9ecf1; border: 1px solid #6b7f96; }"
        "QLabel { color: #1e293b; background: transparent; }"
        "QLineEdit, QSpinBox, QComboBox { background: #ffffff; border: 1px solid #cbd5e1; padding: 0px 3px; color: #0f172a; font-size: 11px; }"
        "QLineEdit:read-only { background: #f1f5f9; color: #475569; }"
        "QCheckBox { color: #1e293b; background: transparent; }"
        "QPushButton { background: #ffffff; border: 1px solid #1d4ed8; padding: 2px 8px; color: #0f172a; font-size: 12px; }"
        "QPushButton:hover:enabled { background: #eff6ff; }"
        "QPushButton:disabled { color: #94a3b8; border-color: #cbd5e1; background: #f8fafc; }"
        "QToolButton { background: transparent; border: 1px solid transparent; border-radius: 2px; color: #1e293b; font-size: 11px; padding: 1px 1px 4px 1px; }"
        "QToolButton:hover:enabled { background: #dce8f8; border-color: #93b4dc; }"
        "QToolButton:disabled { color: #94a3b8; }"
        "QToolButton::menu-indicator { subcontrol-origin: border; subcontrol-position: bottom center; width: 7px; height: 5px; bottom: 1px; }"
        "QTreeWidget { background: #ffffff; border: none; color: #0f172a; font-size: 12px; }"
        "QTreeWidget::item { height: 22px; }"
        "QTreeWidget::item:selected { background: #bfe3f7; color: #0f172a; }");

    // Top Navy Title Bar + 5-button QAT (0..28)
    auto *titleBar = new QFrame(this);
    titleBar->setObjectName("drawTitleBar");
    titleBar->setGeometry(0, 0, 1366, 28);
    titleBar->setStyleSheet("QFrame#drawTitleBar { background: #40628c; }");

    const auto makeQatBtn = [&](const char *objName, const QString &tip, QatGlyph g, int x) {
        auto *b = new QToolButton(titleBar);
        b->setObjectName(objName);
        b->setToolTip(tip);
        b->setIcon(makeQatIcon(g));
        b->setIconSize(QSize(16, 16));
        b->setGeometry(x, 2, 24, 24);
        b->setStyleSheet(
            "QToolButton { background: transparent; border: none; }"
            "QToolButton:hover:enabled { background: rgba(255,255,255,0.18); }"
            "QToolButton:disabled { opacity: 0.4; }");
        return b;
    };

    qatNewBtn_ = makeQatBtn("drawQatNewBtn", "New", QatGlyph::NewDoc, 6);
    qatOpenBtn_ = makeQatBtn("drawQatOpenBtn", "Open (.modelpart / .eedf)", QatGlyph::OpenDoc, 32);
    qatSaveBtn_ = makeQatBtn("drawQatSaveBtn", "Save (.modelpart / .eedf)", QatGlyph::SaveDoc, 58);
    undoBtn_ = makeQatBtn("drawUndoBtn", "Undo", QatGlyph::Undo, 84);
    redoBtn_ = makeQatBtn("drawRedoBtn", "Redo", QatGlyph::Redo, 110);

    connect(qatNewBtn_, &QToolButton::clicked, this, &DrawPartDialog::onQatNewClicked);
    connect(qatOpenBtn_, &QToolButton::clicked, this, &DrawPartDialog::onQatOpenClicked);
    connect(qatSaveBtn_, &QToolButton::clicked, this, &DrawPartDialog::onQatSaveClicked);
    connect(undoBtn_, &QToolButton::clicked, this, &DrawPartDialog::editorUndo);
    connect(redoBtn_, &QToolButton::clicked, this, &DrawPartDialog::editorRedo);

    auto *titleLabel = new QLabel("Draw part", titleBar);
    titleLabel->setObjectName("drawTitleLabel");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setGeometry(483, 2, 400, 24);
    titleLabel->setStyleSheet("QLabel { color: #ffffff; font-size: 12px; background: transparent; }");

    auto *minBtn = new QPushButton(QStringLiteral("—"), titleBar);
    minBtn->setObjectName("drawMinBtn");
    minBtn->setAutoDefault(false);
    minBtn->setDefault(false);
    minBtn->setGeometry(1264, 1, 32, 26);
    minBtn->setStyleSheet("QPushButton { background: transparent; border: none; color: #ffffff; } QPushButton:hover { background: rgba(255,255,255,0.15); }");
    connect(minBtn, &QPushButton::clicked, this, &QWidget::showMinimized);

    auto *maxBtn = new QPushButton(QStringLiteral("□"), titleBar);
    maxBtn->setObjectName("drawMaxBtn");
    maxBtn->setAutoDefault(false);
    maxBtn->setDefault(false);
    maxBtn->setGeometry(1297, 1, 32, 26);
    maxBtn->setStyleSheet("QPushButton { background: transparent; border: none; color: #ffffff; } QPushButton:hover { background: rgba(255,255,255,0.15); }");

    auto *closeBtn = new QPushButton(QStringLiteral("×"), titleBar);
    closeBtn->setObjectName("drawCloseBtn");
    closeBtn->setAutoDefault(false);
    closeBtn->setDefault(false);
    closeBtn->setGeometry(1330, 1, 35, 26);
    closeBtn->setStyleSheet(
        "QPushButton { background: transparent; border: none; color: #ffffff; font-size: 15px; }"
        "QPushButton:hover { background: #dc2626; color: #ffffff; }");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    // Top Ribbon Bar (28..112, height 84, 3 groups: Design, Generate part, Display)
    auto *ribbonBar = new QFrame(this);
    ribbonBar->setObjectName("drawRibbonBar");
    ribbonBar->setGeometry(0, 28, 1366, 84);
    ribbonBar->setStyleSheet("QFrame#drawRibbonBar { background: #eaedf1; border-bottom: 1px solid #c5ccd6; }");

    const auto makeRibbonTool = [&](const char *objName,
                                    const QString &text,
                                    RibbonGlyph glyph,
                                    const QRect &geom) {
        auto *btn = new QToolButton(ribbonBar);
        btn->setObjectName(objName);
        btn->setText(text);
        btn->setIcon(makeRibbonIcon(glyph));
        btn->setIconSize(QSize(21, 21));
        btn->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        btn->setGeometry(QRect(geom.x(), 1, geom.width(), 65));
        return btn;
    };

    const auto addGroupCaption = [&](int x, int w, const QString &text) {
        auto *lbl = new QLabel(text, ribbonBar);
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setGeometry(x, 66, w, 16);
        lbl->setStyleSheet("QLabel { color: #475569; font-size: 11px; background: transparent; }");
        auto *sep = new QFrame(ribbonBar);
        sep->setGeometry(x + w, 4, 1, 76);
        sep->setStyleSheet("background: #cbd5e1;");
    };

    // Group 1: Design (Main tube, Branch, Sharp V-groove, Cut)
    mainTubeBtn_ = makeRibbonTool("drawMainTubeBtn", "Main tube", RibbonGlyph::MainTube, QRect(6, 3, 66, 61));
    mainTubeBtn_->setPopupMode(QToolButton::InstantPopup);
    mainTubeMenu_ = new QMenu(mainTubeBtn_);
    mainTubeMenu_->setObjectName("drawMainTubeMenu");
    const std::pair<const char *, ProfileType> baseChoices[] = {
        {"Circle", ProfileType::Round},
        {"Rectangle", ProfileType::Rectangular},
        {"Waist shape", ProfileType::Stadium},
        {"Ellipse", ProfileType::Ellipse},
        {"Angle steel", ProfileType::Angle},
        {"U steel", ProfileType::Channel},
        {"Hot-rolled angle steel", ProfileType::HotRolledAngle},
        {"Hot-rolled U steel", ProfileType::HotRolledChannel},
        {"Flat steel", ProfileType::FlatSteel},
        {"H steel", ProfileType::HBeam},
        {"C steel", ProfileType::CSteel},
        {"T steel", ProfileType::TSteel},
    };
    for (const auto &[label, pType] : baseChoices) {
        QAction *act = mainTubeMenu_->addAction(makeProfileMenuIcon(pType), QString::fromUtf8(label));
        const ProfileType targetType = pType;
        connect(act, &QAction::triggered, this, [this, targetType] { beginMainTube(targetType); });
    }
    mainTubeBtn_->setMenu(mainTubeMenu_);

    branchBtn_ = makeRibbonTool("drawBranchBtn", "Branch", RibbonGlyph::Branch, QRect(74, 3, 60, 61));
    branchBtn_->setPopupMode(QToolButton::InstantPopup);
    branchMenu_ = new QMenu(branchBtn_);
    branchMenu_->setObjectName("drawBranchMenu");
    const std::pair<const char *, BranchShapeKind> branchChoices[] = {
        {"Circle", BranchShapeKind::Circle},
        {"Rectangle", BranchShapeKind::Rectangle},
        {"Waist shape", BranchShapeKind::Waist},
        {"Ellipse", BranchShapeKind::Ellipse},
    };
    for (const auto &[label, bShape] : branchChoices) {
        QAction *act = branchMenu_->addAction(makeProfileMenuIcon(ProfileType::Round), QString::fromUtf8(label));
        const BranchShapeKind targetShape = bShape;
        connect(act, &QAction::triggered, this, [this, targetShape] { beginBranchHole(targetShape); });
    }
    QAction *nestedAct = branchMenu_->addAction(makeProfileMenuIcon(ProfileType::Square), "Nested hole");
    nestedAct->setObjectName("branchNestedHoleAction");
    connect(nestedAct, &QAction::triggered, this, &DrawPartDialog::beginNestedHoles);
    branchBtn_->setMenu(branchMenu_);

    vGrooveBtn_ = makeRibbonTool("drawVGrooveBtn", "Sharp\nV-groove", RibbonGlyph::VGroove, QRect(136, 3, 82, 61));
    vGrooveBtn_->setPopupMode(QToolButton::InstantPopup);
    vGrooveMenu_ = new QMenu(vGrooveBtn_);
    vGrooveMenu_->setObjectName("drawVGrooveMenu");
    const std::pair<const char *, VGrooveKind> vgChoices[] = {
        {"Sharp V-groove", VGrooveKind::Sharp},
        {"Round V-groove", VGrooveKind::Round},
        {"Left 90 °V groove", VGrooveKind::Left90},
        {"Right 90 °V groove", VGrooveKind::Right90},
        {"Cut bottom V-groove", VGrooveKind::CutBottom},
        {"Bottom release hole", VGrooveKind::BottomReleaseHole},
    };
    for (const auto &[label, vgKind] : vgChoices) {
        QAction *act = vGrooveMenu_->addAction(makeRibbonIcon(RibbonGlyph::VGroove), QString::fromUtf8(label));
        const VGrooveKind targetKind = vgKind;
        connect(act, &QAction::triggered, this, [this, targetKind] { beginVGroove(targetKind); });
    }
    vGrooveBtn_->setMenu(vGrooveMenu_);

    cutBtn_ = makeRibbonTool("drawCutBtn", "Cut", RibbonGlyph::Cut, QRect(220, 3, 56, 61));
    cutBtn_->setPopupMode(QToolButton::InstantPopup);
    cutMenu_ = new QMenu(cutBtn_);
    cutMenu_->setObjectName("drawCutMenu");
    connect(cutMenu_->addAction(makeProfileMenuIcon(ProfileType::Round), "Arc tube top"),
            &QAction::triggered, this, &DrawPartDialog::beginArcEnd);
    connect(cutMenu_->addAction(makeRibbonIcon(RibbonGlyph::Cut), "Cut"),
            &QAction::triggered, this, &DrawPartDialog::beginPlaneCut);
    cutBtn_->setMenu(cutMenu_);
    addGroupCaption(2, 278, "Design");

    // Group 2: Generate part (Confirm)
    confirmBtn_ = makeRibbonTool("drawConfirmBtn", "Confirm", RibbonGlyph::Confirm, QRect(296, 3, 64, 61));
    connect(confirmBtn_, &QToolButton::clicked, this, &DrawPartDialog::onConfirmClicked);
    addGroupCaption(281, 94, "Generate part");

    // Group 3: Display (View 8-preset menu)
    viewBtn_ = makeRibbonTool("drawViewBtn", "View", RibbonGlyph::View, QRect(384, 3, 58, 61));
    viewBtn_->setPopupMode(QToolButton::InstantPopup);
    viewMenu_ = new QMenu(viewBtn_);
    viewMenu_->setObjectName("drawViewMenu");
    const std::pair<const char *, const char *> viewChoices[] = {
        {"Front view", "front"},
        {"Rear view", "rear"},
        {"Bottom view", "bottom"},
        {"Top view", "top"},
        {"Left view", "left"},
        {"Right view", "right"},
        {"Full view", "full"},
        {"Adapt to the window", "adapt"},
    };
    for (const auto &[label, preset] : viewChoices) {
        const QString presetStr = QString::fromUtf8(preset);
        QAction *act = viewMenu_->addAction(makeCubeMenuIcon(presetStr), QString::fromUtf8(label));
        connect(act, &QAction::triggered, this, [this, presetStr] {
            if (previewViewer_) previewViewer_->setViewPreset(presetStr);
        });
    }
    viewBtn_->setMenu(viewMenu_);
    addGroupCaption(376, 74, "Display");

    // Left Dock 1: Resource Tree Card (x=2, y=114, w=262, h=188)
    auto *treeCard = new QFrame(this);
    treeCard->setObjectName("drawTreeCard");
    treeCard->setGeometry(2, 114, 262, 188);
    treeCard->setStyleSheet("QFrame#drawTreeCard { background: #ffffff; border: 1px solid #b8c2ce; }");

    auto *treeHeader = new QLabel("  Resource tree", treeCard);
    treeHeader->setGeometry(1, 1, 260, 23);
    treeHeader->setStyleSheet("QLabel { background: #dcdfe4; color: #111827; font-weight: bold; font-size: 12px; }");

    resourceTree_ = new QTreeWidget(treeCard);
    resourceTree_->setObjectName("drawResourceTree");
    resourceTree_->setGeometry(1, 24, 260, 163);
    resourceTree_->setHeaderHidden(true);
    resourceTree_->setIndentation(14);
    resourceTree_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(resourceTree_, &QTreeWidget::itemClicked, this, &DrawPartDialog::onTreeItemClicked);
    connect(resourceTree_, &QTreeWidget::customContextMenuRequested, this, &DrawPartDialog::onTreeContextMenu);

    treeContextMenu_ = new QMenu(this);
    treeContextMenu_->setObjectName("drawTreeContextMenu");
    treeCopyAction_ = treeContextMenu_->addAction("Copy feature");
    treeCopyAction_->setObjectName("treeCopyFeature");
    treeDeleteAction_ = treeContextMenu_->addAction("Delete feature");
    treeDeleteAction_->setObjectName("treeDeleteFeature");
    treeToggleHideAction_ = treeContextMenu_->addAction("Hidden feature");
    treeToggleHideAction_->setObjectName("treeToggleHideFeature");

    connect(treeCopyAction_, &QAction::triggered, this, [this] {
        const int idx = resolveTargetFeatureIndex();
        if (idx >= 0) copyFeatureAt(idx);
    });
    connect(treeDeleteAction_, &QAction::triggered, this, [this] {
        const int idx = resolveTargetFeatureIndex();
        if (idx >= 0) deleteFeatureAt(idx);
    });
    connect(treeToggleHideAction_, &QAction::triggered, this, [this] {
        const int idx = resolveTargetFeatureIndex();
        if (idx >= 0) toggleHideFeatureAt(idx);
    });

    // Left Dock 2: Para Panel Card (x=2, y=306, w=262, h=248)
    paraPanel_ = new QFrame(this);
    paraPanel_->setObjectName("drawParaPanel");
    paraPanel_->setGeometry(2, 306, 262, 248);
    paraPanel_->setStyleSheet("QFrame#drawParaPanel { background: #f2f4f7; border: 1px solid #b8c2ce; }");

    paraTitle_ = new QLabel("  Para", paraPanel_);
    paraTitle_->setObjectName("drawParaTitle");
    paraTitle_->setGeometry(1, 1, 260, 23);
    paraTitle_->setStyleSheet("QLabel { background: #dcdfe4; color: #111827; font-weight: bold; font-size: 12px; }");

    paraScroll_ = new QScrollArea(paraPanel_);
    paraScroll_->setObjectName("drawParaScroll");
    paraScroll_->setGeometry(1, 24, 260, 186);
    paraScroll_->setFrameShape(QFrame::NoFrame);
    paraScroll_->setWidgetResizable(false);
    paraScroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    paraScroll_->setStyleSheet("QScrollArea { background: #f2f4f7; }");

    paraStack_ = new QStackedWidget();
    paraStack_->setObjectName("drawParaStack");
    paraStack_->setFixedWidth(238);

    const auto bindLineEditLive = [this](QLineEdit *ed) {
        connect(ed, &QLineEdit::textChanged, this, [this] {
            if (!suppressLivePreview_) refreshLivePreview();
        });
    };
    const auto bindCheckLive = [this](QCheckBox *cb) {
        connect(cb, &QCheckBox::toggled, this, [this] {
            if (!suppressLivePreview_) refreshLivePreview();
        });
    };
    const auto bindSpinLive = [this](QSpinBox *sp) {
        connect(sp, &QSpinBox::valueChanged, this, [this](int) {
            if (!suppressLivePreview_) refreshLivePreview();
        });
    };

    const auto addLineRow = [&](QVBoxLayout *vbox,
                                QWidget *page,
                                const char *objName,
                                const QString &label,
                                const QString &defVal,
                                ParaRow *outRow = nullptr) {
        auto *ed = new QLineEdit(defVal, page);
        ed->setObjectName(objName);
        ed->setFrame(false);
        bindLineEditLive(ed);
        QLabel *lblPtr = nullptr;
        auto *row = new PropertyGridRow(label, ed, &lblPtr, page);
        vbox->addWidget(row);
        if (outRow) {
            outRow->label = lblPtr;
            outRow->editor = row;
        }
        return ed;
    };

    const auto addSpinRow = [&](QVBoxLayout *vbox,
                                QWidget *page,
                                const char *objName,
                                const QString &label,
                                int minV,
                                int maxV,
                                int defV,
                                ParaRow *outRow = nullptr) {
        auto *sp = new QSpinBox(page);
        sp->setObjectName(objName);
        sp->setRange(minV, maxV);
        sp->setValue(defV);
        sp->setFrame(false);
        bindSpinLive(sp);
        QLabel *lblPtr = nullptr;
        auto *row = new PropertyGridRow(label, sp, &lblPtr, page);
        vbox->addWidget(row);
        if (outRow) {
            outRow->label = lblPtr;
            outRow->editor = row;
        }
        return sp;
    };

    const auto addCheckRow = [&](QVBoxLayout *vbox,
                                 QWidget *page,
                                 const char *objName,
                                 const QString &label,
                                 ParaRow *outRow = nullptr) {
        auto *cb = new QCheckBox(page);
        cb->setObjectName(objName);
        bindCheckLive(cb);
        QLabel *lblPtr = nullptr;
        auto *row = new PropertyGridRow(label, cb, &lblPtr, page);
        vbox->addWidget(row);
        if (outRow) {
            outRow->label = lblPtr;
            outRow->editor = row;
        }
        return cb;
    };

    const auto addTypeComboRow = [&](QVBoxLayout *vbox, QWidget *page, const char *objName) {
        auto *cb = new QComboBox(page);
        cb->setObjectName(objName);
        auto *row = new PropertyGridRow("Type", cb, nullptr, page, 54);
        row->setStyleSheet("PropertyGridRow { background: #f8fafc; border-bottom: 1px solid #cbd5e1; }");
        vbox->addWidget(row);
        return cb;
    };

    // Stack Page 0: Empty Page (matching 08-draw-empty.png)
    {
        auto *page = new QWidget();
        page->setFixedWidth(238);
        auto *lay = new QVBoxLayout(page);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->addStretch(1);
        paraStack_->addWidget(page);
    }

    // Stack Page 1: MainTube PropertyGrid (all 12 TubeKit profiles + Square)
    {
        auto *page = new QWidget();
        page->setFixedWidth(238);
        auto *lay = new QVBoxLayout(page);
        lay->setContentsMargins(1, 0, 1, 2);
        lay->setSpacing(0);

        mainTypeCombo_ = addTypeComboRow(lay, page, "mainTypeCombo");
        for (const auto &[label, pType] : baseChoices) {
            const QString comboText = (pType == ProfileType::Stadium)
                                          ? QStringLiteral("Oblate")
                                          : QString::fromUtf8(label);
            mainTypeCombo_->addItem(comboText, static_cast<int>(pType));
        }
        connect(mainTypeCombo_, &QComboBox::currentIndexChanged, this, [this](int idx) {
            if (suppressLivePreview_ || idx < 0) return;
            const auto target = static_cast<ProfileType>(mainTypeCombo_->itemData(idx).toInt());
            if (target != activeBaseType_) beginMainTube(target);
        });

        lay->addWidget(makeCategoryHeader("Section", page));
        mainSectionLayout_ = new QVBoxLayout();
        mainSectionLayout_->setContentsMargins(0, 0, 0, 0);
        mainSectionLayout_->setSpacing(0);
        lay->addLayout(mainSectionLayout_);
        baseDiameterEdit_ = addLineRow(mainSectionLayout_, page, "baseDiameterEdit", "Dia(D)", "60", &baseDiameterRow_);
        baseWidthEdit_ = addLineRow(mainSectionLayout_, page, "baseWidthEdit", "Width(w)", "60", &baseWidthRow_);
        baseHeightEdit_ = addLineRow(mainSectionLayout_, page, "baseHeightEdit", "Height(h)", "40", &baseHeightRow_);
        baseRadiusEdit_ = addLineRow(mainSectionLayout_, page, "baseRadiusEdit", "Chamfer(r)", "3", &baseRadiusRow_);
        baseTipRadiusEdit_ = addLineRow(mainSectionLayout_, page, "baseTipRadiusEdit", "Radius r2", "2", &baseTipRadiusRow_);
        baseFlangeSlopeEdit_ = addLineRow(mainSectionLayout_, page, "baseFlangeSlopeEdit", "Flange slope", "0.1", &baseFlangeSlopeRow_);
        baseWallEdit_ = addLineRow(mainSectionLayout_, page, "baseWallEdit", "Thickness(d)", "2", &baseWallRow_);
        baseWebEdit_ = addLineRow(mainSectionLayout_, page, "baseWebEdit", "Thickness(d2)", "8", &baseWebRow_);
        baseFlangeLenEdit_ = addLineRow(mainSectionLayout_, page, "baseFlangeLenEdit", "Flange(b)", "45", &baseFlangeLenRow_);

        lay->addWidget(makeCategoryHeader("Extrusion base", page));
        baseLengthEdit_ = addLineRow(lay, page, "baseLengthEdit", "Extrude len", "100", &baseLengthRow_);
        lay->addStretch(1);
        paraStack_->addWidget(page);

        connect(baseHeightEdit_, &QLineEdit::textChanged, this, [this] {
            if (activeBaseType_ == ProfileType::Stadium) {
                double h = 0.0;
                if (parseDoubleField(baseHeightEdit_, h) && h > 0.0) {
                    const QSignalBlocker block(baseRadiusEdit_);
                    baseRadiusEdit_->setText(fmtNum(h * 0.5));
                }
            }
        });
    }

    // Stack Page 2: Branch PropertyGrid (Circle, Rectangle, Waist shape, Ellipse, Nested hole)
    {
        auto *page = new QWidget();
        page->setFixedWidth(238);
        auto *lay = new QVBoxLayout(page);
        lay->setContentsMargins(1, 0, 1, 2);
        lay->setSpacing(0);

        branchTypeCombo_ = addTypeComboRow(lay, page, "branchTypeCombo");
        branchTypeCombo_->addItem("Circle", static_cast<int>(BranchShapeKind::Circle));
        branchTypeCombo_->addItem("Rectangle", static_cast<int>(BranchShapeKind::Rectangle));
        branchTypeCombo_->addItem("Oblate", static_cast<int>(BranchShapeKind::Waist));
        branchTypeCombo_->addItem("Ellipse", static_cast<int>(BranchShapeKind::Ellipse));
        branchTypeCombo_->addItem("Regular polygon", static_cast<int>(BranchShapeKind::RegularPolygon));
        branchTypeCombo_->addItem("Nested hole", static_cast<int>(BranchShapeKind::NestedHole));
        connect(branchTypeCombo_, &QComboBox::currentIndexChanged, this, [this](int idx) {
            if (suppressLivePreview_ || idx < 0) return;
            const auto target = static_cast<BranchShapeKind>(branchTypeCombo_->itemData(idx).toInt());
            if (target == activeBranchShape_) return;
            if (target == BranchShapeKind::NestedHole) {
                if (editMode_ == EditMode::EditingFeature && !activeNestedHoles_.empty()) {
                    editActiveNestedHoles();
                } else {
                    beginNestedHoles();
                }
            } else {
                beginBranchHole(target);
            }
        });

        lay->addWidget(makeCategoryHeader("Extrusion cut", page));
        branchMarkCheck_ = addCheckRow(lay, page, "branchMarkCheck", "Mark");
        branchThroughAllCheck_ = addCheckRow(lay, page, "branchThroughAllCheck", "Through completely");
        branchDepthEdit_ = addLineRow(lay, page, "branchDepthEdit", "Extrusion length", "50", &branchDepthRow_);
        branchReverseCheck_ = addCheckRow(lay, page, "branchReverseCheck", "Reverse extrusion");
        branchReverseCutCheck_ = addCheckRow(lay, page, "branchReverseCutCheck", "Reverse cut", &branchReverseCutRow_);

        lay->addWidget(makeCategoryHeader("Translation position", page));
        // TubeKit (X_tk, Y_tk, Z_tk) = (Z_cam, X_cam, Y_cam); branchXEdit_ stays mapped to longitudinal b.xMm!
        branchZEdit_ = addLineRow(lay, page, "branchZEdit", "X", "0");
        branchXEdit_ = addLineRow(lay, page, "branchXEdit", "Y", "50");
        branchYEdit_ = addLineRow(lay, page, "branchYEdit", "Z", "0");

        lay->addWidget(makeCategoryHeader("Rotate", page));
        branchRzEdit_ = addLineRow(lay, page, "branchRzEdit", "X rotate", "0");
        branchRxEdit_ = addLineRow(lay, page, "branchRxEdit", "Y rotate", "0");
        branchRyEdit_ = addLineRow(lay, page, "branchRyEdit", "Z rotate", "0");

        lay->addWidget(makeCategoryHeader("Array", page));
        branchArrayCheck_ = addCheckRow(lay, page, "branchArrayCheck", "Enable");
        branchArrangeXYCheck_ = addCheckRow(lay, page, "branchArrangeXYCheck", "Arrange X/Y");
        branchArrayOffsetXEdit_ = addLineRow(lay, page, "branchArrayOffsetXEdit", "Offset(X)", "30", &branchArrayOffXRow_);
        branchArrayCountXSpin_ = addSpinRow(lay, page, "branchArrayCountXSpin", "Array count(X)", 1, 64, 1, &branchArrayCntXRow_);
        branchArrayOffsetYEdit_ = addLineRow(lay, page, "branchArrayOffsetYEdit", "Offset(Y)", "30", &branchArrayOffYRow_);
        branchArrayCountYSpin_ = addSpinRow(lay, page, "branchArrayCountYSpin", "Array count(Y)", 1, 64, 2, &branchArrayCntYRow_);
        branchAxialCountSpin_ = addSpinRow(lay, page, "branchAxialCountSpin", "Axial count", 1, 64, 1, &branchAxialCountRow_);
        branchAxialPitchEdit_ = addLineRow(lay, page, "branchAxialPitchEdit", "Axial pitch", "30", &branchAxialPitchRow_);
        branchRotaryCountSpin_ = addSpinRow(lay, page, "branchRotaryCountSpin", "Rotary count", 1, 36, 1, &branchRotaryCountRow_);
        branchRotaryStepEdit_ = addLineRow(lay, page, "branchRotaryStepEdit", "Rotary step", "90", &branchRotaryStepRow_);

        branchSectionHeader_ = makeCategoryHeader("Section", page);
        lay->addWidget(branchSectionHeader_);

        branchNestedBar_ = new QFrame(page);
        branchNestedBar_->setFixedSize(236, 26);
        branchNestedBar_->setStyleSheet("QFrame { background: #ffffff; border-bottom: 1px solid #e2e6ec; }");
        {
            auto *nl = new QHBoxLayout(branchNestedBar_);
            nl->setContentsMargins(6, 2, 6, 2);
            nl->setSpacing(6);
            nestedHoleSummaryLabel_ = new QLabel("Edit", branchNestedBar_);
            nestedHoleSummaryLabel_->setObjectName("nestedHoleSummaryLabel");
            nestedHoleSummaryLabel_->setStyleSheet("font-size: 11px; border: none;");
            editNestedHolesBtn_ = new QPushButton("Edit holes...", branchNestedBar_);
            editNestedHolesBtn_->setObjectName("editNestedHolesBtn");
            editNestedHolesBtn_->setAutoDefault(false);
            editNestedHolesBtn_->setDefault(false);
            editNestedHolesBtn_->setFixedSize(98, 20);
            connect(editNestedHolesBtn_, &QPushButton::clicked, this, &DrawPartDialog::editActiveNestedHoles);
            nl->addWidget(nestedHoleSummaryLabel_);
            nl->addStretch(1);
            nl->addWidget(editNestedHolesBtn_);
        }
        lay->addWidget(branchNestedBar_);

        branchSectionLayout_ = new QVBoxLayout();
        branchSectionLayout_->setContentsMargins(0, 0, 0, 0);
        branchSectionLayout_->setSpacing(0);
        lay->addLayout(branchSectionLayout_);
        branchDiameterEdit_ = addLineRow(branchSectionLayout_, page, "branchDiameterEdit", "Dia", "10", &branchDiameterRow_);
        branchPolySidesSpin_ = addSpinRow(branchSectionLayout_, page, "branchPolySidesSpin", "Sides (3..12)", 3, 12, 6, &branchPolySidesRow_);
        branchPolyRotEdit_ = addLineRow(branchSectionLayout_, page, "branchPolyRotEdit", "Angle (deg)", "0", &branchPolyRotRow_);
        branchRadiusEdit_ = addLineRow(branchSectionLayout_, page, "branchRadiusEdit", "Chamfer(r)", "2", &branchRadiusRow_);
        branchWidthEdit_ = addLineRow(branchSectionLayout_, page, "branchWidthEdit", "Width(w)", "20", &branchWidthRow_);
        branchHeightEdit_ = addLineRow(branchSectionLayout_, page, "branchHeightEdit", "Height(h)", "20", &branchHeightRow_);
        lay->addStretch(1);
        paraStack_->addWidget(page);

        connect(branchMarkCheck_, &QCheckBox::toggled, this, [this](bool markOn) {
            if (branchReverseCutRow_.editor) branchReverseCutRow_.editor->setVisible(!markOn);
            if (paraStack_ && paraStack_->currentIndex() == 2) setParaPage(2);
        });
        connect(branchThroughAllCheck_, &QCheckBox::toggled, this, [this](bool checked) {
            branchDepthEdit_->setEnabled(!checked);
        });
        connect(branchArrayCheck_, &QCheckBox::toggled, this, [this](bool) {
            updateBranchArrayRowVisibility();
        });
        connect(branchArrangeXYCheck_, &QCheckBox::toggled, this, [this](bool) {
            updateBranchArrayRowVisibility();
        });
        updateBranchArrayRowVisibility();
    }

    // Stack Page 3: V-groove PropertyGrid (all 6 VGrooveKinds)
    {
        auto *page = new QWidget();
        page->setFixedWidth(238);
        auto *lay = new QVBoxLayout(page);
        lay->setContentsMargins(1, 0, 1, 2);
        lay->setSpacing(0);

        vgrooveTypeCombo_ = addTypeComboRow(lay, page, "vgrooveTypeCombo");
        for (const auto &[label, vgKind] : vgChoices) {
            vgrooveTypeCombo_->addItem(QString::fromUtf8(label), static_cast<int>(vgKind));
        }
        connect(vgrooveTypeCombo_, &QComboBox::currentIndexChanged, this, [this](int idx) {
            if (suppressLivePreview_ || idx < 0) return;
            const auto target = static_cast<VGrooveKind>(vgrooveTypeCombo_->itemData(idx).toInt());
            if (target != activeVGrooveKind_) beginVGroove(target);
        });

        lay->addWidget(makeCategoryHeader("Shape para", page));
        vgrooveMarkCheck_ = addCheckRow(lay, page, "vgrooveMarkCheck", "Mark");
        vgrooveBendRadiusEdit_ = addLineRow(lay, page, "vgrooveBendRadiusEdit", "Bend r", "1", &vgBendRadiusRow_);
        vgrooveAngleEdit_ = addLineRow(lay, page, "vgrooveAngleEdit", "V-groove angle", "90", &vgAngleRow_);
        vgrooveKFactorEdit_ = addLineRow(lay, page, "vgrooveKFactorEdit", "Bend k-factor", "0.62", &vgKFactorRow_);
        vgrooveDefaultKCheck_ = addCheckRow(lay, page, "vgrooveDefaultKCheck", "Default k-factor", &vgDefaultKRow_);
        vgrooveOffsetCutCheck_ = addCheckRow(lay, page, "vgrooveOffsetCutCheck", "Offset cut", &vgOffsetCutRow_);
        vgrooveFmJointCheck_ = addCheckRow(lay, page, "vgrooveFmJointCheck", "F/M joint", &vgFmJointRow_);
        vgrooveBottomCutCheck_ = addCheckRow(lay, page, "vgrooveBottomCutCheck", "Bottom cut", &vgBottomCutRow_);
        vgrooveLeftAngleEdit_ = addLineRow(lay, page, "vgrooveLeftAngleEdit", "Left angle(A)", "45", &vgLeftAngleRow_);
        vgrooveRightAngleEdit_ = addLineRow(lay, page, "vgrooveRightAngleEdit", "Right angle(B)", "45", &vgRightAngleRow_);
        vgrooveInnerXEdit_ = addLineRow(lay, page, "vgrooveInnerXEdit", "Bottom inner X", "0.1", &vgInnerXRow_);
        vgrooveInnerYEdit_ = addLineRow(lay, page, "vgrooveInnerYEdit", "Bottom inner Y", "0.1", &vgInnerYRow_);
        vgrooveSideWEdit_ = addLineRow(lay, page, "vgrooveSideWEdit", "Bottom side W", "0.1", &vgSideWRow_);
        vgrooveSideDEdit_ = addLineRow(lay, page, "vgrooveSideDEdit", "Bottom side D", "0.1", &vgSideDRow_);
        vgrooveArcReleaseCheck_ = addCheckRow(lay, page, "vgrooveArcReleaseCheck", "Arc release hole", &vgArcReleaseRow_);
        vgrooveReleaseWEdit_ = addLineRow(lay, page, "vgrooveReleaseWEdit", "Release hole W", "1", &vgReleaseWRow_);
        vgrooveReleaseHEdit_ = addLineRow(lay, page, "vgrooveReleaseHEdit", "Release hole H", "1", &vgReleaseHRow_);
        vgrooveChamferREdit_ = addLineRow(lay, page, "vgrooveChamferREdit", "Chamfer(r)", "0.5", &vgChamferRRow_);

        lay->addWidget(makeCategoryHeader("Position para", page));
        vgrooveClearanceEdit_ = addLineRow(lay, page, "vgrooveClearanceEdit", "Bottom dist(Z)", "1");
        vgrooveXEdit_ = addLineRow(lay, page, "vgrooveXEdit", "Dist to start Y", "50");
        vgrooveNearStartEdit_ = addLineRow(lay, page, "vgrooveNearStartEdit", "Dist near-start", "30", &vgNearStartRow_);
        vgrooveRotEdit_ = addLineRow(lay, page, "vgrooveRotEdit", "V-groove Y rot", "0");

        lay->addWidget(makeCategoryHeader("Array", page));
        vgrooveArrayCheck_ = addCheckRow(lay, page, "vgrooveArrayCheck", "Enable");
        vgrooveAxialPitchEdit_ = addLineRow(lay, page, "vgrooveAxialPitchEdit", "Offset (Y)", "30");
        vgrooveAxialCountSpin_ = addSpinRow(lay, page, "vgrooveAxialCountSpin", "Array count (Y)", 1, 32, 1);
        lay->addStretch(1);
        paraStack_->addWidget(page);

        connect(vgrooveDefaultKCheck_, &QCheckBox::toggled, this, [this](bool defOn) {
            if (defOn) vgrooveKFactorEdit_->setText("0.62");
            vgrooveKFactorEdit_->setReadOnly(defOn);
        });
        connect(vgrooveBottomCutCheck_, &QCheckBox::toggled, this, [this](bool) {
            updateVGrooveRowVisibility(activeVGrooveKind_);
            refreshDiagram();
        });
        connect(vgrooveArcReleaseCheck_, &QCheckBox::toggled, this, [this](bool) {
            updateVGrooveRowVisibility(activeVGrooveKind_);
            refreshDiagram();
        });
        connect(vgrooveXEdit_, &QLineEdit::textChanged, this, [this] {
            if (!suppressLivePreview_ && !suppressVGrooveSync_) syncVGrooveNearStartFromCenter();
        });
        connect(vgrooveNearStartEdit_, &QLineEdit::textChanged, this, [this] {
            if (!suppressLivePreview_ && !suppressVGrooveSync_) syncVGrooveCenterFromNearStart();
        });
        for (QLineEdit *vgDep : {vgrooveAngleEdit_, vgrooveBendRadiusEdit_, vgrooveKFactorEdit_,
                                 vgrooveLeftAngleEdit_, vgrooveClearanceEdit_, vgrooveReleaseWEdit_,
                                 vgrooveReleaseHEdit_, vgrooveRotEdit_}) {
            connect(vgDep, &QLineEdit::textChanged, this, [this] {
                if (!suppressLivePreview_ && !suppressVGrooveSync_) syncVGrooveNearStartFromCenter();
            });
        }

        const auto syncVGArrayEnable = [this](bool on) {
            vgrooveAxialCountSpin_->setEnabled(on);
            vgrooveAxialPitchEdit_->setEnabled(on);
        };
        connect(vgrooveArrayCheck_, &QCheckBox::toggled, this, syncVGArrayEnable);
        syncVGArrayEnable(false);
    }

    // Stack Page 4: PlaneCut PropertyGrid ("Cut")
    {
        auto *page = new QWidget();
        page->setFixedWidth(238);
        auto *lay = new QVBoxLayout(page);
        lay->setContentsMargins(1, 0, 1, 2);
        lay->setSpacing(0);

        planeTypeCombo_ = addTypeComboRow(lay, page, "planeTypeCombo");
        planeTypeCombo_->addItems({"Arc tube top", "Cut"});
        planeTypeCombo_->setCurrentIndex(1);
        connect(planeTypeCombo_, &QComboBox::currentIndexChanged, this, [this](int idx) {
            if (!suppressLivePreview_ && idx == 0) beginArcEnd();
        });

        lay->addWidget(makeCategoryHeader("Translate", page));
        planeXEdit_ = addLineRow(lay, page, "planeXEdit", "X", "0");
        planeYEdit_ = addLineRow(lay, page, "planeYEdit", "Y", "0");
        planeZEdit_ = addLineRow(lay, page, "planeZEdit", "Z", "0");

        lay->addWidget(makeCategoryHeader("Rotate", page));
        planeRxEdit_ = addLineRow(lay, page, "planeRxEdit", "X rotate", "0");
        planeRyEdit_ = addLineRow(lay, page, "planeRyEdit", "Y rotate", "0");
        planeRzEdit_ = addLineRow(lay, page, "planeRzEdit", "Z rotate", "0");
        planeCutLeftCheck_ = addCheckRow(lay, page, "planeCutLeftCheck", "Left cut surface");
        planeCutLeftCheck_->setChecked(false);
        lay->addStretch(1);
        paraStack_->addWidget(page);
    }

    // Stack Page 5: ArcEnd PropertyGrid ("Arc tube top")
    {
        auto *page = new QWidget();
        page->setFixedWidth(238);
        auto *lay = new QVBoxLayout(page);
        lay->setContentsMargins(1, 0, 1, 2);
        lay->setSpacing(0);

        arcTypeCombo_ = addTypeComboRow(lay, page, "arcTypeCombo");
        arcTypeCombo_->addItems({"Arc tube top", "Cut"});
        arcTypeCombo_->setCurrentIndex(0);
        connect(arcTypeCombo_, &QComboBox::currentIndexChanged, this, [this](int idx) {
            if (!suppressLivePreview_ && idx == 1) beginPlaneCut();
        });

        lay->addWidget(makeCategoryHeader("Tube top", page));
        arcRightEndCombo_ = new QComboBox(page);
        arcRightEndCombo_->setObjectName("arcRightEndCombo");
        arcRightEndCombo_->addItems({"Left end", "Right end"});
        connect(arcRightEndCombo_, &QComboBox::currentIndexChanged, this, [this](int) {
            if (!suppressLivePreview_) refreshLivePreview();
        });
        arcRightEndRow_ = new PropertyGridRow("Tube end", arcRightEndCombo_, nullptr, page);
        arcRightEndRow_->setVisible(false);
        lay->addWidget(arcRightEndRow_);

        arcOffsetEdit_ = addLineRow(lay, page, "arcOffsetEdit", "Center pos(x)", "5");
        arcPenetrationEdit_ = addLineRow(lay, page, "arcPenetrationEdit", "Interval(L)", "30");
        arcRadiusEdit_ = addLineRow(lay, page, "arcRadiusEdit", "Radius(r)", "20");
        arcRotateXEdit_ = addLineRow(lay, page, "arcRotateXEdit", "Tube top Y rot", "0");
        arcReverseAxisCheck_ = addCheckRow(lay, page, "arcReverseAxisCheck", "Reverse");
        lay->addStretch(1);
        paraStack_->addWidget(page);
    }

    paraScroll_->setWidget(paraStack_);

    errorLabel_ = new QLabel(paraPanel_);
    errorLabel_->setObjectName("drawErrorLabel");
    errorLabel_->setGeometry(6, 211, 182, 34);
    errorLabel_->setWordWrap(true);
    errorLabel_->setStyleSheet("QLabel { color: #b42318; font-size: 10px; background: transparent; }");

    applyBtn_ = new QPushButton("Apply", paraPanel_);
    applyBtn_->setObjectName("drawApplyBtn");
    applyBtn_->setAutoDefault(false);
    applyBtn_->setDefault(false);
    applyBtn_->setGeometry(192, 215, 64, 26);
    applyBtn_->setEnabled(false);
    applyBtn_->setVisible(false);
    connect(applyBtn_, &QPushButton::clicked, this, &DrawPartDialog::onApplyClicked);

    // Left Dock 3: Schematic Diagram Card (x=2, y=558, w=262, h=206)
    diagramCard_ = new QFrame(this);
    diagramCard_->setObjectName("drawDiagramCard");
    diagramCard_->setGeometry(2, 558, 262, 206);
    diagramCard_->setStyleSheet("QFrame#drawDiagramCard { background: #eff1f4; border: 1px solid #b8c2ce; }");

    auto *diagramHeader = new QLabel("  Preview", diagramCard_);
    diagramHeader->setGeometry(1, 1, 260, 23);
    diagramHeader->setStyleSheet("QLabel { background: #dcdfe4; color: #111827; font-weight: bold; font-size: 12px; }");

    diagramPreview_ = new DrawSchematicWidget(diagramCard_);
    diagramPreview_->setObjectName("drawDiagramPreview");
    diagramPreview_->setGeometry(1, 24, 260, 181);

    // Right 3D Viewport (x=266, y=114, w=1098, h=650)
    previewViewer_ = new TubeViewerWidget(this);
    previewViewer_->setObjectName("drawPreviewViewer");
    previewViewer_->setGeometry(266, 114, 1098, 650);
    previewViewer_->setShowTubeInfo(false);

    setParaPage(0);
}

void DrawPartDialog::setParaPage(int pageIndex) {
    if (!paraStack_) return;
    pageIndex = std::clamp(pageIndex, 0, paraStack_->count() - 1);
    for (int i = 0; i < paraStack_->count(); ++i) {
        QWidget *w = paraStack_->widget(i);
        const QSizePolicy::Policy pol = (i == pageIndex) ? QSizePolicy::Preferred : QSizePolicy::Ignored;
        w->setSizePolicy(pol, pol);
    }
    paraStack_->setCurrentIndex(pageIndex);
    if (QWidget *cur = paraStack_->currentWidget()) {
        if (cur->layout()) cur->layout()->activate();
        cur->adjustSize();
        paraStack_->setFixedSize(238, std::max(180, cur->sizeHint().height()));
    }
}

void DrawPartDialog::resetParaScrollToTop() {
    if (paraScroll_ && paraScroll_->verticalScrollBar()) {
        paraScroll_->verticalScrollBar()->setValue(0);
    }
}

void DrawPartDialog::rebuildResourceTree() {
    if (!resourceTree_) return;
    const QSignalBlocker blocker(resourceTree_);
    resourceTree_->clear();

    auto *root = new QTreeWidgetItem(resourceTree_);
    root->setText(0, hasCommittedBase_ ? descriptiveTubeTitle(committedSpec_.profile) : QStringLiteral("Part1"));
    root->setData(0, Qt::UserRole, -2);

    if (hasCommittedBase_) {
        auto *baseItem = new QTreeWidgetItem(root);
        baseItem->setText(0, QString("Extrusion base--%1").arg(profileDisplayName(committedSpec_.profile.type)));
        baseItem->setData(0, Qt::UserRole, -1);

        for (std::size_t i = 0; i < committedSpec_.smartFeatures.size(); ++i) {
            const auto &feat = committedSpec_.smartFeatures[i];
            auto *featItem = new QTreeWidgetItem(root);
            const QString prefix = feat.hidden ? "[Hidden] " : "";
            featItem->setText(0, prefix + QString::fromStdString(feat.name));
            featItem->setData(0, Qt::UserRole, static_cast<int>(i));
            if (feat.hidden) {
                featItem->setForeground(0, QColor("#94a3b8"));
            }
            if (const auto *b = std::get_if<SmartBranchHole>(&feat.data)) {
                if (b->shape == BranchShapeKind::NestedHole) {
                    auto *nestedSub = new QTreeWidgetItem(featItem);
                    nestedSub->setText(0, "Nested hole edit");
                    nestedSub->setData(0, Qt::UserRole, -100 - static_cast<int>(i));
                    if (feat.hidden) {
                        nestedSub->setForeground(0, QColor("#94a3b8"));
                    }
                    featItem->setExpanded(true);
                }
            }
        }
    }
    root->setExpanded(true);
    resourceTree_->setCurrentItem(root);
}

void DrawPartDialog::updateRibbonState() {
    if (mainTubeBtn_) mainTubeBtn_->setEnabled(!hasCommittedBase_);
    if (branchBtn_) branchBtn_->setEnabled(hasCommittedBase_);
    if (vGrooveBtn_) vGrooveBtn_->setEnabled(hasCommittedBase_);
    if (cutBtn_) cutBtn_->setEnabled(hasCommittedBase_);
    if (confirmBtn_) confirmBtn_->setEnabled(hasCommittedBase_);
    if (qatSaveBtn_) qatSaveBtn_->setEnabled(hasCommittedBase_);
    if (undoBtn_) undoBtn_->setEnabled(!undoStack_.empty());
    if (redoBtn_) redoBtn_->setEnabled(!redoStack_.empty());
}

void DrawPartDialog::updateMainTubeRowVisibility(ProfileType type) {
    const bool isRound = (type == ProfileType::Round);
    const bool isSquare = (type == ProfileType::Square);
    const bool isRect = (type == ProfileType::Rectangular);
    const bool isStadium = (type == ProfileType::Stadium);
    const bool isHrAngle = (type == ProfileType::HotRolledAngle);
    const bool isHrChannel = (type == ProfileType::HotRolledChannel);
    const bool isFlat = (type == ProfileType::FlatSteel);
    const bool isHBeam = (type == ProfileType::HBeam);
    const bool isCSteel = (type == ProfileType::CSteel);
    const bool isTSteel = (type == ProfileType::TSteel);

    baseDiameterRow_.editor->setVisible(isRound);
    baseWidthRow_.editor->setVisible(!isRound);
    baseHeightRow_.editor->setVisible(!isRound && !isSquare);
    baseRadiusRow_.editor->setVisible(isSquare || isRect || isHrAngle || isHrChannel || isHBeam || isCSteel || isTSteel);
    baseTipRadiusRow_.editor->setVisible(isHrAngle || isHrChannel);
    baseFlangeSlopeRow_.editor->setVisible(isHrChannel);
    baseFlangeLenRow_.editor->setVisible(isCSteel);
    baseWallRow_.editor->setVisible(!isFlat);
    baseWebRow_.editor->setVisible(isHrChannel || isHBeam || isTSteel);
    baseLengthRow_.editor->setVisible(true);

    baseRadiusEdit_->setReadOnly(isStadium);
    baseDiameterRow_.label->setText(isRadiusExpression() ? "Radius(R)" : "Dia(D)");
    baseWidthRow_.label->setText(isSquare ? "Side(W)" : "Width(w)");
    baseRadiusRow_.label->setText((isHrAngle || isHrChannel) ? "Radius r1" : "Chamfer(r)");
    if (isHBeam || isTSteel) {
        baseWallRow_.label->setText("Thickness (d1)");
        baseWebRow_.label->setText("Thickness (d2)");
    } else if (isHrChannel) {
        baseWallRow_.label->setText("Web thick(d1)");
        baseWebRow_.label->setText("Flange thick(d2)");
    } else {
        baseWallRow_.label->setText("Thickness(d)");
    }

    if (mainSectionLayout_) {
        const bool isEllipse = (type == ProfileType::Ellipse);
        std::vector<QWidget *> orderedRows;
        if (isEllipse) {
            orderedRows = {
                baseDiameterRow_.editor,
                baseHeightRow_.editor,
                baseWidthRow_.editor,
                baseRadiusRow_.editor,
                baseTipRadiusRow_.editor,
                baseFlangeSlopeRow_.editor,
                baseWallRow_.editor,
                baseWebRow_.editor,
                baseFlangeLenRow_.editor};
        } else if (isHrAngle || isHrChannel) {
            orderedRows = {
                baseDiameterRow_.editor,
                baseWidthRow_.editor,
                baseHeightRow_.editor,
                baseWallRow_.editor,
                baseRadiusRow_.editor,
                baseTipRadiusRow_.editor,
                baseFlangeSlopeRow_.editor,
                baseWebRow_.editor,
                baseFlangeLenRow_.editor};
        } else {
            orderedRows = {
                baseDiameterRow_.editor,
                baseWidthRow_.editor,
                baseHeightRow_.editor,
                baseRadiusRow_.editor,
                baseTipRadiusRow_.editor,
                baseFlangeSlopeRow_.editor,
                baseWallRow_.editor,
                baseWebRow_.editor,
                baseFlangeLenRow_.editor};
        }
        for (QWidget *rowWidget : orderedRows) {
            mainSectionLayout_->removeWidget(rowWidget);
        }
        for (QWidget *rowWidget : orderedRows) {
            mainSectionLayout_->addWidget(rowWidget);
        }
        mainSectionLayout_->activate();
    }

    if (mainTypeCombo_) {
        const QSignalBlocker block(mainTypeCombo_);
        const int idx = mainTypeCombo_->findData(static_cast<int>(type));
        if (idx >= 0) mainTypeCombo_->setCurrentIndex(idx);
    }
    if (paraStack_->currentIndex() == 1) setParaPage(1);
}

void DrawPartDialog::updateBranchArrayRowVisibility() {
    const bool on = branchArrayCheck_ && branchArrayCheck_->isChecked();
    if (branchArrangeXYCheck_) branchArrangeXYCheck_->setEnabled(on);

    branchArrayOffXRow_.editor->setVisible(on);
    branchArrayCntXRow_.editor->setVisible(on);
    branchArrayOffYRow_.editor->setVisible(on);
    branchArrayCntYRow_.editor->setVisible(on);

    branchAxialPitchRow_.editor->setVisible(false);
    branchAxialCountRow_.editor->setVisible(false);
    branchRotaryStepRow_.editor->setVisible(false);
    branchRotaryCountRow_.editor->setVisible(false);

    branchArrayOffsetXEdit_->setEnabled(on);
    branchArrayCountXSpin_->setEnabled(on);
    branchArrayOffsetYEdit_->setEnabled(on);
    branchArrayCountYSpin_->setEnabled(on);
    branchAxialCountSpin_->setEnabled(false);
    branchAxialPitchEdit_->setEnabled(false);
    branchRotaryCountSpin_->setEnabled(false);
    branchRotaryStepEdit_->setEnabled(false);

    if (paraStack_ && paraStack_->currentIndex() == 2) setParaPage(2);
}

void DrawPartDialog::updateBranchRowVisibility(BranchShapeKind shape) {
    const bool isCircle = (shape == BranchShapeKind::Circle);
    const bool isPoly = (shape == BranchShapeKind::RegularPolygon);
    const bool isRect = (shape == BranchShapeKind::Rectangle);
    const bool isEllipse = (shape == BranchShapeKind::Ellipse);
    const bool isNested = (shape == BranchShapeKind::NestedHole);
    const bool markOn = branchMarkCheck_ && branchMarkCheck_->isChecked();

    if (branchReverseCutRow_.editor) {
        branchReverseCutRow_.editor->setVisible(!markOn);
    }
    branchSectionHeader_->setVisible(true);
    branchNestedBar_->setVisible(isNested);
    branchDiameterRow_.label->setText(isRadiusExpression() ? "Radius" : "Dia");
    branchDiameterRow_.editor->setVisible(!isNested && (isCircle || isPoly));
    if (branchPolySidesRow_.editor) branchPolySidesRow_.editor->setVisible(!isNested && isPoly);
    if (branchPolyRotRow_.editor) branchPolyRotRow_.editor->setVisible(!isNested && isPoly);
    branchRadiusRow_.editor->setVisible(!isNested && isRect);
    branchWidthRow_.editor->setVisible(!isNested && !isCircle && !isPoly);
    branchHeightRow_.editor->setVisible(!isNested && !isCircle && !isPoly);

    if (branchSectionLayout_) {
        const std::vector<QWidget *> orderedRows = isEllipse
            ? std::vector<QWidget *>{
                  branchDiameterRow_.editor,
                  branchPolySidesRow_.editor,
                  branchPolyRotRow_.editor,
                  branchRadiusRow_.editor,
                  branchHeightRow_.editor,
                  branchWidthRow_.editor}
            : std::vector<QWidget *>{
                  branchDiameterRow_.editor,
                  branchPolySidesRow_.editor,
                  branchPolyRotRow_.editor,
                  branchRadiusRow_.editor,
                  branchWidthRow_.editor,
                  branchHeightRow_.editor};
        for (QWidget *rowWidget : orderedRows) {
            branchSectionLayout_->removeWidget(rowWidget);
        }
        for (QWidget *rowWidget : orderedRows) {
            branchSectionLayout_->addWidget(rowWidget);
        }
        branchSectionLayout_->activate();
    }

    if (nestedHoleSummaryLabel_) {
        nestedHoleSummaryLabel_->setText(QString("Edit (%1)").arg(activeNestedHoles_.size()));
    }
    if (branchTypeCombo_) {
        const QSignalBlocker block(branchTypeCombo_);
        const int idx = branchTypeCombo_->findData(static_cast<int>(shape));
        if (idx >= 0) branchTypeCombo_->setCurrentIndex(idx);
    }
    updateBranchArrayRowVisibility();
    if (paraStack_->currentIndex() == 2) setParaPage(2);
}

void DrawPartDialog::updateVGrooveRowVisibility(VGrooveKind kind) {
    const bool isSharp = (kind == VGrooveKind::Sharp);
    const bool isRound = (kind == VGrooveKind::Round);
    const bool isLeft90 = (kind == VGrooveKind::Left90);
    const bool isRight90 = (kind == VGrooveKind::Right90);
    const bool isCutBot = (kind == VGrooveKind::CutBottom);
    const bool isRel = (kind == VGrooveKind::BottomReleaseHole);
    const bool arcRel = isRel && vgrooveArcReleaseCheck_ && vgrooveArcReleaseCheck_->isChecked();
    const bool showBottomRelief =
        (isCutBot || isRel) && vgrooveBottomCutCheck_ && vgrooveBottomCutCheck_->isChecked();

    vgBendRadiusRow_.editor->setVisible(isRound);
    vgAngleRow_.editor->setVisible(isSharp || isRound);
    vgKFactorRow_.editor->setVisible(isRound || isLeft90 || isRight90);
    vgDefaultKRow_.editor->setVisible(isRound || isLeft90 || isRight90);
    vgOffsetCutRow_.editor->setVisible(isSharp || isRound || isLeft90 || isRight90);
    vgFmJointRow_.editor->setVisible(isSharp || isRound);
    vgBottomCutRow_.editor->setVisible(isCutBot || isRel);
    vgLeftAngleRow_.editor->setVisible(isCutBot || isRel);
    vgRightAngleRow_.editor->setVisible(isCutBot || isRel);
    vgInnerXRow_.editor->setVisible(showBottomRelief);
    vgInnerYRow_.editor->setVisible(showBottomRelief);
    vgSideWRow_.editor->setVisible(showBottomRelief);
    vgSideDRow_.editor->setVisible(showBottomRelief);
    vgArcReleaseRow_.editor->setVisible(isRel);
    vgReleaseWRow_.editor->setVisible(isRel && !arcRel);
    vgReleaseHRow_.editor->setVisible(isRel);
    vgChamferRRow_.editor->setVisible(isRel && !arcRel);
    if (vgNearStartRow_.editor) {
        vgNearStartRow_.editor->setVisible(!isLeft90 && !isRight90);
    }

    if (vgrooveTypeCombo_) {
        const QSignalBlocker block(vgrooveTypeCombo_);
        const int idx = vgrooveTypeCombo_->findData(static_cast<int>(kind));
        if (idx >= 0) vgrooveTypeCombo_->setCurrentIndex(idx);
    }
    if (paraStack_->currentIndex() == 3) setParaPage(3);
}

SystemUnitMode DrawPartDialog::activeUnitMode() const {
    return controller_.systemConfig().systemUnit;
}

bool DrawPartDialog::isRadiusExpression() const {
    return controller_.systemConfig().circleExpression == CircleExpressionMode::Radius;
}

QString DrawPartDialog::fmtLinear(double mmVal) const {
    if (activeUnitMode() == SystemUnitMode::Metric) {
        return fmtNum(mmVal);
    }
    return QString::number(mmToSystemUnit(mmVal, SystemUnitMode::Imperial), 'g', 8);
}

bool DrawPartDialog::parseLinearMm(const QLineEdit *edit, double &outMm) const {
    double v = 0.0;
    if (!parseDoubleField(edit, v)) return false;
    outMm = systemUnitToMm(v, activeUnitMode());
    return std::isfinite(outMm);
}

double DrawPartDialog::computeVGrooveNearHalfSpan() const {
    double rotDeg = 0.0;
    parseDoubleField(vgrooveRotEdit_, rotDeg);
    double tubeH = 40.0;
    if (hasCommittedBase_) {
        const auto &prof = committedSpec_.profile;
        if (prof.isRound()) {
            tubeH = 2.0 * prof.outerRadius;
        } else {
            const double rad = rotDeg * M_PI / 180.0;
            const double c = std::abs(std::cos(rad));
            const double s = std::abs(std::sin(rad));
            if (prof.type == ProfileType::Ellipse) {
                tubeH = 2.0 * std::hypot(0.5 * prof.width * s, 0.5 * prof.height * c);
            } else if (prof.type == ProfileType::Stadium) {
                tubeH = (prof.width >= prof.height)
                            ? (prof.height + (prof.width - prof.height) * s)
                            : (prof.width + (prof.height - prof.width) * c);
            } else {
                const double r = (prof.type == ProfileType::Rectangular || prof.type == ProfileType::Square)
                                     ? std::clamp(prof.cornerRadius, 0.0, 0.5 * std::min(prof.width, prof.height))
                                     : 0.0;
                tubeH = std::max(0.5, (prof.height - 2.0 * r) * c + (prof.width - 2.0 * r) * s + 2.0 * r);
            }
        }
    }
    double zClear = 1.0;
    parseLinearMm(vgrooveClearanceEdit_, zClear);
    const double depth = std::max(0.2, tubeH - zClear);

    double kFac = 0.62;
    if (!vgrooveDefaultKCheck_ || !vgrooveDefaultKCheck_->isChecked()) {
        parseDoubleField(vgrooveKFactorEdit_, kFac);
    }

    switch (activeVGrooveKind_) {
    case VGrooveKind::Sharp: {
        double ang = 90.0;
        parseDoubleField(vgrooveAngleEdit_, ang);
        const double alpha = std::clamp(ang * 0.5, 5.0, 80.0) * M_PI / 180.0;
        return depth * std::tan(alpha);
    }
    case VGrooveKind::Round: {
        double ang = 90.0, rBend = 1.0;
        parseDoubleField(vgrooveAngleEdit_, ang);
        parseLinearMm(vgrooveBendRadiusEdit_, rBend);
        const double alpha = std::clamp(ang * 0.5, 5.0, 80.0) * M_PI / 180.0;
        const double R = std::clamp(rBend, 0.05, 0.85 * depth);
        const double halfBA = alpha * (R + kFac * zClear);
        const double xCusp = halfBA - R * std::sin(alpha);
        const double yCuspOff = R * (1.0 - std::cos(alpha));
        if (halfBA > 1e-4 && xCusp > 1e-4 && yCuspOff < depth) {
            return xCusp + std::max(0.05, depth - yCuspOff) * std::tan(alpha);
        }
        return depth * std::tan(alpha);
    }
    case VGrooveKind::Left90:
        return 0.0;
    case VGrooveKind::Right90: {
        const double BA = 0.5 * M_PI * (depth + kFac * zClear);
        return std::max(0.2, BA - depth);
    }
    case VGrooveKind::CutBottom: {
        double leftA = 45.0;
        parseDoubleField(vgrooveLeftAngleEdit_, leftA);
        return depth * std::tan(std::clamp(leftA, 5.0, 80.0) * M_PI / 180.0);
    }
    case VGrooveKind::BottomReleaseHole: {
        double leftA = 45.0, relW = 1.0, relH = 1.0;
        parseDoubleField(vgrooveLeftAngleEdit_, leftA);
        parseLinearMm(vgrooveReleaseWEdit_, relW);
        parseLinearMm(vgrooveReleaseHEdit_, relH);
        const double hRel = std::clamp(relH, 0.05, 0.85 * depth);
        const double halfW = (vgrooveArcReleaseCheck_ && vgrooveArcReleaseCheck_->isChecked())
                                 ? 0.5 * hRel * std::tan(std::clamp(leftA, 5.0, 80.0) * M_PI / 180.0)
                                 : 0.5 * std::max(0.05, relW);
        return halfW + std::max(0.05, depth - hRel) * std::tan(std::clamp(leftA, 5.0, 80.0) * M_PI / 180.0);
    }
    }
    return 0.0;
}

void DrawPartDialog::syncVGrooveNearStartFromCenter() {
    if (!vgrooveXEdit_ || !vgrooveNearStartEdit_) return;
    double centerY = 0.0;
    if (!parseLinearMm(vgrooveXEdit_, centerY)) return;
    suppressVGrooveSync_ = true;
    const QSignalBlocker block(vgrooveNearStartEdit_);
    vgrooveNearStartEdit_->setText(fmtLinear(centerY - computeVGrooveNearHalfSpan()));
    suppressVGrooveSync_ = false;
}

void DrawPartDialog::syncVGrooveCenterFromNearStart() {
    if (!vgrooveXEdit_ || !vgrooveNearStartEdit_) return;
    double nearStart = 0.0;
    if (!parseLinearMm(vgrooveNearStartEdit_, nearStart)) return;
    suppressVGrooveSync_ = true;
    const QSignalBlocker block(vgrooveXEdit_);
    vgrooveXEdit_->setText(fmtLinear(nearStart + computeVGrooveNearHalfSpan()));
    suppressVGrooveSync_ = false;
    refreshLivePreview();
}

void DrawPartDialog::populateMainTubeFields(const TubeProfile &profile) {
    suppressLivePreview_ = true;
    activeBaseType_ = profile.type;
    baseDiameterEdit_->setText(fmtLinear(isRadiusExpression() ? profile.outerRadius : profile.outerRadius * 2.0));
    baseWidthEdit_->setText(fmtLinear(profile.width));
    baseHeightEdit_->setText(fmtLinear(profile.height));
    baseRadiusEdit_->setText(fmtLinear(profile.cornerRadius));
    baseTipRadiusEdit_->setText(fmtLinear(profile.tipRadius));
    baseFlangeSlopeEdit_->setText(fmtNum(profile.flangeSlope));
    baseFlangeLenEdit_->setText(fmtLinear(profile.flangeLength));
    if (profile.type == ProfileType::TSteel) {
        // TubeKit T steel: d1 = vertical stem (webThickness), d2 = top flange (wallThickness)
        baseWallEdit_->setText(fmtLinear(profile.webThickness > 0.0 ? profile.webThickness : profile.wallThickness));
        baseWebEdit_->setText(fmtLinear(profile.wallThickness));
    } else if (profile.type == ProfileType::HotRolledChannel) {
        // TubeKit Hot-rolled U steel: d1 = top horizontal bridge (webThickness), d2 = side leg (wallThickness)
        baseWallEdit_->setText(fmtLinear(profile.webThickness > 0.0 ? profile.webThickness : profile.wallThickness));
        baseWebEdit_->setText(fmtLinear(profile.wallThickness));
    } else {
        baseWallEdit_->setText(fmtLinear(profile.wallThickness));
        baseWebEdit_->setText(fmtLinear(profile.webThickness));
    }
    baseLengthEdit_->setText(fmtLinear(profile.length));
    updateMainTubeRowVisibility(profile.type);
    suppressLivePreview_ = false;
}

void DrawPartDialog::populateFeatureFields(const SmartDrawFeature &feature) {
    suppressLivePreview_ = true;
    activeFeatureKind_ = feature.kind();
    if (const auto *b = std::get_if<SmartBranchHole>(&feature.data)) {
        activeBranchShape_ = b->shape;
        activeNestedHoles_ = b->nestedHoles;
        branchMarkCheck_->setChecked(b->isMark);
        branchDiameterEdit_->setText(fmtLinear(isRadiusExpression() ? b->diameterMm * 0.5 : b->diameterMm));
        if (branchPolySidesSpin_) branchPolySidesSpin_->setValue(std::clamp(b->polygonSides, 3, 12));
        if (branchPolyRotEdit_) branchPolyRotEdit_->setText(fmtNum(b->polygonRotationDeg));
        branchWidthEdit_->setText(fmtLinear(b->widthMm));
        branchHeightEdit_->setText(fmtLinear(b->heightMm));
        branchRadiusEdit_->setText(fmtLinear(b->cornerRadiusMm));
        branchThroughAllCheck_->setChecked(b->throughAll);
        branchDepthEdit_->setText(fmtLinear(b->extrusionLengthMm));
        branchDepthEdit_->setEnabled(!b->throughAll);
        branchReverseCheck_->setChecked(b->reverseDirection);
        branchReverseCutCheck_->setChecked(b->reverseCut);
        branchXEdit_->setText(fmtLinear(b->xMm));
        branchYEdit_->setText(fmtLinear(b->yMm));
        branchZEdit_->setText(fmtLinear(b->zMm));
        branchRxEdit_->setText(fmtNum(b->rxDeg));
        branchRyEdit_->setText(fmtNum(b->ryDeg));
        branchRzEdit_->setText(fmtNum(b->rzDeg));
        branchArrayCheck_->setChecked(b->arrayEnabled);
        branchArrangeXYCheck_->setChecked(b->arrangeByXY);
        branchArrayOffsetXEdit_->setText(fmtLinear(b->arrayOffsetXMm));
        branchArrayCountXSpin_->setValue(b->arrayCountX);
        branchArrayOffsetYEdit_->setText(fmtLinear(b->arrayOffsetYMm));
        branchArrayCountYSpin_->setValue(b->arrayCountY);
        branchAxialCountSpin_->setValue(b->axialCount);
        branchAxialPitchEdit_->setText(fmtLinear(b->axialPitchMm));
        branchRotaryCountSpin_->setValue(b->rotaryCount);
        branchRotaryStepEdit_->setText(fmtNum(b->rotaryStepDeg));
        updateBranchRowVisibility(b->shape);
    } else if (const auto *v = std::get_if<SmartSharpVGroove>(&feature.data)) {
        activeVGrooveKind_ = v->grooveKind;
        vgrooveMarkCheck_->setChecked(v->isMark);
        vgrooveBendRadiusEdit_->setText(fmtLinear(v->bendRadiusMm));
        vgrooveAngleEdit_->setText(fmtNum(v->vAngleDeg));
        vgrooveKFactorEdit_->setText(fmtNum(v->bendKFactor));
        vgrooveDefaultKCheck_->setChecked(v->useDefaultKFactor);
        vgrooveKFactorEdit_->setReadOnly(v->useDefaultKFactor);
        vgrooveOffsetCutCheck_->setChecked(v->offsetCut);
        vgrooveFmJointCheck_->setChecked(v->fmJoint);
        vgrooveBottomCutCheck_->setChecked(v->bottomCut);
        vgrooveLeftAngleEdit_->setText(fmtNum(v->leftAngleDeg));
        vgrooveRightAngleEdit_->setText(fmtNum(v->rightAngleDeg));
        vgrooveInnerXEdit_->setText(fmtLinear(v->bottomInnerWidthXMm));
        vgrooveInnerYEdit_->setText(fmtLinear(v->bottomInnerLengthYMm));
        vgrooveSideWEdit_->setText(fmtLinear(v->bottomSideWidthWMm));
        vgrooveSideDEdit_->setText(fmtLinear(v->bottomSideDepthDMm));
        vgrooveArcReleaseCheck_->setChecked(v->arcReleaseHole);
        vgrooveReleaseWEdit_->setText(fmtLinear(v->releaseWidthWMm));
        vgrooveReleaseHEdit_->setText(fmtLinear(v->releaseHeightHMm));
        vgrooveChamferREdit_->setText(fmtLinear(v->chamferRMm));
        vgrooveClearanceEdit_->setText(fmtLinear(v->bottomClearanceMm));
        vgrooveXEdit_->setText(fmtLinear(v->xMm));
        vgrooveRotEdit_->setText(fmtNum(v->faceRotationDeg));
        vgrooveArrayCheck_->setChecked(v->arrayEnabled);
        vgrooveAxialCountSpin_->setValue(v->axialCount);
        vgrooveAxialPitchEdit_->setText(fmtLinear(v->axialPitchMm));
        updateVGrooveRowVisibility(v->grooveKind);
        syncVGrooveNearStartFromCenter();
    } else if (const auto *p = std::get_if<SmartPlaneCut>(&feature.data)) {
        planeTypeCombo_->setCurrentIndex(1);
        // TubeKit cyclic frame: (X_tk, Y_tk, Z_tk) = (Z_cam, X_cam, Y_cam)
        planeXEdit_->setText(fmtLinear(p->zMm));
        planeYEdit_->setText(fmtLinear(p->xMm));
        planeZEdit_->setText(fmtLinear(p->yMm));
        planeRxEdit_->setText(fmtNum(p->rzDeg));
        planeRyEdit_->setText(fmtNum(p->rxDeg));
        planeRzEdit_->setText(fmtNum(p->ryDeg));
        planeCutLeftCheck_->setChecked(p->cutLeftSide);
    } else if (const auto *a = std::get_if<SmartArcEnd>(&feature.data)) {
        arcTypeCombo_->setCurrentIndex(0);
        arcRightEndCombo_->setCurrentIndex(a->rightEnd ? 1 : 0);
        arcRadiusEdit_->setText(fmtLinear(a->radiusMm));
        arcOffsetEdit_->setText(fmtLinear(a->centerOffsetMm));
        arcPenetrationEdit_->setText(fmtLinear(a->penetrationMm));
        arcRotateXEdit_->setText(fmtNum(a->rotateXDeg));
        arcReverseAxisCheck_->setChecked(a->reverseAxis);
    }
    suppressLivePreview_ = false;
}

void DrawPartDialog::beginMainTube(ProfileType type) {
    editMode_ = hasCommittedBase_ ? EditMode::EditingBase : EditMode::PendingNewBase;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeBaseType_ = type;

    TubeProfile defaults;
    defaults.type = type;
    defaults.length = 100.0;
    defaults.wallThickness = 2.0;
    switch (type) {
    case ProfileType::Round:
        defaults.outerRadius = 30.0;
        break;
    case ProfileType::Square:
        defaults.width = 60.0;
        defaults.height = 60.0;
        defaults.cornerRadius = 4.0;
        break;
    case ProfileType::Rectangular:
        defaults.width = 60.0;
        defaults.height = 40.0;
        defaults.cornerRadius = 3.0;
        break;
    case ProfileType::Stadium:
        defaults.width = 40.0;
        defaults.height = 20.0;
        defaults.cornerRadius = 10.0;
        break;
    case ProfileType::Ellipse:
        defaults.width = 40.0;
        defaults.height = 20.0;
        defaults.cornerRadius = 0.0;
        break;
    case ProfileType::Angle:
        defaults.width = 50.0;
        defaults.height = 50.0;
        defaults.wallThickness = 5.0;
        break;
    case ProfileType::Channel:
        defaults.width = 80.0;
        defaults.height = 40.0;
        defaults.wallThickness = 5.0;
        break;
    case ProfileType::HotRolledAngle:
        defaults.width = 50.0;
        defaults.height = 50.0;
        defaults.wallThickness = 5.0;
        defaults.cornerRadius = 10.0;
        defaults.tipRadius = 2.0;
        break;
    case ProfileType::HotRolledChannel:
        defaults.width = 80.0;
        defaults.height = 40.0;
        defaults.webThickness = 5.0;  // Web thickness d1 (top horizontal bridge)
        defaults.wallThickness = 5.0; // Flange thickness d2 (side tapered legs)
        defaults.cornerRadius = 10.0; // r1
        defaults.tipRadius = 2.0;     // r2
        defaults.flangeSlope = 0.1;   // fs
        break;
    case ProfileType::FlatSteel:
        defaults.width = 100.0;
        defaults.height = 5.0;
        defaults.wallThickness = 5.0;
        break;
    case ProfileType::HBeam:
        defaults.width = 100.0;
        defaults.height = 100.0;
        defaults.cornerRadius = 5.0;
        defaults.wallThickness = 8.0;
        defaults.webThickness = 8.0;
        break;
    case ProfileType::CSteel:
        defaults.width = 100.0;
        defaults.height = 50.0;
        defaults.cornerRadius = 5.0;
        defaults.wallThickness = 2.0;
        defaults.flangeLength = 45.0;
        break;
    case ProfileType::TSteel:
        defaults.width = 400.0;
        defaults.height = 200.0;
        defaults.cornerRadius = 1.0;
        defaults.webThickness = 18.0; // Vertical stem d1
        defaults.wallThickness = 28.0; // Top flange d2
        break;
    }

    populateMainTubeFields(defaults);
    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(1);
    resetParaScrollToTop();
    applyBtn_->setVisible(true);
    applyBtn_->setEnabled(true);
    refreshDiagram();
    refreshLivePreview();
}

void DrawPartDialog::beginBranchHole(BranchShapeKind shape) {
    if (!hasCommittedBase_) return;
    if (shape == BranchShapeKind::NestedHole) {
        beginNestedHoles();
        return;
    }
    editMode_ = EditMode::PendingNewFeature;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeFeatureKind_ = SmartFeatureKind::BranchHole;
    activeBranchShape_ = shape;
    activeNestedHoles_.clear();

    SmartBranchHole defaults;
    defaults.shape = shape;
    defaults.extrudeFromCenter = true;
    defaults.globalXYArray = true;
    defaults.throughAll = false;
    defaults.extrusionLengthMm = std::max(50.0, committedSpec_.profile.height);
    defaults.arrayOffsetXMm = 30.0;
    defaults.arrayCountX = 1;
    defaults.arrayOffsetYMm = 30.0;
    defaults.arrayCountY = 2;
    defaults.xMm = std::max(10.0, committedSpec_.profile.length * 0.5);
    if (shape == BranchShapeKind::Circle) {
        defaults.diameterMm = 10.0;
    } else if (shape == BranchShapeKind::RegularPolygon) {
        defaults.diameterMm = 18.0;
        defaults.polygonSides = 6;
        defaults.polygonRotationDeg = 0.0;
    } else if (shape == BranchShapeKind::Rectangle) {
        defaults.cornerRadiusMm = 2.0;
        defaults.widthMm = 20.0;
        defaults.heightMm = 20.0;
    } else {
        defaults.widthMm = 20.0;
        defaults.heightMm = 10.0;
    }
    SmartDrawFeature feat;
    feat.data = defaults;
    populateFeatureFields(feat);

    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(2);
    resetParaScrollToTop();
    applyBtn_->setVisible(true);
    applyBtn_->setEnabled(true);
    refreshDiagram();
    refreshLivePreview();
}

void DrawPartDialog::beginNestedHoles() {
    if (!hasCommittedBase_) return;
    CreateNestedHolesDialog nestedDlg(
        {}, this, activeUnitMode(),
        isRadiusExpression() ? CircleExpressionMode::Radius : CircleExpressionMode::Diameter);
    nestedDlg.move(mapToGlobal(QPoint((width() - nestedDlg.width()) / 2,
                                      (height() - nestedDlg.height()) / 2)));
    if (nestedDlg.exec() != QDialog::Accepted) {
        return;
    }
    editMode_ = EditMode::PendingNewFeature;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    beginNestedHolesWithItems(nestedDlg.holes());
}

void DrawPartDialog::editActiveNestedHoles() {
    if (!hasCommittedBase_) return;
    CreateNestedHolesDialog nestedDlg(
        activeNestedHoles_, this, activeUnitMode(),
        isRadiusExpression() ? CircleExpressionMode::Radius : CircleExpressionMode::Diameter);
    nestedDlg.move(mapToGlobal(QPoint((width() - nestedDlg.width()) / 2,
                                      (height() - nestedDlg.height()) / 2)));
    if (nestedDlg.exec() != QDialog::Accepted) {
        return;
    }
    beginNestedHolesWithItems(nestedDlg.holes());
}

void DrawPartDialog::beginNestedHolesWithItems(const std::vector<SmartNestedHoleItem> &items) {
    if (!hasCommittedBase_ || items.empty()) return;
    const bool preservingExisting =
        (editMode_ == EditMode::EditingFeature &&
         editingFeatureIndex_ >= 0 &&
         editingFeatureIndex_ < static_cast<int>(committedSpec_.smartFeatures.size()) &&
         std::holds_alternative<SmartBranchHole>(committedSpec_.smartFeatures[editingFeatureIndex_].data));
    const bool preservingPending =
        (editMode_ == EditMode::PendingNewFeature &&
         activeFeatureKind_ == SmartFeatureKind::BranchHole &&
         activeBranchShape_ == BranchShapeKind::NestedHole);
    if (!preservingExisting) {
        editMode_ = EditMode::PendingNewFeature;
        editingFeatureIndex_ = -1;
        contextFeatureIndex_ = -1;
    }

    SmartBranchHole defaults;
    if (preservingExisting) {
        defaults = std::get<SmartBranchHole>(committedSpec_.smartFeatures[editingFeatureIndex_].data);
    } else if (preservingPending) {
        SmartDrawFeature curFeat;
        if (parseActiveFeature(curFeat, nullptr) && std::holds_alternative<SmartBranchHole>(curFeat.data)) {
            defaults = std::get<SmartBranchHole>(curFeat.data);
        } else {
            defaults.extrudeFromCenter = true;
            defaults.globalXYArray = true;
            defaults.throughAll = false;
            defaults.extrusionLengthMm = std::max(50.0, committedSpec_.profile.height);
            defaults.xMm = std::max(10.0, committedSpec_.profile.length * 0.5);
            defaults.arrayOffsetXMm = 30.0;
            defaults.arrayCountX = 1;
            defaults.arrayOffsetYMm = 30.0;
            defaults.arrayCountY = 2;
        }
    } else {
        defaults.extrudeFromCenter = true;
        defaults.globalXYArray = true;
        defaults.throughAll = false;
        defaults.extrusionLengthMm = std::max(50.0, committedSpec_.profile.height);
        defaults.xMm = std::max(10.0, committedSpec_.profile.length * 0.5);
        defaults.arrayOffsetXMm = 30.0;
        defaults.arrayCountX = 1;
        defaults.arrayOffsetYMm = 30.0;
        defaults.arrayCountY = 2;
    }
    activeFeatureKind_ = SmartFeatureKind::BranchHole;
    activeBranchShape_ = BranchShapeKind::NestedHole;
    activeNestedHoles_ = items;
    defaults.shape = BranchShapeKind::NestedHole;
    defaults.nestedHoles = items;
    SmartDrawFeature feat;
    feat.data = defaults;
    populateFeatureFields(feat);

    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(2);
    resetParaScrollToTop();
    applyBtn_->setVisible(true);
    applyBtn_->setEnabled(true);
    refreshDiagram();
    refreshLivePreview();
}

void DrawPartDialog::beginVGroove(VGrooveKind kind) {
    if (!hasCommittedBase_) return;
    editMode_ = EditMode::PendingNewFeature;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeFeatureKind_ = SmartFeatureKind::SharpVGroove;
    activeVGrooveKind_ = kind;

    SmartSharpVGroove defaults;
    defaults.grooveKind = kind;
    defaults.xMm = std::max(10.0, committedSpec_.profile.length * 0.5);
    defaults.axialPitchMm = 30.0;
    if (kind == VGrooveKind::CutBottom) {
        defaults.bottomCut = true;
        defaults.bottomClearanceMm = std::max(0.5, committedSpec_.profile.wallThickness);
    } else if (kind == VGrooveKind::BottomReleaseHole) {
        defaults.bottomClearanceMm = 2.0;
    }
    SmartDrawFeature feat;
    feat.data = defaults;
    populateFeatureFields(feat);

    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(3);
    resetParaScrollToTop();
    applyBtn_->setVisible(true);
    applyBtn_->setEnabled(true);
    refreshDiagram();
    refreshLivePreview();
}

void DrawPartDialog::beginPlaneCut() {
    if (!hasCommittedBase_) return;
    editMode_ = EditMode::PendingNewFeature;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeFeatureKind_ = SmartFeatureKind::PlaneCut;

    SmartPlaneCut defaults;
    defaults.xMm = 0.0;
    defaults.yMm = 0.0;
    defaults.zMm = 0.0;
    defaults.rxDeg = 0.0;
    defaults.ryDeg = 0.0;
    defaults.rzDeg = 0.0;
    defaults.cutLeftSide = false;
    SmartDrawFeature feat;
    feat.data = defaults;
    populateFeatureFields(feat);

    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(4);
    resetParaScrollToTop();
    applyBtn_->setVisible(true);
    applyBtn_->setEnabled(true);
    refreshDiagram();
    refreshLivePreview();
}

void DrawPartDialog::beginArcEnd() {
    if (!hasCommittedBase_) return;
    editMode_ = EditMode::PendingNewFeature;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeFeatureKind_ = SmartFeatureKind::ArcEnd;

    SmartArcEnd defaults;
    defaults.crownCutMode = true;
    defaults.rightEnd = false;
    defaults.centerOffsetMm = 5.0;
    defaults.penetrationMm = std::min(30.0, std::max(5.0, committedSpec_.profile.length * 0.3));
    defaults.radiusMm = 20.0;
    defaults.rotateXDeg = 0.0;
    defaults.reverseAxis = false;
    SmartDrawFeature feat;
    feat.data = defaults;
    populateFeatureFields(feat);

    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(5);
    resetParaScrollToTop();
    applyBtn_->setVisible(true);
    applyBtn_->setEnabled(true);
    refreshDiagram();
    refreshLivePreview();
}

bool DrawPartDialog::parseMainTubeProfile(TubeProfile &outProfile, QString *error) const {
    TubeProfile p;
    p.type = activeBaseType_;

    double len = 0.0;
    if (!parseLinearMm(baseLengthEdit_, len) || len <= 0.0 || len > 12000.0) {
        if (error) *error = "Tube length must be in (0, 12000] mm.";
        return false;
    }
    p.length = len;

    if (activeBaseType_ == ProfileType::FlatSteel) {
        double w = 0.0, h = 0.0;
        if (!parseLinearMm(baseWidthEdit_, w) || w <= 0.0 ||
            !parseLinearMm(baseHeightEdit_, h) || h <= 0.0) {
            if (error) *error = "Flat steel width and height must be positive.";
            return false;
        }
        p.width = w;
        p.height = h;
        p.wallThickness = h;
        outProfile = p;
        return true;
    }

    double wall = 0.0;
    if (!parseLinearMm(baseWallEdit_, wall) || wall <= 0.0) {
        if (error) *error = "Wall thickness must be positive.";
        return false;
    }
    p.wallThickness = wall;

    if (activeBaseType_ == ProfileType::Round) {
        double d = 0.0;
        if (!parseLinearMm(baseDiameterEdit_, d) || d <= 0.0) {
            if (error) *error = isRadiusExpression() ? "Radius must be positive." : "Diameter must be positive.";
            return false;
        }
        p.outerRadius = isRadiusExpression() ? d : (d * 0.5);
    } else if (activeBaseType_ == ProfileType::Square) {
        double w = 0.0, cr = 0.0;
        if (!parseLinearMm(baseWidthEdit_, w) || w <= 0.0 ||
            !parseLinearMm(baseRadiusEdit_, cr) || cr < 0.0) {
            if (error) *error = "Square side and corner radius must be valid.";
            return false;
        }
        p.width = w;
        p.height = w;
        p.cornerRadius = cr;
    } else {
        double w = 0.0, h = 0.0;
        if (!parseLinearMm(baseWidthEdit_, w) || w <= 0.0 ||
            !parseLinearMm(baseHeightEdit_, h) || h <= 0.0) {
            if (error) *error = "Width and height must be positive.";
            return false;
        }
        p.width = w;
        p.height = h;

        if (activeBaseType_ == ProfileType::Stadium) {
            if (w <= h) {
                if (error) *error = "Width must exceed height for Waist/Stadium profile.";
                return false;
            }
            p.cornerRadius = h * 0.5;
        } else if (activeBaseType_ == ProfileType::Ellipse) {
            if (w < h) {
                if (error) *error = "Width must be >= height for Ellipse profile.";
                return false;
            }
            p.cornerRadius = 0.0;
        } else if (activeBaseType_ == ProfileType::Rectangular ||
                   activeBaseType_ == ProfileType::HotRolledAngle ||
                   activeBaseType_ == ProfileType::HotRolledChannel ||
                   activeBaseType_ == ProfileType::HBeam ||
                   activeBaseType_ == ProfileType::CSteel ||
                   activeBaseType_ == ProfileType::TSteel) {
            double cr = 0.0;
            if (!parseLinearMm(baseRadiusEdit_, cr) || cr < 0.0) {
                if (error) *error = "Corner / root radius must be non-negative.";
                return false;
            }
            p.cornerRadius = cr;
        } else {
            p.cornerRadius = 0.0;
        }

        if (activeBaseType_ == ProfileType::HotRolledAngle ||
            activeBaseType_ == ProfileType::HotRolledChannel) {
            double r2 = 0.0;
            if (!parseLinearMm(baseTipRadiusEdit_, r2) || r2 < 0.0) {
                if (error) *error = "Tip radius r2 must be non-negative.";
                return false;
            }
            p.tipRadius = r2;
        }
        if (activeBaseType_ == ProfileType::HotRolledChannel) {
            double slope = 0.0;
            if (!parseDoubleField(baseFlangeSlopeEdit_, slope) || slope < 0.0) {
                if (error) *error = "Flange slope must be non-negative.";
                return false;
            }
            p.flangeSlope = slope;
        }
        if (activeBaseType_ == ProfileType::CSteel) {
            double b = 0.0;
            if (!parseLinearMm(baseFlangeLenEdit_, b) || b <= 0.0) {
                if (error) *error = "C steel lip length (b) must be positive.";
                return false;
            }
            p.flangeLength = b;
        }
        if (activeBaseType_ == ProfileType::HotRolledChannel ||
            activeBaseType_ == ProfileType::HBeam ||
            activeBaseType_ == ProfileType::TSteel) {
            double web = 0.0;
            if (!parseLinearMm(baseWebEdit_, web) || web <= 0.0) {
                if (error) *error = "Web / second thickness (d2) must be positive.";
                return false;
            }
            if (activeBaseType_ == ProfileType::TSteel ||
                activeBaseType_ == ProfileType::HotRolledChannel) {
                // TubeKit T steel & Hot-rolled U steel:
                // d1 (wall) = vertical stem / top horizontal web, d2 (web) = flange
                p.webThickness = wall;
                p.wallThickness = web;
            } else {
                p.webThickness = web;
            }
        }
    }

    outProfile = p;
    return true;
}

bool DrawPartDialog::parseActiveFeature(SmartDrawFeature &outFeature, QString *error) const {
    SmartDrawFeature feat;
    if (activeFeatureKind_ == SmartFeatureKind::BranchHole) {
        SmartBranchHole b;
        b.shape = activeBranchShape_;
        b.extrudeFromCenter = true;
        b.globalXYArray = true;
        if (editMode_ == EditMode::EditingFeature &&
            editingFeatureIndex_ >= 0 &&
            editingFeatureIndex_ < static_cast<int>(committedSpec_.smartFeatures.size())) {
            if (const auto *prevB = std::get_if<SmartBranchHole>(&committedSpec_.smartFeatures[editingFeatureIndex_].data)) {
                b.extrudeFromCenter = prevB->extrudeFromCenter;
                b.globalXYArray = prevB->globalXYArray;
            }
        }
        b.isMark = branchMarkCheck_->isChecked();
        b.throughAll = branchThroughAllCheck_->isChecked();
        b.reverseDirection = branchReverseCheck_->isChecked();
        b.reverseCut = branchReverseCutCheck_->isChecked();
        b.arrayEnabled = branchArrayCheck_->isChecked();
        b.arrangeByXY = branchArrangeXYCheck_->isChecked();
        b.arrayCountX = branchArrayCountXSpin_->value();
        b.arrayCountY = branchArrayCountYSpin_->value();
        b.axialCount = branchAxialCountSpin_->value();
        b.rotaryCount = branchRotaryCountSpin_->value();

        if (b.shape == BranchShapeKind::NestedHole) {
            if (activeNestedHoles_.empty()) {
                if (error) *error = "Nested hole requires at least one hole item.";
                return false;
            }
            b.nestedHoles = activeNestedHoles_;
        } else if (b.shape == BranchShapeKind::Circle || b.shape == BranchShapeKind::RegularPolygon) {
            double dVal = 0.0;
            if (!parseLinearMm(branchDiameterEdit_, dVal)) {
                if (error) *error = isRadiusExpression()
                                        ? "Branch radius must be a finite number."
                                        : "Branch diameter must be a finite number.";
                return false;
            }
            b.diameterMm = isRadiusExpression() ? (dVal * 2.0) : dVal;
            if (b.shape == BranchShapeKind::RegularPolygon) {
                b.polygonSides = branchPolySidesSpin_ ? branchPolySidesSpin_->value() : 6;
                if (branchPolyRotEdit_ && !parseDoubleField(branchPolyRotEdit_, b.polygonRotationDeg)) {
                    if (error) *error = "Regular polygon rotation angle must be a finite number.";
                    return false;
                }
            }
        } else {
            if (!parseLinearMm(branchWidthEdit_, b.widthMm) ||
                !parseLinearMm(branchHeightEdit_, b.heightMm)) {
                if (error) *error = "Branch width and height must be finite numbers.";
                return false;
            }
            if (b.shape == BranchShapeKind::Rectangle &&
                !parseLinearMm(branchRadiusEdit_, b.cornerRadiusMm)) {
                if (error) *error = "Branch corner radius must be a finite number.";
                return false;
            }
        }
        if (!b.throughAll && !parseLinearMm(branchDepthEdit_, b.extrusionLengthMm)) {
            if (error) *error = "Extrusion length must be a finite number.";
            return false;
        }
        if (!parseLinearMm(branchXEdit_, b.xMm) ||
            !parseLinearMm(branchYEdit_, b.yMm) ||
            !parseLinearMm(branchZEdit_, b.zMm) ||
            !parseDoubleField(branchRxEdit_, b.rxDeg) ||
            !parseDoubleField(branchRyEdit_, b.ryDeg) ||
            !parseDoubleField(branchRzEdit_, b.rzDeg) ||
            !parseLinearMm(branchArrayOffsetXEdit_, b.arrayOffsetXMm) ||
            !parseLinearMm(branchArrayOffsetYEdit_, b.arrayOffsetYMm) ||
            !parseLinearMm(branchAxialPitchEdit_, b.axialPitchMm) ||
            !parseDoubleField(branchRotaryStepEdit_, b.rotaryStepDeg)) {
            if (error) *error = "Branch position, rotation, and array pitches must be finite numbers.";
            return false;
        }
        feat.data = b;
    } else if (activeFeatureKind_ == SmartFeatureKind::SharpVGroove) {
        SmartSharpVGroove v;
        v.grooveKind = activeVGrooveKind_;
        v.isMark = vgrooveMarkCheck_->isChecked();
        v.useDefaultKFactor = vgrooveDefaultKCheck_->isChecked();
        v.offsetCut = vgrooveOffsetCutCheck_->isChecked();
        v.fmJoint = vgrooveFmJointCheck_->isChecked();
        v.bottomCut = vgrooveBottomCutCheck_->isChecked();
        v.arcReleaseHole = vgrooveArcReleaseCheck_->isChecked();
        v.arrayEnabled = vgrooveArrayCheck_->isChecked();
        v.axialCount = vgrooveAxialCountSpin_->value();

        if (!parseLinearMm(vgrooveXEdit_, v.xMm) ||
            !parseDoubleField(vgrooveAngleEdit_, v.vAngleDeg) ||
            !parseLinearMm(vgrooveBendRadiusEdit_, v.bendRadiusMm) ||
            !parseDoubleField(vgrooveKFactorEdit_, v.bendKFactor) ||
            !parseDoubleField(vgrooveLeftAngleEdit_, v.leftAngleDeg) ||
            !parseDoubleField(vgrooveRightAngleEdit_, v.rightAngleDeg) ||
            !parseLinearMm(vgrooveInnerXEdit_, v.bottomInnerWidthXMm) ||
            !parseLinearMm(vgrooveInnerYEdit_, v.bottomInnerLengthYMm) ||
            !parseLinearMm(vgrooveSideWEdit_, v.bottomSideWidthWMm) ||
            !parseLinearMm(vgrooveSideDEdit_, v.bottomSideDepthDMm) ||
            !parseLinearMm(vgrooveReleaseWEdit_, v.releaseWidthWMm) ||
            !parseLinearMm(vgrooveReleaseHEdit_, v.releaseHeightHMm) ||
            !parseLinearMm(vgrooveChamferREdit_, v.chamferRMm) ||
            !parseLinearMm(vgrooveClearanceEdit_, v.bottomClearanceMm) ||
            !parseDoubleField(vgrooveRotEdit_, v.faceRotationDeg) ||
            !parseLinearMm(vgrooveAxialPitchEdit_, v.axialPitchMm)) {
            if (error) *error = "V-groove parameters must be finite numbers.";
            return false;
        }
        feat.data = v;
    } else if (activeFeatureKind_ == SmartFeatureKind::PlaneCut) {
        SmartPlaneCut p;
        p.cutLeftSide = planeCutLeftCheck_->isChecked();
        // TubeKit cyclic frame: (X_tk, Y_tk, Z_tk) = (Z_cam, X_cam, Y_cam)
        if (!parseLinearMm(planeXEdit_, p.zMm) ||
            !parseLinearMm(planeYEdit_, p.xMm) ||
            !parseLinearMm(planeZEdit_, p.yMm) ||
            !parseDoubleField(planeRxEdit_, p.rzDeg) ||
            !parseDoubleField(planeRyEdit_, p.rxDeg) ||
            !parseDoubleField(planeRzEdit_, p.ryDeg)) {
            if (error) *error = "Cut parameters must be finite numbers.";
            return false;
        }
        feat.data = p;
    } else {
        SmartArcEnd a;
        a.crownCutMode = true;
        if (editMode_ == EditMode::EditingFeature &&
            editingFeatureIndex_ >= 0 &&
            editingFeatureIndex_ < static_cast<int>(committedSpec_.smartFeatures.size())) {
            if (const auto *prevA = std::get_if<SmartArcEnd>(&committedSpec_.smartFeatures[editingFeatureIndex_].data)) {
                a.crownCutMode = prevA->crownCutMode;
            }
        }
        a.rightEnd = (arcRightEndCombo_->currentIndex() == 1);
        a.reverseAxis = arcReverseAxisCheck_->isChecked();
        if (!parseLinearMm(arcRadiusEdit_, a.radiusMm) ||
            !parseLinearMm(arcOffsetEdit_, a.centerOffsetMm) ||
            !parseLinearMm(arcPenetrationEdit_, a.penetrationMm) ||
            !parseDoubleField(arcRotateXEdit_, a.rotateXDeg)) {
            if (error) *error = "Arc tube top parameters must be finite numbers.";
            return false;
        }
        feat.data = a;
    }

    outFeature = feat;
    return true;
}

void DrawPartDialog::refreshDiagram() {
    auto *diag = static_cast<DrawSchematicWidget *>(diagramPreview_);
    if (!diag) return;
    const bool arcRel = vgrooveArcReleaseCheck_ && vgrooveArcReleaseCheck_->isChecked();
    if (editMode_ == EditMode::PendingNewBase || editMode_ == EditMode::EditingBase) {
        diag->setSchematic(DrawSchematicWidget::Mode::BaseSection, activeBaseType_, activeBranchShape_,
                           activeVGrooveKind_, arcRel, activeNestedHoles_);
    } else if (editMode_ == EditMode::PendingNewFeature || editMode_ == EditMode::EditingFeature) {
        switch (activeFeatureKind_) {
        case SmartFeatureKind::BranchHole:
            diag->setSchematic(DrawSchematicWidget::Mode::BranchHole, activeBaseType_, activeBranchShape_,
                               activeVGrooveKind_, arcRel, activeNestedHoles_);
            break;
        case SmartFeatureKind::SharpVGroove:
            diag->setSchematic(DrawSchematicWidget::Mode::VGroove, activeBaseType_, activeBranchShape_,
                               activeVGrooveKind_, arcRel, activeNestedHoles_);
            break;
        case SmartFeatureKind::PlaneCut:
            diag->setSchematic(DrawSchematicWidget::Mode::PlaneCut, activeBaseType_, activeBranchShape_,
                               activeVGrooveKind_, arcRel, activeNestedHoles_);
            break;
        case SmartFeatureKind::ArcEnd:
            diag->setSchematic(DrawSchematicWidget::Mode::ArcEnd, activeBaseType_, activeBranchShape_,
                               activeVGrooveKind_, arcRel, activeNestedHoles_);
            break;
        }
    } else {
        // When no item is actively edited (Idle / after Apply / clicking root), TubeKit shows blank Preview!
        diag->setSchematic(DrawSchematicWidget::Mode::Idle, activeBaseType_, activeBranchShape_,
                           activeVGrooveKind_, arcRel, activeNestedHoles_);
    }
}

void DrawPartDialog::refreshLivePreview() {
    if (!previewViewer_) return;

    if (editMode_ == EditMode::PendingNewBase || editMode_ == EditMode::EditingBase) {
        TubeProfile parsed;
        if (parseMainTubeProfile(parsed, nullptr)) {
            PartDrawSpec previewSpec = hasCommittedBase_ ? committedSpec_ : PartDrawSpec{};
            previewSpec.authoredInSmartDraw = true;
            previewSpec.profile = parsed;
            if (previewSpec.isValid()) {
                previewViewer_->displaySmartDrawPreview(previewSpec, std::nullopt, true);
                return;
            }
        }
        previewViewer_->displaySmartDrawPreview(committedSpec_, std::nullopt, hasCommittedBase_);
        return;
    }

    if (!hasCommittedBase_) {
        previewViewer_->displaySmartDrawPreview(PartDrawSpec{}, std::nullopt, false);
        return;
    }

    if (editMode_ == EditMode::PendingNewFeature) {
        SmartDrawFeature pending;
        if (parseActiveFeature(pending, nullptr) &&
            validateSmartDrawFeature(pending, committedSpec_.profile)) {
            previewViewer_->displaySmartDrawPreview(committedSpec_, pending, true);
        } else {
            previewViewer_->displaySmartDrawPreview(committedSpec_, std::nullopt, true);
        }
        return;
    }

    if (editMode_ == EditMode::EditingFeature &&
        editingFeatureIndex_ >= 0 &&
        editingFeatureIndex_ < static_cast<int>(committedSpec_.smartFeatures.size())) {
        if (committedSpec_.smartFeatures[editingFeatureIndex_].hidden) {
            previewViewer_->displaySmartDrawPreview(committedSpec_, std::nullopt, true);
            return;
        }
        PartDrawSpec baseWithoutEdited = committedSpec_;
        baseWithoutEdited.smartFeatures[editingFeatureIndex_].hidden = true;
        SmartDrawFeature edited;
        if (parseActiveFeature(edited, nullptr) &&
            validateSmartDrawFeature(edited, committedSpec_.profile)) {
            previewViewer_->displaySmartDrawPreview(baseWithoutEdited, edited, true);
        } else {
            previewViewer_->displaySmartDrawPreview(committedSpec_, std::nullopt, true);
        }
        return;
    }

    previewViewer_->displaySmartDrawPreview(committedSpec_, std::nullopt, true);
}

void DrawPartDialog::pushUndoState() {
    undoStack_.push_back({hasCommittedBase_, committedSpec_});
    redoStack_.clear();
}

bool DrawPartDialog::validateCandidateExtraction(const PartDrawSpec &candidate, QString *error) const {
#ifdef LTC_HAS_OCCT
    double seamAngle = 0.0;
    if (isReEditMode_ && !editPartId_.empty()) {
        if (editPartId_ == controller_.layerWorkspace().partId) {
            seamAngle = controller_.doc().seamAngle;
        } else {
            for (const auto &p : controller_.doc().library) {
                if (p.id == editPartId_) {
                    seamAngle = p.seamAngle;
                    break;
                }
            }
        }
    }
    try {
        PartDrawSpec toCheck = candidate;
        toCheck.authoredInSmartDraw = true;
        (void)buildParametricSource(toCheck, seamAngle);
    } catch (const std::exception &e) {
        if (error) *error = QString::fromUtf8(e.what());
        return false;
    }
#else
    (void)candidate;
    (void)error;
#endif
    return true;
}

void DrawPartDialog::onApplyClicked() {
    errorLabel_->clear();

    if (editMode_ == EditMode::PendingNewBase || editMode_ == EditMode::EditingBase) {
        TubeProfile prof;
        QString parseErr;
        if (!parseMainTubeProfile(prof, &parseErr)) {
            errorLabel_->setText(parseErr);
            return;
        }
        PartDrawSpec candidate = hasCommittedBase_ ? committedSpec_ : PartDrawSpec{};
        candidate.authoredInSmartDraw = true;
        candidate.profile = prof;
        if (!candidate.isValid()) {
            errorLabel_->setText("Invalid base dimensions, corner radius, or wall thickness.");
            return;
        }
#ifdef LTC_HAS_OCCT
        std::string occtErr;
        if (OcctPartBuilder::buildSolidShape(candidate, occtErr).IsNull()) {
            errorLabel_->setText(QString::fromStdString(occtErr.empty() ? "Invalid base geometry." : occtErr));
            return;
        }
#endif
        QString extractErr;
        if (!validateCandidateExtraction(candidate, &extractErr)) {
            errorLabel_->setText(extractErr.isEmpty() ? "Invalid base CAM extraction." : extractErr);
            return;
        }
        pushUndoState();
        hasCommittedBase_ = true;
        committedSpec_ = std::move(candidate);
        editMode_ = EditMode::None;
        editingFeatureIndex_ = -1;
        contextFeatureIndex_ = -1;
        activeNestedHoles_.clear();
        paraTitle_->setText("  Para");
        setParaPage(0);
        applyBtn_->setEnabled(false);
        applyBtn_->setVisible(false);
        rebuildResourceTree();
        updateRibbonState();
        refreshDiagram();
        refreshLivePreview();
        return;
    }

    if (editMode_ == EditMode::PendingNewFeature || editMode_ == EditMode::EditingFeature) {
        if (!hasCommittedBase_) return;
        SmartDrawFeature feat;
        QString parseErr;
        if (!parseActiveFeature(feat, &parseErr)) {
            errorLabel_->setText(parseErr);
            return;
        }
        std::string valErr;
        if (!validateSmartDrawFeature(feat, committedSpec_.profile, &valErr)) {
            errorLabel_->setText(QString::fromStdString(valErr));
            return;
        }

        PartDrawSpec candidate = committedSpec_;
        if (editMode_ == EditMode::PendingNewFeature) {
            feat.id = "feat-" + std::to_string(nextFeatureSeq_++);
            feat.name = defaultSmartFeatureName(feat.data);
            feat.hidden = false;
            candidate.smartFeatures.push_back(feat);
        } else {
            if (editingFeatureIndex_ < 0 ||
                editingFeatureIndex_ >= static_cast<int>(candidate.smartFeatures.size())) {
                return;
            }
            const auto &prev = candidate.smartFeatures[editingFeatureIndex_];
            feat.id = prev.id;
            feat.hidden = prev.hidden;
            const std::string baseDefault = defaultSmartFeatureName(feat.data);
            const std::string prevDefault = defaultSmartFeatureName(prev.data);
            if (prev.name == prevDefault + "-Copy") {
                feat.name = baseDefault + "-Copy";
            } else if (prev.name == prevDefault + " (Copy)") {
                feat.name = baseDefault + " (Copy)";
            } else {
                feat.name = baseDefault;
            }
            candidate.smartFeatures[editingFeatureIndex_] = feat;
        }

        if (!candidate.isValid()) {
            errorLabel_->setText("Feature exceeds total instance budget (256) or invalid specification.");
            return;
        }
#ifdef LTC_HAS_OCCT
        std::string occtErr;
        if (OcctPartBuilder::buildSmartFeatureCutter(feat, candidate.profile, occtErr).IsNull()) {
            errorLabel_->setText(QString::fromStdString(occtErr.empty() ? "Invalid feature cutter." : occtErr));
            return;
        }
        if (OcctPartBuilder::buildSolidShape(candidate, occtErr).IsNull()) {
            errorLabel_->setText(QString::fromStdString(occtErr.empty() ? "Invalid part geometry after cut." : occtErr));
            return;
        }
#endif
        QString extractErr;
        if (!validateCandidateExtraction(candidate, &extractErr)) {
            errorLabel_->setText(extractErr.isEmpty() ? "Invalid CAM topology after cut." : extractErr);
            return;
        }
        pushUndoState();
        committedSpec_ = std::move(candidate);
        editMode_ = EditMode::None;
        editingFeatureIndex_ = -1;
        contextFeatureIndex_ = -1;
        activeNestedHoles_.clear();
        paraTitle_->setText("  Para");
        setParaPage(0);
        applyBtn_->setEnabled(false);
        applyBtn_->setVisible(false);
        rebuildResourceTree();
        updateRibbonState();
        refreshDiagram();
        refreshLivePreview();
    }
}

void DrawPartDialog::onConfirmClicked() {
    if (!hasCommittedBase_) return;
    errorLabel_->clear();

    // Ignore any unapplied pending preview and commit ONLY committedSpec_!
    PartDrawSpec toCommit = committedSpec_;
    toCommit.authoredInSmartDraw = true;

    QString ctrlErr;
    const bool ok = isReEditMode_
        ? controller_.updateSmartDrawnPart(editPartId_, toCommit, &ctrlErr)
        : controller_.createSmartDrawnPart(toCommit, &ctrlErr);

    if (!ok) {
        errorLabel_->setText(ctrlErr.isEmpty() ? "Failed to commit Smart Draw part." : ctrlErr);
        return;
    }
    accept();
}

void DrawPartDialog::onQatNewClicked() {
    if (hasCommittedBase_) {
        const auto ans = QMessageBox::question(
            this,
            QStringLiteral("EmpowerTubekit"),
            QStringLiteral("Do you want to save the modifications to 'Part1'?"),
            QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
            QMessageBox::Yes);
        if (ans == QMessageBox::Cancel) {
            return;
        }
        if (ans == QMessageBox::Yes) {
            const QString defName = descriptiveTubeTitle(committedSpec_.profile) + ".modelpart";
            const QString path = QFileDialog::getSaveFileName(
                this,
                "Save",
                defName,
                "Model Part (*.modelpart);;Smart Draw (*.eedf)");
            if (path.isEmpty()) {
                return;
            }
            QString err;
            if (!saveEedfFile(path, &err)) {
                errorLabel_->setText(err);
                return;
            }
        }
    }
    editorNew();
}

void DrawPartDialog::editorNew() {
    if (!hasCommittedBase_ && committedSpec_.smartFeatures.empty() && editMode_ == EditMode::None) {
        return;
    }
    pushUndoState();
    hasCommittedBase_ = false;
    committedSpec_ = PartDrawSpec{};
    committedSpec_.authoredInSmartDraw = true;
    editMode_ = EditMode::None;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeNestedHoles_.clear();
    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(0);
    applyBtn_->setEnabled(false);
    applyBtn_->setVisible(false);
    rebuildResourceTree();
    updateRibbonState();
    refreshDiagram();
    refreshLivePreview();
}

bool DrawPartDialog::saveEedfFile(const QString &filePath, QString *error) const {
    if (!hasCommittedBase_) {
        if (error) *error = "Commit a Main tube before saving.";
        return false;
    }
    QString target = filePath.trimmed();
    if (target.isEmpty()) {
        if (error) *error = "Empty file path.";
        return false;
    }
    if (!target.endsWith(".modelpart", Qt::CaseInsensitive) &&
        !target.endsWith(".eedf", Qt::CaseInsensitive)) {
        target += ".modelpart";
    }
    const std::string payload = io::writeSmartDrawEedf(committedSpec_);
    QSaveFile out(target);
    if (!out.open(QIODevice::WriteOnly)) {
        if (error) *error = "Cannot open file for writing.";
        return false;
    }
    if (out.write(payload.data(), static_cast<qint64>(payload.size())) != static_cast<qint64>(payload.size()) ||
        !out.commit()) {
        if (error) *error = "Failed to commit file.";
        return false;
    }
    return true;
}

bool DrawPartDialog::loadEedfFile(const QString &filePath, QString *error) {
    QFile in(filePath);
    if (!in.open(QIODevice::ReadOnly)) {
        if (error) *error = "Cannot open file.";
        return false;
    }
    const QByteArray bytes = in.readAll();
    PartDrawSpec loaded;
    std::string decodeErr;
    if (!io::readSmartDrawEedf(bytes.toStdString(), &loaded, &decodeErr)) {
        if (error) *error = QString::fromStdString(decodeErr.empty() ? "Invalid model part file." : decodeErr);
        return false;
    }
#ifdef LTC_HAS_OCCT
    std::string occtErr;
    if (OcctPartBuilder::buildSolidShape(loaded, occtErr).IsNull()) {
        if (error) *error = QString::fromStdString(occtErr.empty() ? "Invalid model part geometry." : occtErr);
        return false;
    }
#endif
    QString extractErr;
    if (!validateCandidateExtraction(loaded, &extractErr)) {
        if (error) *error = extractErr.isEmpty() ? "Invalid model part CAM topology." : extractErr;
        return false;
    }
    pushUndoState();
    hasCommittedBase_ = true;
    committedSpec_ = std::move(loaded);
    committedSpec_.authoredInSmartDraw = true;
    activeBaseType_ = committedSpec_.profile.type;
    nextFeatureSeq_ = std::max(nextFeatureSeq_, static_cast<int>(committedSpec_.smartFeatures.size()) + 1);
    editMode_ = EditMode::None;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeNestedHoles_.clear();
    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(0);
    applyBtn_->setEnabled(false);
    applyBtn_->setVisible(false);
    rebuildResourceTree();
    updateRibbonState();
    refreshDiagram();
    refreshLivePreview();
    return true;
}

void DrawPartDialog::onQatOpenClicked() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        "Open",
        QString(),
        "TubeKit Model Part (*.modelpart *.eedf);;Model Part (*.modelpart);;Smart Draw (*.eedf)");
    if (path.isEmpty()) return;
    QString err;
    if (!loadEedfFile(path, &err)) {
        errorLabel_->setText(err);
    }
}

void DrawPartDialog::onQatSaveClicked() {
    if (!hasCommittedBase_) return;
    const QString defName = descriptiveTubeTitle(committedSpec_.profile) + ".modelpart";
    const QString path = QFileDialog::getSaveFileName(
        this,
        "Save",
        defName,
        "Model Part (*.modelpart);;Smart Draw (*.eedf)");
    if (path.isEmpty()) return;
    QString err;
    if (!saveEedfFile(path, &err)) {
        errorLabel_->setText(err);
    }
}

bool DrawPartDialog::selectTreeFeature(int featureIndex) {
    if (!hasCommittedBase_) return false;
    QTreeWidgetItem *root = resourceTree_->topLevelItem(0);
    if (!root) return false;

    if (featureIndex == -1) {
        if (root->childCount() < 1) return false;
        {
            const QSignalBlocker block(resourceTree_);
            resourceTree_->setCurrentItem(root->child(0));
        }
        editMode_ = EditMode::EditingBase;
        editingFeatureIndex_ = -1;
        contextFeatureIndex_ = -1;
        activeNestedHoles_.clear();
        populateMainTubeFields(committedSpec_.profile);
        errorLabel_->clear();
        paraTitle_->setText("  Para");
        setParaPage(1);
        resetParaScrollToTop();
        applyBtn_->setVisible(true);
        applyBtn_->setEnabled(true);
        refreshDiagram();
        refreshLivePreview();
        return true;
    }

    if (featureIndex < 0 || featureIndex >= static_cast<int>(committedSpec_.smartFeatures.size())) {
        return false;
    }
    if (root->childCount() <= featureIndex + 1) return false;
    {
        const QSignalBlocker block(resourceTree_);
        resourceTree_->setCurrentItem(root->child(featureIndex + 1));
    }

    editMode_ = EditMode::EditingFeature;
    editingFeatureIndex_ = featureIndex;
    contextFeatureIndex_ = featureIndex;
    const auto &feat = committedSpec_.smartFeatures[featureIndex];
    populateFeatureFields(feat);
    errorLabel_->clear();
    paraTitle_->setText("  Para");

    switch (feat.kind()) {
    case SmartFeatureKind::BranchHole: setParaPage(2); break;
    case SmartFeatureKind::SharpVGroove: setParaPage(3); break;
    case SmartFeatureKind::PlaneCut: setParaPage(4); break;
    case SmartFeatureKind::ArcEnd: setParaPage(5); break;
    }
    resetParaScrollToTop();
    applyBtn_->setVisible(true);
    applyBtn_->setEnabled(true);
    treeToggleHideAction_->setText(feat.hidden ? "Display feature" : "Hidden feature");
    refreshDiagram();
    refreshLivePreview();
    return true;
}

void DrawPartDialog::onTreeItemClicked(QTreeWidgetItem *item, int) {
    if (!item) return;
    const int tag = item->data(0, Qt::UserRole).toInt();
    if (tag == -2) {
        editMode_ = EditMode::None;
        editingFeatureIndex_ = -1;
        contextFeatureIndex_ = -1;
        activeNestedHoles_.clear();
        paraTitle_->setText("  Para");
        setParaPage(0);
        applyBtn_->setEnabled(false);
        applyBtn_->setVisible(false);
        refreshDiagram();
        refreshLivePreview();
    } else if (tag == -1) {
        selectTreeFeature(-1);
    } else if (tag <= -100) {
        const int featIdx = -(tag + 100);
        if (selectTreeFeature(featIdx)) {
            editActiveNestedHoles();
        }
    } else if (tag >= 0) {
        selectTreeFeature(tag);
    }
}

void DrawPartDialog::onTreeContextMenu(const QPoint &pos) {
    QTreeWidgetItem *item = resourceTree_->itemAt(pos);
    if (!item) return;
    int tag = item->data(0, Qt::UserRole).toInt();
    if (tag <= -100) {
        tag = -(tag + 100);
    }
    if (tag < 0 || tag >= static_cast<int>(committedSpec_.smartFeatures.size())) {
        return;
    }
    selectTreeFeature(tag);
    contextFeatureIndex_ = tag;
    treeToggleHideAction_->setText(
        committedSpec_.smartFeatures[tag].hidden ? "Display feature" : "Hidden feature");
    treeContextMenu_->popup(resourceTree_->viewport()->mapToGlobal(pos));
}

int DrawPartDialog::resolveTargetFeatureIndex() const {
    if (contextFeatureIndex_ >= 0 &&
        contextFeatureIndex_ < static_cast<int>(committedSpec_.smartFeatures.size())) {
        return contextFeatureIndex_;
    }
    if (editingFeatureIndex_ >= 0 &&
        editingFeatureIndex_ < static_cast<int>(committedSpec_.smartFeatures.size())) {
        return editingFeatureIndex_;
    }
    if (QTreeWidgetItem *cur = resourceTree_->currentItem()) {
        int tag = cur->data(0, Qt::UserRole).toInt();
        if (tag <= -100) tag = -(tag + 100);
        if (tag >= 0 && tag < static_cast<int>(committedSpec_.smartFeatures.size())) {
            return tag;
        }
    }
    return -1;
}

bool DrawPartDialog::copyFeatureAt(int featureIndex) {
    if (!hasCommittedBase_ || featureIndex < 0 ||
        featureIndex >= static_cast<int>(committedSpec_.smartFeatures.size())) {
        return false;
    }
    PartDrawSpec candidate = committedSpec_;
    SmartDrawFeature copy = candidate.smartFeatures[featureIndex];
    copy.id = "feat-" + std::to_string(nextFeatureSeq_++);
    copy.name = defaultSmartFeatureName(copy.data) + "-Copy";
    candidate.smartFeatures.insert(candidate.smartFeatures.begin() + featureIndex + 1, copy);

    if (!candidate.isValid()) {
        errorLabel_->setText("Copying feature would exceed total instance limit (256).");
        return false;
    }
#ifdef LTC_HAS_OCCT
    std::string occtErr;
    if (OcctPartBuilder::buildSolidShape(candidate, occtErr).IsNull()) {
        errorLabel_->setText(QString::fromStdString(occtErr.empty() ? "Invalid geometry after copy." : occtErr));
        return false;
    }
#endif
    QString extractErr;
    if (!validateCandidateExtraction(candidate, &extractErr)) {
        errorLabel_->setText(extractErr.isEmpty() ? "Invalid CAM topology after copy." : extractErr);
        return false;
    }
    pushUndoState();
    committedSpec_ = std::move(candidate);
    editMode_ = EditMode::None;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeNestedHoles_.clear();
    errorLabel_->clear();
    setParaPage(0);
    applyBtn_->setEnabled(false);
    applyBtn_->setVisible(false);
    rebuildResourceTree();
    updateRibbonState();
    refreshDiagram();
    refreshLivePreview();
    return true;
}

bool DrawPartDialog::deleteFeatureAt(int featureIndex) {
    if (!hasCommittedBase_ || featureIndex < 0 ||
        featureIndex >= static_cast<int>(committedSpec_.smartFeatures.size())) {
        return false;
    }
    PartDrawSpec candidate = committedSpec_;
    candidate.smartFeatures.erase(candidate.smartFeatures.begin() + featureIndex);
    if (!candidate.isValid()) return false;
#ifdef LTC_HAS_OCCT
    std::string occtErr;
    if (OcctPartBuilder::buildSolidShape(candidate, occtErr).IsNull()) {
        errorLabel_->setText(QString::fromStdString(occtErr.empty() ? "Invalid geometry after delete." : occtErr));
        return false;
    }
#endif
    QString extractErr;
    if (!validateCandidateExtraction(candidate, &extractErr)) {
        errorLabel_->setText(extractErr.isEmpty() ? "Invalid CAM topology after delete." : extractErr);
        return false;
    }
    pushUndoState();
    committedSpec_ = std::move(candidate);
    editMode_ = EditMode::None;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeNestedHoles_.clear();
    errorLabel_->clear();
    setParaPage(0);
    applyBtn_->setEnabled(false);
    applyBtn_->setVisible(false);
    rebuildResourceTree();
    updateRibbonState();
    refreshDiagram();
    refreshLivePreview();
    return true;
}

bool DrawPartDialog::toggleHideFeatureAt(int featureIndex) {
    if (!hasCommittedBase_ || featureIndex < 0 ||
        featureIndex >= static_cast<int>(committedSpec_.smartFeatures.size())) {
        return false;
    }
    PartDrawSpec candidate = committedSpec_;
    candidate.smartFeatures[featureIndex].hidden = !candidate.smartFeatures[featureIndex].hidden;
    if (!candidate.isValid()) return false;
#ifdef LTC_HAS_OCCT
    std::string occtErr;
    if (OcctPartBuilder::buildSolidShape(candidate, occtErr).IsNull()) {
        errorLabel_->setText(QString::fromStdString(occtErr.empty() ? "Invalid geometry after show/hide." : occtErr));
        return false;
    }
#endif
    QString extractErr;
    if (!validateCandidateExtraction(candidate, &extractErr)) {
        errorLabel_->setText(extractErr.isEmpty() ? "Invalid CAM topology after show/hide." : extractErr);
        return false;
    }
    pushUndoState();
    committedSpec_ = std::move(candidate);
    editMode_ = EditMode::None;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeNestedHoles_.clear();
    errorLabel_->clear();
    setParaPage(0);
    applyBtn_->setEnabled(false);
    applyBtn_->setVisible(false);
    rebuildResourceTree();
    updateRibbonState();
    refreshDiagram();
    refreshLivePreview();
    return true;
}

void DrawPartDialog::editorUndo() {
    if (undoStack_.empty()) return;
    redoStack_.push_back({hasCommittedBase_, committedSpec_});
    EditorState prev = std::move(undoStack_.back());
    undoStack_.pop_back();

    hasCommittedBase_ = prev.hasBase;
    committedSpec_ = std::move(prev.spec);
    if (hasCommittedBase_) activeBaseType_ = committedSpec_.profile.type;

    editMode_ = EditMode::None;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeNestedHoles_.clear();
    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(0);
    applyBtn_->setEnabled(false);
    applyBtn_->setVisible(false);
    rebuildResourceTree();
    updateRibbonState();
    refreshDiagram();
    refreshLivePreview();
}

void DrawPartDialog::editorRedo() {
    if (redoStack_.empty()) return;
    undoStack_.push_back({hasCommittedBase_, committedSpec_});
    EditorState next = std::move(redoStack_.back());
    redoStack_.pop_back();

    hasCommittedBase_ = next.hasBase;
    committedSpec_ = std::move(next.spec);
    if (hasCommittedBase_) activeBaseType_ = committedSpec_.profile.type;

    editMode_ = EditMode::None;
    editingFeatureIndex_ = -1;
    contextFeatureIndex_ = -1;
    activeNestedHoles_.clear();
    errorLabel_->clear();
    paraTitle_->setText("  Para");
    setParaPage(0);
    applyBtn_->setEnabled(false);
    applyBtn_->setVisible(false);
    rebuildResourceTree();
    updateRibbonState();
    refreshDiagram();
    refreshLivePreview();
}

} // namespace ltc
