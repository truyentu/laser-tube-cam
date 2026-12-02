#include "LayerPanelWidget.h"
#include <QLabel>
namespace ltc {
const QColor LayerPanelWidget::kLayerColors[NUM_LAYERS] = {
    QColor("#00ff00"), QColor("#ffff00"), QColor("#0000ff"), QColor("#8383ff"),
    QColor("#00ffff"), QColor("#ff00ff"), QColor("#ff0000"), QColor("#ff7f38")};
LayerPanelWidget::LayerPanelWidget(QWidget *parent) : QWidget(parent) {
    setObjectName("camLayers");
    setFixedWidth(27);
    setStyleSheet("QWidget#camLayers {background:#f7f7f7;border-left:1px solid #aaa;}");
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(1, 0, 0, 0);
    layout->setSpacing(0);
    auto *tools = new QLabel(QStringLiteral("\u2713<br>\u00d7"), this);
    tools->setFixedHeight(46);
    tools->setAlignment(Qt::AlignCenter);
    tools->setStyleSheet("color:#818181;font-size:13px;background:#f7f7f7;border-bottom:1px solid #aaa;");
    layout->addWidget(tools);
    for (int i = 0; i < NUM_LAYERS; ++i) {
        auto *button = new QToolButton(this);
        swatches_[i] = button;
        button->setObjectName(QString("viewLayer%1").arg(i + 1));
        button->setFixedSize(22, 23);
        button->setCheckable(true);
        button->setToolTip(QStringLiteral("L%1 \u00b7 view only").arg(i + 1));
        button->setStyleSheet(
            QString("QToolButton {background:%1;border:2px solid white;} QToolButton:checked {border:2px "
                    "solid #567697;} QToolButton:focus {outline:1px solid #777;}")
                .arg(kLayerColors[i].name()));
        connect(button, &QToolButton::clicked, this, [this, i] {
            for (int n = 0; n < NUM_LAYERS; ++n)
                swatches_[n]->setChecked(n == i);
            activeLayer_ = i;
            emit layerSelected(i);
        });
        layout->addSpacing(1);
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
        swatches_[i]->setStyleSheet(QString("QToolButton {background:%1;border:2px solid white;} QToolButton:checked {border:2px solid #567697;} QToolButton:focus {outline:1px solid #777;}").arg(color.name()));
    }
}
} // namespace ltc
