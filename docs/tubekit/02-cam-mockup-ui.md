# CAM Mode UI Mockup — TubeKit-Inspired

**Purpose:** Mockup cho laser_asking CAM mode, inspire 100% từ TubeKit layout.
**Framework:** Qt6 (C++) — QMainWindow + QToolBar + QDockWidget

---

## 1. Full Layout Mockup

```
┌──────────────────────────────────────────────────────────────────────────────────────┐
│ laser_asking — CAM Mode                                               [─] [□] [×]   │
├──────────────────────────────────────────────────────────────────────────────────────┤
│ ┌─View──┐ ┌─Part Correction──────┐ ┌─Process────────────────────────────────────┐   │
│ │Select │ │Section  │Curve │Anti- │ │Start  │Lead ▼│Reverse│Fly   │Merge │       │   │
│ │Display│ │correct▼ │tool▼ │colli-│ │point▼ │Comp  │Inner/ │cut ▼ │part▼ │       │   │
│ │View   │ │         │      │sion▼ │ │Overcut│Micro │Outer▼ │Bridge│      │       │   │
│ │Measure│ │         │      │      │ │Cutoff▼│joint▼│Move   │Clear▼│      │       │   │
│ └───────┘ └─────────────────────┘ └──────────────────────────────────────────────┘   │
│ ┌Special─────────┐ ┌─Nest─┐ ┌─Sort──────────────────┐ ┌─File──────────┐ ┌Help──┐   │
│ │Intersect│Weld  │ │Nest▼ │ │Sort▼│Simulate│[◄►Speed]│ │Export▼│Report▼│ │About │   │
│ │hole ▼   │comp  │ │      │ │     │   ▶    │[──●────]│ │       │       │ │      │   │
│ └─────────────────┘ └──────┘ └──────────────────────┘ └───────────────┘ └──────┘   │
├─────────┬────────────────────────────────────────────────────────────────┬───────────┤
│         │                                                                │           │
│  PARTS  │                                                                │  LAYERS   │
│  LIST   │                                                                │           │
│  170px  │                    3D VIEWPORT                                  │  30px     │
│         │                                                                │           │
│ ┌─────┐ │         ┌─────────────────────────────────┐                    │  ■ L1     │
│ │thumb│ │         │                                 │                    │  ■ L2     │
│ │Part1│ │         │    Tube 3D + Cut Paths          │                    │  ■ L3     │
│ │ ×3  │ │         │    (green lines on surface)     │                    │  ■ L4     │
│ ├─────┤ │         │                                 │                    │  ■ L5     │
│ │thumb│ │         │    Numbers: 1, 2, 3...          │                    │  ■ L6     │
│ │Part2│ │         │    Lead-in: cyan                │                    │  ■ L7     │
│ │ ×5  │ │         │                                 │                    │  ■ L8     │
│ ├─────┤ │         │         [XYZ gizmo]             │                    │  ■ L9     │
│ │thumb│ │         └─────────────────────────────────┘                    │  ■ L10    │
│ │Part3│ │                                                                │           │
│ │ ×2  │ │                                                                │           │
│ └─────┘ │                                                                │           │
│         │                                                                │           │
│ [+ Add] │                                                                │           │
│         │                                                                │           │
├─────────┴────────────────────────────────────────────────────────────────┴───────────┤
│  NESTING RESULTS                                                                      │
│ ┌──┬──────────┬───────┬────────┬────────────┬─────────────┬───────────┬──────┐       │
│ │☐ │ Name     │ Count │ Parts  │ Total len  │ Remnant len │ Utiliz. % │ Lock │       │
│ ├──┼──────────┼───────┼────────┼────────────┼─────────────┼───────────┼──────┤       │
│ │☑ │ Nest-1   │  3    │   2    │  5800mm    │    200mm    │   96.7%   │  🔓  │       │
│ │☐ │ Nest-2   │  2    │   1    │  4500mm    │   1500mm    │   75.0%   │  🔓  │       │
│ └──┴──────────┴───────┴────────┴────────────┴─────────────┴───────────┴──────┘       │
├──────────────────────────────────────────────────────────────────────────────────────┤
│ [Select ▼] [Sort ▼]  □ Hide nested parts                          [Log] [Warnings]  │
└──────────────────────────────────────────────────────────────────────────────────────┘
```

---

## 2. Left Panel States

### State A: No parts (initial)

```
┌─────────────────────┐
│ No parts added.      │
│ Please select:       │
│                      │
│ ┌──────────────────┐ │
│ │ 📂 Add from file │ │
│ ├──────────────────┤ │
│ │ 🔲 Standard part │ │
│ ├──────────────────┤ │
│ │ 🎨 Wrapping part │ │
│ ├──────────────────┤ │
│ │ ✏️ Draw part     │ │
│ ├──────────────────┤ │
│ │ ⚡ Quick create  │ │
│ └──────────────────┘ │
│                      │
└─────────────────────┘
```

### State B: Has parts

```
┌─────────────────────┐
│ [+][−][📋][🗑️]      │  ← mini toolbar
├─────────────────────┤
│ ┌───┬─────────────┐ │
│ │   │ Part-1  [3] │ │  ← green border = active
│ │img│ Round ø60   │ │
│ │   │ L=500mm     │ │
│ └───┴─────────────┘ │
│ ┌───┬─────────────┐ │
│ │   │ Part-2  [5] │ │
│ │img│ Rect 40×80  │ │
│ │   │ L=300mm     │ │
│ └───┴─────────────┘ │
│ ┌───┬─────────────┐ │
│ │   │ Part-3  [2] │ │  ← 🖊️ = editable
│ │img│ Round ø40 🖊️│ │
│ │   │ L=200mm     │ │
│ └───┴─────────────┘ │
│                      │
│ [+ Add Part ▼]       │
└─────────────────────┘
```

---

## 3. Right Layer Panel

```
┌───┐
│ × │  ← close
├───┤
│ ■ │  Layer 1: Cut (default)
│ ■ │  Layer 2: Cut-thin
│ ■ │  Layer 3: Cut-thick
│ ■ │  Layer 4: Corner
│ ■ │  Layer 5: Fly-cut
│ ■ │  Layer 6: Profile web
│ ■ │  Layer 7: Profile wing
│ ■ │  Layer 8: Marking
│ ■ │  Layer 9: Lineation
│ ■ │  Layer 10: Custom
├───┤
│ ⚙ │  ← layer settings
└───┘
```

**Interaction:**
- Click color → select layer
- Double-click → edit layer params (power/speed/gas)
- Drag shape to layer color → assign
- Right-click → rename, edit process, duplicate

---

## 4. Viewport Overlays

```
┌──────────────────────────────────────────────────────────────┐
│                                                              │
│  [Tube info: Round ø60 × L500, Wall 3.0mm]     ← top-left  │
│                                                              │
│         ┌─── 3 ───┐                                         │
│        /            \                                        │
│    ──2──    [TUBE]   ──4──     ← green paths + numbers       │
│        \            /                                        │
│         └─── 1 ───┘                                         │
│                                                              │
│    ▸ cyan lead-in lines at start points                      │
│    ▸ yellow lead-out lines at end points                     │
│    ▸ white dots = start points                               │
│                                                              │
│  [X]                                              ← XYZ axis │
│  [Y]   gizmo                                                │
│  [Z]                                                         │
└──────────────────────────────────────────────────────────────┘
```

---

## 5. Key Dialogs (laser_asking version)

### Import STEP Dialog

```
┌─────────────────────────────────────────────────────────────┐
│ Import Part from STEP                                        │
├─────────────────────────────────────────────────────────────┤
│                                                              │
│  File: [C:\parts\tube_part.step    ] [Browse...]            │
│                                                              │
│  ── Detection ──                                             │
│  Profile: [Auto-detected: Round ø60.0]                       │
│  Axis:    [Auto ▼]  (Auto / X / Y / Z)                     │
│  Wall:    3.0 mm                                             │
│  Length:  500.0 mm                                           │
│                                                              │
│  ── Options ──                                               │
│  ☐ Profile steel (angle/channel/H-beam)                      │
│    Lead-in: [3.0] mm   Lead-out: [3.0] mm                   │
│  ☐ Nested hole recognition                                   │
│  ☐ Recognize marking features                                │
│                                                              │
│  ── Preview ──                                               │
│  ┌───────────────────────────────────────────┐              │
│  │         [3D preview of tube]              │              │
│  │                                           │              │
│  │   Features detected: 12                   │              │
│  │   Holes: 8, Slots: 2, End cuts: 2        │              │
│  └───────────────────────────────────────────┘              │
│                                                              │
│                              [Cancel]  [Import & Generate]   │
└─────────────────────────────────────────────────────────────┘
```

### Process Settings Dialog (Lead-in)

```
┌─────────────────────────────────────────────────────┐
│ Lead-in / Lead-out Settings                          │
├─────────────────────────────────────────────────────┤
│  ── Lead-in ──                                       │
│  Type:   [Line ▼]  |  [Line+Arc ▼]                 │
│  Angle:  [90] °                                      │
│  Length: [3.0] mm                                    │
│  Arc R:  [3.0] mm  (if Line+Arc)                    │
│                                                      │
│  ── Lead-out ──                                      │
│  Type:   [Line ▼]                                   │
│  Angle:  [90] °                                      │
│  Length: [3.0] mm                                    │
│                                                      │
│  ── Position ──                                      │
│  Crops: Angle from Z: [0] °                         │
│  Holes: [Near end ▼]                                │
│                                                      │
│  ── Scope ──                                         │
│  ○ All features  ● Selected features                │
│  ☑ Crops  ☑ Holes  ☐ Slots                         │
│                                                      │
│                    [Cancel]  [Apply]                  │
└─────────────────────────────────────────────────────┘
```

### Layer Process Editor (double-click layer)

```
┌──────────────────────────────────────────┐
│ Layer 1 — Default Cut                     │
├──────────────────────────────────────────┤
│  Name:  [Default Cut        ]            │
│  Color: [■ Green      ▼]                 │
│                                           │
│  ── Laser Parameters ──                   │
│  Power:     [100] %                       │
│  Speed:     [3000] mm/min                │
│  Frequency: [1000] Hz                    │
│  Duty:      [60] %                       │
│                                           │
│  ── Gas ──                                │
│  Type:     [N2 ▼]                        │
│  Pressure: [12] bar                      │
│                                           │
│  ── Pierce ──                             │
│  Pierce power: [80] %                    │
│  Pierce time:  [100] ms                  │
│  Pierce gas:   [O2 ▼] [6] bar           │
│                                           │
│              [Cancel]  [Save]             │
└──────────────────────────────────────────┘
```

---

## 6. Workflow Sequence (UI transitions)

```
[Start: Empty]
    │
    ▼ Click "Add from file"
[Import Dialog] → [Part appears in Left Panel + 3D Viewport]
    │
    ▼ Auto-generate (or click Generate)
[Cut paths appear on 3D] → [Numbers, lead-in visible]
    │
    ▼ Click Lead/Comp/Micro-joint buttons
[Process dialogs] → [Paths update in viewport]
    │
    ▼ Set quantities in Left Panel
[Part counts ready]
    │
    ▼ Click Nest
[Nesting Dialog] → [Results appear in Bottom Panel]
    │
    ▼ Click Sort
[Sort applied] → [Numbers update on viewport]
    │
    ▼ Click Simulate ▶
[Animation plays: cutting head moves along paths]
    │
    ▼ Click Export
[.ngc files saved] → [Ready for Machine mode]
```

---

## 7. Implementation Notes (Qt6)

### Window Structure
```cpp
// QMainWindow
//   ├── QToolBar (ribbon-style, multiple rows via QToolButton groups)
//   ├── QDockWidget (left) — PartsListWidget
//   ├── QDockWidget (right) — LayerPanelWidget  
//   ├── QDockWidget (bottom) — NestingResultsWidget
//   ├── Central Widget — TubeViewerWidget (3D OpenGL/OCCT)
//   └── QStatusBar
```

### Key Widgets to Create
| Widget | Type | Notes |
|--------|------|-------|
| `PartsListWidget` | QDockWidget + custom | Thumbnail list, quantity spinbox |
| `LayerPanelWidget` | QDockWidget + custom | Color strip, click-to-assign |
| `NestingResultsWidget` | QDockWidget + QTableWidget | Nesting table |
| `RibbonToolbar` | QToolBar + QToolButton groups | Grouped buttons, 2 rows |
| `ImportDialog` | QDialog | Preview + options |
| `LeadInDialog` | QDialog | Process settings |
| `LayerEditorDialog` | QDialog | Per-layer params |
| `NestingDialog` | QDialog | Nesting parameters |

### Ribbon Implementation (Qt6)
```cpp
// Qt doesn't have native Ribbon — use grouped QToolButtons in QToolBar
auto* toolbar = new QToolBar("CAM");
toolbar->setMovable(false);
toolbar->setIconSize(QSize(24, 24));

// Group: View
auto* viewGroup = createToolGroup("View", {selectAction, displayAction, viewAction, measureAction});
toolbar->addWidget(viewGroup);
toolbar->addSeparator();

// Group: Process  
auto* processGroup = createToolGroup("Process", {startPtAction, leadAction, compAction, ...});
toolbar->addWidget(processGroup);
```

---

## 8. Phased Implementation Plan

### Phase A: Layout restructure (CAM mode = TubeKit style)
- Replace current toolbar with ribbon-grouped toolbar
- Replace FeatureTree with PartsListWidget
- Add LayerPanelWidget (right dock)
- Repurpose bottom area as NestingResultsWidget

### Phase B: Core process dialogs
- Import dialog with preview
- Lead-in/out dialog
- Compensation dialog
- Micro-joint dialog (batch)
- Layer editor dialog

### Phase C: Advanced features
- Fly-cut dialog + implementation
- Start point batch settings
- Nesting (auto + manual)
- Sort (by Y, by face, manual)
- Simulation with playback controls

### Phase D: Smart Draw (future)
- 2D sketch mode on tube surface
- Parametric standard parts
- Quick create (punch pattern)
