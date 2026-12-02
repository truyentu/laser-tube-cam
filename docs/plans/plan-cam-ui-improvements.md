# Plan — CAM UI Improvements (TubeKit Parity)

**Spec reference:** [spec-cam-ui-improvements.md](../tubekit/spec-cam-ui-improvements.md)
**Goal:** Cải thiện UI laser_asking tiệm cận TubeKit qua 6 phases
**Estimated:** ~15-20 ngày (solo dev)

---

## Phase 1: Information Display (2-3 ngày)

**Priority:** Cao — dễ, impact lớn, user thấy ngay thông tin rõ ràng hơn

### Task 1.1: Viewport Tube Info Overlay

**Spec:** §2
**Files:**
- Modify: `src/ui/TubeViewerWidget.cpp/h`
- Test: `tests/test_viewport_overlay.cpp` (new)

**Steps:**
1. Viết test: render tube info text ở góc trên trái viewport
2. Implement: QPainter overlay trong `paintEvent()`
3. Format text theo profile type (Round/Rect/Square)
4. Đọc data từ `doc.profile` qua signal/slot
5. Verify: text hiển thị đúng khi import STEP

**Acceptance:**
- Text format: `Circle D51 X Thickness1.5 X Length500 Unit: mm`
- Vị trí: góc trên trái, text trắng, background semi-transparent
- Update khi switch part hoặc import file mới

---

### Task 1.2: Left Panel — Bổ sung thông tin Part

**Spec:** §4
**Files:**
- Modify: `src/ui/PartsListWidget.cpp/h`
- Test: `tests/test_parts_list_info.cpp` (new)

**Steps:**
1. Viết test: part entry hiển thị Wall thickness + Features count
2. Modify PartItemWidget: thêm 2 dòng thông tin
3. Đọc `doc.profile.wallThickness` và `doc.features.features.size()`
4. Verify: thông tin hiển thị đúng sau import

**Acceptance:**
```
Part-1
Round ø51.0 × L500
Wall: 1.5mm
Features: 12
Qty: [1]
```

---

### Task 1.3: Part Count Display

**Spec:** §11
**Files:**
- Modify: `src/ui/PartsListWidget.cpp/h`

**Steps:**
1. Thêm header text trong PartsListWidget: `Parts: {N} types | Total: {M} pieces`
2. Calculate: N = số part entries, M = sum Qty
3. Update khi thêm/xóa part hoặc thay đổi Qty

**Acceptance:**
- Header hiển thị đúng số liệu
- Update real-time khi user thay đổi

---

## Phase 2: Selection System (3-4 ngày)

**Priority:** Cao — cần cho workflow (batch operations)

### Task 2.1: Feature Selection Signal/Slot

**Spec:** §6 (prerequisite)
**Files:**
- Modify: `src/ui/TubeViewerWidget.cpp/h`
- Modify: `src/ui/MainWindow.cpp/h`

**Steps:**
1. TubeViewerWidget: emit `featureSelected(int featureId)` khi click
2. MainWindow: connect signal → update selection state
3. Store selected feature IDs trong DocumentController
4. Verify: click feature → log output correct ID

**Acceptance:**
- Click feature trong viewport → signal emitted
- Multiple selection với Shift+click
- Selection state lưu trong controller

---

### Task 2.2: Viewport Selection Feedback

**Spec:** §6
**Files:**
- Modify: `src/ui/TubeViewerWidget.cpp/h`
- Test: `tests/test_selection_feedback.cpp` (new)

**Steps:**
1. Viết test: selected feature có màu khác + dashed contour
2. Modify render loop: check if feature is selected
3. Selected: số thứ tự màu cam (#FF9800), contour nét đứt
4. Normal: số trắng, contour nét liền xanh lá
5. Verify: click feature → visual feedback đúng

**Acceptance:**
| State | Number color | Contour style |
|-------|-------------|---------------|
| Normal | White | Solid green |
| Selected | Orange | Dashed orange |

---

### Task 2.3: Select Dropdown (Status Bar)

**Spec:** §7
**Files:**
- Modify: `src/ui/MainWindow.cpp/h`
- Modify: `src/ui/StatusBar.cpp/h` (new hoặc extend)

**Steps:**
1. Tạo StatusBar widget với dropdowns
2. Select dropdown: Select all / Deselect all / Reverse
3. Connect → DocumentController::selectAllFeatures() etc.
4. Verify: dropdown actions update selection correctly

**Acceptance:**
- Select all: tất cả features trong part hiện tại được chọn
- Deselect all: bỏ chọn tất cả
- Reverse: đảo ngược selection

---

## Phase 3: Import Dialog Enhancement (3-4 ngày)

**Priority:** Cao — UX improvement lớn

### Task 3.1: Import Dialog với Preview Panel

**Spec:** §1
**Files:**
- Create: `src/ui/ImportDialog.cpp/h`
- Modify: `src/ui/MainWindow.cpp/h`

**Steps:**
1. Viết test: dialog hiển thị với 2 panels (file browser + preview)
2. Create ImportDialog: QSplitter với file browser trái, preview phải
3. Preview = TubeViewerWidget instance (read-only mode)
4. Load STEP file → render preview khi user chọn file
5. Bottom options: Tube extension, Profile, Lead-in/out, Nested hole, Layer mapping
6. Preview checkbox toggle
7. Verify: chọn file → preview update → Open → import thành công

**Acceptance:**
- Dialog split 2 panel như mockup trong spec
- Preview render STEP shape trước khi confirm
- Options panel đầy đủ như TubeKit
- Open button → import vào pipeline

---

## Phase 4: Viewport Controls (2-3 ngày)

### Task 4.1: Toggle Show Tube Body

**Spec:** §3
**Files:**
- Modify: `src/ui/TubeViewerWidget.cpp/h`
- Modify: `src/ui/MainWindow.cpp/h` (View menu)

**Steps:**
1. Thêm bool `showTubeBody = true` trong TubeViewerWidget
2. Render condition: if (showTubeBody) render mesh else skip
3. View menu: thêm checkbox "Show tube body"
4. Verify: toggle → tube body ẩn/hiện, cut paths vẫn hiện

**Acceptance:**
- Default: ☑ Show tube body (hiện 3D solid)
- Uncheck: chỉ hiện cut paths + numbers (giống TubeKit)
- Toggle không ảnh hưởng data

---

### Task 4.2: Status Bar Bổ sung thông tin

**Spec:** §5
**Files:**
- Modify: `src/ui/StatusBar.cpp/h`

**Steps:**
1. Thêm hiển thị: File name, Features count, G-code lines
2. Format: `File: testong.STEP | Features: 12 | G-code: 1629 lines`
3. Update khi import file hoặc generate G-code
4. Verify: thông tin hiển thị đúng sau mỗi action

**Acceptance:**
- Status bar hiển thị đầy đủ 3 thông tin
- Update real-time

---

## Phase 5: Parts List Management (3-4 ngày)

### Task 5.1: Sort Dropdown

**Spec:** §8
**Files:**
- Modify: `src/ui/PartsListWidget.cpp/h`
- Modify: `src/ui/MainWindow.cpp/h`

**Steps:**
1. Sort dropdown trong status bar hoặc parts list header
2. Options: by length / by name / reverse / restore
3. Implement sort logic trong PartsListWidget
4. Lưu original order để restore
5. Verify: sort → parts list reorder đúng

**Acceptance:**
- Sort by length: parts cùng profile type sắp xếp theo độ dài
- Sort by name: alphabetical
- Reverse: đảo ngược thứ tự
- Restore: về thứ tự ban đầu

---

### Task 5.2: Parts List Toolbar Buttons

**Spec:** §9
**Files:**
- Modify: `src/ui/PartsListWidget.cpp/h`

**Steps:**
1. Thêm toolbar: [+] [−] [📋] [🗑] []
2. Copy button: duplicate part entry, tên `_Copy`, Qty=1
3. Delete button: xóa part khỏi list
4. Manual nest button: mở manual nesting mode (placeholder, chờ Phase D)
5. Verify: copy → part mới xuất hiện, delete → part biến mất

**Acceptance:**
- Copy: tạo part entry mới với cùng geometry
- Delete: xóa part đang chọn
- Manual nest: hiển thị "Coming soon" hoặc mở mode (nếu Phase D xong)

---

### Task 5.3: Checkbox per Part

**Spec:** §10
**Files:**
- Modify: `src/ui/PartsListWidget.cpp/h`
- Modify: `src/core/tube_document.h` (PartData struct)

**Steps:**
1. Thêm field `bool includeInNesting = true` trong PartData
2. PartsListWidget: thêm checkbox mỗi part entry
3. NestingStage: filter chỉ nest parts có `includeInNesting == true`
4. Verify: uncheck → part bị loại khỏi nesting

**Acceptance:**
- Default: ☑ checked
- Uncheck: part không xuất hiện trong nesting results
- Select All / Deselect All / Reverse ảnh hưởng checkboxes

---

### Task 5.4: Red Text for Errors

**Spec:** §12
**Files:**
- Modify: `src/ui/PartsListWidget.cpp/h`

**Steps:**
1. Thêm enum PartStatus: Normal, Warning, Error
2. PartsListWidget: render text màu đỏ nếu status = Error
3. Set error status khi: recognition failed, geometry invalid, toolpath error
4. Verify: part có lỗi → text màu đỏ

**Acceptance:**
- Part bình thường: text đen
- Part có lỗi: text đỏ
- Tooltip hiển thị lỗi cụ thể

---

## Phase 6: Manual Nesting (4-5 ngày)

**Priority:** Thấp — chờ Phase D (Nesting system)

### Task 6.1: Manual Nesting Mode

**Spec:** §13
**Files:**
- Create: `src/ui/ManualNestingWidget.cpp/h`
- Modify: `src/ui/MainWindow.cpp/h`

**Steps:**
1. ManualNestingWidget: viewport chuyển sang "nesting view"
2. Tube stock hiển thị như thanh ngang (unrolled)
3. Drag parts từ list vào tube
4. Quick-action popup: move, rotate, delete
5. Snap to grid (optional)
6. Verify: drag part → vị trí lưu, nesting result update

**Acceptance:**
- Manual nest mode active khi click button
- Drag-drop parts vào tube stock
- Quick actions hoạt động
- Nesting result hiển thị vị trí parts

**Dependency:** Phase D (Nesting system) phải xong trước

---

## Implementation Order

```
Week 1: Phase 1 (Information Display)
  - Task 1.1: Tube Info Overlay (0.5 ngày)
  - Task 1.2: Left Panel info (0.5 ngày)
  - Task 1.3: Part Count (0.5 ngày)
  - Buffer: 0.5 ngày

Week 2: Phase 2 (Selection System)
  - Task 2.1: Selection Signal/Slot (1 ngày)
  - Task 2.2: Selection Feedback (1 ngày)
  - Task 2.3: Select Dropdown (1 ngày)

Week 3: Phase 3 + 4
  - Task 3.1: Import Dialog Preview (2 ngày)
  - Task 4.1: Toggle Show Tube Body (0.5 ngày)
  - Task 4.2: Status Bar info (0.5 ngày)

Week 4: Phase 5
  - Task 5.1: Sort Dropdown (0.5 ngày)
  - Task 5.2: Toolbar Buttons (1 ngày)
  - Task 5.3: Checkbox per Part (1 ngày)
  - Task 5.4: Red Text (0.5 ngày)

Week 5: Phase 6 (nếu Phase D xong)
  - Task 6.1: Manual Nesting (3-4 ngày)
```

---

## Testing Strategy

**Mỗi task:**
1. Viết test trước (TDD)
2. Implement minimal để pass test
3. Manual verify trong UI
4. Commit

**Test files mới:**
- `tests/test_viewport_overlay.cpp`
- `tests/test_parts_list_info.cpp`
- `tests/test_selection_feedback.cpp`
- `tests/test_import_dialog.cpp`

**Regression:**
- Chay full test suite sau mỗi task: `ctest`
- Verify pipeline end-to-end vẫn hoạt động

---

## Risk & Mitigation

| Risk | Impact | Mitigation |
|------|--------|------------|
| TubeViewerWidget refactor phức tạp | Cao | Làm Task 1.1 trước, đánh giá độ khó |
| Import Dialog preview cần OCCT render | TB | Dùng TubeViewerWidget existing, read-only mode |
| Selection system ảnh hưởng performance | TB | Test với part có 100+ features |
| Manual nesting cần Phase D | Cao | Để cuối cùng, không block phases khác |

---

## Success Criteria

- [ ] Tất cả 13 cải thiện trong spec được implement
- [ ] Test suite pass 100%
- [ ] UI giống TubeKit ~80% (theo screenshot comparison)
- [ ] Không break existing functionality (pipeline, import, export)
- [ ] User workflow: Import → Preview → Generate → Select → Process → Nest → Export

---

## Next Steps

1. Review plan này
2. Start Phase 1, Task 1.1 (Tube Info Overlay)
3. TDD: viết test → implement → verify → commit
