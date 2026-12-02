# GP-08 — resume integrity check,19-Nov2026

User yêu cầu tiếp tục surface OFF/ON rồi Square hole flycut. **LIVE INPUT
BLOCKED / no new Flycut behavior result**. Đây là kiểm tra recovery mới,
không thay thế [58-image branch report](GP-08-branches-20261119.md).

- Fresh Sky inventory: TubeKit mainHWND17040800; process query vẫn PID25416.
  Exact-app fallback pins `C:/RayToolSoftWare/TubeKit/TubeKit.exe`.
- [01 actual baseline](../../../debug_output/gp08-surface-square-20261119/01-resume.png)
  và [sidecar](../../../debug_output/gp08-surface-square-20261119/01-resume.png.json)
  đã mở: empty workspace/no parts/results/modal. Rect[-8,-8,1374,736],
  PNG1382×744, edge clipped. No visual-fidelity claim.
- [Fresh nativeAX](../../../debug_output/gp08-surface-square-20261119/AX-integrity.txt)
  báo target higher Windows integrity than Computer Use helper.
- Một native `Alt_L+F4` để đóng agent-created empty instance; API returned,
  nhưng fresh inventory/process query vẫn25416/main17040800.
  [Action record](../../../debug_output/gp08-surface-square-20261119/NATIVE-ACTIONS.json).
  [02 after-frame](../../../debug_output/gp08-surface-square-20261119/02-after-close-request.png)
  /[sidecar](../../../debug_output/gp08-surface-square-20261119/02-after-close-request.png.json)
  đã mở, vẫn workspace trống. Close **không được xác minh thành công**.
  Không lặp input, launch duplicate, force kill hoặc đổi security.
- SHA256 fixtures two-face `d5702a1960179183333eba2d3aaa683c9cf4fa4d3e689c6525366e764a6e590a`
  và Square `f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`
  rechecked, giữ nguyên. Chỉ đọc lại manual45–46 text; không thêm manual-image
  coverage ở resume check này. Hai fixture đã có definition/checkshape evidence.
- Đã nhờ user bấmX đóng empty TubeKit và không mở lại shortcut. Yêu cầu mới
  “tiếp tục task” không được diễn giải thành bằng chứng app đã đóng.

Next: fresh inventory xác nhận25416 đã thoát; exactEXE/correct working directory
launch normal integrity; qualify/import two-faceZ/select16; clean OFF/ON pair
fixed0.001/50/X/segmentOFF200. Sau đó Square sharp12×20 importZ/form/Cancel/
reopen/Confirm/result/Undo. Không replay các native actions cũ.

No geometry/import/Save/Export/Clear/delete/production/helper/SDK/build/test/
approval change. R51 PID22856 untouched. Agent-created25416 cleanup vẫn OPEN
do integrity boundary; không có process mới. Hai actual PNGs, một native Close
request, zero fallback inputs. Full GP-08 PARTIAL; surfaceON/Square NOT_RUN.
