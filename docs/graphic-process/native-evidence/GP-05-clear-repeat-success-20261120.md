# GP-05 — Clear lần hai ngay sau Clear thành công

2026-11-20, Asia/Bangkok. **REPEAT_AFTER_SUCCESS_CLEAR_NO_HISTORY_RECORDED_BOUNDED**.
**Clear lần hai là no-op và không thêm một Undo entry trong ca này.**
Full **GP-05/GP-12 PARTIAL**.

[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-CLEAR-REPEAT-SUCCESS-OBSERVATIONS-20261120.json) · [Checkpoint](../../ui-inspire/CHECKPOINT-GP05-CLEAR-REPEAT-SUCCESS-20261120.md).
Index SHA256 `a68c01218c5f8986359cd816d5796aee5e11639cfd445f675b82c48c9cf2272c`.

## Nguồn/context

MANUAL §2.3.5 physical/printed40: Clear microjoint của graphic/part được chọn;
§2.3.12 trang48: Clear loại process chỉ định. Đã đọc text và mở lại hai full-page
PNG. Manual không mô tả repeated-Clear/history; kết quả bên dưới là **OBSERVED**.
Manual/app/fixture hashes kiểm lại trong index; edition/build matchUNKNOWN.

TubeKitPID23776/mainHWND8064638/EmpowerTubekit,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, rect[20,0,1384,726], mainPNG1364×726;
DPI chưa đo lại/build2.0.0.53437 kế thừa, About không mở lại. Tái sử dụng
rectangular80×80/R0/t2/L200/eight12×20holes/twoends; không import.
Form04 Set microjoint size317×217:2mm/auto-startOFF, giữ nguyên. Một own pick06
trên cạnh đáy lỗ2, Esc07; click cạnh lỗ2 chọn riêng08. Lỗ3 là unselected control
không có microjoint. Part checksOFF/Results empty. 2mm là thông số form,
không đo endpoints mới; Lead/Batch không mở hoặc sửa.

## Thao tác/kết quả

| Bước | OBSERVED | Ảnh |
|---|---|---|
| Baseline có gap, chọn riêng lỗ2 | Contour dashed green, label2 magenta | [08](../../../debug_output/gp05-clear-repeat-success-20261120/08-hole2-selected.png) |
| Clear lần đầu | Command: Clear microjoint; gap được gỡ, không Cancel/dialog | [10](../../../debug_output/gp05-clear-repeat-success-20261120/10-first-clear.png) |
| Clear lần hai, cùng selection | Command: Clear microjoint → Cancel; contour/selection giữ nguyên, không warning/dialog | [12](../../../debug_output/gp05-clear-repeat-success-20261120/12-second-clear.png) |
| Một actual Undo ngay sau lần hai | Undo: Clear microjoint; quay về gap trước Clear lần đầu | [13](../../../debug_output/gp05-clear-repeat-success-20261120/13-undo-probe.png) |
| Esc chỉ bỏ selection | Gap khôi phục được nhìn rõ trên solid contour | [14](../../../debug_output/gp05-clear-repeat-success-20261120/14-undo-gap-solid.png) |
| Undo cleanup placement | Undo: Manual microjoint; contour kín như baseline | [15](../../../debug_output/gp05-clear-repeat-success-20261120/15-cleanup.png) |

Giữa hai Clear chỉ có quan sát/log và mở menu Clear; không đổi selection,
không đặt lại gap hoặc chạy command geometry khác. Actual Undo khôi phục gap,
không cần một Undo trung gian cho lần Clear thứ hai. Điều này xác minh bounded
**second Clear không thêm undoable history entry**; không dùng riêng tên nút AX
làm bằng chứng. Khác ca no-microjoint ngay từ đầu: ca này có successful Clear
ở đầu history. Không suy rộng sang mọi Clear command, Batch/nest/checked part.

## QA/cleanup

17app PNGs đã mở,12successful guarded fallback receipts(8click/2Escape/2popup),
native4scroll; zero app-input errors/refused/unknown/replays. Native capture
UNVERIFIED kế thừa/no retry/reset; inventory/AX/scroll hoạt động, doctorPASS.
Entry log là prefix final; delta7 dòng khớp trong index.9zero green-mask
comparisons: first→secondClear, selectedbefore→Undo, solid gap-corebefore→Undo,
baseline→cleanup và lỗ3 control qua5state. FirstClear có14 green-pixel changes
ở gap khi selected; solidbefore→Undo có6 differences tại[860,318,863,320] ở red
pick marker. Gap creation40 và cleanup34; wholeviewport01→17 có58 differences
tại[863,230,880,259] quanh cursor. Giữ mọi sai khác trong analysis; không claim
whole-image/hidden geometry/metadata/cache/NC/disk equality.
[Analysis](../../../debug_output/gp05-clear-repeat-success-20261120/EVIDENCE-ANALYSIS.json).

Own2geometry edits đãUndo13/15; Manual2/OFF không đổi, Batch/Lead untouched.
Final17wholepart/no selection/modal/checksOFF/Results empty; không input sau17.
History khác entry; không Undo Add from file. Final inventory xác nhận userTubeKit
23776 giữ cho khảo sát tiếp, preexistingR51PID22856 untouched; không tạo/đóng
process. Không Save/Export/import/xóa file/sửa product/helper/SDK/OCCT/approval.
Production build/tests **NOT_RUN**; chỉ evidence/document QA:
`debug_output/gp05-clear-repeat-success-20261120/CLEAR-REPEAT-SUCCESS-QA.json`.

## Remaining/câu hỏi kế tiếp

Immediate repeat sau successful Clear trên selected planarhole đã RECORDED_BOUNDED.
Checked-part/multiselect/nest/source-sharing/other processes/Batch/end/pseudo/
first-slot/end-start/cache/NC/SaveOpen cònOPEN. PROPOSED tiếp: checkbox partON,
không chọn contour trong viewport nhưng có gap → Clear, kiểm result/Undo.
Chưa chạy. FullGP-05/12PARTIAL; không mở phase implementation/algorithm.
