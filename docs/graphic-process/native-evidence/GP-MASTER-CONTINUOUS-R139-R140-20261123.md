# GP master R139–R140 — oblique cutoff, Lead retention and scope

23-Nov-2026, Asia/Bangkok. **RECORDED_BOUNDED; full GP survey PARTIAL; Qt UNCHANGED.** Reused responsive TubeKit18940/main16779300, exact `C:/RayToolSoftWare/TubeKit/TubeKit.exe`. No new instance, restart, Save/Export, product/helper/algorithm/approved/security changes or product tests.

## Source and preconditions

Manual physical/printed38–39 text and full PNGs reopened in this continuation. PDF SHA256 `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`; edition/build correspondence UNKNOWN. Manual says ordinary Auto shrinks holes/expands cutoffs, and describes extended Max/Min for oblique holes. It does not establish an extended-cutoff algorithm.

Existing [round fixture](../fixtures/GP-12-round-hole-oblique45.md): CircleD80/t4/L200, oblique end1, curved-wall hole2, opposite end3. Construction dimensions are input facts. Native displayed length is an app readback, not an independently measured exact boundary. RenderingOFF; all source/Result checkboxes initially OFF; two existing locked Results402/600 eachCount1/two placements retained. Square source demand6/remaining2.

## R139 — zero-kerf continuation

Inherited001–026 were not reopened here. Fresh027 confirms three magenta contour selections and existing orange Line-in45°/20mm on end1. Background028 clears selection; explicit boundary029 selects only end1 (2/3 remain white/solid). This corrects the inherited all-selected state without repeating its producer.

| Probe | OBSERVED result | R139 frames |
|---|---|---|
| Selected end1, Comp0/extendedON/Max, Auto90°, bothrolesON | Command Complete; after deselection orange Lead remains. No distinct end-envelope change qualified |030–033|
| ClearComp on explicitly selected end1 | Delete compensation logged; separate UndoClear then UndoComp, Lead retained |034–038|
| Same end1, Min0 | Command Complete, orange Lead retained; still no distinct envelope |039–043|
| Undo own long Lead | Orange segment removed, start returns to upper part of end1 |044|

R139 alone does not prove geometry-changing extended compensation retention. Positive control below supplies that missing discriminator. Counted R139 units: inherited shortLead already undone018; longLead, Max, ClearComp and Min individually undone037/038/043/044. No blind Undo into protected lower history.

## R140 — cutoff role and positive same-end process

Hypothesis saved before input in [raw folder](../../../debug_output/gp-master-continuous-r140-20261123/HYPOTHESIS.md). Ctrl+A002 had no visible selection effect; direct interior click003 explicitly selected all three contours. Do not use Ctrl+A002 as the selection proof.

| Probe | OBSERVED result | R140 frames |
|---|---|---|
| Selected body, CutoffON/HoleOFF, ordinary2/extendedOFF, Auto90° | End paths diverge from white references; displayed length200→204. Excluded hole2 has no visible additional offset path. One Undo→200 |004–009|
| Same body/roles, extendedON/Max2 | End-path change and displayed204 again; hole remains excluded. One Undo→200 |010–014|
| Same body/roles, Min2 | Displayed204 again; no distinct Max-versus-Min envelope established on these ends. One Undo→200 |015–018|
| Only end1; independent Lead Line45°/20, outN/A, Selected/CutoffON/HoleOFF | Orange Lead visible near upper part of end1 before compensation |019–025|
| Same selected end1, Min2/extendedON/CutoffON/HoleOFF | Displayed200→202 and distinct green/white end paths. Orange Lead remains but junction/free marker relocates to right side of contour |026–028|
| ClearComp on only end1 | Displayed202→200, reference/offset separation removed, orange Lead remains at the new right-side location |029–032|
| UndoClear, UndoComp, UndoLead separately | UndoClear→202 with Lead at right; UndoComp→200 and original upper Lead; UndoLead removes Lead |033–035|

This closes bounded **GP-04-TARGET-SCOPE** and **GP-04-PROCESS** for the declared native recipes. It establishes role filtering, accepted extended-style coexistence, independent Clear/Undo and observable Lead relocation. It does **not** establish extended-only contribution on cutoff, an internal projection/Boolean order, exact Lead length/angle, universal start preservation, or all-profile parity. Ordinary2 and extendedMax2/Min2 giving the same displayed204 is a recorded equivalence at this resolution, not proof of identical underlying curves. Full-envelope/kerf composition remains under GP-04-EXACT-BOUNDARY.

## Restoration and final boundary

OrdinaryComp2/extendedOFF/Selected/bothrolesON committed040 on hole2, positive own Comp unit undone041. Lead Line90°/6mm/outN/A/Selected/HoleON/CutoffOFF, section-positionOFF/change-hole-positionOFF committed047 on hole2, own SetLead undone048. Recipe restoration was submitted and inspected before Confirm; no separate final reopen claim. R140 counted units: three initial Comp probes, Lead+Comp+Clear, restorationComp and restorationLead = eight; all individually undone.

Last049: round source active, Length200, no selection/modal/pick/added visible Lead/Comp; both oldResults locked/unchecked Count1/two placements; square demand6/remaining2 unchanged. R139/R140 own process depth0. Protected failedBridge0or1/R136failedConner0or1/DrawAngle/R130negative0or1/import and lower history are unchanged: **DO NOT UNDO**. Bridge10/1 and Grid1/0/Offset3 unchanged. Earlier Line+arc/outLine, importProfileON and Nest6000/count999 restoration memories remain outstanding.

## Runtime and evidence QA

Native capture timed out once this continuation; inherited native capture stays UNVERIFIED. Authorized exact-app Pillow/guardedinput and nativeAX/set_value/keys usable. A stale native dialog inventory failed before mutation; fresh list_apps identified the actual form. Lead launch used a wrong expected after-title once: input opened actual `Lead`; fresh inventory/capture022 recovered without replay. Missing021 is that aftercapture failure, not another producer.

Pillow1364×726/window bounds[23,−12,1387,714], foreground/identity/hash guards retained; client/DPI/monitor independently UNVERIFIED. R13944 PNGs/hash0mismatch,18 newly opened027–044; inherited001–026 not reopened. R14048 actual PNGs/hash0mismatch, all48 opened. [R139 audit](../../../debug_output/gp-master-continuous-r139-20261123/RESUME-HASH-VIEW-AUDIT.json) / [R140 audit](../../../debug_output/gp-master-continuous-r140-20261123/RESUME-HASH-VIEW-AUDIT.json). This is survey evidence QA, not product testing.

Existing R34 report and native012/017 reopened: Sort priority Near and Long branches already bounded. Existing R101 report and native022/023/032/033 reopened: independent-Result Current/Selected/All scope already bounded. Reconcile those two stale OPEN rows using inherited evidence; no new app trials implied. Exact ties/accuracy and rigid180 transform remain separate open questions.

Responsive retained agent-created TubeKit18940 is kept for the next authorized continuous survey case; no process launched/closed/killed here. Next: qualify a periodic-seam fixture with a native discriminator for GP06/07/08/09/10/12, then finite metrology and C6 residual QA. GP11 deletion still needs its concrete action-time confirmation.
