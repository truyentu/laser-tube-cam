# PC-11 — xác minh fixture R0 nhập từ STEP

**Subsequent live-state boundary:** [control/preparation attempt](PC-11-R0-control-R5-prep-20261118.md)
records user PID19852 exiting before command; recovery app startup exception,
then clean close. The recognition below remains valid historical evidence;
scratch-retained statements describe that earlier observation, not current app.

Ngày: 2026-11-18, Asia/Bangkok. **FIXTURE_RECOGNITION_RECORDED**.
Phạm vi: xác minh một bản nhập mới trong TubeKit; chưa chạy Quick set special
toolpath. PC-11-G01 paired eligibility vẫn **OPEN / 0 command submissions**.

## Nguồn và điều kiện import

- File: [pc10-narrow-wide.step](../../../debug_output/tubekit-b02/fixtures/pc10-narrow-wide.step).
  SHA256 `AB7D4B02D44840E47D48FE0B80AFF9ABCC804FC1E181C1E1ECFB9BFCED18F1E8`,
  đã kiểm lại với [fixture-source.json](../../../debug_output/pc11-r0-step-qualification-20261118/fixture-source.json).
- [Định nghĩa PC-10](../fixtures/PC-10-narrow-hole-fixture.md): nominal hollow
  80×80×200 mm, source long axis +X, hai lỗ hẹp trên cùng mặt. Đây là bản nhập
  mới từ STEP gốc; không dùng retained Part đã qua Replace as line.
- App thật: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852, main HWND134390.
  Bản/build chưa kiểm lại; không suy ra thuật toán hoặc topology từ tên profile.
- **OBSERVED:** Tube extension **Auto** preview `Flat steel Width200` (05).
  Đổi sang **X** preview `Rectangular tube Width80 X Height80 X R0` (06).
  Profile ON; lead-in/out hiển thị3 mm; Nested hole recognition và Only recognize
  the outer wall OFF; Identify marking layer ON. Đây là trạng thái import đã
  quan sát, không phải cấu hình target được phê duyệt.

## Chuỗi bằng chứng app

Raw evidence: [pc11-r0-step-qualification-20261118](../../../debug_output/pc11-r0-step-qualification-20261118/).
Đã mở thực sự **7 PNG**, 02–08; có5 guarded receipts nối02→07. Không replay
input trong lượt xác nhận sau handoff; ảnh08 là capture mới, read-only.

| Ảnh | Quan sát thực tế |
|---|---|
| [02](../../../debug_output/pc11-r0-step-qualification-20261118/02-baseline-recovered.png) | Original Circle D100/L302/X1 nest; ba result, result thứ hai active, result đầu locked; checks OFF; nhóm R0 có3 Part |
| [03](../../../debug_output/pc11-r0-step-qualification-20261118/03-add-menu.png) | Add menu, chọn Add from file |
| [04](../../../debug_output/pc11-r0-step-qualification-20261118/04-open-dialog.png) | Open tại fixture directory; file pc10-narrow-wide.step nhìn thấy |
| [05](../../../debug_output/pc11-r0-step-qualification-20261118/05-step-auto-preview.png) | Chọn file; Auto preview sai loại mong muốn: Flat steel Width200 |
| [06](../../../debug_output/pc11-r0-step-qualification-20261118/06-step-X-preview.png) | X được chọn; preview nhận Rectangular tube Width80 X Height80 X R0 |
| [07](../../../debug_output/pc11-r0-step-qualification-20261118/07-fresh-import.png) | Open hoàn tất; header nhận Rectangular tube Width80 X Height80 X R0 X Thickness2 X Length200, Unit mm; log Add from file / Complete13:56:55; nhóm R0 tăng3→4 |
| [08](../../../debug_output/pc11-r0-step-qualification-20261118/08-current-confirmation.png) | Fresh confirmation cùng header và bản nhập mới; không modal/menu; chưa có sublabels1_1…1_4 ở near end |

**Kết luận OBSERVED:** TubeKit nhận bản STEP mới là **Rectangular tube
80×80/R0/t2/L200 mm**, khi import theo **X**. Đây là xác minh classification và
displayed dimensions, chưa phải exact BRep/radius measurement hay PC-11 success.
Warning từ wizard90/50/requested0 trong [G01 trước](PC-11-eligibility-20261118.md)
không chứng minh TubeKit từ chối mọi R0. Hai entry paths có outcome khác nhau.

Native AX [08-fresh-accessibility.json](../../../debug_output/pc11-r0-step-qualification-20261118/08-fresh-accessibility.json)
ghi row7 pc10-narrow-wide/80×80×200/check OFF và ba result cũ. RichEdit
document_text trả log cũ, không đủ phần cuối hiện trên PNG; dùng log mới trên
ảnh07/08 làm bằng chứng Complete. Header classification là **image evidence**.

## Trạng thái cuối và side effects

Ảnh08 tại **2026-11-18T13:59:47.664+07:00**, SHA256
`2C7764F4CE9DE5DA1C2A788FB6DA70C5919EF0550C07062752AAF1462E640477`.
Pillow.ImageGrab.screen,1364×726; window rect[6,0,1370,726], visible/not minimized.
DPI/DPR/monitor chưa được đo riêng; không claim native capture parity.

- Current Part là bản nhập mới, row7/mục thứ tư trong nhóm R0, chữ đỏ;
  row4/row5 có cùng tên là các bản cũ. Header, current và checkbox khác nhau.
  Near end có label1, far end4; chưa viewport-select near end cho PC-11.
- **Một scratch import còn trong session, chưa Undo và chưa Save/Export.** Giữ
  lại có chủ đích để dùng ở bước khảo sát kế tiếp. Không claim scene đã restore.
  Nếu cleanup sau này: chỉ reverse exact Add from file đã xác minh, không Undo
  sang older user Contour vector edit. Phải quan sát history/context mới trước.
- Ba result cũ vẫn hiện, result đầu locked/checks OFF. Việc các rows còn đó
  không chứng minh cache/metadata/CAM hay original geometry byte-identical.
- Import cuối dùng X; chưa reopen kiểm preference persistence. Wizard90/50/R5
  và Auto anti-collision All/head1/1/20 kế thừa checkpoint trước, không mở lại.
- Native inventory/AX hoạt động; native screenshot vẫn UNVERIFIED theo recovery
  trước, không thử lại trong phần xác nhận. Evidence hiện có bắt đầu02; không
  có01 PNG để tính là ảnh đã xem. Capture08 thành công, không input mới.
- [Process-before](../../../debug_output/pc11-r0-step-qualification-20261118/process-before.json)
  và [process-after](../../../debug_output/pc11-r0-step-qualification-20261118/process-after.json):
  user TubeKit19852, LaserTubeCam R51 PID22856 giữ nguyên; R51 không thao tác.
  Không launch/close app; không agent-created app cần đóng.
- Không PC-11 invocation, Undo/Redo, Save/Export, production source/build/test,
  LaserTubeCam QA hoặc hardware action. Qt/producers/approval không thay đổi;
  PC-11 vẫn E1_NATIVE_PARTIAL; Part correction target NOT_REVIEWED.

## Bước tiếp theo đề xuất

1. Fresh list/capture/view, xác nhận đúng bản nhập mới và checks OFF.
2. PC-11-G01 positive control: chọn near end trong viewport, gọi Quick set
   special toolpath đúng một lần; ghi result/log/grouping và Undo nếu mutation.
3. Trước paired R5 comparison, sửa protocol90×50 cũ cho matched dimensions,
   thickness/length/end context với R0 hiện tại80×80/t2/L200. Import versus wizard
   và side features là confounds cần ghi; chưa có paired radius-only conclusion.

Không tự chuyển sang algorithm/code hoặc radius/profile sweep.
Checkpoint: [R0 STEP](../../ui-inspire/CHECKPOINT-PC-R01-E1-PC11-R0-STEP-20261118.md).
[DOC-QA](../../../debug_output/pc11-r0-step-qualification-20261118/DOC-QA.json)
kiểm docs/evidence/protected bytes, không phải native behavior/engine test.
