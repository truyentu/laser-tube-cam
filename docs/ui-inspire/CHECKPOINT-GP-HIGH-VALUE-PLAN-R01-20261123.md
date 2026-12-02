# Checkpoint — GP high-value R01 planning

Updated: 2026-11-23, Asia/Bangkok.

## Scope và trạng thái

- User yêu cầu: lập plan cho một task khảo sát các phần có giá trị nhất trước.
- Phase: **PLANNED_NOT_STARTED / DOCS_ONLY**. Operational focus `GP-HIGH-VALUE-R01` thuộc master `GP-SURVEY-CLOSEOUT-R01`, [R02](../graphic-process/plans/2026-11-22-gp-remaining-behavior-r02.md).
- [Plan thực thi](../graphic-process/plans/2026-11-23-gp-high-value-survey-r01.md): H0 preflight → H1 Check lead/manual correction → H2 positive nonfinal Delete/nextNest → H3 Arc/Square Segment anchor → H4 QA/handoff. Inline, không agents, không ngắt để chọn GP tiếp theo.
- Scope chính có bốn register IDs: GP-02-CHECK-RED-MANUAL, GP-11-FRESHNESS, GP-08-ARC-ANCHOR, GP-08-SQUARE-SEGMENT. Reserve GP07 placement180/GP01 Corner+Long chưa chạy trong task focus.

## Đã làm và chưa làm

- Đã đối chiếu status/Qt/CURRENT/register cùng native reports W14/R144/R146/W11/W12/R147/R100; đọc lại manual text37/45/46 để thiết kế ca. Không mở ảnh manual/app mới trong planning này; các visual facts đều là inherited evidence.
- Đã định nghĩa câu hỏi, fixture/control, input dự kiến, trial limits, closure và rollback cho từng ca. H3 dùng thay selected subset thay vì lặp full-array60/100 hoặc Max quanh40.
- Chưa có native preflight/input/capture, live process inventory, product/helper/algorithm change, build hay product test mới. Không có closure mới, không cấp design/implementation acceptance.
- Register giữ444:302 RECORDED_BOUNDED/91 inherited/24 OPEN/8 BLOCKED/6 N/A/13 DEFERRED;17/36 W packages DONE_BOUNDED;115 baseline IDs giữ. Full GP survey PARTIAL; Qt UNCHANGED.

## Last actual app state — inherited R147, không phải fresh observation

- [Native report R147](../graphic-process/native-evidence/GP-MASTER-CONTINUOUS-R147-20261123.md) / [checkpoint R147](CHECKPOINT-GP-MASTER-CONTINUOUS-R147-20261123.md).
- Lịch sử: TubeKit PID18940/main16779300/exact `C:/RayToolSoftWare/TubeKit/TubeKit.exe`; R147055 originalArc, tám circles/two ends, không selection/modal/process. Năm ownedFlycut units đã Undo; recipe reopened053 Max200/accuracy0.001/X/SegmentOFF60/SurfaceON, Cancel054.
- SourceArc4/4 và Square2/6 unchecked; hai oldResults402/600 locked/unchecked/Count1/hai placements. Không được dùng số liệu này thay fresh baseline khi thực thi.
- Protected lower history DO_NOT_UNDO; earlierLine+arc/outLine/ProfileON memories outstanding. Nativecapture/client/DPI/monitor inherited UNVERIFIED; main AX history từng stale; guardedPillow và modalAX/value/keys từng dùng được.
- App đã được giữ cho task khảo sát tiếp ở R147, workspace chưa lưu. Planning không launch/close/kill process nào và chưa kiểm lại inventory.

## Action gates và resume

1. Đọc CURRENT, plan focus và OWN-EDITS nếu đã có execution mới hơn; fresh tool/process/window/capture/view trước mọi input.
2. Chạy H0 rồi H1; không lặp auto-adjust branch đã có W14.
3. H2 chỉ thao tác trên temporary ResultA hai placements, positive nonfinal Delete một lần rồi nextNestB, rollback riêng B/Delete/A. Các Delete replies cũ đã dùng. Nếu policy Computer Use hiện hành đòi action-time confirmation, chuẩn bị exact target/ảnh/counters rồi lấy reply mới; routine review không cần hỏi lại.
4. Trong khi H2 chờ reply có thể làm H3 trên source khác; rollback hết own H3 units trước khi trở lại H2. H3: Arc rồi Square, mỗi family một OFF control và tối đa hai ON trials phân biệt. Không suy anchor từ raster hoặc từ kết quả family kia.
5. H4 cập nhật đúng target rows theo evidence, QA và process/history boundary. Task focus có thể kết thúc với explicit unresolved gates; không báo whole GP complete.

## Artifacts và verification

- Mutable: plan focus, master queue, SURVEY_STATUS, CURRENT, PROJECT_STATUS và Qt planning note. Parent R02 được thêm liên kết focus; không đổi historical native reports/cards/register/Remaining/approved bytes.
- Planning QA PASS: paths/local links, JSON/cursor/count invariants và encoding đã kiểm; hashes của19 register/Remaining/cards/latest-native-report files giữ nguyên. Receipt: `debug_output/gp-high-value-plan-r01-20261123/DOC-PLAN-QA.json`. Đây là docs/evidence QA, không phải app/product tests.
- Không rerun `reconcile_and_verify.py` của R147 hoặc one-shot scripts cũ để validate plan.
- Next actual action: H0 fresh preflight. Thời điểm lập checkpoint không có live input đang chạy hoặc pending Delete question mới.
