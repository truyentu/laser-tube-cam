# Settings/Layers V1 - real Qt implementation

2026-11-11 02:27 Asia/Bangkok. Existing C++/Qt project edited, built and launched.
Authority remains [registry](../../APPROVALS.md), TK-LAYERS-008-SL-R02-P1;
BASELINE SHA256 `2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
No approved/prepared/source evidence changes. No new design approval implied.

[Open image pairs](REVIEW.html). Original PNGs are linked at native1366x768;
[capture geometry/provenance](CAPTURE-CHECKS.json), [source inventory](SOURCE-INVENTORY.json).

## Implemented behavior

- `TubeDocument::layerProject` owns catalogue/bindings/revisions. This is a binding
  registry alongside existing geometry, not another authoritative geometry/part library.
  Eight stable `layer-01`...`layer-08` IDs; L1 Cut and L8 Engrave intents protected.
- Whole-catalogue staged editor from Project layers. Row switching retains all drafts;
  Apply normalizes/validates all rows before commit. Cancel/Escape/close discard.
  Valid no-op disables Apply; invalid Apply stays open and shows the offending field.
- Metadata commits content once without Craft/stale. Intent/suggestions deduplicate
  referencing parts and increment each Craft revision once; results retain IDs, locks,
  placements and committed order, with explicit stale reasons. Unused process layers
  affect no part revision. Generate does not mark the project saved.
- Process -> Assign layer uses controller selection/current source context. Selected
  or all-current-part, kind filter, target independent of swatch, matched/changed/Mixed
  counts, same-target no-op, all-reference validation and captured context rejection.
  Cross-part/stale-epoch refs cannot commit. No automatic Craft/Nest/Sort.
- Suggestions are optional mm/min, W, ms with complete finite en-US numbers. Blank
  differs from0; feed/power>0, pierce>=0. Intent changes clear staged suggestions;
  Engrave has no pierce. Readiness stays unavailable without a verified engine adapter.
- Existing STEP/DXF import recognizes a source contour inventory without generating
  toolpaths, bridges it to PartId/topology epoch and initially maps all contours to L1
  (marking recognition OFF). Replacement gets a new PartId/generation and invalidates
  old drafts. Explicit legacy Generate advances the recognition epoch; process edits
  block incompatible legacy Generate/Export. Imported catalogue suggestions are
  rechecked so editing before import cannot bypass the adapter gate.
- Swatches remain view-only; metadata refreshes swatches/context. Source contour
  wires use assigned layer colors. Stale edits display source boundaries and disable
  playback of the retained legacy paths. Busy/playback guards reject commits.

## Verification

Final build: `LAYERS-BUILD-r08.log`, exit0; windows-cam Debug, UI/OCCT ON, Machine OFF.
Executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`.
SHA256 `cf02d3c54cad8e9e63c1b31234172f59524655235c14e972a16dfc188044e233`.

`LAYERS-CTEST-r05.log`: **57/57 PASS** (9new core command tests,7new actual Qt/controller
tests,41existing relevant tests). Covers atomicity/protection/optional values, metadata
versus aggregate revisions, retained stale snapshots, scoped identity/no-op/context,
row-switch/Cancel/invalid/intent, DXF triangle import/catalogue retention, source
replacement, capability guard and Generate-not-Save. Persistent test fixtures are
under debug_output; no test cleanup removes project/user files.

RED evidence retained: missing core API/header; missing dialog source; real import
capability guard failure. CTest initially56/57 because fixture cwd differed; fixed
working directory and rerun57/57. A circle fixture exercised an existing unrelated
reader limitation, so integration uses the existing supported triangle format.

Fresh integrity verifier:10selected baselines/1407artifacts,99source/85prepared/
91links PASS (`LAYERS-APPROVAL-INTEGRITY-r03.log`). Final doc/link and source checks
are in [FINAL-VERIFICATION.json](FINAL-VERIFICATION.json). Build/tests/geometry are separate from visual findings.

## Actual image inspection

Opened all12selected r08 state PNGs individually beside previously opened exact frozen
references: editor, invalid, Engrave, selected Assign, all+Hole, Mixed, no-selection,
metadata, suggestions, intent, stale, result-editor. Also opened normal empty startup.
Capture uses actual QWidget render + actual OCCT framebuffer + actual top-level Qt
WindowModal dialog grabs. Native outer frame and desktop occlusion are excluded.
The comparison page was link/image checked; browser interaction is not claimed.

| Scope | Outcome / observed limits |
|---|---|
| Editor main layout | Scoped PASS:984x665 at191,54;66header/36units/238catalogue/58footer; all8slots, protected badges, fields,32px inputs, swatches, readiness, impact and Apply/Cancel in reviewed positions |
| Editor branches | Scoped PASS: invalid name highlighted/no commit; blank optional values, explicit0, protected Engrave/no pierce, metadata0affected, suggestions/intent2affected parts/3results/1locked; intent-clear notice visible |
| Assign main layout | Scoped PASS:646x502 at360,135; scope/filter/target/counts/notice/footer follow target;1/1/L1,1/1/L2,3/2/Mixed,0/0/None verified in actual widgets |
| Inherited shell | Existing hierarchy preserved. Normal empty startup22shell checks PASS. Library race fixed and12/12final context bounds452/261 PASS; all8swatches remain view-only |
| Stale | Core fixture commits once; pA Craft1,pB0; rA/rB stale,rC fresh; locked rA retained; results rows stay in order and playback unavailable |
| Full state | CONTEXT_MISMATCH: real OCCT tube differs from schematic source contours; seeded part/result rows are diagnostics, not real Nest solver output; production still a legacy single-source document |
| Typography/native | Qt font rasterization/weights, radio indicator and dropdown chevron differ slightly from Chromium. Units separators, role glyph alignment, button/control borders and impact spacing corrected; no pixel-identity claim |
| Context text | Numeric source IDs versus HTMLc1/c2/c3, condensed context details and fixture status text differ. Result context panel is not the complete B07 result workflow. These remain explicit full-state limits |

Retained failed/superseded captures show the correction chain: r03native control/role
drift and hidden rows; r04QSS leaking into child labels; r06library deferred layout
overlap. Fixed style scoping and synchronously activated the library layout; r08 is
selected evidence. No screenshot was retouched or resized to conceal drift.

Build r02 overlapped an earlier build and hit PDB contention; r07 attempted linking
while capture processes held the executable and hit LNK1104. Jobs finished, then r08
linked successfully. Do not build while the same output executable is running.

Normal desktop handoff: Start-Process launched process27156; WaitForInputIdle was
unavailable, then fresh process/window inventory showed Qt title `laser_asking`.
Computer Use launch added process22640 and returned a launcher/console-title window.
Native capture timed out twice (including one fresh-selection retry); no usable native
PNG or document input. Both task-created processes remain; stopping only duplicate
startup22640 returned Access is denied, so no process was force-closed and no
elevation/retry was attempted.
[Launch receipt](../../../debug_output/qt-workspace-r02/LAYERS-NORMAL-LAUNCH-r01.json).
This is process/window startup evidence only, not normal desktop visual acceptance.
Selected app-owned capture evidence above remains valid independently.

## Remaining boundaries / next work

This completes the requested layer command/editor/Assign slice, not the entire CAM
roadmap. Multi-part geometry/source/assets and real Nest result creation are still
future work; tests/diagnostics seed result snapshots for invalidation verification.
Layer persistence/Save-Open/dirty navigation coordinator and marking ON/source mapping
remain unimplemented. Existing ImportDialog options are not all applied by the legacy
controller. `.ltcp`, W/% process adapter/capability and normal/arc gates remain open.
No fixture is a validated machine recipe or solver result. No TubeKit/hardware input.

Follow next under existing plans: multi-part source/assets/project integration and
validated persistence, then real capability/stage adapters and result-context fidelity.
Reports/advanced authoring remain on the agreed separate roadmap. No agent delegation,
cleanup/delete/move, Git branch/commit or global/provider/security/UAC/credential change.
