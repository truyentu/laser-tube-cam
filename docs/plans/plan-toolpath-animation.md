# Implementation Plan: Toolpath Animation (Level 1)

> **Spec reference:** `docs/spec-toolpath-animation.md`
> **Priority:** High — enables visual verification of cut path correctness
> **Depends on:** Cut path detection working (✅), MachineToolpathSet generated (✅)

---

## Task 1: AnimationController — State & Timer Logic

**Files:** Create `src/ui/AnimationController.h`, `src/ui/AnimationController.cpp`

### Step 1: AnimationController.h

```cpp
#pragma once

#include <QObject>
#include <QTimer>
#include <core/toolpath.h>
#include <vector>

namespace ltc {

class AnimationController : public QObject {
    Q_OBJECT

public:
    explicit AnimationController(QObject* parent = nullptr);

    void setData(const MachineToolpathSet& paths, double tubeRadius);
    void play();
    void pause();
    void stop();
    void seekTo(int pointIndex);
    void setSpeed(double multiplier);  // 0.1x — 10x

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

    double currentX_ = 0.0;
    double currentA_ = 0.0;
    bool laserOn_ = false;

    void advancePosition();
    void updateState();
};

} // namespace ltc
```

### Step 2: AnimationController.cpp

```cpp
// Key logic:
void AnimationController::tick() {
    if (!playing_ || allPoints_.size() < 2) return;
    advancePosition();
    updateState();
    emit positionChanged(currentX_, currentA_, laserOn_);
    emit progressChanged(currentIndex_, totalPoints());
}

void AnimationController::advancePosition() {
    if (currentIndex_ >= (int)allPoints_.size() - 1) {
        playing_ = false;
        emit animationFinished();
        return;
    }

    const auto& cur = allPoints_[currentIndex_];
    const auto& next = allPoints_[currentIndex_ + 1];

    if (cur.type == CLPoint::Rapid) {
        // Rapid: jump instantly
        currentIndex_++;
        interpolation_ = 0.0;
    } else {
        // Cutting: advance based on feedrate and speed
        double dX = next.X - cur.X;
        double dA = next.A - cur.A;
        double segLen = std::sqrt(dX*dX + std::pow(dA * M_PI/180.0 * tubeRadius_, 2));
        double feedrate = std::max(cur.F, 100.0);  // min 100 mm/min
        double timeForSeg = (segLen / feedrate) * 60.0;  // seconds

        double dt = 0.033 * speedMultiplier_;  // 33ms * speed
        interpolation_ += dt / std::max(timeForSeg, 0.001);

        if (interpolation_ >= 1.0) {
            currentIndex_++;
            interpolation_ = 0.0;
        }
    }
}

void AnimationController::updateState() {
    if (currentIndex_ >= (int)allPoints_.size() - 1) {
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
```

### Step 3: Commit

```
feat(ui): add AnimationController with timer-based toolpath playback
```

---

## Task 2: Flatten MachineToolpathSet → Point Sequence

**Files:** `src/ui/AnimationController.cpp`

### Step 1: `setData()` implementation

```cpp
void AnimationController::setData(const MachineToolpathSet& paths, double tubeRadius) {
    tubeRadius_ = tubeRadius;
    allPoints_.clear();
    
    for (const auto& mpath : paths.paths) {
        for (const auto& pt : mpath.points) {
            allPoints_.push_back(pt);
        }
    }
    
    stop();  // reset to beginning
}
```

### Step 2: Include in Task 1 commit (same file)

---

## Task 3: TubeViewerWidget — setTubeLocation() + Laser Marker

**Files:** `src/ui/TubeViewerWidget.h`, `src/ui/TubeViewerWidget.cpp`

### Step 1: Add methods to header

```cpp
    // Animation support
    void setTubeLocation(double x, double a);  // translate + rotate tube
    void setLaserMarker(bool on);              // show/hide laser indicator
    void createLaserMarker(double tubeRadius, double standoff);
```

### Step 2: Implement setTubeLocation()

```cpp
void TubeViewerWidget::setTubeLocation(double x, double a) {
#ifdef LTC_HAS_OCCT
    if (impl_->tubeShape.IsNull() || impl_->context.IsNull()) return;

    gp_Trsf trsf;
    gp_Ax1 xAxis(gp_Pnt(0,0,0), gp_Dir(1,0,0));
    
    // Rotate tube around X-axis by angle A
    gp_Trsf rotTrsf;
    rotTrsf.SetRotation(xAxis, a * M_PI / 180.0);
    
    // Translate so current X position is at laser (X=0)
    gp_Trsf transTrsf;
    transTrsf.SetTranslation(gp_Vec(-x, 0, 0));
    
    trsf = transTrsf * rotTrsf;
    
    impl_->context->SetLocation(impl_->tubeShape, TopLoc_Location(trsf));
    
    // Move toolpath wires with tube
    for (auto& wire : impl_->toolpathShapes) {
        if (!wire.IsNull()) {
            impl_->context->SetLocation(wire, TopLoc_Location(trsf));
        }
    }
    
    impl_->view->Redraw();
    update();
#endif
}
```

### Step 3: Implement laser marker

```cpp
void TubeViewerWidget::createLaserMarker(double tubeRadius, double standoff) {
#ifdef LTC_HAS_OCCT
    // Create small sphere at laser position (fixed)
    gp_Pnt laserPos(0, tubeRadius + standoff, 0);
    BRepPrimAPI_MakeSphere sphere(laserPos, 1.5);  // 1.5mm radius marker
    impl_->laserMarker = new AIS_Shape(sphere.Shape());
    impl_->laserMarker->SetColor(Quantity_NOC_GRAY50);
    impl_->context->Display(impl_->laserMarker, AIS_Shaded, -1, Standard_False);
#endif
}

void TubeViewerWidget::setLaserMarker(bool on) {
#ifdef LTC_HAS_OCCT
    if (impl_->laserMarker.IsNull()) return;
    impl_->laserMarker->SetColor(on ? Quantity_NOC_RED : Quantity_NOC_GRAY50);
    impl_->context->Redisplay(impl_->laserMarker, Standard_False);
    impl_->view->Redraw();
#endif
}
```

### Step 4: Add `laserMarker` to Impl

```cpp
class TubeViewerWidget::Impl {
public:
    // ... existing ...
    Handle(AIS_Shape) laserMarker;
};
```

### Step 5: Commit

```
feat(ui): add tube animation support — setTubeLocation + laser marker
```

---

## Task 4: UI Controls (Play/Pause/Speed/Progress)

**Files:** `src/ui/MainWindow.h`, `src/ui/MainWindow.cpp`

### Step 1: Add animation widgets to MainWindow

```cpp
// Header additions:
#include "AnimationController.h"
class QSlider;
class QPushButton;

// Members:
AnimationController* animController_ = nullptr;
QPushButton* playBtn_ = nullptr;
QPushButton* stopBtn_ = nullptr;
QSlider* speedSlider_ = nullptr;
QSlider* progressSlider_ = nullptr;
QLabel* animStatus_ = nullptr;
```

### Step 2: Create animation toolbar/panel

```cpp
void MainWindow::setupAnimationPanel() {
    auto* animBar = new QToolBar("Animation", this);
    addToolBar(Qt::BottomToolBarArea, animBar);
    
    playBtn_ = new QPushButton("▶ Play");
    stopBtn_ = new QPushButton("⏹ Stop");
    speedSlider_ = new QSlider(Qt::Horizontal);
    speedSlider_->setRange(1, 100);  // 0.1x to 10x
    speedSlider_->setValue(10);      // default 1.0x
    progressSlider_ = new QSlider(Qt::Horizontal);
    animStatus_ = new QLabel("Ready");
    
    animBar->addWidget(playBtn_);
    animBar->addWidget(stopBtn_);
    animBar->addWidget(new QLabel(" Speed:"));
    animBar->addWidget(speedSlider_);
    animBar->addWidget(progressSlider_);
    animBar->addWidget(animStatus_);
    
    // Initially disabled until Generate
    playBtn_->setEnabled(false);
    stopBtn_->setEnabled(false);
}
```

### Step 3: Connect signals

```cpp
// In setupUi() or constructor:
animController_ = new AnimationController(this);

connect(playBtn_, &QPushButton::clicked, this, [this]{
    if (animController_->isPlaying()) {
        animController_->pause();
        playBtn_->setText("▶ Play");
    } else {
        animController_->play();
        playBtn_->setText("⏸ Pause");
    }
});

connect(stopBtn_, &QPushButton::clicked, this, [this]{
    animController_->stop();
    playBtn_->setText("▶ Play");
});

connect(speedSlider_, &QSlider::valueChanged, this, [this](int val){
    animController_->setSpeed(val / 10.0);
});

connect(progressSlider_, &QSlider::sliderMoved, this, [this](int val){
    animController_->seekTo(val);
});

connect(animController_, &AnimationController::positionChanged,
    this, [this](double x, double a, bool laserOn){
        viewer_->setTubeLocation(x, a);
        viewer_->setLaserMarker(laserOn);
    });

connect(animController_, &AnimationController::progressChanged,
    this, [this](int index, int total){
        progressSlider_->setRange(0, total);
        progressSlider_->setValue(index);
        animStatus_->setText(animController_->statusText());
    });

connect(animController_, &AnimationController::animationFinished,
    this, [this]{
        playBtn_->setText("▶ Play");
    });
```

### Step 4: Enable after Generate

```cpp
// In onGenerate(), after pipeline completes:
animController_->setData(doc_.machinePaths, doc_.profile.outerRadius);
viewer_->createLaserMarker(doc_.profile.outerRadius, doc_.machine.defaultStandoff);
playBtn_->setEnabled(true);
stopBtn_->setEnabled(true);
progressSlider_->setRange(0, animController_->totalPoints());
```

### Step 5: Commit

```
feat(ui): add animation controls — play/pause/stop/speed/progress
```

---

## Task 5: Keyboard Shortcuts

**Files:** `src/ui/MainWindow.cpp`

### Step 1: Override keyPressEvent or use QShortcut

```cpp
// In setupAnimationPanel():
new QShortcut(QKeySequence(Qt::Key_Space), this, [this]{
    playBtn_->click();
});
new QShortcut(QKeySequence(Qt::Key_Left), this, [this]{
    animController_->seekTo(animController_->currentIndex() - 1);
});
new QShortcut(QKeySequence(Qt::Key_Right), this, [this]{
    animController_->seekTo(animController_->currentIndex() + 1);
});
new QShortcut(QKeySequence(Qt::Key_Home), this, [this]{
    animController_->stop();
});
new QShortcut(QKeySequence(Qt::Key_End), this, [this]{
    animController_->seekTo(animController_->totalPoints() - 1);
});
```

### Step 2: Commit

```
feat(ui): add keyboard shortcuts for animation (Space/Arrow/Home/End)
```

---

## Task 6: Integration Test

### Step 1: Verify flow

```
1. Open test_onh.STEP → Generate
2. Click Play → tube starts moving, laser marker appears
3. Speed slider → animation faster/slower
4. Progress slider → scrub to any point
5. Pause → tube stops
6. Stop → reset to start
7. Space → toggle play/pause
```

### Step 2: Visual verification

```
- Tube rotates smoothly (no jumps between features)
- Laser marker: RED during cut, GRAY during rapid
- Cut paths visible on tube surface move with tube
- Progress bar advances smoothly
- No crashes on stop/restart
```

### Step 3: Commit

```
test(ui): verify toolpath animation with real STEP file
```

---

## Execution Order & Dependencies

```
Task 1 (AnimationController) — independent
  ↓
Task 2 (flatten data) — part of Task 1
  ↓
Task 3 (TubeViewerWidget animation) — independent of Task 1
  ↓
Task 4 (UI controls) — depends on Task 1 + Task 3
  ↓
Task 5 (Keyboard shortcuts) — depends on Task 4
  ↓
Task 6 (Integration test) — depends on all
```

**Parallel possible:** Task 1 and Task 3 can be done simultaneously.

---

## Risk Assessment

| Risk | Mitigation |
|------|-----------|
| SetLocation performance poor | Profile — fallback to lower framerate |
| Rapid jumps look jarring | Add short interpolation (50ms) for rapids |
| Progress slider jitter | Only update every 5 ticks, not every frame |
| Tube disappears during transform | Verify transform composition order |
| MOC not processing timer events | Ensure QTimer connected properly |

---

## Estimated Effort

| Task | Effort |
|------|--------|
| Task 1: AnimationController | Medium |
| Task 2: Flatten data | Low (part of Task 1) |
| Task 3: Viewer animation | Medium |
| Task 4: UI controls | Medium |
| Task 5: Keyboard shortcuts | Low |
| Task 6: Integration test | Low |
| **Total** | **~3-4 hours** |
