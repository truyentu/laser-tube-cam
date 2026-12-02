# Research: TubeKit Manual — Complete Feature Reference (77 pages)

**Date:** 2026-06-28
**Source:** docs/raytools/TubeKit.pdf (嘉强 Raytools official manual)
**Product:** TubeKit 管材套料软件 (Tube Nesting Software)
**Publisher:** 嘉强（上海）智能科技股份公司

---

## 1. Workflow Tổng quan

```
添加零件 → 零件编辑 → 设置工艺 → 排样 → 排序 → 导出加工
Add Parts → Edit Parts → Set Process → Nest → Sort → Export
```

### UI Layout
```
┌──────────────────────────────────────────────────────────────┐
│ [Toolbar: 文件/查看/工艺/排样/排序/导出]                      │
├────────┬─────────────────────────────────────────┬───────────┤
│ Parts  │                                         │ Layer     │
│ List   │        3D Viewport                      │ Tool      │
│ (Left) │        (Center)                         │ (Right)   │
│        │                                         │           │
│ [thumbnails] │                                   │ [colors]  │
├────────┴─────────────────────────────────────────┴───────────┤
│ [Nesting Results] | [Log]                                     │
└──────────────────────────────────────────────────────────────┘
```

---

## 2. Thêm Zero Kiện (Add Parts) — 6 Methods

### 2.1 Từ File (从文件添加)
- **STEP format** (SolidWorks, UG, Fusion360) — extrude direction phải theo X/Y/Z
- **eedf format** — TubeKit native part file
- Options khi import:
  - Tự động detect截面类型 (section type)
  - Preview 3D trước khi confirm
  - Chọn extrude direction (Auto/X/Y/Z)
  - 片钢/型钢 checkbox cho profile steel (angle/channel/H-beam)
  - 引入/引出长度 (lead-in/out length) cho profile steel
  - 嵌套孔识别 (nested hole recognition)
  - 识别打标图层 (marking layer recognition)

### 2.2 Standard Parts (添加标准零件)
Quick parametric creation — limited but fast:
- Chọn tube type + hole type + dimensions → instant part

### 2.3 Wrapping Parts (绘制包覆零件)
Wrap 2D flat pattern lên tube surface:
- Hỗ trợ: round, square, rect, ellipse, waist tubes
- Use case: hoa văn, art patterns, text trên ống

### 2.4 Draw Parts (绘制零件) — Smart Draw
Full parametric drawing:

**Main tube (主管):** circle, rect, waist, ellipse, angle, channel, flat, H-beam
**Branch holes (支管):** circle, rect, waist, ellipse holes
- X/Y/Z rotation (thay đổi hướng extrude)
- Array: X direction + Y direction (kết hợp Y-rotate → Z array)
- 打标 option: hole không xuyên thấu (marking only)

**V-Groove (V槽):** 5 types
1. 尖角V槽 (sharp V-groove) — fold bend, angle + male/female tabs
2. 圆角V槽 (round V-groove) — curved bottom
3. 左侧90°V槽 (left 90°) — outer round, inner sharp
4. 右侧90°V槽 (right 90°)
5. 底部释放孔 (bottom release hole) — stress relief at V bottom

**End cuts (切断/圆弧管头):**
- 直切 (straight cut) — with Z-rotation angle
- 圆弧管头 (arc tube end) — pipe-to-pipe cope

**Feature tree:** resource tree shows design steps, right-click copy/delete/hide

### 2.5 Railing Parts (添加栏杆零件)
Auto-generate stair railing components:
- 零件选择: 面管(handrail), 立柱(post), 横杆(crossbar), 竖杆(vertical rod)
- 角度配置: known angle OR stair width/height ratio
- 端面参数: mating tube type at ends
- 管面开孔: array mode (max gap / hole count), one-side/two-side, weld/insert

### 2.6 Quick Create (快速创建零件)
Punching model — batch hole generation:
- Tube params: type, width, height, thickness
- Hole params: type (circle/rect/diamond/waist), array mode, count, spacing
- Array modes: 等距平分, 中间固定两端平分, 两端固定中间平分, 不相等多孔距
- Text/marking on part surface
- Left/right end face: straight, concave arc, convex arc, diamond shapes

### 2.7 Stair Railing Split (楼梯栏杆拆单)
Input stair parameters → auto-generate full railing assembly:
- 外观样式: 横杆数量(1/2), 扶手节数
- 扶手参数: 夹角 or 台阶宽高 ratio
- 位置关系: 见光(clearance) — left/right, between posts, between rods
- 加工清单: 焊接打标 vs 插接组装, 入榫深度(tenon depth)
- 零件清单: auto-count all components

---

## 3. Graphics Process (图形工艺)

### 3.1 Start Point (起点)
- White dot on contour = start position
- Options: 封口(closed), 过切(overcut), 缺口(gap)
- Batch set: 近端(near Y=0) or 远端(far from Y=0)
- Manual: click anywhere on contour to place

### 3.2 Lead-in/out (引刀线/引线)
- **Types:** 直线(line), 直线+圆弧(line+arc)
- **Parameters:** angle, length, arc radius
- **位置(position):**
  - 切断面: angle from Z-axis (clockwise in front view)
  - 管面孔: 远端/近端/长边引入/顶点引入
- **应用范围:** all shapes or selected; filter by crop/hole
- **板外引入/引出:** off-tube lead — for profile steel (angle/channel)
- **检查引线(check leads):** auto-detect crossing, red highlight invalid

### 3.3 Compensation (补偿)
- Value = half of kerf width
- 内缩(inner shrink) for holes, 外扩(outer expand) for crops
- 自动判断(auto): system decides inner/outer per feature type
- **拓展样式(extended style):**
  - 最大切割: boolean union of inner+outer contour (for inserting branch pipes)
  - 最小切割: boolean difference (for tight fit)

### 3.4 Micro-joints (微连)
- Manual: click on contour to place tabs
- Batch: by count (e.g. 5 tabs) or by interval distance
- Parameters: size(width), interval, contour size range filter
- 应用范围: selected shapes, all parts, crop lines, holes
- Clear: 清除微连 removes all tabs from selection

### 3.5 Chop (切碎)
- **网格切碎(grid chop):** flat face holes → grid cut waste into small pieces
- **拐角切碎(corner chop):** corner holes → cut waste at corners
- **手动切碎:** manually draw chop lines
- Purpose: waste falls out easily (especially thick material)

### 3.6 Reverse (反向)
- CW ↔ CCW cutting direction toggle
- Single part reverse (flip 180°)
- Nesting result: 全部反向 (reverse all)

### 3.7 Fly-Cutting (飞行切割/飞切)
**Concept:** Don't stop laser between nearby regular holes → continuous sweep

**圆弧飞切 (circle fly-cut):**
- For regularly-spaced circular holes
- 最大间距: max distance between circles to group
- 排序方向: sort direction
- 分段飞切: subsection (避免 Y-axis long back-and-forth)

**方孔飞切 (rectangle fly-cut):**
- For rectangular holes (NO rounded-corner rects!)
- 允许偏差距离: deviation tolerance for grouping same-line segments

### 3.8 Micro-shift (微移)
Translate selected shape in X/Y direction by precise amount

### 3.9 Bridging (桥接)
Connect hollow text/patterns to prevent inner pieces falling out:
- 桥接宽度 (bridge width)
- 相邻曲线最大距离 (max distance between adjacent curves)
- Use case: hollow text engraving on tubes

### 3.10 Delete / Clear
- Delete: remove single part from nesting result
- Clear dropdown: 清除引入线, 清除补偿, 清除微连, etc.

---

## 4. Special Process (特殊工艺)

### 4.1 Intersection Holes (相贯孔)
Problem: Normal cutting rotates tube → inner/outer wall diameters differ → branch pipe can't insert

Solution: 相贯孔 cuts WITHOUT rotating tube (vertical cut through arc surface)

3 types:
- **普通相贯孔:** perpendicular to hole's face plane (most common, for round tubes)
- **水平相贯孔:** perpendicular to YOZ plane
- **竖直相贯孔:** perpendicular to XOY plane

### 4.2 Inner Contour Cutting (内轮廓切割)
Tube has outer wall + inner wall contours (different for beveled cuts):
- Default: 外壁轮廓线 (outer wall)
- Option: switch to inner wall contour for specific features

### 4.3 Weld Compensation (焊缝补偿)
Problem: Normal laser cuts perpendicular to XOY → can't create bevel edges → parts don't fit when welded

Solution: 焊缝补偿 automatically calculates modified toolpath to create proper bevel angles for welding

- 补偿所有截面: apply to all section faces
- Auto-calculated based on section geometry

### 4.4 Male/Female Splicing (公母拼接)
For rectangular tube L-joints:
- 公件(male) + 母件(female) = perfect L-joint
- 母+母 also works
- 公+公 does NOT work
- Options: 半焊缝半公母 (hybrid) for thick walls + large R corners
- 壁厚过切: prevent cutting into wall at large R corners

---

## 5. Part Correction (零件修正)

### 5.1 Section Correction (截面修正)

**R角微调 (R-corner fine-tune):**
- Adjust rectangular tube corner radius ±3mm
- Compensates for actual tube vs drawing mismatch
- Changes cutting path only, not original drawing dimensions

**镜像 (Mirror):**
- Mirror part along YOZ plane
- Use case: motor direction reversed → parts come out mirrored

**旋转截面 (Rotate section):**
- Change tube orientation for irregular profiles
- Click edge → that edge becomes horizontal top
- 再次旋转: additional angle rotation after

### 5.2 Curve Tools (曲线工具)

| Tool | Function |
|------|----------|
| 绘制文字 | Draw text on tube surface (font, size, layer) |
| 绘制包覆线 | Draw freehand cutting path on tube surface |
| 曲线分割 | Split one curve into multiple segments |
| 合并相连线 | Merge connected segments into one path |
| 打散曲线 | Break profile steel paths into individual segments |
| 分割长孔 | Split long slot into multiple short slots (C-edge cut) |
| 细长条替换为线 | Replace narrow slots with single-line cuts |
| 一键特殊刀路 | Auto 4-knife cut for zero-R rectangular tube |
| 使曲线独立 | Detach generated curves (weld comp) from parent |

### 5.3 Anti-Collision (刀路防撞)

**自动防撞 (Auto):**
- Uses cutting head geometry model (frustum segments)
- 跟随高度: follow height (1mm default)
- 偏摆距离: tilt distance near R corners
- Auto-modifies contour vectors to avoid head collision

**手动修改轮廓向量 (Manual):**
- Drag control nodes to adjust cutting angle
- 还原默认: reset to original vectors
- Must click 确定 to save changes

---

## 6. Nesting (排样)

### 6.1 Shared-Edge (共边)

**全等共边 (Congruent):** Two parts have perfectly matching cut lines → share 1 cut

**孤岛共边 (Island):** Shared cut line has waste islands between parts
- 3 cutting strategies: 孤岛连割(continuous), 孤岛三刀切(3-knife), 单零件切割(single-part)
- Visualize via simulation to compare

### 6.2 Auto Nesting (自动排样)
Parameters:
- 应用范围: selected parts or all
- 管材长度: total tube stock length
- 尾料长度: tail waste length (chuck constraint)
- 零件间距: minimum gap between parts (when not shared-edge)
- 圆管旋转任意角度: allow Y-rotation for circles (better utilization)
- 禁止Z/Y轴旋转: lock specific rotations
- 尾部放入: place long/short parts at tail for zero-waste features

### 6.3 Manual Nesting (手动排样)
- Create blank tube stock
- Drag parts into tube one by one
- Quick操作: move forward/back, remove, rotate CW/CCW, flip Z-180°

### 6.4 Combine Parts (合并零件)
**Problem:** Machine requires minimum part length for unloading/avoiding

**自动合并:**
- 尾部零件合并: merge tail parts to meet min length (e.g. 1200mm for avoid)
- 最小零件长度: merge short parts everywhere (e.g. 300mm for unload)
- 改变切断线图层: change merged cut-line to different layer (different process)
- Undo/redo support

**手动合并:** Click first + last part → all between get merged

---

## 7. Sorting (排序)

### 7.1 Auto Sort

**按Y从小到大:** From tube start to end, spiral pattern (like a spring: Y-forward, CW within same Y)

**按面排序:** Group by face (for rectangular tubes):
- Same face shapes together → minimize rotation
- 分段长度: segment tube into sections, sort within each section
- S-form path optimization for face transitions

### 7.2 Manual Sort
Click shapes in desired order:
- Gray = unsorted
- Green = sorted
- Right-click to finish

---

## 8. Export (导出)

### 8.1 Export Nesting Results
- **导出加工任务包:** All nesting results → single .epf file
  - TubeHMI auto-enters 加工计划 mode
  - Shows "completed/total" per nesting result
  - Auto-switches to next result when count reached
- **Single export:** Right-click one result → export as .epf

### 8.2 Export Part Drawings
- Right-click part → 导出单个零件
  - .epf format: single-part nesting result (for TubeHMI)
  - .eedf format: part drawing (for TubeKit re-import)

---

## 9. Reports (排样报告)

Two styles:
- **简易排样报告:** Part info + material info + nesting list
- **详细排样报告:** + nesting summary + pricing

报价配置 (pricing config): set price per meter, per pierce, per material

---

## 10. Simulation (模拟)

**动态模拟 (Dynamic):**
- Play/speed/progress slider controls
- Simulates cutting head movement on tube
- Select specific shapes to simulate only those
- Collision detection for H-beam/irregular tubes

**静态模拟 (Static):**
- Drag progress slider to see cutting order
- Click to reorder shapes visually

---

## 11. Comparison: TubeKit Workflow vs laser_asking

| Step | TubeKit | laser_asking |
|------|---------|--------------|
| 1. Add Parts | 6 methods (file/standard/wrap/draw/railing/quick) | 1 method (Open STEP) |
| 2. Edit Parts | Section rotate, mirror, curve tools | Basic (feature tree) |
| 3. Set Process | Lead-in, comp, micro-joint, fly-cut, bridge, chop | Lead-in, comp, micro-joint |
| 4. Special Process | 相贯孔, inner contour, weld comp, male/female | None yet |
| 5. Part Correction | R-tune, anti-collision, curve split/merge | None yet |
| 6. Nesting | Auto + manual, shared-edge, combine | None |
| 7. Sort | By Y, by face, manual | By bin + NN + 2-opt |
| 8. Export | .epf (for TubeHMI) | .ngc G-code (for LinuxCNC) |
| 9. Simulate | Dynamic + static + collision | Animation playback |
| 10. Machine Control | ❌ (needs TubeHMI) | ✅ Integrated |

---

## 12. Key Insights cho laser_asking

### Features đáng implement nhất (ROI cao):

1. **Fly-cutting (飞切)** — circle + rectangle fly-cut giảm 30-60% cycle time cho parts nhiều lỗ
2. **相贯孔 (Intersection holes)** — critical cho structural steel assembly
3. **焊缝补偿 (Weld compensation)** — auto-bevel cho welding joints
4. **曲线分割/合并 (Curve split/merge)** — per-segment layer assignment
5. **Self-check leads (检查引线)** — detect crossing lead-in lines

### Architecture patterns đáng học:

1. **Layer system** — different colors = different process params (power/speed/gas)
2. **图层映射 (Layer mapping)** — import time: map DXF layers to process layers
3. **应用范围 (Application scope)** — every operation has: all/selected, crop/hole filter, size range
4. **Undo/Redo** — all operations support撤销/重做
5. **Feature tree** — design steps as tree nodes, right-click manage

### File format insight:
- `.epf` = nesting result + toolpath → load vào TubeHMI cắt luôn (có sẵn path)
- `.eedf` = part geometry only → import lại TubeKit để edit
- Đây giải thích tại sao TubeHMI load .epf hiện cut path ngay — vì .epf **đã chứa toolpath**

### Profile steel (型钢) special handling:
- Import cần checkbox 片钢/型钢
- Auto-generate 板外引入/引出 (off-board lead)
- Multi-face layer mapping (web/wing/R-zone)
- 打散曲线 → split into individual face segments
- Special 4-knife cutting for zero-R rectangular
