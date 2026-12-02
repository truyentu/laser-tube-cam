# R54 Verification — Wave 2A

Ngày 2026-11-25. Authority: CODEX-WAVE2A-RUNBOOK / Plan34 spec + plan.

- Trạng thái: **DONE; gate returned `wave_complete: true`**.
- Scope: GP-01…05,07,09,12,13. Flycut, Bridge, Cutoff/Chop và Special còn OPEN ngoài wave này.
- Build side-by-side: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r54.exe`, **9,789,440 bytes**, SHA256 `B30475ABA73021213AF69AA63A14F28DC2E5F1B52F986ABDF1D284B91FD3A1A8`.
- Máy: BUILD_MACHINE_MODE=OFF, XYZA đầu cắt đứng, `|normalLocal.x| < 1e-9`; Max/Min chỉ dịch đường cắt trên mặt ngoài. Tests kiểm normals theo tolerance, không báo max đo chưa có.
- Kiểm chứng: full_windows_cam_ctest **811/811 PASS**, full_windows_core_ctest **451/451 PASS**, python_tools_tests **112/112 PASS**, baseline_verify **15/15 PASS**
- TDD bổ sung tại QA: Clear giữ default Straight3mm phía đối diện, Cancel của 4 dialog không đổi document/revision/Undo, Move nhiều holes cho phép X và mixed Cutoff khóa X; có RED/GREEN logs.

## Visual QA actual r54

Tất cả `m6-pathqa-01..09` có RUN executable hash trùng binary trên, client1366×768 DPR1, `success:true`, exit0. Đã mở client/dialog/menu/OCCT PNG thực tế. Hash/bytes của mọi PNG/JSON cùng baseline manifests/reference PNGs nằm trong [R54-EVIDENCE.json](R54-EVIDENCE.json).

| State | Finding |
| --- | --- |
| `wave2a-comp-extended-dialog` | Compensation 620x444: Round / extended enabled / Max visible; distance unit and Apply/Cancel readable. Plan34-authorized lower Style controls. |
| `wave2a-oblique-max` | Oblique Max: green union boundary and white original; path-only display exposes both without solid highlight. |
| `wave2a-oblique-min` | Oblique Min: green intersection lens and white original; path-only display exposes both without solid highlight. |
| `wave2a-picked-start-overcut` | StartPick: readable instruction and Finish; committed white start marker, Overcut 3 mm. Path-only display. |
| `wave2a-picked-microjoint` | MicrojointPick: Width / mm / Auto move start / Finish; small orange gap on selected contour, confirmed in diagnostic detail crop. Path-only display. |
| `wave2a-lead-menu` | Lead popup: four entries in required order, body/caret contract tested via defaultAction menu. |
| `wave2a-clear-menu` | Clear popup: eight independent entries in required order; selective clear/idempotence tested. |
| `wave2a-move-dialog` | Move 380x230: reopened fields 0/0; Confirm/Cancel visible, X enabled for hole; prior (+12,-3) committed, green shifted hole beside white original. |
| `wave2a-angle-outside-lead` | Angle outside lead: exterior red lead extensions visible; green open contour has no free-tip shortcut. Path-only display. |

B07 ribbon 12 controls/groups/columns, library/current context, layer strip, playback và Results/Log giữ hierarchy. B03 frames được kiểm scoped với các delta được Plan34 yêu cầu (Round/Extended, picked strip, process popup/dialog). Full schematic geometry là **CONTEXT_MISMATCH**; không dùng nó để claim native parity. Font/raster/icon tương đương là **ACCEPTED_COSMETIC** theo chốt user2026-11-12.

Các state path-only 02/03/04/05/08/09 dùng production display toggle ẩn solid để thấy green cut / white raw reference / orange gap / red lead; không đổi geometry/normal hoặc mặc định app. Ảnh solid gốc `m6-finalqa-*` giữ nguyên, là evidence binary cũ 2DCD78E9, không phải final binary.

Guarded desktop `desktop-r54-pathqa.png` có hash executable khớp, foreground/occlusion guards PASS; ảnh **[1382, 744]** là native window, khác normalized client captures. Capture-only desktop không chứng minh tương tác native cho mọi workflow.

## Behavior, persistence và bảo toàn

G3Wave2A kiểm 3 chu kỳ Save/Open cùng G4 export. Geometry tests kiểm actual STEP inner-loop Max/Min + kerf và miter radial envelope; gates chạy lại toàn bộ. `g3-g4-receipt.log` là receipt targeted trước đó; full gate hiện tại xác minh lại tests này.

15 selected baseline manifests/reference bytes và B02 StandardPartDialog.cpp/.h được hash; không sửa approved packages. Binary lịch sử:
- `laser-tube-cam-ui-r51.exe`: 8,371,200 bytes, SHA256 `C07C9F45B4C61289CFA91C4C0ABDD097DC7F047DA86586A4C61049113B169947`.
- `laser-tube-cam-ui-pc-r01.exe`: 8,505,344 bytes, SHA256 `7B50B7E49A5A91BA81213C66B1A2990C3369AFF692FE8C824AA4337551BE2317`.
- `laser-tube-cam-ui-r52.exe`: 8,679,936 bytes, SHA256 `2B6B64A4F61CF371A8D36540400D35D89C28BC8E14851825C112CA82A5485ED5`.
- `laser-tube-cam-ui-r53.exe`: 9,083,904 bytes, SHA256 `A2D258801A11B65002D4581677797A5CE904AD7AB84F15C707EED41B7E8E77EC`.

Process inventory ghi **0** agent Qt/test còn lại; TubeKit user PID13132 giữ nguyên. Không dùng git, không xóa/move file. Hash/byte inventory, gate logs, process receipts và remaining gates: [R54-EVIDENCE.json](R54-EVIDENCE.json).
