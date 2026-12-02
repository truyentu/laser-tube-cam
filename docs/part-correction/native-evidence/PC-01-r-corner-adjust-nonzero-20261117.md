# PC-01 — R corner adjust, nonzero-R return pass

Date: 2026-11-17, Asia/Bangkok. Track: E1 behavior survey only.
Requested slice: distinguish absolute radius/delta on a nonzero nominal radius;
check the manual's ±3 mm statement, visible processing/drawing effects,
Cancel and Undo/Redo. This slice is recorded; full numerical geometry and
producer acceptance are not claimed.

## Sources and target

**MANUAL:** [TubeKit.pdf](../../raytools/TubeKit.pdf), SHA256
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`,
physical/printed page51, §2.5.1 item1. Both [text](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-051.txt)
and [full page image](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-051.png)
were read/opened. It describes approximately ±3 mm fine adjustment, processing
effect changed while original drawing radius/dimensions remain; example40×40/R3
processed as R4. Installed build/manual edition match remains UNKNOWN.

**OBSERVED target:** user-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`,
PID19852, main HWND134390, title EmpowerTubekit, bounds[6,0,1370,726],
main image1364×726. Native client/DPI were not remeasured. No hardware command.
User R51 PID22856/HWND43519580 (`laser_asking *`) was untouched.

Raw run: [part-correction-pc01-nonzero-r01](../../../debug_output/part-correction-pc01-nonzero-r01/).
57 unique PNGs were opened, including00–06 before the context handoff and07–56
after it.44 guarded fallback receipts;43 have after-images and one sent-input
after-capture failure was recovered without replay. Radius edits used CUA AX
setValue on a freshly read numeric Edit; the second R8 attempt also used Return.
Initial standard-part wizard fields were edited through the same AX route.
Native screenshot transport remains UNVERIFIED after prior bounded recovery;
these PNGs are authorized exact-app Pillow screen captures. No guard/security/
provider/installed-skill changes. CUA completion summary issued after cleanup.

## Scratch fixture and controlled sequence

Add → Add standard part → Rectangle. Native wizard dimensions90×50 mm,
R5, thickness2 mm, length200 mm, both end Z angles0°. This is an unsaved
in-memory fixture; no STEP, native project or exported CAD file was generated.
It was current/displayed, with library checkboxes unchecked and no selected
contour. The same camera/view was retained throughout the radius probes.

Image filenames below are relative to the raw run. A displayed R and visible
corner change do not constitute a measured circle radius.

| Images | Action/context | Direct result (`OBSERVED`) |
|---|---|---|
| 00–05 | Create scratch through native wizard | Header/name and effective section both R5;90×50/t2/L200 |
| 06–08a | Open Section correction → R corner adjust. | Modal default5 mm, R-angle radius, Confirm/Cancel |
| 09–10 | Enter4, Confirm | Effective header R4; first drawing/name line remains R5; new `Command: R corner adjust.` log |
| 11–12 | Reopen | Default4 mm |
| 13–15 | Enter8 from R4, Confirm, settled recapture | Dialog closes; effective R4 retained; no new command log or warning visible |
| 16–23 | Repeat8 from R4, press Return, click label, Confirm, reopen | Again R4 retained; reopening defaults4 mm; no new command log or warning visible |
| 24–25 | Enter7 from R4, Confirm | R7 displayed, new R-corner command log; visible corner rounding changes |
| 26–29 | Reopen7, enter8, Confirm | R8 displayed; new command log |
| 30–33 | Reopen8, enter9, Confirm | R9 displayed; new command log; first drawing/name line still R5 |
| 34–35 | Undo, Redo | R8 then R9, with `Undo/Redo: R corner adjust.` log |
| 36–39 | Undo four successful radius commands | R8→R7→R4→R5; next Undo tooltip names Add standard part |
| 40–45 | Open5, enter1, Confirm, reopen | R5 retained; no new command log/warning visible; modal default5 mm |
| 46–49 | Enter2 from R5, Confirm, reopen | Effective R2; visible corners sharpen; new command log; modal default2 mm |
| 50–53 | Enter3, Cancel, reopen | R2 retained; modal defaults2 mm; no new R-corner command log |
| 54–56 | Cancel, Undo radius2, Undo scratch Add | R5 then original Circle Result; scratch group absent |

## Findings and interpretation

**OBSERVED — absolute effective radius:** nominalR5 → input4 → effectiveR4,
and later input7/8/9/2 → displayedR7/8/9/2. It does not add the input to R5.
Reopening uses the current effective radius. The first drawing/name line remains
`Rectangular tube Width90 X Height50 X R5`; the second, effective section line
changes. Displayed Width90/Height50/Thickness2/Length200 remain unchanged.
The library group follows the effective radius, so a group label alone must
not be treated as proof that the drawing's nominal radius was overwritten.

**OBSERVED — integer step boundaries:** R4→R7 (+3) and R5→R2 (−3) succeed;
R4→R8 (+4, twice) and R5→R1 (−4) retain the previous effective state with no
visible warning/new command log. R7→R8→R9 succeeds although nominalR5→R9 is+4.

**INFERRED:** these tested branches support an inclusive ±3 mm limit per
invocation around the current effective radius, rather than a permanent
nominalR±3 window. This is a behavior interpretation, not a recovered source
condition. Fractional thresholds, comparator tolerance, negative radii, other
profiles/wall sizes and failure diagnostics remain OPEN. The earlier R0→R1→R4
sequence is consistent with this interpretation; it did not prove a single
R0→R4 jump was accepted.

**OBSERVED — visible geometry:** the small section icon and green end-contour
corner rounding change on the same view between R2, R5 and R9. The purple solid
continues to provide the drawing context. No exact arc fitting, surface/solid
replacement or toolpath/CAM output was measured. The manual's processing-only
description is supported at UI/name/effective-section level; internal nominal
storage, source topology and persistence remain OPEN.

**OBSERVED — cancellation/history:** Cancel of a newly entered valid3 from
effective2 preserves2, and reopening defaults2. Undo/Redo reverse the successful
R9 command and the remaining effective-radius edits; visible scene/header/log
behavior is recorded, not byte-identical session restoration.

## Cleanup and process boundary

All five successful radius edits and scratch Add were ultimately undone
(including the temporary Redo of R9). The two R8 no-change submissions, R1
no-change submission and Cancel did not create an observed extra command to
undo. Final [56-undo-add-final.png](../../../debug_output/part-correction-pc01-nonzero-r01/56-undo-add-final.png),
SHA256 `BADD7E804204A74801BECB90CBAAB5D6864FBCADA36419CE508AF46DAA4D0889`,
shows original `Circle D100 Thickness2_Nest_Nest1`, effectiveCircleD100/L302/X1,
second Result row active; no modal/menu/edit mode; Undo tooltip names the older
Contour vector edit. **Do not Undo further into that user history.** No input
after56. Logs, pointer/focus and Undo/Redo history changed; exact memory/disk
restoration is not claimed. No Save/Open/Export.

Read-only inventory reconfirmed TubeKit19852/main134390 and R51 PID22856.
Both user-owned apps remain open for the continuing survey; no GUI was launched
or closed and no agent QA process was created.

At07 the menu input was sent, then the expected main-window after-capture was
refused as occluded by the new modal. Fresh inventory found `R corner adjust.`;
08a captured/viewed that actual modal, without replaying the menu click.

## Remaining scope

- Exact radius/arc/inner-wall/tangent behavior, cut contours on side faces,
  oblique/hole behavior, fractional/negative/feasibility limits.
- Internal nominal/effective provenance, actual process/layer ownership,
  dependent Result/CAM invalidation and disk persistence.
- Current versus checked/multiple/unsupported/stale/locked contexts beyond
  the observed current unchecked scratch.

No production source/build/CTest/LaserTubeCam QA, OCCT choice, algorithm,
producer contract/TDD, Qt capability upgrade or approval/package change.
Next proposed E1 return pass: **PC-07 gap / Max distance behavior**, retaining
the separate numerical-geometry and implementation backlog.
