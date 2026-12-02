# GP-05/GP-12 — Clear microjoint trên nhiều contour được chọn

2026-11-20, Asia/Bangkok. **MULTISELECT_CLEAR_TWO_TARGETS_SINGLE_UNDO_RECORDED_BOUNDED**.
**Một Clear gỡ gap của hai contour được chọn; một Undo khôi phục cả hai.
Gap của contour thứ ba không được chọn được giữ nguyên.** FullGP-05/GP-12 **PARTIAL**.

[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-CLEAR-MULTISELECT-OBSERVATIONS-20261120.json) · [Checkpoint](../../ui-inspire/CHECKPOINT-GP05-CLEAR-MULTISELECT-20261120.md).
Index SHA256 `0b6e16e62efa5223361639af3774c0b64c35b6e63aab4dd3848082bf3e69ef9e`.

## Nguồn và context

MANUAL §2.3.5 physical/printed40: Clear microjoint của graphic/part được chọn;
§2.3.12 trang48: gỡ loại process chỉ định. Đã đọc text và mở hai full-page PNG.
Manual không mô tả chi tiết multiselect/Undo grouping; kết quả dưới đây là
**OBSERVED**, không phải suy luận thuật toán. Manual/app/fixture hashes kiểm
trong index; edition/build matchUNKNOWN; About không mở lại.

Reused TubeKitPID23776/mainHWND8064638/EmpowerTubekit,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, rect[20,0,1384,726]/PNG1364×726;
DPI chưa đo lại. Rectangular80×80/R0/t2/L200/eight12×20holes/twoends; không import.
Native inventory/AX/scroll hoạt động; captureUNVERIFIED kế thừa/no retry/reset;
Pillow fallback được ủy quyền, doctorPASS. R51PID22856 preexisting/untouched.

## Thao tác và kết quả

| Bước | OBSERVED | Ảnh |
|---|---|---|
| Chuẩn bị | Form2mm/auto-startOFF giữ nguyên; đặt một gap ở cạnh đáy mỗi lỗ4/5/7; Esc | [03 form](../../../debug_output/gp05-clear-multiselect-20261120/03-form.png), [08 three gaps](../../../debug_output/gp05-clear-multiselect-20261120/08-three-gaps.png) |
| Qualify selection | Click thường chọn4; heldCtrl-click5 chỉ còn5; Shift-click4 thêm4. Chỉ4/5 dashed green/magenta,7 solid/white; checkboxOFF | [09](../../../debug_output/gp05-clear-multiselect-20261120/09-select4.png), [10 only5](../../../debug_output/gp05-clear-multiselect-20261120/10-select45.png), [11 both](../../../debug_output/gp05-clear-multiselect-20261120/11-shift-select45.png) |
| Một Clear microjoint | Gỡ gap trên4/5;7 giữ gap. Command: Clear microjoint, không Cancel/warning/dialog | [13](../../../debug_output/gp05-clear-multiselect-20261120/13-clear-selected45.png) |
| Esc bỏ selection | Hai contour4/5 đã kín,7 vẫn hở | [14](../../../debug_output/gp05-clear-multiselect-20261120/14-clear-solid.png) |
| Một actual Undo | Undo: Clear microjoint; cả hai gap4/5 trở lại,7 không đổi | [15](../../../debug_output/gp05-clear-multiselect-20261120/15-undo-clear.png) |
| Cleanup | Ba Undo tiếp theo gỡ placement7/5/4 riêng; framing restored | [18](../../../debug_output/gp05-clear-multiselect-20261120/18-cleanup.png), [19 final](../../../debug_output/gp05-clear-multiselect-20261120/19-final.png) |

Ảnh10 có tên file select45 nhưng thực tế chỉ5 selected; không dùng filename
để xác định state. Chỉ sau11 mới đủ hai target và mới chạy Clear. Ctrl/Shift
là kết quả gesture ở context này, không khái quát thành rule cho mọi mode.
Esc14 không chạy geometry command. ActualUndo15 và hình gap khôi phục chứng
minh one-command rollback cho cả hai target; không dựa riêng nhãn Undo AX.
2mm là thông số form, không có endpoint metrology mới. Batch/Lead không sửa.

## QA và khôi phục

19app PNGs đã mở;16guarded fallback receipts đều thành công:11click/2Escape/
1popup/1heldCtrl/1Shift. HeldCtrl xác nhận DOWN và KEY_AND_BUTTON_UP; Shift packet
4events đủ. Native2scroll(−240/+240 cùng anchor860,300). Không lỗi input/replay,
không sửa helper/security. Entry log là prefix final; delta7 dòng lưu trong index.

12zero green-mask comparisons gồm target4/5 closed-afterClear so với baseline,
gap-afterUndo so với before, control7 qua4states, ba contour saucleanup và
zoomed viewport02→18. Selected11→13 có8/10green-pixel changes tại gap4/5.
Entry01→final19 khác97green pixels ở[853,300,880,318], vùng cursor/blue halo.
Giữ sai khác trong [analysis](../../../debug_output/gp05-clear-multiselect-20261120/EVIDENCE-ANALYSIS.json);
không claim full-image/hidden geometry/metadata/cache/NC/disk equality.

Own4geometry edits đãUndo15/16/17/18. Manual2/OFF giữ nguyên; Batch/Lead untouched.
Final19wholepart/no selection/modal/checksOFF/Results empty, no input afterward.
History khác entry, next Undo Add from file — không chạy. Final process/window
inventory xác nhận userTubeKit23776 giữ cho khảo sát tiếp/R51PID22856 untouched;
không tạo/đóng process. Không Save/Export/import/xóa file/sửa product/helper/SDK/
OCCT/approval. Production build/tests **NOT_RUN**; evidence/document QA:
`debug_output/gp05-clear-multiselect-20261120/CLEAR-MULTISELECT-QA.json`.

## Remaining

Multiselect subset/current single part/same face/manual2/OFF đãRECORDED_BOUNDED.
Mixed checkbox+canvas/multiple checked parts/nest/source-sharing/other process
types/Batch/end/pseudo/first-slot/end-start/cache/NC/SaveOpen cònOPEN.
Không mở phase algorithm/implementation.
PROPOSED next: GP-12 Clear compensation on a contour carrying Compensation and Microjoint; inspect what is removed/retained/remapped and actual Undo. Not run.
