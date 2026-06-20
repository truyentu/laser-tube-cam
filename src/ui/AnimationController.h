#pragma once

#include <QObject>
#include <QTimer>
#include <core/toolpath.h>
#include <vector>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

class AnimationController : public QObject {
    Q_OBJECT

public:
    explicit AnimationController(QObject* parent = nullptr);

    void setData(const MachineToolpathSet& paths, double tubeRadius);
    void play();
    void pause();
    void stop();
    void setSpeed(double multiplier);
    void seekTo(int pointIndex);

    bool isPlaying() const { return playing_; }
    int totalPoints() const { return static_cast<int>(allPoints_.size()); }
    int currentIndex() const { return currentIndex_; }
    double currentX() const { return currentX_; }
    double currentA() const { return currentA_; }
    bool laserOn() const { return laserOn_; }
    QString statusText() const;

signals:
    void positionChanged(double x, double a, bool laserOn);
    void progressChanged(int index, int total);
    void animationFinished();

private slots:
    void tick();

private:
    QTimer timer_;
    std::vector<MachinePoint> allPoints_;
    double tubeRadius_ = 25.0;

    int currentIndex_ = 0;
    double interpolation_ = 0.0;
    bool playing_ = false;
    double speedMultiplier_ = 1.0;
    int lastEmittedIndex_ = -1;

    double currentX_ = 0.0;
    double currentA_ = 0.0;
    bool laserOn_ = false;

    void advancePosition();
    void updateState();
};

} // namespace ltc
