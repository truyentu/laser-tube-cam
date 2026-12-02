#include "CreateNestedHolesDialog.h"

#include <QCheckBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <functional>

namespace ltc {
namespace {

bool parseFieldDouble(const QLineEdit *ed, double &outVal) {
    if (!ed) return false;
    QString s = ed->text().trimmed();
    if (s.endsWith("inch", Qt::CaseInsensitive)) s.chop(4);
    else if (s.endsWith("in", Qt::CaseInsensitive)) s.chop(2);
    else if (s.endsWith("mm", Qt::CaseInsensitive)) s.chop(2);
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

QString fmtVal(double v) {
    return QString::number(v, 'g', 8);
}

QString fmtLinearVal(double mmVal, SystemUnitMode unitMode) {
    return fmtVal(mmToSystemUnit(mmVal, unitMode));
}

QString nestedShapeLabel(NestedHoleShapeKind kind) {
    switch (kind) {
    case NestedHoleShapeKind::Circular: return "Circular hole";
    case NestedHoleShapeKind::Square: return "Square hole";
    case NestedHoleShapeKind::Elliptical: return "Elliptical hole";
    case NestedHoleShapeKind::Stadium: return "Stadium shape";
    }
    return "Circular hole";
}

enum class NestedGlyph {
    NewDoc,
    Circular,
    Square,
    Elliptical,
    Stadium,
    Adapt,
    Confirm
};

QIcon makeNestedIcon(NestedGlyph g) {
    QPixmap px(28, 28);
    px.fill(Qt::transparent);
    QPainter p(&px);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QPen bluePen(QColor("#1c64d1"), 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(bluePen);
    p.setBrush(Qt::NoBrush);

    switch (g) {
    case NestedGlyph::NewDoc:
        p.setBrush(QColor("#ffffff"));
        p.drawRoundedRect(QRectF(6, 3, 16, 22), 2, 2);
        p.drawLine(QPointF(14, 9), QPointF(14, 19));
        p.drawLine(QPointF(9, 14), QPointF(19, 14));
        break;
    case NestedGlyph::Circular:
        p.drawEllipse(QPointF(14, 14), 9.5, 9.5);
        break;
    case NestedGlyph::Square:
        p.drawRoundedRect(QRectF(5, 5, 18, 18), 2, 2);
        break;
    case NestedGlyph::Elliptical:
        p.drawEllipse(QPointF(14, 14), 10.5, 6.5);
        break;
    case NestedGlyph::Stadium:
        p.drawRoundedRect(QRectF(4, 8, 20, 12), 6, 6);
        break;
    case NestedGlyph::Adapt:
        p.drawLine(QPointF(5, 10), QPointF(5, 5));
        p.drawLine(QPointF(5, 5), QPointF(10, 5));
        p.drawLine(QPointF(23, 10), QPointF(23, 5));
        p.drawLine(QPointF(23, 5), QPointF(18, 5));
        p.drawLine(QPointF(5, 18), QPointF(5, 23));
        p.drawLine(QPointF(5, 23), QPointF(10, 23));
        p.drawLine(QPointF(23, 18), QPointF(23, 23));
        p.drawLine(QPointF(23, 23), QPointF(18, 23));
        break;
    case NestedGlyph::Confirm:
        p.setPen(QPen(QColor("#1c64d1"), 2.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(QPointF(6, 15), QPointF(12, 21));
        p.drawLine(QPointF(12, 21), QPointF(23, 8));
        break;
    }
    return QIcon(px);
}

class NestedCanvasWidget : public QWidget {
public:
    NestedCanvasWidget(const std::vector<SmartNestedHoleItem> &holes,
                       int &selectedIndex,
                       std::function<void(int)> onPick,
                       QWidget *parent)
        : QWidget(parent), holes_(holes), selectedIndex_(selectedIndex), onPick_(std::move(onPick)) {}

    void fitView() {
        double maxExtent = 55.0;
        for (const auto &h : holes_) {
            const double rx = (h.kind == NestedHoleShapeKind::Circular) ? h.diameterMm * 0.5 : h.widthMm * 0.5;
            const double ry = (h.kind == NestedHoleShapeKind::Circular) ? h.diameterMm * 0.5 : h.heightMm * 0.5;
            maxExtent = std::max(maxExtent, std::abs(h.centerXMm) + rx + 10.0);
            maxExtent = std::max(maxExtent, std::abs(h.centerYMm) + ry + 10.0);
        }
        halfSpanMm_ = std::max(25.0, std::ceil(maxExtent / 10.0) * 10.0);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), Qt::black);

        const int rulerLeft = 30;
        const int rulerTop = 22;
        const QRectF plot(rulerLeft, rulerTop, std::max(40, width() - rulerLeft - 4), std::max(40, height() - rulerTop - 4));
        const QPointF origin = plot.center();
        const double pxPerMm = std::min(plot.width(), plot.height()) / (2.0 * halfSpanMm_);
        const double stepMm = std::max(10.0, std::ceil((halfSpanMm_ / 6.0) / 10.0) * 10.0);

        QFont f = font();
        f.setPixelSize(11);
        p.setFont(f);

        // Grid lines + rulers
        p.setPen(QPen(QColor("#232323"), 1.0));
        for (double xm = -std::floor(halfSpanMm_ / stepMm) * stepMm; xm <= halfSpanMm_ + 1e-6; xm += stepMm) {
            const double sx = origin.x() + xm * pxPerMm;
            if (sx < plot.left() || sx > plot.right()) continue;
            p.setPen(QPen(QColor("#222222"), 1.0));
            p.drawLine(QPointF(sx, plot.top()), QPointF(sx, plot.bottom()));
            p.setPen(QPen(QColor("#d4d4d4"), 1.0));
            p.drawLine(QPointF(sx, rulerTop - 8), QPointF(sx, rulerTop));
            p.drawText(QRectF(sx - 18, 2, 36, 14), Qt::AlignCenter, QString::number(xm, 'f', 0));
        }
        for (double ym = -std::floor(halfSpanMm_ / stepMm) * stepMm; ym <= halfSpanMm_ + 1e-6; ym += stepMm) {
            const double sy = origin.y() - ym * pxPerMm;
            if (sy < plot.top() || sy > plot.bottom()) continue;
            p.setPen(QPen(QColor("#222222"), 1.0));
            p.drawLine(QPointF(plot.left(), sy), QPointF(plot.right(), sy));
            p.setPen(QPen(QColor("#d4d4d4"), 1.0));
            p.drawLine(QPointF(rulerLeft - 8, sy), QPointF(rulerLeft, sy));
            p.drawText(QRectF(1, sy - 7, rulerLeft - 10, 14), Qt::AlignRight | Qt::AlignVCenter, QString::number(ym, 'f', 0));
        }

        p.setPen(QPen(QColor("#bcbcbc"), 1.0));
        p.drawRect(plot);

        // Draw nested hole contours
        for (int i = 0; i < static_cast<int>(holes_.size()); ++i) {
            const auto &h = holes_[i];
            const bool sel = (i == selectedIndex_);
            QPen contourPen(sel ? QColor("#00ffff") : QColor("#ffffff"),
                            sel ? 2.0 : 1.4,
                            h.isMark ? Qt::DashLine : Qt::SolidLine);
            p.save();
            p.translate(origin.x() + h.centerXMm * pxPerMm, origin.y() - h.centerYMm * pxPerMm);
            p.rotate(-h.rotationDeg);
            p.setPen(contourPen);
            p.setBrush(Qt::NoBrush);

            if (h.kind == NestedHoleShapeKind::Circular) {
                const double r = std::max(1.0, h.diameterMm * 0.5 * pxPerMm);
                p.drawEllipse(QPointF(0, 0), r, r);
            } else if (h.kind == NestedHoleShapeKind::Elliptical) {
                const double rx = std::max(1.0, h.widthMm * 0.5 * pxPerMm);
                const double ry = std::max(1.0, h.heightMm * 0.5 * pxPerMm);
                p.drawEllipse(QPointF(0, 0), rx, ry);
            } else if (h.kind == NestedHoleShapeKind::Stadium) {
                const double w = std::max(2.0, h.widthMm * pxPerMm);
                const double ht = std::max(2.0, h.heightMm * pxPerMm);
                const double r = ht * 0.5;
                p.drawRoundedRect(QRectF(-w * 0.5, -ht * 0.5, w, ht), r, r);
            } else {
                const double w = std::max(2.0, h.widthMm * pxPerMm);
                const double ht = std::max(2.0, h.heightMm * pxPerMm);
                const double r = std::clamp(h.cornerRadiusMm * pxPerMm, 0.0, std::min(w, ht) * 0.5);
                p.drawRoundedRect(QRectF(-w * 0.5, -ht * 0.5, w, ht), r, r);
            }
            p.restore();
        }

        // Bottom-left X/Y reference triad
        const QPointF ax(rulerLeft + 46, height() - 36);
        p.setPen(QPen(QColor("#e5e7eb"), 1.2));
        p.drawLine(ax, QPointF(ax.x(), ax.y() - 40));
        p.drawLine(ax, QPointF(ax.x() + 40, ax.y()));
        p.drawRect(QRectF(ax.x() - 3.5, ax.y() - 3.5, 7, 7));
        p.drawText(QRectF(ax.x() - 18, ax.y() - 46, 14, 14), Qt::AlignCenter, "Y");
        p.drawText(QRectF(ax.x() + 38, ax.y() + 2, 14, 14), Qt::AlignCenter, "X");
    }

    void mousePressEvent(QMouseEvent *ev) override {
        if (ev->button() != Qt::LeftButton || holes_.empty()) return;
        const int rulerLeft = 30;
        const int rulerTop = 22;
        const QRectF plot(rulerLeft, rulerTop, std::max(40, width() - rulerLeft - 4), std::max(40, height() - rulerTop - 4));
        const QPointF origin = plot.center();
        const double pxPerMm = std::min(plot.width(), plot.height()) / (2.0 * halfSpanMm_);
        const double mx = (ev->position().x() - origin.x()) / pxPerMm;
        const double my = (origin.y() - ev->position().y()) / pxPerMm;

        int bestIdx = -1;
        double bestDist = 1e18;
        double bestArea = 1e30;
        for (int i = 0; i < static_cast<int>(holes_.size()); ++i) {
            const double d = nestedHoleBoundaryDistance2D(holes_[static_cast<std::size_t>(i)], mx, my);
            const double area = nestedHoleArea2D(holes_[static_cast<std::size_t>(i)]);
            if (d + 1e-6 < bestDist || (std::abs(d - bestDist) <= 1e-6 && area < bestArea)) {
                bestDist = d;
                bestArea = area;
                bestIdx = i;
            }
        }
        if (bestIdx >= 0 && onPick_) onPick_(bestIdx);
    }

private:
    const std::vector<SmartNestedHoleItem> &holes_;
    int &selectedIndex_;
    std::function<void(int)> onPick_;
    double halfSpanMm_ = 60.0;
};

QWidget *makeGridRow(const QString &labelText, QWidget *editor, QWidget *parent) {
    auto *row = new QFrame(parent);
    row->setFixedHeight(24);
    row->setStyleSheet("QFrame { background: #ffffff; border-bottom: 1px solid #e2e6ec; }");
    auto *lay = new QHBoxLayout(row);
    lay->setContentsMargins(6, 1, 4, 1);
    lay->setSpacing(4);
    auto *lbl = new QLabel(labelText, row);
    lbl->setFixedWidth(96);
    lbl->setStyleSheet("QLabel { color: #1e293b; border: none; background: transparent; }");
    lay->addWidget(lbl);
    auto *sep = new QFrame(row);
    sep->setFixedWidth(1);
    sep->setStyleSheet("background: #e2e6ec; border: none;");
    lay->addWidget(sep);
    editor->setParent(row);
    lay->addWidget(editor, 1);
    return row;
}

} // namespace

CreateNestedHolesDialog::CreateNestedHolesDialog(const std::vector<SmartNestedHoleItem> &initialItems,
                                                 QWidget *parent,
                                                 SystemUnitMode unitMode,
                                                 CircleExpressionMode circleMode)
    : QDialog(parent, Qt::Dialog | Qt::FramelessWindowHint),
      holes_(initialItems),
      unitMode_(unitMode),
      circleMode_(circleMode) {
    initUi();
    if (!holes_.empty()) {
        recomputeNestedHoleContainment(holes_);
        selectedIndex_ = 0;
    }
    rebuildList();
    populateFieldsFromSelected();
    adaptToWindow();
}

void CreateNestedHolesDialog::initUi() {
    setObjectName("createNestedHolesDialog");
    setWindowTitle("Create nested holes");
    setFixedSize(980, 640);
    setStyleSheet(
        "QDialog#createNestedHolesDialog { background: #e9ecf1; border: 1px solid #6b7f96; }"
        "QLabel { color: #1e293b; font-size: 12px; }"
        "QLineEdit { background: #ffffff; border: 1px solid #cbd5e1; padding: 1px 4px; color: #0f172a; }"
        "QToolButton { background: transparent; border: 1px solid transparent; border-radius: 2px; color: #1e293b; font-size: 11px; padding: 1px 2px; }"
        "QToolButton:hover:enabled { background: #dce8f8; border-color: #93b4dc; }"
        "QToolButton:disabled { color: #94a3b8; }");

    // Title Bar (0..28)
    auto *titleBar = new QFrame(this);
    titleBar->setGeometry(0, 0, 980, 28);
    titleBar->setStyleSheet("background: #40628c;");

    auto *iconLbl = new QLabel(QStringLiteral("⊞"), titleBar);
    iconLbl->setGeometry(8, 4, 20, 20);
    iconLbl->setStyleSheet("color: #ffffff; font-weight: bold; background: transparent;");

    auto *titleLbl = new QLabel("Create nested holes", titleBar);
    titleLbl->setAlignment(Qt::AlignCenter);
    titleLbl->setGeometry(280, 3, 420, 22);
    titleLbl->setStyleSheet("color: #ffffff; font-size: 12px; background: transparent;");

    auto *closeBtn = new QPushButton(QStringLiteral("×"), titleBar);
    closeBtn->setObjectName("nestedCloseBtn");
    closeBtn->setAutoDefault(false);
    closeBtn->setDefault(false);
    closeBtn->setGeometry(944, 1, 34, 26);
    closeBtn->setStyleSheet(
        "QPushButton { background: transparent; border: none; color: #ffffff; font-size: 15px; }"
        "QPushButton:hover { background: #dc2626; }");
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);

    // Ribbon Bar (28..116, h=88 — tall enough so 2-line labels never clip)
    auto *ribbon = new QFrame(this);
    ribbon->setGeometry(0, 28, 980, 88);
    ribbon->setStyleSheet("QFrame { background: #eaedf1; border-bottom: 1px solid #c5ccd6; }");

    const auto makeRibBtn = [&](const char *objName, const QString &text, NestedGlyph glyph, const QRect &r) {
        auto *b = new QToolButton(ribbon);
        b->setObjectName(objName);
        b->setText(text);
        b->setIcon(makeNestedIcon(glyph));
        b->setIconSize(QSize(22, 22));
        b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
        b->setGeometry(r);
        return b;
    };

    const auto addGroupFooter = [&](int x, int w, const QString &caption, bool rightSep = true) {
        auto *lbl = new QLabel(caption, ribbon);
        lbl->setAlignment(Qt::AlignCenter);
        lbl->setGeometry(x, 70, w, 16);
        lbl->setStyleSheet("color: #475569; font-size: 11px; border: none; background: transparent;");
        if (rightSep) {
            auto *sep = new QFrame(ribbon);
            sep->setGeometry(x + w, 4, 1, 80);
            sep->setStyleSheet("background: #cbd5e1; border: none;");
        }
    };

    newBtn_ = makeRibBtn("nestedNewBtn", "New", NestedGlyph::NewDoc, QRect(6, 2, 52, 66));
    addGroupFooter(2, 60, "New");
    connect(newBtn_, &QToolButton::clicked, this, &CreateNestedHolesDialog::clearAllHoles);

    addCircularBtn_ = makeRibBtn("nestedAddCircularBtn", "Circular\nhole", NestedGlyph::Circular, QRect(68, 2, 64, 66));
    addSquareBtn_ = makeRibBtn("nestedAddSquareBtn", "Square\nhole", NestedGlyph::Square, QRect(134, 2, 62, 66));
    addEllipticalBtn_ = makeRibBtn("nestedAddEllipticalBtn", "Elliptical\nhole", NestedGlyph::Elliptical, QRect(198, 2, 66, 66));
    addStadiumBtn_ = makeRibBtn("nestedAddStadiumBtn", "Stadium\nshape", NestedGlyph::Stadium, QRect(266, 2, 66, 66));
    addGroupFooter(63, 274, "Draw hole");

    connect(addCircularBtn_, &QToolButton::clicked, this, [this] { addHole(NestedHoleShapeKind::Circular); });
    connect(addSquareBtn_, &QToolButton::clicked, this, [this] { addHole(NestedHoleShapeKind::Square); });
    connect(addEllipticalBtn_, &QToolButton::clicked, this, [this] { addHole(NestedHoleShapeKind::Elliptical); });
    connect(addStadiumBtn_, &QToolButton::clicked, this, [this] { addHole(NestedHoleShapeKind::Stadium); });

    adaptViewBtn_ = makeRibBtn("nestedAdaptViewBtn", "Adapt to\nthe window", NestedGlyph::Adapt, QRect(344, 2, 84, 66));
    addGroupFooter(338, 96, "View");
    connect(adaptViewBtn_, &QToolButton::clicked, this, &CreateNestedHolesDialog::adaptToWindow);

    confirmBtn_ = makeRibBtn("nestedConfirmBtn", "Confirm", NestedGlyph::Confirm, QRect(442, 2, 64, 66));
    addGroupFooter(435, 78, "Create");
    connect(confirmBtn_, &QToolButton::clicked, this, &CreateNestedHolesDialog::onConfirmClicked);

    // Left Dock: List (x=4, y=120, w=248, h=238)
    auto *listCard = new QFrame(this);
    listCard->setGeometry(4, 120, 248, 238);
    listCard->setStyleSheet("QFrame { background: #ffffff; border: 1px solid #b8c2ce; }");

    auto *listHdr = new QLabel("  List", listCard);
    listHdr->setGeometry(1, 1, 246, 23);
    listHdr->setStyleSheet("background: #dcdfe4; color: #111827; font-weight: bold; border: none;");

    deleteBtn_ = new QPushButton("Delete", listCard);
    deleteBtn_->setObjectName("nestedDeleteBtn");
    deleteBtn_->setAutoDefault(false);
    deleteBtn_->setDefault(false);
    deleteBtn_->setGeometry(188, 2, 56, 20);
    deleteBtn_->setStyleSheet(
        "QPushButton { background: #f8fafc; border: 1px solid #94a3b8; font-size: 11px; padding: 0 4px; }"
        "QPushButton:hover { background: #fee2e2; border-color: #dc2626; }");
    connect(deleteBtn_, &QPushButton::clicked, this, &CreateNestedHolesDialog::deleteSelectedHole);

    holeList_ = new QListWidget(listCard);
    holeList_->setObjectName("nestedHoleList");
    holeList_->setGeometry(2, 25, 244, 211);
    holeList_->setStyleSheet(
        "QListWidget { border: none; background: #ffffff; }"
        "QListWidget::item { height: 24px; padding-left: 6px; }"
        "QListWidget::item:selected { background: #00b5ad; color: #0f172a; }");
    holeList_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(holeList_, &QListWidget::currentRowChanged, this, [this](int row) {
        const int holeIdx = holeIndexForListRow(row);
        if (holeIdx >= 0) {
            selectedIndex_ = holeIdx;
            populateFieldsFromSelected();
            canvas_->update();
        }
    });
    connect(holeList_, &QListWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        QListWidgetItem *it = holeList_->itemAt(pos);
        if (!it) return;
        const int holeIdx = holeIndexForListRow(holeList_->row(it));
        if (holeIdx < 0) return;
        selectHoleAt(holeIdx);
        QMenu menu(this);
        QAction *copyAct = menu.addAction("Copy selected hole");
        QAction *delAct = menu.addAction("Delete selected hole");
        QAction *chosen = menu.exec(holeList_->viewport()->mapToGlobal(pos));
        if (chosen == copyAct) {
            copySelectedHole();
        } else if (chosen == delAct) {
            deleteSelectedHole();
        }
    });

    // Left Dock: Para (x=4, y=362, w=248, h=274)
    auto *paraCard = new QFrame(this);
    paraCard->setGeometry(4, 362, 248, 274);
    paraCard->setStyleSheet("QFrame { background: #ffffff; border: 1px solid #b8c2ce; }");

    auto *paraHdr = new QLabel("  Para", paraCard);
    paraHdr->setGeometry(1, 1, 246, 23);
    paraHdr->setStyleSheet("background: #dcdfe4; color: #111827; font-weight: bold; border: none;");

    gridHost_ = new QWidget(paraCard);
    gridHost_->setGeometry(2, 25, 244, 212);
    auto *vbox = new QVBoxLayout(gridHost_);
    vbox->setContentsMargins(0, 0, 0, 0);
    vbox->setSpacing(0);

    auto *sizeHdr = new QLabel("  Size", gridHost_);
    sizeHdr->setFixedHeight(20);
    sizeHdr->setStyleSheet("background: #eef1f5; color: #0f172a; font-weight: bold; border-bottom: 1px solid #dce1e7;");
    vbox->addWidget(sizeHdr);

    const auto makeEdit = [&](const char *objName, const QString &val) {
        auto *ed = new QLineEdit(val, gridHost_);
        ed->setObjectName(objName);
        ed->setFrame(false);
        connect(ed, &QLineEdit::textChanged, this, [this] {
            if (!suppressFieldSync_) applyFieldsToSelected();
        });
        return ed;
    };

    diaEdit_ = makeEdit("nestedDiaEdit", "100");
    widthEdit_ = makeEdit("nestedWidthEdit", "60");
    heightEdit_ = makeEdit("nestedHeightEdit", "60");
    radiusEdit_ = makeEdit("nestedRadiusEdit", "0");
    centerXEdit_ = makeEdit("nestedCenterXEdit", "0");
    centerYEdit_ = makeEdit("nestedCenterYEdit", "0");
    rotateEdit_ = makeEdit("nestedRotateEdit", "0");
    for (QLineEdit *trEd : {centerXEdit_, centerYEdit_, rotateEdit_}) {
        connect(trEd, &QLineEdit::editingFinished, this, [this] {
            if (!suppressFieldSync_) updateRowVisibility();
        });
    }
    markCheck_ = new QCheckBox(gridHost_);
    markCheck_->setObjectName("nestedMarkCheck");
    connect(markCheck_, &QCheckBox::toggled, this, [this] {
        if (!suppressFieldSync_) applyFieldsToSelected();
    });

    diaRow_ = makeGridRow(circleMode_ == CircleExpressionMode::Radius ? "Radius" : "Dia", diaEdit_, gridHost_);
    widthRow_ = makeGridRow("Width(w)", widthEdit_, gridHost_);
    heightRow_ = makeGridRow("Height(h)", heightEdit_, gridHost_);
    radiusRow_ = makeGridRow("Chamfer(r)", radiusEdit_, gridHost_);
    vbox->addWidget(diaRow_);
    vbox->addWidget(widthRow_);
    vbox->addWidget(heightRow_);
    vbox->addWidget(radiusRow_);
    vbox->addWidget(makeGridRow("Mark", markCheck_, gridHost_));

    auto *posHdr = new QLabel("  Translate", gridHost_);
    posHdr->setFixedHeight(20);
    posHdr->setStyleSheet("background: #eef1f5; color: #0f172a; font-weight: bold; border-bottom: 1px solid #dce1e7;");
    posHeader_ = posHdr;
    vbox->addWidget(posHdr);

    centerXRow_ = makeGridRow("TranslateX", centerXEdit_, gridHost_);
    centerYRow_ = makeGridRow("TranslateY", centerYEdit_, gridHost_);
    rotateRow_ = makeGridRow("Rotate angel", rotateEdit_, gridHost_);
    vbox->addWidget(centerXRow_);
    vbox->addWidget(centerYRow_);
    vbox->addWidget(rotateRow_);
    vbox->addStretch(1);

    errorLabel_ = new QLabel(paraCard);
    errorLabel_->setObjectName("nestedErrorLabel");
    errorLabel_->setGeometry(6, 238, 236, 34);
    errorLabel_->setWordWrap(true);
    errorLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    errorLabel_->setStyleSheet("color: #b42318; font-size: 10.5px; border: none; background: transparent;");

    // Right 2D Canvas (x=256, y=120, w=720, h=516)
    canvas_ = new NestedCanvasWidget(
        holes_,
        selectedIndex_,
        [this](int idx) { selectHoleAt(idx); },
        this);
    canvas_->setObjectName("nestedHoleCanvas");
    canvas_->setGeometry(256, 120, 720, 516);
}

void CreateNestedHolesDialog::addHole(NestedHoleShapeKind shape) {
    SmartNestedHoleItem item;
    item.kind = shape;

    if (holes_.empty()) {
        item.parentIndex = -1;
        if (shape == NestedHoleShapeKind::Circular) {
            item.diameterMm = 100.0;
        } else if (shape == NestedHoleShapeKind::Square) {
            item.widthMm = 60.0;
            item.heightMm = 60.0;
            item.cornerRadiusMm = 0.0;
        } else if (shape == NestedHoleShapeKind::Elliptical) {
            item.widthMm = 100.0;
            item.heightMm = 60.0;
        } else {
            item.widthMm = 100.0;
            item.heightMm = 80.0;
            item.cornerRadiusMm = 40.0;
        }
    } else {
        const int parentIdx = (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(holes_.size()))
                                  ? selectedIndex_
                                  : 0;
        const auto &parent = holes_[static_cast<std::size_t>(parentIdx)];
        item.parentIndex = parentIdx;
        item.centerXMm = parent.centerXMm;
        item.centerYMm = parent.centerYMm;
        const double pw = (parent.kind == NestedHoleShapeKind::Circular) ? parent.diameterMm : parent.widthMm;
        const double ph = (parent.kind == NestedHoleShapeKind::Circular) ? parent.diameterMm : parent.heightMm;
        const double baseSpan = std::max(4.0, std::min(pw, ph) * 0.6);
        if (shape == NestedHoleShapeKind::Circular) {
            item.diameterMm = std::round(baseSpan * 100.0) / 100.0;
        } else if (shape == NestedHoleShapeKind::Square) {
            item.widthMm = std::round(baseSpan * 100.0) / 100.0;
            item.heightMm = item.widthMm;
            item.cornerRadiusMm = 0.0;
        } else if (shape == NestedHoleShapeKind::Elliptical) {
            item.widthMm = std::round(std::max(5.0, pw * 0.72) * 100.0) / 100.0;
            item.heightMm = std::round(std::max(3.0, ph * 0.55) * 100.0) / 100.0;
        } else {
            const double sw = std::max(6.0, pw * 0.75);
            const double sh = std::min(sw - 1.0, std::max(4.0, ph * 0.60));
            item.widthMm = std::round(sw * 100.0) / 100.0;
            item.heightMm = std::round(sh * 100.0) / 100.0;
            item.cornerRadiusMm = item.heightMm * 0.5;
        }
    }

    holes_.push_back(item);
    recomputeNestedHoleContainment(holes_);
    selectedIndex_ = static_cast<int>(holes_.size()) - 1;
    errorLabel_->clear();
    rebuildList();
    populateFieldsFromSelected();
    adaptToWindow();
}

void CreateNestedHolesDialog::selectHoleAt(int index) {
    if (index < 0 || index >= static_cast<int>(holes_.size())) return;
    selectedIndex_ = index;
    const QSignalBlocker block(holeList_);
    const int selRow = listRowForHoleIndex(index);
    if (selRow >= 0) {
        holeList_->setCurrentRow(selRow);
    }
    populateFieldsFromSelected();
    canvas_->update();
}

bool CreateNestedHolesDialog::copySelectedHole() {
    if (selectedIndex_ < 0 || selectedIndex_ >= static_cast<int>(holes_.size())) return false;
    SmartNestedHoleItem copy = holes_[static_cast<std::size_t>(selectedIndex_)];
    holes_.push_back(copy);
    recomputeNestedHoleContainment(holes_);
    selectedIndex_ = static_cast<int>(holes_.size()) - 1;
    errorLabel_->clear();
    rebuildList();
    populateFieldsFromSelected();
    canvas_->update();
    return true;
}

bool CreateNestedHolesDialog::deleteSelectedHole() {
    if (selectedIndex_ < 0 || selectedIndex_ >= static_cast<int>(holes_.size())) return false;
    const int delIdx = selectedIndex_;
    holes_.erase(holes_.begin() + delIdx);
    recomputeNestedHoleContainment(holes_);
    if (holes_.empty()) {
        selectedIndex_ = -1;
    } else {
        selectedIndex_ = std::min(delIdx, static_cast<int>(holes_.size()) - 1);
    }
    errorLabel_->clear();
    rebuildList();
    populateFieldsFromSelected();
    canvas_->update();
    return true;
}

void CreateNestedHolesDialog::clearAllHoles() {
    holes_.clear();
    selectedIndex_ = -1;
    errorLabel_->clear();
    rebuildList();
    populateFieldsFromSelected();
    adaptToWindow();
}

void CreateNestedHolesDialog::adaptToWindow() {
    static_cast<NestedCanvasWidget *>(canvas_)->fitView();
}

int CreateNestedHolesDialog::holeIndexForListRow(int row) const {
    if (!holeList_ || row < 0 || row >= holeList_->count()) return -1;
    QListWidgetItem *it = holeList_->item(row);
    if (!it) return -1;
    bool ok = false;
    const int idx = it->data(Qt::UserRole).toInt(&ok);
    return (ok && idx >= 0 && idx < static_cast<int>(holes_.size())) ? idx : -1;
}

int CreateNestedHolesDialog::listRowForHoleIndex(int holeIndex) const {
    if (!holeList_ || holeIndex < 0 || holeIndex >= static_cast<int>(holes_.size())) return -1;
    for (int r = 0; r < holeList_->count(); ++r) {
        if (holeIndexForListRow(r) == holeIndex) return r;
    }
    return -1;
}

void CreateNestedHolesDialog::rebuildList() {
    const QSignalBlocker block(holeList_);
    holeList_->clear();
    const int n = static_cast<int>(holes_.size());
    std::vector<std::vector<int>> childrenOf(static_cast<std::size_t>(n));
    std::vector<int> roots;
    for (int i = 0; i < n; ++i) {
        const int p = holes_[static_cast<std::size_t>(i)].parentIndex;
        if (p >= 0 && p < n && p != i) {
            childrenOf[static_cast<std::size_t>(p)].push_back(i);
        } else {
            roots.push_back(i);
        }
    }

    std::vector<bool> visited(static_cast<std::size_t>(n), false);
    std::function<void(int, int)> appendSubtree = [&](int holeIdx, int depth) {
        if (holeIdx < 0 || holeIdx >= n || visited[static_cast<std::size_t>(holeIdx)]) return;
        visited[static_cast<std::size_t>(holeIdx)] = true;
        QString indent;
        if (depth > 0) {
            indent = QString(std::max(0, (depth - 1) * 3), QChar(' ')) + QStringLiteral("└─ ");
        }
        auto *item = new QListWidgetItem(
            indent + nestedShapeLabel(holes_[static_cast<std::size_t>(holeIdx)].kind));
        item->setData(Qt::UserRole, holeIdx);
        holeList_->addItem(item);
        for (int childIdx : childrenOf[static_cast<std::size_t>(holeIdx)]) {
            appendSubtree(childIdx, depth + 1);
        }
    };

    for (int rootIdx : roots) {
        appendSubtree(rootIdx, 0);
    }
    for (int i = 0; i < n; ++i) {
        if (!visited[static_cast<std::size_t>(i)]) {
            appendSubtree(i, 0);
        }
    }

    const int selRow = listRowForHoleIndex(selectedIndex_);
    if (selRow >= 0) {
        holeList_->setCurrentRow(selRow);
    }
    deleteBtn_->setEnabled(selectedIndex_ >= 0);
    if (confirmBtn_) confirmBtn_->setEnabled(!holes_.empty());
}

void CreateNestedHolesDialog::updateRowVisibility() {
    const bool hasSel = (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(holes_.size()));
    if (gridHost_) gridHost_->setVisible(hasSel);
    diaEdit_->setEnabled(hasSel);
    widthEdit_->setEnabled(hasSel);
    heightEdit_->setEnabled(hasSel);
    radiusEdit_->setEnabled(hasSel);
    centerXEdit_->setEnabled(hasSel);
    centerYEdit_->setEnabled(hasSel);
    rotateEdit_->setEnabled(hasSel);
    markCheck_->setEnabled(hasSel);
    if (!hasSel) {
        return;
    }
    const auto &selHole = holes_[static_cast<std::size_t>(selectedIndex_)];
    const NestedHoleShapeKind s = selHole.kind;
    diaRow_->setVisible(s == NestedHoleShapeKind::Circular);
    widthRow_->setVisible(s != NestedHoleShapeKind::Circular);
    heightRow_->setVisible(s != NestedHoleShapeKind::Circular);
    radiusRow_->setVisible(s == NestedHoleShapeKind::Square);

    const bool translateHasFocus =
        (centerXEdit_ && centerXEdit_->hasFocus()) ||
        (centerYEdit_ && centerYEdit_->hasFocus()) ||
        (rotateEdit_ && rotateEdit_->hasFocus());
    const bool isPrimaryRootAtOrigin =
        !translateHasFocus &&
        (selHole.parentIndex < 0 &&
         listRowForHoleIndex(selectedIndex_) == 0 &&
         std::abs(selHole.centerXMm) <= 1e-9 &&
         std::abs(selHole.centerYMm) <= 1e-9 &&
         std::abs(selHole.rotationDeg) <= 1e-9);
    const bool showTranslate = !isPrimaryRootAtOrigin;
    if (posHeader_) posHeader_->setVisible(showTranslate);
    if (centerXRow_) centerXRow_->setVisible(showTranslate);
    if (centerYRow_) centerYRow_->setVisible(showTranslate);
    if (rotateRow_) rotateRow_->setVisible(showTranslate);
}

void CreateNestedHolesDialog::populateFieldsFromSelected() {
    suppressFieldSync_ = true;
    updateRowVisibility();
    if (selectedIndex_ >= 0 && selectedIndex_ < static_cast<int>(holes_.size())) {
        const auto &h = holes_[selectedIndex_];
        const double circMm = (circleMode_ == CircleExpressionMode::Radius) ? h.diameterMm * 0.5 : h.diameterMm;
        diaEdit_->setText(fmtLinearVal(circMm, unitMode_));
        widthEdit_->setText(fmtLinearVal(h.widthMm, unitMode_));
        heightEdit_->setText(fmtLinearVal(h.heightMm, unitMode_));
        radiusEdit_->setText(fmtLinearVal(h.cornerRadiusMm, unitMode_));
        centerXEdit_->setText(fmtLinearVal(h.centerXMm, unitMode_));
        centerYEdit_->setText(fmtLinearVal(h.centerYMm, unitMode_));
        rotateEdit_->setText(fmtVal(h.rotationDeg));
        markCheck_->setChecked(h.isMark);
    }
    suppressFieldSync_ = false;
}

void CreateNestedHolesDialog::applyFieldsToSelected() {
    if (selectedIndex_ < 0 || selectedIndex_ >= static_cast<int>(holes_.size())) return;
    auto &h = holes_[selectedIndex_];
    const auto toMm = [this](double u) { return systemUnitToMm(u, unitMode_); };
    double v = 0.0;
    if (h.kind == NestedHoleShapeKind::Circular) {
        if (parseFieldDouble(diaEdit_, v) && v > 0.0) {
            h.diameterMm = toMm(circleMode_ == CircleExpressionMode::Radius ? v * 2.0 : v);
        }
    } else {
        if (parseFieldDouble(widthEdit_, v) && v > 0.0) h.widthMm = toMm(v);
        if (parseFieldDouble(heightEdit_, v) && v > 0.0) h.heightMm = toMm(v);
        if (h.kind == NestedHoleShapeKind::Stadium) {
            h.cornerRadiusMm = h.heightMm * 0.5;
        } else if (h.kind == NestedHoleShapeKind::Square && parseFieldDouble(radiusEdit_, v) && v >= 0.0) {
            h.cornerRadiusMm = toMm(v);
        }
    }
    if (parseFieldDouble(centerXEdit_, v)) h.centerXMm = toMm(v);
    if (parseFieldDouble(centerYEdit_, v)) h.centerYMm = toMm(v);
    if (parseFieldDouble(rotateEdit_, v)) h.rotationDeg = v;
    h.isMark = markCheck_->isChecked();

    std::vector<int> prevParents(holes_.size());
    for (std::size_t i = 0; i < holes_.size(); ++i) prevParents[i] = holes_[i].parentIndex;
    recomputeNestedHoleContainment(holes_);
    bool parentsChanged = false;
    for (std::size_t i = 0; i < holes_.size(); ++i) {
        if (holes_[i].parentIndex != prevParents[i]) {
            parentsChanged = true;
            break;
        }
    }
    if (parentsChanged) {
        rebuildList();
        updateRowVisibility();
    }
    errorLabel_->clear();
    canvas_->update();
}

void CreateNestedHolesDialog::onConfirmClicked() {
    if (holes_.empty()) {
        errorLabel_->setText("Add at least one hole before Confirm.");
        return;
    }
    recomputeNestedHoleContainment(holes_);
    for (const auto &h : holes_) {
        if (!std::isfinite(h.centerXMm) || !std::isfinite(h.centerYMm) ||
            !std::isfinite(h.rotationDeg) || std::abs(h.rotationDeg) > 360.0) {
            errorLabel_->setText("Hole rotation must be within [-360, 360] deg.");
            return;
        }
        if (h.kind == NestedHoleShapeKind::Circular) {
            if (h.diameterMm <= 0.0) {
                errorLabel_->setText("Circular hole diameter must be positive.");
                return;
            }
        } else {
            if (h.widthMm <= 0.0 || h.heightMm <= 0.0) {
                errorLabel_->setText("Hole width and height must be positive.");
                return;
            }
            if (h.kind == NestedHoleShapeKind::Stadium && h.widthMm <= h.heightMm) {
                errorLabel_->setText("Stadium width must exceed height.");
                return;
            }
            if (h.kind == NestedHoleShapeKind::Square) {
                const double maxCorner = 0.5 * std::min(h.widthMm, h.heightMm);
                if (h.cornerRadiusMm < 0.0 || h.cornerRadiusMm >= maxCorner) {
                    errorLabel_->setText("Square chamfer(r) must be in [0, 0.5 * min(width, height)).");
                    return;
                }
            }
        }
    }
    for (std::size_t i = 0; i < holes_.size(); ++i) {
        for (std::size_t j = i + 1; j < holes_.size(); ++j) {
            if (nestedHolesAreCoincidentDuplicate(holes_[i], holes_[j])) {
                errorLabel_->setText("Duplicate coincident holes are not allowed; move or resize the copied hole.");
                return;
            }
        }
    }
    accept();
}

} // namespace ltc
