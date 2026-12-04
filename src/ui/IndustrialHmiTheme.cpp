#include "IndustrialHmiTheme.h"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QDialogButtonBox>
#include <QEvent>
#include <QFileInfo>
#include <QFocusEvent>
#include <QHash>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPointer>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QTimer>
#include <array>

namespace ltc {

namespace {

QPixmap tintAndSoftenDisabled(const QPixmap &src) {
    if (src.isNull()) return src;
    QImage img = src.toImage().convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < img.height(); ++y) {
        auto *scan = reinterpret_cast<QRgb *>(img.scanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            const int a = qAlpha(scan[x]);
            if (a == 0) continue;
            const int r = qRed(scan[x]);
            const int g = qGreen(scan[x]);
            const int b = qBlue(scan[x]);
            const int luma = (r * 30 + g * 59 + b * 11) / 100;
            // Retain ~55% semantic color saturation + 68% alpha so disabled icons stay
            // clearly distinguishable from 60-80 cm operator distance without glaring.
            const int nr = (r * 55 + luma * 45) / 100;
            const int ng = (g * 55 + luma * 45) / 100;
            const int nb = (b * 55 + luma * 45) / 100;
            const int na = (a * 68) / 100;
            scan[x] = qRgba(nr, ng, nb, na);
        }
    }
    QPixmap out = QPixmap::fromImage(img);
    out.setDevicePixelRatio(src.devicePixelRatio());
    return out;
}

QIcon wrapTwoStateIcon(const QPixmap &normalPx) {
    QIcon icon;
    icon.addPixmap(normalPx, QIcon::Normal, QIcon::Off);
    icon.addPixmap(normalPx, QIcon::Active, QIcon::Off);
    icon.addPixmap(normalPx, QIcon::Selected, QIcon::Off);
    icon.addPixmap(tintAndSoftenDisabled(normalPx), QIcon::Disabled, QIcon::Off);
    return icon;
}

QPixmap drawVectorRibbonPixmap(const QString &key, int logicalSize) {
    constexpr int kScale = 2;
    const int pxSize = logicalSize * kScale;
    QPixmap pm(pxSize, pxSize);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(pxSize / 32.0, pxSize / 32.0);

    const QColor kSlate("#334155");
    const QColor kSlateFill("#CBD5E1");
    const QColor kBlue("#0284C7");
    const QColor kBlueLight("#BAE6FD");
    const QColor kGreen("#16A34A");
    const QColor kAmber("#EA580C");
    const QColor kRed("#DC2626");

    if (key == QLatin1String("select")) {
        p.setPen(QPen(kBlue, 1.8, Qt::DashLine));
        p.setBrush(QColor(2, 132, 199, 32));
        p.drawRoundedRect(QRectF(4, 4, 15, 15), 2.5, 2.5);
        QPainterPath arrow;
        arrow.moveTo(12, 10);
        arrow.lineTo(12, 27);
        arrow.lineTo(16.8, 22.6);
        arrow.lineTo(20.2, 29);
        arrow.lineTo(23.0, 27.6);
        arrow.lineTo(19.6, 21.2);
        arrow.lineTo(25.5, 21.2);
        arrow.closeSubpath();
        p.setPen(QPen(kSlate, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(QColor("#F8FAFC"));
        p.drawPath(arrow);
    } else if (key == QLatin1String("display")) {
        QPainterPath eye;
        eye.moveTo(3, 16);
        eye.quadTo(16, 5, 29, 16);
        eye.quadTo(16, 27, 3, 16);
        p.setPen(QPen(kSlate, 2.0));
        p.setBrush(QColor("#F1F5F9"));
        p.drawPath(eye);
        p.setPen(QPen(kBlue, 1.8));
        p.setBrush(kBlueLight);
        p.drawEllipse(QPointF(16, 16), 5.2, 5.2);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#0369A1"));
        p.drawEllipse(QPointF(16, 16), 2.4, 2.4);
    } else if (key == QLatin1String("view")) {
        QPainterPath top, left, right;
        top.moveTo(16, 4); top.lineTo(27, 10); top.lineTo(16, 16); top.lineTo(5, 10); top.closeSubpath();
        left.moveTo(5, 10); left.lineTo(16, 16); left.lineTo(16, 28); left.lineTo(5, 22); left.closeSubpath();
        right.moveTo(16, 16); right.lineTo(27, 10); right.lineTo(27, 22); right.lineTo(16, 28); right.closeSubpath();
        p.setPen(QPen(kSlate, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(kBlueLight); p.drawPath(top);
        p.setBrush(QColor("#E2E8F0")); p.drawPath(left);
        p.setBrush(QColor("#7DD3FC")); p.drawPath(right);
    } else if (key == QLatin1String("collision")) {
        // Channel U-profile + tilted laser nozzle avoiding flange
        p.setPen(QPen(kSlate, 2.4, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPolyline(QPolygonF{{5, 17}, {5, 27}, {27, 27}, {27, 17}});
        p.save();
        p.translate(17, 18);
        p.rotate(22);
        QPainterPath head;
        head.moveTo(-5, -13); head.lineTo(5, -13); head.lineTo(2.2, -2); head.lineTo(-2.2, -2); head.closeSubpath();
        p.setPen(QPen(kBlue, 1.6));
        p.setBrush(kBlueLight);
        p.drawPath(head);
        p.setPen(QPen(kRed, 2.0));
        p.drawLine(QPointF(0, -2), QPointF(0, 5));
        p.restore();
        p.setPen(QPen(kGreen, 2.0));
        p.drawArc(QRectF(7, 6, 16, 16), 35 * 16, 95 * 16);
    } else if (key == QLatin1String("edit")) {
        p.setPen(QPen(kBlue, 1.6));
        p.setBrush(QColor("#EFF6FF"));
        p.drawRoundedRect(QRectF(4, 5, 19, 21), 2, 2);
        p.setPen(QPen(QColor("#93C5FD"), 1.2));
        p.drawLine(4, 12, 23, 12);
        p.drawLine(11, 5, 11, 26);
        QPainterPath pen;
        pen.moveTo(17, 23); pen.lineTo(26, 14); pen.lineTo(29, 17); pen.lineTo(20, 26); pen.closeSubpath();
        p.setPen(QPen(kAmber, 1.6));
        p.setBrush(QColor("#FDBA74"));
        p.drawPath(pen);
    } else if (key == QLatin1String("comp")) {
        p.setPen(QPen(kSlate, 2.2));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(7, 8, 18, 16), 3, 3);
        p.setPen(QPen(kGreen, 1.8, Qt::DashLine));
        p.drawRoundedRect(QRectF(3.5, 4.5, 25, 23), 5, 5);
    } else if (key == QLatin1String("inner")) {
        p.setPen(QPen(kSlate, 2.0));
        p.setBrush(kSlateFill);
        p.drawRoundedRect(QRectF(4, 5, 24, 22), 4, 4);
        p.setPen(QPen(kGreen, 2.2));
        p.setBrush(QColor("#DCFCE7"));
        p.drawEllipse(QPointF(16, 16), 6.2, 6.2);
    } else if (key == QLatin1String("overcut")) {
        p.setPen(QPen(kSlate, 2.2));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(5, 6, 20, 20), 30 * 16, 300 * 16);
        p.setPen(QPen(kAmber, 2.6, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(QRectF(5, 6, 20, 20), -30 * 16, 95 * 16);
    } else if (key == QLatin1String("reverse")) {
        p.setPen(QPen(kGreen, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(6, 11, 25, 11);
        p.drawPolyline(QPolygonF{{20, 6}, {26, 11}, {20, 16}});
        p.setPen(QPen(kBlue, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(26, 21, 7, 21);
        p.drawPolyline(QPolygonF{{12, 16}, {6, 21}, {12, 26}});
    } else if (key == QLatin1String("micro")) {
        p.setPen(QPen(kGreen, 2.6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(4, 16, 12, 16);
        p.drawLine(20, 16, 28, 16);
        p.setPen(QPen(kAmber, 2.2, Qt::DotLine));
        p.drawRect(QRectF(12.5, 11, 7, 10));
    } else if (key == QLatin1String("cutoff")) {
        p.setPen(QPen(kSlate, 1.8));
        p.setBrush(kSlateFill);
        p.drawRoundedRect(QRectF(3, 10, 26, 12), 3, 3);
        p.setPen(QPen(kRed, 2.6));
        p.drawLine(16, 4, 16, 28);
    } else if (key == QLatin1String("fly")) {
        p.setPen(QPen(kGreen, 2.2));
        p.drawRect(QRectF(4, 7, 8, 8));
        p.drawRect(QRectF(20, 17, 8, 8));
        p.setPen(QPen(kBlue, 2.0, Qt::DashLine));
        p.drawLine(12, 11, 20, 21);
    } else if (key == QLatin1String("move")) {
        p.setPen(QPen(kBlue, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawLine(16, 4, 16, 28);
        p.drawLine(4, 16, 28, 16);
        p.drawPolyline(QPolygonF{{12, 8}, {16, 4}, {20, 8}});
        p.drawPolyline(QPolygonF{{12, 24}, {16, 28}, {20, 24}});
        p.drawPolyline(QPolygonF{{8, 12}, {4, 16}, {8, 20}});
        p.drawPolyline(QPolygonF{{24, 12}, {28, 16}, {24, 20}});
    } else if (key == QLatin1String("bridge")) {
        p.setPen(QPen(kSlate, 2.0));
        p.setBrush(kSlateFill);
        p.drawRect(QRectF(4, 7, 9, 18));
        p.drawRect(QRectF(19, 7, 9, 18));
        p.setPen(QPen(kAmber, 2.2));
        p.setBrush(QColor("#FDBA74"));
        p.drawRect(QRectF(12, 13, 8, 6));
    } else if (key == QLatin1String("process")) {
        auto drawLayer = [&](qreal yOff, const QColor &fill, const QColor &stroke) {
            QPainterPath plate;
            plate.moveTo(16, yOff);
            plate.lineTo(28, yOff + 5.5);
            plate.lineTo(16, yOff + 11);
            plate.lineTo(4, yOff + 5.5);
            plate.closeSubpath();
            p.setPen(QPen(stroke, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(fill);
            p.drawPath(plate);
        };
        drawLayer(16, QColor("#BBF7D0"), kGreen);
        drawLayer(10.5, kBlueLight, kBlue);
        drawLayer(5, QColor("#FED7AA"), kAmber);
    } else if (key == QLatin1String("file")) {
        QPainterPath doc;
        doc.moveTo(7, 4); doc.lineTo(19, 4); doc.lineTo(25, 10); doc.lineTo(25, 28); doc.lineTo(7, 28); doc.closeSubpath();
        p.setPen(QPen(kSlate, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(QColor("#F8FAFC"));
        p.drawPath(doc);
        p.setBrush(kBlueLight);
        p.drawPolygon(QPolygonF{{19, 4}, {25, 10}, {19, 10}});
        p.setPen(QPen(kBlue, 1.8));
        p.drawLine(11, 16, 21, 16);
        p.drawLine(11, 21, 18, 21);
    } else {
        // help
        p.setPen(QPen(kBlue, 2.0));
        p.setBrush(QColor("#EFF6FF"));
        p.drawEllipse(QPointF(16, 16), 11.5, 11.5);
        QFont f(QStringLiteral("Segoe UI"));
        f.setPixelSize(16);
        f.setBold(true);
        p.setFont(f);
        p.setPen(QColor("#0369A1"));
        p.drawText(QRectF(4, 4, 24, 24), Qt::AlignCenter, QStringLiteral("?"));
    }

    p.end();
    pm.setDevicePixelRatio(kScale);
    return pm;
}

class SelectAllOnFocusFilter final : public QObject {
public:
    using QObject::QObject;
protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (event->type() == QEvent::FocusIn) {
            auto *fe = static_cast<QFocusEvent *>(event);
            const auto reason = fe->reason();
            if (reason == Qt::MouseFocusReason || reason == Qt::TabFocusReason || reason == Qt::BacktabFocusReason) {
                if (auto *le = qobject_cast<QLineEdit *>(watched)) {
                    if (!le->isReadOnly()) {
                        QPointer<QLineEdit> guard(le);
                        QTimer::singleShot(0, le, [guard] {
                            if (guard && guard->hasFocus()) guard->selectAll();
                        });
                    }
                } else if (auto *sb = qobject_cast<QAbstractSpinBox *>(watched)) {
                    if (!sb->isReadOnly()) {
                        QPointer<QAbstractSpinBox> guard(sb);
                        QTimer::singleShot(0, sb, [guard] {
                            if (guard && guard->hasFocus()) guard->selectAll();
                        });
                    }
                }
            }
        }
        return QObject::eventFilter(watched, event);
    }
};

} // namespace

QIcon makeLaserTubeAppIcon() {
    QIcon icon;
    for (int sz : {16, 24, 32, 48, 64}) {
        QPixmap pm(sz, sz);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.scale(sz / 64.0, sz / 64.0);

        QLinearGradient bg(0, 0, 0, 64);
        bg.setColorAt(0.0, QColor("#1E3A8A"));
        bg.setColorAt(1.0, QColor("#0F172A"));
        p.setPen(QPen(QColor("#38BDF8"), 2.0));
        p.setBrush(bg);
        p.drawRoundedRect(QRectF(3, 3, 58, 58), 12, 12);

        // Isometric tube cylinder
        p.setPen(QPen(QColor("#E2E8F0"), 2.5));
        p.setBrush(QColor("#475569"));
        QPainterPath tube;
        tube.moveTo(14, 42);
        tube.lineTo(38, 28);
        tube.lineTo(48, 38);
        tube.lineTo(24, 52);
        tube.closeSubpath();
        p.drawPath(tube);
        p.setBrush(QColor("#94A3B8"));
        p.drawEllipse(QPointF(19, 47), 6.5, 4.5);

        // Laser beam & spark
        p.setPen(QPen(QColor("#FF6B32"), 3.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(34, 10), QPointF(34, 32));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#FDE047"));
        p.drawEllipse(QPointF(34, 33), 4.2, 4.2);
        p.end();
        icon.addPixmap(pm);
    }
    return icon;
}

QString formatProductWindowTitle(const QString &projectFilePath, bool dirty, UiLanguage lang) {
    const QString docName = projectFilePath.trimmed().isEmpty()
        ? (lang == UiLanguage::Vietnamese ? QStringLiteral("Chưa đặt tên.ltcp")
                                          : QStringLiteral("Untitled.ltcp"))
        : QFileInfo(projectFilePath).fileName();
    return QStringLiteral("Laser Tube CAM — %1%2")
        .arg(docName, dirty ? QStringLiteral(" *") : QString());
}

QIcon makeIndustrialRibbonIcon(const QString &iconKey, bool isSmall) {
    static QHash<QString, QIcon> cache;
    const QString cacheKey = iconKey + (isSmall ? QStringLiteral(":s") : QStringLiteral(":l"));
    if (auto it = cache.constFind(cacheKey); it != cache.constEnd()) {
        return *it;
    }

    const int logicalSize = isSmall ? 16 : 28;
    static const QHash<QString, QString> kRichPngMap{
        {QStringLiteral("hole"), QStringLiteral(":/icons/resources/icons/pc_intersect.png")},
        {QStringLiteral("weld"), QStringLiteral(":/icons/resources/icons/pc_weld.png")},
        {QStringLiteral("section"), QStringLiteral(":/icons/resources/icons/pc_section.png")},
        {QStringLiteral("clear"), QStringLiteral(":/icons/resources/icons/pc_clear.png")},
        {QStringLiteral("curve"), QStringLiteral(":/icons/resources/icons/pc_curve.png")},
        {QStringLiteral("lead"), QStringLiteral(":/icons/resources/icons/LeadLine.png")},
        {QStringLiteral("outer-inner"), QStringLiteral(":/icons/resources/icons/CutType.png")},
        {QStringLiteral("measure"), QStringLiteral(":/icons/resources/icons/Measure.png")},
        {QStringLiteral("nest"), QStringLiteral(":/icons/resources/icons/nesting.png")},
        {QStringLiteral("sort"), QStringLiteral(":/icons/resources/icons/Sort.png")},
        {QStringLiteral("start"), QStringLiteral(":/icons/resources/icons/start.png")},
    };

    QIcon built;
    if (auto pngIt = kRichPngMap.constFind(iconKey); pngIt != kRichPngMap.constEnd()) {
        QPixmap src(*pngIt);
        if (!src.isNull()) {
            QPixmap scaled = src.scaled(logicalSize * 2, logicalSize * 2,
                                        Qt::KeepAspectRatio, Qt::SmoothTransformation);
            scaled.setDevicePixelRatio(2.0);
            built = wrapTwoStateIcon(scaled);
        }
    }
    if (built.isNull()) {
        built = wrapTwoStateIcon(drawVectorRibbonPixmap(iconKey, logicalSize));
    }
    cache.insert(cacheKey, built);
    return built;
}

QString globalIndustrialScrollbarAndTooltipQss() {
    return QStringLiteral(
        "QScrollBar:vertical { width: 7px; background: transparent; margin: 2px 1px; }"
        "QScrollBar::handle:vertical { background: #94A3B8; min-height: 26px; border-radius: 3px; }"
        "QScrollBar::handle:vertical:hover { background: #64748B; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; border: 0; background: none; }"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }"
        "QScrollBar:horizontal { height: 7px; background: transparent; margin: 1px 2px; }"
        "QScrollBar::handle:horizontal { background: #94A3B8; min-width: 26px; border-radius: 3px; }"
        "QScrollBar::handle:horizontal:hover { background: #64748B; }"
        "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0px; border: 0; background: none; }"
        "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { background: transparent; }"
        "QToolTip { background-color: #0F172A; color: #F8FAFC; border: 1px solid #334155; "
        "border-radius: 4px; padding: 4px 8px; font: 11px 'Segoe UI'; }");
}

void applyUnifiedDialogCardStyle(QDialog *dialog) {
    if (!dialog) return;
    dialog->setStyleSheet(QStringLiteral(
        "QDialog { background-color: #F4F6F9; color: #0F172A; font: 11px 'Segoe UI'; }"
        "QGroupBox { background-color: #FFFFFF; border: 1px solid #CBD5E1; border-radius: 6px; "
        "margin-top: 10px; padding-top: 8px; font: 600 11px 'Segoe UI'; color: #1E3A8A; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; "
        "left: 10px; padding: 0 5px; background-color: transparent; }"
        "QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox { background-color: #FFFFFF; color: #0F172A; "
        "border: 1px solid #CBD5E1; border-radius: 4px; padding: 2px 6px; min-height: 20px; }"
        "QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus { border: 1px solid #2563EB; }"
        "QLineEdit:read-only { background-color: #F1F5F9; color: #475569; }"
        "QListWidget, QTableWidget, QPlainTextEdit { background-color: #FFFFFF; border: 1px solid #CBD5E1; "
        "border-radius: 4px; selection-background-color: #DBEAFE; selection-color: #0F172A; }"
        "QHeaderView::section { background-color: #F1F5F9; color: #334155; font: 600 11px 'Segoe UI'; "
        "border: 0; border-bottom: 1px solid #CBD5E1; border-right: 1px solid #E2E8F0; padding: 4px 6px; }"
        "QPushButton { background-color: #FFFFFF; color: #1E293B; border: 1px solid #94A3B8; "
        "border-radius: 4px; padding: 4px 12px; font: 11px 'Segoe UI'; }"
        "QPushButton:hover { background-color: #EFF6FF; border-color: #2563EB; }"
        "QPushButton:disabled { background-color: #F1F5F9; color: #94A3B8; border-color: #CBD5E1; }"
        "QPushButton[primaryAction=\"true\"] { background-color: #2563EB; color: #FFFFFF; "
        "border: 1px solid #1D4ED8; font-weight: 600; }"
        "QPushButton[primaryAction=\"true\"]:hover { background-color: #1D4ED8; }"
        "QPushButton[primaryAction=\"true\"]:disabled { background-color: #93C5FD; border-color: #93C5FD; }"));

    if (auto *box = dialog->findChild<QDialogButtonBox *>()) {
        if (auto *okBtn = box->button(QDialogButtonBox::Ok)) {
            okBtn->setProperty("primaryAction", true);
            okBtn->style()->unpolish(okBtn);
            okBtn->style()->polish(okBtn);
        }
    }
    for (auto *btn : dialog->findChildren<QPushButton *>()) {
        if (btn->objectName() == QLatin1String("headConfirmBtn") ||
            btn->objectName() == QLatin1String("userParaConfirmBtn") ||
            btn->objectName() == QLatin1String("postExportGcodeBtn")) {
            btn->setProperty("primaryAction", true);
            btn->style()->unpolish(btn);
            btn->style()->polish(btn);
        }
    }
}

void installShopFloorSelectOnFocus(QObject *applicationObject) {
    if (!applicationObject) return;
    static bool installed = false;
    if (installed) return;
    installed = true;
    applicationObject->installEventFilter(new SelectAllOnFocusFilter(applicationObject));
}

QColor distinctPartBadgeColor(int index) {
    static const std::array<QColor, 8> kPalette{
        QColor("#2563EB"), // Royal Steel Blue
        QColor("#0D9488"), // Industrial Teal
        QColor("#7C3AED"), // Indigo Violet
        QColor("#0284C7"), // Cerulean Cyan
        QColor("#059669"), // Emerald
        QColor("#D97706"), // Amber
        QColor("#4F46E5"), // Cobalt
        QColor("#BE185D")  // Magenta Rose
    };
    return kPalette[static_cast<std::size_t>(std::max(0, index)) % kPalette.size()];
}

QString trHmi(UiLanguage lang, const char *key) {
    const QString k = QString::fromLatin1(key);
    if (lang == UiLanguage::English) {
        static const QHash<QString, QString> kEn{
            {QStringLiteral("ready_cam"), QStringLiteral("Ready · CAM")},
            {QStringLiteral("no_project"), QStringLiteral("No project loaded")},
            {QStringLiteral("project_modified"), QStringLiteral("Project modified / unsaved")},
            {QStringLiteral("empty_heading"), QStringLiteral("No parts added. Please select:")},
            {QStringLiteral("add_0"), QStringLiteral("Add from file")},
            {QStringLiteral("add_1"), QStringLiteral("Add standard part")},
            {QStringLiteral("add_2"), QStringLiteral("Add wrapping part")},
            {QStringLiteral("add_3"), QStringLiteral("Draw part")},
            {QStringLiteral("add_4"), QStringLiteral("Add railing part")},
            {QStringLiteral("add_5"), QStringLiteral("Quick create part")},
            {QStringLiteral("add_6"), QStringLiteral("Dismantling of stair railings")},
            {QStringLiteral("grp_view"), QStringLiteral("View")},
            {QStringLiteral("grp_pc"), QStringLiteral("Part correction")},
            {QStringLiteral("grp_gp"), QStringLiteral("Graphic process")},
            {QStringLiteral("grp_nest"), QStringLiteral("Nest")},
            {QStringLiteral("grp_process"), QStringLiteral("Process")},
            {QStringLiteral("stale_banner"), QStringLiteral("⚠ Source updated — run [Nest] to refresh bar layout")},
            {QStringLiteral("drop_hint"), QStringLiteral("Drop CAD (.step / .stp / .dxf / .eedf) or Project (.ltcp) to open")},
        };
        return kEn.value(k, k);
    }
    static const QHash<QString, QString> kVi{
        {QStringLiteral("ready_cam"), QStringLiteral("Sẵn sàng · CAM")},
        {QStringLiteral("no_project"), QStringLiteral("Chưa mở dự án")},
        {QStringLiteral("project_modified"), QStringLiteral("Dự án đã thay đổi / chưa lưu")},
        {QStringLiteral("empty_heading"), QStringLiteral("Chưa có phôi. Chọn cách tạo:")},
        {QStringLiteral("add_0"), QStringLiteral("Nhập từ file CAD (STEP/EEDF)")},
        {QStringLiteral("add_1"), QStringLiteral("Tạo ống tiêu chuẩn")},
        {QStringLiteral("add_2"), QStringLiteral("Bọc biên dạng 2D (DXF Wrap)")},
        {QStringLiteral("add_3"), QStringLiteral("Vẽ chi tiết 3D (Draw part)")},
        {QStringLiteral("add_4"), QStringLiteral("Tạo lan can (Railing)")},
        {QStringLiteral("add_5"), QStringLiteral("Tạo nhanh (Quick create)")},
        {QStringLiteral("add_6"), QStringLiteral("Bóc tách cầu thang (Stair)")},
        {QStringLiteral("grp_view"), QStringLiteral("Hiển thị")},
        {QStringLiteral("grp_pc"), QStringLiteral("Hiệu chỉnh phôi")},
        {QStringLiteral("grp_gp"), QStringLiteral("Công nghệ cắt")},
        {QStringLiteral("grp_nest"), QStringLiteral("Xếp phôi")},
        {QStringLiteral("grp_process"), QStringLiteral("Phân lớp")},
        {QStringLiteral("stale_banner"), QStringLiteral("⚠ Phôi nguồn vừa thay đổi — bấm [Nest] để xếp lại phôi")},
        {QStringLiteral("drop_hint"), QStringLiteral("Thả file CAD (.step / .stp / .dxf / .eedf) hoặc Dự án (.ltcp) vào đây")},
    };
    return kVi.value(k, k);
}

GCodeSyntaxHighlighter::GCodeSyntaxHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent) {}

void GCodeSyntaxHighlighter::highlightBlock(const QString &text) {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) return;

    if (trimmed.startsWith(';') || trimmed.startsWith('(')) {
        QTextCharFormat fmt;
        if (trimmed.contains(QStringLiteral("===")) || trimmed.contains(QStringLiteral("BAR REPEAT"))) {
            fmt.setForeground(QColor("#0369A1"));
            fmt.setFontWeight(QFont::Bold);
        } else {
            fmt.setForeground(QColor("#64748B"));
            fmt.setFontItalic(true);
        }
        setFormat(0, text.length(), fmt);
        return;
    }

    auto applyRegex = [&](const QRegularExpression &re, const QColor &color, bool bold) {
        auto it = re.globalMatch(text);
        QTextCharFormat fmt;
        fmt.setForeground(color);
        if (bold) fmt.setFontWeight(QFont::Bold);
        while (it.hasNext()) {
            const auto m = it.next();
            setFormat(m.capturedStart(), m.capturedLength(), fmt);
        }
    };

    static const QRegularExpression reRapid(QStringLiteral("\\bG0+\\b"));
    static const QRegularExpression reFeed(QStringLiteral("\\bG0*[123]\\b"));
    static const QRegularExpression reSetupG(QStringLiteral("\\bG(?:4|20|21|64|90|91|94)\\b"));
    static const QRegularExpression reLaserM(QStringLiteral("\\bM(?:62|63|64|65|67|68)\\b"));
    static const QRegularExpression reStopM(QStringLiteral("\\bM(?:0|00|1|2|02|30|311)\\b"));
    static const QRegularExpression reFeedVal(QStringLiteral("\\bF[-+]?[0-9]*\\.?[0-9]+"));
    static const QRegularExpression reRotary(QStringLiteral("\\b[AU][-+]?[0-9]*\\.?[0-9]+"));

    applyRegex(reSetupG, QColor("#475569"), true);
    applyRegex(reRapid, QColor("#0284C7"), true);
    applyRegex(reFeed, QColor("#059669"), true);
    applyRegex(reLaserM, QColor("#DC2626"), true);
    applyRegex(reStopM, QColor("#7C3AED"), true);
    applyRegex(reFeedVal, QColor("#B45309"), false);
    applyRegex(reRotary, QColor("#1E40AF"), false);
}

} // namespace ltc
