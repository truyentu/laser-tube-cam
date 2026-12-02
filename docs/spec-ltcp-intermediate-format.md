# Spec: Định dạng trung gian .ltcp (CAM → Machine)

**Trạng thái:** Draft — chờ duyệt
**Cơ sở:** `DECISIONS.md` ADR-001, `research-gcode-convert-flow.md` §4 (mô hình .epf của RayTools)
**Mục đích:** Định nghĩa "hợp đồng" file giữa CAM software (project hiện tại) và Machine software (tách ra sau). Tương đương `.epf` của TubeKit→TubeHMI.

---

## 1. Nguyên tắc thiết kế

> **⚠️ Cập nhật (2026-07-31) — tầng cắt đổi từ SAU Kinematics → TRƯỚC Kinematics.**
> Bằng chứng thực tế từ manual XC4000T2 (dòng 547): "从 TubeKet 导出排样结果导入进软件...选择裁断线**旋转方向**" — controller (TubeHMI/XC4000T2) CHỌN hướng xoay + tự tìm tâm ống (寻中) + follow Z realtime + hiệu chỉnh biên dạng mặt ống (管面轮廓修正) TẠI LÚC CẮT. Nếu file đã chứa tọa độ trục cố định (X/Y/A) thì các bước này vô nghĩa. → File trung gian chứa **toolpath 2D unwrapped (x, angle)**, controller mới làm Kinematics (map sang trục X/Y/U/A theo cấu hình máy nó) + follow/find-center realtime. Đây là lý do TubeKit KHÔNG xuất G-code và KHÔNG xuất tọa độ máy.

- **Điểm cắt = TRƯỚC Kinematics stage** (sau Ordering). File chứa toolpath đã craft (lead/compensate/microjoint) + đã sort, ở dạng **2D unwrapped (CLPoint: x dọc, a góc quanh chu vi)** — CHƯA map sang trục máy, CHƯA thành G-code.
- **Máy-độc-lập HOÀN TOÀN:** KHÔNG chứa G-code, M-code, số trục, chiều xoay, Z/standoff tuyệt đối. Chứa hình học 2D + ý nghĩa (Cut/Pierce/LeadIn/Microjoint) để Machine software tự Kinematics + PostProcess theo máy nó.
- **Machine software làm:** đọc .ltcp → tìm tâm ống → Kinematics (x,a → X/Y/U/A) → follow Z realtime → PostProcess → G-code. Tức Machine software chứa Kinematics + PostProcess (KHÔNG chỉ PostProcess như bản cũ nghĩ).
- **Đủ để tái sinh:** profile ống + params + nesting + quantity + sort order → Machine software dựng lại kế hoạch gia công.
- **Định dạng:** JSON (dễ đọc/debug/version). Cân nhắc nén sau nếu file lớn.
- **Versioned:** có `formatVersion` để tương thích ngược.

## 2. Tên & phần mở rộng

- Phần mở rộng: **`.ltcp`** (Laser Tube Cutting Project) — tránh trùng `.epf` bản quyền RayTools.
- MIME nội bộ: `application/x-ltcp+json`
- Encoding: UTF-8

## 3. Schema (JSON)

```jsonc
{
  "formatVersion": "1.0",
  "generator": "laser_asking-cam v0.1.0",
  "createdUtc": "2026-07-31T09:00:00Z",

  "project": {
    "name": "part-001",
    "notes": ""
  },

  // --- Ống (từ TubeProfile) ---
  "tube": {
    "shape": "round | rect",
    "outerRadius": 40.0,      // round
    "width": 60.0,            // rect
    "height": 40.0,           // rect
    "cornerRadius": 3.0,      // rect
    "wallThickness": 2.0,
    "length": 6000.0,
    "seamAngle": 0.0
  },

  // --- Machine config (tham chiếu — Machine software có thể override) ---
  "machineRef": {
    "type": "XYA | XA | XYZA",
    "chuckGripLength": 80.0,
    "defaultStandoff": 1.0
    // KHÔNG chứa axis velocity/accel — đó là của máy đích, Machine software tự biết
  },

  // --- Process params đã dùng (để Machine software hiểu ngữ cảnh) ---
  "processParams": {
    "kerfWidth": 0.2,
    "cutting":  { "feedrate": 3000, "power": 1000, "pierceTime": 200,
                  "piercePower": 1200, "frequency": 0, "dutyCycle": 100 },
    "engrave":  { "feedrate": 3000, "power": 300, ... }
  },

  // --- Layers (màu → Ý NGHĨA cắt; params là GỢI Ý, Machine override) ---
  // Nguyên lý (giống TubeKit→TubeHMI): .ltcp chỉ nói "layer nào + ý nghĩa gì".
  // Power/speed/gas THỰC TẾ do Machine software áp theo máy đích. Các giá trị
  // dưới đây là "suggested" từ CAM (để test/preview), Machine có quyền ghi đè.
  "layers": [
    { "id": 1, "name": "Cut",     "color": "#f44336", "intent": "cut",
      "suggested": { "feedrate": 3000, "power": 1000, "gas": "O2" } },
    { "id": 2, "name": "Engrave", "color": "#ffeb3b", "intent": "engrave",
      "suggested": { "feedrate": 5000, "power": 300,  "gas": "Air" } }
  ],

  // --- Nesting: mỗi part + quantity + vị trí trên ống ---
  "nesting": {
    "tubeLength": 6000.0,
    "tailLength": 100.0,
    "parts": [
      {
        "partId": 1,
        "name": "bracket-A",
        "quantity": 5,           // MỨC 2: lặp part (nesting nhân bản)
        "placements": [          // vị trí từng bản copy trên ống
          { "instanceId": 0, "offsetX": 200.0, "rotation": 0.0 },
          { "instanceId": 1, "offsetX": 450.0, "rotation": 0.0 }
          // ...
        ]
      }
    ]
  },

  // --- Toolpath đã craft, TRƯỚC Kinematics (2D unwrapped, máy-độc-lập) ---
  // CLPoint: x = vị trí dọc ống (mm), a = góc quanh chu vi (deg).
  // KHÔNG có X/Y/Z/A trục máy — Machine software tự Kinematics theo máy nó.
  // KHÔNG có Z/standoff — controller follow realtime.
  "toolpaths": [
    {
      "featureId": 1,
      "partId": 1,
      "layerId": 1,
      "totalLength": 125.6,
      "estimatedTime": 2.5,
      "isCompensated": true,     // đã áp kerf offset
      "hasLeadIn": true,
      "points": [
        // CLPoint — toolpath 2D trên bề mặt ống (chưa map trục)
        { "x": 200.0, "a": 0.0,   "f": 0.0,  "p": 0.0,  "type": "Rapid" },
        { "x": 200.0, "a": 0.0,   "f": 0.0,  "p": 1200, "type": "Pierce" },
        { "x": 210.0, "a": 15.0,  "f": 3000, "p": 1000, "type": "Cut",
          "normal": [0.0, 1.0, 0.0] },   // A4: normal mặt cong tại điểm (khi có)
        { "x": 215.0, "a": 20.0,  "f": 3000, "p": 1000, "type": "MicroJointStart" },
        // ...
      ]
    }
  ],

  // --- Sort order (thứ tự gia công) ---
  "cutOrder": [1, 3, 2, 5, 4]   // featureId theo thứ tự
}
```

## 4. Ánh xạ struct project → schema

| Schema field | Struct nguồn |
|--------------|--------------|
| `tube` | `TubeProfile` |
| `machineRef` | `MachineConfig` (subset máy-độc-lập) |
| `processParams` | `ProcessParams` |
| `toolpaths[].points` | `Toolpath.points` (**CLPoint x,a — trước Kinematics**) |
| `cutOrder` | thứ tự sau OrderingStage (trước Kinematics) |
| `nesting` | (chưa có struct — Phase D) |
| `layers` | (chưa có struct — cần thêm) |
| `point.normal` | (chưa có — Phase A4) |

## 5. Điểm CHƯA có trong project (cần bổ sung khi implement)

1. **Layers** — project chưa có struct layer (màu→param). Cần `struct Layer` + gán layerId cho toolpath.
2. **Nesting struct** — chưa có quantity/placements (Phase D).
3. **Normal per-point** — Phase A4. Schema để `normal` optional, ghi khi có.

→ Schema thiết kế **để ngỏ** các field này (optional), điền dần khi implement Phase D/A4. File .ltcp v1.0 tối thiểu chỉ cần: tube + machineRef + processParams + toolpaths + cutOrder.

## 6. Chiều ngược lại (Machine software đọc .ltcp)

Machine software (giống TubeHMI/XC4000T2):
1. Đọc .ltcp → dựng lại ToolpathSet (CLPoint 2D) + tube + params + nesting + cutOrder
2. **Tìm tâm ống (寻中)** → xác định gốc tọa độ thực trên máy
3. **Kinematics** (của riêng nó): map (x, a) → trục máy X/Y/U/A theo cấu hình máy đích (số trục, chiều xoay, gantry...)
4. **Follow control**: Z/standoff realtime qua cảm biến điện dung — KHÔNG lấy từ file
5. Có thể **hiệu chỉnh biên dạng mặt ống** (管面轮廓修正) theo kích thước ống thực đo
6. **PostProcess** → G-code theo controller cụ thể (M-code, macro, servo scale)
7. Gửi LinuxCNC

→ Ranh giới sạch: **CAM lo hình học 2D + craft + nesting (.ltcp)**; **Machine lo Kinematics + follow + G-code + điều khiển realtime**.
→ Đây là lý do .ltcp cắt ở tầng CLPoint 2D: mọi thứ phụ thuộc máy thật (trục, tâm ống, follow Z) đều để Machine software + controller lo tại runtime.

## 7. Kế hoạch implement (khi duyệt spec)

| Task | Mô tả | Độ khó |
|------|-------|--------|
| L1 | `struct` serialize: TubeProfile/MachineToolpath/ProcessParams → JSON | TB |
| L2 | Writer: `LtcpWriter::write(TubeDocument, path)` | TB |
| L3 | Reader: `LtcpReader::read(path) → TubeDocument` (cho Machine software sau) | TB |
| L4 | UI: nút "Export .ltcp" trong ribbon File (cạnh Export G-code) | Dễ |
| L5 | Round-trip test: write → read → so khớp | TB |
| L6 | (sau) Layers + Nesting struct khi làm Phase D | — |

**JSON lib:** dùng gì? Project chưa có JSON lib. Options: nlohmann/json (header-only, dễ), hoặc Qt QJsonDocument (đã có Qt). → Đề xuất **QJsonDocument** (UI đã link Qt, không thêm dependency). Nhưng core/ không nên phụ thuộc Qt → serialization đặt ở tầng ui/ hoặc io/ riêng.

## 8. Quyết định cần chốt (trước khi implement)

1. **Tên định dạng:** `.ltcp` (đề xuất) hay giữ tên khác?
2. **JSON lib:** QJsonDocument (Qt, đã có) hay nlohmann/json (header-only, core dùng được)?
3. **Đặt serialization ở đâu:** tầng `io/` mới (core-level, dùng nlohmann) hay `ui/` (dùng Qt)?
4. **Làm ngay hay để ngỏ:** implement L1-L5 bây giờ, hay chỉ chốt spec + làm khi cần Machine software?

→ Vì đang CAM-first và Machine software chưa có, đề xuất: **chốt spec bây giờ** (file này), **implement L1-L5 sau** khi các Phase A (nền toolpath) xong — vì .ltcp phụ thuộc chất lượng toolpath (normal vector A4, arc A2). Nếu implement giờ thì schema toolpath sẽ thiếu normal/arc, phải sửa lại.

---

## 9. Cơ chế Layer / Power — RayTools vs project (verify từ manual)

**Bằng chứng thực tế (manual XC4000T2):**
- Dòng 2478-2479: "本软件提供了 **7 个加工图层**,每个图层都是可以单独设置工艺...对不同的轮廓使用不同的切割工艺" — controller có **7 layer**, mỗi layer set công nghệ riêng, gán cho contour khác nhau.
- Dòng 2474: "本软件使用**树形结构存储工艺**,可以将调整好的工艺参数保存在**不同材料和厚度**里面" — tham số công nghệ lưu theo **cây material/thickness** TẠI CONTROLLER.
- Dòng 2537: layer chứa 切割速度(speed)/切割高度(height)/切割气体(gas)/切割气压(pressure)/切割功率(power)/占空比(duty).
- `LinuxNestingConfigV7.ini`: `T0001=M101 P1`, `Tool1=T0001` — G-code chỉ gọi `M101 P1` (chọn layer), **param thực nằm trong controller**.

**Cơ chế RayTools:**
```
TubeKit ghi vào .epf:              Controller (TubeHMI) có sẵn:
"contour X = LAYER 1"              Layer 1 = {speed, power, gas, ...}
"contour Y = LAYER 2"              — lưu theo cây material/thickness
(chỉ số layer + màu)                        │
        │                                    ▼
        └──► khi cắt: tra layer number → lấy param thực → G-code
```
→ **File trung gian CHỈ ghi layer id + màu + ý nghĩa. Power/speed/gas KHÔNG ghi vào file — nằm ở controller** (theo material/thickness).

**Lựa chọn của project (khác có chủ đích):**
| | RayTools | project laser_asking |
|---|----------|----------------------|
| Layer id + màu + intent | ✅ ghi vào file | ✅ ghi (`intent`, `color`) |
| Power/speed/gas | ❌ KHÔNG ghi (ở controller theo material/thickness) | ⚠️ ghi `suggested` trong .ltcp |
| Lý do khác | HMI có bảng layer sẵn | CAM-first: chưa có Machine software → cần `suggested` để CAM tự sinh G-code test/preview |

**Lộ trình:**
- **Giai đoạn CAM-first (hiện tại):** .ltcp ghi `suggested` param (feedrate/power/gas) → CAM tự sinh G-code để test, không cần Machine software.
- **Khi có Machine software:** chuyển sang mô hình RayTools — .ltcp chỉ ghi layer id + intent; Machine software có **bảng layer riêng theo material/thickness** → tra param thực. `suggested` trở thành fallback/gợi ý ban đầu, Machine override.
- Schema đã sẵn sàng cho cả 2: `intent`+`color` (luôn có) + `suggested` (optional, CAM-first dùng, Machine có thể bỏ qua).

**Quyết định cần chốt (bổ sung mục 8):**
5. **Bảng layer theo material/thickness:** làm ngay ở CAM (cho phép user set param theo vật liệu) hay để Machine software? → Đề xuất: CAM-first giữ `suggested` đơn giản (1 bộ param/layer); bảng material/thickness làm khi build Machine software (đúng chỗ RayTools đặt).
