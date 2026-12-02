# G4 planning preflight — R43 input, chưa implementation

Ngày: 2026-11-14. Scope: lập Plan27 và contract review theo yêu cầu user.
Status: **PLANNING COMPLETE; CONTRACT PROPOSED; G4 OPEN**.

Nguồn: [Plan25](../../plans/qt-cam/25-r5-g0-persistence.md),
[Plan26](../../plans/qt-cam/26-g3-runtime-reconstruction.md),
[G0 decision](../../decisions/2026-11-13-qt-r5-g0-persistence.md),
[R43 evidence](../qt-g3-reconstruction/EVIDENCE.json),
[approval registry](../../APPROVALS.md), [capability status](../../QT_CAPABILITY_STATUS.md).
Exact planning inputs/hashes: [G4-INPUTS.json](G4-INPUTS.json).

## Những gì đã xác minh bằng đọc source

| Seam | Hiện trạng / ảnh hưởng G4 |
| --- | --- |
| `core/toolpath.h` | CLPoint sampled x/a, power “W or %”, không normal/arc; không đủ làm job mới |
| `toolpath/ToolpathStage.cpp` | Overload nhận mapper nhưng bỏ qua, dùng sampled2D; chưa đủ face/normal producer |
| `pipeline/PipelineRunner.cpp` | Chạy tới Kinematics/PostProcess và STEP đọc originalFile; không tái dùng làm primary CAM output |
| `ui/PipelineWorker.cpp` + controller Generate | Queue live TubeDocument pointer; cần immutable candidate và exact token commit |
| DXF reader / ContourBuilder / DxfImportStage | Reader còn Arc/Circle metadata nhưng builder flatten; phải giữ primitive trước mất thông tin |
| `ISurfaceMapper` / `OcctSurfaceMapper` | Round law có convention rõ; rectangular face normal đang dùng dominance heuristic, góc sắc cần split/face |
| `OcctPartBuilder` | Rectangle width theo Z, height theo Y; phải dùng nonsquare fixture để bắt lỗi đảo trục |
| `CompensationStage` / Craft intent | Intent đa dạng nhưng legacy arc lead vẫn line; default kerf/lead không phải assigned intent |
| `job_preview` / `cam_result` | Detached source/stamps/order/placements/repeats có thật; chưa materialize path; fence unconditional |
| `io/LtcpJob` / Reader / Writer / Validation | Experimental flat points, thiếu full provenance/normal/arc/producer; không bật bằng bool |
| `LtcpPreflight` | Budgets có thật; cần mở rộng collection accounting cho segments/evaluation/repeats |
| `ResultExportDialog` / `MainWindow` | Review summary/no-write và legacy G-code route; cần map approved delta rồi thống nhất primary Export |
| Atomic store/project dirty | Có QSaveFile adapter/direct fallback OFF và tests; tái dùng store, không tái dùng Save acknowledgment cho Export |

## Baseline và evidence boundary

- R43 binary hash từ G3 được đối chiếu lại khi tạo planning manifest; kết quả nằm
  trong JSON. R42 và selected baseline manifests được pin read-only.
- Full CTest422/422, helpers54/54, baseline11/11 là **kết quả G3 lịch sử**, không
  phải test run G4. Không rebuild/rerun full regression cho task docs-only này.
- Không mở Qt/TubeKit, không input desktop, không chụp hoặc xem ảnh app mới.
  Không claim native transport, UI match hay geometry G4 đã PASS.
- Không sửa source, approved/prepared packages, installed skills/security/provider;
  không download, xóa, commit, worktree hoặc agents.
- Manual/app evidence của B03/B06 vẫn có authority đúng scope. Contract normal/
  chart/schema là engineering proposal, không gán nhãn OBSERVED TubeKit.
- Không có relevant NotebookLM notebook ID được xác định từ active project docs;
  lượt planning dựa vào code và local decisions. Trước code OCCT specialized API,
  đọc installed7.9 headers/official examples và ghi research receipt.

## Resume

1. Đọc [G4-DRAFT](G4-DRAFT.md) và [Plan27](../../plans/qt-cam/27-g4-job-production.md).
2. Chốt technical decision T02 theo separate G4 gate của G0; chưa bật output.
3. Sau approval: thực thi inline T03→T12 bằng RED→GREEN, checkpoint từng milestone.
4. Nếu cần sửa UI, đọc fidelity/runbook/desktop guidance và review delta trước code.
5. Không lặp G3 QA đã khép chỉ vì session đổi; G4 code changes sẽ có targeted
   regression và exact final binary QA riêng.
