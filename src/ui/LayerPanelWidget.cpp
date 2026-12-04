#include "LayerPanelWidget.h"
#include <QLabel>
#include <QPainter>
#include <QPushButton>
namespace ltc {
namespace {
class LayerSwatchButton final : public QToolButton {
public:
    LayerSwatchButton(int layerNumber, QWidget *parent)
        : QToolButton(parent), layerNumber_(layerNumber) {}
protected:
    void paintEvent(QPaintEvent *ev) override {
        QToolButton::paintEvent(ev);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const QColor bg = property("layerColor").value<QColor>();
        const int luma = bg.isValid() ? (bg.red() * 299 + bg.green() * 587 + bg.blue() * 114) / 1000 : 128;
        QFont f(QStringLiteral("Segoe UI"));
        f.setPixelSize(9);
        f.setBold(true);
        p.setFont(f);
        p.setPen(luma > 145 ? QColor(15, 23, 42, 195) : QColor(255, 255, 255, 225));
        p.drawText(rect().adjusted(0, 0, -2, -1), Qt::AlignRight | Qt::AlignBottom,
                   QString::number(layerNumber_));
    }
private:
    int layerNumber_ = 1;
};
} // namespace
const QColor LayerPanelWidget::kLayerColors[NUM_LAYERS] = {
    QColor("#00ff00"), QColor("#ffff00"), QColor("#2563eb"), QColor("#8383ff"),
    QColor("#00ffff"), QColor("#ff00ff"), QColor("#ff0000"), QColor("#ff7f38")};
LayerPanelWidget::LayerPanelWidget(QWidget *parent) : QWidget(parent) {
    setObjectName("camLayers");
    setFixedWidth(28);
    setStyleSheet("QWidget#camLayers {background:#F1F5F9;border-left:1px solid #CBD5E1;}");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->setSpacing(2);
    auto *btnCut = new QPushButton(QStringLiteral("\u2713"), this);
    btnCut->setObjectName("layerQuickDefaultBtn");
    btnCut->setFixedSize(22, 20);
    btnCut->setToolTip(QStringLiteral("Jump to L1 (Default Cut)"));
    btnCut->setStyleSheet(
        "QPushButton {background:#FFFFFF;color:#16A34A;border:1px solid #CBD5E1;border-radius:3px;font:bold 11px 'Segoe UI';padding:0;}"
        "QPushButton:hover {background:#DCFCE7;border-color:#16A34A;}");
    connect(btnCut, &QPushButton::clicked, this, [this] {
        if (swatches_[0]) swatches_[0]->click();
    });
    auto *btnMark = new QPushButton(QStringLiteral("M"), this);
    btnMark->setObjectName("layerQuickMarkBtn");
    btnMark->setFixedSize(22, 20);
    btnMark->setToolTip(QStringLiteral("Jump to L8 (Mark / Engrave)"));
    btnMark->setStyleSheet(
        "QPushButton {background:#FFFFFF;color:#EA580C;border:1px solid #CBD5E1;border-radius:3px;font:bold 10px 'Segoe UI';padding:0;}"
        "QPushButton:hover {background:#FFEDD5;border-color:#EA580C;}");
    connect(btnMark, &QPushButton::clicked, this, [this] {
        if (swatches_[NUM_LAYERS - 1]) swatches_[NUM_LAYERS - 1]->click();
    });
    layout->addWidget(btnCut, 0, Qt::AlignHCenter);
    layout->addWidget(btnMark, 0, Qt::AlignHCenter);
    layout->addSpacing(2);
    for (int i = 0; i < NUM_LAYERS; ++i) {
        auto *button = new LayerSwatchButton(i + 1, this);
        swatches_[i] = button;
        button->setProperty("layerColor", kLayerColors[i]);
        button->setObjectName(QString("viewLayer%1").arg(i + 1));
        button->setFixedSize(22, 23);
        button->setCheckable(true);
        button->setToolTip(QStringLiteral("L%1 \u00b7 view only").arg(i + 1));
        button->setStyleSheet(
            QString("QToolButton {background:%1;border:1px solid #94A3B8;border-radius:3px;} "
                    "QToolButton:checked {border:2px solid #0F172A;} "
                    "QToolButton:focus {outline:1px solid #2563EB;}")
                .arg(kLayerColors[i].name()));
        connect(button, &QToolButton::clicked, this, [this, i] {
            for (int n = 0; n < NUM_LAYERS; ++n)
                swatches_[n]->setChecked(n == i);
            activeLayer_ = i;
            emit layerSelected(i);
        });
        layout->addWidget(button, 0, Qt::AlignHCenter);
    }
    swatches_[0]->setChecked(true);
    layout->addStretch();
}
QColor LayerPanelWidget::layerColor(int index) const {
    return index >= 0 && index < NUM_LAYERS ? swatches_[index]->property("layerColor").value<QColor>() : QColor(Qt::white);
}
void LayerPanelWidget::setCatalogue(const std::array<ProjectLayer,8>& layers) {
    for(int i=0;i<8;++i) {
        const QColor color(QString::fromStdString(layers[i].color));
        swatches_[i]->setProperty("layerColor",color);
        swatches_[i]->setToolTip(QStringLiteral("L%1 \u00b7 %2 \u00b7 view only").arg(i+1).arg(QString::fromStdString(layers[i].name)));
        swatches_[i]->setStyleSheet(
            QString("QToolButton {background:%1;border:1px solid #94A3B8;border-radius:3px;} "
                    "QToolButton:checked {border:2px solid #0F172A;} "
                    "QToolButton:focus {outline:1px solid #2563EB;}").arg(color.name()));
    }
}
} // namespace ltc
