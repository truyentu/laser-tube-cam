# R32 — result-owned viewport, scoped QA closed

2026-11-13. **IMPLEMENTED / BEHAVIOR_VERIFIED / REGIONAL_UI_VERIFIED** for
[plan21](../../plans/qt-cam/21-result-viewport.md). Full schematic workspace remains
**CONTEXT_MISMATCH**; production geometry/solver and full V1 remain open.

The actual Qt project now displays stock and placements belonging to the current
result, independently of the active source. Placement bodies use profile envelopes;
contours use the source's boundary3D with axial offset and X rotation. Stable result,
placement and source IDs survive move/remove. Repeats show one pattern. Empty stock
resolves its section anchor; stale/missing/invalid data clears previous geometry and
shows a reason instead of falling back to the active source.

Body/wire picking is connected to the existing approved Earlier/Later/Remove menu.
Source feature selection and Assign are guarded in result context. Switching back
to Library restores untransformed source geometry. The scene cache includes project
generation, content revision and ResultId; selection refresh does not reset it.

Final executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r32.exe`.
SHA256: `4961939120141498e699b5a416ce8c7cce1bbb5cd483cb107a34823936e4b8cc`.
Configuration: windows-cam Debug, machine mode OFF. Previous R32 hashes, including
058761cd…, are superseded for final QA. Their evidence remains intact.

## Verification and visual review

- Final build exit0: `debug_output/result-r32-opaque-build.log`.
- Final full CTest **250/250**, zero failures: `result-r32-opaque-ctest.log`.
  Four result-scene tests had RED receipts; an additional NaN regression exposed
  the missing finite-length check before its fix. See CODE-REVIEW.
- Desktop helper policy **43/43**, zero failures: `result-r32-accepted-helper.log`.
  All ten selected baseline integrity checks PASS; approved bytes were not changed.
- Seven final client PNGs plus the menu crop were individually opened under
  `debug_output/qt-workspace-r02/r32-opaque-{mixed,empty,menu,moved,removed,stale,source}/`.
  All seven diagnostic children exited0; all seven shell structure/geometry checks
  PASS at client1366×768, DPR1, actual OCCT framebuffer.
- Exact selected B04 manual-placed/placement-menu and SL-R02 workspace PNGs were
  opened alongside the Qt captures. Ribbon/groups, Library, Results' seven columns,
  layer strip, Pn strip, playback and modal controls preserve the approved hierarchy.
  Fonts and equivalent icons are ACCEPTED_COSMETIC. No changed control was clipped.
  The fixture and renderer differ, so this is regional verification, not full-state
  visual equivalence. Empty stock is framed over the full stock length; its small
  apparent section is a scale consequence, not altered dimensions.

Desktop QA exposed a real repaint defect absent from the normalized renders:
the alpha caption background retained source/result text on the native OCCT surface.
`debug_output/r32-desktop/24,30,31,34-*.png` retain the failing evidence. The minimal
fix uses an opaque black caption background. Final desktop frames17,24–26,29–30
verify replacement, shrinking and stale messages without old text. This is a
readability repair; font tuning and shell redesign were not performed.

## Final-binary desktop QA

Native launch/keyboard plus the authorized scoped Pillow/GDI route were used.
All **30** PNGs in `debug_output/r32-desktop-final/` were individually opened;
**25** guarded click receipts completed with after-images and no capture failures.
Four native text/key actions entered length200 and demand2; their focused fields
and after-frames were visually checked. Native screenshot capture was not retested
or repaired; accessibility still exposes panes rather than individual Qt controls.

| Branch | Observed outcome | Final PNG |
| --- | --- | --- |
| Source fixture | Real wizard creates D100/t2, L100 and L200, Requested1 each | 01–14 |
| Shared Auto | One section row; Confirm produces mixed2/span302/remnant5698 | 15–16 |
| Result activation | Two distinct body lengths and four source contours; stock6000/repeats1 | 17 |
| Locked body picking | Second body opens Placement2; Earlier enabled/Later disabled | 18–19 |
| Close no-op | Demand, counts, span/remnant, order and lock unchanged; highlight is view-only | 20 |
| Locked move | Placement2 moves first; geometry/Pn widths update; span302 and lock retained | 21–22 |
| Locked remove | First/long placement removed; only L200 returns to unplaced1; span100/remnant5900; lock retained | 23–24 |
| Source/result switch | L100 source restored, then result scene restored; caption clean | 25–26 |
| Stale | Requested L100 1→2 clears geometry and shows rebuild reason; Export/Sort/P1 disabled | 27–29 |
| Disabled input | Click disabled P1 opens no menu and preserves visible accounting | 30 |

Desktop full-window frame1382×744, bounds[-8,-8,1374,736]. Its client/DPI were
not independently measured; do not substitute these frames for normalized
1366×768/DPR1 evidence. Internal revision/identity/no-op assertions come from tests;
screenshots establish visible outcomes. Wire picking, rotations, busy/generation
changes and malformed data were not independently exercised as desktop inputs.

The preceding pre-fix run also opened30 GDI PNGs and tested Move later. Four
after-captures targeted outdated dialog titles; fresh inventories/captures recovered
the already-completed transitions without replay. Those receipts are historical
058761cd… evidence, not final-binary acceptance.

## Process lifetime and remaining gates

Prelaunch Qt inventory was empty. Agent-created pre-fix PID18336 and final PID11960
each received normal native Alt+F4; subsequent scoped list[] and process queries
confirmed exit, including their consoles. All seven final capture children exited0.
Fresh native inventory also shows no Qt QA windows. User TubeKit remains open and
received no input during this QA. No saved/exported user file, cleanup/deletion,
security/provider change, commit or merge was performed.

This closes plan21's bounded viewport slice. Arbitrary CAD solid reconstruction,
rounded corners/end-cut solids, production geometry/collision/Nest, Y/face Sort,
rotation UI, material/universal compatibility, multiple stock lengths, LTCP/G0 and
full V1 remain OPEN. Reports/advanced Craft remain later scopes. Native OEM
move/remove/rotation outcomes remain distinct from the approved target behavior.

[Exact evidence manifest](EVIDENCE.json) · [Inline code review](CODE-REVIEW.md) ·
[Source intake](SOURCE.md).
