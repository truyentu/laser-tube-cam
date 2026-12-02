# TK-SORT-005 — B05 Sort / Simulation R02

English en-US1366×768. **UI/functions NOT_REVIEWED.** 10 states: sort-menu, sort-face, sort-manual, sort-applied, simulation-playing, simulation-selected, simulation-stopped, sort-face-invalid, sort-stale, simulation-complete. Five contracts TK-S01…TK-S05. B04 remains separately APPROVED; B06 pending. No Qt/CAM implementation.

## Source and fixture
Manual text and full images71,72,77 inspected;28 native captures opened, hashes in source/OBSERVATIONS.json. Source current CircleD100/t2/L100 fixture has demand3, locked1part result and current2part result (span202, stock6000, remnant5798, utilization3.367%). B05 R02 uses that source-derived fixture; four schematic contour IDs are distinct even where native middle ends overlap. Geometry is fixed schematic ellipses, not CAD. Old R01 three-profile snapshot is preserved.

## Target behavior and deliberate adaptations
Sort acts only on a current nonempty fresh result while stopped, with no placement/demand/count mutation. Y and Face apply natural ID order, **not geometric optimization**; Face stores a positive finite Segment length (native label Fractional length100mm). Cancel/error preserves prior order.

Contour IDs and physical positions remain stable; displayed ordinal numbers follow committed order. Manual mode shows unpicked gray/picked green; unique picks stage an order. Finish commits clicked IDs then unclicked natural IDs; Cancel/Escape restores prior committed order. Editing and simulation are blocked while staging. Native uses right-click → End sort; explicit Finish/Cancel is a target adaptation. Native full custom order and Back/cancel behavior are OPEN.

Play freezes selected contour IDs in current-order sequence, otherwise all. Speed1/2/4× and seek0..100 drive an ordinal timer/marker only. Editing is disabled until Stop/complete. **Target Stop retains percentage**, selection, order, placements and demand; source restored editing and later showed slider at left. Static seek marks an ordinal contour but does not trace its path. Changing contour selection resets the target percentage; switching results also resets it. Completing playback keeps100% until restart; Play then restarts at0. No toolpath/time/collision/kinematics correctness is implied.

Demand edits mark results stale and block Sort/Simulation pending deliberate Nest rebuild; no automatic Nest→Sort→Export. Preserve CAM/Machine separation and .ltcp primary per ADR-002/003. Shared B04/B06 navigation is supporting context, not additional approval scope.

## OPEN and exclusions
- Manual edition/build match UNKNOWN. The retained source session was previously identified as 2.0.0.53437; About was not rechecked.
- Y and Face100mm commands were observed in the log on a simple Circle result. Geometric Y/clockwise correctness, face grouping/S-shaped travel, multi-profile behavior and arbitrary contour optimization remain OPEN. Target auto sorting uses natural fixture IDs only.
- Native Manual mode, contour color/number changes and right-click → End sort were observed. Full custom order, Back, Set starting point and native cancellation semantics remain OPEN. Explicit target Finish/Cancel, duplicate suppression and appending remaining natural IDs are PROPOSED.
- All/current and selected-contour4 simulation, moving virtual head, disabled editing, speed-button input, seek-back response and Stop were observed. Exact speed multipliers/timing, slider drag, full selected path isolation and arbitrary CAD trajectories remain OPEN. Target1/2/4× and timer/marker are schematic proposals.
- Native Stop restored editing and retained demand/result metrics. A later controls capture showed progress at the left. Target retains stopped percentage; this is a deliberate PROPOSED difference. Static target seek shows an ordinal marker only, not computed geometry.
- Positive finite face-segment validation, stale blocking and manual/playback edit locks are target proposals. Native numeric editing/errors and broad input limits were not tested.
- No Qt/CAM implementation, solver, path/time/collision/interference acceptance, disk persistence, machine connection or machine operation. B06 remains separate pending scope. B04 approved baseline remains immutable.
- Native Computer Use coordinate/right-click failed with coordinate input geometry unavailable. Authorized TubeKit-only Win32/Pillow fallback supports guarded right-click;16 pure helper tests PASS. This does not repair native capture.

## Verification
The two Playing review variants are deliberately staged at35% without a running timer for stable comparison. Use Stop then Simulate to exercise the live timer. Other states remain interactive.

Read VERIFICATION.md / VISUAL-QA.md / CAPTURE-REPORT.json after QA. Each scoped PNG must actually be opened. Approval requires an explicit user decision on this exact new prepared snapshot.
