# Master Milestones — Khảo sát Toàn bộ Chức năng `EmpowerTubekit` (`M1 → M5`)

> **Nguồn điều khiển duy nhất (Single Source of Truth):** Mọi lượt chạy khảo sát của Codex/Agent phải lấy nhiệm vụ từ `python tools/survey_gate.py next` (đọc/ghi [SURVEY-STATE.json](SURVEY-STATE.json)) và tuân thủ [CODEX-CONTINUOUS-RUNBOOK.md](CODEX-CONTINUOUS-RUNBOOK.md).

## 1. Phần ĐÃ XONG & KHÓA CỨNG (`LOCKED_DONE` — Tuyệt đối không khảo sát lại)

| Nhóm đã hoàn tất | Bằng chứng hiện có | Quy định |
| --- | --- | --- |
| **UI & Workflow cơ bản (`B01–B07`, `SL`, `RP`, `VW`, `MM`)** | 15 gói baseline đã duyệt trong [APPROVALS.md](../APPROVALS.md) | **CẤM LÀM LẠI** Circle phẳng Z0, STEP ống tròn cơ bản, Nest 1 phôi cơ bản, Manual Sort cơ bản, EPF export cơ bản |
| **Part Correction (`2.5`, tr. 51–61)** | `13/13` cards tại [FUNCTION-MATRIX.md](../part-correction/behavior-survey/FUNCTION-MATRIX.md) | **CẤM LÀM LẠI** `PC-01..PC-13` (2 câu nghẽn `PC-06 Ctrl` & `PC-12 Deviation` đã đóng băng) |
| **Graphic Process Core (`2.3`, tr. 34–48)** | `13/13` cards (`401/444` câu) tại [FUNCTION-MATRIX.md](../graphic-process/behavior-survey/FUNCTION-MATRIX.md) | **CẤM LÀM LẠI** `GP-01..GP-13` (24 câu đo sub-mm / `Flycut Surface` ở `R169` đã đóng băng sang thiết kế thuật toán) |
| **Nhãn ẩn DevExpress trong cây AX** | Đã kiểm chứng trực quan tại [LIVE-RIBBON-AUDIT-20261124.md](LIVE-RIBBON-AUDIT-20261124.md) | **CẤM CLICK DÒ TÌM** `坡口识别`, `一键打样`, `Auto process`, `Cooling point`, `Knife path optimization`, `Manual continuous cut`, `NC`... |

---

## 2. Lộ trình 5 Milestones (`20 Function Packages` — Xếp theo High-Value ROI)

### Milestone 1 (`M1`) — Special Process *(Ưu tiên P0: Rất cao — Lắp ghép & Kết cấu ống, tr. 48–51)*
| ID | Chức năng | Trang Manual | Vị trí UI thực tế | Card kết quả |
| --- | --- | --- | --- | --- |
| `SP-01` | **Intersect hole** (`Common` / `Vertical` / `Horizontal`) | 48–49 | `Graphic process` → `Intersect hole v` | `cards/SP-01.md` |
| `SP-02` | **Inner contour cutting** & Clear inner contour | 49 | `Graphic process` → `Inner contour v` | `cards/SP-02.md` |
| `SP-03` | **Weldseam compensation** & kiểm tra `Curve independent` | 49–50, 56 | `Graphic process` → `Weldseam compensation v` | `cards/SP-03.md` |
| `SP-04` | **Male and female splicing** (Ngàm ghép góc L) | 50–51 | `Weldseam compensation v` → `Male and female splicing` | `cards/SP-04.md` |

### Milestone 2 (`M2`) — Add Parts, Smart Draw & 2D Authoring *(Ưu tiên P0: Rất cao — Đầu vào CAD/Tham số, tr. 12–25)*
| ID | Chức năng | Trang Manual | Vị trí UI thực tế | Card kết quả |
| --- | --- | --- | --- | --- |
| `AP-01` | **Draw part (P1):** 8 loại ống chính, Feature Tree & nút `Edit` | 14–16 | Cột trái `+` → `Draw part` & nút bút `Edit` | `cards/AP-01.md` |
| `AP-02` | **Draw part (P2):** Lỗ nhánh xoay X/Y/Z, Array, **5 V-Groove** & **Arc end** | 16–18 | Trong cửa sổ `Draw part` | `cards/AP-02.md` |
| `AP-03` | **Standard part:** Tạo `Square/Rect/Ellipse/Stadium` & góc vát đầu `Z != 0` | 13 | Cột trái `+` → `Add standard part` | `cards/AP-03.md` |
| `AP-04` | **Add from file nâng cao:** Manual axis, Profile steel, Mark/Nested & `.eedf` | 12–13, 75 | `Add from file` & `Export select part (.eedf)` | `cards/AP-04.md` |
| `AP-05` | **Add wrapping part:** Trải bản vẽ DXF 2D lên mặt ống | 14 | Cột trái `+` → `Add wrapping part` | `cards/AP-05.md` |
| `AP-06` | **Quick create part** (4 kiểu mảng lỗ) & trình sửa **2D editing** | 23–25 | `Quick create part` & Ribbon `2D editing` | `cards/AP-06.md` |

### Milestone 3 (`M3`) — Advanced Nesting & Sorting *(Ưu tiên P1: Cao — Tối ưu phôi & đường cắt, tr. 62–72, 77)*
| ID | Chức năng | Trang Manual | Vị trí UI thực tế | Card kết quả |
| --- | --- | --- | --- | --- |
| `NS-01` | **Common-line Nesting:** `Congruent` vs `Island` (3 chiến lược cắt đảo) | 62–63 | `Nest` → `Nest` (tham số co-edge) | `cards/NS-01.md` |
| `NS-02` | **Auto Nest nâng cao:** Đa phôi, cờ xoay góc & đặt part cuối phôi (`Tail`) | 63–64 | `Nest` → `Nest` | `cards/NS-02.md` |
| `NS-03` | **Manual Nest:** Đa phôi & đủ **6 nút thanh nổi** (Move/Remove/Rotate/Flip) | 64–65 | `Create material` + click thân part trên phôi | `cards/NS-03.md` |
| `NS-04` | **Auto Merge thực thi dương** & chọn dương `Pseudo-cutting line` | 65–68 | `Merge part v` → `Auto merge` & `Select` | `cards/NS-04.md` |
| `NS-05` | **Sort nâng cao** (9 mục menu `Sort`) & **Simulation** tĩnh/va chạm | 71–72, 77 | Ribbon `Sort` mở rộng | `cards/NS-05.md` |

### Milestone 4 (`M4`) — System Config, Layer/Process Differentiation & Pricing *(Ưu tiên P2: Trung bình)*
| ID | Chức năng | Trang Manual | Vị trí UI thực tế | Card kết quả |
| --- | --- | --- | --- | --- |
| `CF-01` | **Cutting head config** (mô hình đầu cắt), đơn vị & menu `System` `(11,11)` | 60, 77 | `Set v` → `User para config` & góc trái trên | `cards/CF-01.md` |
| `CF-02` | **Gán Layer thật cho contour** & áp **Manage process labels** lên thép hình | 13, 55–56 | Dải `Layer` phải + `process differentiation v` | `cards/CF-02.md` |
| `CF-03` | **Quotation config** (công thức tính giá thật trên Report) & Export dialogs | 76 | `File v` → `Nesting report v` | `cards/CF-03.md` |

### Milestone 5 (`M5`) — Railing & Stair Breakdown *(Ưu tiên P3: Thấp / Chuyên ngành lan can cầu thang, tr. 18–33)*
| ID | Chức năng | Trang Manual | Vị trí UI thực tế | Card kết quả |
| --- | --- | --- | --- | --- |
| `RS-01` | **Add railing part** (Tay vịn, trụ, thanh ngang/đứng, mộng vs hàn) | 18–23 | Cột trái `+` → `Add railing part` | `cards/RS-01.md` |
| `RS-02` | **Dismantling of stair railings** (Tách đơn trọn bộ cầu thang + BOM) | 25–33 | Cột trái `+` → `Dismantling of stair railings` | `cards/RS-02.md` |

---

## 3. Luật Đủ Hiểu & Dừng Cứng (Sufficiency & Hard-Stop Gate)

1. **Đủ 6 mục trong `cards/<ID>.md` là HOÀN TẤT (`DONE_BOUNDED`):** Không dò tìm sai số 0.001mm hay công thức nội bộ ẩn.
2. **Tối đa 2 phép thử phụ (`max_extra_probes = 2`):** Gọi `python tools/survey_gate.py probe --id <ID> --note "..."` trước mỗi phép thử nhánh phụ. Chạm trần 2 lần → ghi nhận vào mục `6. Undo/Redo & Engineering Open Items` rồi chạy `complete` chuyển ngay sang package kế tiếp!
3. **Giữ sạch tuyệt đối `PROJECT_STATUS.md` & `QT_CAPABILITY_STATUS.md`:** `survey_gate.py` sẽ chặn `complete` nếu 2 file này vượt quá 200 dòng.
