# Working contract preserved for this candidate

Source: docs/spec-tubekit-settings-layers-v1.md; original SHA256 f4fa3cd7ee09ecaa1c1aa95460e47dd08216fa387915174c8d6125249a3a71f2. Only Markdown link destinations are removed in this relocated text copy; labels/rules remain. Original project bytes are unchanged. Status/next-action wording below is historical; actual review readiness/QA is in this candidate SPEC and FINAL-QA.

# Settings/Layers V1 — contract trước HTML

2026-11-10. **CONTRACT_READY_FOR_REVIEW / UI_FUNCTIONS_NOT_REVIEWED / IMPLEMENTATION_NOT_STARTED**. Đây là working contract cụ thể cho HTML tiếp theo. User đã chọn **“8 layer cố định (đề xuất)”** trong lượt chốt contract; lựa chọn này chỉ chốt cardinality. Các rule mới khác dưới đây là **PROPOSED**, chưa phải exact UI/function approval hoặc native parity. Brief, structured contract, source study, registry.

## 1. Cơ sở và phương án đã chọn cho contract

| Phương án | Trade-off | Kết luận |
| --- | --- | --- |
| View-only swatch + explicit Assign + project layer editor | Thêm một action, nhưng scope/count/commit rõ và giữ B07 | **Chọn cho V1** |
| Click swatch để gán trực tiếp | Ít click nhưng thay ý nghĩa B07, dễ sửa nhầm part/result | Không chọn |
| Recipe library theo material/thickness/machine | Quản lý công nghệ đầy đủ nhưng vượt CAM V1 và ADR-002 | Deferred sang Machine scope |

Nguồn đã duyệt: B07 TK-F10 view-only swatch; TK-W01 identity, W02 locked/stale, W03 per-part Craft revision, W04 snapshot, W05 explicit stages; B03 selected/all/filter và staging; B02 import option không tự chứng minh process mapping. ADR-002/003 ưu tiên hơn ADR-001 cũ về vị trí process params: CAM xuất layer meaning + optional suggestions, actual recipe ở Machine; không auto-pipeline.

**OBSERVED/MANUAL:** source Settings là preferences/accuracy; Layer config là feature→layer mapping; Manage process labels là geometric differentiation. Manual55–56 có layer/process theo segment; native assignment/persistence/cardinality vẫn OPEN. **PROPOSED:** catalogue editable, whole-contour Assign, fallback/validation/revision ở tài liệu này. Không copy source accuracy values thành target limits.

## 2. Catalogue và ownership

Catalogue là project content, fixed **8 records**. ID không phụ thuộc tên/màu/row ordinal; V1 không add/delete/reorder. B07 prototype hiển thị10swatches: chuyển thành8 là deliberate visual delta cho review mới; không sửa package B07.

| LayerId | Slot | Initial name | Initial color | Intent | Role |
| --- | --- | --- | --- | --- | --- |
| layer-01 | L1 | Default Cut | #00FF00 | cut | Default Cut, intent cố định |
| layer-02 | L2 | Layer 2 | #FFFF00 | cut | Intent có thể sửa |
| layer-03 | L3 | Layer 3 | #0000FF | cut | Intent có thể sửa |
| layer-04 | L4 | Layer 4 | #8383FF | cut | Intent có thể sửa |
| layer-05 | L5 | Layer 5 | #00FFFF | cut | Intent có thể sửa |
| layer-06 | L6 | Layer 6 | #FF00FF | cut | Intent có thể sửa |
| layer-07 | L7 | Layer 7 | #FF0000 | cut | Intent có thể sửa |
| layer-08 | L8 | Mark / Engrave | #FF7F38 | engrave | Default Mark/Engrave, intent cố định |

Colors giữ8màu đầu của selected B07 ribbon; đây là initial target palette, không phải native factory defaults. Tên/màu cả8records có thể sửa, role badge L1/L8 giữ rõ sau rename. All layers visible khi mở workspace; individual visibility controls deferred. Không dùng màu làm identity hoặc suy intent từ màu/tên.

| Data | Owner / persistence | Mutation |
| --- | --- | --- |
| Catalogue id/name/color/intent/optional suggested | CamProject; snapshot và future project Save/Open | Layer editor Apply |
| Mỗi contour → LayerId | PartDefinition, key `(PartId, topologyEpoch, localContourId)` | Explicit Assign hoặc atomic Create/Import |
| activeViewLayerId | WorkspaceState; mặc định L1 khi New/Open | Swatch; không dirty, không gán, không thay default layer |
| Editor selected row, draft values, Assign scope/filter/target | Dialog staging; không lưu | Bỏ toàn bộ khi Cancel/close/Escape |
| current/checked/selection/camera/playback | WorkspaceState theo B07 | Không là process data |
| kerf/lead/compensation/microjoint | Approved Craft intent | Chỉ qua forms B03; không duplicate ở layer editor |

Contour geometry kind (Cutoff/Hole/Mark) và process intent là hai dữ liệu khác nhau. Assign layer không rewrite topology/kind; effective process intent lấy từ layer. Contour có geometry mà engine không hỗ trợ Cut/Engrave vẫn giữ được intent, nhưng processing/preview báo unsupported. Không coi gán Engrave cho cutoff là đã tạo được đường cắt hay làm thay đổi demand.

## 3. Initial và import mapping

New empty project có8layers, suggestions đều unset, không dirty chỉ vì khởi tạo. Circle/standard-profile Create Confirm gán các contour cắt mới vào `layer-01`, independent of active swatch. Geometry chưa có contour inventory thì Assign unavailable; không tạo contour giả cho demo engine.

| Tình huống tại Create/Import | Rule trước atomic commit |
| --- | --- |
| Import không có source layer/marking evidence | Mọi contour mới→L1; không suy Mark từ màu/tên |
| Recognize marking layer OFF | Bỏ qua source layer/marking semantics, mapping table disabled, mọi contour mới→L1; preview ghi rõ điều này. Không đổi existing parts |
| Option ON + reader xác minh Mark | Mark→L8, cutting features→L1, trừ explicit supported mapping |
| Option ON + supported source mapping | Preview table ánh xạ source key→target LayerId, user thấy mapping trước Open; explicit table ưu tiên hơn recognized default. Không match chỉ bằng màu/tên hay coi vendor numeric ID là LayerId của project |
| Option ON + source key không hỗ trợ | Preview warning + explicit acknowledgment dùng default: verified Mark→L8, còn lại→L1; chưa acknowledge thì không commit |
| Nhiều source layers trên các segment trong cùng contour | `MixedSegmentMappingUnsupported`; không tự collapse/split. Import không commit trong V1; cần nguồn đã chuẩn hóa hoặc capability tương lai |
| Imported target LayerId không tồn tại | Reject mapping trước commit; không tạo layer thứ9 |

Nếu reader không cung cấp marking/layer capability, option disabled với lý do; không báo đã preserve mapping. Unknown source key có thể được user chấp nhận fallback như trên; invalid LayerId trong **project Save/Open** là lỗi cấu trúc, không được sửa ngầm bằng fallback.

Mixed-segment/invalid-target structural guards chạy trước mapping options: nếu reader báo mixed segment layers thì V1 reject cả khi option OFF, không dùng OFF như cách tự flatten. Đây là giới hạn conservative có chủ đích; không claim hỗ trợ mọi CAD input.

Create/Import commit part+catalogue references+assignments cùng một transaction; Cancel/invalid/unacknowledged warning giữ nguyên library/results/checks/saved marker theo B02/B07. Append thành công dùng B07 dirty/stale rule; không tự Craft/Nest/Sort. Handoff vào B02 là scope mới, không diễn giải lại frozen import contract thành đã có mapping implementation.

## 4. Function contracts SL-01…SL-04

Các ID này tiếp tục planning IDs trong brief; giữ ổn định trong HTML/function map sắp tới, chưa là registry screen IDs. UI English en-US1366×768; labels dưới đây là target text.

### SL-01 — Edit project layers

- **Trigger:** Settings → Project layers hoặc layer-panel Settings; cùng một editor và cùng project data. Cho phép inspect khi no-part/result context; editing chỉ khi stopped/not busy.
- **Input:** chọn record, sửa Name/Color/Intent; suggestions dùng SL-03. Name trim,1…40Unicode code points, không control characters; duplicate names/colors được phép vì luôn hiển thị L-slot và ID. Color là opaque `#RRGGBB`, normalize uppercase. Intent chỉ `cut/engrave`; L1/L8 role intent không sửa.
- **Staging:** editor giữ bản nháp toàn catalogue; đổi row không mất draft. Intent đổi ở L2…L7 clear cả3suggestions của row trong draft, có notice trước Apply. Chỉ commit lúc Apply; tên/màu đổi không tự gán contour.
- **Precondition/preview:** show changed rows, affected part count, affected result count (kể cả locked), và notice results will be stale nếu có process changes. Catalogue luôn8IDs/roles hợp lệ. Unused layer vẫn được sửa; không có affected part thì không bump part revision.
- **Success:** Apply hợp lệ commit tất cả changed rows atomically, đóng editor, document dirty một lần; affected-part invalidation theo §6. No-op disabled với `No changes`.
- **Cancel/error:** Cancel/close/Escape bỏ cả draft; invalid field ở lại editor, focus field đầu lỗi, không partial commit. Session/generation/content/context đổi khi đang mở thì không Apply vào data mới: `Context changed — reopen this dialog`; Cancel vẫn hoạt động. Sau apply thất bại không tự close.
- **Data/source:** catalogue owned by project. Editor behavior/validation/roles là PROPOSED; source09–15 chỉ chứng minh feature mapping UI, không phải editor này.

### SL-02 — Assign contour layer

- **Trigger:** explicit `Assign layer…` action tại layer panel/Graphic process. Không dùng single/double/right-click swatch để Assign; không thêm shortcut mutation ngầm.
- **Preconditions:** stopped/not busy, current **Part** có inventory tại current topologyEpoch. No-part/result context: action disabled, reason `Activate a source part to assign layers`; không tự chuyển context hoặc sửa mọi placement/source part qua result.
- **Input:** `Selected contours` (default) hoặc `All contours in current part`; filter `All / Cutoff / Hole / Mark` theo geometry kind; target catalogue layer (initial L1 independent of swatch). Selection/currentPartId/epoch được captured lúc mở. Library/result checks và viewport visibility không là scope.
- **Preview:** hiện current part, scope/filter, matched count, changed count, before layer `Lx` hoặc `Mixed`, target intent và affected results/locked count. All-scope có thể gồm contour không đang chọn; không có all-library option. Count là contour refs unique, không là placements×repeats.
- **Success:** Apply chỉ đổi matched contours có LayerId khác target; một transaction. `Assigned N of M matching contours to Lx`; bump current-part Craft revision một lần nếu N>0. Giữ demand, geometry/kind/epoch, placements, locks và committed order. Result stale theo §6.
- **Cancel/error:** selected-empty/filter-empty→Apply disabled, count0; changed0→`Already assigned`, no-op. Unknown LayerId/dangling/cross-part/stale-epoch ref, context/selection/document-generation change hoặc busy→reject cả request, không subset-apply. Cancel/close/Escape giữ nguyên data và selection trước dialog.
- **Data/source:** per-contour binding. Whole-contour Assign là PROPOSED simplification; manual55–56 có finer segment semantics. Native selected-contour assignment vẫn OPEN.

### SL-03 — Optional preview suggestions

- **Trigger:** Preview suggestions section trong SL-01; dùng cùng draft/Apply/Cancel, không có unsynchronized second editor hoặc hidden Save.
- **Input/units:** Feedrate **mm/min**, Power **W**, Pierce time **ms**. Mỗi field blank→unset; present phải là complete en-US finite numeric value, reject NaN/Infinity/comma/unit-suffixed/partially parsed strings. Feedrate>0, power>0, pierce time≥0. Không áp machine maximum/OEM range chưa được xác minh; engine có thể trả unsupported/out-of-range riêng.
- **Precedence/fallback:** chỉ lấy suggestions của **assigned layer** cho contour. Không có global/per-part/per-contour override trong V1; không lấy từ active swatch, layer khác, source example hay `ProcessParams` legacy defaults3000/1000/200. Unset→`Not set`; không có numeric fallback tự động.
- **Preview readiness:** Cut preview cần cả3fields; Engrave cần feedrate/power và không pierce. Ở intent Engrave, Pierce time disabled/unset; resolver báo `Not applicable — no pierce`, không lấy time từ Cut. Chuyển intent clear draft suggestions theo SL-01. Missing required field hoặc capability không có→preview unavailable, nêu field/layer thiếu; không tạo preview fresh.
- **Success:** Apply được phép lưu valid incomplete suggestions để làm tiếp; chỉ preview chưa sẵn sàng. Commit suggestions là process edit theo conservative §6, chưa chạy engine. Project Save/Open giữ unset khác explicit0ms. Job/summary có thể giữ optional suggestions và provenance; missing suggestions không tự chặn machine-neutral export nếu các freshness/capability gates khác đủ.
- **Cancel/error:** validation fail giữ draft, project chưa đổi; Cancel bỏ toàn draft. Valid suggestion không chứng minh engine đã consume; actual processing phải capability-aware. Stored intent/assignment không bị reject chỉ vì G-code preview engine chưa hỗ trợ.
- **Data/source:** PROPOSED, dựa ADR-002/003; không phải power/speed recipe editor đã thấy trong native app.

### SL-04 — Settings ownership và view-only layer

- **Trigger:** Settings entry mở cùng editor SL-01, kèm summary `Project layers / Length: mm / Angle: deg / Language: English (en-US)` và units suggestions. Units/language read-only trong V1.
- **View:** single-click swatch chỉ đổi `activeViewLayerId`/status theo B07; không đổi assignment/default/create mapping/dirty/stale. Double/right-click không commit process. Editor selected row và Assign target không tự follow active swatch.
- **Preconditions/success:** view selection chỉ khi stopped theo existing workspace guards; không cần current part. Settings inspect cho empty/current result; Apply guard như SL-01. Units không có convert action; không có Machine configuration hoặc controller connection.
- **Cancel/error:** cancel editor trở về context cũ; không execute pending New/Open/Assign. New/Open khi document dirty theo B06/B07 Save/Discard/Cancel; không mang draft sang project mới. Khi dialog mở, chặn navigation; vẫn revalidate token khi Apply.
- **Data/source:** giữ APPROVED TK-F10 về view-only. Entry/editor/fixed summary là PROPOSED scope mới; source Menu02/User config04 không biến editable Metric/Imperial của OEM thành requirement chuyển đơn vị target.

## 5. Atomic commit và invariant chung

Every active contour binding trỏ đúng LayerId catalogue và ContourRef current part/current epoch. Never use displayed order, row index, source color, local contour ID đơn lẻ hoặc placement number làm identity. Runtime result references thêm PlacementId theo B07; Assign không nhận ResultContourRef.

Validate full draft + captured project generation/content token + source context → candidate → invariants → commit **một lần**. Invalid/Cancel/no-op giữ content/saved/Craft revisions và all prior results/order. Success đóng dialog, báo count rõ. Changed intent/suggestions + name/color trong cùng Apply không bump hai lần. New/Open/busy late callbacks không được commit vào project khác. Đây là contract; chưa có code/controller implementation.

No-op so trên canonical parsed values, không so text field: ví dụ3000 và3000.0 cùng giá trị. Không tự round/convert unit hoặc silently clamp để nhận invalid input. Tolerance dùng khi engine kiểm tra hình học không trở thành UI machine range.

Topology-edit/segment tools ngoài V1. Nếu inventory đã đổi epoch, Assign cũ reject; không rebind vì local ID trùng. Implementation phải giữ archived result provenance/stale state và cần một topology-transfer policy riêng trước khi thêm topology-edit workflow; không dùng initial/import fallback để tự overwrite assignment của part cũ.

## 6. Dirty/stale/revision — policy bảo thủ cho V1

`contentRevision` là unsaved content marker của engineering proposal; `part.craftRevision` là aggregate committed Craft/process revision. **Không thêm một processRevision song song trong V1.** Rule mới dưới đây cần exact function review; không sửa nghĩa B07 đã freeze.

| Committed change | Content dirty | Part Craft revision | Geometry/epoch | Existing results/order/preview |
| --- | --- | --- | --- | --- |
| Name/color only | +1 transaction | Không đổi | Không đổi | Không stale geometric artifacts; labels/colors refresh từ current catalogue; export mới đọc metadata mới |
| Assignment đổi | +1 | +1 current part | Không đổi | Các result chứa part đó stale `LayerAssignmentChanged`; giữ rows/IDs/locks/order |
| Intent/suggestions đổi | +1 | +1 mỗi part đang tham chiếu changed layer, dedup | Không đổi | Result chứa affected part stale `LayerIntentChanged` hoặc `LayerSuggestionsChanged`; giữ existing data |
| Process edit ở unused layer | +1 | Không part nào | Không đổi | Không result nào stale |
| Swatch/selection/checks/draft/Cancel/invalid/no-op | Không | Không | Không đổi | Không invalidation |
| Save thành công | Saved marker theo captured revision | Không | Không | Stale giữ nguyên; Export/preview không clean document |

Suggestions-only cũng stale Nest theo V1 aggregate Craft policy dù shape/stock arithmetic không đổi. Đây là **deliberate conservative trade-off** để giữ một revision path B07; split preview-only revision là optimization deferred. Không âm thầm tối ưu khác policy khi implementation.

Affected part raw geometry vẫn dùng được; crafted/process artifacts mất freshness. Không tự ApplyCraft/Nest/Sort/kinematics. Explicit operations phải xác minh current stamps/capabilities. Unaffected parts/results giữ freshness. Locked affected rows **vẫn locked và stale**; B07 Nest guard reject retained stale lock trước replace, không tự unlock/rebuild/delete. Nonlocked stale rows cũng được giữ tới explicit successful Nest. Giữ committed order để xem provenance; stale không được export/playback/preview như fresh.

Một Apply catalogue có thể ảnh hưởng nhiều parts; preview trước Apply phải hiện số đó. Thay default layer không tự reassign contour vì default roles cố định; thay name/color không được làm phần mềm suy intent khác.

## 7. Snapshot và future disk I/O

HTML tiếp theo chỉ dùng in-tab deep-copy snapshot như B07: giữ8layers/IDs/roles/name/color/intent/suggestions và every contour binding + revisions/stale/result locks/order. Restore clear transient checks/selection/playback/dialog draft, activeViewLayer vềL1; current context restore theo existing B07 policy. Snapshot load error/Cancel giữ document hiện tại.

Future project Save/Open phải round-trip cùng dữ liệu và units; reject duplicate/missing/unknown catalogue IDs, wrong fixed roles/count, nonfinite suggestions, dangling active assignment/part/epoch trước replace. Không silently migrate legacy project thiếu catalogue; migration là technical follow-up. Structurally valid stale/locked results được Save/Open, không biến chúng fresh. Historical result captured stamps có thể cũ hơn current part; không coi stale captured provenance là active binding lỗi.

Scoped machine-neutral job chỉ cần layer closure được selected contours tham chiếu (không đòi đủ8records trong job payload), mang LayerId/name/color/intent + optional suggestions theo ADR; không có implicit recipe, controller axes hay G-code. Project catalogue luôn8; job closure subset là snapshot, không là editable project. **G0 envelope/version/assets và ADR-002 normal/arc production gates còn mở**; contract này không chốt codec/schema hoặc xác nhận file I/O.

## 8. HTML acceptance matrix — PLANNED, chưa chạy

Fixture schematic cần pA/pB cùng local contour `c1` nhưng khác PartId, geometry kinds Cutoff/Hole/Mark; rA locked và rB unlocked chứa pA, rC chỉ chứa pB. Không dùng fixture như native result. Suggestions mặc định unset; seeded successful preview values phải ghi fixture, không ghi machine defaults.

| ID | Scenario và expected outcome |
| --- | --- |
| SL-A01 | New catalogue8unique IDs; L1 Cut/L8Engrave protected; all visible; clean |
| SL-A02 | Rename/recolor L2 Apply: assignments giữ IDs, dirty+1, result vẫn fresh; duplicate display name không làm ID collision |
| SL-A03 | Empty/41-code-point/control-character name, malformed color, invalid/protected intent: error/no commit |
| SL-A04 | Switch editor rows rồi Cancel/close/Escape: discard toàn draft; no-op Apply không tăng revision |
| SL-A05 | Swatch L4 rồi Create Circle: swatch không dirty; new cut contours vẫn L1; không auto stages |
| SL-A06 | Selected pA/c1 AssignL2: pB/c1 không đổi; geometry/demand/locks/order giữ; rA/rB stale, rC fresh |
| SL-A07 | All current part + Hole filter: đúng matching refs; checks/placements/hidden view không làm tăng count |
| SL-A08 | Selected-empty/filter-empty/changed0: Apply disabled, message đúng, no mutation |
| SL-A09 | Result/no-part context: Assign disabled; editor vẫn inspect được; no implicit source mutation |
| SL-A10 | Mixed prior layers: showMixed+matched/changed counts; Apply atomic; Cancel giữ bindings |
| SL-A11 | Unknown target/cross-part/stale epoch/context/selection/generation change: reject toàn request |
| SL-A12 | Shared L2 intent→Engrave: clear draft suggestions, preview affected counts; Apply bump mỗi affected part đúng1lần |
| SL-A13 | Edit unused L7 suggestions: dirty+1; no part/result revision change |
| SL-A14 | Empty suggestions→Not set; no legacy fallback; Cut preview unavailable đến đủ3fields |
| SL-A15 | NaN/Infinity/comma/unit/partial numeric, feedrate0/power0/negative time reject; explicit time0ms hợp lệ cho Cut |
| SL-A16 | Engrave: time field disabled/unset; feedrate/power đủ + real capability mới cho preview; unsupported engine báo lý do |
| SL-A17 | Suggestions-only edit used layer: stale affected result theo conservative policy; no automatic recompute |
| SL-A18 | Cancel Assign/invalid editor giữ project/saved/Craft revisions và selected refs |
| SL-A19 | Recognized marking ON/OFF, supported mapping, unknown key acknowledgment: preview rõ và append atomic; Cancel không append |
| SL-A20 | Mixed segment mapping/unknown target ID/unsupported import capability: không claim preserved mapping hoặc partial import |
| SL-A21 | Locked rA stale→Nest reject không unlock/replace; export/playback stale guard; Save không làm fresh |
| SL-A22 | Metadata+process edits nhiều rows: content+1; per-part Craft+1 dedup; reason set đầy đủ |
| SL-A23 | Snapshot round-trip giữ catalogue/bindings/unset vs0/revisions/stale; clears transients; invalid snapshot giữ current document |
| SL-A24 | Dirty New/Open Cancel không replace; draft không survive destination; settings summary fixed mm/deg/en-US |

A01…A24 là acceptance criteria, không phải24tests đã PASS. HTML QA phải exercise từng nhánh có ý nghĩa và mở actual screenshots; native side không được giả nâng thành OBSERVED. Screen/variant IDs sẽ cấp khi dựng screens thật, không tạo registry entry trước exact review.

## 9. Handoff, remaining gates và checkpoint

| Target | Phải mang contract nào vào code plan sau exact UI/function approval |
| --- | --- |
| Model D1/D2/D4 | Catalogue8/roles/ContourRef→LayerId; validation; atomic Assign/editor; aggregate Craft revision và reason sets |
| Stages S2/S4 | Assigned-layer intent/suggestions resolution; no legacy fallback; missing/unsupported preview truthful; no auto chain |
| I/O I2–I4 | Complete project binding round-trip, strict dangling validation, subset job layer closure; keep technical G0/normal/arc gates |
| Qt Q2/Q3 | View-only swatch versus separate Assign/editor; counts/staging/Cancel/context guards;8palette deliberate delta |

Code audit boundary: `src/core/process_params.h` hiện có defaults3000mm/min,1000W,200ms và FeatureOverride; sự tồn tại của fields không chứng minh stage đã consume override. `src/core/toolpath.h` còn chú thích power `W or %`; target contract chọn **W**, vì vậy engine/preview adapter phải giải quyết unit/capability rõ trước khi đánh dấu output fresh. Không nối giá trị W vào đường dữ liệu chưa phân biệt W/% rồi báo preview đúng. Đây là implementation gate, không thêm percent option vào V1.

**Remaining source OPEN:** native selected-contour assignment, cardinality/rename/color/recipe editor location, changed-value rollback/validation/persistence, edition/build match. Không cản target adaptation nếu được trình review rõ.

**Deferred/excluded:** dynamic layers, segment-level assignment/topology editing, numeric unit conversion/editable language/tolerance tuning, material/gas/machine recipe tables, individual visibility tools, global/part/contour suggestion overrides, preview-only optimized revision, controller/hardware operation.

**Next:** review working contract này, rồi Task3 dựng mutable HTML mới tại `docs/drafts/tubekit/settings-layers-v1/R01/` theo A01…A24. Không dùng lựa chọn8layers để ghi approval cho toàn contract. Không sửa registry/approved/prepared packages trong bước này. No TubeKit input hoặc source images mới trong lượt contract; cuối app vẫn chỉ biết qua source frame28 ngày10/11 lúc22:07:09, cần fresh observation nếu thao tác tiếp.
