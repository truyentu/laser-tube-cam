# TubeKit Functions — Complete Reference (from Manual)

**Source:** TubeKit.pdf (77 pages) — 嘉强 Raytools Official Manual
**Purpose:** Chi tiết từng function để làm tiền đề refactor CAM UI laser_asking

---

## Chapter 1: Quick Start (快速使用)

### 1.1 Workflow tổng quan

```
添加零件 → 零件编辑 → 设置工艺 → 排样 → 排序 → 导出加工
```

### 1.2 UI Layout

- Title bar (top)
- Toolbar (below title)
- Left sidebar: Parts list (零件侧边栏)
- Right sidebar: Layer tool (图层工具)
- Center: 3D viewport
- Bottom: Nesting results + Log

### 1.3 Parts sidebar behavior

- Double-click thumbnail → switch between parts
- Green badge = currently active part
- Pen (✏️) icon = part drawn in TubeKit, click to re-edit

---

## Chapter 2: Interface (使用界面)

### 2.1.1 Select (选择)

**Location:** View toolbar → Select button dropdown

Options:
- 全选 (Select all)
- 反选 (Invert selection)
- Select by face (选择某个面上的图形)

Parts list also has: 全选 / 全不选 / 反选 (only for sidebar parts, not shapes)

### 2.1.2 Display (显示)

**Location:** View toolbar → Display button dropdown

Toggles:
- 渲染模式 (Rendering mode) — shaded 3D, needs GPU
- 显示序号 (Show shape numbers)
- 显示路径起点 (Show start points)
- 显示法向量 (Show normal vectors) — cutting head direction
- 显示空移路径 (Show rapid/air moves)
- 切换皮肤 (Switch skin) — dark/light theme
- 突出显示引刀线 (Highlight lead-in lines) — shows in red
- 显示坐标 (Show coordinates)
- 显示截面 (Show cross-section)

### 2.1.3 View Adjustment (调整视图)

| Action | Control |
|--------|---------|
| Rotate Y-axis | Shift + middle mouse drag |
| Pan | Ctrl + middle mouse drag |
| Switch view preset | View button → Front/Left/Right/Top |
| Free 3D rotate | Middle mouse drag |
| Reset to fit | Right-click → Zoom → View All |

---

## Chapter 3: Add Parts (添加零件) — 7 Methods

### 2.2.1 Add from File (从文件添加)

**Supported formats:**
- STEP (.stp, .step) — from UG, SolidWorks (extrude direction must align X/Y/Z)
- eedf — TubeKit native part format

**Import dialog parameters:**

| # | Parameter | Description |
|---|-----------|-------------|
| ① | 截面类型 (Section type) | Auto-detected: Round/Rect/Channel/Angle/H/Irregular. If wrong → drawing or config error |
| ② | 图像预览 (Preview) | 3D preview of detected geometry |
| ③ | 拉伸方向 (Extrude direction) | Auto/X/Y/Z. Change manually if auto-detect fails |
| ④ | 片钢/型钢 (Profile steel) | Checkbox for angle/channel/H/C/flat steel. Enables special multi-face toolpath |
| - | 引入长度 (Lead-in length) | Auto lead-in for profile steel special toolpath |
| - | 引出长度 (Lead-out length) | Auto lead-out for profile steel |
| ⑤ | 嵌套孔识别 (Nested hole) | For cutting slice-shaped parts from tube waste |
| ⑥ | 识别打标图层 (Layer mapping) | Auto-distinguish marking vs cutting features |

**Key rules:**
- Profile steel (angle/channel/H) MUST check "片钢/型钢" checkbox
- If section type shows wrong → extrude direction is wrong → try changing manually
- If shows "异型管" (irregular) → likely wrong axis

### 2.2.2 Add Standard Part (添加标准零件)

Quick parametric part — limited but fast.
Simple holes/cuts with predefined shapes.

### 2.2.3 Add Wrapping Part (绘制包覆零件)

Wrap 2D flat pattern onto tube surface as cutting path.
- Creates artistic patterns, logos, text on tube
- Supported tubes: round, square, rect, ellipse, waist

### 2.2.4 Draw Part (绘制零件) — Smart Draw

Full parametric drawing interface:

**Main tube (主管) types:** Round, Rect, Waist, Ellipse, Angle, Channel, Flat, H-beam

**Branch holes (支管):**
- Types: Circle, Rect, Waist, Ellipse
- X/Y/Z rotation → changes extrude direction
- Array: X + Y direction (combine with Y-rotate for Z-array)
- 打标 (Marking): hole doesn't penetrate (surface mark only)

**V-Groove (V槽) — 5 types:**

| Type | Use case |
|------|----------|
| 尖角V槽 (Sharp V) | Standard fold bend, any section |
| 圆角V槽 (Round V) | Curved bottom fold |
| 左侧90°V槽 (Left 90°) | Outer=round, Inner=sharp after bend |
| 右侧90°V槽 (Right 90°) | Same, opposite side |
| 底部释放孔 (Bottom relief) | Stress relief at V bottom, prevents interference |

**End cuts (切断/圆弧管头):**
- 切断 (Straight cut): position, rotation, left/right waste side
- 圆弧管头 (Arc tube end): pipe-to-pipe cope/saddle cut

**Feature tree:** Left side shows design steps as tree, right-click to copy/delete/hide features

**Generate:** Click generate button → part auto-imports to parts sidebar with ✏️ icon

### 2.2.5 Add Railing Part (添加栏杆零件)

Auto-generate stair railing components.

**5 modules:**
1. 零件选择 (Part select): Face tube / Column / Crossbar / Vertical rod
2. 零件参数 (Part params): Tube type (round/rect) + dimensions
3. 角度配置 (Angle config): Direct angle OR stair width/height ratio
4. 端面参数 (End face): Mating tube type at ends
5. 管面开孔 (Tube holes): Array mode, spacing, one/two-side, weld/insert

**Array modes for holes:**
- 最大间隙 (Max gap): Set max distance between rods
- 开孔数量 (Hole count): Set exact number of holes

**Assembly types:**
- 焊接打标 (Weld marking): Cut saddle on post, mark weld position on handrail
- 插接组装 (Insert assembly): Cut hole in handrail, insert post into hole
- 入榫深度 (Tenon depth): How deep post inserts into hole

### 2.2.6 Quick Create Part (快速创建零件)

Punch/hole pattern generator — batch create parts with regular hole arrays.

**Tube params:** Type (round/rect), width, height, thickness

**Part params:**
- 基础长度 (Base length): Straight section without angled ends
- 单面长度 (Single face length): Center-to-end on reference face
- 零件总长 (Total length): Including angled cuts
- 根数 (Quantity)
- Left/right end face: 直切/凹圆/凸圆/凹菱形/凸菱形 (straight/concave arc/convex arc/concave diamond/convex diamond)
- 倾斜角度 (Tilt angle): End face angle from vertical
- 端面深度 (End face depth)

**Hole params:**
- Type: Circle / Square / Diamond / Waist
- 分孔模式: Equal spacing / Center-fixed / End-fixed / Unequal multi-spacing
- Count, spacing, head/tail distance
- Depth: Single / Reverse / Through-all
- 相贯角度 (Intersection angle): Hole vs face plane angle
- 管面角度 (Face angle): Hole Y-rotation (0° = on zero-face)
- 孔旋转 (Hole rotation): Rotate around center

**Text marking:** Add marking text on part surface

### 2.2.7 Stair Railing Dismantling (楼梯栏杆拆单)

Input stair parameters → auto-generate entire railing assembly.

**Parameters:**
1. 外观样式: Crossbar count (1/2), handrail sections
2. 扶手参数: Angle (direct) or step width/height ratio
3. 位置关系: Clearances (见光) — left/right, between posts, between rods, end clearance
4. 加工清单: Assembly type (weld/insert), tenon depth, extensions
5. 零件清单: Auto-generated BOM with counts and lengths

**Preview:** Real-time 3D preview, zoom/rotate, dimension display

---

## Chapter 4: Graphic Process (图形工艺)

### 2.3.1 Start Point (起点)

**What:** Start point = where cutting begins on a contour (shown as white dot)

**3 closing modes:**
- 封口 (Closed): End meets start exactly (default)
- 过切 (Overcut): Cuts past start point (ensures full separation)
- 缺口 (Gap): Stops short of start (leaves tiny tab)

**Operations:**
- Click anywhere on contour → set start point manually
- Batch set: Near end (靠近Y=0) or Far end (远离Y=0)
- ESC or right-click to exit placement mode

### 2.3.2 Lead-in/Lead-out (引刀线/引线)

**Purpose:** Move pierce/start point to waste area → protects part edge quality

**4 parameter modules:**
1. 引线参数 (Lead-in params): Type, angle, length, arc radius
2. 引出线参数 (Lead-out params): Same structure
3. 引线位置 (Position): Where on contour
4. 应用范围 (Scope): All/selected, crop/hole filter

**Lead-in types:**
- 直线 (Line): Straight approach at angle
- 直线+圆弧 (Line+Arc): Straight + tangent arc into contour

**Position options:**
- Crops: Angle from Z-axis (clockwise in front view)
- Holes: 远端(far) / 近端(near) / 长边引入(long edge) / 顶点引入(vertex)

**Special:**
- 板外引入 (Off-board lead-in): Start from outside tube surface → no piercing needed (for profile steel)
- 板外引出 (Off-board lead-out): Exit off tube surface
- 检查引线 (Check leads): Auto-detect crossing/invalid leads → highlight red

### 2.3.3 Compensation (补偿)

**Purpose:** Offset toolpath by half kerf width to maintain part accuracy

**Modes:**
- 内缩 (Inner shrink): For holes (hole becomes correct size)
- 外扩 (Outer expand): For outer contours/crops
- 自动 (Auto): System decides — holes=inner, crops=outer

**Rule:** Do compensation BEFORE nesting (after nesting can cause overlap)

### 2.3.4 Extended Compensation (补偿拓展样式)

**Problem:** Angled holes have different inner/outer wall contours → branch pipe won't fit

**Solutions:**
- 最大切割 (Max cut): Boolean UNION of inner+outer → pipe slides in (with small gaps)
- 最小切割 (Min cut): Boolean DIFFERENCE → needs secondary machining, but tight fit

### 2.3.5 Micro-joints (微连)

**Purpose:** Leave small uncut tabs → keeps cut pieces attached to tube (prevents falling)

**Manual:** Click on contour to place individual tabs

**Batch settings (批量微连):**
- By count: e.g. 5 tabs per contour
- By distance: e.g. every 10mm
- Size: tab width (e.g. 1mm)

**Scope filters:**
- Selected shapes / All shapes
- Cut lines / Holes / Pseudo-crops
- Size range: min/max contour length filter

### 2.3.6 Chop/Shred (切碎)

**Purpose:** Cut waste into small pieces so they fall out (especially thick material)

**3 types:**
- 网格切碎 (Grid chop): Grid pattern on flat face holes
- 拐角切碎 (Corner chop): At tube corners
- 手动切碎 (Manual): User draws chop lines

**Behavior:** Blue lines, cut BEFORE the hole contour

### 2.3.7 Reverse (反向)

- Single contour: Toggle CW ↔ CCW direction
- Single part (via popup): Flip 180° front-to-back
- Nesting result: Right-click → 全部反向 (reverse all)

### 2.3.8 Fly-cutting (飞行切割/飞切)

**Concept:** Don't stop/restart laser between nearby regular holes → continuous sweep path

**圆弧飞切 (Circle fly-cut):**
- For regularly-spaced circular holes
- 最大间距: Max distance to group circles (set slightly > actual spacing)
- 排序方向: Cut direction
- 分段飞切: Split into subsections (avoids long Y back-and-forth)

**方孔飞切 (Rectangle fly-cut):**
- For regularly-spaced rectangular holes (NO rounded corners!)
- 允许偏差距离: Tolerance for grouping collinear segments

### 2.3.9 Micro-shift (微移)

Translate selected shapes by exact X/Y offset.

### 2.3.10 Bridge (桥接)

**Purpose:** Connect hollow text inner pieces to prevent falling out

**Params:** Bridge width + max adjacent curve distance
**Note:** For TubeKit-drawn text, must check "打散文字" (break apart text) first

### 2.3.11 Delete

Click part in nesting result → floating popup → delete icon → removes from result

### 2.3.12 Clear (清除)

Dropdown menu to clear specific processes from selected shapes:
- 清除引入线 (Clear lead-in)
- 清除补偿 (Clear compensation)
- 清除微连 (Clear micro-joints)
- 清除切碎 (Clear chop lines)

---

## Chapter 5: Special Process (特殊工艺)

### 2.4.1 Intersection Holes (相贯孔)

**Problem:** Normal tube cutting rotates the chuck → outer/inner hole diameters differ → branch pipe can't insert

**Solution:** Cut WITHOUT rotating tube (vertical cut through curved surface)

**3 types:**
| Type | Direction | Use case |
|------|-----------|----------|
| 普通相贯孔 | ⊥ to hole's face plane | Round tubes (most common) |
| 水平相贯孔 | ⊥ to YOZ plane | Horizontal approach |
| 竖直相贯孔 | ⊥ to XOY plane | Vertical approach |

### 2.4.2 Inner Contour Cutting (内轮廓切割)

**Problem:** Angled cuts have different inner vs outer wall contours

- Default import = outer wall contour (外壁轮廓线)
- This function switches to inner wall contour (内壁轮廓线)
- Clear via dropdown to revert

### 2.4.3 Weld Compensation (焊缝补偿)

**Problem:** Laser cuts perpendicular to XOY plane → can't create bevel edges → parts don't fit when welded at angles

**Solution:** Auto-calculate modified toolpath that creates proper bevel angles

- 补偿所有截面 (Compensate all sections): Apply to all eligible faces
- Auto-calculated from section geometry
- Clear via dropdown

### 2.4.4 Male/Female Splicing (公母拼接)

**Purpose:** Create interlocking L-joints for rectangular tubes

**Types:**
- 公件 (Male) + 母件 (Female) = perfect L-joint
- 母+母 = also works
- 公+公 = does NOT work

**Options:**
- 半焊缝半公母 (Hybrid): For thick walls with large R corners
- 壁厚过切 (Wall overcut): Prevent cutting into wall at large R corners

---

## Chapter 6: Part Correction (零件修正)

### 2.5.1 Section Correction (截面修正)

**R角微调 (R-corner fine-tune):**
- Adjust rectangular tube corner radius ±3mm
- Compensates actual tube vs drawing mismatch
- Changes cutting only, NOT original drawing

**镜像 (Mirror):**
- Mirror part along YOZ plane
- Use case: motor direction reversed → parts mirrored

**旋转截面 (Rotate section):**
- Change tube orientation for irregular profiles
- Click edge → becomes horizontal top
- 再次旋转: Additional angle rotation

### 2.5.2 Curve Tools (曲线工具) — 9 tools

| Tool | Function | Use case |
|------|----------|----------|
| 绘制文字 | Draw text on surface | Marking, labels |
| 绘制包覆线 | Freehand cut path on tube | Custom patterns |
| 曲线分割 | Split curve into segments | Per-segment layer assign |
| 合并相连线 | Merge connected segments | Single continuous cut |
| 打散曲线 | Break profile steel into segments | Per-face editing |
| 分割长孔 | Split long slot into sections | Avoid long Y travel |
| 细长条替换为线 | Narrow slot → single line | Single-pass engraving |
| 一键特殊刀路 | Auto 4-knife cut for zero-R rect | Corner penetration |
| 使曲线独立 | Detach generated curves | Edit weld comp results |

**合并相连线 key concept:** Can merge curves with DIFFERENT layers → one continuous cut that changes process mid-path (e.g. normal → intersection hole → normal)

### 2.5.3 Anti-Collision (刀路防撞)

**自动防撞 (Auto):**
- Uses cutting head geometry model (frustum segments)
- Check head clearance against tube surface at every point
- Auto-modify contour vectors (cutting angles) to avoid collision
- 跟随高度 (Follow height): 1mm default
- 偏摆距离 (Tilt distance): Pre-tilt near R corners

**手动修改轮廓向量 (Manual):**
- Drag control nodes to change cutting angle at specific points
- Visual feedback of head orientation
- 还原默认 (Reset): Restore original vectors
- Must click 确定 to save

---

## Chapter 7: Nesting (排样)

### 2.6.1 Shared-Edge (共边)

**全等共边 (Congruent):** Two parts share identical cut line → one cut for both

**孤岛共边 (Island):** Shared line with waste islands between

3 strategies for island cutting:
- 孤岛连割 (Continuous): Cut all in one pass
- 孤岛三刀切 (3-knife): Three separate passes
- 单零件切割 (Single-part): Cut one part at a time

### 2.6.2 Auto Nesting (自动排样)

**Parameters:**
| Param | Description |
|-------|-------------|
| 应用范围 | All parts or selected |
| 管材长度 | Total tube stock length (e.g. 6000mm) |
| 尾料长度 | Unusable tail (chuck constraint) |
| 零件间距 | Min gap between parts |
| 圆管旋转任意角度 | Allow Y-rotation for circles |
| 禁止Z轴旋转 | Lock Z rotation |
| 禁止Y轴旋转 | Lock Y rotation |
| 尾部放入 | Strategy: place long/short parts at tail |
| 共边类型 | Shared-edge type |

### 2.6.3 Manual Nesting (手动排样)

1. Create blank tube stock (set section type + length)
2. Drag parts into tube one by one
3. Quick-action popup per part: ◄ ► 🗑️ ↻ ↺ ⟲

### 2.6.4 Combine Parts (合并零件)

**Problem:** Machine requires minimum part length for unloading/avoiding

**自动合并 (Auto):**
- 尾部零件合并: Merge tail parts to meet min length (e.g. 1200mm for avoid)
- 最小零件长度: Merge short parts everywhere (e.g. 300mm for unload)
- 改变切断线图层: Change merged cut-line to different layer (different process)
- Priority: tail length first, then minimum length
- Undo/Redo supported

**手动合并 (Manual):** Click first + last part → all between merge

---

## Chapter 8: Sorting (排序)

### 2.7.1 Auto Sort

**按Y从小到大 (By Y ascending):**
- From tube start to end, spiral pattern
- Same Y position → clockwise order
- Result: spring-like path from head to tail

**按面排序 (By face):**
- Group shapes on same face together
- Minimize rotation changes
- 分段长度: Segment tube, sort within each segment
- S-form path for face transitions

### 2.7.2 Manual Sort

- Shapes turn grey (unsorted)
- Click in desired order → turns green
- Right-click to finish
- Good for special cases where auto-sort doesn't work

---

## Chapter 9: Export (导出)

### 2.8.1 Export Nesting Results

**导出加工任务包 (Export task package):**
- ALL results → single .epf file
- TubeHMI opens → auto 加工计划 mode
- Shows completed/total per result
- Auto-advance to next when count reached

**Single export:** Right-click result → export as .epf

### 2.8.2 Export Part Drawings

Right-click part → 导出单个零件:
- .epf format: Single-part nesting result (for TubeHMI cutting)
- .eedf format: Part geometry only (for TubeKit re-import/editing)

---

## Chapter 10: Reports (排样报告)

**简易排样报告 (Simple):** Part info + material info + nesting list
**详细排样报告 (Detailed):** + nesting summary + pricing

**报价配置 (Pricing config):** Set cost per meter, per pierce, per material

---

## Chapter 11: Simulation (模拟)

**动态模拟 (Dynamic):**
- Play button → animate cutting head movement
- Speed slider + progress slider
- Select specific shapes → simulate only those
- Collision detection for H-beam/irregular tubes

**静态模拟 (Static):**
- Drag slider → see cutting order visually
- Click to reorder shapes
- No animation, just step-through

---

## Summary: Function Count by Category

| Category | Functions | laser_asking has? |
|----------|-----------|-------------------|
| Add Parts | 7 methods | 1 (STEP import) |
| Interface | Select, Display, View adjust | Partial |
| Graphic Process | 12 operations | 4 (lead-in, comp, micro-joint, reverse) |
| Special Process | 4 operations | 0 |
| Part Correction | 3 + 9 curve tools + collision | 0 |
| Nesting | Auto + Manual + Combine + Shared-edge | 0 |
| Sorting | 3 methods | 1 (auto ordering) |
| Export | 2 formats | 1 (G-code) |
| Reports | 2 types + pricing | 0 |
| Simulation | Dynamic + Static + Collision | 1 (animation) |
| **Total** | **~45 distinct functions** | **~8** |
