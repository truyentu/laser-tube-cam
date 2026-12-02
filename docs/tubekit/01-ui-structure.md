# TubeKit UI Structure — Complete Description (Updated)

**Purpose:** Mô tả chi tiết cấu trúc UI của TubeKit để inspire 100% cho CAM mode của laser_asking.
**Source:** Real screenshots + Manual 77 pages + HTML mockup verification

---

## 1. Overall Layout

```
┌──────────────────────────────────────────────────────────────────────────────┐
│ [Title Bar — Dark navy] EmpowerTubeKit                            [─ □ ×]   │
├──────────────────────────────────────────────────────────────────────────────┤
│ [Ribbon Toolbar — Light grey/blue gradient, ~108px height]                    │
│                                                                              │
│ ┌View──────┐┌Part Correction────────┐┌Graphic Process──────────────────────┐ │
│ │ LG icons ││ LG icons              ││ 3 rows small text buttons           │ │
│ │ +labels  ││ +labels               ││ row1: Start/Lead/Reverse/Flycut/... │ │
│ │          ││                       ││ row2: Comp/Inner-Outer/Micro/Move   │ │
│ │          ││                       ││ row3: InnerCont/Overcut/Cutoff/Bridg│ │
│ └──────────┘└───────────────────────┘└─────────────────────────────────────┘ │
│ ┌Special────────┐┌Nest──┐┌Sort─────────────┐┌File──────────┐┌Help──────┐   │
│ │ LG icons      ││ LG   ││ SM Sort▼ Simulate ││ LG Export    ││ Support  │   │
│ │               ││ 36px ││ ◄◄ ◄ ► ►►         ││ LG Generate  ││ About    │   │
│ │               ││ icon ││ Speed [──●────]   ││ SM Report▼   ││          │   │
│ └───────────────┘└──────┘└───────────────────┘└──────────────┘└──────────┘   │
├──────────┬───────────────────────────────────────────────────────┬───────────┤
│          │                                                       │           │
│  LEFT    │              3D VIEWPORT                               │  RIGHT    │
│  PANEL   │              (Black background, OpenGL)                │  LAYER    │
│  ~260px  │                                                       │  PANEL    │
│  LIGHT   │              - Tube 3D render (blue/purple)            │  ~32px    │
│  THEME   │              - Cut paths (GREEN, width 2.5)            │  LIGHT    │
│  (white/ │              - Lead-in (CYAN)                          │  THEME    │
│   grey)  │              - Feature numbers (WHITE)                 │           │
│          │              - End cuts (YELLOW dashed)                │  [colors] │
│          │              - Start points (WHITE dots)               │           │
│          │              - XYZ gizmo (bottom-left)                 │           │
│          │                                                       │           │
├──────────┴───────────────────────────────────────────────────────┴───────────┤
│ [Bottom Panel — Light grey, ~150px]                                           │
│ Tabs: [Nesting Results] [Log] [G-code Preview]                                │
│ Table: ☐ | Name | Count | Part# | Total len | Remnant | Utilization | Lock   │
├──────────────────────────────────────────────────────────────────────────────┤
│ [Status Bar — Light grey, 26px]                                               │
│ Select: [▼] | Sort: [▼] | □ Hide nested parts          Parts: 3 | Qty: 10   │
└──────────────────────────────────────────────────────────────────────────────┘
```

**Theme:** Light (toolbar, panels, bottom) + Dark (viewport only)

**Proportions:**
- Left panel: ~260px fixed width
- Right layer panel: ~32px (color swatches only)
- 3D viewport: fills remaining space (dark/black)
- Bottom panel: ~150px height
- Ribbon toolbar: ~108px height (large icons + 2-3 rows buttons)
- Status bar: ~26px

---

## 2. Ribbon Toolbar — Detailed

Style: Light grey/blue gradient background. Groups separated by vertical lines. Label below each group.

### Group 1: View — Large icons (32×32) + text below

| Button | Icon size | Function |
|--------|-----------|----------|
| Select | 32×32 | Selection mode + dropdown |
| Display | 32×32 | Toggle display options |
| View | 32×32 | View presets (Front/Left/Right/Top/Iso) |
| Measure | 32×32 | Measure distance |

### Group 2: Part Correction — Large icons (32×32) + text below

| Button | Icon size | Function |
|--------|-----------|----------|
| Section correction ▼ | 32×32 | R角微调, 镜像, 旋转截面 |
| Curve tool ▼ | 32×32 | 绘制文字, 包覆线, 曲线分割, 合并 |
| Toolpath anti-collision ▼ | 32×32 | 自动防撞, 手动修改轮廓向量 |
| 2D editing | 32×32 | 2D sketch editor |

### Group 3: Graphic Process — 3 rows of small text buttons

**Row 1:**
| Button | Function |
|--------|----------|
| ⊙ Start Pt ▼ | Start point set/batch |
| ↗ Lead ▼ | Lead-in/out, 板外, check |
| ⇄ Reverse ▼ | Reverse CW/CCW |
| ⚡ Flycut ▼ | 圆弧/方孔飞切 |
| ⊕ Merge part ▼ | Auto/manual merge |

**Row 2:**
| Button | Function |
|--------|----------|
| ◎ Compensate | Kerf compensation |
| ⊖ Outer/Inner ▼ | 外轮廓/内轮廓 |
| ┄ Microjoint ▼ | 微连 (batch + single) |
| ↔ Move | 微移 X/Y |

**Row 3:**
| Button | Function |
|--------|----------|
| ● Inner contour ▼ | 内轮廓切割 |
| ↝ Overcut ▼ | 过切设置 |
| ✂ Cutoff ▼ | 切碎 (网格/拐角/手动) |
| 🌉 Bridge | 桥接 |

### Group 4: Special — Large icons (32×32)

| Button | Function |
|--------|----------|
| Intersect hole ▼ | 相贯孔 (普通/水平/竖直) |
| Weld Comp | 焊缝补偿 |
| Clear ▼ | 清除引线/补偿/微连/切碎 |

### Group 5: Nest — Single large icon (36×36)

| Button | Function |
|--------|----------|
| Nest | 自动排样 + 手动排样 (prominent button) |

### Group 6: Sort — Small text buttons stacked

| Button | Function |
|--------|----------|
| Sort ▼ | 按Y排序, 按面排序, 手动排序 |
| Simulate | 动态模拟 + 静态模拟 |

### Group 7: File — Large Export + Generate + small Report

| Button | Function |
|--------|----------|
| Export (large) | 导出排样结果 / 加工任务包 |
| Generate (large) | Re-generate toolpath after param changes |
| Report ▼ (small) | 简易/详细排样报告, 报价配置 |

---

## Amendments (from review)

### Feature Selection Model

- **Parts List** (left panel) = select which PART to display (multi-part)
- **Individual features** = click directly in 3D viewport (featureClicked signal)
- Ribbon operations (Lead, Comp, Micro-joint) apply to SELECTED features in viewport

### Process Settings (⚙ button in Graphic Process row 3)

Opens dialog with global params:
- Tube profile (read-only, from import)
- Kerf width
- Default speed
- Overcut distance
- Pierce time
- Auto-generate toggle
- Auto lead-in toggle
| Report ▼ (small) | 简易/详细报告, 报价配置 |

---

## 3. Left Panel — Parts List (零件侧边栏)

**Theme:** Light (white/light grey background, dark text)
**Width:** ~260px

### Top toolbar (28×28 buttons):

```
┌──────────────────────────────────────┐
│ [+] [−] [⬡] [📋] [🗑] [🎨]          │  ← 6 tool buttons
└──────────────────────────────────────┘
```
- [+] = Add part (GREEN background when active)
- [−] = Remove
- [⬡] = Standard parts
- [📋] = Copy
- [🗑] = Delete
- [🎨] = Color/layer assign

### State A: No parts (empty) — 7 full-width buttons

```
┌──────────────────────────────────────┐
│ No parts added. Please select:       │
│                                      │
│ ┌──────────────────────────────────┐ │
│ │ 📂  Add from file                │ │  ← white bg, grey border
│ ├──────────────────────────────────┤ │     icon 32×32 left
│ │ 🔲  Add standard part            │ │     text centered
│ ├──────────────────────────────────┤ │     height ~45px each
│ │ 🎨  Add wrapping part            │ │
│ ├──────────────────────────────────┤ │
│ │ ✏️  Draw part                    │ │
│ ├──────────────────────────────────┤ │
│ │ 🏗️  Add railing part            │ │
│ ├──────────────────────────────────┤ │
│ │ ⚡  Quick create part            │ │
│ ├──────────────────────────────────┤ │
│ │ 🔧  Dismantling of stair railings│ │  ← blue highlight when hovered
│ └──────────────────────────────────┘ │
└──────────────────────────────────────┘
```

### State B: Has parts — Thumbnails + info + quantity

```
┌──────────────────────────────────────┐
│ [+][−][⬡][📋][🗑][🎨]               │  ← toolbar
├──────────────────────────────────────┤
│ ┌────┬───────────────────────────┐   │
│ │    │ Part-1                    │   │  ← GREEN left border = active
│ │ ⊚  │ Round ø60 × L500         │   │     dark thumbnail bg
│ │    │ Qty: [3]                  │   │     white item bg
│ └────┴───────────────────────────┘   │
│ ┌────┬───────────────────────────┐   │
│ │    │ Part-2                    │   │
│ │ ▭  │ Rect 40×80 × L300        │   │
│ │    │ Qty: [5]                  │   │
│ └────┴───────────────────────────┘   │
│ ┌────┬───────────────────────────┐   │
│ │    │ Part-3 ✏️                 │   │  ← pen icon = TubeKit-drawn
│ │ ⊚  │ Round ø40 × L200         │   │
│ │    │ Qty: [2]                  │   │
│ └────┴───────────────────────────┘   │
│                                      │
│         (empty space)                │
│                                      │
│ ┌──────────────────────────────────┐ │
│ │ 📂  Add from file                │ │  ← 3 quick-add buttons at bottom
│ ├──────────────────────────────────┤ │     (subset of the 7)
│ │ ✏️  Draw part                    │ │
│ ├──────────────────────────────────┤ │
│ │ ⚡  Quick create                 │ │
│ └──────────────────────────────────┘ │
└──────────────────────────────────────┘
```

**Interactions:**
- Double-click thumbnail → switch active part view
- Click quantity input → edit number
- Green left border = currently displayed in viewport
- ✏️ icon = part created in TubeKit (can re-edit)
- Right-click → context menu (export, duplicate, delete)

---

## 4. Right Panel — Layer Colors (图层工具)

**Theme:** Light grey background
**Width:** ~32px

```
┌───┐
│ × │  ← close button
├───┤
│ ■ │  Dark Blue   (Layer 1)
│ ■ │  Blue        (Layer 2) ← active: dark border + shadow
│ ■ │  Light Blue  (Layer 3)
│ ■ │  Cyan        (Layer 4)
│ ■ │  Green       (Layer 5)
│ ■ │  Yellow      (Layer 6)
│ ■ │  Orange      (Layer 7)
│ ■ │  Red         (Layer 8)
│ ■ │  Pink        (Layer 9)
│ ■ │  Magenta     (Layer 10)
├───┤
│ ⚙ │  ← settings (bottom)
└───┘
```

**Color order** (top to bottom): Dark Blue → Blue → Light Blue → Cyan → Green → Yellow → Orange → Red → Pink → Magenta

**Interactions:**
- Click swatch → select that layer (dark border highlight)
- Double-click → open Layer Process Editor dialog
- Drag shape to swatch → assign shape to that layer
- Right-click → rename, edit params, duplicate

**Each layer maps to:** power, speed, frequency, duty, gas type, gas pressure, pierce params

---

## 5. 3D Viewport

**Background:** Black (#111)
**Takes:** All remaining space between left/right panels

### Display elements:
| Element | Color | Width |
|---------|-------|-------|
| Tube body | Blue/purple semi-transparent | - |
| Cut paths | **GREEN** (#4caf50) | 2.5px |
| Lead-in lines | **CYAN** (#00bcd4) | 1.5px |
| Lead-out lines | **YELLOW** (#ffeb3b) | 1.5px |
| End cut lines | **YELLOW dashed** | 2.0px |
| Start points | **WHITE** dots | 3px radius |
| Feature numbers | **WHITE** text | 12px bold |
| XYZ gizmo | R=X, G=Y, B=Z | bottom-left |
| Tube info | Grey text on dark bg | top-left overlay |

### Mouse controls:
| Action | Control |
|--------|---------|
| Rotate (free 3D) | Middle mouse drag |
| Rotate (Y-axis) | Shift + middle drag |
| Pan | Ctrl + middle drag |
| Zoom | Scroll wheel |
| Select shape | Left click |
| Multi-select | Shift + left click |
| Context menu | Right click |
| Reset view | Right click → "View all" |

---

## 6. Bottom Panel — Nesting Results

**Theme:** Light grey background
**Height:** ~150px (collapsible)

### Tabs:
```
[Nesting Results] [Log] [G-code Preview]
   (active = blue underline + bold)
```

### Nesting Results Table:
| Column | Width | Content |
|--------|-------|---------|
| ☐ | 30px | Checkbox |
| Name | auto | Nesting result name |
| Count | 60px | Planned cut quantity |
| Part number | 80px | Different parts count |
| Total length | 100px | Tube stock used |
| Remnant length | 100px | Leftover material |
| Utilization | 80px | % (green=high, red=low) |
| Lock | 50px | 🔓/🔒 toggle |

---

## 7. Status Bar

**Theme:** Light grey, 26px height

```
[Select: Single ▼] | [Sort: By Y ▼] | □ Hide nested parts     Parts: 3 | Total qty: 10 | Tubes: 3
```

---

## 8. Key Design Principles

1. **Light panels + Dark viewport** — Only the 3D viewport is dark. All UI panels, toolbar, bottom = light theme.
2. **Ribbon grouped** — Buttons grouped by function with label below. Large icons for primary actions, small text for frequent operations.
3. **Layer = Color = Process** — Visual color on viewport directly maps to process parameters.
4. **7 add methods** — TubeKit provides 7 ways to add parts (file, standard, wrapping, draw, railing, quick, dismantling).
5. **Two states** — Left panel adapts: empty shows all 7 buttons, has-parts shows thumbnail list + 3 quick-add buttons at bottom.
6. **Bottom for results** — Nesting results table at bottom (production-oriented), not feature tree.
