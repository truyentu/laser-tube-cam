#pragma once

#include <QWidget>
#include <core/tube_profile.h>
#include <core/toolpath.h>
#include <core/cut_feature.h>
#include <filesystem>

namespace ltc {

class TubeViewerWidget : public QWidget {
    Q_OBJECT

public:
    explicit TubeViewerWidget(QWidget* parent = nullptr);
    ~TubeViewerWidget() override;

    void displayTube(const TubeProfile& profile);
    void displayStepShape(const std::filesystem::path& stepFile);
    void displayToolpath(const ToolpathSet& toolpaths, const TubeProfile& profile);
    void displayFeatureBoundaries(const FeatureList& features);

    // Animation support
    void updateFrame(double x, double a, bool laserOn);
    void createLaserMarker(double tubeRadius, double standoff);

    void clearAll();
    void fitAll();

protected:
    void showEvent(QShowEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    QPaintEngine* paintEngine() const override;

private:
    class Impl;
    Impl* impl_;
};

} // namespace ltc
