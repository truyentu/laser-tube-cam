# Runbook — TubeKit UI Inspire

Quy trình riêng của project: **manual + app thật → evidence → HTML draft → browser/visual QA → exact review package → user decision → frozen baseline → handoff**. Mục tiêu học/adapt UI CAM; hình thức nguồn không tự quyết định yêu cầu sản phẩm. [START-HERE](START-HERE.md) là điểm vào; [CURRENT](CURRENT.md) giữ con trỏ.

## 1. Phạm vi và nguồn đúng

- Project root hiện tại: `C:/Users/admin/Documents/coding_project/general_asking/laser_asking`. Khi chuyển máy, dùng workspace user mở và xác minh các relative paths; không tạo lại ổ đĩa lịch sử.
- Trả lời tiếng Việt; UI target **English en-US1366×768**. CAM và Machine tách riêng; các bước do user chủ động, `.ltcp` là output target theo ADR-002/003. Tìm ADR/spec trong docs theo status/handoff trước khi bàn implementation.
- Chỉ task UI Inspire dùng runbook này. Không tự thêm Qt/CAM engine, G-code/hardware, provider config hoặc global memory vào phạm vi.
- Dùng [Inspire bản project](../skills/inspire/SKILL.md) nếu personal skill không có. [Helpers](../skills/inspire/references/helpers.md), [visual workflow](../skills/inspire/references/visual-workflow.md), [approval rules](../skills/inspire/references/approval-and-handoff.md) có schema/lệnh chi tiết. Không init một registry/workspace thứ hai.

## 2. Đọc manual text VÀ ảnh

Manual gốc: [docs/raytools/TubeKit.pdf](../raytools/TubeKit.pdf), SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`. Edition/build match **UNKNOWN**; historical app build2.0.0.53437, About chưa recheck trong B07.

Tìm section liên quan trong [source catalogue](../ui-reference/INDEX.md) / dossier batch trước; không đọc/render toàn bộ PDF mỗi lần. Ví dụ B07 đã có text/full images physical5,13,38,77 trong [manual evidence](../ui-reference/tubekit/B07-source/manual/); B04 Nest62–65, B06 Files73–75 được ghi ở source dossier của chúng. Physical page là 1-based; printed label phải ghi riêng nếu đã nhìn thấy.

Runtime đã dùng: `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe` (PyMuPDF/Pillow); Node `C:/Program Files/nodejs/node.exe`. Đây là đường dẫn đã biết, cần Test-Path/doctor khi session/máy đổi. Không tự install nếu thiếu. Chạy từ project root:

```powershell
# Read-only capability check; không mở app.
& 'C:/Program Files/nodejs/node.exe' docs/skills/inspire/scripts/inspire.mjs doctor --python 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe'

# Ví dụ tạo evidence mới: thay pages/source-id/out theo batch, dùng out chưa tồn tại.
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' docs/skills/inspire/scripts/pdf.py render docs/raytools/TubeKit.pdf --project . --pages 5,13 --dpi 150 --source-id TK-MANUAL --out docs/ui-reference/tubekit/NEW-BATCH/manual
```

Render tạo `.png`, `.txt`, sidecar và SOURCE_MAP. Đọc TXT **và gọi tool mở ảnh PNG thực sự**; path/OCR/contact sheet không chứng minh đã xem ảnh. Lưu page/hash/text-and-image-viewed vào observation. Không dùng image generation làm source evidence.

## 3. Cách thấy và điều khiển TubeKit

Executable cố định của fallback: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`; main title `EmpowerTubekit`. **Ảnh PNG app thật** được capture từ window/screen rồi đưa vào image-viewing tool để AI nhìn. Accessibility/list hỗ trợ định danh; không thay thế ảnh.

Native Computer Use từng list/accessibility được nhưng capture/geometry lỗi. User đã cho phép exact-app **Win32/Pillow fallback** ngày2026-11-09; đã hoạt động qua B01–B07. Xem [desktop guide](../../tools/TUBEKIT_DESKTOP.md) trước thao tác. Nếu integration native có trong session, đọc skill/guidance của integration trước; không mặc định mọi version đều lỗi. Không restart host/UAC hoặc viết helper mới khi route hiện có đủ dùng.

Ví dụ đã kiểm tra cú pháp, **không tự replay nguyên ví dụ**:

```powershell
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' tools/tubekit_desktop.py list
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' tools/tubekit_desktop.py capture --title 'EmpowerTubekit' --out debug_output/NEW-BATCH/01-before.png
```

Sau đó mở **01-before.png** bằng `view_image` hoặc image tool tương đương; đọc đúng title/dialog, xác định tọa độ trên ảnh native. Một input riêng:

```powershell
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' tools/tubekit_desktop.py click --snapshot debug_output/NEW-BATCH/01-before.png.json --x X --y Y --reviewed --after-out debug_output/NEW-BATCH/02-after.png
```

X/Y là placeholder; phải suy ra từ ảnh mới vừa xem. Mở 02-after.png trước bước kế tiếp. Mỗi snapshot chỉ một input attempt, tối đa120seconds, exact executable/PID/window/hash/foreground/hit/bounds/held-key guards. Nếu timeout/ảnh partial/transition khác dự kiến: list/capture/view mới, **không tự lặp click**.

| Thao tác | Route hiện có |
| --- | --- |
| Click thường / right-click / part activation | `click --button left/right/double-left`; default left; double-left một packet có guard |
| Menu Add dạng untitled popup | `popup-click`, chỉ popup cùng PID/bounds đã pin; không coi mọi cửa sổ giống tên là target |
| Đóng menu/dialog | `escape` hoặc Cancel bằng click từ snapshot mới |
| Wizard đổi title | `--after-title` theo cửa sổ đích thực tế; Capture mới nếu expected title sai |
| Open fixture filename | `filename`, chỉ file/directory fixture được helper cho phép |
| Save As export filename | `export-filename`, chỉ NEW.epf/.eedf trong B06 scratch được giới hạn; không tự bấm Save |

Không có API tùy ý để gõ/chạy command hoặc điều khiển máy. Nếu helper chặn popup ngoài window/foreign hit/stale input thì giữ giới hạn và ghi OPEN. Admin account không chứng minh process elevated; lịch sử app/helper từng đều Medium. Chỉ chẩn đoán mismatch bằng bằng chứng mới, không đổi Windows security. Quyền sandbox/desktop approval còn phải theo host hiện tại; không bypass auto-review rejection.

## 4. Lấy “dữ liệu từ TubeKit” nghĩa là gì

1. **UI bằng chứng:** native PNG, sidecar và action receipt do helper tạo dưới debug_output; record menu/dialog/control labels, context, selected/checks, demand/placements/repeats, stock/gap/remnant, log, trước/sau action. Chụp và nhìn thật, không suy ra tính năng chỉ từ tên nút.
2. **Manual:** text, full page/crop, physical/printed page và hash. Ghi MANUAL riêng với OBSERVED app; source gần đúng cho error/unobserved state phải ghi context-only.
3. **Giá trị/chuyển trạng thái:** thử thao tác có phạm vi phù hợp trên fixture; so sánh before/after và Cancel/error. Ghi rõ geometry/data có đổi thật không. Chưa thử batch/validation thì giữ OPEN.
4. **File native:** chỉ export qua UI route đã hỗ trợ/phạm vi được phép; kiểm tra **file tồn tại tại path thật + bytes/hash + native log**. Filename hiển thị không đủ. `.epf` task package và `.eedf` part drawing là proprietary/opaque trong bằng chứng hiện có; không giả định parse hay round-trip thành công.

Source dossier chuẩn theo batch: `docs/ui-reference/tubekit/<BATCH>-source/SOURCE-STUDY.md` + `OBSERVATIONS.json` + các PNG/sidecars/manual. Raw actions/capture giữ ở `debug_output/<unique-run>/`. B07 là ví dụ đầy đủ đã có; không edit dossier được pin bởi baseline để cập nhật lịch sử mới, hãy tạo dossier/revision mới.

**Known side effect phải bảo toàn:** B06 WM_SETTEXT chỉ đổi text hiển thị, không đổi Save As binding; một lần Save tạo `C:/Users/admin/Documents/Circle D100 Thickness2_Nest_Nest1.epf` (39948bytes). Original được giữ nguyên, SHA256 `1220C19913842CE5FE5FD93ABBC556B792CA8B80329EFD8707E969B600813120`. Không xóa/move/overwrite. Unicode filename typing có guard đã xác minh scratch saves sau đó; xem [B06 handoff](../HANDOFF-B06-RESUME.md). Không lặp export chỉ để khôi phục context.

## 5. Adapt thành review UI

- Mỗi state/function có ID ổn định, source, trigger, input/unit, condition, result, Cancel/error, data effect và OPEN items. Giữ part demand khác placements/repeats; current khác checked/selected.
- Phân loại **OBSERVED / MANUAL / INFERRED / PROPOSED / APPROVED / OPEN / DEFERRED / EXCLUDED**. User duyệt một adaptation không làm nó thành OEM fact.
- Mutable draft dưới `docs/drafts/tubekit/<BATCH>/<REV>/`; HTML/CSS/JS English1366×768. Fixture/schematic/simulation/tab-only state phải được ghi rõ. Không tự gọi real solver, serializer, controller/motion DLL.
- Browser capture bằng [capture helper](../skills/inspire/scripts/capture.mjs) / Inspire CLI, local file/localhost, isolated profile và action JSON có giới hạn; không cần server/framework mới nếu project không dùng.
- Test các nhánh có ý nghĩa: Apply/Cancel, Back, invalid/empty, selected/all, current/checked, dirty/stale/locked và navigation/snapshot theo scope. Mở **từng PNG được chọn** để kiểm tra visual với source; chỉ record viewed sau khi tool thật trả ảnh.
- Ghi đúng số unique scenarios/actions/captures; rerun thay ảnh cũ không phải coverage cộng thêm. Browser report PASS không thay visual inspection hoặc native parity.

## 6. Review, approval và handoff

**UI fidelity gate:** áp dụng [UI-FIDELITY](UI-FIDELITY.md) cho draft kế thừa và Qt implementation. Trước authoring/code, mở exact selected target PNG và map regions/controls; giữ unchanged shell. Trước completion, capture actual build/draft tại same viewport/DPI/fixture/state, mở cạnh baseline và fix→recapture mọi unexplained drift. Behavior/build/hash/overflow PASS không là visual PASS. Capture lỗi/khác context phải ghi UNVERIFIED/CONTEXT_MISMATCH. Không dùng R01 Settings/Layers làm chuẩn Qt vì đã xác nhận shell drift; giữ prepared bytes, sửa ở R02.

**Ưu tiên user 2026-11-12:** fidelity tập trung đủ button/control/menu/dialog/screen,
layout và workflow theo approved target. Bỏ qua font; cho phép icon gần giống nếu
cùng ý nghĩa. Không lặp font probes/builds để sửa cosmetic. Text/control clipping,
missing UI, sai trạng thái hoặc workflow vẫn cần sửa. Áp dụng phần ngoại lệ hiện
hành trong UI-FIDELITY cho review mới, giữ nguyên historical evidence/approved bytes.

Prepare snapshot mới, liệt kê đủ dependencies/evidence/SPEC/functions/screens, ghim hash và tạo source↔draft viewer. User review **đúng package này** ở [entry](../../OPEN-REVIEW.html). `REVIEW_SNAPSHOT.json` báo immutable: mọi sửa tiếp cần revision mới.

Chỉ khi user duyệt scope rõ: decision quote/date/IDs/states/functions → freeze chính xác snapshot → registry/table/index/approved viewer → verify bytes/inventory/links → kiểm tra approved labels bằng browser và xem ảnh → checkpoint. “Tiếp tục”, mở trang hoặc test PASS không phải design approval. Không sửa SPEC/PNG/hash đã freeze để đổi chữ pending thành approved; approval metadata/registry là authority.

Baseline integrity: Node `docs/skills/inspire/scripts/inspire.mjs verify --project .` là read-only. Batch-specific checks hiện tại trỏ ở CURRENT. Các script `approve-*`, `init-*`, `revise-*`, `prepare/build --prepare`, `publish-*`, `checkpoint-*` lịch sử thường one-shot: **đọc trước, không rerun để resume**. Một số có thể ghi đè pointer/status về batch cũ.

Handoff bàn giao registry → selected BASELINE/SPEC/functions/images → status/source gaps → code audit/dependencies → acceptance scenarios. UI design approval, HTML test PASS, product/CAM/format acceptance và hardware authorization là các sự kiện khác nhau. B07 target design đã APPROVED, còn real geometry/solver/LTCP/parser/persistence/Qt implementation chưa được thực hiện bởi review này.

## 7. Khi đổi session/provider

Theo [template](CHECKPOINT-TEMPLATE.md), ghi CURRENT + latest status + handoff của batch **trước khi dừng**. Ghi rõ action nào thành công, action nào bị chặn trước input, modal/context cuối, files/side effects, tool route và next action. Không lưu credentials/provider secrets vào bộ nhớ này. Session mới phải fresh-observe app; không cần hỏi người dùng giải thích lại các bước đã lưu.
