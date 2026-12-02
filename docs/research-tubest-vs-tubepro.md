# Research: TubesT vs TubePro — Chức năng & Use Cases

**Date:** 2026-06-28
**Query:** Sự khác biệt giữa TubesT và TubePro, khi nào dùng cái nào, workflow thực tế
**Sources:** BOCHU/FSCUT official docs, Scribd manuals, BesCutter

---

## 1. Tổng quan Hệ sinh thái FSCUT (BOCHU)

BOCHU (柏楚) sản xuất **hệ thống điều khiển laser** (FSCUT series) + **phần mềm** đi kèm:

| Product | Vai trò | Chạy trên |
|---------|---------|-----------|
| **TubesT** | CAM — Vẽ, Nesting, Toolpath | PC văn phòng (Windows) |
| **TubePro** | Controller — Điều khiển máy cắt | PC công nghiệp gắn trên máy |
| **FSCUT3000** | Hardware — Motion control card | PCI card trong PC máy cắt |

**Quan hệ:** TubesT tạo file `.lxd` → chép sang máy → TubePro mở và cắt.

---

## 2. TubesT — CAM/Nesting Software

### Chức năng chính

| Module | Mô tả |
|--------|--------|
| **Smart Draw** | Vẽ 2D sketch trực tiếp trên ống (như AutoCAD lite). Vẽ lỗ, rãnh, cutout bằng Line/Arc/Circle. Constraint-based (dimensions, geometry). Lưu template .MZB |
| **Quick Import** | Import file 3D (IGS, SAT) hoặc 2D (DXF). Auto-detect tube profile |
| **Standard Parts** | Thư viện sẵn: lỗ tròn, lỗ vuông, saddle cut, cope cut, miter... chọn kích thước → đặt lên ống |
| **Graphic Technique** | Gán process cho từng feature: lead-in, compensation, cooling point, micro-joint, corner slow-down |
| **Cutting Path** | Tạo toolpath từ graphics. Optimize start point, cutting direction |
| **Auto Nest** | Xếp nhiều parts lên 1 ống dài để tiết kiệm vật liệu. Optimize rotation + spacing |
| **Manual Nest** | Drag-drop sắp xếp thủ công |
| **Sort** | Tối ưu thứ tự cắt (tránh biến dạng nhiệt, inner trước outer) |
| **Simulation** | Preview animation toolpath trước khi export |
| **Export** | Xuất file .lxd (cho TubePro) hoặc G-code (cho controller khác) |
| **Report** | BOM, material usage, cutting time estimate |

### Smart Draw chi tiết

- Vẽ trực tiếp trên bề mặt ống (unwrapped 2D view)
- Tools: Line, Arc, Circle, Rectangle, Polygon
- Constraint types: Horizontal, Vertical, Perpendicular, Dimension, Fixed point
- Khi fully constrained → sketch chuyển đen → sẵn sàng
- Hỗ trợ custom tube profiles (không chỉ tròn/vuông)
- Save thành template để dùng lại

### Tube Types hỗ trợ

- Round (tròn)
- Square/Rectangular (vuông/chữ nhật)
- Angle steel (thép góc L)
- Channel steel (thép U/C)
- H-beam (thép H)
- Elliptical (ovan)
- Custom profiles (vẽ bằng Smart Draw)

### Workflow TubesT

```
1. New Project → Chọn tube profile (type, size, length, wall thickness)
2. Add Parts:
   a. Smart Draw → vẽ trực tiếp
   b. Import → load file IGS/SAT/DXF có sẵn
   c. Standard Parts → chọn từ thư viện
3. Graphic Technique → gán lead-in, compensation, kerf cho từng feature
4. Auto Nest → sắp xếp nhiều parts lên ống (minimize waste)
5. Sort → tối ưu thứ tự cắt
6. Simulation → preview
7. Export → file .lxd hoặc NC code
```

---

## 3. TubePro — Machine Controller Software

### Chức năng chính

| Feature | Mô tả |
|---------|--------|
| **Import .lxd** | Mở file từ TubesT, sẵn sàng cắt |
| **Import Graphics** | Cũng có thể import DXF/IGS trực tiếp (basic CAM tích hợp) |
| **Auto-Centering** | Tự động dò tâm ống bằng sensor, bù lệch real-time |
| **Jog Control** | Điều khiển các trục (X, Y, Z, A/B/C) |
| **Process Monitor** | Theo dõi tiến trình cắt, DRO, laser state |
| **Corner Processing** | Tự động điều chỉnh áp suất, peak power, duty cycle tại góc |
| **3-Chuck / 4-Chuck** | Hỗ trợ nhiều loại máy: 3 chuck (zero-tail), 4 chuck |
| **7-Axis Feed** | Hỗ trợ chuck di chuyển để cắt không tail waste |
| **Profile Steel** | Cắt thép hình (H, U, L) với auto centering |
| **Support Structures** | Điều khiển bracket nâng/hạ tự động |
| **Alarm System** | Báo lỗi, alarm codes, safety interlocks |
| **Height Controller** | Capacitance sensing, auto focus Z |

### Workflow TubePro

```
1. Power ON → Return to Origin (Home all axes)
2. Load material → Chuck clamp
3. Auto-Center → Dò tâm ống (capacitance/touch sensor)
4. Import file:
   a. Mở .lxd từ TubesT (đã có toolpath) → cắt luôn
   b. HOẶC import DXF/IGS → basic technique → cắt
5. DryRun (tùy chọn) → chạy thử không bật laser
6. Start cutting
7. Monitor → Pause/Resume nếu cần
8. Finish → Unload part → Load material mới → lặp lại
```

---

## 4. So sánh Chi tiết

| Aspect | TubesT | TubePro |
|--------|--------|---------|
| **Mục đích** | Thiết kế + Chuẩn bị cắt | Điều khiển máy cắt |
| **Ai dùng** | Kỹ sư CAM, designer | Operator tại máy |
| **Nơi chạy** | PC văn phòng | PC gắn trên máy |
| **Vẽ thiết kế** | ✅ Smart Draw đầy đủ | ❌ Không có |
| **Import 3D** | ✅ IGS, SAT | ⚠️ Hạn chế (basic) |
| **Nesting** | ✅ Auto + Manual | ❌ Không có |
| **Sort/Optimize** | ✅ Advanced | ⚠️ Basic (sort trong file) |
| **Technique/Process** | ✅ Full control | ⚠️ Adjust params only |
| **Simulation** | ✅ Full animation | ⚠️ Preview only |
| **Jog/Home** | ❌ | ✅ |
| **Laser ON/OFF** | ❌ | ✅ |
| **Auto-Center** | ❌ | ✅ |
| **Height control** | ❌ | ✅ |
| **DRO/Monitoring** | ❌ | ✅ |
| **Alarm/Safety** | ❌ | ✅ |
| **Output** | File .lxd / G-code | Lệnh trực tiếp đến servo |

---

## 5. Khi nào dùng cái nào?

### Dùng TubesT khi:
- **Thiết kế part mới** — vẽ lỗ, rãnh, cutout trên ống
- **Nesting** — nhiều parts khác nhau xếp lên 1 ống dài
- **Batch production** — chuẩn bị file cho nhiều đơn hàng
- **Complex technique** — cần fine-tune lead-in, compensation, micro-joint
- **Không cần đứng tại máy** — offline preparation

### Dùng TubePro khi:
- **Đứng tại máy** — load file đã chuẩn bị, cắt
- **Simple parts** — import DXF đơn giản, cắt luôn không cần nesting
- **Repeat job** — load lại file .lxd đã làm trước
- **Calibrate/Setup** — centering, homing, height calibration
- **Monitor production** — theo dõi tiến trình, pause/resume

### Workflow phổ biến nhất (production):
```
Văn phòng:  TubesT → Vẽ/Import → Nest → Sort → Export .lxd
                                                    │
                                           USB/Network
                                                    │
Xưởng:      TubePro → Load .lxd → Center → Start → Monitor
```

### Workflow đơn giản (prototype/single part):
```
Tại máy:    TubePro → Import DXF trực tiếp → Cắt luôn
            (Không cần TubesT)
```

---

## 6. Implications cho laser_asking

### Hiện tại laser_asking = "TubesT + TubePro gộp"

| laser_asking feature | Tương đương |
|---------------------|-------------|
| Import STEP + Recognition | TubesT Import |
| Generate Toolpath + Compensation | TubesT Technique + Path |
| Export G-code | TubesT Export |
| Machine mode + Jog + Laser | TubePro |

### CÒN THIẾU so với TubesT:
1. **Smart Draw** — vẽ trực tiếp trên ống (hiện chỉ import)
2. **Nesting** — xếp nhiều parts lên 1 ống (hiện chỉ 1 part)
3. **Standard Parts library** — thư viện lỗ/rãnh sẵn
4. **Manual technique edit** — sửa lead-in/micro-joint per-feature

### CÒN THIẾU so với TubePro:
1. **Auto-Centering** — dò tâm ống (cần hardware sensor)
2. **Height controller** — capacitance Z sensing
3. **Multi-chuck control** — 3/4 chuck coordination
4. **Corner processing auto** — tự điều chỉnh params tại góc

### Đề xuất ưu tiên:
1. ✅ Đã có: Import + Recognize + Toolpath + Machine Control (basic)
2. **Tiếp theo:** End-to-end test (Import → Generate → Load → Cut trên sim)
3. **Future:** Nesting (nếu cần production), Smart Draw (nếu cần design tại máy)

---

## Sources

- [TubesT - Manual Nesting (BOCHU official)](https://www.bochu.com/tubest_help/tubest-manual-nesting/)
- [TubesT - Smart Draw (BOCHU tutorial)](https://www.bochu.com/tutorials/draw-a-part-smart-draw/)
- [TubesT User Manual (Scribd)](https://fr.scribd.com/document/407869331/Tubest-User-Manual)
- [TubePro User Manual (Scribd)](https://www.scribd.com/document/488540215/TubePro-User-Manual-1-pdf)
- [TubePro Software (BOCHU official)](https://www.bochu.com/ch/soft/tubepro/)
- [TubesT corresponding to TubePro versions](https://www.bochu.com/tutorials/the-version-of-tubest-corresponding-to-tubepro/)
- [FSCUT3000 Manual (Scribd)](https://www.scribd.com/document/557635098/FSCUT3000)
- [FSCUT Selection Guide 2020](https://www.scribd.com/document/700989270/FSCUT-Selection-Guide-2020-1)
- [Center Methods for Free-formed Tubes (FSCUT)](https://www.fscut.com/tutorials/center-methods-for-free-formed-tubes-in-tubepro/)
