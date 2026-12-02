# UI Inspire checkpoint — Part correction R01

Updated: 2026-11-16, Asia/Bangkok  
Scope/track: `TK-PART-CORRECTION-013` · `PC-R01-P1`  
Phase: **review-ready / waiting for exact design approval**

## Handoff from View

The approved `VW-R01-P1` View supported scope is the previous verified
checkpoint. R51 remains authoritative for View on
`laser-tube-cam-ui-r51.exe`, SHA256
`C07C9F45B4C61289CFA91C4C0ABDD097DC7F047DA86586A4C61049113B169947`:
726/726 serial CTest, 29/29 View states, 6 VW contracts and 74/74 focused
View/Merge/JobExport/CamViewer checks. Do not reopen View or infer native scene
parity from that result.

## Part correction source/package

- Exact package: [PC-R01-P1 review](../drafts/tubekit-part-correction/R01/review/PC-R01-P1/REVIEW.html)
- Handoff: [HANDOFF-PART-CORRECTION-R01](../HANDOFF-PART-CORRECTION-R01.md)
- Spec: [PC-R01-P1 SPEC](../drafts/tubekit-part-correction/R01/review/PC-R01-P1/SPEC.md)
- Contracts: [FUNCTIONS.json](../drafts/tubekit-part-correction/R01/FUNCTIONS.json)
- Source study: [Part correction source study](../ui-reference/tubekit/PART-CORRECTION-R01-source/SOURCE-STUDY.md)

Package facts already verified:

- 27 states and 14 contracts `PC-01…PC-14`.
- Section: `PC-01…PC-03` (R corner adjust, Mirror, Rotate/Re-rotate).
- Curve: `PC-04…PC-11` (Draw text, wrapping line, Curve segment, Merge
  connecting line, Break up, Split long hole, Replace as line, Quick set
  special toolpath).
- Collision: `PC-12…PC-13` (Auto anti-collision, Manual modify contour vector).
- Transaction/dependency boundary: `PC-14` (atomic commit, stale/context,
  locked Results and dependent-cache invalidation).
- Manual pages 51–62 and native source images were surveyed; native Computer
  Use is `UNVERIFIED` after OS error 3, with authorized exact-app GDI evidence.
- Authoring/browser QA: 155/155 checks, 27/27 captures, exact-package smoke
  38/38, 199 artifact hashes and 14 selected baseline checks PASS. Snapshot
  SHA256: `6B939257C83E69E16353BFA8B2A63D9231A6E9BB9CC6899A8EF477378D1BFF5F`.

## Approval and implementation boundary

The active registry still records `TK-PART-CORRECTION-013` as
`layout=NOT_REVIEWED`, `functions=NOT_REVIEWED`, with `PC-01…PC-14` unreviewed.
The prepared HTML is a **target design proposal**, not TubeKit native parity,
Qt implementation acceptance, geometry/collision solver acceptance or hardware
authorization. No approved package or prepared bytes may be edited.

The HTML only stages local intent/diagrams. It does not provide font outlines,
surface projection/UV seams, curve topology and provenance, long-hole
segmentation, special-toolpath production, head-envelope geometry, collision
detection, vector interpolation, persistence or real project mutation.

## Resume sequence for the next section

1. Read `START-HERE.md`, this checkpoint, `APPROVALS.md`, the exact PC-R01-P1
   package and `HANDOFF-PART-CORRECTION-R01.md`.
2. Review the 27 exact states and all `PC-01…PC-14` contracts. Keep
   `OBSERVED`, `MANUAL`, `PROPOSED`, `APPROVED` and `OPEN` separate.
3. If the user explicitly approves this exact package, record the decision and
   freeze a new baseline; otherwise do not start Qt implementation.
4. After approval, write a Qt/producer implementation plan with small slices,
   tests and rollback/atomicity rules. Start with the lowest-risk supported
   geometry producer and `PC-14` transaction guards; do not claim unsupported
   collision or surface features by rendering an HTML fixture.
5. For each implemented slice, build the new fixed executable, run relevant
   tests, capture the exact final binary at 1366x768/DPR1, inspect against the
   selected baseline and update capability/evidence only after fresh checks.

## Current app/process boundary

The user-requested R51 desktop sample remains retained for review:
`laser-tube-cam-ui-r51.exe`, PID `22856`, modified/unsaved Circle D100/t2/L100,
no Result or committed Craft scene. User TubeKit remains PID `19852`.
There is no pending input or modal. Re-inventory before any future desktop
action; do not reuse old handles, coordinates or snapshots. Preserve the
modified sample until the user decides whether to close/discard it.

## Claims deliberately not made

The prepared design package remains `NOT_REVIEWED`; the separate pc-r01 candidate
implements only the bounded UI and PC-14 transaction slice. Part correction is not
accepted for OEM geometry, persistent disk workflow, Machine or hardware use.

## Implementation continuation — 2026-11-15

The user subsequently approved the Approach 2 design/plan and authorized TDD/code.
That continuation is recorded in [R01 implementation verification](../reviews/qt-part-correction/R01-IMPLEMENTATION-VERIFICATION-20261115.md)
and [CURRENT](CURRENT.md). The side-by-side candidate
`laser-tube-cam-ui-pc-r01.exe` implements the bounded UI/PC-14 transaction slice;
serial CTest is 739/739 PASS and focused verification is 126/126 PASS. The
original prepared PC-R01 package remains immutable; this implementation result
does not upgrade the historical design package to OEM/native/geometry or
hardware acceptance. Native CUA remains UNVERIFIED and the final maximized
capture is CLIENT_CONTEXT_MISMATCH against 1366×768/DPR1.

## Fresh direct app comparison — 2026-11-15

The retained user-owned `laser-tube-cam-ui-r51.exe` was inspected directly at
PID22856/HWND43519580 with a fresh exact-build fallback capture. Its Part correction
group is present but disabled in the current Circle D100/t2/L100 source-only context:
`Part context · no result selected`, `0 selected · 2 source contours`, no nesting
results. TubeKit PID19852 was inspected directly with fresh guarded captures; its
live workspace exposes the 4 Section / 8 Curve / 2 Collision entries and the known
destination forms. The separate `pc-r01` candidate exposes those exact menus/forms
and PC-14 guards; its producer gates remain unavailable. See [direct comparison](../reviews/qt-part-correction/R01-DIRECT-COMPARISON-20261115.md)
and [matrix](../../debug_output/part-correction-direct-compare-20261115/DIRECT-COMPARISON.json).

Native CUA capture timed out on first attempt, retry, and one reset, so native
transport remains **UNVERIFIED**. Fallback PNGs were opened and sidecars preserve
exact executable/PID/HWND/bounds/hash. No user process was closed or mutated.

## Behavior survey continuation — 2026-11-16

The active scope is now the mutable Part correction behavior survey described in
`docs/part-correction/`. PC-10 Replace as line has a controlled native fixture
run in `docs/part-correction/native-evidence/PC-10-replace-as-line-20261115.md`:
TubeKit accepted the deterministic 80 × 80 × 200 mm STEP fixture, required a
contour selection in the 3-D viewport, produced a no-op for H-wide at 0.199 mm
and a successful command at exact 0.200 mm, and matched H-narrow at 0.199/0.200
mm. Exact endpoints, provenance, mixed selection, CAM invalidation and
persistence remain OPEN. No source or Qt code changed.

Current process boundary: user TubeKit PID `19852`/HWND `134390` remains open;
two PC-10 scratch copies plus one PC-02 asymmetric fixture are in memory. The
PC-02 fixture is current in the viewport, no row checkbox is selected, and no
modal is open. The inspected PNGs use the authorized exact-app fallback because
native CUA screenshot transport remains UNVERIFIED. Do not interpret this
evidence as approval of the prepared PC-R01 package or as native OEM geometry
parity.

## Behavior survey continuation — PC-02 Mirror — 2026-11-16

The next E1 function is recorded in
[PC-02 native evidence](../part-correction/native-evidence/PC-02-mirror-20261116.md)
and [PC-02 behavior card](../part-correction/behavior-survey/PC-02-mirror.md).
Manual page 52 and the live TubeKit confirmation identify the fixed `YOZ` plane.
The asymmetric fixture produced a successful `Mirror YOZ` branch with
reversible marker movement; `No` preserved the displayed state. A second
successful run with no row checkbox selected moved the current part back, so
current-part scope is observed/candidate-inferred. Exact frame mapping,
provenance, unsupported branches, CAM invalidation and persistence remain OPEN.
No source, Qt, approved/prepared package or hardware state changed.
