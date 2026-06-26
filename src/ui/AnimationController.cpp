#include "AnimationController.h"
#include <algorithm>

namespace ltc {

AnimationController::AnimationController(QObject* parent)
    : QObject(parent) {
    timer_.setInterval(33);  // 30fps
    connect(&timer_, &QTimer::timeout, this, &AnimationController::tick);
}

void AnimationController::setData(const MachineToolpathSet& paths, double tubeRadius) {
    tubeRadius_ = tubeRadius;
    allPoints_.clear();

    for (size_t pi = 0; pi < paths.paths.size(); pi++) {
        const auto& mpath = paths.paths[pi];

        // Insert rapid move between features (air move)
        if (pi > 0 && !allPoints_.empty() && !mpath.points.empty()) {
            MachinePoint rapid;
            rapid.X = mpath.points.front().X;
            rapid.A = mpath.points.front().A;
            rapid.F = 0;
            rapid.P = 0;
            rapid.type = CLPoint::Rapid;
            allPoints_.push_back(rapid);
        }

        for (const auto& pt : mpath.points) {
            allPoints_.push_back(pt);
        }
    }

    stop();
}

void AnimationController::play() {
    if (allPoints_.size() < 2) return;
    playing_ = true;
    timer_.start();
}

void AnimationController::pause() {
    playing_ = false;
    timer_.stop();
}

void AnimationController::stop() {
    playing_ = false;
    timer_.stop();
    currentIndex_ = 0;
    interpolation_ = 0.0;
    lastEmittedIndex_ = -1;
    updateState();
    emit positionChanged(currentX_, currentA_, laserOn_);
    emit progressChanged(0, totalPoints());
}

void AnimationController::setSpeed(double multiplier) {
    speedMultiplier_ = std::clamp(multiplier, 0.1, 10.0);
}

void AnimationController::seekTo(int pointIndex) {
    if (pointIndex < 0) pointIndex = 0;
    if (pointIndex >= static_cast<int>(allPoints_.size()))
        pointIndex = static_cast<int>(allPoints_.size()) - 1;
    currentIndex_ = pointIndex;
    interpolation_ = 0.0;
    updateState();
    emit positionChanged(currentX_, currentA_, laserOn_);
    emit progressChanged(currentIndex_, totalPoints());
}

QString AnimationController::statusText() const {
    if (allPoints_.empty()) return "No data";
    if (currentIndex_ >= static_cast<int>(allPoints_.size()) - 1) return "Finished";

    const auto& cur = allPoints_[currentIndex_];
    QString typeStr;
    switch (cur.type) {
        case CLPoint::Rapid:   typeStr = "Rapid"; break;
        case CLPoint::Pierce:  typeStr = "Pierce"; break;
        case CLPoint::Cut:     typeStr = "Cutting"; break;
        case CLPoint::LeadIn:  typeStr = "Lead-In"; break;
        case CLPoint::LeadOut: typeStr = "Lead-Out"; break;
        case CLPoint::Engrave: typeStr = "Engrave"; break;
    }

    return QString("%1 | X=%2 A=%3 | %4/%5")
        .arg(typeStr)
        .arg(currentX_, 0, 'f', 1)
        .arg(currentA_, 0, 'f', 1)
        .arg(currentIndex_)
        .arg(totalPoints());
}

void AnimationController::tick() {
    if (!playing_ || allPoints_.size() < 2) return;
    advancePosition();
    updateState();
    emit positionChanged(currentX_, currentA_, laserOn_);

    // Only emit progress when index changes (throttle UI updates)
    if (currentIndex_ != lastEmittedIndex_) {
        emit progressChanged(currentIndex_, totalPoints());
        lastEmittedIndex_ = currentIndex_;
    }
}

void AnimationController::advancePosition() {
    if (currentIndex_ >= static_cast<int>(allPoints_.size()) - 1) {
        playing_ = false;
        timer_.stop();
        emit animationFinished();
        return;
    }

    const auto& cur = allPoints_[currentIndex_];
    const auto& next = allPoints_[currentIndex_ + 1];

    if (cur.type == CLPoint::Rapid) {
        // Rapid: fast interpolation (complete in ~5 frames = 165ms)
        interpolation_ += 0.2 * speedMultiplier_;
        if (interpolation_ >= 1.0) {
            currentIndex_++;
            interpolation_ = 0.0;
        }
    } else {
        // Cutting: advance based on feedrate and speed
        double dX = next.X - cur.X;
        double dA = next.A - cur.A;
        double segLen = std::sqrt(dX * dX + std::pow(dA * M_PI / 180.0 * tubeRadius_, 2));
        double feedrate = std::max(cur.F, 100.0);
        double timeForSeg = (segLen / feedrate) * 60.0;  // seconds

        double dt = 0.033 * speedMultiplier_;
        interpolation_ += dt / std::max(timeForSeg, 0.001);

        if (interpolation_ >= 1.0) {
            currentIndex_++;
            interpolation_ = 0.0;
        }
    }
}

void AnimationController::updateState() {
    if (allPoints_.empty()) return;
    if (currentIndex_ >= static_cast<int>(allPoints_.size()) - 1) {
        currentX_ = allPoints_.back().X;
        currentA_ = allPoints_.back().A;
        laserOn_ = false;
        return;
    }
    const auto& cur = allPoints_[currentIndex_];
    const auto& next = allPoints_[currentIndex_ + 1];
    currentX_ = cur.X + (next.X - cur.X) * interpolation_;
    currentA_ = cur.A + (next.A - cur.A) * interpolation_;
    laserOn_ = (cur.type != CLPoint::Rapid && cur.P > 0);
}

} // namespace ltc
