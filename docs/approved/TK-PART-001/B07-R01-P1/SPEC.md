# TK-PART-001 — B07 Circle / pending functions

English en-US1366×768. **UI/functions NOT_REVIEWED.** 6 scoped states /5contracts. Exact scope: chooser, diameter, parameters, diameter-error, parameter-error, circle-created; TK-F02, TK-F03, TK-F04, TK-F13, TK-F14. Eight existing selected baselines remain effective and immutable. Shared live prototype exposes supporting states outside this subset; those are not added approval scope.

Read review-tubekit-b07-workflow-contracts.md for deliberate data/policy changes and handoff-tubekit-cam-implementation.md for actual code-audit dependencies. Source23 native images opened and manual5/13/38/77 text/full images opened. Native double-click part activation, Serial off/on, Select all/background clear, wizard Back/Cancel and Compensation Cancel observed. B07 source demand/geometry/results/files unchanged.

## Review behavior
### TK-F02 · Choose standard profile
Open diameter page

Cancel/error: Back returns to chooser; deferred profiles show a review notice

Data: Staged profile only

Evidence: OBSERVED chooser/Circle entry. Integrated branch does not duplicate B02 profiles.

### TK-F03 · Wizard Back / Cancel / close
Parameters Back → diameter; diameter Back → chooser; Cancel → main

Cancel/error: Original part/quantity/selection preserved; edited-value retention/reset and close/Escape are PROPOSED

Data: Only staged values; Cancel creates no part

Evidence: OBSERVED unchanged-value Back/Cancel. Edited-value retention/target reset proposed.

### TK-F04 · Create local standard part
Append one Circle fixture and make it current; demand1. Preserve prior parts/results, mark prior results stale. No automatic downstream stage.

Cancel/error: Proposed invalid inputs stay on page; existing part leads to notice and is preserved

Data: Local document append, stable part ID; fixed two-contour illustration.

Evidence: No B07 source create; original B01 Circle creation observed earlier. B07 append/stale model PROPOSED.

### TK-F13 · Circle diameter step
Stage diameter and open parameters

Cancel/error: Proposed invalid value stays on diameter page; Back retains staging

Data: No part committed

Evidence: OBSERVED100mm; finite positive validation PROPOSED.

### TK-F14 · Tube and end-surface parameters
Back retains staged values. Positive finite length/wall<radius; active end angles strictly(-90,90); final Next commits.

Cancel/error: Target: L>0; 0<t<D/2; finite angles strictly between -90° and 90°

Data: Numbers only: SVG does not scale or calculate angled ends

Evidence: OBSERVED L100/t2/Z0. Compact axis selector/validation/value retention PROPOSED, schematic geometry only.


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
