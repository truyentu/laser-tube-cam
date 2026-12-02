# PC-09 — Curve tool → Split long hole — behavior card

Updated: 2026-11-18, Asia/Bangkok. Survey status: `E1_NATIVE_PARTIAL`.
[Behavior summary/gaps](PC-09-BEHAVIOR-SUMMARY.md),
[G01 validation](../native-evidence/PC-09-split-long-hole-validation-20261118.md) and
[G02 boundary evidence](../native-evidence/PC-09-split-long-hole-positive-boundary-20261118.md).
Finite core gates C01–C05 RECORDED BOUNDED; G01 eight zero/negative editor
probes and G02 seven positive probes recorded. H135/tol0.01: Equal44.9→4
visible portions,45/45.1→3; Equal135/136 and Max135/136→whole. H145 whole;
Max40 control and per-mutation Undo recorded. Overall E1_NATIVE_PARTIAL with
P2/research OPEN, no global formula/producer/Qt upgrade. E1
[cross-function coverage review](E1-COVERAGE-REVIEW-20261118.md) now recorded
(docs-only); PC-05 direction/routing remains OPEN; PC-04 grouping/G06 scope recorded. [Post-G06 review](E1-REMAINING-GAPS-POST-G06-20261118.md) selects PC-11-G01 R0/R5 eligibility, NOT_RUN. No automatic PC-09 P2/algorithm/code.
The recognized-tube success, Equal ratio slice, bounded Equal/Max tolerance
matrix and a C-edge/coordinate slice are observed. H135 shows three C/U paths
plus a terminal four-side selection; internal divider coordinates are measured.
Preassigned-process slice: H135 loses its visible Microjoint and previous
Lead/start geometry and changes yellow→green; unsplit H145 keeps its process
marks. Undo restores them; Redo repeats reset. Internal topology, complete outer
spans/global frame, general numeric policy and internal metadata remain OPEN.
The application-scope slice covers Currently displayed, Part list and Nest
list, including Selected/All differentiation across distinct eligible parts
and two distinct eligible nesting results. Same-source Nest/Selected Split
changes only N2; original library source and other N1 stay whole, including
after context switching; one Undo restores N2. Reverse source→existing nests
slice: Part/Selected only splits the source; existing N1/N2 stay whole; source
revisit retains Split and one Undo restores. Three-placement Nest/Selected
slice: all six holes split in one command; one Undo restores all. Per-placement
Current/Selected slice: only P1 selected H135 gains three dividers; companion
and P2/P3 stay visibly whole, downstream labels renumber; one Undo restores.
Three-placement Current/All control: result checks OFF/no contour selected;
all six holes gain three dividers each, one Undo restores all. Geometry-only
before/Split/Undo frames distinguish actual dividers from numbering/markers.
Overlapping Current/All + Nest/Selected on the same checked nest matches the
Current/All-only control in visible geometry/labels, with one Undo per command.
No extra visible segmentation is observed; internal deduplication/invocation
count and CAM cut repetition are unproven. Controlled transforms and other
combined/hidden scopes remain OPEN.
Nest Lock slice: the same scratch nest splits under locked+checked Selected,
unlocked+checked Selected and locked+unchecked All; Lock is retained in locked
cases, and one Undo restores each Split. Other Lock contexts remain OPEN.
No algorithm/producer implementation is included.

## 1. Scope and source identity

- Manual: TubeKit.pdf, physical/printed57–58, section6; text and full PNGs opened.
  SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- Native app: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, user PID19852,
  main HWND134390, `EmpowerTubekit`, main1364×726. Installed build not rechecked.
- Current [G02 positive boundary evidence](../native-evidence/PC-09-split-long-hole-positive-boundary-20261118.md),
  [G01 validation evidence](../native-evidence/PC-09-split-long-hole-validation-20261118.md),
  [overlap evidence](../native-evidence/PC-09-split-long-hole-overlap-current-nest-20261117.md),
  [all-placement evidence](../native-evidence/PC-09-split-long-hole-placement-current-all-20261117.md),
  [selected-placement evidence](../native-evidence/PC-09-split-long-hole-placement-current-selected-20261117.md),
  [three-placement evidence](../native-evidence/PC-09-split-long-hole-multiplacement-20261117.md),
  [source→existing nests evidence](../native-evidence/PC-09-split-long-hole-source-to-nests-20261117.md),
  [Nest Lock evidence](../native-evidence/PC-09-split-long-hole-nest-lock-20261117.md),
  [same-source evidence](../native-evidence/PC-09-split-long-hole-same-source-20261117.md),
  [process-loss evidence](../native-evidence/PC-09-split-long-hole-process-20261117.md),
  [multi-container evidence](../native-evidence/PC-09-split-long-hole-scopes-multicontainer-20261117.md),
  [application-scope evidence](../native-evidence/PC-09-split-long-hole-scopes-20261117.md),
  prior [C-edge / coordinate evidence](../native-evidence/PC-09-split-long-hole-cedge-20261117.md),
  prior [Equal ratio evidence](../native-evidence/PC-09-split-long-hole-equal-ratio-20261117.md),
  prior [precision evidence](../native-evidence/PC-09-split-long-hole-precision-20261117.md)
  and [fixture](../fixtures/PC-09-split-long-hole-fixture.md).
- Raw precision run: `debug_output/part-correction-pc09-precision-r01/`;75 PNGs,
  74 inspected,61 fallback action receipts plus AX-only edits.
- Equal-ratio run: `debug_output/pc09-equal-ratio-20261117/`;47 PNGs opened,
  with guarded exact-app fallback receipts and sidecars/hash checks.
- C-edge run: `debug_output/pc09-cedge-20261117/`;58 native PNG/sidecars,
  54 receipts and derived crops. Selected inspected images are listed in its
  DOC-QA-r01.json; hash verification is distinct from visual review.
- The earlier Equal40 follow-up remains preserved at
  [native evidence](../native-evidence/PC-09-split-long-hole-equal40-20261117.md).
  The new Equal-ratio run adds H135 and H145 non-integral ratios with
  independently selectable H135 output.
- Native screenshot transport UNVERIFIED after bounded recovery;
  authorized exact-app Pillow/GDI screenshots were opened.
- Historical [initial run](../native-evidence/PC-09-split-long-hole-20261116.md)
  and [Flat-steel return-pass](../native-evidence/PC-09-split-long-hole-returnpass-20261116.md)
  remain preserved. Their classifier/axial-remainder interpretations are superseded.
- No new LaserTubeCam source inspection/build/test/runtime QA in this run.
  The existing source audit still records an unavailable long-hole producer.

## 2. Function intent

| Field | Behavior | Class |
|---|---|---|
| Goal | Divide a tube-surface hole spanning a long OEM Y distance into smaller cutting portions | MANUAL57 |
| Strategy | C-type common-edge cutting avoids Y-direction pull-back/repositioning | MANUAL57 |
| Eligible tested input | Selected10 mm-wide axial120/125/135/145 mm rectangular holes on recognized80×80/R0/t2/L200 tube | OBSERVED; full eligibility rule OPEN |
| Output | Multiple independently selectable segments, additional starts/dividers | OBSERVED |
| Process consequence | Previously set process may be lost; tested H135 loses visible Microjoint/old Lead effects and yellow color; H145 control retains effects; Undo/Redo reverses/repeats | MANUAL + OBSERVED bounded case; internal per-field remap OPEN |

## 3. Availability and preconditions

**OBSERVED:** Part correction → Curve tool → Split long hole opens
`Long hole segmentation`. The tested scope is Currently displayed / Selected,
Part list and Nest list unchecked. No checked library row was needed in the
successful current-Part cases. H120 or H125 was selected directly on the face.

**OBSERVED:** the same STEP previews as Flat steel in Auto, but selecting
Tube extension Z recognizes the expected rectangular tube. Header after import:
80×80, R0, thickness2, length200 mm. Correct axis resolves this fixture's
recognition problem; it does not recover the complete TubeKit classifier.

**Historical OBSERVED:** empty/nonmatching selection and selected short10 mm
contour on a recognized tube can close with command + Cancel and no visible delta.
Flat-steel tests include both success and no-op. Wrong classification alone is
not an established explanation for all earlier no-ops.

**OPEN:** round/other profiles, curved/nonrectangular holes, seam/cross-face
holes, mixed selections, hidden items, untested Lock contexts, other combined scopes
and internal source-Part/Nest-instance ownership. Bounded propagation and
Nest Lock cases are below.

### 3A. Application-scope behavior — 2026-11-17

See the [initial scope evidence](../native-evidence/PC-09-split-long-hole-scopes-20261117.md)
and [multi-container continuation](../native-evidence/PC-09-split-long-hole-scopes-multicontainer-20261117.md)
for inspected frames, controlled contexts and hashes.

| Scope | Selected | All | Observed container rule |
|---|---|---|---|
| Currently displayed | Only the selected H135 changed; H145 stayed whole | Both displayed H135 and H145 changed | Current scope follows displayed geometry; Selected follows the dotted contour, All enumerates eligible holes in the displayed part |
| Part list | Checked-C positive/excluded-C negative controls: displayed C stays whole when only A is checked | Fresh A+C imports: unchecked displayed C also splits when only A is checked | Reads part-tree checks for Selected; All reaches an unchecked eligible library part |
| Nest list | Only C result checked, A active: A stays whole; C splits | Same checks: both A and C results split | Result-row checkbox controls Selected; active highlight/display is independent. Both scratch results unlocked |

The scope checkboxes are independent, and the Selected/All values persist when
the dialog is reopened. Equal40/tolerance0.01 and the process-loss warning were
unchanged across the matrix. Each confirmed mutation is one Undo action.

**OBSERVED:** Current/Selected is contour/display based; Part-list scope reads
the left-tree checkbox; Nest-list scope reads the result-table checkbox.

**INFERRED (bounded):** each scope invokes the same long-hole segmentation on
the qualifying holes within its selected container. The visible 1–10 label
pattern in All/Part/Nest results is not an internal topology or ID contract.

The Part negative control ended Cancel with A already displaying expanded
labels; it is not a fresh successful A-only split proof. The distinct-C
controls and fresh-All proof establish the bounded Part scope distinction.
The two-nest run separately shows successful Selected-C and All-A+C mutations,
each removed by one Undo. Same result titles are distinguished by prepared
source, row position and hole placement, not title alone.

### 3B. Same source in two nests — 2026-11-17

[Controlled evidence](../native-evidence/PC-09-split-long-hole-same-source-20261117.md):
import once, source total1→N1, temporary lock N1, same source total2→N2,
unlock N1. Both nests contain one placement and are unlocked; only N2 checked.
Nest/Selected only, Equal40/tol0.01 splits both holes in N2. Activating N1 shows
whole holes; activating the original library source shows whole holes. Revisit
N2 retains split; one Undo restores it. Source checkbox is checked but Part
scope is off. **OBSERVED:** no visible nest→source/other-nest propagation in
this case. **INFERRED:** isolated edited path representation; internal deep
copy/copy-on-write/IDs are unproven.

The reverse direction is now recorded separately in3D below.
Three-placement Nest/Selected enumeration is recorded in3E below.
Current/Selected on one of three placements is recorded in3F.
Three-placement Current/All control and one overlapping scope case are now
recorded in3G/3H. **OPEN:** controlled transforms,
other mixed checked scopes, hidden eligibility/other Lock contexts,
process/Result/CAM invalidation and persistence. Visible selection/label counts
do not establish identity, deduplication, enumeration order or atomicity.

### 3C. Nest Lock eligibility — 2026-11-17

[Controlled Lock evidence](../native-evidence/PC-09-split-long-hole-nest-lock-20261117.md):
one recognized80×80/R0/t2/L200 source, Auto nest Part only, one placement.
Only Nest scope on, equal parts40/tol0.01 throughout. Same nest, sequential
tests with Undo restoring whole holes before each next case:

| Lock / row check | Nest scope | Result — OBSERVED |
|---|---|---|
| Locked / checked | Selected | Both holes split; Lock stays checked; one Undo restores holes and keeps Lock |
| Unlocked / checked | Selected | Matching visible segmentation; one Undo restores |
| Locked / unchecked | All | Both holes split; Lock stays checked; one Undo restores holes and keeps Lock |

**OBSERVED:** Nest Lock does not exclude this eligible result from either
tested Nest scope. Result-row checked state remains independent from Lock.
**INFERRED:** Lock is operation-specific, not a blanket read-only gate.
MANUAL57–58 does not define Lock eligibility. No exact vector comparison,
internal ID/policy, locked Current scope, hidden/stale/busy result or other
profile inference. Scratch splits/nest/import undone; original Circle restored.

### 3D. Original source to existing nests — 2026-11-17

[Controlled reverse-direction evidence](../native-evidence/PC-09-split-long-hole-source-to-nests-20261117.md):
one source imported once; total1→N1, temporary N1 Lock, same source total2→N2,
then unlock N1. Both nests have one placement and are unlocked/checks off.
Only scratch source checked in Library. **Part-list/Selected only**, Currently
displayed and Nest scopes off, Equal40/tol0.01: source37 splits both holes.
Opening N1 at38 and N2 at39 shows two whole holes in each. Actual source
revisit42 retains Split; one Undo43 restores its whole holes.40/41 only select
the source row while N2 remains displayed; they are not revisit evidence.

**OBSERVED:** no visible source→existing nests propagation in this case.
Together with3B, both directions show bounded visible non-propagation.
**INFERRED:** independently editable path representations in the tested
contexts. Internal deep copy/copy-on-write/shared data/IDs are unproven.
Manual57–58 does not define propagation. Scratch Split/two nests/single import
undone; final47 restores original Circle Result. No Save/Export/persistence claim.

Three-placement Nest/Selected enumeration is recorded in3E; per-placement
Current/Selected in3F. Controlled transforms, combined/hidden scopes, other Lock
contexts and internal process/provenance/Result/CAM effects remain OPEN.

### 3E. Three placements of the same source in one nest — 2026-11-17

[Controlled evidence](../native-evidence/PC-09-split-long-hole-multiplacement-20261117.md):
one source imported once, quantity3. Auto nest Part only, stock6000/interval2/
tail0 gives Count1/Part number3/L604 X1; one unlocked scratch result, only it
checked. No contour selected. Nest/Selected only Equal40/tol0.01 changes both
holes on all three placements. Visible terminal labels4/8/12 become10/20/30;
derived14/21 comparison shows each placement's before/after. One Undo23 restores
all six whole holes and the original label pattern; nest retains three placements.

**OBSERVED:** all three placements participate in this successful Nest/Selected
command, with similar visible segmentation patterns and one Undo restoring all.
**INFERRED:** enumeration covers qualifying holes across placements in the
checked result. Exact vector equality, topology/IDs/sharing, field propagation,
partial-error rollback and internal atomicity remain OPEN. Native labels overlap
and are not independently measured path-count evidence. P3's slot pair looks
reversed relative to P1/P2; Auto rotation was allowed, but no pose matrices or
controlled transform cases were measured. Manual57–58 does not define enumeration.

26 app PNG/sidecars plus one derived comparison opened;22 guarded receipts,
all after-images. AX quantity timeout07→08 UNKNOWN_NO_REPLAY; fresh08/09 proves
3/3,11 proves three placements, no replay. Native capture remains UNVERIFIED;
authorized fallback used. Undo23 Split,24 Auto nest,25 import; final26 restores
original Circle Result. No Save/Export/disk-persistence claim.

### 3F. Current/Selected on one hole of one placement — 2026-11-17

[Controlled evidence](../native-evidence/PC-09-split-long-hole-placement-current-selected-20261117.md):
same one-source quantity3 nest, Count1/Part number3/L604 X1, unlocked, all
result-row checks OFF. P1 upper/left H135 alone selected (dotted16).
**Currently displayed/Selected ON; Part/Nest OFF; equal40/tol0.01** at22.
Confirm23 adds three internal dividers only to that hole. Companion H145 and
both holes of P2/P3 stay visibly whole. Serial labels on later contours and
placements are renumbered; numbering changes do not establish geometry changes.
Serial number OFF27 and Path starting OFF29 expose the outlines; Undo30 and
fresh deselected32 restore the whole hole under the same display settings.
Derived39a compares32/29, resolving label/marker occlusion. Display options
restored34/36; original labels return. No additional Split or Redo case here.

**OBSERVED:** bounded selected-contour/placement isolation and one-command Undo.
**INFERRED:** Current/Selected uses the selected contour in the displayed nest;
unlike tested Nest/Selected enumeration, it does not automatically split every
same-source copy. Internal sharing/IDs/metadata and vector equality unproven.
Manual57–58 does not specify placement propagation.37 app PNG/sidecars and two
derived images inspected;32 guarded receipts (30 after-images/two recovered
capture failures), one AX quantity timeout UNKNOWN_NO_REPLAY resolved visually.
Native capture UNVERIFIED; authorized fallback used. Undo37 nest/38 import;
final39 original Circle context. No Save/Export/new LaserTubeCam QA/Qt upgrade.

The three-placement Current/All control is now recorded in3G. **OPEN:**
controlled transforms, combined/hidden scopes, other Lock contexts, internal
process/provenance/Result/CAM/persistence and error atomicity.

### 3G. Current/All across three placements — 2026-11-17

[Controlled evidence](../native-evidence/PC-09-split-long-hole-placement-current-all-20261117.md):
one import, quantity3; Auto nest Part only gives one unlocked Count1/Part
number3/L604 X1 result. All result checkboxes OFF, no contour selected.
**Currently displayed/all ON; Part/Nest OFF; equal40/tol0.01**, form23.
Serial number OFF17 and Path starting OFF19 expose six whole outlines.
Confirm24 adds three dividers to each of six holes; one Undo25 restores all.
Derived33 compares19/24/25 for each placement. No label/start-marker inference
is needed for this geometry observation. P3 pair is Auto-reversed, but a
controlled transform policy/pose matrix is not established.

**OBSERVED:** bounded Current/All enumeration across the displayed nest's
three placements despite result checks OFF. **INFERRED:** Current/All follows
the displayed nest's qualifying geometry, while Current/Selected follows the
selected contour (3F), and Nest/Selected follows the checked result (3E).
Exact vectors/internal topology/IDs, copy/ownership and process remap unproven.
Manual57–58 does not specify placement enumeration.

32 app PNG/sidecars + derived33 inspected;27 guarded receipts,26 immediate
after-images/one wrong-after-title recovery12, no replay. AX quantity timeout
resolved visually10/11/13. Native capture UNVERIFIED; authorized fallback;
manual57–58 text/full PNGs reopened. Displays restored27/29; Undo30 nest/31
import; final32 at22:49:47 original Circle context. No input after31; next Undo
older Contour vector edit. No Save/Export/new LaserTubeCam QA/Qt upgrade.

### 3H. Current/All + Nest/Selected overlap — 2026-11-17

One source imported once, quantity3/3; one unlocked scratch nest,
Count1/Part number3/L604 X1, only this result checked. Same displayed nest,
no contour selected, Part-list OFF, Equal40 mm/tolerance0.01 mm in both cases.

- **OBSERVED control:** Current/All only16 →17/21, all six holes each gain
  three dividers; labels end10/20/30. One Undo22 restores six whole holes.
- **OBSERVED overlap:** Current/All + Nest/Selected25 →26/30 produces the same
  visible geometry and labels. One Undo31 restores all six whole outlines.
  Geometry-only21/26 has labels and start markers OFF; label/start crop17/30
  uses the same display options ON. All three placement crops and the label/
  marker crop are pixel-identical; no extra visible segmentation or numbering.
- **INFERRED:** compatible with union-of-scopes processing, but the image also
  permits other internal implementations. **OPEN:** deduplication/invocation
  count, coincident duplicates, topology/IDs and actual CAM cut repetition.
  One Undo does not prove one invocation. Other combined scopes remain OPEN.
- Reopen33 confirms session choices.34 restores entry Current/All-only40/0.01,
  Cancel35; Undo36 nest/37 import. Final38 restores original Circle context,
  no scratch/no modal; no input after37. Cleanup done; do not Undo older work.
- 38 app PNG/sidecars + derived39 inspected;35 guarded receipts/all after-images.
  AX quantity timeout UNKNOWN_NO_REPLAY resolved by08/09/11, no replay.
  Native UNVERIFIED from earlier session failures; authorized fallback, no new
  native capture attempt. Manual57–58 text/full PNGs reopened at closeout.

See [overlap evidence](../native-evidence/PC-09-split-long-hole-overlap-current-nest-20261117.md)
and its DOC-QA for sources, exact comparison boxes, hashes and boundary.
PC-09 remains PARTIAL; no Qt upgrade/producer/TDD.

### 3I. G01 — numeric editor validation, 2026-11-18

Eight probes on whole selected H135, Current/Selected only, H145 control:
length0/−1 and tolerance0/−1 in Equal/Max display0./−1. while focused, then
0.01 mm after Tab. Confirm visually enabled, no error modal. Counterpart stays
tolerance0.01 or length40. This is displayed editor normalization; no invalid
length or length0.01 Split was submitted. Equal40/0.01 and Max40/normalized
tolerance0.01 each add three dividers/four visible portions on H135, keep H145
whole; Undo29/48 restore each. Cancel after length0 edit52 adds no Split;
Undo53 removes import, final54 restores original Circle context. Next Undo
older Contour vector edit: stop. Direct Confirm before Tab, full numeric
range/precision/backend behavior remain untested extensions, not G01 blockers.

[Evidence and eight image pairs](../native-evidence/PC-09-split-long-hole-validation-20261118.md)
record54 opened PNG/sidecars,31 helper receipts/all after-images,20 native
field/key actions, manual57–58 text/full PNGs and final hash. Native capture
UNVERIFIED after three timeouts including reset; authorized exact-app fallback
and native AX worked. No production code/build/test/new LaserTubeCam QA.

### 3J. G02 — positive boundary/count, 2026-11-18

Seven probes on nominal H135, Current/Selected only/tolerance0.01:
Equal44.9→4 visible portions/3 dividers;45 and45.1→3/2. Each length stays as
requested after Tab, each successful Split reverses with one Undo20/26/32.
Equal135/136 and Max135/136 keep H135 whole/0 dividers, Command then Cancel log,
no error modal; no-op not undone. H145 whole throughout. Max40/0.01 control
after no-ops gives4/3, Undo59 restores; next Undo Add from file, Undo60 removes
import. Final61 restores original Circle D100 context; next Undo older Contour
vector edit: stop. Counts are visible portions/dividers/labels; no per-output
reselection in this run, exact native length/global formula/topology OPEN.

[Evidence/7-probe image table](../native-evidence/PC-09-split-long-hole-positive-boundary-20261118.md)
records61 opened PNG/sidecars plus derived62,41 helper receipts/one recovered
after-title failure without replay,16 native field/key actions, manual57–58
text/full PNGs, hashes and final identity. Native capture UNVERIFIED after3
timeouts/reset; authorized fallback and native AX worked. C04 recorded; finite
core gates C01–C05 recorded, overall E1_NATIVE_PARTIAL; no producer/Qt upgrade.

## 4. Native workflow matrix

Image numbers in this historical workflow table refer to the precision run,
not the later Equal-ratio or C-edge runs.

| Step | Actual after-state | Evidence |
|---|---|---|
| Baseline | Existing Circle D100 Result current; preserve it | 00,02 |
| Import-axis selection | Auto=Flat steel; Z=Rectangular tube | 06,07,08 |
| View/selection | Log says Bottom view; select H120 alone | 11,12 |
| Equal60/0.1 Confirm | H120 gains one divider/two starts | 15,16 |
| Fragment picks | Lower and upper select separately | 17,18 |
| Undo / Redo / Undo | Whole hole → split → whole hole, one action each | 19,20,21 |
| H125 Equal matrix | Two near-equal segments at tolerance4.9/5.0/5.1 | 26–38 |
| H125 Max matrix | Three segments at4.9; two at5.0 and5.1 | 42–53 |
| Inspect developed paths | 2D editor directions and separate selection; no edit | 59,60 |
| Restore | Last split undone; form returned to entry Equal9.8/0.1, Cancel | 68,73,74 |
| Undo import | Returns initial Circle D100 Result; no scratch Part remains | 75 |

`11-top-view.png` is a mistaken filename; the observed native log is Bottom view.
Exact per-action receipts and recovery sequence are in the precision evidence.

## 5. Parameter contract — precision run; later run values noted separately

| Parameter | Historical first-seen / entry observation | Tested behavior and remaining gap |
|---|---|---|
| Segmentation type | equal parts first seen; session entry retained from prior runs | Equal and Max observed; not proof of factory default |
| Segment length | 20 mm first seen; precision entry9.8 mm | Submitted40/60 mm plus historical short probes; G01 entered0/−1 normalize to0.01 mm after Tab in both modes; length restored40 before Confirm; G02 Equal44.9/45/45.1→4/3/3;135/136 Equal/Max→whole at tolerance0.01 (3J) |
| Tolerance | 0.1 mm first seen/precision entry; later0.10 and0.01 in separate runs | Max4.9/5.0/5.1 nominal threshold observed; G01 entered0/−1 normalize to0.01 mm after Tab in both modes; full range/epsilon OPEN; G02 fixed0.01 seven probes recorded (3J) |
| Scope | Session choices vary; not a factory-default claim | Current/Part/Nest Selected/All, multiple placements, bidirectional bounded non-propagation, tested Nest Lock and Current/All + Nest/Selected overlap recorded in3A–3H; other combinations/hidden/transform/Lock contexts OPEN |

The manual's60/5 mm screenshot contains sample values, not verified defaults.
**MANUAL58:** final remainder smaller than tolerance merges into its predecessor.
**OBSERVED:** in Max mode, nominal5 mm remainder is separate at4.9, merged at5.0/5.1.
This is an inclusive-looking nominal threshold, not proof of an exact floating
point comparison operator or internal rounding policy.

## 6. Geometry behavior

Fixture source Z[40,160] gives H120; Z[40,165] gives H125. Both are10 mm wide.
These are fixture dimensions, distinct from exact native vector measurements.

| Case | OBSERVED count/placement | INFERRED nominal lengths |
|---|---|---|
| H120 Equal60/tol0.1 | 2 segments, central divider | 60+60 |
| H125 Equal60/tol4.9,5.0,5.1 | 2 segments, divider near midpoint | 62.5+62.5 |
| H125 Equal40/tol5.1 | Visible topology/start-label mutation; exact count not asserted | OPEN |
| H135 Equal40/tol0.1 | Four independently selectable fragments; `135/40=3.375` | **OBSERVED count; INFERRED ceil-compatible** |
| H145 Equal40/tol0.1 | Four-label mutation on selected contour; `145/40=3.625` | **OBSERVED pattern; exact count OPEN** |
| H125 Max60/tol4.9 | 3 segments, short terminal segment | 60+60+5 |
| H125 Max60/tol5.0,5.1 | 2 segments; terminal remainder no longer separate | 60+65 |

In the fixed main view Equal's divider is near y372 versus Max's near y367;
Max4.9 also has a divider near y494. Labels4→5 or4→6 support the fragment count.
The unselected hole stays visibly whole. H120's two fragments and H125's lower
fragment were independently selected. 2D editor shows developed path directions.

**MANUAL:** C-type common-edge strategy. The later controlled C-edge slice
below adds selection ownership; it does not establish internal topology or CAM.

2D Measure displayed65.2424 mm from `(94.8811,165.2423)` to `(95,100)`.
The first point was unsnapped, so this approximate measurement does not prove
exact65 mm or endpoint coordinates. General Equal count/rounding remains OPEN:
the120/125-at60 cases do not distinguish floor/nearest policies in other ratios.

### C-edge / coordinate return-pass — 2026-11-17

This separate run used H135, Equal40 and **actual tolerance0.01**, read from
dialog13b without editing; prior Equal-ratio evidence used0.10. Main18–21 and
developed33–36 show four independently selectable portions. Selected pixels
become dotted; enlarged derived crop60 resolves the terminal divider.

| Portion | Selected geometry — OBSERVED | Divider ownership by selection |
|---|---|---|
| 3, bottom | Two axial sides plus bottom edge; three-sided C/U | Does not select upper divider73.75 |
| 4 | Two axial sides plus lower divider73.75; three-sided C/U | Owns73.75, not107.5 |
| 5 | Two axial sides plus lower divider107.5; three-sided C/U | Owns107.5, not141.25 |
| 6, top | Both sides, outer top **and lower divider141.25**; four sides | Owns141.25 |

The terminal selection is closed-looking. Do not describe all four as C paths
or assign divider141.25 to5: native36/crop60 contradict that initial reading.
Markers3/4/5 at upper-right and leftward lower arrows support a down-right →
across-bottom → up-left route. Marker6 at lower-left and rightward top arrow
support an up-left → across-top → down-right → across-bottom route. Routes are
INFERRED; internal closed/open flags, IDs and global CAM order remain OPEN.

Snapped native2D readback:40/41 gives(125,73.75)→(115,73.75),width10;
44/45 gives(125,107.5)→(125,141.25),length33.75;48 also reads(115,141.25).
InternalY dividers **73.75,107.5,141.25**, equal internal pitch33.75, are
OBSERVED/readback-derived. `135/4=33.75` is source-consistent. Exact native
outerY40/175 and all four complete spans remain OPEN: outer picks did not snap.
Main3D samples show faceZ−40 and axialY; local `X2D=120−X3D` is INFERRED,
not a general seam/frame transform. Unsnapped main23–28 and2D47/52/53, and
the mixed snapped/unsnapped length48, are excluded from exact-length proof.

Internal topology/shared IDs, actual cut repetition, overlap/gap, global frame,
other faces/orientations, layer/process spans and persistence remain OPEN.
No geometry edit was submitted in2D. One Undo removes this split, a second
removes the scratch import; final58 restores the original Circle Result.

## 7. Metadata and dependency behavior

- **2026-11-17 controlled process slice — OBSERVED:** H135 yellow, both H135/H145
  with submitted Line90°/3 mm Lead/Lead-out and manually placed2 mm Microjoints.
  Equal40/tol0.01 current/selected Split removes H135's visible gap and former
  midpoint Lead/start geometry, produces four green replacement paths; H145
  retains its Lead/gap. Undo restores the old yellow path/process effects;
  Redo repeats reset. Removing Set lead during cleanup independently verifies
  the original Lead/start offset. See [process evidence](../native-evidence/PC-09-split-long-hole-process-20261117.md)
  for same-context enlarged before/after and cleanup images.
- **INFERRED:** reset/default-looking replacement paths rather than intact
  spatial remapping. Actual layer IDs and internal field deletion/detachment,
  separate Lead-in/Lead-out flags and other process classes are OPEN. Green
  pixels are not serialized layer metadata. New route directions differ from
  the unprocessed C-edge run; the cause was not isolated.
- OBSERVED: process-loss warning; selected-only visible effect; per-command
  Undo and H120 one-step Redo. All survey splits and import were undone.
- Historical OBSERVED (Equal40 follow-up before the ratio run): Confirm creates
  a reversible selected-only mutation; one
  Undo removes it and a second Undo removes the scratch import. Exact Equal40
  fragment count/length remains OPEN because raster labels are not vector
  readback.
- OBSERVED: On the recognized fixture, H135 Equal40/tol0.10 creates four
  independently selectable fragments; H145 Equal40/tol0.10 shows the same
  four-label pattern. Repeating H135 after displaying `0.10` gives the same
  result as the initial `0.1` entry.
- INFERRED: `135/40=3.375` yielding four fragments is compatible with
  `ceil(L/segment)` and rules out `floor` and `nearest` for this tested branch.
  H145 (`3.625`) is consistent with four but does not distinguish nearest from
  ceil. This is not a general OEM formula proof.
- OPEN: IDs/provenance, internal layer inheritance, untested process fields,
  source drawing versus machining-path representation, revision/epoch and
  Result/CAM invalidation. The process menu is not metadata readback.
- OPEN: Save/Open and parameter disk persistence; no save/export/reimport tested.
  The precision run returned its form to entry9.8/0.1 before Cancel, without a
  final reopen. Later runs record their own entry values separately.
- Cleanup restores the visible initial Result, not identical internal history:
  log/library focus/Undo and Redo history changed.

## 8. Branch matrix

| Branch | Result | Status |
|---|---|---|
| Recognized rectangular tube, qualifying selected long hole | Successful reversible segmentation | OBSERVED |
| Exact-divisible nominal120/60 | Two segments | OBSERVED count; exact lengths INFERRED |
| Nondivisible nominal125/60 Equal | Two near-equal segments | OBSERVED count; general formula OPEN |
| H125 Equal40 / tolerance5.1 | Visible topology/start-label mutation; reversible | OBSERVED mutation; exact count/length OPEN |
| H135 Equal40 / tolerance0.1 | Four independently selectable fragments | OBSERVED count; ceil-compatible inference |
| H145 Equal40 / tolerance0.1 | Four-label pattern | OBSERVED pattern; exact count/length OPEN |
| H135 Equal40 / tolerance0.01, C-edge slice | Three C/U selections plus terminal four sides; internalY73.75/107.5/141.25, width10/pitch33.75 | OBSERVED; complete outer spans/internal topology OPEN |
| H135 with preassigned Lead/Microjoint/yellow, Equal40/tol0.01 | Visible gap/old Lead geometry lost, replacement paths green; H145 retains marks; Undo/Redo restores/repeats | OBSERVED bounded loss; internal remap/default policy OPEN |
| Max remainder above tolerance:5>4.9 | Three segments | OBSERVED on this fixture |
| Max remainder equal to nominal tolerance:5=5 | Two segments | OBSERVED on this fixture; exact comparator OPEN |
| Max remainder below tolerance:5<5.1 | Two segments | OBSERVED on this fixture |
| Empty/nonmatching/short contour | No visible delta and Cancel in historical runs | OBSERVED bounded cases |
| Form Cancel | Closes without an additional split | OBSERVED |
| Application scopes | Current/Selected changes H135 only; Current/All changes H135+H145. Part/Selected excludes unchecked displayed C; Part/All includes it. Nest/Selected changes checked C but preserves active A; Nest/All changes A+C | OBSERVED bounded distinction across distinct eligible containers |
| Same source in two unlocked nests | Nest/Selected changes only N2; source/N1 stay whole; revisit retains split; one Undo restores | OBSERVED bounded nest→source/other-nest non-propagation |
| Source Split after creating N1/N2 | Part/Selected only changes source; both existing unlocked one-placement nests stay whole; source revisit retains Split; one Undo restores | OBSERVED bounded source→existing nests non-propagation |
| Three placements of one source in one nest | Nest/Selected only splits both holes on all three placements; one Undo restores all six whole holes | OBSERVED bounded enumeration/Undo; exact geometry/internal sharing/error atomicity OPEN |
| Nest Lock | Locked+checked Selected, unlocked+checked Selected and locked+unchecked All each split the same nest; Lock retained in locked cases; one Undo each | OBSERVED bounded eligibility |
| Per-placement Current/Selected | Only P1 selected H135 splits; companion/P2/P3 whole outlines; later serial labels renumber; one Undo restores | OBSERVED bounded case, section3F |
| Three-placement Current/All, result checks OFF | All six holes gain three dividers each; one Undo restores all; labels/start markers OFF | OBSERVED bounded control, section3G |
| Current/All + Nest/Selected on same checked nest | Same visible geometry/labels as Current/All-only control; crop equality; one Undo restores | OBSERVED no extra visible subdivision, section3H; internal dedup/CAM unproven |
| Zero/negative numeric editor input | Eight length0/−1/tolerance0/−1 probes in Equal/Max →0.01 mm on Tab; no error modal, Confirm enabled; valid controls/Cancel/Undo | OBSERVED bounded G01; no invalid length submission |
| Positive boundary/count at fixed0.01 | Equal44.9/45/45.1→4/3/3 visible portions;135/136 Equal/Max whole; H145 control and Max40 control/Undo | OBSERVED bounded G02, section3J; global formula OPEN |
| Other profiles, full numeric range/direct Confirm before Tab, mixed/hidden items, other Lock contexts, other combined scopes, controlled transforms | Not isolated | OPEN extensions |

## 9. Research boundary

The behavior evidence establishes a successful supported fixture, mode-specific
fragment counts and a nominal tolerance transition. It does not select an OCCT
operation, reconstruct a proprietary solver or define a producer contract.
General Equal rounding, exact C-common-edge representation, internal process
mapping/untested process types and persistence remain targeted follow-ups.
Selection ownership and internal2D
coordinates are now bounded observations, not a producer contract.
Engineering acceptance will be assessed
separately after behavior research; existing PC-14 tests are not PC-09 geometry proof.

## 10. Survey gates and follow-up

Current finite closure criteria and P1/P2/research partition: [PC-09-BEHAVIOR-SUMMARY.md](PC-09-BEHAVIOR-SUMMARY.md).
The detailed OPEN items below are retained; not all are core-survey exit gates.

- [x] Manual text and full page images inspected.
- [x] Native form/scopes/warning, no-match and Cancel recorded.
- [x] Correctly recognized rectangular-tube successful split.
- [x] Equal divisible and Max nominal below/equal/above tolerance matrix.
- [x] Independent fragments and successful Undo/Redo.
- [x] Scratch changes/import undone; initial displayed Result restored.
- [x] One non-integral Equal ratio slice (H135/H145 at 40 mm); broader range,
  bounded near-ratio3 triplet G02 recorded; broader ratios/full numeric policy OPEN; G01 recorded.
- [x] C-edge selection ownership on H135: three C/U paths plus terminal four
  sides; native internal2D coordinates and width/pitch recorded.
- [ ] Complete outer spans/global frame, internal open/closed/shared topology
  and actual CAM no-repeat/order beyond marker/arrow inference.
- [x] Controlled visible preassigned-process loss/reset: Lead/Microjoint/color,
  unsplit control and Undo/Redo. Internal remap/provenance and Result/CAM OPEN.
- [x] Currently displayed versus Part list/Nest list application scopes.
- [x] Selected/All differentiation across distinct eligible Part containers and
  two distinct eligible unlocked nesting results; scratch work undone.
- [x] Same-source nest→original-source/other-nest propagation check: no visible
  propagation from selected N2 to source/N1; revisit and one Undo observed.
- [x] Nest Lock eligibility: locked+checked Selected versus unlocked control,
  plus locked+unchecked All; Lock retained and each Split undone.
- [x] Reverse source→existing nests: source-only Split retained on revisit;
  both existing one-placement unlocked nests stay whole; one Undo restores.
- [x] Three-placement Nest/Selected: all six holes visibly split, one Undo restores all.
- [x] Bounded per-placement Current/Selected: only selected P1 hole splits; other five whole, labels renumber; one Undo restores (section3F).
- [x] Three-placement Current/All control: result checks OFF/no contour selected; all six holes split; one Undo restores all (section3G).
- [x] Current/All + Nest/Selected overlap on the same checked nest: no extra visible segmentation/labels versus control; one Undo each (section3H). Internal deduplication/CAM remains OPEN.
- [ ] Controlled transforms, other combined scopes,
  hidden eligibility/other Lock contexts; batch process/provenance/Result/CAM effects.
- [x] G01 eight zero/negative editor probes, entered→Tab normalization, valid Equal/Max controls, Cancel/Undo (section3I).
- [x] G02 seven fixed-tolerance positive boundary/count probes, four no-ops, Max40 control and per-mutation Undo (section3J).
- [ ] Save/Open persistence.

Bounded precision, Equal-ratio, C-edge, visible process-loss and application-
scope slices are recorded; full survey remains PARTIAL. The requested
Current/All + Nest/Selected overlap comparison is recorded in3H; no extra
visible segmentation/labels in this bounded case, no internal dedup/CAM proof.
Documentation consolidation, G01 numeric editor validation and G02 positive
boundary/count are recorded. Finite core gates C01–C05 RECORDED BOUNDED;
overall E1_NATIVE_PARTIAL with residual OPEN;
Save/Open, extra geometry/eligibility/process cases are P2, while internal
topology/dedup/provenance/CAM questions remain separate research/engineering OPEN.
Three-placement Current/All, per-placement Current/Selected,
Nest/Selected enumeration, the tested Nest Lock cases and bounded propagation
checks in both directions are recorded. Controlled transforms, other combined/hidden scopes and other Lock contexts remain
OPEN. Complete outer spans/global frame, internal
topology/CAM order, general numeric policy, process/provenance mapping and
Save/Open remain OPEN.
Algorithm/TDD/producer work is a separate later phase.
