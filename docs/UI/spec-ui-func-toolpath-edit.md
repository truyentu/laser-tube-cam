# UI Function — Toolpath Editing Tools

Mô tả chi tiết chức năng edit toolpath: Lead-in/out, Compensation, Start Point, Micro-joint, Cooling Point, Reverse, Seal/Gap/Over.

Tham khảo: TubesT Manual §2.3 (Technique Setting), TubePro Manual §4.1 (Quick Access Toolbar)

---

## 1. Tổng quan Toolpath Edit Tools

Các tools này nằm trên ② Toolbar (Quick Tools group) và accessible qua right-click context menu trong viewport.

```
Toolbar: [Comp] [In/Out] [Lead] [StartPt] [MJ] [Cool] [Rev]
```

### Interaction Pattern chung

Tất cả Quick Tools follow cùng pattern:

```
1. User click tool button trên toolbar → button stays pressed (active state)
2. Cursor đổi thành mode cursor (crosshair + icon nhỏ)
3. User click trên feature/contour trong viewport → apply tool
4. Shift+click → remove/undo tool trên feature đó
5. User click tool button lần nữa HOẶC Esc HOẶC Right-click → exit mode
```

### Apply scope

| Scope | Trigger | Behavior |
|-------|---------|----------|
| Single feature | Click 1 feature khi tool active | Apply cho feature đó |
| Multi-select | Select nhiều features → click tool | Apply cho tất cả selected |
| All features | Không select gì → click tool (hoặc Ctrl+click tool) | Apply cho toàn bộ |

---

## 2. Lead-in / Lead-out (↗)

### Chức năng
Thêm đường dẫn vào (lead-in) từ pierce point đến contour entry, và đường ra (lead-out/overcut) sau khi cắt xong contour.

### Lead-in Types

| Type | Mô tả | Khi nào dùng |
|------|--------|--------------|
| Line | Đường thẳng vuông góc với tangent tại entry point | Default, đơn giản, tin cậy |
| Arc | Cung tròn tiếp tuyến với contour | Chất lượng cao hơn, khó hơn |
| Line+Arc | Đường thẳng + cung nối | TubesT style, smooth entry |
| None | Không có lead-in (pierce trực tiếp trên contour) | Engrave, mark |

### Lead-in Parameters (Right Panel → Cutting tab)

```
┌──────────────────────────┐
│ ── Lead-in ──            │
│                          │
│ Type:   [Line      ▼]   │
│ Side:   [Auto      ▼]   │  ← pierce direction
│ Length: [3.0]      mm   │  ← distance from pierce to entry
│ Angle:  [90]       °    │  ← angle with contour tangent (Line type)
│ Radius: [3.0]      mm  │  ← arc radius (Arc type, disabled for Line)
│                          │
│ ── Lead-out ──           │
│ Type:   [Overcut   ▼]   │  ← Overcut / Line / None
│ Length: [2.0]      mm   │  ← overcut distance along contour
│                          │
└──────────────────────────┘
```

### Side (Pierce Direction) — CutSide enum

| Value | Behavior | Use case |
|-------|----------|----------|
| Auto | System quyết định: holes → pierce inside (waste), end cuts → pierce outside | Default |
| Inner | Pierce bên trong contour (waste = inside, keep outside) | Holes, cutouts |
| Outer | Pierce bên ngoài contour (waste = outside, keep inside) | End cuts, cope cuts |

### Lead-in Position options (từ TubesT)

| Position | Mô tả |
|----------|--------|
| At start point | Lead-in tại start point đã chọn (default) |
| Near-end | Gần đầu ống (Y=0) |
| Far-end | Xa đầu ống |
| Long edge | Trên cạnh dài nhất |
| Vertex | Tại đỉnh/góc (KHÔNG khuyến khích — quality kém) |

### Viewport Display

```
Lead-in:  Green solid line, width 2.0
Lead-out: Orange solid line, width 2.0
Pierce point: Green dot (đầu lead-in)
Entry point: Transition green→red (junction lead-in→cut)
```

### Behavior khi apply

```
Click tool [Lead] → cursor = crosshair+↗
Click feature in viewport:
  → Nếu feature chưa có lead-in: thêm lead-in với params hiện tại
  → Nếu feature đã có lead-in: update params (type/length/side thay đổi)
Shift+click feature:
  → Remove lead-in khỏi feature
```

---

## 3. Kerf Compensation (⇔)

### Chức năng
Offset toolpath sang 1 bên để bù lại material bị laser cắt mất (kerf width). Đảm bảo kích thước part đúng theo design.

### Parameters

```
┌──────────────────────────┐
│ ── Kerf Compensation ──  │
│                          │
│ Width:  [0.15]    mm    │  ← kerf width (tổng), offset = width/2
│ Side:   [Auto     ▼]    │  ← Auto / Left / Right / None
│ Auto direction: [☑]     │  ← auto decide based on feature type
│                          │
└──────────────────────────┘
```

### Side logic (từ TubesT "Expand/Shrink" concept)

| Feature type | Auto behavior | Lý do |
|-------------|---------------|-------|
| Holes/Cutouts | Shrink (offset inward = Left of CW) | Part = tube body, waste = hole inside |
| End Cuts (cut-off) | Expand (offset outward = Right of CW) | Part = piece cut off, waste = remaining tube |
| Engrave/Mark | None (no offset) | Non-through, không cần bù |

### Viewport Display

```
Khi compensation active:
- Original contour: chuyển sang White, thin line (reference)
- Compensated path: layer color (Red), thick line (actual cut)
- Hai đường hiện cùng lúc để user thấy offset
```

### TubePro reference (In/Out button)

TubePro có nút "In/Out" riêng để toggle inner/outer — quyết định cả lead-in direction VÀ compensation side cùng lúc. Trong laser_asking, chúng ta dùng CutSide enum thống nhất cho cả hai.

---

## 4. Start Point (◉)

### Chức năng
Chọn vị trí bắt đầu cắt trên contour. Ảnh hưởng đến chất lượng (pierce mark location) và thermal behavior.

### Modes

| Mode | Mô tả |
|------|--------|
| Auto (default) | Thuật toán multi-criteria: low curvature, away from seam, flat face, long segment, thermal distance |
| Manual | User click vị trí trên contour → set start point tại đó |
| Near-end (Y≈0) | Tất cả start points gần đầu ống — từ TubesT "unify near-end" |
| Far-end (Y=max) | Tất cả start points xa đầu ống |
| Long edge | Start trên cạnh dài nhất của feature |

### Manual Start Point workflow

```
1. Click tool [StartPt] → cursor = crosshair+◉
2. Click trên contour của feature trong viewport
3. Điểm gần nhất trên contour được chọn làm start point
4. Contour tự rotate: start point trở thành điểm đầu
5. Viewport: cyan dot hiện tại vị trí mới
6. Esc → exit mode
```

### Parameters (Right Panel)

```
┌──────────────────────────┐
│ ── Start Point ──        │
│                          │
│ Mode:  [Auto       ▼]   │
│ Thermal aware: [☑]      │  ← consider previous feature end
│ Min corner dist: [2.0]mm│  ← hard constraint: reject near corners
│ Seam avoid:     [☑]     │  ← bonus for distance from seam line
│                          │
└──────────────────────────┘
```

### Seal / Gap / Over (từ TubesT)

Closed contour mặc định là "Seal" — start và end gặp nhau. Có thể chuyển sang:

| Mode | Behavior | Use case |
|------|----------|----------|
| Seal (default) | End point = Start point (closed loop) | Normal cutting |
| Gap | End point dừng trước start point 1 khoảng | Tránh over-burn tại junction |
| Over (overcut) | End point đi qua start point 1 khoảng | Đảm bảo cắt đứt hoàn toàn |

```
┌──────────────────────────┐
│ Closure: [Seal     ▼]   │  ← Seal / Gap / Over
│ Gap/Over: [0.5]    mm   │  ← distance (chỉ khi Gap hoặc Over)
│                          │
└──────────────────────────┘
```

---

## 5. Micro-joint (╫)

### Chức năng
Thêm đoạn nhỏ KHÔNG CẮT trên contour — giữ cho part/waste không rơi khỏi ống. Sau cắt xong, thợ bẻ tay để lấy ra.

Tham khảo: TubesT §2.3.6 (Micro Joint), TubePro "Microjoint" toolbar

### Parameters

```
┌──────────────────────────┐
│ ── Micro-joint ──        │
│                          │
│ Enable:  [☑]             │
│ Width:   [0.3]    mm    │  ← chiều rộng đoạn không cắt
│ Count:   [2]             │  ← số lượng micro-joint trên feature
│ Placement:[Auto    ▼]   │  ← Auto / Manual / Evenly spaced
│                          │
│ ── Placement Rules ──    │
│ Avoid corners: [☑]      │  ← không đặt MJ gần góc
│ Avoid seam:    [☑]      │  ← không đặt MJ gần mối hàn
│ Min from start:[5.0] mm │  ← khoảng cách tối thiểu từ start point
│                          │
└──────────────────────────┘
```

### Auto Placement logic

```
1. Chia contour thành N+1 segments đều (N = count)
2. Tại mỗi division point:
   - Kiểm tra: có gần corner không? gần seam không? gần start không?
   - Nếu vi phạm → shift MJ sang vị trí gần nhất hợp lệ
3. Đặt MJ width centered tại mỗi point
```

### Manual Placement

```
Click tool [MJ] → cursor = crosshair+╫
Click vị trí trên contour → thêm MJ tại đó
Shift+click MJ marker → xóa MJ đó
```

### Viewport Display

```
Micro-joint: Purple gap trong toolpath line
             + Small "╫" icon marker
Contour bị break tại MJ positions (laser off đoạn đó)
```

### G-code behavior

```
... G1 X50.2 A120.5 F2000 (cutting)
M5                          ; laser OFF tại MJ start
G1 X50.5 A121.0 F4000      ; traverse qua MJ (nhanh, no laser)
M3 S800                     ; laser ON sau MJ
G1 X50.8 A121.5 F2000      ; tiếp tục cutting
```

---

## 6. Cooling Point (❄)

### Chức năng
Điểm tạm dừng: laser tắt, gas tiếp tục thổi để làm nguội vật liệu, sau delay thời gian → tiếp tục cắt. Tránh quá nhiệt tại corners hoặc thick material.

Tham khảo: TubesT §2.3.2, TubePro "Cooling point" toolbar + global params

### Parameters

```
┌──────────────────────────┐
│ ── Cooling Point ──      │
│                          │
│ Enable:    [☑]           │
│ Placement: [Corners ▼]  │  ← Corners / Midpoints / Manual / Even spacing
│ Dwell:     [0.5]   s    │  ← thời gian dừng (gas vẫn thổi)
│ Gas:       [Same   ▼]   │  ← Same as cutting / Air / N2
│                          │
│ ── Corner Detection ──   │
│ Angle threshold: [90] ° │  ← góc < threshold → thêm cooling point
│ Min spacing:    [10] mm │  ← khoảng cách tối thiểu giữa 2 CP
│                          │
└──────────────────────────┘
```

### Placement modes

| Mode | Logic |
|------|-------|
| Corners | Tự động đặt CP tại mọi corner có angle < threshold |
| Midpoints | Đặt CP giữa mỗi segment (mỗi edge 1 CP ở giữa) |
| Even spacing | Cứ mỗi N mm đặt 1 CP |
| Manual | User click trên contour để đặt |

### Viewport Display

```
Cooling point: Blue snowflake icon (❄) trên contour
               + Small dwell time label ("0.5s")
```

### G-code behavior

```
... G1 X80.0 A90.0 F2000   (cutting toward corner)
M5                          ; laser OFF
G4 P0.5                     ; dwell 0.5 seconds (gas still blowing)
M3 S800                     ; laser ON
G1 X80.5 A91.2 F2000       ; continue cutting
```

---

## 7. Reverse Direction (⇄)

### Chức năng
Đảo chiều cắt contour (CW ↔ CCW). Ảnh hưởng đến:
- Hướng kerf compensation (left/right swap)
- Lead-in direction
- Chất lượng cắt (climb vs conventional)

Tham khảo: TubePro "Reverse" toolbar

### Behavior

```
Click [Rev] tool:
  → Contour points.reverse()
  → Direction CW → CCW (hoặc ngược lại)
  → Compensation side auto-adjusts
  → Lead-in recalculates
  → Direction arrows trong viewport đổi chiều
```

### Khi nào dùng

| Scenario | Action |
|----------|--------|
| Compensation bị ngược (offset sai bên) | Reverse → offset đổi bên |
| Lead-in vào sai phía | Thay đổi CutSide hoặc Reverse |
| User muốn climb cutting thay vì conventional | Reverse direction |

---

## 8. Grid (Waste Splitting)

### Chức năng
Thêm đường cắt dạng lưới bên trong waste area (lỗ lớn) để phế liệu rơi thành mảnh nhỏ, không kẹt trong ống.

Tham khảo: TubesT §2.3.7 (Grid)

### Parameters

```
┌──────────────────────────┐
│ ── Waste Grid ──         │
│                          │
│ Enable:   [☐]           │
│ Type:     [Face Grid ▼] │  ← Face Grid / Corner Grid / Manual
│ Spacing:  [10]     mm  │  ← khoảng cách giữa các đường grid
│ Offset:   [1.0]    mm  │  ← offset từ contour (tránh cắt vào part)
│ Cut first:[☑]           │  ← grid cắt trước contour chính
│                          │
└──────────────────────────┘
```

### Viewport Display

```
Grid lines: Blue dashed lines bên trong contour
Cắt trước contour chính (sequence: grid → contour)
```

---

## 9. Clear Tools

### Chức năng
Xóa technique đã apply trên feature(s).

Tham khảo: TubesT §2.3.9, TubePro "Clear" toolbar

### Options (dropdown hoặc submenu)

```
Clear → Clear Lead-in        (xóa lead-in/out)
      → Clear Compensation   (xóa kerf offset)
      → Clear Micro-joints   (xóa tất cả MJ)
      → Clear Cooling Points (xóa tất cả CP)
      → Clear Start Point    (reset về Auto)
      → Clear Grid           (xóa waste grid)
      → Clear All            (xóa tất cả technique trên selected)
```

### Scope

- Feature(s) đang selected → clear cho selection
- Không select gì → clear cho toàn bộ (confirm dialog)

---

## 10. Batch Apply

### Workflow

Cho phép apply technique cho nhiều features cùng lúc:

```
1. Select nhiều features (Ctrl+click hoặc rubber band)
2. Chỉnh params ở Right Panel
3. Click [Apply to Selection] button
   → Tất cả selected features nhận cùng params
```

Hoặc:

```
Menu: Tools → Batch Apply Lead-in...
  → Dialog: chọn params + filter features
  → Apply cho tất cả matching features
```

### Filter options trong Batch Apply

```
┌──────────────────────────────────┐
│ Apply Lead-in to:                │
│                                  │
│ ☑ Circular Holes                 │
│ ☑ Oval Holes                     │
│ ☑ Rectangular Slots              │
│ ☑ Freeform Cutouts               │
│ ☐ End Cuts                       │
│ ☐ Engrave/Mark                   │
│                                  │
│ Filter:                          │
│ Size > [0] mm  and < [999] mm   │
│                                  │
│ Lead-in params:                  │
│ Type: [Line] Length: [3.0]       │
│ Side: [Auto]                     │
│                                  │
│ Affected: 7 features             │
│         [Apply] [Cancel]         │
└──────────────────────────────────┘
```
