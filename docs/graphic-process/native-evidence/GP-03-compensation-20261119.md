# GP-03 — Compensation

2026-11-19, Asia/Bangkok. **AUTO_SHRINK_EXPAND_AND_CORNER_CORES_RECORDED_BOUNDED / GP-03_PARTIAL**.
Khảo sát theo skill Inspire: manual + TubeKit thật, phục vụ nghiên cứu sau này.
[Card](../behavior-survey/functions/GP-03-compensation.md) · [index](../behavior-survey/GP-03-COMPENSATION-OBSERVATIONS-20261119.json) · [checkpoint](../../ui-inspire/CHECKPOINT-GP03-COMPENSATION-20261119.md).

## Nguồn và fixture

- MANUAL §2.3.3, physical/printed37–38: đã đọc text và mở cả hai full PNG.
  [M037](../behavior-survey/evidence/E-GP-M037.md), [M038](../behavior-survey/evidence/E-GP-M038.md).
  Manual `docs/raytools/TubeKit.pdf`, SHA256 `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`; revision UNKNOWN.
- OBSERVED TubeKit2.0.0.53437, `C:/RayToolSoftWare/TubeKit/TubeKit.exe`,
  SHA256 `608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`.
  Không có TubeKit trước launch; agent mở PID24056/main HWND7868030 với đúng working directory.
  LaserTubeCam R51 PID22856 có trước, giữ nguyên.
- Fixture `debug_output/tubekit-b02/fixtures/gp08-square-array-r0-20261119.step`,153493bytes,
  SHA256 `f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`.
  Auto preview04 nhận Flat steel Width200; explicit Tube extension **Z**05 nhận
  rectangular80×80/R0/t2/L200, eight12×20holes/twoends07. ProfileON, lead3mm,
  nested/outerwallOFF; part/library checkboxesOFF, Results empty.
- RenderingOFF09, Serial/Path startingON, HighlightOFF. View menu Top view10
  nhưng log Bottom view11; giữ discrepancy, chưa suy ra hệ trục chung.
  Chỉ hole2 được chọn cho các phép thử lỗ; end10 cho phép thử đầu cắt.
  Zoom26–27 để phân biệt endpoint/midpoint. Các phép bù nonzero đều extendedOFF.
  Companion [GP-04](GP-04-extended-20261119.md) là nguồn riêng về Max/Min/oblique-wall.

## Ý nghĩa và form

MANUAL: bù thường bằng nửa kerf; Auto judge thu holes/mở rộng cutoffs.
White là original/reference, green là compensated path. Nên bù trước nesting;
bù trên Result có thể thay đổi khoảng cách hoặc làm đường chồng nhau.
Đây là hướng dẫn manual, chưa phải thử nghiệm nesting trong lượt này.

OBSERVED form13,406×390: Compensation0mm, All graphic, cutoffON/holeON,
Auto judge, Corner processing90°, Allow extended styleON/Max cutting.
Đây là **entry session values**, chưa chứng minh factory defaults.
Selected/All và hai role filters hiển thị độc lập. ExtendedOFF19 làm Max/Min
disabled. Corner menu55 có90° và Round corner. Nonzero range/step chưa khảo sát.

## Before/after trên TubeKit

| Ca | Kết quả OBSERVED | Ảnh thực tế |
|---|---|---|
| Sửa0→2mm rồi Cancel | Không Compensate log; reopen vẫn0mm |13–17|
| Selected hole2; Auto2mm/90°/extendedOFF | White original, green inset; đo width8mm; Undo về width12mm |20–22,28–34|
| Shrink2mm cùng hole | Inset nhìn khớp Auto2 tại cùng zoom; Undo khôi phục |36–40|
| Expand2mm/90° | Green ngoài white; đo width16mm; góc nhọn; Undo/Redo/reUndo |43–51|
| Expand2mm/Round corner | Green có góc bo khác rõ ca90°45; Undo khôi phục |54–59|
| Auto2mm trên end10 | Green phía ngoài white; native length200→202mm; Undo về200mm |61–69|
| Khôi phục0/All/Auto/90°/extendedON/Max rồi Confirm | Không thấy đổi geometry; vẫn log Compensate/Complete và Undo được |70–75|
| Reopen sau Undo ca0 | Vẫn0/All/bothfiltersON/Auto/90°/extendedON/Max |76–77|

Số đo native endpoint snaps, mm, U-axis−180°:

| Trạng thái hole2 | Start(X,Y,Z) | End(X,Y,Z) | Interval/ΔX |
|---|---|---|---|
| Baseline sau Auto Undo |(14,50,−40)|(26,50,−40)|12mm|
| Auto2mm |(16,48,−40)|(24,48,−40)|8mm|
| Expand2mm/90° |(12,52,−40)|(28,52,−40)|16mm|

[Baseline AX](../../../debug_output/gp03-compensation-20261119/BASELINE-WIDTH-AX.json),
[Auto AX](../../../debug_output/gp03-compensation-20261119/AUTO-WIDTH-ZOOM-AX.json),
[Expand AX](../../../debug_output/gp03-compensation-20261119/EXPAND-WIDTH-AX.json).
Với ca này, hai cạnh X dịch vào/ra mỗi bên2mm, tâm theo X vẫn20mm.
Đây là phép đo chiều rộng, **không phải phép đo đầy đủ8×16 hoặc16×24**.
Chiều cao, Shrink numeric, bán kính/tangency của Round và tọa độ end contour
chưa đo độc lập. Length202 là native displayed part length, không phải phép
đo3D khoảng cách hai end contours.

**Giới hạn phép đo đầu:**23–25 đo(16,32,−40)→(20,32,−40), interval4mm.
Điểm thứ hai là midpoint, không phải toàn chiều rộng. Chỉ phép đo zoomed30
mới xác lập width8. Không dùng4mm làm compensation output width.

Other contours giữ nguyên vị trí/marks ở mức ảnh; chưa đo độc lập hoặc
kiểm metadata nên chưa khẳng định toàn bộ scope/source-sharing.

## Commit, session, rollback

Confirm đóng dialog, log Compensate/Complete. Shrink/Expand/2mm/Selected được
nhớ qua reopen sau Undo36/42/54/63; Cancel không commit0→2. Form entry đã
khôi phục và **reopen sau Undo76 xác nhận**. Save/Open hoặc next-launch chưa kiểm.

[Final native log](../../../debug_output/gp03-compensation-20261119/FINAL-LOG-AX.json):
6Compensate Confirms (Auto hole/Shrink/Expand/Round/Auto end/restored0),
7CompensateUndos/1Redo,4Measure calls,1Import/1ImportUndo. Mọi Compensate và
import thử đã Undo;80 workspace trống/Can't Undo. RenderingON79, Serial/
Path startingON và HighlightOFF giữ entry state. Không Save/Export/Clear/delete.

Normal AltF4→81 “Confirm to close?”; source81 hết freshness nên helper từ chối
**trước input**, không có receipt. Fresh inventory/capture83 rồi Yes một lần,
inserted2/2. Aftercapture không còn main, không có84PNG; **không replay**.
[Windows](../../../debug_output/gp03-compensation-20261119/FINAL-WINDOWS.json) và
[processes](../../../debug_output/gp03-compensation-20261119/FINAL-PROCESSES.json)
xác minh24056 đã thoát/không TubeKit hoặc DRAW; R51 PID22856 giữ nguyên.
Không có Save/unsaved-data prompt. R0/R5 mất trong crashPID22932 trước đây vẫn
chưa được phục hồi; lượt này không thay đổi kết luận đó.

## Evidence và tool boundary

**82actual app PNGs**, không derived; tất cả đã mở (01–51 có provenance từ
continuation,52–81/83 mở sau resume). Manual37–38 text/full images đã xem.
**71fallback receipts**:65click/6popup-click,70after-images,1sent-aftercapture
failure do close thành công. Thêm1pre-input stale refusal không có receipt.
Một lỗi shell dùng sai Python path trước58 không chạy helper/input; đã sửa path.
Không đổi helper; chỉ adapter capture-only của modal, fixed runPID24056.

Native capture kế thừaGP04 **UNVERIFIED**, không thử capture/reset mới.
Native list/AX,3successful set_value,2scroll và AltF4 hoạt động. Undefined-state
và stale AX/activation calls trước continuation được xử lý bằng fresh inventory,
không dùng lại index/window cũ. Foreground Pillow1382×744 main edge-clipped;
form406×390/close456×195. DPI/DPR/client/monitor chưa đo riêng. Fallback không
chứng minh native capture hoặc UI fidelity parity.

## Phần còn mở và bước tiếp theo

Core Auto/Shrink/Expand/90°/Round, Cancel/session/Undo và ExpandRedo đã ghi nhận
trong phạm vi fixture. **Full GP-03 PARTIAL**:

- Independent height/Shrink/circle/end coordinates; exact Round radius/tangency/topology.
- Nonzero All/filter/multiselect/checked/nest/source-sharing; open/curved/seam/other faces.
- Range/negative/large/collapse/self-intersection; replacement versus accumulation.
- Clear compensation; lead/start/normal/process ownership/cache/provenance/SaveOpen.
- Composition với GP-04 extended style trên thành xiên/cong.

**Next proposed M2: GP-05 — Microjoint**, bắt đầu manual pick/physical width,
kế thừa T01 Count/Interval. Giữ toàn bộ residualGP/PC; chưa mở algorithm/OCCT
PoC/TDD/code. Không thay đổi Qt capability/producer/SDK/build/production tests
hoặc approvals. [Evidence QA](../../../debug_output/gp03-compensation-20261119/COMPENSATION-QA.json)
chỉ kiểm tính nhất quán tài liệu/evidence.
