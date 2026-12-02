# GP-05 — Checkbox part ON, không chọn contour → Clear

2026-11-20, Asia/Bangkok. **CHECKBOX_ONLY_CLEAR_PRESERVES_GAP_NO_HISTORY_RECORDED_BOUNDED**.
**Checkbox part ON không đủ để Clear microjoint áp dụng lên part trong ca này.**
Full **GP-05/GP-12 PARTIAL**.

[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-CLEAR-CHECKED-OBSERVATIONS-20261120.json) · [Checkpoint](../../ui-inspire/CHECKPOINT-GP05-CLEAR-CHECKED-20261120.md).
Index SHA256 `fa5b5c539ea697c46982ad4848742a820e4582bf1472ec5ad1fc6697c02ddf68`.

## Nguồn và context

MANUAL §2.3.5 physical/printed40 nói Clear microjoint của graphic/part được chọn;
§2.3.12 trang48 nói Clear loại process chỉ định. Text và hai full-page PNG đã
đọc/mở lại. Manual không phân biệt checkbox với canvas selection hoặc mô tả
Undo no-op; các kết quả dưới đây là **OBSERVED**. Manual/app/fixture hashes
kiểm trong index; edition/build matchUNKNOWN, About không mở lại.

Tái sử dụng TubeKitPID23776/mainHWND8064638/EmpowerTubekit,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, rect[20,0,1384,726]/PNG1364×726;
DPI chưa đo lại. Fixture80×80/R0/t2/L200/eight12×20holes/twoends, không import.
Entry01 có end1 dashed/magenta kế thừa; Esc07 đã bỏ selection trước ca thử.
Form04 size2mm/auto-startOFF giữ nguyên. Một own pick06 trên cạnh đáy hole2;
hole3 là control không có microjoint. 2mm là giá trị form, không đo endpoints mới.
Batch/Lead không sửa; Results empty.

## Thao tác và kết quả

| Bước | OBSERVED | Ảnh |
|---|---|---|
| Esc sau placement | Có gap trên hole2, không contour selected; checksOFF | [07](../../../debug_output/gp05-clear-checked-20261120/07-gap-no-selection.png) |
| Bật checkbox part | Part và header checksON/AX Checked; contours solid green, labels trắng; gap giữ nguyên | [08](../../../debug_output/gp05-clear-checked-20261120/08-part-checked.png) |
| Zoom out để thấy toàn part | Không dashed/magenta viewport selection; checksON | [10](../../../debug_output/gp05-clear-checked-20261120/10-checked-whole-part.png) |
| Chạy Clear microjoint một lần | Command: Clear microjoint → Cancel; không warning/dialog; gap vẫn còn | [12](../../../debug_output/gp05-clear-checked-20261120/12-checked-clear.png), [14 detail](../../../debug_output/gp05-clear-checked-20261120/14-gap-retained.png) |
| Actual Undo, checks vẫn ON | Undo: Manual microjoint; gap đóng lại | [15](../../../debug_output/gp05-clear-checked-20261120/15-undo-probe.png) |
| Khôi phục checkboxOFF/framing | Không selection/modal, Results empty; own placement đã Undo | [18](../../../debug_output/gp05-clear-checked-20261120/18-final.png) |

Clear không thêm **undoable history entry** trong ca này: actual Undo đi thẳng
tới Manual microjoint, không cần Undo Clear trung gian. Không dựa riêng tên
nút AX/tooltip để kết luận. Checkbox-only khác canvas whole-part selection:
[ca trước](GP-05-clear-part-20261120.md) chọn whole part trong viewport đã Clear
hai gap bằng một command. Không suy rộng sang mọi Clear command hay nest.

## QA và khôi phục

18raw app PNGs, hai manual full PNGs và một derived detail đã mở.9guarded fallback
receipts đều thành công(7click/1Escape/1popup); native8scroll; không input replay.
Native captureUNVERIFIED kế thừa/no attempt/reset. DoctorPASS; helper/security
không đổi. Entry log là prefix final; delta5 dòng khớp command/Clear Cancel/Undo.
Lượt tiếp nối chỉ hoàn tất offline QA/docs; không lặp Clear/Undo trên app.

9zero green-mask comparisons gồm wholepart10→12, gap-core08→14,
baseline03→Undo15/checkboxOFF16 và controlhole3 qua4states. Unmasked target08→14
có **6pixel** tại[860,318,863,320], RGB đỏ[255,0,0]→green; nằm ở mép phải red
pick marker. Vùng gap-core[838,316,857,323] không đổi; raw differences được giữ,
không sửa ảnh hay nâng tolerance. Gap creation40/actualUndo34 pixel changes.
[Derived6×detail](../../../debug_output/gp05-clear-checked-20261120/gap-detail-comparison.png)
chỉ là crop NEAREST từ raw03/08/14/15, không phải capture mới.

Entry01→final18 wholeviewport có134green differences:76 trên end1 từ inherited
dashed/magenta selection sang solid/white sau Esc,58 tại vùng cursor/blue halo.
Targethole2 sauUndo và controlhole3 khớp baseline ở ROIs. Không claim whole-image,
hidden metadata/cache/NC/disk equality hoặc khôi phục selection đầu lượt.
[Analysis](../../../debug_output/gp05-clear-checked-20261120/EVIDENCE-ANALYSIS.json).

Own1geometry edit đãUndo15; checksOFF16; form2/OFF không đổi, Batch/Lead untouched.
Final18wholepart/no selection/modal/Results empty; không input sau18.
History khác entry; next Undo Add from file, không chạy. Final process/window
inventory lưu và process recheck khi QA xác nhận preexistingTubeKit23776 giữ cho
khảo sát tiếp/R51PID22856 untouched; không tạo/đóng process. Không Save/Export/
import/xóa file/sửa product/helper/SDK/OCCT/approval. Production build/tests
**NOT_RUN**; chỉ evidence/document QA:
`debug_output/gp05-clear-checked-20261120/CLEAR-CHECKED-QA.json`.

## Remaining

Checkbox-only/no canvas selection cho microjoint/current single part nay
RECORDED_BOUNDED. Multiselect subset/mixed checkbox+canvas/multiple checked
parts/nest/source-sharing/other processes/Batch/end/pseudo/first-slot/end-start/
cache/NC/SaveOpen cònOPEN. Không mở phase algorithm/implementation.
PROPOSED: multiselect subset Clear — gaps on three holes, select only two; inspect both cleared targets, retained third gap and single Undo. Not run.
