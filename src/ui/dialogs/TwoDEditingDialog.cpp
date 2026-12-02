#include "TwoDEditingDialog.h"
#include "../DocumentController.h"
#include "../TubeViewerWidget.h"
#include <core/tolerances.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <import/DxfImportStage.h>
#include <pipeline/SourceGeometry.h>
#include <wrapping/DxfWrapStage.h>

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QShowEvent>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <algorithm>
#include <cmath>
#include <limits>

namespace ltc {
namespace {

struct TwoDBounds {
    double minX = std::numeric_limits<double>::infinity();
    double maxX = -std::numeric_limits<double>::infinity();
    double minY = std::numeric_limits<double>::infinity();
    double maxY = -std::numeric_limits<double>::infinity();

    void include(Vec2 p) {
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
    }
    bool valid() const { return minX <= maxX && minY <= maxY; }
    double width() const { return valid() ? (maxX - minX) : 0.0; }
    double height() const { return valid() ? (maxY - minY) : 0.0; }
    Vec2 center() const { return {0.5 * (minX + maxX), 0.5 * (minY + maxY)}; }
};

Vec2 evalPrim(const CamTwoDPrimitive &pr, double t) {
    if (t <= 0.0) return pr.start;
    if (t >= 1.0) return pr.end;
    if (!pr.isArc) {
        return {pr.start.x + (pr.end.x - pr.start.x) * t,
                pr.start.y + (pr.end.y - pr.start.y) * t};
    }
    const double ang = (pr.sweepDeg * t) * M_PI / 180.0;
    const Vec2 v = pr.start - pr.center;
    return {pr.center.x + v.x * std::cos(ang) - v.y * std::sin(ang),
            pr.center.y + v.x * std::sin(ang) + v.y * std::cos(ang)};
}

TwoDBounds contourBounds(const CamTwoDContour &c) {
    TwoDBounds b;
    for (const auto &pr : c.primitives) {
        const int n = pr.isArc ? 36 : 2;
        for (int i = 0; i <= n; ++i) {
            b.include(evalPrim(pr, static_cast<double>(i) / static_cast<double>(n)));
        }
    }
    return b;
}

double distToContour(const CamTwoDContour &c, Vec2 pt) {
    double best = 1e30;
    for (const auto &pr : c.primitives) {
        const int n = pr.isArc ? 32 : 1;
        Vec2 prev = pr.start;
        for (int i = 1; i <= n; ++i) {
            const Vec2 cur = evalPrim(pr, static_cast<double>(i) / static_cast<double>(n));
            const Vec2 d = cur - prev;
            const double len2 = d.x * d.x + d.y * d.y;
            double t = len2 > 1e-12 ? ((pt.x - prev.x) * d.x + (pt.y - prev.y) * d.y) / len2 : 0.0;
            t = std::clamp(t, 0.0, 1.0);
            const Vec2 proj{prev.x + d.x * t, prev.y + d.y * t};
            best = std::min(best, std::hypot(pt.x - proj.x, pt.y - proj.y));
            prev = cur;
        }
    }
    return best;
}

double parseDbl(const QLineEdit *ed, double defVal) {
    if (!ed) return defVal;
    bool ok = false;
    const double v = QLocale::c().toDouble(ed->text().trimmed(), &ok);
    return (ok && std::isfinite(v)) ? v : defVal;
}

QIcon makeTwoDToolIcon(const char *kind) {
    QPixmap pm(22, 22);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QString k = QString::fromLatin1(kind);
    if (k == "display") {
        p.setPen(QPen(QColor("#334155"), 1.6));
        p.setBrush(QColor("#e0f2fe"));
        QPainterPath eye;
        eye.moveTo(2, 11);
        eye.quadTo(11, 3, 20, 11);
        eye.quadTo(11, 19, 2, 11);
        p.drawPath(eye);
        p.setBrush(QColor("#0284c7"));
        p.drawEllipse(QPointF(11, 11), 3.0, 3.0);
    } else if (k == "measure") {
        p.setPen(QPen(QColor("#b45309"), 1.4));
        p.setBrush(QColor("#fde68a"));
        p.drawRect(QRectF(2, 7, 18, 8));
        for (int tx : {5, 9, 13, 17}) p.drawLine(tx, 7, tx, tx == 9 || tx == 17 ? 12 : 10);
    } else if (k == "line") {
        p.setPen(QPen(QColor("#1d4ed8"), 1.9));
        p.drawLine(4, 17, 18, 5);
        p.setBrush(QColor("#1d4ed8"));
        p.drawEllipse(QPointF(4, 17), 2.0, 2.0);
        p.drawEllipse(QPointF(18, 5), 2.0, 2.0);
    } else if (k == "rect") {
        p.setPen(QPen(QColor("#1e293b"), 1.7));
        p.drawRect(QRectF(3, 5, 16, 12));
    } else if (k == "circle") {
        p.setPen(QPen(QColor("#0f172a"), 1.7));
        p.drawEllipse(QRectF(3, 3, 16, 16));
        p.setPen(QPen(QColor("#2563eb"), 1.4));
        p.drawLine(11, 11, 17, 6);
    } else if (k == "pline") {
        p.setPen(QPen(QColor("#1d4ed8"), 1.8));
        QPainterPath pp;
        pp.moveTo(3, 16);
        pp.lineTo(12, 16);
        pp.arcTo(QRectF(9, 6, 10, 10), -90, 180);
        pp.lineTo(7, 6);
        p.drawPath(pp);
    } else if (k == "size") {
        p.setPen(QPen(QColor("#2563eb"), 1.5));
        p.drawLine(3, 4, 3, 18);
        p.drawLine(19, 4, 19, 18);
        p.drawLine(5, 9, 17, 9);
        p.setFont(QFont("Segoe UI", 6, QFont::Bold));
        p.drawText(QRectF(3, 10, 16, 9), Qt::AlignCenter, "mm");
    } else if (k == "array") {
        p.setPen(QPen(QColor("#4f46e5"), 1.4));
        p.drawRect(QRectF(3, 3, 9, 9));
        p.drawRect(QRectF(10, 10, 9, 9));
    } else if (k == "transform") {
        p.setPen(QPen(QColor("#64748b"), 1.4));
        p.drawRect(QRectF(3, 6, 9, 9));
        p.save();
        p.translate(13, 11);
        p.rotate(28);
        p.setPen(QPen(QColor("#2563eb"), 1.5));
        p.drawRect(QRectF(-4.5, -4.5, 9, 9));
        p.restore();
    } else if (k == "position") {
        p.setPen(QPen(QColor("#0284c7"), 1.6));
        p.setBrush(QColor("#bae6fd"));
        p.drawEllipse(QPointF(11, 11), 6.0, 6.0);
        for (int a = 0; a < 360; a += 45) {
            const double rad = a * M_PI / 180.0;
            p.drawLine(QPointF(11 + 6.0 * std::cos(rad), 11 + 6.0 * std::sin(rad)),
                       QPointF(11 + 8.3 * std::cos(rad), 11 + 8.3 * std::sin(rad)));
        }
        p.setBrush(QColor("#ffffff"));
        p.drawEllipse(QPointF(11, 11), 2.5, 2.5);
    } else if (k == "snap") {
        p.setPen(QPen(QColor("#1d4ed8"), 2.0));
        QPainterPath mag;
        mag.moveTo(6, 4);
        mag.lineTo(6, 12);
        mag.arcTo(QRectF(6, 8, 10, 10), 180, 180);
        mag.lineTo(16, 4);
        p.drawPath(mag);
        p.setPen(QPen(QColor("#ef4444"), 2.0));
        p.drawLine(5, 4, 7, 4);
        p.drawLine(15, 4, 17, 4);
    } else if (k == "process") {
        p.setPen(QPen(QColor("#0f766e"), 1.6));
        for (int y : {6, 11, 16}) p.drawLine(4, y, 18, y);
        p.setBrush(QColor("#14b8a6"));
        p.drawEllipse(QPointF(8, 6), 2.2, 2.2);
        p.drawEllipse(QPointF(14, 11), 2.2, 2.2);
        p.drawEllipse(QPointF(10, 16), 2.2, 2.2);
    } else if (k == "sort") {
        p.setPen(QPen(QColor("#16a34a"), 1.4));
        p.setBrush(QColor("#dcfce7"));
        p.drawRect(QRectF(4, 6, 14, 10));
        p.setPen(QColor("#14532d"));
        p.setFont(QFont("Segoe UI", 6, QFont::Bold));
        p.drawText(QRectF(1, 0, 8, 7), Qt::AlignCenter, "1");
        p.drawText(QRectF(13, 0, 8, 7), Qt::AlignCenter, "2");
        p.drawText(QRectF(13, 15, 8, 7), Qt::AlignCenter, "3");
    } else if (k == "complete") {
        p.setPen(QPen(QColor("#16a34a"), 2.4));
        p.drawPolyline(QPolygonF{{4, 11}, {9, 16}, {18, 6}});
    } else {
        p.setPen(QPen(QColor("#475569"), 1.5));
        p.drawEllipse(QRectF(4, 4, 14, 14));
    }
    return QIcon(pm);
}

} // namespace

class UnfoldedTwoDCanvas final : public QWidget {
public:
    explicit UnfoldedTwoDCanvas(TwoDEditingDialog &owner, QWidget *parent = nullptr)
        : QWidget(parent), owner_(owner) {
        setObjectName("twodUnfoldedCanvas");
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
    }

    void cancelActiveDrawing() {
        hasFirstPt_ = false;
        polyPts_.clear();
        hasMeasureStart_ = false;
        update();
    }

    void fitSheet() {
        zoom_ = 1.0;
        panOffset_ = QPointF(0.0, 0.0);
        update();
    }

protected:
    // TubeKit 2D Editing sheet convention (AP-06 / 15-2d.png):
    //   Horizontal screen axis = Unfolded Perimeter s in [0, P] (left-to-right, top ruler 0..P)
    //   Vertical screen axis   = Tube Length x in [0, L] (bottom-to-top, left ruler 0..L)
    // Internal Vec2 uv remains {xMm (axial), sMm (perimeter)} for G3/G4 compatibility.
    QRectF sheetScreenRect() const {
        const double padL = 42.0;
        const double padT = 28.0;
        const double padR = 22.0;
        const double padB = 26.0;
        const double availW = std::max(80.0, width() - padL - padR);
        const double availH = std::max(80.0, height() - padT - padB);
        const double P = std::max(10.0, owner_.perimeterMm_);
        const double L = std::max(10.0, owner_.partProfile_.length);
        const double baseScale = std::min(availW / P, availH / L) * zoom_;
        const double drawW = P * baseScale;
        const double drawH = L * baseScale;
        const double x0 = padL + 0.5 * (availW - drawW) + panOffset_.x();
        const double y0 = padT + 0.5 * (availH - drawH) + panOffset_.y();
        return QRectF(x0, y0, drawW, drawH);
    }

    QPointF worldToScreen(Vec2 uv) const {
        const QRectF r = sheetScreenRect();
        const double P = std::max(10.0, owner_.perimeterMm_);
        const double L = std::max(10.0, owner_.partProfile_.length);
        const double sx = r.left() + (uv.y / P) * r.width();
        const double sy = r.bottom() - (uv.x / L) * r.height();
        return QPointF(sx, sy);
    }

    Vec2 screenToWorld(QPointF sp) const {
        const QRectF r = sheetScreenRect();
        const double P = std::max(10.0, owner_.perimeterMm_);
        const double L = std::max(10.0, owner_.partProfile_.length);
        double s = ((sp.x() - r.left()) / std::max(1.0, r.width())) * P;
        double x = ((r.bottom() - sp.y()) / std::max(1.0, r.height())) * L;
        if (owner_.snapEnabled_ && owner_.snapGridMm_ > 0.01) {
            x = std::round(x / owner_.snapGridMm_) * owner_.snapGridMm_;
            s = std::round(s / owner_.snapGridMm_) * owner_.snapGridMm_;
        }
        x = std::clamp(x, 0.0, L);
        const double sMargin = owner_.partProfile_.isOpenProfile() ? 0.0 : (0.5 * P);
        s = std::clamp(s, -sMargin, P + sMargin);
        return {x, s};
    }

    QColor layerColorFor(const std::string &lid) const {
        for (const auto &l : owner_.controller_.layerProject().layers) {
            if (l.id == lid) return QColor(QString::fromStdString(l.color));
        }
        return QColor("#22c55e");
    }

    void drawArrowHead(QPainter &p, QPointF fromPt, QPointF toPt, const QColor &col) const {
        const QPointF d = toPt - fromPt;
        const double len = std::hypot(d.x(), d.y());
        if (len < 3.0) return;
        const QPointF u(d.x() / len, d.y() / len);
        const QPointF n(-u.y(), u.x());
        p.save();
        p.setPen(QPen(col, 1.5));
        p.drawLine(toPt, toPt - u * 6.5 + n * 3.5);
        p.drawLine(toPt, toPt - u * 6.5 - n * 3.5);
        p.restore();
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), QColor("#24272c"));

        // Top & left rulers (Top: Perimeter 0..P, Left: Tube Length 0..L)
        p.fillRect(QRectF(0, 0, width(), 22), QColor("#1b1e23"));
        p.fillRect(QRectF(0, 0, 34, height()), QColor("#1b1e23"));
        p.setPen(QColor("#cbd5e1"));
        QFont rf("Segoe UI");
        rf.setPixelSize(9);
        p.setFont(rf);

        const QRectF sheet = sheetScreenRect();
        const double L = std::max(10.0, owner_.partProfile_.length);
        const double P = std::max(10.0, owner_.perimeterMm_);

        const int nTopTicks = 10;
        for (int i = 0; i <= nTopTicks; ++i) {
            const double fs = static_cast<double>(i) / nTopTicks;
            const double px = sheet.left() + fs * sheet.width();
            const bool major = (i % 5 == 0);
            p.drawLine(QPointF(px, major ? 12 : 16), QPointF(px, 22));
            if (major) {
                p.drawText(QRectF(px - 24, 1, 48, 13), Qt::AlignCenter,
                           QString::number(std::round(fs * P)));
            }
        }
        const int nLeftTicks = 10;
        for (int i = 0; i <= nLeftTicks; ++i) {
            const double fx = static_cast<double>(i) / nLeftTicks;
            const double py = sheet.bottom() - fx * sheet.height();
            const bool major = (i % 5 == 0);
            p.drawLine(QPointF(major ? 22 : 27, py), QPointF(34, py));
            if (major) {
                p.drawText(QRectF(1, py - 7, 21, 14), Qt::AlignRight | Qt::AlignVCenter,
                           QString::number(std::round(fx * L)));
            }
        }

        // Unfolded tube sheet background & border
        p.fillRect(sheet, QColor("#282c32"));
        p.setPen(QPen(QColor("#94a3b8"), 1.2));
        p.drawRect(sheet);

        // Vertical corner bend & face centerlines (matching 15-2d.png)
        if (owner_.partProfile_.isRectangular() || owner_.partProfile_.type == ProfileType::Stadium) {
            const double w = owner_.partProfile_.width;
            const double h = owner_.partProfile_.height;
            const double r = (owner_.partProfile_.type == ProfileType::Stadium)
                                 ? (0.5 * h)
                                 : owner_.partProfile_.cornerRadius;
            const double q = 0.5 * M_PI * r;
            const double fw = std::max(0.0, w - 2.0 * r);
            const double fh = std::max(0.0, h - 2.0 * r);
            const double faceCenters[4] = {
                0.5 * fw,
                fw + q + 0.5 * fh,
                fw + q + fh + q + 0.5 * fw,
                2.0 * fw + 2.0 * q + fh + q + 0.5 * fh};
            p.setPen(QPen(QColor("#64748b"), 1.0, Qt::DashDotLine));
            for (double fc : faceCenters) {
                if (fc > 0.0 && fc < P) {
                    p.drawLine(worldToScreen({0.0, fc}), worldToScreen({L, fc}));
                }
            }
            p.setPen(QPen(QColor("#94a3b8"), 1.0, Qt::SolidLine));
            const double bends[4] = {fw, fw + q + fh, 2.0 * fw + 2.0 * q + fh, 2.0 * fw + 2.0 * fh + 3.0 * q};
            for (double b0 : bends) {
                if (b0 > 0.0 && b0 < P) {
                    p.drawLine(worldToScreen({0.0, b0}), worldToScreen({L, b0}));
                    if (q > 0.5 && b0 + q <= P + 1e-3) {
                        p.drawLine(worldToScreen({0.0, b0 + q}), worldToScreen({L, b0 + q}));
                    }
                }
            }
        }

        // Bottom-left X-Y origin triad (matching 15-2d.png)
        {
            const QPointF orig = sheet.bottomLeft() + QPointF(-24.0, 12.0);
            p.setPen(QPen(QColor("#cbd5e1"), 1.2));
            p.setBrush(Qt::NoBrush);
            p.drawRect(QRectF(orig.x() - 3.5, orig.y() - 3.5, 7.0, 7.0));
            p.drawLine(orig, orig + QPointF(26.0, 0.0));
            p.drawLine(orig, orig + QPointF(0.0, -26.0));
            QFont tf("Segoe UI", 8, QFont::Bold);
            p.setFont(tf);
            p.drawText(QRectF(orig.x() + 27.0, orig.y() - 8.0, 14.0, 16.0), Qt::AlignLeft | Qt::AlignVCenter, "X");
            p.drawText(QRectF(orig.x() - 7.0, orig.y() - 42.0, 14.0, 15.0), Qt::AlignCenter, "Y");
        }

        QFont serialFont("Segoe UI");
        serialFont.setPixelSize(13);
        serialFont.setBold(true);

        // Existing base features (end cutoffs + pre-existing holes)
        for (std::size_t bi = 0; bi < owner_.baseFeatures_.features.size(); ++bi) {
            const auto &f = owner_.baseFeatures_.features[bi];
            const std::string lidKey = std::to_string(f.id);
            std::string layerIdStr = "layer-1";
            for (const auto &[k, v] : owner_.baseContourLayers_) {
                if (k == lidKey) { layerIdStr = v; break; }
            }
            for (const auto &[k, v] : owner_.baseLayerOverrides_) {
                if (k == lidKey) { layerIdStr = v; break; }
            }
            const bool selected = owner_.selectedBaseIndices_.contains(static_cast<int>(bi));
            const QColor col = selected ? QColor("#38bdf8") : layerColorFor(layerIdStr);
            p.setPen(QPen(col, selected ? 2.2 : 1.6, selected ? Qt::DashLine : Qt::SolidLine));

            if (f.isEndCut() && f.boundary2D.points.size() >= 2) {
                // Draw continuous unwrapped cutoff curve across s in [0, P]
                double xAvg = 0.0;
                for (const auto &uv : f.boundary2D.points) xAvg += uv.x;
                xAvg /= static_cast<double>(f.boundary2D.points.size());
                // Check if planar straight end cut vs profiled saddle/miter
                double xMin = 1e30, xMax = -1e30;
                for (const auto &uv : f.boundary2D.points) {
                    xMin = std::min(xMin, uv.x);
                    xMax = std::max(xMax, uv.x);
                }
                if (xMax - xMin <= 0.05) {
                    const QPointF pStart = worldToScreen({xAvg, 0.0});
                    const QPointF pMid = worldToScreen({xAvg, 0.5 * P});
                    const QPointF pEnd = worldToScreen({xAvg, P});
                    p.drawLine(pStart, pEnd);
                    if (owner_.show2DDirection_) {
                        drawArrowHead(p, pStart, pMid, col);
                        drawArrowHead(p, pMid, pEnd, col);
                        p.fillRect(QRectF(pStart.x() - 2.5, pStart.y() - 2.5, 5.0, 5.0), Qt::white);
                    }
                    if (owner_.show2DSerials_) {
                        p.save();
                        p.setFont(serialFont);
                        p.setPen(Qt::white);
                        p.drawText(pStart + QPointF(2.0, -5.0), QString::number(bi + 1));
                        p.restore();
                    }
                } else {
                    // Profiled end cut: sort/split across seam jumps
                    QPolygonF seg;
                    double prevS = 0.0;
                    bool hasPrev = false;
                    for (const auto &uv : f.boundary2D.points) {
                        double sy = std::fmod(uv.y, P);
                        if (sy < 0.0) sy += P;
                        if (hasPrev && std::abs(sy - prevS) > 0.45 * P) {
                            if (seg.size() >= 2) p.drawPolyline(seg);
                            seg.clear();
                        }
                        seg << worldToScreen({uv.x, sy});
                        prevS = sy;
                        hasPrev = true;
                    }
                    if (seg.size() >= 2) p.drawPolyline(seg);
                    const QPointF anchor = worldToScreen({xAvg, 0.0});
                    if (owner_.show2DDirection_) {
                        p.fillRect(QRectF(anchor.x() - 2.5, anchor.y() - 2.5, 5.0, 5.0), Qt::white);
                    }
                    if (owner_.show2DSerials_) {
                        p.save();
                        p.setFont(serialFont);
                        p.setPen(Qt::white);
                        p.drawText(anchor + QPointF(2.0, -5.0), QString::number(bi + 1));
                        p.restore();
                    }
                }
            } else if (f.boundary2D.points.size() >= 2) {
                QPolygonF poly;
                double prevS = 0.0;
                bool hasPrev = false;
                QPointF firstScr;
                QPointF secondScr;
                for (const auto &uv : f.boundary2D.points) {
                    double sy = std::fmod(uv.y, P);
                    if (sy < 0.0) sy += P;
                    if (hasPrev && std::abs(sy - prevS) > 0.45 * P) {
                        if (poly.size() >= 2) p.drawPolyline(poly);
                        poly.clear();
                    }
                    const QPointF sp = worldToScreen({uv.x, sy});
                    if (!hasPrev) firstScr = sp;
                    else if (secondScr.isNull() && std::hypot(sp.x() - firstScr.x(), sp.y() - firstScr.y()) > 2.0) secondScr = sp;
                    poly << sp;
                    prevS = sy;
                    hasPrev = true;
                }
                if (poly.size() >= 2) p.drawPolyline(poly);
                if (owner_.show2DDirection_ && !firstScr.isNull()) {
                    if (!secondScr.isNull()) drawArrowHead(p, firstScr, secondScr, col);
                    p.fillRect(QRectF(firstScr.x() - 2.5, firstScr.y() - 2.5, 5.0, 5.0), Qt::white);
                }
                if (owner_.show2DSerials_ && !firstScr.isNull()) {
                    p.save();
                    p.setFont(serialFont);
                    p.setPen(Qt::white);
                    p.drawText(firstScr + QPointF(2.0, -5.0), QString::number(bi + 1));
                    p.restore();
                }
            }
        }

        // Editable 2D contours
        const std::size_t baseCount = owner_.baseFeatures_.features.size();
        for (std::size_t ei = 0; ei < owner_.edits_.size(); ++ei) {
            const auto &ed = owner_.edits_[ei];
            const bool selected = owner_.selectedEditIndices_.contains(static_cast<int>(ei));
            const QColor col = selected ? QColor("#38bdf8") : layerColorFor(ed.layerId);
            p.setPen(QPen(col, selected ? 2.4 : 1.8));
            QPointF startScr;
            QPointF dirFromScr;
            QPointF dirToScr;
            bool gotStart = false;
            for (const auto &pr : ed.primitives) {
                const int n = pr.isArc ? 48 : 1;
                QPolygonF seg;
                for (int k = 0; k <= n; ++k) {
                    const QPointF sp = worldToScreen(evalPrim(pr, static_cast<double>(k) / static_cast<double>(n)));
                    if (!gotStart) {
                        startScr = sp;
                        gotStart = true;
                    }
                    seg << sp;
                }
                if (dirToScr.isNull() && seg.size() >= 2) {
                    const int mid = static_cast<int>(seg.size()) / 2;
                    dirFromScr = seg[std::max(0, mid - 1)];
                    dirToScr = seg[mid];
                }
                p.drawPolyline(seg);
            }
            if (gotStart && owner_.show2DDirection_) {
                if (!dirToScr.isNull()) drawArrowHead(p, dirFromScr, dirToScr, col);
                p.fillRect(QRectF(startScr.x() - 2.5, startScr.y() - 2.5, 5.0, 5.0), Qt::white);
            }
            if (gotStart && owner_.show2DSerials_) {
                p.save();
                p.setFont(serialFont);
                p.setPen(Qt::white);
                p.drawText(startScr + QPointF(4.0, -4.0), QString::number(baseCount + ei + 1));
                p.restore();
            }
            if (selected) {
                const TwoDBounds bb = contourBounds(ed);
                if (bb.valid()) {
                    p.setPen(QPen(QColor("#38bdf8"), 1.0, Qt::DotLine));
                    p.setBrush(Qt::NoBrush);
                    p.drawRect(QRectF(worldToScreen({bb.maxX, bb.minY}), worldToScreen({bb.minX, bb.maxY})).normalized());
                }
            }
        }

        // Rubber-band active tool preview
        p.setPen(QPen(QColor("#facc15"), 1.4, Qt::DashLine));
        if (owner_.toolMode_ == TwoDEditingDialog::ToolMode::Line && hasFirstPt_) {
            p.drawLine(worldToScreen(firstPt_), worldToScreen(hoverPt_));
        } else if (owner_.toolMode_ == TwoDEditingDialog::ToolMode::Rectangle && hasFirstPt_) {
            p.drawRect(QRectF(worldToScreen(firstPt_), worldToScreen(hoverPt_)).normalized());
        } else if (owner_.toolMode_ == TwoDEditingDialog::ToolMode::Circle && hasFirstPt_) {
            const double r = std::hypot(hoverPt_.x - firstPt_.x, hoverPt_.y - firstPt_.y);
            const QPointF cScr = worldToScreen(firstPt_);
            const QPointF eScr = worldToScreen({firstPt_.x, firstPt_.y + r});
            const double rPx = std::abs(eScr.x() - cScr.x());
            p.drawEllipse(cScr, rPx, rPx);
        } else if (owner_.toolMode_ == TwoDEditingDialog::ToolMode::Polyline && !polyPts_.empty()) {
            QPolygonF poly;
            for (const auto &pt : polyPts_) poly << worldToScreen(pt);
            poly << worldToScreen(hoverPt_);
            p.drawPolyline(poly);
        } else if (owner_.toolMode_ == TwoDEditingDialog::ToolMode::Measure && hasMeasureStart_) {
            p.setPen(QPen(QColor("#fb7185"), 1.5, Qt::DashDotLine));
            p.drawLine(worldToScreen(measureStart_), worldToScreen(hoverPt_));
            const double d = std::hypot(hoverPt_.x - measureStart_.x, hoverPt_.y - measureStart_.y);
            p.setPen(QColor("#ffe4e6"));
            p.drawText(worldToScreen(hoverPt_) + QPointF(6, -6), QStringLiteral("%1 mm").arg(d, 0, 'f', 2));
        }

        // Live cursor coordinates overlay in bottom-right corner
        p.setPen(QColor("#cbd5e1"));
        p.setFont(rf);
        p.drawText(QRectF(width() - 220, height() - 18, 214, 16),
                   Qt::AlignRight | Qt::AlignVCenter,
                   QStringLiteral("X(S): %1  Y(L): %2 mm").arg(hoverPt_.y, 0, 'f', 2).arg(hoverPt_.x, 0, 'f', 2));
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        hoverPt_ = screenToWorld(event->position());
        if (panning_) {
            panOffset_ += (event->position() - lastPanPos_);
            lastPanPos_ = event->position();
        }
        update();
    }

    void wheelEvent(QWheelEvent *event) override {
        const double factor = (event->angleDelta().y() > 0) ? 1.15 : (1.0 / 1.15);
        zoom_ = std::clamp(zoom_ * factor, 0.35, 8.0);
        update();
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::MiddleButton) {
            panning_ = true;
            lastPanPos_ = event->position();
            return;
        }
        if (event->button() == Qt::RightButton) {
            if (owner_.toolMode_ == TwoDEditingDialog::ToolMode::Polyline && polyPts_.size() >= 2) {
                owner_.addPolylineContour(polyPts_, false, owner_.activeLayerSlot_);
                polyPts_.clear();
                owner_.setToolMode(TwoDEditingDialog::ToolMode::Select);
                return;
            }
            cancelActiveDrawing();
            owner_.setToolMode(TwoDEditingDialog::ToolMode::Select);
            return;
        }
        if (event->button() != Qt::LeftButton) return;

        const Vec2 pt = screenToWorld(event->position());
        switch (owner_.toolMode_) {
        case TwoDEditingDialog::ToolMode::Select: {
            const bool multi = (event->modifiers() & Qt::ShiftModifier) != 0;
            if (!multi) {
                owner_.selectedEditIndices_.clear();
                owner_.selectedBaseIndices_.clear();
            }
            int bestEdit = -1;
            double bestDist = 4.5;
            for (std::size_t i = 0; i < owner_.edits_.size(); ++i) {
                const double d = distToContour(owner_.edits_[i], pt);
                if (d < bestDist) {
                    bestDist = d;
                    bestEdit = static_cast<int>(i);
                }
            }
            if (bestEdit >= 0) {
                owner_.selectedEditIndices_.insert(bestEdit);
            } else {
                for (std::size_t bi = 0; bi < owner_.baseFeatures_.features.size(); ++bi) {
                    const auto &pts = owner_.baseFeatures_.features[bi].boundary2D.points;
                    for (std::size_t k = 1; k < pts.size(); ++k) {
                        const double d = std::hypot(pt.x - pts[k].x,
                            std::remainder(pt.y - pts[k].y, std::max(1.0, owner_.perimeterMm_)));
                        if (d < bestDist) {
                            bestDist = d;
                            owner_.selectedBaseIndices_.clear();
                            owner_.selectedBaseIndices_.insert(static_cast<int>(bi));
                        }
                    }
                }
            }
            update();
            break;
        }
        case TwoDEditingDialog::ToolMode::Measure: {
            if (!hasMeasureStart_) {
                measureStart_ = pt;
                hasMeasureStart_ = true;
            } else {
                const double d = std::hypot(pt.x - measureStart_.x, pt.y - measureStart_.y);
                owner_.appendCommandLog(
                    QStringLiteral("Measure: ΔX=%1, ΔS=%2, Dist=%3 mm")
                        .arg(pt.x - measureStart_.x, 0, 'f', 3)
                        .arg(pt.y - measureStart_.y, 0, 'f', 3)
                        .arg(d, 0, 'f', 3));
                hasMeasureStart_ = false;
            }
            update();
            break;
        }
        case TwoDEditingDialog::ToolMode::Line: {
            if (!hasFirstPt_) {
                firstPt_ = pt;
                hasFirstPt_ = true;
            } else {
                if (std::hypot(pt.x - firstPt_.x, pt.y - firstPt_.y) > 0.1) {
                    owner_.addLineContour(firstPt_, pt, owner_.activeLayerSlot_);
                }
                hasFirstPt_ = false;
            }
            update();
            break;
        }
        case TwoDEditingDialog::ToolMode::Rectangle: {
            if (!hasFirstPt_) {
                firstPt_ = pt;
                hasFirstPt_ = true;
            } else {
                if (std::abs(pt.x - firstPt_.x) > 0.2 && std::abs(pt.y - firstPt_.y) > 0.2) {
                    owner_.addRectContour(firstPt_, pt, owner_.activeLayerSlot_);
                }
                hasFirstPt_ = false;
            }
            update();
            break;
        }
        case TwoDEditingDialog::ToolMode::Circle: {
            if (!hasFirstPt_) {
                firstPt_ = pt;
                hasFirstPt_ = true;
            } else {
                const double r = std::hypot(pt.x - firstPt_.x, pt.y - firstPt_.y);
                if (r >= 0.5) {
                    owner_.addCircleContour(firstPt_, r, owner_.activeLayerSlot_);
                }
                hasFirstPt_ = false;
            }
            update();
            break;
        }
        case TwoDEditingDialog::ToolMode::Polyline: {
            if (!polyPts_.empty() &&
                polyPts_.size() >= 3 &&
                std::hypot(pt.x - polyPts_.front().x, pt.y - polyPts_.front().y) <= 2.5) {
                owner_.addPolylineContour(polyPts_, true, owner_.activeLayerSlot_);
                polyPts_.clear();
            } else {
                polyPts_.push_back(pt);
            }
            update();
            break;
        }
        }
    }

    void mouseDoubleClickEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton &&
            owner_.toolMode_ == TwoDEditingDialog::ToolMode::Polyline &&
            polyPts_.size() >= 2) {
            owner_.addPolylineContour(polyPts_, false, owner_.activeLayerSlot_);
            polyPts_.clear();
            update();
        }
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        if (event->button() == Qt::MiddleButton) panning_ = false;
    }

private:
    TwoDEditingDialog &owner_;
    double zoom_ = 1.0;
    QPointF panOffset_{0.0, 0.0};
    bool panning_ = false;
    QPointF lastPanPos_;

    Vec2 hoverPt_{0.0, 0.0};
    bool hasFirstPt_ = false;
    Vec2 firstPt_{0.0, 0.0};
    std::vector<Vec2> polyPts_;
    bool hasMeasureStart_ = false;
    Vec2 measureStart_{0.0, 0.0};
};

TwoDEditingDialog::TwoDEditingDialog(DocumentController &controller, QWidget *parent)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint), controller_(controller) {
    setObjectName("twoDEditingDialog");
    setWindowTitle("2D editing");
    setFixedSize(1188, 668);

    setupUi();
    loadActivePart();
    refreshAllViews();
}

TwoDEditingDialog::~TwoDEditingDialog() = default;

void TwoDEditingDialog::showEvent(QShowEvent *event) {
    QDialog::showEvent(event);
    const QRect avail = screen() ? screen()->availableGeometry() : QRect(0, 0, 1366, 728);
    QPoint pos = parentWidget()
        ? parentWidget()->mapToGlobal(
              QPoint((parentWidget()->width() - width()) / 2,
                     (parentWidget()->height() - height()) / 2))
        : QPoint(avail.left() + (avail.width() - width()) / 2,
                 avail.top() + (avail.height() - height()) / 2);
    pos.setX(std::clamp(pos.x(), avail.left() + 4, std::max(avail.left() + 4, avail.right() - width() - 4)));
    pos.setY(std::clamp(pos.y(), avail.top() + 4, std::max(avail.top() + 4, avail.bottom() - height() - 4)));
    move(pos);
    QTimer::singleShot(40, this, [this] { refreshAllViews(); });
}

void TwoDEditingDialog::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        if (toolMode_ != ToolMode::Select) {
            canvas_->cancelActiveDrawing();
            setToolMode(ToolMode::Select);
            appendCommandLog("Command cancelled.");
            event->accept();
            return;
        }
    } else if (event->key() == Qt::Key_Delete) {
        if (deleteSelectedContours()) {
            event->accept();
            return;
        }
    }
    QDialog::keyPressEvent(event);
}

void TwoDEditingDialog::setupUi() {
    setStyleSheet(
        "QDialog#twoDEditingDialog { background:#e2e6ec; border:1px solid #64748b; }"
        "QLabel { color:#1e293b; font:11px 'Segoe UI'; background:transparent; }"
        "QToolButton, QPushButton { background:#f8fafc; border:1px solid #cbd5e1; font:11px 'Segoe UI'; color:#0f172a; padding:2px 6px; }"
        "QToolButton:hover, QPushButton:hover { background:#e0f2fe; border-color:#0284c7; }"
        "QToolButton:checked { background:#bae6fd; border-color:#0284c7; font-weight:bold; }"
        "QLineEdit { background:#ffffff; border:1px solid #94a3b8; padding:1px 4px; font:11px 'Segoe UI'; }");

    auto *rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(0, 0, 0, 0);
    rootLay->setSpacing(0);

    // 1. Title bar + QAT (Import DXF, Undo, Redo, Close X)
    auto *titleBar = new QFrame(this);
    titleBar->setFixedHeight(30);
    titleBar->setStyleSheet("QFrame { background:#ffffff; border-bottom:1px solid #cbd5e1; }");
    auto *titleLay = new QHBoxLayout(titleBar);
    titleLay->setContentsMargins(8, 1, 2, 1);
    titleLay->setSpacing(4);

    auto *titleLbl = new QLabel("2D editing", titleBar);
    titleLbl->setStyleSheet("font:bold 12px 'Segoe UI'; color:#173d65;");
    titleLay->addWidget(titleLbl);
    titleLay->addSpacing(10);

    auto *qatImportBtn = new QPushButton("Import DXF", titleBar);
    qatImportBtn->setObjectName("twodQatImportDxf");
    qatImportBtn->setFixedHeight(22);
    qatImportBtn->setAutoDefault(false);
    titleLay->addWidget(qatImportBtn);

    undoBtn_ = new QPushButton("Undo", titleBar);
    undoBtn_->setObjectName("twodQatUndo");
    undoBtn_->setFixedHeight(22);
    undoBtn_->setAutoDefault(false);
    undoBtn_->setEnabled(false);
    titleLay->addWidget(undoBtn_);

    redoBtn_ = new QPushButton("Redo", titleBar);
    redoBtn_->setObjectName("twodQatRedo");
    redoBtn_->setFixedHeight(22);
    redoBtn_->setAutoDefault(false);
    redoBtn_->setEnabled(false);
    titleLay->addWidget(redoBtn_);

    titleLay->addStretch(1);
    auto *closeBtn = new QPushButton(QStringLiteral("×"), titleBar);
    closeBtn->setObjectName("twodCloseBtn");
    closeBtn->setFixedSize(34, 28);
    closeBtn->setAutoDefault(false);
    closeBtn->setStyleSheet(
        "QPushButton { border:0; background:transparent; font:16px 'Segoe UI'; color:#475569; }"
        "QPushButton:hover { background:#ef4444; color:#ffffff; }");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    titleLay->addWidget(closeBtn);
    rootLay->addWidget(titleBar);

    // 2. Top Ribbon bar matching TubeKit AP-06 (View | graphic drawing | Sort | Complete)
    auto *ribbon = new QFrame(this);
    ribbon->setObjectName("twodRibbon");
    ribbon->setFixedHeight(84);
    ribbon->setStyleSheet("QFrame#twodRibbon { background:#dedede; border-bottom:1px solid #94a3b8; }");
    auto *ribLay = new QHBoxLayout(ribbon);
    ribLay->setContentsMargins(6, 3, 6, 2);
    ribLay->setSpacing(4);

    const auto makeRibBtn = [&](QWidget *parentGrp, const QString &objName, const QString &text,
                                const char *iconKind, bool checkable = false, int widthPx = 58) {
        auto *b = new QToolButton(parentGrp);
        b->setObjectName(objName);
        b->setText(text);
        b->setIcon(makeTwoDToolIcon(iconKind));
        b->setIconSize(QSize(22, 22));
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setCheckable(checkable);
        b->setFixedSize(widthPx, 58);
        return b;
    };

    const auto makeRibGroup = [&](const QString &groupTitle, QHBoxLayout *&outRow) {
        auto *grp = new QWidget(ribbon);
        auto *vl = new QVBoxLayout(grp);
        vl->setContentsMargins(2, 0, 2, 0);
        vl->setSpacing(1);
        outRow = new QHBoxLayout();
        outRow->setContentsMargins(0, 0, 0, 0);
        outRow->setSpacing(3);
        vl->addLayout(outRow);
        auto *cap = new QLabel(groupTitle, grp);
        cap->setAlignment(Qt::AlignCenter);
        cap->setFixedHeight(16);
        cap->setStyleSheet("color:#475569; font:10px 'Segoe UI';");
        vl->addWidget(cap);
        return grp;
    };

    QHBoxLayout *viewRow = nullptr;
    auto *viewGrp = makeRibGroup("View", viewRow);
    auto *dispFitBtn = makeRibBtn(viewGrp, "twodBtnFit", "Display", "display", false, 58);
    dispFitBtn->setPopupMode(QToolButton::InstantPopup);
    auto *disp2DMenu = new QMenu(dispFitBtn);
    auto *actFit2D = disp2DMenu->addAction("Adapt to window");
    auto *actShowSerial2D = disp2DMenu->addAction("Serial number");
    actShowSerial2D->setCheckable(true);
    actShowSerial2D->setChecked(show2DSerials_);
    auto *actShowDir2D = disp2DMenu->addAction("Show start & direction");
    actShowDir2D->setCheckable(true);
    actShowDir2D->setChecked(show2DDirection_);
    dispFitBtn->setMenu(disp2DMenu);
    measureBtn_ = makeRibBtn(viewGrp, "twodBtnMeasure", "Measure", "measure", true, 58);
    viewRow->addWidget(dispFitBtn);
    viewRow->addWidget(measureBtn_);
    ribLay->addWidget(viewGrp);

    auto *sep1 = new QFrame(ribbon);
    sep1->setFrameShape(QFrame::VLine);
    ribLay->addWidget(sep1);

    QHBoxLayout *drawRow = nullptr;
    auto *drawGrp = makeRibGroup("graphic drawing", drawRow);
    toolLineBtn_ = makeRibBtn(drawGrp, "twodToolLine", "Line", "line", true, 46);
    toolRectBtn_ = makeRibBtn(drawGrp, "twodToolRect", "Rectangle", "rect", true, 68);
    toolCircleBtn_ = makeRibBtn(drawGrp, "twodToolCircle", "Circle", "circle", true, 50);
    toolPolyBtn_ = makeRibBtn(drawGrp, "twodToolPolyline", "pline", "pline", true, 46);
    auto *sizeBtn = makeRibBtn(drawGrp, "twodBtnSize", "Size", "size", false, 46);
    auto *arrayBtn = makeRibBtn(drawGrp, "twodBtnArray", "Array", "array", false, 50);
    auto *xformBtn = makeRibBtn(drawGrp, "twodBtnTransform", "Geometric Transformation", "transform", false, 158);
    transformBtn_ = xformBtn;
    transformBtn_->setEnabled(false);
    xformBtn->setPopupMode(QToolButton::InstantPopup);
    auto *xformMenu = new QMenu(xformBtn);
    auto *actMirror = xformMenu->addAction("Mirror...");
    auto *actRotate = xformMenu->addAction("Rotate...");
    auto *actTranslate = xformMenu->addAction("Translate...");
    xformBtn->setMenu(xformMenu);
    auto *posBtn = makeRibBtn(drawGrp, "twodBtnPosition", "Position settings", "position", false, 102);
    auto *snapBtn = makeRibBtn(drawGrp, "twodBtnSnap", "Adsorption setting", "snap", false, 112);
    auto *procBtn = makeRibBtn(drawGrp, "twodBtnProcess", "Process Settings", "process", false, 104);
    procBtn->setPopupMode(QToolButton::InstantPopup);
    auto *procMenu = new QMenu(procBtn);
    auto *actProcL1 = procMenu->addAction("Assign selection to Layer 1 (Cut)");
    auto *actProcL8 = procMenu->addAction("Assign selection to Layer 8 (Mark)");
    procMenu->addSeparator();
    auto *actProcRev = procMenu->addAction("Reverse selected contour");
    procBtn->setMenu(procMenu);

    for (auto *w : {toolLineBtn_, toolRectBtn_, toolCircleBtn_, toolPolyBtn_,
                    sizeBtn, arrayBtn, xformBtn, posBtn, snapBtn, procBtn}) {
        drawRow->addWidget(w);
    }
    ribLay->addWidget(drawGrp);

    auto *sep2 = new QFrame(ribbon);
    sep2->setFrameShape(QFrame::VLine);
    ribLay->addWidget(sep2);

    QHBoxLayout *sortRow = nullptr;
    auto *sortGrp = makeRibGroup("Sort", sortRow);
    auto *manSortBtn = makeRibBtn(sortGrp, "twodBtnManualSort", "Manual sort", "sort", false, 78);
    sortRow->addWidget(manSortBtn);
    ribLay->addWidget(sortGrp);

    auto *sep3 = new QFrame(ribbon);
    sep3->setFrameShape(QFrame::VLine);
    ribLay->addWidget(sep3);

    QHBoxLayout *doneRow = nullptr;
    auto *doneGrp = makeRibGroup(QString(), doneRow);
    completeBtn_ = makeRibBtn(doneGrp, "twodBtnComplete", "Complete ▾", "complete", false, 82);
    completeBtn_->setPopupMode(QToolButton::InstantPopup);
    completeBtn_->setStyleSheet(
        "QToolButton { background:#dcfce7; border:1px solid #16a34a; color:#14532d; font-weight:bold; }"
        "QToolButton:hover { background:#bbf7d0; }");
    auto *completeMenu = new QMenu(completeBtn_);
    completeMenu->setObjectName("twodCompleteMenu");
    auto *actSave = completeMenu->addAction("Save");
    actSave->setObjectName("twodActionSave");
    auto *actCancel = completeMenu->addAction("Cancel");
    actCancel->setObjectName("twodActionCancel");
    completeBtn_->setMenu(completeMenu);
    doneRow->addWidget(completeBtn_);
    ribLay->addWidget(doneGrp);
    ribLay->addStretch(1);

    rootLay->addWidget(ribbon);

    // 3. Center 3-column area: [Left 3D Viewer] | [Center 2D Unfolded Canvas] | [Right 8-Layer Strip]
    auto *midWidget = new QWidget(this);
    auto *midLay = new QHBoxLayout(midWidget);
    midLay->setContentsMargins(4, 4, 4, 4);
    midLay->setSpacing(4);

    auto *left3DPane = new QFrame(midWidget);
    left3DPane->setFixedWidth(268);
    left3DPane->setStyleSheet("QFrame { background:#23262b; border:1px solid #475569; }");
    auto *l3Lay = new QVBoxLayout(left3DPane);
    l3Lay->setContentsMargins(2, 2, 2, 2);
    l3Lay->setSpacing(2);

    auto *l3TopWrap = new QFrame(left3DPane);
    l3TopWrap->setFixedHeight(28);
    l3TopWrap->setStyleSheet("QFrame { background:#eceff3; border:0; }");
    auto *l3Top = new QHBoxLayout(l3TopWrap);
    l3Top->setContentsMargins(4, 2, 4, 2);
    l3Top->setSpacing(6);

    auto *disp3DBtn = new QToolButton(l3TopWrap);
    disp3DBtn->setObjectName("twod3DDisplayBtn");
    disp3DBtn->setText("Display ▾");
    disp3DBtn->setPopupMode(QToolButton::InstantPopup);
    disp3DBtn->setFixedSize(72, 22);
    auto *disp3DMenu = new QMenu(disp3DBtn);
    auto *act3DTube = disp3DMenu->addAction("Tube rendering");
    act3DTube->setCheckable(true);
    act3DTube->setChecked(true);
    auto *act3DSerial = disp3DMenu->addAction("Serial number");
    act3DSerial->setCheckable(true);
    act3DSerial->setChecked(true);
    auto *act3DStarts = disp3DMenu->addAction("Starting point");
    act3DStarts->setCheckable(true);
    act3DStarts->setChecked(true);
    auto *act3DAxes = disp3DMenu->addAction("Origin coordinate system");
    act3DAxes->setCheckable(true);
    act3DAxes->setChecked(true);
    disp3DBtn->setMenu(disp3DMenu);
    l3Top->addWidget(disp3DBtn);

    auto *view3DBtn = new QToolButton(l3TopWrap);
    view3DBtn->setObjectName("twod3DViewBtn");
    view3DBtn->setText("View ▾");
    view3DBtn->setPopupMode(QToolButton::InstantPopup);
    view3DBtn->setFixedSize(64, 22);
    auto *view3DMenu = new QMenu(view3DBtn);
    const std::pair<const char *, const char *> viewPresets[] = {
        {"Front view", "front"}, {"Rear view", "rear"},
        {"Bottom view", "bottom"}, {"Top view", "top"},
        {"Left view", "left"}, {"Right view", "right"},
        {"Full view", "full"}, {"Adapt to the window", "adapt"}};
    for (const auto &[lbl, key] : viewPresets) {
        auto *va = view3DMenu->addAction(QString::fromLatin1(lbl));
        connect(va, &QAction::triggered, this, [this, p = QString::fromLatin1(key)] {
            previewViewer_->setTubeKitCamViewPreset(p);
        });
    }
    view3DBtn->setMenu(view3DMenu);
    l3Top->addWidget(view3DBtn);
    l3Top->addStretch(1);
    l3Lay->addWidget(l3TopWrap);

    previewViewer_ = new TubeViewerWidget(left3DPane);
    previewViewer_->setObjectName("twodPreviewViewer");
    previewViewer_->setShowTubeInfo(false);
    l3Lay->addWidget(previewViewer_, 1);
    midLay->addWidget(left3DPane);

    connect(act3DTube, &QAction::toggled, previewViewer_, &TubeViewerWidget::setShowTube);
    connect(act3DSerial, &QAction::toggled, previewViewer_, &TubeViewerWidget::setShowFeatureLabels);
    connect(act3DStarts, &QAction::toggled, previewViewer_, &TubeViewerWidget::setShowPathStarts);
    connect(act3DAxes, &QAction::toggled, previewViewer_, &TubeViewerWidget::setShowOriginAxes);

    canvas_ = new UnfoldedTwoDCanvas(*this, midWidget);
    midLay->addWidget(canvas_, 1);

    // Right 8-layer color palette
    auto *layerStrip = new QFrame(midWidget);
    layerStrip->setObjectName("twodLayerStrip");
    layerStrip->setFixedWidth(48);
    layerStrip->setStyleSheet("QFrame#twodLayerStrip { background:#e2e8f0; border:1px solid #94a3b8; }");
    auto *lsLay = new QVBoxLayout(layerStrip);
    lsLay->setContentsMargins(3, 4, 3, 4);
    lsLay->setSpacing(3);
    auto *lsTitle = new QLabel("Layer", layerStrip);
    lsTitle->setAlignment(Qt::AlignCenter);
    lsTitle->setStyleSheet("font:bold 10px 'Segoe UI'; color:#1e293b;");
    lsLay->addWidget(lsTitle);

    const auto &layers = controller_.layerProject().layers;
    for (int slot = 1; slot <= 8; ++slot) {
        const auto &layInfo = layers[static_cast<std::size_t>(slot - 1)];
        auto *swBtn = new QPushButton(QStringLiteral("L%1").arg(slot), layerStrip);
        swBtn->setObjectName(QStringLiteral("twodLayerBtn_%1").arg(slot));
        swBtn->setFixedSize(40, 26);
        swBtn->setAutoDefault(false);
        const QString bg = QString::fromStdString(layInfo.color);
        swBtn->setToolTip(QStringLiteral("Layer %1 (%2)").arg(slot).arg(
            layInfo.intent == LayerIntent::Engrave ? "Mark / Engrave" : "Cut"));
        swBtn->setStyleSheet(QStringLiteral(
            "QPushButton { background:%1; color:#0f172a; font:bold 11px 'Segoe UI'; border:2px solid %2; }")
            .arg(bg, slot == activeLayerSlot_ ? "#0f172a" : "#94a3b8"));
        connect(swBtn, &QPushButton::clicked, this, [this, slot] {
            activeLayerSlot_ = slot;
            for (int i = 0; i < static_cast<int>(layerSwatchBtns_.size()); ++i) {
                const QString c = QString::fromStdString(controller_.layerProject().layers[static_cast<std::size_t>(i)].color);
                layerSwatchBtns_[static_cast<std::size_t>(i)]->setStyleSheet(QStringLiteral(
                    "QPushButton { background:%1; color:#0f172a; font:bold 11px 'Segoe UI'; border:2px solid %2; }")
                    .arg(c, (i + 1 == activeLayerSlot_) ? "#0f172a" : "#94a3b8"));
            }
            if (!selectedEditIndices_.empty() || !selectedBaseIndices_.empty()) {
                assignSelectedToLayer(slot);
            } else {
                appendCommandLog(QStringLiteral("Active drawing layer set to Layer %1.").arg(slot));
            }
        });
        layerSwatchBtns_.push_back(swBtn);
        lsLay->addWidget(swBtn);
    }
    lsLay->addStretch(1);
    midLay->addWidget(layerStrip);

    rootLay->addWidget(midWidget, 1);

    // 4. Bottom Command Log + Move step footer (matching 15-2d.png)
    commandLog_ = new QPlainTextEdit(this);
    commandLog_->setObjectName("twodCommandLog");
    commandLog_->setReadOnly(true);
    commandLog_->setFixedHeight(64);
    commandLog_->setStyleSheet(
        "QPlainTextEdit { background:#ffffff; border-top:1px solid #94a3b8; font:11px 'Consolas'; color:#15803d; }");
    rootLay->addWidget(commandLog_);

    auto *moveFooter = new QFrame(this);
    moveFooter->setObjectName("twodMoveFooter");
    moveFooter->setFixedHeight(28);
    moveFooter->setStyleSheet("QFrame#twodMoveFooter { background:#eceff3; border-top:1px solid #cbd5e1; }");
    auto *mfLay = new QHBoxLayout(moveFooter);
    mfLay->setContentsMargins(8, 2, 8, 2);
    mfLay->setSpacing(5);
    const SystemUnitMode initUnit = controller_.systemConfig().systemUnit;
    const bool initImp = (initUnit == SystemUnitMode::Imperial);
    mfLay->addWidget(new QLabel("Move", moveFooter));
    moveStepEdit_ = new QLineEdit(initImp ? QString::number(mmToSystemUnit(10.0, initUnit), 'f', 4)
                                          : QStringLiteral("10"), moveFooter);
    moveStepEdit_->setObjectName("twodMoveStepEdit");
    moveStepEdit_->setFixedWidth(56);
    mfLay->addWidget(moveStepEdit_);
    mfLay->addWidget(new QLabel(initImp ? "in" : "mm", moveFooter));
    mfLay->addSpacing(8);
    auto *nudgeL = new QPushButton(QStringLiteral("←"), moveFooter);
    auto *nudgeR = new QPushButton(QStringLiteral("→"), moveFooter);
    auto *nudgeU = new QPushButton(QStringLiteral("↑"), moveFooter);
    auto *nudgeD = new QPushButton(QStringLiteral("↓"), moveFooter);
    for (auto *nb : {nudgeL, nudgeR, nudgeU, nudgeD}) {
        nb->setFixedSize(26, 22);
        nb->setAutoDefault(false);
    }
    mfLay->addWidget(nudgeL);
    mfLay->addWidget(nudgeR);
    mfLay->addWidget(nudgeU);
    mfLay->addWidget(nudgeD);
    mfLay->addStretch(1);
    rootLay->addWidget(moveFooter);

    // Wire ribbon & QAT actions
    connect(qatImportBtn, &QPushButton::clicked, this, &TwoDEditingDialog::openImportDxfInto2D);
    connect(undoBtn_, &QPushButton::clicked, this, &TwoDEditingDialog::editorUndo);
    connect(redoBtn_, &QPushButton::clicked, this, &TwoDEditingDialog::editorRedo);
    connect(actFit2D, &QAction::triggered, this, [this] { canvas_->fitSheet(); previewViewer_->fitAll(); });
    connect(actShowSerial2D, &QAction::toggled, this, [this](bool on) { show2DSerials_ = on; canvas_->update(); });
    connect(actShowDir2D, &QAction::toggled, this, [this](bool on) { show2DDirection_ = on; canvas_->update(); });
    connect(measureBtn_, &QToolButton::clicked, this, [this](bool on) {
        setToolMode(on ? ToolMode::Measure : ToolMode::Select);
    });
    connect(toolLineBtn_, &QToolButton::clicked, this, [this](bool on) {
        setToolMode(on ? ToolMode::Line : ToolMode::Select);
    });
    connect(toolRectBtn_, &QToolButton::clicked, this, [this](bool on) {
        setToolMode(on ? ToolMode::Rectangle : ToolMode::Select);
    });
    connect(toolCircleBtn_, &QToolButton::clicked, this, [this](bool on) {
        setToolMode(on ? ToolMode::Circle : ToolMode::Select);
    });
    connect(toolPolyBtn_, &QToolButton::clicked, this, [this](bool on) {
        setToolMode(on ? ToolMode::Polyline : ToolMode::Select);
    });

    connect(sizeBtn, &QToolButton::clicked, this, &TwoDEditingDialog::openSizeDialog);
    connect(arrayBtn, &QToolButton::clicked, this, &TwoDEditingDialog::openArrayDialog);
    connect(actMirror, &QAction::triggered, this, [this] { openTransformDialog(0); });
    connect(actRotate, &QAction::triggered, this, [this] { openTransformDialog(1); });
    connect(actTranslate, &QAction::triggered, this, [this] { openTransformDialog(2); });
    connect(posBtn, &QToolButton::clicked, this, &TwoDEditingDialog::openPositionSettingsDialog);
    connect(snapBtn, &QToolButton::clicked, this, &TwoDEditingDialog::openSnapSettingsDialog);
    connect(actProcL1, &QAction::triggered, this, [this] { assignSelectedToLayer(1); });
    connect(actProcL8, &QAction::triggered, this, [this] { assignSelectedToLayer(8); });
    connect(actProcRev, &QAction::triggered, this, [this] { reverseSelectedContours(); });
    connect(manSortBtn, &QToolButton::clicked, this, &TwoDEditingDialog::moveSelectedContourFirstInSort);

    // Arrow nudges match the 2D sheet axes: Left/Right = perimeter S, Up/Down = axial length X
    const auto parseStepMm = [this] {
        const auto um = controller_.systemConfig().systemUnit;
        const double defU = mmToSystemUnit(10.0, um);
        return std::abs(systemUnitToMm(parseDbl(moveStepEdit_, defU), um));
    };
    connect(nudgeL, &QPushButton::clicked, this, [this, parseStepMm] {
        applyTranslateToSelected(0.0, -parseStepMm());
    });
    connect(nudgeR, &QPushButton::clicked, this, [this, parseStepMm] {
        applyTranslateToSelected(0.0, +parseStepMm());
    });
    connect(nudgeU, &QPushButton::clicked, this, [this, parseStepMm] {
        applyTranslateToSelected(+parseStepMm(), 0.0);
    });
    connect(nudgeD, &QPushButton::clicked, this, [this, parseStepMm] {
        applyTranslateToSelected(-parseStepMm(), 0.0);
    });

    connect(actSave, &QAction::triggered, this, [this] {
        QString err;
        if (!saveAndClose(&err)) {
            appendCommandLog(err, true);
        }
    });
    connect(actCancel, &QAction::triggered, this, &QDialog::reject);
}

void TwoDEditingDialog::loadActivePart() {
    const auto ws = controller_.layerWorkspace();
    targetPartId_ = ws.partId;
    const auto &doc = controller_.doc();
    const auto srcIt = std::find_if(doc.library.begin(), doc.library.end(),
                                    [&](const auto &p) { return p.id == targetPartId_; });
    const auto partIt = std::find_if(doc.layerProject.parts.begin(), doc.layerProject.parts.end(),
                                     [&](const auto &p) { return p.id == targetPartId_; });
    if (srcIt == doc.library.end() || partIt == doc.layerProject.parts.end()) return;

    partProfile_ = srcIt->profile;
    perimeterMm_ = std::max(1.0, partProfile_.perimeter());
    edits_ = srcIt->geometry.twoDEdits;

    // Extract base features (excluding previously appended twoDEdits) for unfolded display
    LibraryPart cleanBase;
    try {
        if (srcIt->geometry.isDrawn() && srcIt->geometry.drawSpec) {
            cleanBase = buildParametricSource(*srcIt->geometry.drawSpec, srcIt->seamAngle);
        } else if (srcIt->geometry.isDXF()) {
            cleanBase = *srcIt;
            cleanBase.geometry.twoDEdits.clear();
            auto mapper = GeometryFactory::createSurfaceMapper();
            mapper->setTubeProfile(cleanBase.profile);
            mapper->setSeamAngle(cleanBase.seamAngle);
            DxfWrapStage wrap;
            auto wrapped = wrap.execute(cleanBase.geometry, cleanBase.profile, *mapper);
            if (wrapped.success) cleanBase.features = std::move(wrapped.features);
        } else {
            cleanBase = *srcIt;
            std::erase_if(cleanBase.features.features, [](const CutFeature &f) {
                return !f.sourceCurves.curves.empty() &&
                       f.sourceCurves.curves.front().sourceKey.rfind("twod:", 0) == 0;
            });
            auto mapper = GeometryFactory::createSurfaceMapper();
            mapper->setTubeProfile(cleanBase.profile);
            mapper->setSeamAngle(cleanBase.seamAngle);
            for (auto &f : cleanBase.features.features) {
                if (f.boundary2D.points.empty() && !f.boundary3D.points.empty()) {
                    f.boundary2D.points = mapper->batchTo2D(f.boundary3D.points);
                }
            }
        }
    } catch (...) {
        cleanBase = *srcIt;
    }

    baseFeatures_ = std::move(cleanBase.features);
    baseContourLayers_.clear();
    for (const auto &c : partIt->contours) {
        baseContourLayers_.push_back({c.localId, c.layerId});
    }
    appendCommandLog(QStringLiteral("Loaded part '%1' (Length %2 mm, Perimeter %3 mm).")
                     .arg(QString::fromStdString(srcIt->name))
                     .arg(partProfile_.length, 0, 'f', 2)
                     .arg(perimeterMm_, 0, 'f', 2));
}

void TwoDEditingDialog::setToolMode(ToolMode mode) {
    toolMode_ = mode;
    canvas_->cancelActiveDrawing();
    measureBtn_->setChecked(mode == ToolMode::Measure);
    toolLineBtn_->setChecked(mode == ToolMode::Line);
    toolRectBtn_->setChecked(mode == ToolMode::Rectangle);
    toolCircleBtn_->setChecked(mode == ToolMode::Circle);
    toolPolyBtn_->setChecked(mode == ToolMode::Polyline);
    if (mode != ToolMode::Select) {
        const char *name = mode == ToolMode::Measure ? "Measure" :
                           mode == ToolMode::Line ? "Line" :
                           mode == ToolMode::Rectangle ? "Rectangle" :
                           mode == ToolMode::Circle ? "Circle" : "Polyline";
        appendCommandLog(QStringLiteral("Command: %1").arg(name));
    }
    canvas_->update();
}

void TwoDEditingDialog::pushEditorUndo() {
    undoStack_.push_back({edits_, baseLayerOverrides_});
    redoStack_.clear();
    updateUndoRedoButtons();
}

void TwoDEditingDialog::updateUndoRedoButtons() {
    if (undoBtn_) undoBtn_->setEnabled(!undoStack_.empty());
    if (redoBtn_) redoBtn_->setEnabled(!redoStack_.empty());
}

void TwoDEditingDialog::editorUndo() {
    if (undoStack_.empty()) return;
    redoStack_.push_back({edits_, baseLayerOverrides_});
    auto prev = std::move(undoStack_.back());
    undoStack_.pop_back();
    edits_ = std::move(prev.edits);
    baseLayerOverrides_ = std::move(prev.baseLayerOverrides);
    selectedEditIndices_.clear();
    updateUndoRedoButtons();
    refreshAllViews();
    appendCommandLog("Undo: 2D edit");
}

void TwoDEditingDialog::editorRedo() {
    if (redoStack_.empty()) return;
    undoStack_.push_back({edits_, baseLayerOverrides_});
    auto next = std::move(redoStack_.back());
    redoStack_.pop_back();
    edits_ = std::move(next.edits);
    baseLayerOverrides_ = std::move(next.baseLayerOverrides);
    selectedEditIndices_.clear();
    updateUndoRedoButtons();
    refreshAllViews();
    appendCommandLog("Redo: 2D edit");
}

void TwoDEditingDialog::addLineContour(Vec2 p0, Vec2 p1, int layerSlot) {
    if (std::hypot(p1.x - p0.x, p1.y - p0.y) <= tol::coincident) return;
    pushEditorUndo();
    const int slot = std::clamp(layerSlot, 1, 8);
    const auto &lay = controller_.layerProject().layers[static_cast<std::size_t>(slot - 1)];
    // Open line requires Engrave layer on closed tubes; auto-route to Layer 8 if Cut layer was active
    const int effSlot = (lay.intent == LayerIntent::Engrave) ? slot : 8;
    CamTwoDContour c;
    c.layerId = layerId(effSlot);
    c.isMark = true;
    c.closed = false;
    CamTwoDPrimitive pr;
    pr.isArc = false;
    pr.start = p0;
    pr.end = p1;
    c.primitives.push_back(pr);
    edits_.push_back(std::move(c));
    selectedEditIndices_ = {static_cast<int>(edits_.size()) - 1};
    refreshAllViews();
    appendCommandLog(QStringLiteral("Added Line on Layer %1.").arg(effSlot));
}

void TwoDEditingDialog::addRectContour(Vec2 cornerA, Vec2 cornerB, int layerSlot) {
    const double x0 = std::min(cornerA.x, cornerB.x);
    const double x1 = std::max(cornerA.x, cornerB.x);
    const double y0 = std::min(cornerA.y, cornerB.y);
    const double y1 = std::max(cornerA.y, cornerB.y);
    if (x1 - x0 <= tol::coincident || y1 - y0 <= tol::coincident) return;

    pushEditorUndo();
    const int slot = std::clamp(layerSlot, 1, 8);
    const auto &lay = controller_.layerProject().layers[static_cast<std::size_t>(slot - 1)];
    CamTwoDContour c;
    c.layerId = layerId(slot);
    c.isMark = (lay.intent == LayerIntent::Engrave);
    c.closed = true;
    const Vec2 pts[4] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
    for (int i = 0; i < 4; ++i) {
        CamTwoDPrimitive pr;
        pr.isArc = false;
        pr.start = pts[i];
        pr.end = pts[(i + 1) % 4];
        c.primitives.push_back(pr);
    }
    edits_.push_back(std::move(c));
    selectedEditIndices_ = {static_cast<int>(edits_.size()) - 1};
    refreshAllViews();
    appendCommandLog(QStringLiteral("Added Rectangle (%1 × %2 mm) on Layer %3.")
                     .arg(x1 - x0, 0, 'f', 2).arg(y1 - y0, 0, 'f', 2).arg(slot));
}

void TwoDEditingDialog::addCircleContour(Vec2 center, double radiusMm, int layerSlot) {
    if (!std::isfinite(radiusMm) || radiusMm <= 0.2) return;
    pushEditorUndo();
    const int slot = std::clamp(layerSlot, 1, 8);
    const auto &lay = controller_.layerProject().layers[static_cast<std::size_t>(slot - 1)];
    CamTwoDContour c;
    c.layerId = layerId(slot);
    c.isMark = (lay.intent == LayerIntent::Engrave);
    c.closed = true;

    CamTwoDPrimitive h1;
    h1.isArc = true;
    h1.center = center;
    h1.radiusMm = radiusMm;
    h1.start = {center.x + radiusMm, center.y};
    h1.end = {center.x - radiusMm, center.y};
    h1.sweepDeg = 180.0;

    CamTwoDPrimitive h2 = h1;
    h2.start = {center.x - radiusMm, center.y};
    h2.end = {center.x + radiusMm, center.y};
    h2.sweepDeg = 180.0;

    c.primitives.push_back(h1);
    c.primitives.push_back(h2);
    edits_.push_back(std::move(c));
    selectedEditIndices_ = {static_cast<int>(edits_.size()) - 1};
    refreshAllViews();
    appendCommandLog(QStringLiteral("Added Circle (D=%1 mm) on Layer %2.").arg(2.0 * radiusMm, 0, 'f', 2).arg(slot));
}

void TwoDEditingDialog::addPolylineContour(const std::vector<Vec2> &pts, bool closed, int layerSlot) {
    if (pts.size() < 2) return;
    pushEditorUndo();
    const int slot = std::clamp(layerSlot, 1, 8);
    const auto &lay = controller_.layerProject().layers[static_cast<std::size_t>(slot - 1)];
    const int effSlot = (closed || lay.intent == LayerIntent::Engrave) ? slot : 8;

    CamTwoDContour c;
    c.layerId = layerId(effSlot);
    c.isMark = (controller_.layerProject().layers[static_cast<std::size_t>(effSlot - 1)].intent == LayerIntent::Engrave);
    c.closed = closed;
    for (std::size_t i = 1; i < pts.size(); ++i) {
        if (std::hypot(pts[i].x - pts[i - 1].x, pts[i].y - pts[i - 1].y) <= tol::coincident) continue;
        CamTwoDPrimitive pr;
        pr.isArc = false;
        pr.start = pts[i - 1];
        pr.end = pts[i];
        c.primitives.push_back(pr);
    }
    if (closed && !c.primitives.empty()) {
        const Vec2 first = c.primitives.front().start;
        const Vec2 last = c.primitives.back().end;
        if (std::hypot(first.x - last.x, first.y - last.y) > tol::coincident) {
            CamTwoDPrimitive cl;
            cl.isArc = false;
            cl.start = last;
            cl.end = first;
            c.primitives.push_back(cl);
        } else {
            c.primitives.back().end = first;
        }
    }
    if (c.primitives.empty()) return;
    edits_.push_back(std::move(c));
    selectedEditIndices_ = {static_cast<int>(edits_.size()) - 1};
    refreshAllViews();
    appendCommandLog(QStringLiteral("Added %1 Polyline on Layer %2.")
                     .arg(closed ? "closed" : "open").arg(effSlot));
}

void TwoDEditingDialog::selectEditContour(int editIdx, bool append) {
    if (!append) selectedEditIndices_.clear();
    if (editIdx >= 0 && editIdx < static_cast<int>(edits_.size())) {
        selectedEditIndices_.insert(editIdx);
    }
    if (transformBtn_) transformBtn_->setEnabled(!selectedEditIndices_.empty());
    canvas_->update();
}

bool TwoDEditingDialog::deleteSelectedContours() {
    if (selectedEditIndices_.empty()) return false;
    pushEditorUndo();
    for (auto it = selectedEditIndices_.rbegin(); it != selectedEditIndices_.rend(); ++it) {
        if (*it >= 0 && *it < static_cast<int>(edits_.size())) {
            edits_.erase(edits_.begin() + *it);
        }
    }
    selectedEditIndices_.clear();
    refreshAllViews();
    appendCommandLog("Deleted selected 2D contour(s).");
    return true;
}

bool TwoDEditingDialog::applySizeToSelected(double newWidthXMm, double newHeightSMm) {
    if (selectedEditIndices_.empty() || newWidthXMm <= 0.1 || newHeightSMm <= 0.1) {
        appendCommandLog("Select at least one 2D contour and enter positive dimensions.", true);
        return false;
    }
    TwoDBounds unionBox;
    for (int idx : selectedEditIndices_) {
        if (idx >= 0 && idx < static_cast<int>(edits_.size())) {
            const TwoDBounds cb = contourBounds(edits_[static_cast<std::size_t>(idx)]);
            if (cb.valid()) {
                unionBox.include({cb.minX, cb.minY});
                unionBox.include({cb.maxX, cb.maxY});
            }
        }
    }
    if (!unionBox.valid()) return false;
    const double sx = unionBox.width() > 1e-6 ? (newWidthXMm / unionBox.width()) : 1.0;
    const double sy = unionBox.height() > 1e-6 ? (newHeightSMm / unionBox.height()) : 1.0;
    const Vec2 ctr = unionBox.center();

    pushEditorUndo();
    const auto scalePt = [&](Vec2 p) -> Vec2 {
        return {ctr.x + (p.x - ctr.x) * sx, ctr.y + (p.y - ctr.y) * sy};
    };
    for (int idx : selectedEditIndices_) {
        auto &ed = edits_[static_cast<std::size_t>(idx)];
        if (std::abs(sx - sy) <= 1e-6) {
            for (auto &pr : ed.primitives) {
                pr.start = scalePt(pr.start);
                pr.end = scalePt(pr.end);
                if (pr.isArc) {
                    pr.center = scalePt(pr.center);
                    pr.radiusMm *= sx;
                }
            }
        } else {
            // Non-uniform scale converts arcs cleanly into dense polyline segments
            std::vector<CamTwoDPrimitive> poly;
            for (const auto &pr : ed.primitives) {
                const int n = pr.isArc ? 36 : 1;
                Vec2 prev = scalePt(pr.start);
                for (int i = 1; i <= n; ++i) {
                    const Vec2 cur = scalePt(evalPrim(pr, static_cast<double>(i) / static_cast<double>(n)));
                    if (std::hypot(cur.x - prev.x, cur.y - prev.y) > tol::coincident) {
                        CamTwoDPrimitive seg;
                        seg.isArc = false;
                        seg.start = prev;
                        seg.end = cur;
                        poly.push_back(seg);
                        prev = cur;
                    }
                }
            }
            if (ed.closed && !poly.empty()) poly.back().end = poly.front().start;
            ed.primitives = std::move(poly);
        }
    }
    refreshAllViews();
    appendCommandLog(QStringLiteral("Resized selection to %1 × %2 mm.").arg(newWidthXMm, 0, 'f', 2).arg(newHeightSMm, 0, 'f', 2));
    return true;
}

bool TwoDEditingDialog::applyArrayToSelected(int countX, int countY, double pitchXMm, double pitchYMm) {
    if (selectedEditIndices_.empty() || countX < 1 || countY < 1 || countX * countY > 128) {
        appendCommandLog("Select 2D contour(s) and specify valid array counts (<= 128).", true);
        return false;
    }
    if (countX == 1 && countY == 1) return true;
    pushEditorUndo();
    std::vector<CamTwoDContour> clones;
    for (int ix = 0; ix < countX; ++ix) {
        for (int iy = 0; iy < countY; ++iy) {
            if (ix == 0 && iy == 0) continue;
            const double dx = ix * pitchXMm;
            const double dy = iy * pitchYMm;
            for (int idx : selectedEditIndices_) {
                if (idx < 0 || idx >= static_cast<int>(edits_.size())) continue;
                CamTwoDContour copy = edits_[static_cast<std::size_t>(idx)];
                for (auto &pr : copy.primitives) {
                    pr.start.x += dx; pr.start.y += dy;
                    pr.end.x += dx;   pr.end.y += dy;
                    pr.center.x += dx; pr.center.y += dy;
                }
                clones.push_back(std::move(copy));
            }
        }
    }
    edits_.insert(edits_.end(), std::make_move_iterator(clones.begin()), std::make_move_iterator(clones.end()));
    refreshAllViews();
    appendCommandLog(QStringLiteral("Created %1×%2 array.").arg(countX).arg(countY));
    return true;
}

bool TwoDEditingDialog::applyMirrorToSelected(bool mirrorAlongX) {
    if (selectedEditIndices_.empty()) {
        appendCommandLog("Select 2D contour(s) to mirror.", true);
        return false;
    }
    TwoDBounds box;
    for (int idx : selectedEditIndices_) {
        const TwoDBounds cb = contourBounds(edits_[static_cast<std::size_t>(idx)]);
        if (cb.valid()) { box.include({cb.minX, cb.minY}); box.include({cb.maxX, cb.maxY}); }
    }
    if (!box.valid()) return false;
    const Vec2 ctr = box.center();
    pushEditorUndo();
    const auto mir = [&](Vec2 p) -> Vec2 {
        return mirrorAlongX ? Vec2{2.0 * ctr.x - p.x, p.y} : Vec2{p.x, 2.0 * ctr.y - p.y};
    };
    for (int idx : selectedEditIndices_) {
        auto &ed = edits_[static_cast<std::size_t>(idx)];
        for (auto &pr : ed.primitives) {
            pr.start = mir(pr.start);
            pr.end = mir(pr.end);
            if (pr.isArc) {
                pr.center = mir(pr.center);
                pr.sweepDeg = -pr.sweepDeg;
            }
        }
    }
    refreshAllViews();
    appendCommandLog(mirrorAlongX ? "Mirrored selection horizontally." : "Mirrored selection vertically.");
    return true;
}

bool TwoDEditingDialog::applyRotateToSelected(double angleDeg) {
    if (selectedEditIndices_.empty()) {
        appendCommandLog("Select 2D contour(s) to rotate.", true);
        return false;
    }
    TwoDBounds box;
    for (int idx : selectedEditIndices_) {
        const TwoDBounds cb = contourBounds(edits_[static_cast<std::size_t>(idx)]);
        if (cb.valid()) { box.include({cb.minX, cb.minY}); box.include({cb.maxX, cb.maxY}); }
    }
    if (!box.valid()) return false;
    const Vec2 ctr = box.center();
    const double rad = angleDeg * M_PI / 180.0;
    const double c = std::cos(rad);
    const double s = std::sin(rad);
    const auto rot = [&](Vec2 p) -> Vec2 {
        const double dx = p.x - ctr.x;
        const double dy = p.y - ctr.y;
        return {ctr.x + dx * c - dy * s, ctr.y + dx * s + dy * c};
    };
    pushEditorUndo();
    for (int idx : selectedEditIndices_) {
        auto &ed = edits_[static_cast<std::size_t>(idx)];
        for (auto &pr : ed.primitives) {
            pr.start = rot(pr.start);
            pr.end = rot(pr.end);
            if (pr.isArc) pr.center = rot(pr.center);
        }
    }
    refreshAllViews();
    appendCommandLog(QStringLiteral("Rotated selection by %1°.").arg(angleDeg, 0, 'f', 2));
    return true;
}

bool TwoDEditingDialog::applyTranslateToSelected(double dxMm, double dsMm) {
    if (selectedEditIndices_.empty()) {
        appendCommandLog("Select 2D contour(s) to move.", true);
        return false;
    }
    pushEditorUndo();
    for (int idx : selectedEditIndices_) {
        auto &ed = edits_[static_cast<std::size_t>(idx)];
        for (auto &pr : ed.primitives) {
            pr.start.x += dxMm; pr.start.y += dsMm;
            pr.end.x += dxMm;   pr.end.y += dsMm;
            pr.center.x += dxMm; pr.center.y += dsMm;
        }
    }
    refreshAllViews();
    appendCommandLog(QStringLiteral("Moved selection by (%1, %2) mm.").arg(dxMm, 0, 'f', 2).arg(dsMm, 0, 'f', 2));
    return true;
}

bool TwoDEditingDialog::assignSelectedToLayer(int layerSlot) {
    const int slot = std::clamp(layerSlot, 1, 8);
    const auto &lay = controller_.layerProject().layers[static_cast<std::size_t>(slot - 1)];
    const bool isEngrave = (lay.intent == LayerIntent::Engrave);

    for (int idx : selectedEditIndices_) {
        if (idx >= 0 && idx < static_cast<int>(edits_.size())) {
            if (!edits_[static_cast<std::size_t>(idx)].closed && !isEngrave && !partProfile_.isOpenProfile()) {
                appendCommandLog("Open 2D contours cannot be assigned to a Cut layer; choose Layer 8 (Mark).", true);
                return false;
            }
        }
    }

    pushEditorUndo();
    const std::string targetId = layerId(slot);
    for (int idx : selectedEditIndices_) {
        if (idx >= 0 && idx < static_cast<int>(edits_.size())) {
            edits_[static_cast<std::size_t>(idx)].layerId = targetId;
            edits_[static_cast<std::size_t>(idx)].isMark = isEngrave;
        }
    }
    for (int bIdx : selectedBaseIndices_) {
        if (bIdx >= 0 && bIdx < static_cast<int>(baseFeatures_.features.size())) {
            const auto &bf = baseFeatures_.features[static_cast<std::size_t>(bIdx)];
            if (!bf.isClosed && !isEngrave && !partProfile_.isOpenProfile()) continue;
            const std::string key = std::to_string(bf.id);
            auto it = std::find_if(baseLayerOverrides_.begin(), baseLayerOverrides_.end(),
                                   [&](const auto &kv) { return kv.first == key; });
            if (it != baseLayerOverrides_.end()) it->second = targetId;
            else baseLayerOverrides_.push_back({key, targetId});
        }
    }
    refreshAllViews();
    appendCommandLog(QStringLiteral("Assigned selection to Layer %1.").arg(slot));
    return true;
}

void TwoDEditingDialog::refreshAllViews() {
    if (transformBtn_) transformBtn_->setEnabled(!selectedEditIndices_.empty());
    canvas_->update();
    if (targetPartId_.empty()) return;

    const auto &doc = controller_.doc();
    const auto srcIt = std::find_if(doc.library.begin(), doc.library.end(),
                                    [&](const auto &p) { return p.id == targetPartId_; });
    if (srcIt == doc.library.end()) return;

    try {
        LibraryPart previewPart = *srcIt;
        if (previewPart.geometry.isDrawn() && previewPart.geometry.drawSpec) {
            previewPart = buildParametricSource(*previewPart.geometry.drawSpec, previewPart.seamAngle);
        } else if (previewPart.geometry.isDXF()) {
            previewPart.geometry.twoDEdits.clear();
            auto mapper = GeometryFactory::createSurfaceMapper();
            mapper->setTubeProfile(previewPart.profile);
            mapper->setSeamAngle(previewPart.seamAngle);
            DxfWrapStage wrap;
            auto wrapped = wrap.execute(previewPart.geometry, previewPart.profile, *mapper);
            if (wrapped.success) previewPart.features = std::move(wrapped.features);
        } else if (previewPart.geometry.isSTEP()) {
            std::erase_if(previewPart.features.features, [](const CutFeature &f) {
                return !f.sourceCurves.curves.empty() &&
                       f.sourceCurves.curves.front().sourceKey.rfind("twod:", 0) == 0;
            });
        }
        if (!edits_.empty()) {
            appendTwoDEditsToFeatures(previewPart, edits_);
        }
        previewViewer_->clearAll();
        previewViewer_->setShowTube(true);
        if (!previewViewer_->displaySourceGeometry(srcIt->geometry, srcIt->acceptedAsset)) {
            previewViewer_->displayTube(previewPart.profile);
        }
        previewViewer_->displayFeatureBoundaries(previewPart.features);
        previewViewer_->fitAll();
    } catch (const std::exception &e) {
        appendCommandLog(QString::fromUtf8(e.what()), true);
    }
}

void TwoDEditingDialog::appendCommandLog(const QString &line, bool isError) {
    if (!commandLog_) return;
    commandLog_->appendPlainText((isError ? QStringLiteral("[Error] ") : QStringLiteral("> ")) + line);
}

bool TwoDEditingDialog::importDxfFromPath(const QString &path, QString *errorOut) {
    if (path.isEmpty()) {
        if (errorOut) *errorOut = QStringLiteral("DXF path is empty.");
        return false;
    }
    auto reader = GeometryFactory::createDxfReader();
    DxfImportStage stage(true, 0.005);
    const auto res = stage.execute(path.toStdWString(), *reader);
    if (!res.success) {
        const QString msg = QString::fromStdString(res.errorMessage);
        if (errorOut) *errorOut = msg;
        appendCommandLog(msg, true);
        return false;
    }
    pushEditorUndo();
    int added = 0;
    // Unfolded 2D sheet convention: horizontal DXF X -> perimeter sMm (uv.y),
    // vertical DXF Y -> axial tube length xMm (uv.x), reversing arc sweep sign.
    const auto mapDxfToSheet = [](Vec2 pt) -> Vec2 {
        return {pt.y, pt.x};
    };
    const auto appendGroup = [&](const std::vector<Contour2D> &group, bool isMark) {
        for (const auto &c2d : group) {
            if (c2d.sourceCurves.empty()) continue;
            CamTwoDContour ed;
            ed.closed = c2d.isClosed;
            ed.isMark = isMark || !c2d.isClosed;
            ed.layerId = ed.isMark ? layerId(8) : layerId(1);
            for (const auto &sc : c2d.sourceCurves) {
                CamTwoDPrimitive pr;
                if (const auto *ln = std::get_if<SourceLine2D>(&sc.geometry)) {
                    pr.isArc = false;
                    pr.start = mapDxfToSheet(ln->start);
                    pr.end = mapDxfToSheet(ln->end);
                    ed.primitives.push_back(pr);
                } else if (const auto *ar = std::get_if<SourceArc2D>(&sc.geometry)) {
                    pr.isArc = true;
                    pr.start = mapDxfToSheet(ar->start);
                    pr.end = mapDxfToSheet(ar->end);
                    pr.center = mapDxfToSheet(ar->center);
                    pr.radiusMm = ar->radiusMm;
                    pr.sweepDeg = -ar->sweepDeg;
                    ed.primitives.push_back(pr);
                }
            }
            if (!ed.primitives.empty()) {
                edits_.push_back(std::move(ed));
                ++added;
            }
        }
    };
    appendGroup(res.cutContours, false);
    appendGroup(res.engraveContours, true);
    appendGroup(res.markContours, true);
    refreshAllViews();
    appendCommandLog(QStringLiteral("Imported %1 contour(s) from DXF.").arg(added));
    return true;
}

void TwoDEditingDialog::openImportDxfInto2D() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Import 2D DXF", QString(), "DXF files (*.dxf);;All files (*)");
    if (path.isEmpty()) return;
    importDxfFromPath(path);
}

void TwoDEditingDialog::openSizeDialog() {
    if (selectedEditIndices_.empty()) {
        appendCommandLog("Select at least one 2D contour before resizing.", true);
        return;
    }
    TwoDBounds box;
    for (int idx : selectedEditIndices_) {
        const TwoDBounds cb = contourBounds(edits_[static_cast<std::size_t>(idx)]);
        if (cb.valid()) { box.include({cb.minX, cb.minY}); box.include({cb.maxX, cb.maxY}); }
    }
    const auto um = controller_.systemConfig().systemUnit;
    const bool isImp = (um == SystemUnitMode::Imperial);
    const int dec = isImp ? 4 : 2;
    const QString unitTag = isImp ? QStringLiteral("in") : QStringLiteral("mm");
    const double curWU = mmToSystemUnit(std::max(1.0, box.width()), um);
    const double curHU = mmToSystemUnit(std::max(1.0, box.height()), um);

    QDialog dlg(this);
    dlg.setWindowTitle("Size");
    dlg.setFixedSize(250, 140);
    auto *lay = new QVBoxLayout(&dlg);
    auto *grid = new QGridLayout();
    grid->addWidget(new QLabel("Width (X):", &dlg), 0, 0);
    auto *wEd = new QLineEdit(QString::number(curWU, 'f', dec), &dlg);
    grid->addWidget(wEd, 0, 1);
    grid->addWidget(new QLabel(unitTag, &dlg), 0, 2);
    grid->addWidget(new QLabel("Height (S):", &dlg), 1, 0);
    auto *hEd = new QLineEdit(QString::number(curHU, 'f', dec), &dlg);
    grid->addWidget(hEd, 1, 1);
    grid->addWidget(new QLabel(unitTag, &dlg), 1, 2);
    lay->addLayout(grid);
    auto *btns = new QHBoxLayout();
    btns->addStretch(1);
    auto *ok = new QPushButton("OK", &dlg);
    auto *cancel = new QPushButton("Cancel", &dlg);
    btns->addWidget(ok); btns->addWidget(cancel);
    lay->addLayout(btns);
    connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        applySizeToSelected(systemUnitToMm(parseDbl(wEd, curWU), um),
                            systemUnitToMm(parseDbl(hEd, curHU), um));
    }
}

void TwoDEditingDialog::openArrayDialog() {
    if (selectedEditIndices_.empty()) {
        appendCommandLog("Select at least one 2D contour before creating an array.", true);
        return;
    }
    const auto um = controller_.systemConfig().systemUnit;
    const bool isImp = (um == SystemUnitMode::Imperial);
    const QString unitTag = isImp ? QStringLiteral("in") : QStringLiteral("mm");
    const double defPxU = mmToSystemUnit(25.0, um);
    const double defPyU = mmToSystemUnit(20.0, um);

    QDialog dlg(this);
    dlg.setWindowTitle("Array");
    dlg.setFixedSize(276, 178);
    auto *lay = new QVBoxLayout(&dlg);
    auto *grid = new QGridLayout();
    grid->addWidget(new QLabel("Columns (X):", &dlg), 0, 0);
    auto *cxSpin = new QSpinBox(&dlg); cxSpin->setRange(1, 32); cxSpin->setValue(3);
    grid->addWidget(cxSpin, 0, 1);
    grid->addWidget(new QLabel("Rows (S):", &dlg), 1, 0);
    auto *cySpin = new QSpinBox(&dlg); cySpin->setRange(1, 32); cySpin->setValue(1);
    grid->addWidget(cySpin, 1, 1);
    grid->addWidget(new QLabel(QStringLiteral("Pitch X (%1):").arg(unitTag), &dlg), 2, 0);
    auto *pxEd = new QLineEdit(isImp ? QString::number(defPxU, 'f', 4) : QStringLiteral("25"), &dlg);
    grid->addWidget(pxEd, 2, 1);
    grid->addWidget(new QLabel(QStringLiteral("Pitch S (%1):").arg(unitTag), &dlg), 3, 0);
    auto *pyEd = new QLineEdit(isImp ? QString::number(defPyU, 'f', 4) : QStringLiteral("20"), &dlg);
    grid->addWidget(pyEd, 3, 1);
    lay->addLayout(grid);
    auto *btns = new QHBoxLayout();
    btns->addStretch(1);
    auto *ok = new QPushButton("OK", &dlg);
    auto *cancel = new QPushButton("Cancel", &dlg);
    btns->addWidget(ok); btns->addWidget(cancel);
    lay->addLayout(btns);
    connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        applyArrayToSelected(cxSpin->value(), cySpin->value(),
                             systemUnitToMm(parseDbl(pxEd, defPxU), um),
                             systemUnitToMm(parseDbl(pyEd, defPyU), um));
    }
}

void TwoDEditingDialog::openTransformDialog(int initialMode) {
    if (selectedEditIndices_.empty()) {
        appendCommandLog("Select at least one 2D contour before transforming.", true);
        return;
    }
    const auto um = controller_.systemConfig().systemUnit;
    const bool isImp = (um == SystemUnitMode::Imperial);
    const QString unitTag = isImp ? QStringLiteral("in") : QStringLiteral("mm");
    const double defDxU = mmToSystemUnit(10.0, um);

    QDialog dlg(this);
    dlg.setWindowTitle("Geometric Transformation");
    dlg.setFixedSize(284, 172);
    auto *lay = new QVBoxLayout(&dlg);
    auto *modeCombo = new QComboBox(&dlg);
    modeCombo->addItems({"Mirror Horizontal (X)", "Mirror Vertical (S)", "Rotate (deg)", "Translate (dX, dS)"});
    modeCombo->setCurrentIndex(initialMode == 0 ? 0 : (initialMode == 1 ? 2 : 3));
    lay->addWidget(modeCombo);
    auto *grid = new QGridLayout();
    grid->addWidget(new QLabel("Angle / dX:", &dlg), 0, 0);
    auto *v1Ed = new QLineEdit(initialMode == 1
                                   ? QStringLiteral("45")
                                   : (isImp ? QString::number(defDxU, 'f', 4) : QStringLiteral("10")), &dlg);
    grid->addWidget(v1Ed, 0, 1);
    grid->addWidget(new QLabel(QStringLiteral("dS (%1):").arg(unitTag), &dlg), 1, 0);
    auto *v2Ed = new QLineEdit("0", &dlg);
    grid->addWidget(v2Ed, 1, 1);
    lay->addLayout(grid);
    auto *btns = new QHBoxLayout();
    btns->addStretch(1);
    auto *ok = new QPushButton("OK", &dlg);
    auto *cancel = new QPushButton("Cancel", &dlg);
    btns->addWidget(ok); btns->addWidget(cancel);
    lay->addLayout(btns);
    connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        const int m = modeCombo->currentIndex();
        if (m == 0) applyMirrorToSelected(true);
        else if (m == 1) applyMirrorToSelected(false);
        else if (m == 2) applyRotateToSelected(parseDbl(v1Ed, 45.0));
        else applyTranslateToSelected(systemUnitToMm(parseDbl(v1Ed, defDxU), um),
                                      systemUnitToMm(parseDbl(v2Ed, 0.0), um));
    }
}

void TwoDEditingDialog::openSnapSettingsDialog() {
    const auto um = controller_.systemConfig().systemUnit;
    const bool isImp = (um == SystemUnitMode::Imperial);
    const QString unitTag = isImp ? QStringLiteral("in") : QStringLiteral("mm");
    const double curSnapU = mmToSystemUnit(snapGridMm_, um);

    QDialog dlg(this);
    dlg.setWindowTitle("Adsorption setting");
    dlg.setFixedSize(250, 128);
    auto *lay = new QVBoxLayout(&dlg);
    auto *chk = new QCheckBox("Enable grid snap", &dlg);
    chk->setChecked(snapEnabled_);
    lay->addWidget(chk);
    auto *row = new QHBoxLayout();
    row->addWidget(new QLabel(QStringLiteral("Grid step (%1):").arg(unitTag), &dlg));
    auto *ed = new QLineEdit(QString::number(curSnapU, 'f', isImp ? 4 : 2), &dlg);
    row->addWidget(ed);
    lay->addLayout(row);
    auto *btns = new QHBoxLayout();
    btns->addStretch(1);
    auto *ok = new QPushButton("OK", &dlg);
    auto *cancel = new QPushButton("Cancel", &dlg);
    btns->addWidget(ok); btns->addWidget(cancel);
    lay->addLayout(btns);
    connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        snapEnabled_ = chk->isChecked();
        snapGridMm_ = std::max(0.05, systemUnitToMm(parseDbl(ed, curSnapU), um));
    }
}

void TwoDEditingDialog::openPositionSettingsDialog() {
    if (selectedEditIndices_.empty()) {
        appendCommandLog("Select at least one 2D contour before setting position.", true);
        return;
    }
    TwoDBounds box;
    for (int idx : selectedEditIndices_) {
        const TwoDBounds cb = contourBounds(edits_[static_cast<std::size_t>(idx)]);
        if (cb.valid()) { box.include({cb.minX, cb.minY}); box.include({cb.maxX, cb.maxY}); }
    }
    if (!box.valid()) return;
    const Vec2 ctr = box.center();
    const auto um = controller_.systemConfig().systemUnit;
    const bool isImp = (um == SystemUnitMode::Imperial);
    const int dec = isImp ? 4 : 2;
    const QString unitTag = isImp ? QStringLiteral("in") : QStringLiteral("mm");
    const double curSU = mmToSystemUnit(ctr.y, um);
    const double curXU = mmToSystemUnit(ctr.x, um);

    QDialog dlg(this);
    dlg.setWindowTitle("Position settings");
    dlg.setFixedSize(268, 146);
    auto *lay = new QVBoxLayout(&dlg);
    auto *grid = new QGridLayout();
    grid->addWidget(new QLabel("Center X (Perimeter S):", &dlg), 0, 0);
    auto *sEd = new QLineEdit(QString::number(curSU, 'f', dec), &dlg);
    grid->addWidget(sEd, 0, 1);
    grid->addWidget(new QLabel(unitTag, &dlg), 0, 2);
    grid->addWidget(new QLabel("Center Y (Length L):", &dlg), 1, 0);
    auto *xEd = new QLineEdit(QString::number(curXU, 'f', dec), &dlg);
    grid->addWidget(xEd, 1, 1);
    grid->addWidget(new QLabel(unitTag, &dlg), 1, 2);
    lay->addLayout(grid);
    auto *btns = new QHBoxLayout();
    btns->addStretch(1);
    auto *ok = new QPushButton("OK", &dlg);
    auto *cancel = new QPushButton("Cancel", &dlg);
    btns->addWidget(ok); btns->addWidget(cancel);
    lay->addLayout(btns);
    connect(ok, &QPushButton::clicked, &dlg, &QDialog::accept);
    connect(cancel, &QPushButton::clicked, &dlg, &QDialog::reject);
    if (dlg.exec() == QDialog::Accepted) {
        const double targetSMm = systemUnitToMm(parseDbl(sEd, curSU), um);
        const double targetXMm = systemUnitToMm(parseDbl(xEd, curXU), um);
        applyTranslateToSelected(targetXMm - ctr.x, targetSMm - ctr.y);
    }
}

bool TwoDEditingDialog::reverseSelectedContours() {
    if (selectedEditIndices_.empty()) {
        appendCommandLog("Select at least one 2D contour to reverse.", true);
        return false;
    }
    pushEditorUndo();
    for (int idx : selectedEditIndices_) {
        if (idx < 0 || idx >= static_cast<int>(edits_.size())) continue;
        auto &ed = edits_[static_cast<std::size_t>(idx)];
        std::reverse(ed.primitives.begin(), ed.primitives.end());
        for (auto &pr : ed.primitives) {
            std::swap(pr.start, pr.end);
            if (pr.isArc) pr.sweepDeg = -pr.sweepDeg;
        }
    }
    refreshAllViews();
    appendCommandLog("Reversed selected 2D contour direction.");
    return true;
}

bool TwoDEditingDialog::moveSelectedContourFirstInSort() {
    if (selectedEditIndices_.empty() || edits_.size() <= 1) {
        appendCommandLog("Select a 2D contour when >= 2 editable contours exist to sort.", true);
        return false;
    }
    const int firstIdx = *selectedEditIndices_.begin();
    if (firstIdx <= 0 || firstIdx >= static_cast<int>(edits_.size())) return false;
    pushEditorUndo();
    CamTwoDContour moved = std::move(edits_[static_cast<std::size_t>(firstIdx)]);
    edits_.erase(edits_.begin() + firstIdx);
    edits_.insert(edits_.begin(), std::move(moved));
    selectedEditIndices_ = {0};
    refreshAllViews();
    appendCommandLog("Manual sort: moved selected contour to #1 in 2D edit order.");
    return true;
}

bool TwoDEditingDialog::saveAndClose(QString *errorOut) {
    QString err;
    if (!controller_.applyTwoDEdits(targetPartId_, edits_, baseLayerOverrides_, &err)) {
        if (errorOut) *errorOut = err;
        return false;
    }
    accept();
    return true;
}

} // namespace ltc
