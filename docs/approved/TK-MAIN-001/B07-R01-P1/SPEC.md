# TK-MAIN-001 — B07 Main / pending functions

English en-US1366×768. **UI/functions NOT_REVIEWED.** 9 scoped states /9contracts. Exact scope: workspace, part-context, selected, add-menu, display-menu, view-menu, layer, dirty, notice; TK-F01, TK-F05, TK-F06, TK-F07, TK-F08, TK-F09, TK-F10, TK-F11, TK-F12. Eight existing selected baselines remain effective and immutable. Shared live prototype exposes supporting states outside this subset; those are not added approval scope.

Read review-tubekit-b07-workflow-contracts.md for deliberate data/policy changes and handoff-tubekit-cam-implementation.md for actual code-audit dependencies. Source23 native images opened and manual5/13/38/77 text/full images opened. Native double-click part activation, Serial off/on, Select all/background clear, wizard Back/Cancel and Compensation Cancel observed. B07 source demand/geometry/results/files unchanged.

## Review behavior
### TK-F01 · Open Add menu / Standard Part
Open chooser; preserve current part/selection

Cancel/error: Menu close / chooser Cancel preserves context

Data: No part created until final Next

Evidence: OBSERVED menus/wizard Cancel with existing results. Target Circle-only integration and staged defaults proposed.

### TK-F05 · Library checkbox and current part
Library check changes Nest scope; part button activates part, result button activates stock. Checks/contour selection stay separate.

Cancel/error: Context change clears contour selection/progress; committed parts/results unchanged.

Data: Preview context only

Evidence: OBSERVED source single-click card only selected; double-left08 activated part. Target single-click activation PROPOSED adaptation.

### TK-F06 · Select / clear contour
Toggle selected set; Select all/Reverse/Deselect and background clear do not change demand or checkbox scope.

Cancel/error: Click-again toggle/all/clear and larger hit areas are PROPOSED

Data: Selection only; library checkbox/quantity retained

Evidence: OBSERVED all/background clear; target toggle/Reverse semantics proposed.

### TK-F07 · Requested part quantity
Update part demand; existing results become stale, with no automatic rebuild.

Cancel/error: Reject invalid quantity, restore previous value

Data: Demand differs from placements/stock repeats. Locked over-demand guard is new W02 scope.

Evidence: Source demand3 retained; numeric limits OPEN. Pending B01F07 revised from1..9999 to latest B04N01 convention.

### TK-F08 · Display overlays
Toggle illustrated overlays

Cancel/error: Toggle again restores; part data retained

Data: View preferences in this page only

Evidence: OBSERVED Serial off/on; path/axes menu labels observed. Other target overlays proposed.

### TK-F09 · Preview view preset
Change/reset fixed SVG presentation

Cancel/error: No geometry, quantity or selection mutation

Data: View only, not CAD camera

Evidence: OBSERVED native menu/Cancel only; SVG transforms proposed, no CAD camera.

### TK-F10 · Active preview layer
Change active layer status

Cancel/error: Choose another palette entry

Data: Does not assign process or reassign contours

Evidence: PROPOSED view-layer indicator only; native process assignment not exercised.

### TK-F11 · New review document with dirty boundary
Use Save snapshot / Discard / Cancel per approved B06. Explicit New after decision clears local document.

Cancel/error: Cancel dirty/save clears pending destination and preserves document.

Data: In-page memory only, no files deleted

Evidence: Target dirty flow already accepted in B06; pending Main binding proposed. No native project New claim.

### TK-F12 · Deferred scope notice
Explain scope; preserve current context

Cancel/error: OK returns to context or chooser

Data: No CAD/process/nesting/file effects

Evidence: Visible source entries; target deferred notice preserves document, proposed.


## Model / adaptations
One shared in-tab model, default CircleD100/t2/L100 demand3, locked1/current2part rows; Circle creates one demand1 part, static STEP appends D50/t2/L200. Part IDs, result UIDs, placement keys and per-part contour IDs differ from displayed ordinals. Sort changes ordinals only. Target single-click part activation replaces observed source double-click. Demand0..9999 follows B04, revising pending B01F07.

Compensation is the representative integrated Craft operation, current part only. Offset/mode metadata/revision is copied into Nest results; affected old results become stale. Locked excess demand or old Craft revision blocks Nest atomically until unlocked. All/unlocked replacement retains B04 policy. Geometry/spacing/overlap are not calculated by Craft. Other approved B02/B03 forms remain reference scopes.

B07 retained snapshot additionally copies Craft metadata/revisions and placement identities, a new proposal beyond frozen B06E02. New/Open Save/Discard/Cancel and exact current/checked/all summary remain explicit. No file written, parser, real .ltcp serializer, CAD/solver/Qt implementation or machine operation. View presets/layer/overlays are view-only; no process assignment or dirty mutation.

## OPEN / exclusions
- Manual/build edition match UNKNOWN. Historical build2.0.0.53437; About not rechecked.
- Native dirty/save/project parser, numeric bounds, active-layer process assignment, arbitrary view transforms and physical HTML keyboard remain OPEN.
- B07 proposed deltas: demand0..9999 (latest B04 convention), globally stable part/result identity, per-part Craft revision, stale locked-result rejection, topology-order invalidation and snapshot including Craft metadata. These are new target review scope, not retroactive changes to frozen B01–B06.
- Native Craft→Nest propagation/locked invalidation not tested; manualPDF38 recommends compensation before Nest due spacing/overlap risk. Review arithmetic/metadata is not a geometry/collision/CAM solver.
- Integrated B07 uses Circle creation and one static STEP fixture plus Compensation as its representative Craft branch. Other approved B02/B03 parameter forms stay separate references; unsupported buttons explain scope. No full TubeKit parity claim.
- No LTCP file writer/parser, disk persistence, production solver, Qt/CAM change or hardware operation. Prior B06 Documents EPF remains preserved; no B07 export experiments.

Read VERIFICATION.md / VISUAL-QA.md / CAPTURE-REPORT.json for actual checks. Approval requires a separate explicit decision on this exact subset; old SPEC historical approval wording is not silently rewritten.

B07 integrated Simulation is result-only; part context shows its contour count with playback disabled. ManualPDF77 supports native part/result simulation; this is an explicit target limitation, not parity.
