# UI Function — Simulation & Animation

Mô tả chi tiết chức năng Simulate: animation playback, cone marker, timeline control, visual feedback.

Tham khảo: TubesT §2.9.1 (Simulate), TubePro realtime cutting display

---

## 1. Overview

Simulation cho phép user xem trước quá trình cắt trên 3D viewport TRƯỚC khi gửi đến máy. Mục đích:
- Verify cutting sequence đúng (inner trước outer, end cut cuối)
- Verify lead-in direction đúng (pierce vào waste, không vào part)
- Phát hiện collision risk (travel path qua feature đã cắt)
- Estimate total cutting time
- Visual confirmation trước khi commit (export/run)

---

## 2. Trigger & Prerequisites

### Trigger

```
User clicks [Simulate] (▶ button trên toolbar)
HOẶC: Space bar (play/pause toggle)
HOẶC: Timeline play button [▶]
```

### Prerequisites

```
- Pipeline đã Generate thành công (toolpaths exist)
- Nếu chưa Generate: show dialog "Generate toolpaths first?" [Generate] [Cancel]
- Nếu params thay đổi sau generate: show warning "Toolpaths may be outdated. Re-generate?"
```

---

## 3. Timeline Widget (⑥) — Animation Mode

### Layout khi Simulation active

```
┌──────────────────────────────────────────────────────────────────────────────┐
│ [⏮] [▶⏸] [■] [1x ▼] │ ══════════════●═══════════════════ │ 0:32 / 1:24   │
│ prev  play  stop speed │       scrub bar (draggable)       │ current/total  │
│                        │                                    │                │
│ Feature 3/9: OvalHole  │  Cut segment 42/156               │ F:2000 P:80%   │
└──────────────────────────────────────────────────────────────────────────────┘
```

### Controls

| Control | Action | Shortcut |
|---------|--------|----------|
| [⏮] Prev | Jump to start of current feature, hoặc previous feature nếu đã ở start | Ctrl+← |
| [▶/⏸] Play/Pause | Toggle animation playback | Space |
| [■] Stop | Stop + reset to beginning | Escape |
| [⏭] Next | Jump to start of next feature | Ctrl+→ |
| Speed dropdown | 0.1x, 0.25x, 0.5x, 1x, 2x, 4x, 10x, Max | +/- keys |
| Scrub bar | Drag to any position in timeline | Click anywhere on bar |

### Speed modes

| Speed | Use case |
|-------|----------|
| 0.1x - 0.25x | Kiểm tra chi tiết lead-in, pierce |
| 0.5x - 1x | Normal viewing |
| 2x - 4x | Quick overview |
| 10x | Fast scan |
| Max | Không delay, frame-by-frame max speed |

---

## 4. Cone Marker (Laser Head Representation)

### Geometry

```
Shape: Cone (nón)
  - Height: 8mm (screen-space scaled — constant visual size)
  - Base radius: 3mm
  - Tip: points toward tube surface (radial inward)
  - Position: on tube surface at current CLPoint (x, a)
```

### Color logic

| State | Color | Meaning |
|-------|-------|---------|
| Rapid/Travel | Green | Đang di chuyển, laser OFF |
| Pierce | Yellow (pulsing) | Đang xuyên thủng vật liệu |
| Lead-in | Green → Red gradient | Transition vào cutting |
| Cut | Red | Đang cắt, laser ON |
| Lead-out | Red → Orange gradient | Overcut |
| Cooling point | Blue (pulsing) | Dừng, gas thổi |
| Micro-joint | Green (brief) | Laser OFF qua joint |

### Pulsing animation

```
Pierce + Cooling point: cone opacity oscillates
  opacity = 0.5 + 0.5 * sin(time * 8π)  // ~4 Hz pulse
  Duration: dwell time (scaled by playback speed)
```

### Position calculation

```cpp
// CLPoint → 3D position on tube surface
Vec3 pos = cylinderTo3D(clPoint.x, clPoint.a, tubeProfile, seamAngle);

// Orientation: cone tip = -radialDirection (points inward toward tube center)
Vec3 normal = radialDirection(clPoint.a, tubeProfile, seamAngle);
cone.setDirection(-normal);
cone.setPosition(pos + normal * coneHeight);
```

---

## 5. Path Visualization During Playback

### Progressive path drawing

```
Khi animation chạy:
- Đoạn ĐÃ CẮT: hiển thị full color + slightly brighter/glowing
- Đoạn ĐANG CẮT: active segment highlighted (thicker or glow)
- Đoạn CHƯA CẮT: dimmed 50% opacity
- Travel paths: gray dashed (dim)
```

### Trail effect (optional, configurable)

```
Last 5mm of completed path:
  - Bright glow effect (simulating hot material)
  - Fades from white-hot → red → normal color over 2mm
  - Disabled by default (performance), enable in Display Settings
```

### Feature completion indicator

```
Feature vừa cắt xong:
  - Brief green checkmark flash (✓) tại feature center
  - Feature in tree: checkmark icon appears
  - Sequence number in viewport turns green
```

---

## 6. Playback Engine

### Frame timing

```cpp
class AnimationEngine {
    double currentTime_ = 0.0;      // seconds into animation
    double totalTime_;               // total estimated time
    double playbackSpeed_ = 1.0;    // multiplier
    
    int currentPathIdx_ = 0;        // which toolpath
    int currentPointIdx_ = 0;       // which CLPoint in path
    double segmentProgress_ = 0.0;  // 0-1 within segment
    
    void tick(double deltaTime) {
        double advance = deltaTime * playbackSpeed_;
        currentTime_ += advance;
        
        // Advance along path based on feedrate
        // Distance per tick = feedrate * advance / 60.0 (mm/min → mm/s)
        advanceDistance(getCurrentFeedrate() * advance / 60.0);
    }
};
```

### Feedrate-based timing

Animation speed follows actual feedrate:
- Cut at F2000: cone moves 2000mm/min (scaled by playback speed)
- Rapid at F10000: cone moves 5× faster
- Dwell at cooling point: cone pauses for dwell seconds
- Pierce: cone pauses for pierce dwell time

Điều này đảm bảo animation time ≈ actual cutting time (at 1x speed).

### Frame rate target

- Target: 30 fps during animation
- Cone position: interpolated between CLPoints (smooth motion)
- Path drawing: update per-frame (progressive reveal)

---

## 7. Interactive Features During Playback

### Click feature to jump

```
Trong pause state:
- Click feature in viewport → jump to start of that feature
- Click feature in tree → same
- Scrub bar updates accordingly
```

### Hover info

```
Hover cone marker during pause:
  Tooltip: "Feature 3: OvalHole │ Point 42/78 │ X:85.2 A:135.0° │ F:2000 P:80%"
```

### Step mode

```
Khi paused:
- Arrow Right (→): advance 1 CLPoint
- Arrow Left (←): retreat 1 CLPoint
- Shift+Right: advance 1 feature
- Shift+Left: retreat 1 feature
```

---

## 8. Simulation Statistics (Real-time)

### Status bar info (cập nhật liên tục)

```
Feature: 3/9 "OvalHole" │ Point: 42/156 │ Feed: 2000 │ Power: 80% │ Time: 0:32/1:24
```

### End-of-simulation summary

```
Khi animation kết thúc (hoặc user Stop):

┌──────────────────────────────────────────────┐
│ Simulation Complete                           │
│                                              │
│ Features:      9 (8 cut, 1 disabled)        │
│ Total length:  892 mm                        │
│ Cut length:    756 mm                        │
│ Travel length: 136 mm                        │
│ Estimated time: 01:24                        │
│ Pierce count:  8                             │
│ Cooling points: 12                           │
│                                              │
│ Warnings:                                    │
│ ⚠ Feature 6: lead-in may collide with       │
│   previously cut Feature 5                   │
│                                              │
│       [OK]  [Export G-code]  [Re-generate]   │
└──────────────────────────────────────────────┘
```

---

## 9. Camera Behavior During Animation

### Auto-follow mode (optional)

```
Display Settings → Simulation:
  ☐ Auto-follow cutting head
  Follow zoom: [Close-up ▼]  (Close-up / Medium / Overview)
  Smooth pan:  [☑]
```

| Mode | Camera behavior |
|------|----------------|
| OFF (default) | Camera stays fixed, user rotates freely |
| Close-up | Camera follows cone, zoomed in to ~3× feature size |
| Medium | Camera follows cone, shows current feature + neighbors |
| Overview | Camera fixed but auto-rotates tube to keep cone visible |

### Smooth transitions

```
Khi jump giữa features (rapid travel):
- Camera smooth-pan to new position (if auto-follow ON)
- Duration: 0.3s ease-in-out
- Nếu new feature ở mặt đối diện: smooth rotate tube 180°
```

---

## 10. Comparison Mode (Future)

### Side-by-side comparison

```
Cho phép so sánh 2 generate results:
- Left viewport: previous generate
- Right viewport: current generate
- Highlight differences (changed start points, different order)
```

### Before/After overlay

```
Trên cùng viewport:
- Original boundary: pink (reference)
- Compensated toolpath: red (actual cut)
- User nhìn thấy offset rõ ràng
```

---

## 11. Keyboard Shortcuts (Simulation)

| Shortcut | Action |
|----------|--------|
| Space | Play / Pause |
| Escape | Stop (reset) |
| → | Step forward 1 point (paused) |
| ← | Step backward 1 point (paused) |
| Shift+→ | Jump to next feature |
| Shift+← | Jump to previous feature |
| + | Speed up (next level) |
| - | Speed down (previous level) |
| Home | Jump to beginning |
| End | Jump to end |
| F | Toggle auto-follow camera |
| Ctrl+→ | Same as Shift+→ |
| Ctrl+← | Same as Shift+← |

---

## 12. Performance Optimization

| Technique | Mô tả |
|-----------|--------|
| LOD for distant features | Giảm point count cho features xa camera |
| Batch path update | Update completed path mỗi 10 frames, không mỗi frame |
| Cone transform only | Cone mesh pre-built, chỉ update transform matrix |
| Dim shader | Chưa-cắt features dùng simple shader (no specular) |
| Frame skip | Nếu FPS < 20, skip render frames (vẫn advance time) |
| Precompute | Tính trước tất cả 3D positions khi Generate (cache) |
