# Checkpoint — PC-09 behavior consolidation

Updated: 2026-11-17, Asia/Bangkok; docs-only closeout, exact verification time
in DOC-QA. Track: Part correction / E1 behavior survey.
Latest user request: “PC‑09 — tổng hợp behavior và chốt các gap còn cần khảo sát.”

## Result

[Summary and backlog](../part-correction/behavior-survey/PC-09-BEHAVIOR-SUMMARY.md)
consolidates15 bounded behavior groups from manual57–58 and16 existing native
evidence reports. MANUAL/OBSERVED/INFERRED/PROPOSED/OPEN remain separate.
Recorded basic scope coverage includes Current/Part/Nest, Selected/All, multiple
placements, source↔existing nests, tested Nest Lock and overlap. It does not
establish universal eligibility, internal deduplication or CAM no-repeat.

Two P1 follow-ups define the finite remaining core survey:

- PC-09-G01: numeric validation, eight probes for length/tolerance0/negative in
  Equal/Max, effective-versus-entered values, valid control/Cancel/reversal.
- PC-09-G02: positive boundary/count, seven probes on nominalH135 with fixed
  tolerance0.01: Equal44.9/45/45.1 plus length135/136 in each mode.

G03–G06 (Save/Open, geometry/readback, eligibility/scope extensions and extra
process/dependency cases) are P2. R01–R05 retain algorithm/data/CAM questions
for later engineering. These proposed cases are NOT_RUN. No universal ceil
formula is established by the existing mixed-tolerance Equal cases.
The summary defines recorded versus OPEN closure gates; P1 blockers keep PC-09
PARTIAL rather than silently declaring the full feature complete.

Corrected stale current PC-09 entries in the behavior matrix/card/fixture note
and actual status/QT-G07 rows. No Qt capability upgrade: PC-09 E1_NATIVE_PARTIAL,
producer unavailable; no implementation/OCCT/TDD work. Part correction remains
NOT_REVIEWED in [APPROVALS](../APPROVALS.md); registry/approved/prepared bytes
were not edited.

## Verification scope

Documentation-only; no new app input/capture/run, GUI launch/close, Save/Export,
production source/build/test or LaserTubeCam runtime QA. Six existing PNGs
reopened: manual full57/58, C-edge60, snapped2D45, process35a and overlap39.
Not a reinspection of every PNG from every historical run. Manual text57/58
also reread. Native capture remains historical UNVERIFIED; authorized fallback
evidence is not upgraded. Edition/build/client/DPI parity not rechecked.
[DOC-QA](../../debug_output/pc09-behavior-summary-20261117/DOC-QA-r01.json)
records source/report/image hashes, current links/rows, finite backlog checks
and fresh read-only process inventory. Do not rerun historical sync scripts;
they can overwrite current pointers. This run's sync script is one-shot too.

## Last visually inspected app boundary — inherited, not a new observation

2026-11-17 23:17:44 Asia/Bangkok, overlap final38:
Circle D100 L302/X1, three original results, second active, first locked,
checks OFF, scratch absent, no modal. SHA256
`447185E3B57006D7F913790E9FB72D650B2FBBC67D929E52BCA67F7EB687A160`.
No input after overlap37 or in this docs task. Cleanup complete; next Undo is
older Contour vector edit: **do not Undo further**. Last restored form was
Current/All-only40/0.01 then Cancel; no current/future form state claim.
TubeKit19852/main134390, exe `C:/RayToolSoftWare/TubeKit/TubeKit.exe` and
untouched LaserTubeCam R51 PID22856 are user-owned/retained. Fresh CIM process
inventory is read-only and does not prove current canvas/modal state.

## Resume

1. Read CURRENT/latest PROJECT_STATUS/QT_CAPABILITY_STATUS and the summary.
   Consolidation is complete; do not replay old survey or cleanup.
2. Next bounded native task is **PC-09-G01 — Segment length/Tolerance validation**.
   Use the eight-row proposed matrix; it has not started.
3. Obtain fresh inventory/capture/view and actual tool capability before input;
   do not reuse handles, coordinates, receipts or source snapshots as input.
4. Record G01 outcomes and blockers, then assess G02. Keep P2/research questions
   explicit without automatically opening more scope permutations or E2/code.

Previous: [overlap](CHECKPOINT-PC-R01-E1-PC09-OVERLAP-CURRENT-NEST-20261117.md).
