# UI Layout Specification — Dual Mode Architecture

## 1. Overview

laser_asking là phần mềm all-in-one cho laser tube cutting, kết hợp:
- **CAM** (offline): Import 3D → Feature recognition → Toolpath → Optimize → Export
- **Controller UI** (online): Jog, Start/Stop, Monitor, G-code streaming

Kiến trúc lấy cảm hứng từ hệ sinh thái FSCUT Friendess (BOCHU):
- TubesT (CAM/Nesting) → layout, workflow, feature tree
- TubePro (Machine Controller) → jog, control panel, realtime status

### System Stack

```
┌─────────────────────────────────────────────────────┐
│  laser_asking (C++ / Qt6 / OCCT)                     │
│                                                      │
│  CAM Mode:     Import → Pipeline → Export G-code     │
│  Machine Mode: Stream G-code → Monitor → Control     │
└──────────────────────┬──────────────────────────────┘
                       │ Serial / Ethernet
                       │ G-code + Realtime commands
                       ▼
┌─────────────────────────────────────────────────────┐
│  grblHAL / LinuxCNC (Realtime Engine)                │
│  Nhận G-code → Interpret → Xuất xung step/dir       │
│  Không có UI — chỉ là firmware/motion controller     │
└─────────────────────────────────────────────────────┘
                       │
                       ▼
┌─────────────────────────────────────────────────────┐
│  Hardware: Stepper/Servo + Laser + Chuck + Gas       │
└─────────────────────────────────────────────────────┘
```

---

## 2. Layout tổng quan — 7 Zones

```
┌─────────────────────────────────────────────────────────────────────────┐
│ ⓪ Alarm Bar (yellow, blinking when active)                              │
├─────────────────────────────────────────────────────────────────────────┤
│ ① Menu Bar                                                              │
├─────────────────────────────────────────────────────────────────────────┤
│ ② Toolbar (icon+label style, context-sensitive: CAM / Machine)          │
├──┬──────────────────────────────────────────────────────┬───────────────┤
│  │                                                      │               │
│③ │              ④ 3D Viewport                           │ ⑤ Right Panel │
│  │                 (OCCT, black bg)                     │               │
│  │                                                      │               │
│  ├──────────────────────────────────────────────────────┤               │
│  │ ⑥ Timeline (CAM) / Status Bar (Machine)             │               │
├──┴──────────────────────────────────────────────────────┴───────────────┤
│ ⑦ Log / Output Panel (collapsible, tabs: Log|Alarm|G-code|Console)      │
└─────────────────────────────────────────────────────────────────────────┘
```

### Zone sizing

| Zone | Width | Height | Resize |
|------|-------|--------|--------|
| ⓪ Alarm Bar | 100% | fixed ~24px | No (hidden when no alarm) |
| ① Menu Bar | 100% | fixed ~26px | No |
| ② Toolbar | 100% | fixed ~56px (icon+label) | No |
| ③ Left Panel | CAM: 160-180px / Machine: 32px | flexible | Splitter (CAM), fixed (Machine) |
| ④ 3D Viewport | flexible (maximum) | flexible | Expands to fill |
| ⑤ Right Panel | 220-260px | flexible | Splitter (user drag) |
| ⑥ Timeline/Status | viewport width | CAM: ~36px / Machine: ~90px | No |
| ⑦ Log Panel | 100% | 80-120px | Collapsible, splitter |

### Qt6 Widget hierarchy

```
QMainWindow
├── QWidget (alarm bar)               → ⓪
├── QMenuBar                          → ①
├── QToolBar                          → ②
├── QSplitter (horizontal)
│   ├── QWidget (left panel)          → ③
│   ├── QSplitter (vertical)
│   │   ├── TubeViewerWidget (OCCT)   → ④
│   │   └── QWidget (timeline/status) → ⑥
│   └── QWidget (right panel)         → ⑤
└── QDockWidget (bottom, closable)    → ⑦
```

---

## 3. Dual Mode — Switching

### Mode Definition

| Mode | Khi nào | ③ Left Panel | ⑤ Right Panel | ② Toolbar | ⑥ Bottom |
|------|---------|-------------|---------------|-----------|----------|
| **CAM** | Default, offline | Feature Tree (180px) | Parameters (tabs: Cutting/Process/Tube) | CAM tools (Open/Save/Generate/Simulate/Export) | Animation timeline |
| **Machine** | Connected to LinuxCNC | Vertical icon toolbar (32px narrow) | TubePro-style control (Laser/Gas/Jog/Actions/Start) | Machine tools (Home/SetZero/TouchOff/MDI/Monitor/Config) | Horizontal status bar (Position/Speed/Laser/Schedule) |

### Switching Logic

```
App start → CAM Mode (default)

User clicks [Connect] (via Machine menu hoặc mode badge):
  → TCP connect to LinuxCNC via linuxcncrsh
  → Nếu OK: switch sang Machine Mode
  → Nếu fail: stay CAM Mode, show error in Log

User clicks [Disconnect] hoặc mode badge hoặc connection lost:
  → Switch về CAM Mode
  → Giữ nguyên project data
```

### UI behavior khi switch:

- ⓪ Alarm bar: chỉ hiện khi Machine Mode + có alarm active
- ④ Viewport: KHÔNG thay đổi — vẫn hiển thị tube + toolpath
- ③ Left Panel: CAM = Feature Tree (180px) / Machine = Vertical icon toolbar (32px)
- ⑤ Right Panel: CAM = Parameters tabs / Machine = TubePro-style control panel
- ② Toolbar: icon+label buttons thay đổi theo mode
- ⑥ Bottom: CAM = animation timeline / Machine = horizontal status bar (Position|Speed|Laser|Schedule)

User có thể force CAM mode ngay cả khi connected (click mode badge → toggle).

---

## 4. Color Scheme

### Viewport Colors (dark background)

| Element | Color | Qt/OCCT constant |
|---------|-------|-------------------|
| Background | Black (#000) | Quantity_NOC_BLACK |
| Tube body | Gray 40% transparent | Quantity_NOC_GRAY50 |
| Feature boundary | Pink | Quantity_NOC_PINK |
| Cut path | Red | Quantity_NOC_RED |
| Lead-in | Green | Quantity_NOC_GREEN |
| Lead-out | Orange | Quantity_NOC_ORANGE |
| Travel/Rapid | Gray dashed | Quantity_NOC_GRAY70 |
| Cone (cutting) | Red | Quantity_NOC_RED |
| Cone (air move) | Green | Quantity_NOC_GREEN |
| Start point | Cyan dot | Quantity_NOC_CYAN1 |
| Sequence number | White | Quantity_NOC_WHITE |
| Direction arrow | Yellow | Quantity_NOC_YELLOW |
| Selected feature | Bright white highlight | Quantity_NOC_WHITE |

### Panel Colors (light theme, follow OS)

- Use Qt6 system palette (native look on Windows/Linux)
- Accent color: #2196F3 (blue) for active/selected states
- Warning: #FFC107 (amber)
- Error: #F44336 (red)
- Success: #4CAF50 (green)

---

## 5. Files Structure

Chi tiết từng zone:
- [spec-ui-layout-cam-mode.md](spec-ui-layout-cam-mode.md) — ③⑤ trong CAM Mode
- [spec-ui-layout-machine-mode.md](spec-ui-layout-machine-mode.md) — ③⑤ trong Machine Mode
- [spec-ui-layout-viewport.md](spec-ui-layout-viewport.md) — ④ 3D Viewport chi tiết
- [spec-ui-layout-shared.md](spec-ui-layout-shared.md) — ①②⑥⑦ Shared components

---

## 6. Inspiration Sources

| Component | Inspired by | Lý do |
|-----------|------------|-------|
| Overall workflow | TubesT | CAM flow: Import → Technique → Nest → Sort → Export |
| Feature Tree | TubesT Part List | Hierarchical, checkbox, reorder |
| Quick Access toolbar | TubePro toolbar icons | 1-click apply technique |
| Right params panel | TubesT Layer Tools | Per-feature/layer params |
| Jog pad | TubePro Jog Control | Arrow buttons + Step + Low/High |
| Start/Stop | TubePro Process Panel | 4 buttons: Start/Pause/Resume/Stop |
| Realtime status | TubePro bottom bar | Position, speed, laser, progress |
| Display options | TubePro Display menu | Toggle: sequence, direction, start, travel |
| Animation/Simulate | TubesT Simulate | Playback speed, progress slider |
| Log/Alarm | TubePro Log+Alarm tabs | Timestamped events |

---

## 7. Technology Decisions

| Decision | Choice | Lý do |
|----------|--------|-------|
| Framework | Qt6 (C++) | Đã dùng, cross-platform, OCCT integration |
| 3D Viewer | OCCT + Qt6 widget | Đã implement |
| Serial comm | QSerialPort | Qt native, async |
| G-code parser | Custom (simple) | grbl protocol đơn giản |
| Layout | QSplitter + QDockWidget | Flexible, user-resizable |
| Theming | Qt system palette | Native look |
| Config storage | QSettings / JSON | Persist window layout, params |
