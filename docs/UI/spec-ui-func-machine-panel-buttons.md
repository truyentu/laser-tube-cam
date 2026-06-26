# UI Function — Machine Mode Right Panel Buttons (Chi tiết)

Mô tả từng button trong Machine Mode Right Panel, chức năng gốc từ TubePro, và cách adapt cho LinuxCNC.

Source: TubePro Manual §4.2 (Machining Control: Burst, Jog, Debug, Process)

---

## 1. Laser & Gas Control (Top Section)

### Layout mockUI

```
┌──────────┬──────────┬──────────┐
│ Shutter  │ Aiming   │ Laser    │
│ ────     │ ────     │ ────     │ ← indicator bars
├──────────┼──────────┼──────────┤
│ Follow   │ Blow     │ O2       │
│ ────     │ ────     │ ────     │
└──────────┴──────────┴──────────┘
```

### Chi tiết từng button

| Button | TubePro Function | LinuxCNC Adapt | Command |
|--------|-----------------|----------------|---------|
| **Shutter** | Mở shutter laser thủ công trước khi gia công. Phải mở trước khi Laser/Aiming hoạt động. | Toggle shutter relay via HAL pin | `set mdi M62 P0` (digital out ON) / `set mdi M63 P0` (OFF) |
| **Aiming** | Pilot light (đèn laser đỏ chỉ vị trí). Dùng để kiểm tra đường quang, verify kết nối laser, định vị đầu cắt. | Bật pilot laser (low power pointer) | `set mdi M3 S1` (very low S = pilot only) / `set mdi M5` |
| **Laser** | Bắn pulse laser. Left-click = single burst, right-click = continuous. Yêu cầu Shutter đã ON. | Single pulse hoặc continuous burst | `set mdi M3 S{power}` → `set mdi G4 P{duration}` → `set mdi M5` |
| **Follow** | Bật/tắt height controller (capacitance following). Set chiều cao bám theo bề mặt ống. | Toggle Z-axis follow mode (THC) | `set mdi M68 E0 Q1` (analog out → enable THC) hoặc HAL pin |
| **Blow** | Thổi gas không laser. Khi không gia công thì thổi thủ công, khi gia công thì tự động. | Toggle assist gas | `set flood on` / `set flood off` (M7/M9) |
| **O2** | Chọn loại gas thổi (O2, Air, N2). TubePro cho phép chọn gas type. | Chọn gas channel | `set mist on` (Air-M8) hoặc `set flood on` (O2-M7) hoặc custom M-code |

### Indicator bars

```
─── (gray)  = OFF / inactive
─── (green) = ON / active  
─── (red)   = Error / fault
```

### Laser Burst Parameters (settings)

| Param | Mô tả | Default |
|-------|--------|---------|
| Peak power | Công suất burst | 50% |
| PWM duty | Duty cycle khi burst | 100% |
| Pulse frequency | Số lần phát/giây | 1000 Hz |
| Blow pressure | Áp suất gas khi burst | 5 bar |
| Max duration | Giới hạn an toàn | 500 ms |

---

## 2. Feedrate Override (Slider)

### Layout mockUI

```
Feedrate ═══════════●══════════ 100%
```

### TubePro Function

Điều chỉnh tốc độ cắt realtime trong quá trình gia công, range thường 50-150%.

### LinuxCNC Adapt

| Property | Value |
|----------|-------|
| Range | 50% — 200% |
| Command | `set feed_override {percent}` |
| Update | Realtime — thay đổi ngay lập tức |
| Display | Số % bên phải slider |
| Reset | Double-click slider → 100% |

---

## 3. Jog Pad

### Layout mockUI

```
     [↻]   [▲]   [↺]
     [◄] [LOW/HI] [►]
     [↻]   [▼]   [↺]

Focus: [0.000]     ☐ Step
```

### TubePro Function (§4.2.2)

- **Jog panel**: Di chuyển hoặc step các trục X/Y/Z/A/B
- **LOW/HIGH**: Chọn tốc độ thấp hoặc cao cho Jog/Step
- **Step**: Nếu enable, đầu cắt di chuyển theo khoảng cách cố định. Nếu không, di chuyển liên tục (jog)
- **Focus**: Nếu có đầu cắt lấy nét điện tử, 5 buttons: Locate to Point, Negative Jog, Positive Jog, Return Origin, Stop

### Button mapping chi tiết

| Button | Vị trí grid | Axis | Direction | LinuxCNC Command |
|--------|------------|------|-----------|-----------------|
| ▲ | Top-center | Y | + (feed forward) | `set jog 1 {speed}` hoặc `set jog_incr 1 {speed} {step}` |
| ▼ | Bottom-center | Y | - (feed back) | `set jog 1 -{speed}` |
| ◄ | Middle-left | X | - (toward chuck) | `set jog 0 -{speed}` |
| ► | Middle-right | X | + (away from chuck) | `set jog 0 {speed}` |
| ↻ (top-left) | Top-left | B(A) | + (CW rotation) | `set jog 3 {speed_deg}` |
| ↺ (top-right) | Top-right | B(A) | - (CCW rotation) | `set jog 3 -{speed_deg}` |
| ↻ (bottom-left) | Bottom-left | Z | + (up) | `set jog 2 {speed}` |
| ↺ (bottom-right) | Bottom-right | Z | - (down) | `set jog 2 -{speed}` |

**Note:** TubePro dùng 4 corner buttons cho rotation (↻↺), nhưng thực tế 2 trên = B-axis, 2 dưới = Z-axis (hoặc cũng B). Trong mock UI adapt: top corners = B rotation, bottom corners = Z up/down.

### LOW/HIGH (center button)

| Mode | Speed (linear) | Speed (rotary) | Mô tả |
|------|---------------|----------------|--------|
| **LOW** (green border) | Configurable, default 500 mm/min | 360°/min | Positioning chính xác |
| **HIGH** | Configurable, default 5000 mm/min | 3600°/min | Di chuyển nhanh |

Toggle bằng click — active mode có green border.

### Step checkbox (☐ Step)

| State | Behavior | Mô tả |
|-------|----------|--------|
| ☐ Unchecked | Continuous jog — hold button = move, release = stop | Jog liên tục |
| ☑ Checked | Step jog — click = move exactly 1 step distance | Di chuyển theo bước cố định |

Step distance configurable trong Settings (default: 1mm cho linear, 1° cho rotary).

### Focus field

| Element | Mô tả | LinuxCNC |
|---------|--------|----------|
| Focus: [0.000] | Z-axis position / focus offset value | Display `get abs_act_pos` Z value |
| Có thể edit | User nhập giá trị → move Z đến vị trí đó | `set mdi G0 Z{value}` |

---

## 4. Actions Grid (3×3)

### Layout mockUI

```
┌──────────┬──────────┬──────────┐
│  Frame   │ DryRun*  │ Return   │
│          │          │ Zero     │
├──────────┼──────────┼──────────┤
│ Pt LOC   │ ◄◄ Back  │ Forward► │
├──────────┼──────────┼──────────┤
│ Return   │ Manual   │ Auto     │
│ Mid      │ Center   │ Center   │
└──────────┴──────────┴──────────┘
```

### Chi tiết từng button

#### Frame
| Property | Value |
|----------|-------|
| TubePro | Trace bounding box outline without cutting |
| Mô tả | Máy di chuyển theo viền bounding box (4 góc) của toàn bộ toolpath. Không laser, không gas. Dùng verify vị trí ống trước khi cắt. |
| LinuxCNC | `set mode mdi` → send G0 sequence 4 corners of bbox |
| Safety | Lift Z first, no M3, no M7/M8 |

#### DryRun*
| Property | Value |
|----------|-------|
| TubePro | "Machine moves according to graphic, but no laser emission, no follow, no gas blowing" |
| Mô tả | Chạy đầy đủ toolpath (motion X/Y/A/B) nhưng KHÔNG có laser, KHÔNG bám chiều cao, KHÔNG thổi gas. Verify path trên máy thật. |
| LinuxCNC | Export G-code với M3/M4/M7/M8 stripped → `set open` → `set run` |
| Dấu * | Asterisk (*) nghĩa là modified file (laser commands removed) |

#### Return Zero
| Property | Value |
|----------|-------|
| TubePro | "Machine moves to graphic zero point, with all X, Y, Z, B, A axes in motion" (Go Zero) |
| Mô tả | Tất cả trục di chuyển về zero point (machine origin hoặc work origin). |
| LinuxCNC | `set mode mdi` → `set mdi G53 G0 Z0` (Z first) → `set mdi G53 G0 X0 Y0 A0` |
| Note | TubePro phân biệt "Return Center" (program zero) vs "Go Zero" (graphic zero). Trong laser_asking gộp thành Return Zero = machine zero. |

#### Pt LOC (Point Location / Breakpoint)
| Property | Value |
|----------|-------|
| TubePro | "After an error triggers alarm and stops processing, use Break point location to return to the exact position where processing halted, then resume" |
| Mô tả | Quay lại chính xác vị trí dừng/lỗi trước đó. Dùng sau khi đã jog đi chỗ khác (kiểm tra, etc.) và muốn quay lại resume. |
| LinuxCNC | `set mode mdi` → `set mdi G0 X{saved_x} A{saved_a}` (vị trí lưu khi pause/alarm) |
| Workflow | Pause → Jog kiểm tra → Pt LOC (về lại) → Continue |

#### Back (◄◄)
| Property | Value |
|----------|-------|
| TubePro | "After breakpoint positioning or pausing, click Backward to adjust the processing position" |
| Mô tả | Lùi position ngược lại 1 bước (1 G-code line hoặc 1 khoảng distance configurable). Dùng khi muốn re-cut đoạn vừa cắt. |
| LinuxCNC | `set step` không hỗ trợ backward native. Workaround: `set abort` → `set run {line - N}` |
| Distance | Configurable: Forward/Backward distance (default: 2mm hoặc 1 line) |

#### Forward (►►)
| Property | Value |
|----------|-------|
| TubePro | "After breakpoint positioning or pausing, click Forward to adjust the processing position" |
| Mô tả | Tiến position thêm 1 bước. Dùng khi muốn skip đoạn đã cắt OK và tiếp từ đoạn tiếp theo. |
| LinuxCNC | `set step` — execute 1 line then pause again |
| Distance | Same configurable distance as Back |

#### Return Mid
| Property | Value |
|----------|-------|
| TubePro | "Return Center — Machine's X, B, Z, A axes move to the program zero point" |
| Mô tả | Di chuyển về center (giữa ống) — program zero point. Khác Return Zero (machine zero). Dùng khi cần kiểm tra alignment giữa ống. |
| LinuxCNC | `set mode mdi` → `set mdi G0 X{tube_length/2} A0` (giữa ống) |

#### Manual Center
| Property | Value |
|----------|-------|
| TubePro | "For irregular-shaped tubes where automatic centering fails, manually set the deviation between tube's drawing center and rotation center" |
| Mô tả | Mở dialog cho user nhập offset X/Z thủ công. Dùng khi ống dị hình không auto-center được. User jog đến center bằng tay → nhập deviation. |
| LinuxCNC | Dialog: nhập offset → `set mdi G10 L2 P1 X{off_x} Z{off_z}` (set work offset) |

#### Auto Center
| Property | Value |
|----------|-------|
| TubePro | "Automatically measure tube deviations to ensure trajectory accuracy during processing. Software selects appropriate centering method based on imported drawing type." |
| Mô tả | Tự động đo deviation ống bằng probe/capacitance sensor. TubePro có 10+ methods (4-Point, 5-Point, Ellipse, I-Beam, etc.). Cho LinuxCNC: dùng touch probe routine. |
| LinuxCNC | `set mode mdi` → probe sequence: `G38.2 Z-10 F100` (multiple points) → compute offset → apply G10 L2 |
| Requirement | Cần probe/sensor hardware configured trong HAL |

---

## 5. Start / Pause / Continue / Stop

### Layout mockUI

```
┌──────────────┬──────────────┐
│  ▶ Start*    │  ⏸ Pause     │
├──────────────┼──────────────┤
│  ▷ Continue  │  ■ Stop      │
└──────────────┴──────────────┘
☐ SampleCut
```

### Chi tiết từng button

#### ▶ Start*
| Property | Value |
|----------|-------|
| TubePro | "Start machining. * indicates modified graphic parameters; A = Auto Loading; F = Auto Feeding; L = Cycle Processing" |
| Mô tả | Bắt đầu gia công. Dấu * xuất hiện khi params đã thay đổi so với lần generate trước (dirty state). Chữ A/F/L xuất hiện khi modes tương ứng enabled. |
| LinuxCNC | `set mode auto` → `set open /path/file.ngc` → `set run` |
| Preconditions | Homed + Machine ON + No alarm + File loaded |
| Dirty indicator | * hiện khi params thay đổi chưa re-generate |

#### ⏸ Pause
| Property | Value |
|----------|-------|
| TubePro | "Halt processing. Changes to Quick Resume, which skips piercing when resumed." |
| Mô tả | Tạm dừng ngay. Sau khi pause, button đổi thành "Quick Resume" = resume nhưng skip pierce (vì đã pierce rồi). Khác với Continue (có re-pierce). |
| LinuxCNC | `set pause` |
| After pause | Laser auto-off, gas tiếp tục blow ngắn (configurable delay) |

#### ▷ Continue
| Property | Value |
|----------|-------|
| TubePro | "Resume processing, including piercing if configured in graphic parameters" |
| Mô tả | Tiếp tục gia công SAU KHI đã stop/alarm. Khác Pause→Resume: Continue bao gồm re-pierce (vì material có thể đã nguội/khép). |
| LinuxCNC | `set resume` (sau pause) hoặc `set run {line}` (sau abort) |
| Re-pierce | Nếu configurable re-pierce enabled → insert pierce sequence trước khi tiếp |

#### ■ Stop
| Property | Value |
|----------|-------|
| TubePro | "Stop the current system command" |
| Mô tả | Dừng hoàn toàn. Không thể resume từ vị trí hiện tại (phải dùng Pt LOC + Continue). Laser OFF, gas OFF, motion decelerate stop. |
| LinuxCNC | `set abort` |
| After stop | State = IDLE, position retained, line counter saved for Pt LOC |

### Sự khác biệt Pause vs Stop

| | Pause | Stop |
|---|-------|------|
| Resume | Tức thì (Quick Resume / Continue) | Phải Pt LOC + Continue |
| Position | Giữ nguyên, decelerated | Giữ nguyên, immediate |
| State | PAUSED | IDLE |
| Use case | Tạm dừng kiểm tra | Abort job / emergency |

#### ☐ SampleCut
| Property | Value |
|----------|-------|
| TubePro | "Used for non-full-tube processing. After completing processing, machine stops at end point, no return to zero, no End PLC." |
| Mô tả | Cắt thử 1 phần (1 feature hoặc 1 part). Sau khi xong, máy dừng tại chỗ (không về zero). Dùng để test chất lượng cắt trước khi chạy full job. |
| LinuxCNC | Export G-code chỉ chứa 1 feature → run → stop at end (no return G0 X0 A0) |
| Workflow | Check SampleCut → Start → cắt 1 feature → stop → kiểm tra chất lượng → uncheck → Start full |
