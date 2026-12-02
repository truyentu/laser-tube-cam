# GP-08 — Surface pair và Square hole flycut

2026-11-19, Asia/Bangkok. **SURFACE_PAIR_AND_SQUARE_XY_RECORDED_BOUNDED / GP-08_PARTIAL**.
User: tiếp tục sau khi đã đóng instance trống. Scope: kết thúc cặp Arc Surface
OFF/ON và Square core; manual/app behavior, chưa thiết kế thuật toán/producer.

[45 ảnh đã mở + receipts](../behavior-survey/GP-08-SURFACE-SQUARE-OBSERVATIONS-20261119.json) /
[card](../behavior-survey/functions/GP-08-flycut.md) /
[fixtures](../fixtures/GP-08-two-faces-and-square-r0.md) /
[QA](../../../debug_output/gp08-surface-square-20261119/SURFACE-SQUARE-QA.json).
Run directory: `debug_output/gp08-surface-square-20261119/`. Images01/02 và
`QA.json` cũ chỉ thuộc recovery trước đó; không tính vào45 ảnh behavior lần này.

## Nguồn và fixture

Manual `docs/raytools/TubeKit.pdf`, SHA256
`25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`.
§2.3.8 physical/printed44–46: TXT và cả3 full-page PNG đã đọc/mở.
MANUAL: Arc nối lỗ tròn theo khoảng cách start points; segment giảm hành trìnhY
dài. Square dùng cho rectangular-hole array trên round/rectangular tube;
Deviation cho phép đoạn gần common line được gom vào đường flycut. Rectangles
có chamfer không hỗ trợ. Surface không được giải thích trong đoạn manual này.

TubeKit2.0.0.53437, exactEXE `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, SHA256
`608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`.
User đóng25416; fresh inventory không còn TubeKit rồi launch trực tiếp với
working directory `C:/RayToolSoftWare/TubeKit`, Hidden/noRunAs →30492/main8063234.
[Launch receipt](../../../debug_output/gp08-surface-square-20261119/RELAUNCH-NORMAL.json).
AX đầy đủ, không còn higher-integrity warning. Không đổi UAC/security/config.

- Two-face STEP SHA256 `d5702a1960179183333eba2d3aaa683c9cf4fa4d3e689c6525366e764a6e590a`:
  80×80/R0/t2/L200,16Ø12 trên hai mặt kề, mỗi mặt2×4/pitch40.
- Square STEP SHA256 `f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`:
  cùng tube,8sharp rectangles12×20,2×4/pitch40 trên một mặt.

Đều chọn Tube extensionZ rõ ràng. Auto của Square chỉ báo Flat steel Width200;
Z preview nhận Rectangular tube Width80×Height80/R0, main xác nhận t2/L200.
ProfileON, Lead-in/out3mm, nested/only-outer-wallOFF là trạng thái import kế thừa,
không phải factory defaults. Source axes không tự bằng UI axes.

## Kết quả OBSERVED

| Ca | Before → thao tác → after | Rollback / giới hạn |
|---|---|---|
|Arc SurfaceOFF|10 chọn16holes, không chọn2ends;12:0.001mm/50mm/X/segmentOFF200/surfaceOFF;13→2groups serial2/3, end18→4|14 Undo khôi phục16contours, end18, không connectors|
|Arc SurfaceON|15 fresh xác nhận baseline;17 cùng settings;18 chỉ bật Surface;19→2groups serial2/3, end4|20 Undo khôi phục16/end18;21 Undo own import→empty|
|Square Cancel|32 chọn8rectangles, ends không chọn;34 form1mm/X/segmentOFF200/surfaceOFF;35 Cancel|8contours/serial2…9/end10 giữ nguyên, không command log mới|
|Square X|37 reopen cùng settings;38 Confirm→một group2, end10→3; cyan connectors và yellow sublabels2_1…2_32 trên8rectangles|39 Undo khôi phục8contours/serial2…9/end10|
|Square Y|41 reopenX;42 chỉ đổiY;43 Confirm→một group2/end3; vị trí group start và thứ tự sublabels khácX|44 Undo khôi phục8contours;45 Undo own import→empty|

So13 với19: cùng2groups và cùng dạng đường nối ở độ phân giải screenshot.
**Fixture này chưa phân biệt được tác dụng Surface**; không kết luận checkbox
không hoạt động, không khẳng định mỗi group thuộc mặt nào. Không xác định exact
native coordinates, laser-on/off, rapid/feed, topology hay thuật toán nội bộ.
Square labels cho thấy cách gom/thứ tự thành phần; không tự coi label là NC order.

Square native form khác manual screenshot: còn X/Y và Surface. AX xác nhận
`Form_FlyCutRectangle`, `inputLength_DisDeviation`, `cb_SortByX/Y`, `cb_Face`,
`cb_SubsectionFly`, Confirm/Cancel; [AX](../../../debug_output/gp08-surface-square-20261119/SQUARE-FORM-AX.json).
1mm là giá trị thấy khi mở lần này, chưa chứng minh factory default hoặc range.
Square segment/surface chưa chạy; không chuyển kết quả Arc sang Square.

## Recovery, input và process accounting

45 actual PNGs03–51 (các số thiếu không có ảnh),43fallback actions:
42mouse-result receipts và1Escape;40after-images,3sent-input after-capture failures.
06 receipt inserted2/2 dù error text cuối chứa “no input sent”; fresh08 xác nhận
import thành công, không replay.25 có Explorer thumbnail occlusion; không dùng
làm input, activate exact main rồi fresh26. Main capture sau Close47 bị modal
che; fresh inventory/AX thấy `Confirm to close?`, không replay Close. Native
modal capture timeout; window-method main capture bị dimension guard từ chối.

51 modal456×195 được chụp bằng **cùng** existing `tubekit_desktop.capture` và
Windows identity/foreground/hit/hash checks; capture-only adapter chọn đúng
untitled79432076/PID30492 vừa do Sky trả về. Không sửa helper/SDK hoặc nới guards.
[Adapter](../../../debug_output/gp08-surface-square-20261119/capture-native-listed-close-modal.py)
không phải công cụ input mới và không được replay bằng HWND cũ.
Ảnh51 đã mở: chỉ `Confirm to close?`, Yes/No, không Save/discard prompt. Đã Undo
toàn bộ4Flycut/2own-import trước đó. Một guarded Yes → receipt inserted2/2,
after-capture báo không còn target; inventory `[]` và process query xác nhận30492
đã exit. Không coi error sau Close là chứng cứ click thất bại.

R51 PID22856/exact executable vẫn mở, untouched. Không còn TubeKit process/window;
không có DRAW/new fixture generation trong run này. Original unsavedR0/R5 mất từ
crash22932 lượt trước vẫn không được restore. Không Save/Export/Clear/delete file.
RenderingOFF dùng để thấy toàn8rectangle;47 đã click restore ở empty scene nhưng
chưa re-open menu xác nhận ON. Arc last committed SurfaceON, Square last committedY;
Undo không chứng minh reset settings, disk persistence không kiểm.

Main frame[-8,-8,1374,736], PNG1382×744, edge-clipped; modal/frame hashes ở index.
DPI/DPR chưa đo. Native screenshot **UNVERIFIED**; native list/AX hoạt động,
authorized Pillow capture/input đã dùng. Không claim visual fidelity/parity.

## Còn lại và bước tiếp theo

GP-08 full **PARTIAL**. Retain: effective Arc start-distance threshold/equality
(39.999/40/40.001 trước đó chưa có transition), segment anchor/boundary; Surface
discriminating fixture; Square Deviation lệch hàng/boundary/chamfer exclusion,
segment/surface; fitting/mixed/subset/curved/no-match/repeat/Redo/Clear/metadata/
scope/cache/disk. Cặp mới không xóa bằng chứng crash/Undo chưa rõ của lượt cũ.

**Next proposed: GP-09 Move core trên flat-face fixture**: manual46 + form,
known-position selected hole, signedX/Y, Cancel/Confirm/Undo; xác định frame
trước seam/curved return pass. Theo roadmap khảo sát hết nhóm trước, không ép
đóng mọi numerical gap của Flycut trước khi chuyển function.
GP-06/07 residuals và PC-06Ctrl/PC-12Deviation giữ nguyên. Không production/Qt/
installed-helper/SDK/build/test/OCCT producer PoC hay approval change.
