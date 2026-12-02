# Plan: Vô hiệu hóa Machine Mode khỏi CAM project (giữ code)

**Quyết định:** `docs/DECISIONS.md` ADR-001
**Mục tiêu:** Gỡ Machine Mode khỏi UI/build của CAM project để tập trung phát triển thành TubeKit-like. **GIỮ toàn bộ code machine** (không xóa) để build software riêng sau.
**Nguyên tắc:** An toàn, dễ khôi phục, không mất code. Không sửa pipeline CAM (Kinematics/PostProcess giữ nguyên vì thuộc CAM).

---

## Phân loại thành phần

### GIỮ NGUYÊN (thuộc CAM — không đụng)
- Toàn bộ `src/import`, `recognition`, `unwrap`, `wrapping`, `toolpath`, `compensation`, `ordering`, `pipeline`
- `src/machine/KinematicsStage` — ⚠️ tên "machine" nhưng là **CAM stage** (2D→tọa độ máy), giữ lại
- `src/postprocessor/*` — sinh G-code, thuộc CAM
- CAM UI: RibbonToolbar, PartsListWidget, LayerPanelWidget, NestingResultsWidget, TubeViewerWidget, AnimationController, ParamsPanel, FeatureTreeWidget, LogWidget, DocumentController, PipelineWorker

### VÔ HIỆU HÓA UI nhưng GIỮ FILE (machine — dùng lại sau)
Các file giữ nguyên trên disk + trong git, chỉ gỡ khỏi UI wiring:
- `src/ui/LinuxCncComm.{h,cpp}`
- `src/ui/MachineControlPanel.{h,cpp}`
- `src/ui/MachineStatusBar.{h,cpp}`
- `src/ui/AlarmBar.{h,cpp}`
- `src/ui/dialogs/MachineConfigDialog.{h,cpp}`

---

## Các task (thứ tự thực hiện)

### Task 1 — Gỡ Machine wiring khỏi MainWindow.cpp/.h
File: `src/ui/MainWindow.cpp`, `src/ui/MainWindow.h`

Gỡ (comment-out hoặc bọc `#if 0`/macro `LTC_ENABLE_MACHINE_MODE`):
- Dòng 50: `setupMachineWidgets();` trong constructor
- Dòng 79: menu "Toggle &Machine Mode"
- Dòng 88-100: toàn bộ menu "&Machine" (Connect, Config, Home All...)
- Dòng 131-139: `modeBadge_` (nút CAM/MACHINE ở góc) + connect toggleMachineMode
- Dòng 191-192: `alarmBar_` trong central layout (AlarmBar thuộc machine)
- Dòng 204-256+: toàn bộ hàm `setupMachineWidgets()`
- Hàm `toggleMachineMode()`, `onConnectMachine()` + các slot machine
- Include: `#include "dialogs/MachineConfigDialog.h"` (dòng 15)
- Member trong .h: `linuxCnc_`, `machinePanel_`, `machinePanelDock_`, `machineStatusBar_`, `alarmBar_`, `modeBadge_`, `machineMode_`

**Cách làm khuyến nghị:** dùng macro biên dịch có điều kiện
```cpp
// Đầu MainWindow.cpp hoặc trong CMake option:
// #define LTC_ENABLE_MACHINE_MODE   // TẮT cho CAM build
```
Bọc mọi khối machine trong `#ifdef LTC_ENABLE_MACHINE_MODE ... #endif`.
→ Bật lại chỉ cần define macro. Không mất code, không comment lộn xộn.

### Task 2 — Gỡ machine sources khỏi CMake build
File: `src/ui/CMakeLists.txt`

Chuyển 5 nhóm file machine sang biến có điều kiện:
```cmake
option(BUILD_MACHINE_MODE "Include machine control (LinuxCNC)" OFF)

set(MACHINE_SOURCES
    LinuxCncComm.cpp MachineControlPanel.cpp
    MachineStatusBar.cpp AlarmBar.cpp
    dialogs/MachineConfigDialog.cpp)

if(BUILD_MACHINE_MODE)
    target_sources(laser-tube-cam-ui PRIVATE ${MACHINE_SOURCES})
    target_compile_definitions(laser-tube-cam-ui PRIVATE LTC_ENABLE_MACHINE_MODE=1)
endif()
```
Gỡ 5 file này khỏi `add_executable(...)` chính, đưa vào khối `if`.

### Task 3 — Kiểm tra phụ thuộc còn sót
- Grep các file CAM còn `#include` machine header nào không (ngoài MainWindow)
- Kiểm tra `DocumentController`, `PipelineWorker` có gọi LinuxCncComm không (dự kiến KHÔNG — chúng thuộc CAM)
- `TubeDocument.machine` (MachineConfig) — GIỮ, vì Kinematics cần MachineConfig (trục, standoff). Đây là data config, không phải điều khiển máy.

### Task 4 — Build verify
- `cmake --build` với `BUILD_MACHINE_MODE=OFF` (mặc định)
- Xác nhận CAM app compile + link OK, không còn nút/menu machine
- Chạy thử: UI chỉ còn CAM mode

---

## Kiểm chứng (verification)
- [ ] Build UI thành công với BUILD_MACHINE_MODE=OFF
- [ ] Không còn menu "Machine", nút mode badge, machine dock, alarm bar
- [ ] Pipeline CAM (Import→...→PostProcess) vẫn chạy, sinh G-code OK
- [ ] File machine vẫn còn trên disk + git (không xóa)
- [ ] Bật lại BUILD_MACHINE_MODE=ON → compile lại được (test 1 lần rồi tắt)

---

## Rủi ro & lưu ý
- **KinematicsStage** dễ nhầm là machine — KHÔNG gỡ, nó thuộc CAM pipeline.
- **MachineConfig** (trong TubeDocument) — GIỮ, là data cho Kinematics/PostProcess.
- Dùng macro thay vì xóa code → tuân thủ quyết định "giữ code".
- Không commit khi chưa được user yêu cầu.

---

## Việc SAU (ngoài phạm vi plan này)
- Xây software Machine riêng (TubeHMI-like) từ code đã giữ — tham chiếu `research-tubeHMI-architecture.md`
- Định dạng trung gian .epf-like làm hợp đồng CAM↔Machine
