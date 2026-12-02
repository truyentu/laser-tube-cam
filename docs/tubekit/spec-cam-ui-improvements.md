# Spec — CAM UI Improvements (TubeKit Parity)

**Ngày:** 2026-09-17
**Cơ sở:** So sánh screenshot thực tế TubeKit vs laser_asking
**Mục đích:** Đặc tả các cải thiện UI để tiệm cận TubeKit, làm tiền đề viết plan

---

## 1. Import Dialog — Preview Panel

### Hiện tại (laser_asking)
- Chọn file STEP → nhảy thẳng vào viewport chính
- Không có bước xem trước geometry

### TubeKit reference
- Hộp thoại Open split 2 panel:
  - **Trái:** File browser (Downloads folder, list STEP files)
  - **Phải:** Preview viewport render STEP shape (ống + cut paths viền hồng)
  - **Bottom options:**
    - Tube extension: Auto / X / Y / Z / Manual (radio)
    -  Profile (checkbox)
    - Lead-in length: [0 mm] / Lead-out length: [0 mm]
    - ☐ Nested hole recognition
    - ☐ Only recognize the outer wall
    - Layer mapping: ☐ Identify marking layer
  - **Preview checkbox** góc phải trên (toggle preview on/off)

### Đề xuất cho laser_asking

```
┌─────────────────────────────────────────────────────────────┐
│ Import Part from STEP                                        │
──────────────────────────────┬──────────────────────────────┤
│                              │   Preview                    │
│  File browser                │                              │
│  ┌──────────────────────┐   │  ┌────────────────────────  │
│  │ 📁 Downloads         │   │  │                        │  │
│  │                      │   │  │   [3D preview of       │  │
│  │ 📄 testong.STEP  ✓   │   │  │    tube + cut paths]   │  │
│  │ 📄 k10.STEP          │   │  │                        │  │
│  │ 📄 Electrical...stp  │   │  │  Circle D51            │  │
│  └──────────────────────┘   │  └────────────────────────┘  │
│                              │                              │
│  ── Options ──               │                              │
│  Tube extension: ●Auto ○X   │                              │
│                  ○Y ○Z ○Man │                              │
│  ☐ Profile                   │                              │
│  Lead-in: [0] mm  Lead-out: [0] mm                         │
│  ☐ Nested hole recognition                                   │
│  ☐ Only recognize the outer wall                             │
│  Layer mapping: ☐ Identify marking layer                     │
│                              [Cancel]  [Open]               │
└──────────────────────────────┴──────────────────────────────┘
```

**Implementation notes:**
- Preview viewport = instance nhỏ của TubeViewerWidget (read-only, no interaction)
- Khi user chọn file khác → reload preview
- Preview checkbox = toggle visibility panel phải
- Options panel = giống TubeKit (Tube extension, Profile, Lead-in/out, Nested hole, Layer mapping)

---

## 2. Viewport — Tube Info Overlay

### TubeKit reference
Text overlay góc trên trái viewport:
```
Circle D51 X Thickness1.5 X Length500 Unit: mm
```

### Đề xuất cho laser_asking

**Vị trí:** Góc trên trái viewport, text trắng trên nền đen (hoặc semi-transparent background)

**Format theo loại profile:**
| Profile | Format |
|---------|--------|
| Round | `Circle D{outer_diameter} X Thickness{wall} X Length{length} Unit: mm` |
| Rectangular | `Rect {width}×{height} X Thickness{wall} X Length{length} Unit: mm` |
| Square | `Square {side} X Thickness{wall} X Length{length} Unit: mm` |

**Ví dụ:**
- Round ø51, wall 1.5, L500 → `Circle D51 X Thickness1.5 X Length500 Unit: mm`
- Rect 60×40, wall 2.0, L1000 → `Rect 60×40 X Thickness2.0 X Length1000 Unit: mm`

**Implementation notes:**
- Render bằng QPainter overlay trên TubeViewerWidget
- Đọc từ `doc.profile` (TubeProfile struct)
- Cập nhật khi switch part hoặc import file mới

---

## 3. Viewport — Toggle "Show Tube Body"

### TubeKit reference
TubeKit **KHÔNG render tube body** — chỉ hiện cut paths (ellipse xanh) trên nền đen.

### laser_asking hiện tại
Render đầy đủ 3D solid tube (xám/xanh dương) + cut paths.

### Đề xuất

**Giữ mặc định HIỂN THỊ tube body** (user thấy biên dạng ống — tốt hơn TubeKit).

Thêm toggle trong View dropdown:
```
View ▼
├── Select
├── Display
│   ├── Render mode
│   ├── Show shape numbers
│   ├── Show start points
│   ├── Show normal vectors
│   ├── Show rapid moves
│   ├── Switch skin
│   ├── Highlight lead-in lines
│   ├── Show coordinates
│   ├── Show cross-section
│   └──  Show tube body    ← MỚI
── View presets
└── Measure
```

**Behavior:**
- ☑ Show tube body (default): Render 3D solid + cut paths (hiện tại)
- ☐ Show tube body: Chỉ render cut paths + feature numbers (giống TubeKit)
- Toggle không ảnh hưởng data, chỉ ẩn/hiện mesh render

---

## 4. Left Panel — Bổ sung thông tin Part

### TubeKit reference
```
Circle D51 Thickness1.5
Part type: 1, Un-nested: 1, Total count: 1
testong
51mm X 50.994mm X 500mm
1 / 1
```

### laser_asking hiện tại
```
Part-1
Round ø51.0 × L500
Qty: [1]
```

### Đề xuất

```
┌──────────────────────────────┐
│ Part-1                       │
│ Round ø51.0 × L500           │
│ Wall: 1.5mm                  │  ← THÊM
│ Features: 12                 │  ← THÊM
│ Qty: [1]                     │
└──────────────────────────────┘
```

**Thông tin thêm:**
- **Wall:** `doc.profile.wallThickness`
- **Features:** `doc.features.features.size()` (số feature đã recognize)

**Format tên part:**
- Hiện tại: `Part-1` (auto-generated)
- Đề xuất: Dùng tên file nếu import từ file (vd: `testong`), hoặc giữ `Part-N` nếu draw/standard

---

## 5. Status Bar — Bổ sung thông tin

### TubeKit reference
```
[Select: Single ▼] | [Sort: By Y ▼] | ☐ Hide nested part     Parts: 3 | Total qty: 10 | Tubes: 3
```

### laser_asking hiện tại
```
File: testong.STEP | Features: 12 | G-code: 1629 lines
```

### Đề xuất
```
[Select: Single ▼] [Sort: By Y ▼]  ☐ Hide nested parts     File: testong.STEP | Features: 12 | G-code: 1629 lines
```

**Thêm:**
- Dropdown Select (xem §7)
- Dropdown Sort (xem §8)
- Checkbox "Hide nested parts"

**Giữ nguyên:**
- File name, Features count, G-code lines (thông tin hữu ích, TubeKit không có nhưng nên giữ)

---

## 6. Viewport — Selection Feedback

### TubeKit reference
Khi click feature trong viewport:
- **Số thứ tự:** Trắng → Tím/hồng
- **Contour:** Nét liền xanh → Nét đứt tím/hồng

### Đề xuất cho laser_asking

**Khi feature được chọn (selected):**
| Element | Normal | Selected |
|---------|--------|----------|
| Số thứ tự | Trắng | Cam/vàng (highlight color) |
| Contour | Nét liền xanh lá | Nét đứt cam/vàng |
| Start point | Trắng dot | Lớn hơn + highlight |

**Implementation notes:**
- TubeViewerWidget cần biết feature nào đang selected
- Signal từ MainWindow/PartsListWidget → viewer update render
- Màu highlight nên khác xanh lá (đang dùng cho cut paths) → đề xuất cam (#FF9800) hoặc vàng

---

## 7. Status Bar — Dropdown "Select"

### TubeKit reference
```
Select ▼
├── Select all
── Deselect all
└── Reverse
```

### Đề xuất cho laser_asking

**Vị trí:** Status bar, góc trái (trước Sort dropdown)

**Behavior:**
- **Select all:** Chọn tất cả features trong part hiện tại
- **Deselect all:** Bỏ chọn tất cả features
- **Reverse:** Đảo ngược selection (selected → unselected, unselected → selected)

**Implementation notes:**
- Ảnh hưởng đến feature selection trong viewport
- Dùng cho batch operations (Lead-in, Compensate, Micro-joint...)
- Signal → MainWindow → update viewer + ribbon buttons state

---

## 8. Status Bar — Dropdown "Sort"

### TubeKit reference
```
Sort ▼
├── Sort parts of the same cross-section by length
── Sort parts of the same cross-section by length (reverse order)
├── Sort parts of the same cross-section by name
├── Sort parts of the same cross-section by name (reverse order)
└── restore
```

### Đề xuất cho laser_asking

**Vị trí:** Status bar, sau Select dropdown

**Behavior:**
- Sắp xếp **parts trong list** (không phải features trong part)
- Group theo cross-section (cùng profile type)
- Sort by: length / name / reverse
- **restore:** Khôi phục thứ tự ban đầu (thứ tự import/add)

**Implementation notes:**
- Ảnh hưởng PartsListWidget display order
- KHÔNG ảnh hưởng cutting order (đó là OrderingStage)
- Cần lưu original order để restore

---

## 9. Parts List Toolbar — Buttons

### TubeKit reference (từ screenshot)
```
[+] [−] [📋] [🗑] [🎨]
```
Tooltip: "Manual nest" (cho nút 📋)

### Đề xuất cho laser_asking

**Toolbar trên PartsListWidget:**
| Button | Icon | Function | Status |
|--------|------|----------|--------|
| Add part |  | Mở menu 7 add methods | ✅ Đã có (Add from file, Draw part, Quick create) |
| Remove | ➖ | Xóa part đang chọn | ❌ Chưa có |
| Copy part | 📋 | Duplicate part entry | ❌ Chưa có (undocumented trong manual) |
| Delete | 🗑 | Xóa part khỏi list | ❌ Chưa có |
| Color/Layer | 🎨 | Assign layer cho part | ❌ Chưa có |

**Copy part behavior (suy luận từ screenshot):**
- Tạo part entry mới với cùng geometry
- Tên: `{original_name}_Copy`
- Qty = 1 (độc lập với original)
- Checkbox: checked (default include in nesting)

**Manual nest button:**
- Mở Manual Nesting mode (drag-drop parts vào tube)
- Xem Phase D (Nesting) — chưa implement

---

## 10. Parts List — Checkbox per Part

### TubeKit reference
Mỗi part entry có checkbox bên trái.

### Đề xuất cho laser_asking

**Checkbox function:**
-  = Include part trong nesting
- ☐ = Exclude part khỏi nesting

**Behavior:**
- Default: ☑ checked (tất cả parts được nesting)
- Uncheck → part bị loại khỏi nesting results
- Related: Select All / Deselect All / Reverse (dropdown Select)

**Implementation notes:**
- Thêm field `bool includeInNesting = true` trong PartData struct
- NestingStage filter: chỉ nest parts có `includeInNesting == true`

---

## 11. Parts List — Part Count / Total Count

### TubeKit reference
Header: `Part type: 4, Un-nested: 4, Total count: 4`

### Đề xuất cho laser_asking

**Display trong PartsListWidget header:**
```
Parts: {N} types | Total: {M} pieces | Un-nested: {K}
```

**Definitions:**
- **N types:** Số part entries khác nhau trong list
- **M pieces:** Tổng Qty = sum của tất cả Qty
- **K un-nested:** Số part chưa được nesting (checkbox unchecked hoặc chưa có nesting result)

---

## 12. Parts List — Red Text Color

### TubeKit reference
Screenshot cho thấy part cuối "testong_Copy" có text màu đỏ.

### Phân tích
Manual KHÔNG document ý nghĩa màu đỏ. Suy đoán:
- **Khả năng 1:** Part có lỗi (geometry invalid, recognition failed)
- **Khả năng 2:** Part chưa được generate toolpath
- **Khả năng 3:** Part bị exclude khỏi nesting (checkbox unchecked)

### Đề xuất cho laser_asking

**Dùng màu đỏ cho:** Part có lỗi hoặc warning
- Recognition failed → đỏ
- Geometry invalid → đỏ
- Toolpath generation error → đỏ

**Không dùng đỏ cho:** Part bình thường (dù unchecked checkbox)

---

## 13. Manual Nesting Mode

### TubeKit reference (03-functions-reference.md §2.6.3)

**Workflow:**
1. User click "Manual nest" button
2. Tạo blank tube stock (chọn section type + length)
3. Drag parts từ list vào tube
4. Quick-action popup cho mỗi part đã đặt:
   - ◄ ► : Di chuyển trái/phải
   - ️ : Xóa khỏi tube
   -  ↺ : Xoay 180° / lật ngược
   - ⟲ : Xoay góc bất kỳ

### Đề xuất cho laser_asking

**Phase D (Nesting) — chưa implement ngay**

**UI concept:**
- Manual nest mode = viewport chuyển sang "nesting view"
- Tube stock hiển thị như thanh ngang (unrolled)
- Parts hiển thị như blocks có thể drag
- Snap to grid (optional)

---

## Summary — Priority

| # | Cải thiện | Độ khó | Priority | Depends on |
|---|----------|--------|----------|------------|
| 1 | Import Dialog Preview | TB | Cao | TubeViewerWidget refactor |
| 2 | Viewport Tube Info Overlay | Dễ | Cao | — |
| 3 | Toggle Show Tube Body | Dễ | TB | — |
| 4 | Left Panel bổ sung info | Dễ | Cao | — |
| 5 | Status Bar bổ sung info | Dễ | TB | Select/Sort dropdown |
| 6 | Selection Feedback | TB | Cao | Feature selection system |
| 7 | Select dropdown | Dễ | TB | Feature selection system |
| 8 | Sort dropdown | Dễ | TB | PartsListWidget |
| 9 | Parts List Toolbar | TB | TB | Copy/Delete logic |
| 10 | Checkbox per Part | Dễ | TB | Nesting system |
| 11 | Part Count display | Dễ | Thấp | — |
| 12 | Red text for errors | Dễ | TB | Error handling |
| 13 | Manual Nesting | Cao | Thấp | Phase D (Nesting) |

**Recommended order:**
1. #2, #4 (dễ, impact cao — thông tin rõ ràng hơn)
2. #6, #7 (selection feedback — cần cho workflow)
3. #1 (preview dialog — UX improvement lớn)
4. #3, #5, #8, #9, #10, #11, #12 (TB, có thể làm song song)
5. #13 (cao, chờ Phase D)

---

## Files cần sửa

| File | Cải thiện |
|------|----------|
| `src/ui/MainWindow.cpp/h` | Import dialog, status bar, selection signals |
| `src/ui/TubeViewerWidget.cpp/h` | Tube info overlay, selection feedback, show/hide tube body |
| `src/ui/PartsListWidget.cpp/h` | Toolbar buttons, checkbox, part count, red text |
| `src/ui/ImportDialog.cpp/h` (new) | Preview panel + options |
| `src/core/part_draw_spec.h` | PartData struct (includeInNesting field) |
| `src/ui/StatusBar.cpp/h` (new hoặc extend) | Select/Sort dropdowns |

---

## Next Steps

Sau khi spec này được review → viết plan chi tiết từng task → implement theo TDD.
