#pragma once

#include <QWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QColor>
#include <core/project_layers.h>

namespace ltc {

class LayerPanelWidget : public QWidget {
    Q_OBJECT

public:
    explicit LayerPanelWidget(QWidget* parent = nullptr);

    int activeLayer() const { return activeLayer_; }
    QColor layerColor(int index) const;
    void setCatalogue(const std::array<ProjectLayer,8>&);

signals:
    void layerSelected(int layerIndex);
    void layerDoubleClicked(int layerIndex);
    void settingsRequested();

private:
    static constexpr int NUM_LAYERS = 8;
    QToolButton* swatches_[NUM_LAYERS] = {};
    int activeLayer_ = 0;

    static const QColor kLayerColors[NUM_LAYERS];
};

} // namespace ltc
