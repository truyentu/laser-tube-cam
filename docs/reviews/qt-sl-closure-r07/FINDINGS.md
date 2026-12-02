# Qt R07 — Settings/Layers plan18

Đã sửa trực tiếp Qt. **NEEDS_CHANGES; M4 desktop QA chưa chạy; full V1 và engine OPEN.**
[Review](REVIEW.html) · [manifest](EVIDENCE.json) · [desktop blocker](DESKTOP.html) ·
[coverage](../../plans/qt-cam/settings-layers-v1-coverage.md).

Authority: registry chọn TK-LAYERS-008-SL-R02-P1, manifest SHA256
`2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Không sửa approved/prepared packages hoặc historical reviews.
Binary Debug/MachineOFF:
`out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r07.exe`, SHA256
`c2f1062ed8381a11832d932a9cd4c6160087fef133b8ebe01a704148a3d77ac7`.

## Thay đổi và verification

- Name/Color/placeholder: sửa QLineEdit inset2px; combo dùng Arial10pt theo browser
  computed Arial13.333px. Giữ native input, control bounds, radio/chevron artwork,
  protected/disabled capability guards. Field text gần exact R02 hơn.
- Context: sửa disclosure triangle và scrollbar marker/handle bounds sau đo pixel.
  Native QToolButton/QScrollBar hit testing, keyboard và accessibility giữ nguyên.
- Empty Library dùng cùng context panel với populated workspace; bỏ nhánh hiển thị
  nhóm nút cũ. No-source messages đúng context, không giữ identity part cũ.
- Core: giới hạn tên1…40Unicode code points sau trim; raw control characters vẫn
  reject. UTF-8 decoder reject overlong forms, invalid leaders, surrogate/out-of-range.
  Invalid later-row transaction giữ nguyên project. Hai test tên và một test empty
  đã RED trước fix; raw logs giữ nguyên.
- Capture-only plain empty được tách khỏi empty editor; result inspection chọn rA
  đúng reference; rB workspace vẫn là supplementary context. Không chạy solver/save.

[Build](../../../debug_output/qt-sl-closure-r07-20261112/candidate01-build.log) exit0;
[68/68 CTests](../../../debug_output/qt-sl-closure-r07-20261112/candidate01-tests.log)
PASS, gồm Unicode/atomic validation, numeric fields/unset0, combined reason union/
per-part dedup, generation/context/busy guards, empty context và existing UI/core
suite. [35/35 helper tests](../../../debug_output/qt-sl-closure-r07-20261112/HELPER-GREEN.log)
PASS sau2RED; fixed r07 selector reject old snapshots/foreign paths, default vẫn r02.
Không sửa product source sau candidate freeze. Đây không phải desktop/engine PASS.

## Visual inspection thực tế

Đã mở18actual full clients1366×768/DPR1,14exact-reference pairs và2individual OCCT
framebuffers.11dialog states giữ hierarchy/catalogue/controls và các inspected
state meanings. Full-state parity chưa đạt. Dialog crops đánh giá riêng với nền;
stale có cùng selected locked rA/A+Bstale/Cfresh nhưng scene/status/log khác.

| Finding | Evidence / nguyên nhân / disposition |
| --- | --- |
| F01 field/footer glyph edges | Name/color origins đã sửa; combo target width còn residual, Cancel/caption/Apply glyph khác.36-sample font/origin probe chưa chứng minh footer fix tốt hơn. Giữ FAIL; không kéo dài cùng cosmetic loop hoặc tăng tolerance. |
| F02 Intent thiếu scrollbar | Exact pairs/intent.png: target có bar x1162…1171 và fields hẹp hơn; Qt absolute fields không có scroll ownership. Đây là thiếu control/geometry cần sửa bằng actual scroll container, không được giải thích như antialiasing. OPEN. |
| F03 empty Results | pairs/empty.png: Qt chưa có “No nesting results”; empty columns vẫn dùng populated widths. Context panel đã đúng hierarchy nhưng empty full-state FAIL. OPEN. |
| F04 impact text | Suggestions/Intent target có “— will be stale”; Qt count line chưa có suffix tương ứng. Shared affected counts đúng2parts/3results/1locked trong inspected fixture; copy cần khớp. OPEN. |
| F05 context/Library/Results fine edges | Disclosure/scrollbar gần target hơn; small glyph/check/rounding và inherited shell edges còn khác. Không mark whole region PASS từ meanRGB. |
| F06 full workspace context | Disabled preview/result actions, real unsaved/review-fixture status và OCCT diagnostic cylinder khác HTML demo. Không fake saved/solver events hoặc bật unsupported actions. Full workspace CONTEXT_MISMATCH, strict visual FAIL. Schematic chỉ là audit fixture. |
| F07 unsupported approved flows | SL-import/import-blocked/dirty và production adapters chưa được producer hiện tại chứng minh. DEP-01…05 tiếp tục OPEN; không coi là permanent visual exemption. |

Measurements trước/sau ở
[M1 fields](../../../debug_output/qt-sl-closure-r07-20261112/M1-AFTER-FIELDS02.json),
[context](../../../debug_output/qt-sl-closure-r07-20261112/CONTEXT-MEASUREMENTS.json).
Đây là intermediate diagnostics; final images và hash là authority cho candidate.
Không dùng global score, mask controls hay sửa target PNG để PASS.

## M4 blocker và việc tiếp theo

Computer Use `sky.launch_app` cho exact R07 trả **“Computer Use was not approved to
use laser-tube-cam-ui-r07”**. Không launch lại bằng shell/tool khác. Fresh fixed-r07
helper list trả[]; không có target desktop, không có desktop input hay screenshot
R07 mới. Native screenshot timeout vẫn NOT_FIXED/chưa retest. App-owned captures
không chứng minh Windows input. Old binaries r02/r06 giữ nguyên; trạng thái chạy
cũ không được suy tiếp sau inventory mới.

M1–M3 đã có changes/tests/capture findings; visual closure chưa đạt. M4 build/tests
đã xong, desktop pending. M5 có review/checkpoint nhưng không đánh dấu plan18 hoàn tất.
Sau khi exact R07 được mở qua route được phép: fresh list/capture/view; QA editor
validation/row staging/Cancel/protected Engrave, Select/Sort/Escape/checks, Assign
Selected0/1/All/filter/8targets/no-op/Cancel/Apply/Craft revision/disabled-click trên
hash này. FixF02/F03/F04 tiếp tục trong scope đã duyệt, hash mới phải có QA mới.

[Dependency audit](../../../debug_output/qt-sl-closure-r07-20261112/DEPENDENCY-AUDIT.md)
routeD/S/I/Q; không mở Reports/advanced Craft/persistence/full CamProject trong lượt này.
No agents, commit/worktree, delete/move/cleanup, Windows/security/provider/hardware changes.
