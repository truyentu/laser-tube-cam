# Qt R09 — Settings/Layers plan18

Đã sửa trực tiếp cùng Qt project. **NEEDS_CHANGES**; final-hash desktop QA
**NOT_RUN**; toàn workspace **CONTEXT_MISMATCH**; full V1/engine **OPEN**.
[Review](REVIEW.html) · [manifest](EVIDENCE.json) ·
[coverage](../../plans/qt-cam/settings-layers-v1-coverage.md).

Authority: registry chọn `TK-LAYERS-008-SL-R02-P1`, baseline manifest SHA256
`2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Candidate `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r09.exe`,
Debug/MachineOFF, SHA256
`966f849e15bcd051d690d8aa25ddccd64653400f702e6096ce9916b625f99359`.
R09 chỉ là tên output mới của target `laser-tube-cam-ui`; source vẫn `src/ui/`.

## Thay đổi đã xác minh

- Sửa nền field surface/viewport của scroll container về `#f8fafb`; giữ font
  family/size/weight của từng control và khôi phục raster strategy của dialog.
  Diagnostics xác nhận strategy2176/hint2, thay strategy1/hint0 bị reset ở R08.
- Role badge được fit theo text rồi lưu vào anchor layout; Intent có badge80px
  thay thanh211px, giữ right anchor khi scrollbar chiếm15px. Đã xem cả L1/L2/L8.
- Real scrollbar/field narrowing và stale impact suffix của R08 được giữ lại;
  Suggestions/Intent hiện `— will be stale`, cùng2affectedparts/3results/1locked.
- Sửa lifetime bug mới từ R08: modelReset khi QTableWidget bị hủy gọi vào
  NestingResultsWidget đã hết derived lifetime. Ngắt model callbacks trong
  destructor trước QWidget child teardown. Test actual populate/clear/repopulate/
  destroy đã RED với đúng Qt assertion, sau sửa GREEN. Không tăng timeout.
- Thêm fixed-r09 selector cho GDI helper; giữ default r02 và toàn bộ snapshot/
  identity/foreground/hit/freshness/one-attempt guards. Không thêm launch/typing API.

[Build](../../../debug_output/qt-sl-fidelity-r09-20261112/build-r09-fixed.log) exit0;
[60/60 scoped CTests](../../../debug_output/qt-sl-fidelity-r09-20261112/ctest-r09-final.log)
PASS, gồm actual Results teardown regression;
[37/37 helper tests](../../../debug_output/qt-sl-fidelity-r09-20261112/helper-GREEN.log)
PASS sau test r09 isolation RED. Scope CTest là LayerUi/LayerAssign/ProjectLayers/
PipelineState/SelectionManager/TubeInfoFormat; không gộp old68test hoặc ImportOptions.

## Visual inspection và giới hạn

Đã mở14native-size R02/Qt pairs,14original actual full clients1366×768/DPR1 và
1OCCT framebuffer.11dialog crops dùng actual dialog bounds để trích đúng vùng
trong exact approved PNG; originals giữ nguyên và đều có link/hash. Không mask
controls, sửa reference hoặc dùng pixel tolerance để cấp PASS.

| Finding | Kết quả R09 |
| --- | --- |
| R08 regression: nền/font/badge | Đã sửa và nhìn thấy ở editor/metadata/invalid/suggestions/intent/engrave/result. Nền đúng màu, badge vừa text, không còn chữ nặng do scroll stylesheet. |
| F02 Intent scrollbar | Real native bar và scroll ownership đã có; field viewport729px so với744px ở state không scroll, content506px/viewport503px. Catalogue/footer cố định; existing scroll/Cancel test PASS. Không còn missing-control finding. Fine edges thuộc F01/F05. |
| F03 empty Results | “No nesting results” và7empty column widths đã có trong actual final-hash empty pair. Small glyph/rounding residual vẫn thuộc F05; không cấp whole-region visual PASS. |
| F04 stale impact copy | Suggestions/Intent count line đã có suffix đúng reference. Capability warning vẫn phản ánh engine chưa được xác minh. |
| F01 font/edges | Caption/Cancel/Apply/combo glyph raster và một số border vẫn còn residual; strict visual gate FAIL. Không lặp lại36variant font probe cũ hoặc nới tolerance. |
| F05 shell/Library/Results | Hierarchy/thumbnail/demand/Results giữ nguyên; small glyph/check/header/edge residual còn OPEN. Empty identity caption phản ánh empty product context; review fixture caption không tự áp vào normal product. |
| F06 full workspace | Capability-disabled actions, true review/unsaved status và real OCCT backdrop khác HTML demo. Workspace/empty có schematic overlay để audit geometry; stale vẫn là OCCT, không có schematic strip. Toàn màn CONTEXT_MISMATCH. |
| F07 approved flows/dependencies | Import/import-blocked/dirty và production adapters chưa đủ producer. DEP-01…05, full V1 và engine OPEN. |

[Matrix audit](../../../debug_output/qt-sl-fidelity-r09-20261112/MATRIX-AUDIT.json)
xác nhận cùng executable hash, viewport/DPR,sourcefreeze và fixture guard checks.
14runs exit0, khoảng5.6–11.8giây. Đây là app-owned diagnostic, không phải desktop
input hay solver output. `scene=schematic` trong RUN là requested environment;
chỉ workspace/empty thực sự tạo overlay. Raw `layout.reviewContext.scene` ở các
state khác mô tả request quá rộng; manifest/audit phân loại actual scene riêng.

## Timeout và provenance

[Diagnosis](../../../debug_output/qt-sl-fidelity-r09-20261112/DIAGNOSIS.md),
[actual Debug assertion PNG](../../../debug_output/qt-sl-fidelity-r09-20261112/runtime-assert.png)
và [RED](../../../debug_output/qt-sl-fidelity-r09-20261112/results-RED.log)
chứng minh app-owned timeout do lifetime assertion sau `app.exec` đã return.
Final14runs thoát exit0 sau sửa. Lỗi native Computer Use screenshot lịch sử vẫn
**NOT_FIXED/not retested**; đây là hai vấn đề khác nhau.

R08 report cũ nói3images cùng final hash là không chính xác: suggestions thuộc
intermediate2d0da35…, final7a87bfa… chỉ có Intent/empty đã ghi trước timeout.
`ctest-final.log` cũ là checkpoint copy nhầm; actual tests ở `ctest-r08-final.log`.
Không sửa historical bytes để che sai provenance.

**Sự cố build:** lệnh build bắt đầu trước khi configure đổi output hoàn tất và đã
ghi đè R08 executable bằng diagnostic bytes `af8d2255…`. Original R08
`7a87bfa…` không còn tại đường dẫn đó, không tìm được bản backup. Ảnh/log/manifests
R08 còn nguyên; không dùng executable hiện tại để xác minh lại old hash. Xem
[incident](../../../debug_output/qt-sl-fidelity-r09-20261112/BUILD-INCIDENT.json).
R02/R06/R07 binaries và selected R02 baseline hash không đổi. R09 build sau đó
đã chờ configure, kiểm vcxproj TargetName và dùng sibling output chính xác.

## Desktop và bước tiếp theo

Native inventory không có Qt. Hai lần `sky.launch_app` exact R09 bị từ chối,
gồm lần thử lại sau khi user nhắc rõ việc tự mở app:
**“Computer Use was not approved to use laser-tube-cam-ui-r09”**.
[Receipt](../../../debug_output/qt-sl-fidelity-r09-20261112/DESKTOP-LAUNCH.json).
[Retry receipt](../../../debug_output/qt-sl-fidelity-r09-20261112/NATIVE-LAUNCH-RETRY.json).
Tool không trả thêm lý do. Đây không phải thiếu authorization của user.
Fresh fixed-r09 GDI list trả[]; final-hash desktop0inputs/0QAimages. Assertion
PNG trước fix chỉ là diagnostics, không phải final-binary behavior evidence.
Không launch interactive qua shell/tool khác để vượt từ chối. User đã hỏi lý do
phải mở giúp; đã giải thích tool refusal riêng với tự chạy diagnostic subprocess.

Khi có exact R09 window qua route được phép: fresh list/capture/view bằng GDI,
QA8layers/protected roles/Cancel, Librarychecks/Selectall, AssignSelected0/1/All/
filter/8targets/no-op/pendingCancel/Apply/Craftrevision trên hash cuối. Text entry
và actual stale/locked/multipart result flows vẫn cần khả năng/capability phù hợp;
không tự nâng thành PASS từ fixture. R07 desktop evidence giữ nguyên giá trị cho
R07, không chuyển sang R09. Sau đó tiếp tục các residual được định vị ở F01/F05.

Không có agents,commit/worktree,delete/move/cleanup hoặc Windows/security/provider/
credentials/hardware changes. Reports/advancedCraft/persistence/fullCamProject
không được mở rộng vào milestone này. Review delivery không phải implementation
acceptance; registry approval không thay đổi.
