# TK-FLOW-007 — B07 Integrated workflow

English en-US1366×768. **UI/functions NOT_REVIEWED.** 9 scoped states /6contracts. Exact scope: import-bridge, compensation, crafted, nested, craft-stale, locked-stale, locked-demand, retained, export-preview; TK-W01, TK-W02, TK-W03, TK-W04, TK-W05, TK-W06. Eight existing selected baselines remain effective and immutable. Shared live prototype exposes supporting states outside this subset; those are not added approval scope.

Read review-tubekit-b07-workflow-contracts.md for deliberate data/policy changes and handoff-tubekit-cam-implementation.md for actual code-audit dependencies. Source23 native images opened and manual5/13/38/77 text/full images opened. Native double-click part activation, Serial off/on, Select all/background clear, wizard Back/Cancel and Compensation Cancel observed. B07 source demand/geometry/results/files unchanged.

## Review behavior
### TK-W01 · Stable part / placement contour identity
Context changes preserve document; sort changes ordinal labels while source/placement identity stays fixed.

Cancel/error: Staged manual Cancel preserves previous order.

Data: Review-only identities; rebuild assigns new result UID.

Evidence: PROPOSED B07 integration rule; source and baseline context remain distinct.

### TK-W02 · Atomic Nest and eligible locked results
Retain revision-compatible locked rows. Reject locked excess demand or stale Craft before changing any result.

Cancel/error: Error/Cancel preserves all prior rows and order.

Data: No over-allocation hidden by max(0); new target guard, no native solver claim.

Evidence: PROPOSED B07 integration rule; source and baseline context remain distinct.

### TK-W03 · Compensation ownership and stale propagation
Update chosen contours/revision; retain demand and existing rows; affected results become stale. Result-directed Craft excluded.

Cancel/error: Invalid/no-selection/no-filter/Cancel commits nothing.

Data: Part Craft metadata and captured result revision; no geometry offset.

Evidence: PROPOSED B07 integration rule; source and baseline context remain distinct.

### TK-W04 · Snapshot retains Craft, stock and order
Restore demand/results/Craft/revisions/placement keys/order/stale; clear transient checks/selection/playback.

Cancel/error: Cancel Save clears pending New/Open. Invalid name preserves prior document.

Data: Tab-only deep copy. New proposed extension beyond B06E02 exclusions; reload loses it.

Evidence: PROPOSED B07 integration rule; source and baseline context remain distinct.

### TK-W05 · Explicit stage handoff and readable export
Show exact scoped counts/repeats/order/stock/spacing/tail/remnant and captured Compensation intent. No automatic stages.

Cancel/error: Stale/empty/unchecked/name errors stay open; Done/Cancel is read-only.

Data: Human-readable summary only; no serializer/parser/toolpath/disk/machine action.

Evidence: PROPOSED B07 integration rule; source and baseline context remain distinct.

### TK-W06 · Append / Cancel across document contexts
Append one unique part ID, keep old library/results, make new part current and mark old results stale.

Cancel/error: Wizard Back retains staging; Cancel/invalid/empty import preserves committed model.

Data: One shared local document; no CAD/STEP parser or auto-processing.

Evidence: PROPOSED B07 integration rule; source and baseline context remain distinct.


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
