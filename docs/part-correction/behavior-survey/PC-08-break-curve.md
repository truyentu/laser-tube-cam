# PC-08 — Curve tool → Break up the curve — behavior card

## Current sequential result — 2026-11-18

**RECORDED_BOUNDED**. [Native report](../native-evidence/PC-08-rounded-multiselect-20261118.md).
Rounded hot-rolled Angle50×50/t5/r1=10/r2=2/L100; select both ends, one Break→four independent outputs; one Undo/Redo covers both. Visible solid radii retained; exact arc ownership/trim/oblique extension OPEN.
[13-function summary](SURVEY-CLOSURE-20261118.md) / [matrix](FUNCTION-MATRIX.md).
Native PID22932/main528096; exact-app fallback/native AX, native screenshots
UNVERIFIED. No new LaserTubeCam producer/build/test or approval upgrade.
Earlier context/PIDs/next-cursors below describe historical runs.

Date: 2026-11-16, Asia/Bangkok.  
Survey status: `EVIDENCE_READY` for bounded L/U/H workflow; exact I/H taxonomy,
geometry and producer gates remain `OPEN`.

## 1. Scope and source identity

- TubeKit: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID19852/HWND134390;
  current build/About not rechecked. User instance reused.
- Manual physical/printed page57 section5, text and full PNG opened. PDF SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- [H steel return-pass](../native-evidence/PC-08-break-curve-h-steel-20261117.md)
  adds bounded selected-end success; H/I naming correspondence remains INFERRED.
  18-Nov docs-only review reconciles this existing result; no new app/test.
  Historical cursor: [PC-05-G01 attempts](../native-evidence/PC-05-wrapping-line-shift-20261118.md), effect OPEN; next proposed PC-04-G04.
- [Native matrix](../native-evidence/PC-08-break-curve-20261116.md),
  [fixture](../fixtures/PC-08-break-curve-fixture.md),
  [raw evidence](../../../debug_output/part-correction-behavior-pc08-20261116/).
  54 inspected PNGs, 50 guarded fallback attempts, one native recovery Escape.
- Fresh source reads: `src/ui/PartCorrectionFlow.cpp`, `RibbonToolbar.cpp`,
  `MainWindow.cpp`, `dialogs/PartCorrectionDialogs.cpp`. No source edits or
  fresh LaserTubeCam run. Native screenshot UNVERIFIED; exact-app fallback used.
- Source solids: mm, +X extrusion200, Y80/Z60/wall4. Native frame and numeric
  toolpath endpoints not measured; source frame is not assumed OEM frame.

## 2. Function intent

| Field | Value | Class | Locator |
|---|---|---|---|
| Goal | Divide a cutoff path on angle/channel/I and similar profile stock into independent toolpaths for further editing | `MANUAL` | page57 section5 |
| Tested eligible input | Selected current Angle steel/U steel end contour | `OBSERVED` | native15–18,31–33 |
| Output | L near end: two independent paths; U near end: three, each with its own start marker | `OBSERVED` | native18–20,33–35 |
| Follow-on editing | Curve segment can subdivide the separated U web | `OBSERVED` | native37,42–43 |
| Exact representation | May separate face-owned cutting spans; native storage/junction rules unknown | `INFERRED/OPEN` | fixture counts/selection only |

## 3. Availability and preconditions

**MANUAL:** angle steel, channel steel, I steel and similar plate/profile stock.

**OBSERVED:** L and U imported with recognized native types and thickness4;
their library checkboxes remained unchecked. Selecting one end contour before
the command is sufficient; only that end changes. On supported L, no selected
curve logs command/Cancel and changes no visible path. An output L leg selected
alone also no-ops. Selected original irregular and I-shaped Free-shaped
contours no-op; no unsupported-profile dialog seen.

**OBSERVED supplement:** native Draw part H steel selected end yields four
independent outputs and one Undo restores it; linked return-pass above.
Manual I-steel ↔ UI H-steel correspondence remains INFERRED.

**OPEN:** other H/I dimensions/orientations, multi-selection/batch/all-part,
empty library, hidden layers, sampled parts, other profiles and Result/locked
contexts. No machine/head parameter was entered in these tested branches.

## 4. Native workflow matrix

| Step | Actual behavior | Evidence |
|---|---|---|
| Select input | Clicking a near leg selects the whole original end contour | L15; U31 |
| Open | Curve tool → Break up the curve | L17–18; U32–33 |
| Parameters / Confirm | No parameter form; direct immediate operation | L18; U33 |
| Success | New independent start markers; other end remains a single path | L18–20; U33–35 |
| Further edit | U web accepts PC-06 split; retained after Escape | U37,42 |
| No match | Command + Cancel; no added start | 02,05,22,26,53 |
| Undo | One Undo per Break; separate Undo for later PC-06 split | 23,43–44 |
| Cancel | No staged PC-08 Cancel surface observed; use Undo after success. Log `Cancel` on no-match is not a user Cancel action | 18,22–23,33,44 |

## 5. Parameter contract

No numeric or scope parameter UI observed for this immediate command.
Selection is the tested scope. There is no evidence for a user-selected split
point, equal length or distance threshold; those belong to other commands or
remain unknown internally.

## 6. Geometry behavior

Before: native recognized L end has one path with two labeled subspans; U has
one path with three. Both have another independent end path at the other end.

After: L selected end has starts1/2 and far end renumbers2→3. U selected end
has starts1/2/3 and far end renumbers2→4. One L leg or U web can be selected
alone; the solid silhouette remains visibly unchanged at this camera.

| Assertion | Result | Evidence class | Limit |
|---|---|---|---|
| L selected end path count | 1→2 | `OBSERVED` | sharp 80×60/wall4 fixture only |
| U selected end path count | 1→3 | `OBSERVED` | same dimensions only |
| Other end | still displayed as one path with multiple subspans | `OBSERVED` | not separately picked after Break; not all-ends/batch scope |
| Independent edit | U web→two portions with PC-06; one extra start | `OBSERVED` | split pixels, not model parameter |
| H steel (manual I-steel correspondence) selected end path count | 1→4 | `OBSERVED` | default Draw part H steel W100/H100/R5/d1=d2=8; far start renumbered 2→5; one label obscured |
| Endpoint coincidence, lengths, overlap/gap and junction trim/offset | unmeasured | `OPEN` | images cannot establish coordinate preservation |
| Native algorithm is a generic CAD edge explode | not established | `OPEN` | cannot derive from name or counts |

This survey does not prove a geometry-preserving topological split. Junction
geometry, face boundaries, thickness corrections, direction and arc/fillet
handling need measured before/after native data before a producer is coded.

## 7. Metadata and dependency behavior

- **OBSERVED:** outputs remain green; numeric start labels are regenerated.
  A single Undo restores each successful operation, including selection of
  the original multi-span contour. No-op does not require a separate Undo.
- **OPEN:** stable source IDs/provenance, layer ID inheritance, lead/process/
  intersection ownership, revision/epoch, CAM invalidation/rebuild, grouped
  scope, Redo and Save/Open. Green color and ordinals are not data read-back.
- Cleanup: both Break results, one extra Curve segment result and all three
  scratch imports undone. Files retained. Original irregular Part current;
  no selection/modal/active mode. Session history/log and camera differ.

## 8. Branch matrix

| Branch | Native result | Status |
|---|---|---|
| Recognized L / one selected end | two independent leg paths; Undo restores | `OBSERVED` |
| Recognized U / one selected end | three independent span paths; web selectable/subdividable; Undo restores | `OBSERVED` |
| Empty selection on recognized L | command + Cancel, no change visible | `OBSERVED` |
| Already separated L leg | command + Cancel, no additional split | `OBSERVED` |
| Selected irregular Free-shaped contour | no-op | `OBSERVED` |
| I-shaped STEP under Auto | direction not recognized | `OBSERVED`, import gate |
| I-shaped STEP under X | Free-shaped/thickness0; Break no-op | `OBSERVED`, not an H/I parity test |
| Draw part H steel → Break selected end | four independently selectable outputs; one Undo restores | `OBSERVED`, bounded success |
| Recognized I/H steel with other dimensions/orientations, rounded/oblique/stepped cutoffs, interior holes, mixed selection | not tested | `OPEN` |
| Stale/locked Result, actual process data, persistence | not tested | `OPEN` |

## 9. Algorithm boundary and target delta

**MANUAL:** profile cutoff decomposition, then split/merge editing.
**OBSERVED:** direct selected-contour command, L/U/H independent outputs,
no-match/Undo and subsequent U web split. **INFERRED:** decomposition depends
on recognized profile/face semantics. Neither internal code nor an exact
geometry formula has been recovered.

**PROPOSED LaserTubeCam, before implementation:** typed source Part context,
stable selected path/span IDs, recognized profile and section/face ownership;
return independently editable cutting paths, measured endpoint policy,
source-span provenance, per-span metadata, affected IDs and structured no-op/
unsupported diagnostics. Use one PC-14 atomic commit per successful invocation,
one Undo and dependent-CAM invalidation; no revision on no-op. Resolve I and
junction geometry first. OCCT may supply geometry/topology operations, but no
API/algorithm is selected here; classification, process and transaction logic
also belong to the application.

**Fresh source finding:** BreakCurve remains unavailable in PartCorrectionFlow
because its topology producer is missing. Its existing MainWindow route opens
the generic staged PartCorrectionDialog with disabled Confirm. Native Break
is immediate in the tested branches. Reconcile that workflow delta before
binding a producer; this research neither edits the prepared package nor grants
new design approval.

## 10. Acceptance gate

- [x] Manual text + full image and fresh app baseline inspected.
- [x] Successful recognized L/U mutations, independent selection and Undo.
- [x] Empty/already-separated/Free-shaped no-match branches.
- [x] Subsequent PC-06 edit and separate Undo on U output.
- [x] Native Draw part H steel branch and four-output Break success documented;
      manual I-steel ↔ UI H-steel naming remains explicitly inferred.
- [x] Recovery, scratch restoration and process inventory recorded.
- [ ] Exact H/I taxonomy and broader profile/selection branches.
- [ ] Exact before/after endpoints/junctions/tolerances measured.
- [ ] Actual provenance/process metadata and Result/CAM verified.
- [ ] Redo/Save/Open, typed producer contract and RED/GREEN integration.

Final classification: bounded `MANUAL` + `OBSERVED`; face decomposition and
manual-I/UI-H naming `INFERRED`; exact geometry/process/persistence/producer
`OPEN`.
Next ordered survey: **PC-09 — Split long hole** / remaining E1 behavior gaps.
