# T09 — strict cam-job codec và resource accounting

Updated: **2026-11-14**. **T09 GREEN; M4 PARTIAL; G4 OPEN.**

Đã triển khai trực tiếp trong project theo Plan27 và contract đã duyệt, không đổi
approved bytes. `CamJobDocument`/encode/decode/validation và generic kind+jobSchema
dispatch dùng typed job riêng; core không phụ thuộc JSON. Legacy flat `LtcpJob`
vẫn experimental, project2 giữ mappings cũ và legacy writer giữ nguyên hash.

Codec giữ analytic line/arc, signed unwrapped coordinates/sweep, endpoint normals,
face, roles, qualified identity, layer suggestions/units, source digest/Craft,
stamps, stock, order, placements và repeats. Không đưa editable recipe/assets vào
job. Optional extensions giữ semantics. Bốn required capabilities là bắt buộc;
unknown/missing/duplicate capabilities, fields/types/enums/units, keys/IDs,
references/order/stamps, normals/faces/arcs, stale/empty/unsupported/bounds errors
đều reject trước khi expose DTO.

SAX preflight đếm collections mới trước DOM. Path budget kiểm riêng aggregate
curve nodes, segments và actual evaluated samples, lấy maximum thay vì cộng ba
loại. Consumer đếm subdivision/order/repeat expansion bằng checked arithmetic
trước reserve output. Giữ caps 128 MiB encoded, 32 MiB decoded budget, 4096 parts,
100000 placements, 1000000 path budget, depth64 và 1000000 JSON nodes.

## Verification thực tế

- Final Debug build `core_tests`, `g4_geometry_tests`, `persistence_ui_tests` exit0;
  final build log không có compiler warning/error.
- **453/453 direct tests PASS:** core307, geometry/integration108, persistence38.
- **67/67 CTest PASS:** codec/rejection23, actual producer integration3 và
  compatibility41 (`Ltcp`, `R5Codec`, `ProjectFile`). Đây là subset trùng direct
  suites, không cộng thêm vào453.
- Golden Current/All jobs viết độc lập với encoder: local x10 + offset302 = x312;
  +Y normal xoay90° thành +Z; repeats giữ tọa độ theo từng stock instance.
- Actual DXF → disk Save/Open → analytic producer → codec → consumer PASS;
  source digest, arcs, Square/Rectangle faces và Engrave được giữ. Project2 có
  canonical-byte check với historical empty fixture và semantic regressions.
- **17/17 preserved pins PASS:** R43/R42,11 selected baseline manifests,3 guards,
  approved contract. Scoped whitespace check và16 file/113 scanned function/test
  body size checks PASS; core vẫn JSON-free.

Receipts, code/test executable hashes, fixture hashes và inventory ở
[T09-EVIDENCE.json](T09-EVIDENCE.json); inputs ở [T09-INPUTS.json](T09-INPUTS.json).
Schema/API details: [T09-SCHEMA.md](T09-SCHEMA.md).

## TDD và inline review

Strict RED18 tests bắt9 failures; sau implementation bộ18 GREEN. Review RED
bắt JSON pointer chưa hợp lệ và thêm các ca surface/demand/project/overflow.
Đã sửa actual sample accounting và các đường dẫn ID/synthetic sang serialized
numeric JSON pointers. Final23 codec/rejection tests GREEN. Golden fixture
oracles và producer integration kiểm numeric behavior, không chỉ metadata equality.

Một lần build integration thất bại vì truyền CamPart vào seam yêu cầu LayerPart;
đã sửa dùng reconstructed LayerPart. Hai malformed-tail tests ban đầu chờ SAX
callback ở token không hợp lệ; đã sửa fixture bắt đầu value trước broken tail.
Đây là lỗi test, không ghi thành resource-counter bug. Các RED receipts được giữ.
Review được thực hiện inline theo plan; không dùng agents.

## Boundary và bước tiếp theo

T09 chỉ khép transport. **T10 — atomic output/read** còn lại để khép M4:
validate/encode trước begin write, short-write/commit failure giữ file cũ,
bounded read, giữ dirty/savedRevision/project path và destination boundary.
T11/T12 Qt/final-binary QA và T02 UI-DELTA vẫn còn. Production
`RequiredCapabilityMissing`/QT-W11 review-only giữ nguyên; không có product build,
desktop/visual/native parity, production Export hay machine/hardware acceptance.

Current product vẫn R43, SHA256
`C1E1F865BD8F7CBED82D6654AC689AA9B251D8A5A7C653A1D9EFE7CA0ACAD320`.
Old-reader compatibility dựa vào retained required-capability rejection và current
typed/legacy API tests; không chạy historical R43 reader binary.
Không launch Qt product hoặc input TubeKit. Test/build processes đã thoát;
user TubeKit PID19852 được giữ nguyên. Không agent GUI tồn đọng, pending input,
cleanup/deletion/commit/worktree/install hoặc approved/security/config edits.
Disk còn khoảng1.3 GiB; tiếp tục reuse build tree hiện có.
