# Part correction — sequential survey checkpoint

Updated: 2026-11-18, Asia/Bangkok. Phase: behavior source survey.
User: “ok, tiến hành lần lượt để kết thúc khảo sát toàn bộ function của vùng
part correction”. Surveys/evidence/checkpoint được ủy quyền; chưa chuyển sang
algorithm/OCCT/TDD/producer implementation.

## Current result

[Tổng kết13 functions](../part-correction/behavior-survey/SURVEY-CLOSURE-20261118.md)
→ [matrix](../part-correction/behavior-survey/FUNCTION-MATRIX.md) →
[checklist](../part-correction/behavior-survey/SURVEY-CLOSURE-CHECKLIST.md).
**BASELINE_RECORDED / PARTIAL_GATED**:13/13 manual/native cards,14 visible
commands vì PC-03 gộp Rotate/Re-rotate. Chín bounded baseline slices;
PC-05/06/12/13 có baseline nhưng còn gated branches. PC-14 là target transaction
boundary. Không claim mọi nhánh đã xong hoặc native/engine parity.

Mới ghi PC-01 fractional/negative/near3; PC-02 single Undo/Redo;
PC-03 repeat Re-rotate; PC-07 non-collinear gap/diagonal connector;
PC-08 rounded Angle/both ends/single Undo/Redo; PC-12 successful Auto Current
không graphic selection/checks và lower-input normalization. Reports/raw ở
tổng kết. G08 attempted/isolation-gated, **zero Auto submissions**.
PC-04 grouping, PC-09 finite core, PC-10 measured length/centerline và PC-11
bounded R0/R5 pair giữ nguyên; không chạy lại để tăng coverage.

## Remaining behavior gates

- PC-05 Shift direction: handler delivery UNVERIFIED.
- PC-06 Ctrl reverse; PC-13 Shift node add/delete: TOOL_GATED. Sky không có
  held modifier trên mouse; CUA Windows native rejects key/durationMs.
- PC-12-G05 natural R-corner/Deviation: FIXTURE_GATED; pristine controls không
  collision, không kết luận Deviation vô hiệu.
- PC-12-G08 same-group scope: ISOLATION_GATED. B deformation đọc lại ở A trước
  Auto; sharing so với retained editor state OPEN; không kết luận scope.

Không có qualified independent probe còn lại trong finite queue. Next chỉ mở
lại gate khi có input/fixture/ownership evidence mới; không replay ambiguous
modifier trials hoặc radius sweep. Geometry/metadata/CAM/disk research OPEN ở
phase sau. Qt-G07/PC-01…13 producers và approval không đổi;
target NOT_REVIEWED theo [APPROVALS](../APPROVALS.md).

## App cuối đã quan sát

18-Nov19:15:32.958+07,
[184 actual](../../debug_output/pc-sequential-closure-20261118/184-final-workspace.png)
/ [sidecar](../../debug_output/pc-sequential-closure-20261118/184-final-workspace.png.json),
SHA25670EF6425FA4443FA78AB94090C75B6A5514214A0DDB7805FEB4514C6E1795D55.
TubeKit C:/RayToolSoftWare/TubeKit/TubeKit.exe PID22932/main528096,
rect[2,42,1366,768], PNG1364×726, visible/not minimized. Hai original unsaved
R0/R5, R5 current, all checks OFF, không dotted selection/Results/modal/menu/
editor/mode. Không input sau184. **Next Undo older Add standard part:
DO NOT UNDO.** Wizard80/80/R5/L200/t2/Z0 verified182/183→Cancel184.
Auto nhớ Current/head BC.BM03E.1002/1/1/20 (đổi từ All); Merge restored
0.1/selected/path-only checked. Draw part có thể nhớ Hot-rolled Angle.

[Final windows](../../debug_output/pc-sequential-closure-20261118/FINAL-WINDOWS.json)
/ [processes](../../debug_output/pc-sequential-closure-20261118/FINAL-PROCESSES.json).
User TubeKit và untouched R51 PID22856 giữ mở; không discard unsaved work.
Không GUI launch/termination; owned Draw part editor đóng bằng Confirm.
Không explicit project Save/Export; Draw part log Save không phải disk QA.
Không production source/build/CTest/LaserTubeCam QA/hardware. Đồng bộ cuối chỉ
sửa docs; không relabel native probes trước thành lượt Qt test mới.

## Sources, tools và QA

Manual TubeKit.pdf SHA25625C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8;
text/full PNG theo card, lượt sequential reopen51/52/55/56/57/60. Build match
UNKNOWN. Guarded exact-app fallback + native AX/numeric/plain drag hoạt động;
native screenshot route inherited UNVERIFIED. CUA chỉ audit API, không mutation.
Raw [sequence](../../debug_output/pc-sequential-closure-20261118/) và
[G08](../../debug_output/pc12-g08-same-group-20261118/).
[QA](../../debug_output/pc-sequential-closure-20261118/DOC-QA.json) ghi số ảnh/
receipts/hash/dimensions/missing-frame recovery thực tế, protected reference/
package integrity,13-card field audit/local links/routing. Sidecar mặc định
NOT_RECORDED không được sửa để giả visual QA; inspected-image ledger ghi riêng.
Sequential179 PNG/143 receipts/138 immediate after-images; G0843/35/33.
Tổng222 PNG đã mở trong task liên tục;178 receipts/171 immediate after-images.
Hai guard refusals trước input và năm sent-input recovery không replay.
31–33 overlay/131 pre-repaint được loại khỏi decisive baseline/result.
Final doc QA reopen93/117/161/184; không claim222 visual retests trong phần docs.
Không có script/session còn chạy khi chốt checkpoint.

## Resume

1. Đọc CURRENT/tổng kết, registry, latest status/capability; không chọn
   historical G08 NOT_RUN làm cursor.
2. Giữ gate OPEN nếu điều kiện không đổi. Input mới: audit modifier capability;
   fixture mới: qualify natural collision hoặc independent vector ownership.
3. Trước desktop input: preflight/fresh inventory/capture/view; không dùng lại
   HWND/coordinates/AX indexes từ checkpoint.
4. Sau qualified probe: update card/matrix/status, preserve originals.
   Algorithm/implementation là phase riêng, không tự kích hoạt từ checkpoint.
