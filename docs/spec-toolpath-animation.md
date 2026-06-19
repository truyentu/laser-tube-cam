# Spec: Toolpath Animation (Level 1 — Cutting Simulation)

> **Goal:** Mô phỏng quá trình cắt ống — tube di chuyển liên tục theo MachinePoints, laser head cố định, laser ON/OFF visual feedback.

---

## 1. Concept — Giống máy thật

```
LASER HEAD: CỐ ĐỊNH tại vị trí (0, R+standoff, 0)
            Marker đỏ = ON, marker xám = OFF

TUBE:       DI CHUYỂN mỗi frame
            - Translate dọc X (feed axis)
            - Rotate quanh X (A axis — rotation)
            
Mỗi MachinePoint(X, A) → tube nhận transform:
  - Translate: -(X - currentX) dọc X  (tube dịch ngược để laser "cắt" đúng vị trí)
  - Rotate: A degrees quanh X axis
```

**Camera:** Cố định nhìn vào laser point — user có thể orbit/pan nhưng animation luôn visible.

---

## 2. Data Source

Animation dùng `MachineToolpathSet` (post-kinematics, đã ordered):

```cpp
struct MachinePoint {
    double X;   // feed axis position (mm)
    double A;   // rotation angle (degrees, continuous unwrapped)
    double F;   // feedrate (mm/min), 0 = rapid
    double P;   // power, 0 = laser off
    CLPoint::PointType type;  // Rapid/Pierce/Cut/LeadIn/LeadOut/Engrave
};
```

**Flatten all paths into 1 sequence:**
```cpp
std::vector<MachinePoint> allPoints;
for (const auto& path : machinePaths.paths) {
    for (const auto& pt : path.points) {
        allPoints.push_back(pt);
    }
}
// allPoints[0..N] = full animation sequence
```

---

## 3. Animation State

```cpp
struct AnimationState {
    int currentIndex = 0;           // current point in allPoints
    double interpolation = 0.0;     // 0..1 between currentIndex and next
    bool playing = false;
    double speedMultiplier = 1.0;   // 0.1x to 10x
    
    // Derived per frame:
    double currentX = 0.0;
    double currentA = 0.0;
    bool laserOn = false;
};
```

---

## 4. Frame Update Logic

```
Every timer tick (33ms = 30fps):
  If not playing: return
  
  // Advance position based on speed
  dt = 33ms * speedMultiplier
  
  // Distance to travel this frame (based on feedrate)
  MachinePoint& cur = allPoints[currentIndex]
  MachinePoint& next = allPoints[currentIndex + 1]
  
  If cur.type == Rapid:
    // Rapid: move instantly (or fast — configurable)
    currentIndex++
    interpolation = 0
  Else:
    // Cutting: interpolate based on feedrate
    dX = next.X - cur.X
    dA = next.A - cur.A
    segmentLength = sqrt(dX² + (dA * π/180 * R)²)
    feedrate = cur.F  // mm/min
    timeForSegment = segmentLength / feedrate * 60.0  // seconds
    
    interpolation += dt / (timeForSegment * 1000.0)
    If interpolation >= 1.0:
      currentIndex++
      interpolation = 0
  
  // Compute current position (interpolated)
  currentX = cur.X + (next.X - cur.X) * interpolation
  currentA = cur.A + (next.A - cur.A) * interpolation
  
  // Laser state
  laserOn = (cur.type != Rapid && cur.P > 0)
  
  // Apply transform to tube shape
  updateTubeTransform(currentX, currentA)
  updateLaserMarker(laserOn)
```

---

## 5. Visual Elements

### 5.1 Tube Shape
```cpp
// Transform tube each frame:
gp_Trsf trsf;
gp_Ax1 xAxis(gp_Pnt(0,0,0), gp_Dir(1,0,0));
trsf.SetRotation(xAxis, currentA * M_PI / 180.0);
// Translate so current cut point is at laser position (X=0)
gp_Trsf translate;
translate.SetTranslation(gp_Vec(-currentX, 0, 0));
gp_Trsf combined = translate * trsf;

AIS_InteractiveContext::SetLocation(tubeShape, TopLoc_Location(combined));
```

### 5.2 Laser Head Marker
```cpp
// Fixed position: top of tube
gp_Pnt laserPos(0, outerRadius + standoff, 0);

// Sphere marker:
//   Laser ON:  red, size=2mm
//   Laser OFF: gray, size=1mm, semi-transparent
Handle(AIS_Shape) laserMarker;  // small sphere at laserPos
```

### 5.3 Cut Trail (optional, nice-to-have)
```
Đường đã cắt hiện màu xanh trên bề mặt tube.
Implement: accumulate gp_Pnt mỗi frame laser ON → build wire → display.
Vì tube xoay nên trail cần transform cùng tube.
```

---

## 6. UI Controls

```
┌──────────────────────────────────────────────────────────┐
│ [▶ Play] [⏸ Pause] [⏹ Stop] [Speed: ===●===] [1.0x]   │
│ [Progress: ════════════●══════════════] [45%] [1:23/3:05]│
└──────────────────────────────────────────────────────────┘
```

### Widgets:
| Widget | Type | Function |
|--------|------|----------|
| Play/Pause | QPushButton (toggle) | Start/stop animation |
| Stop | QPushButton | Reset to frame 0 |
| Speed slider | QSlider (0.1x — 10x) | Animation speed |
| Progress slider | QSlider | Scrub to any point in sequence |
| Time label | QLabel | "1:23 / 3:05" current/total |
| Status label | QLabel | "Cutting Feature 3" or "Rapid to Feature 4" |

### Keyboard shortcuts:
| Key | Action |
|-----|--------|
| Space | Play/Pause toggle |
| Left/Right arrow | Step -1/+1 point |
| Home/End | Jump to start/end |

---

## 7. Integration with MainWindow

```cpp
// After Generate:
// 1. Convert MachineToolpathSet → flat point list
// 2. Store in animation controller
// 3. Enable Play button

// Animation panel: QDockWidget at bottom (below 3D viewer)
// OR: toolbar with controls above viewer
```

### Signal flow:
```
QTimer (30fps) → AnimationController::tick()
  → compute new X, A, laserOn
  → emit positionChanged(X, A, laserOn)

TubeViewerWidget::onPositionChanged(X, A, laserOn)
  → SetLocation(tube, new transform)
  → update laser marker color
  → Redraw()

Progress slider → AnimationController::seekTo(index)
Speed slider → AnimationController::setSpeed(multiplier)
```

---

## 8. Performance

- `SetLocation()`: O(1) — chỉ thay matrix, không rebuild geometry
- `Redraw()`: ~5-10ms cho tube + markers
- Target: **60fps** smooth (16ms budget), thực tế 30fps đủ
- Point count: typical 500-5000 points → animation 30s-5min ở 1x speed

---

## 9. Edge Cases

| Case | Handling |
|------|----------|
| Rapid move (F=0) | Move instantly or very fast (10x normal speed) |
| Very slow feedrate | Cap minimum animation speed so user doesn't wait forever |
| Sequence end | Stop, enable replay |
| User scrubs during play | Pause, seek to position |
| Window resize during animation | Continue — `SetLocation` independent of view |
| No MachineToolpathSet | Disable Play button, show "Generate first" |

---

## 10. Files to Create/Modify

```
src/ui/
├── AnimationController.h     ← NEW: animation state + logic
├── AnimationController.cpp   ← NEW
├── MainWindow.h/.cpp         ← add animation panel + controls
└── TubeViewerWidget.h/.cpp   ← add setTubeLocation(), laser marker
```

---

## 11. Implementation Tasks

| # | Task | Effort |
|---|------|--------|
| 1 | AnimationController (state, timer, interpolation) | Medium |
| 2 | Flatten MachineToolpathSet → point sequence | Low |
| 3 | TubeViewerWidget: setTubeLocation() + laser marker | Medium |
| 4 | UI controls (play/pause/speed/progress) | Medium |
| 5 | Wire up signals (timer → controller → viewer) | Low |
| 6 | Keyboard shortcuts | Low |
| **Total** | | **~3-4 hours** |

---

## 12. Future Enhancement (Level 2+)

- Cut trail on tube surface (accumulate cut path)
- Kerf groove visual (material removal)
- Laser beam visualization (line from head to surface)
- Sound effects (optional)
- G-code step-through (sync with G-code text highlight)
- Export animation as video
