# GP master W13 — Overcut / Gap / Seal return

2026-11-21. **GAP_CANCEL_AND_HISTORY_RECORDED / EXACT_METROLOGY_OPEN**.
Full GP-01 PARTIAL; W13 BLOCKED_EVIDENCE. Qt capability unchanged.

## Sources/context

Manual physical/printed34 text and full PNG actually opened in this continuation.
Seal is coincident start/end; Gap cuts less and Overcut cuts more. The manual
does not supply a native path-length measurement workflow or internal formula.
Raw evidence: `debug_output/gp-master-w13-20261121/`.

Reused existing TubeKit23776, exact `C:/RayToolSoftWare/TubeKit/TubeKit.exe`,
main HWND8064638, bounds[-8,-8,1374,736],1382×744. Client/DPI/monitor unverified.
Current `gp08-square-array-r0-20261119`:80×80/R0/t2/L200/eight12×20holes;
Selected hole5, part checksOFF, Result1/two placements retained. Unselected4
has a preexisting microjoint gap which must remain. No fresh import needed.

## Observed transitions

| Case | Actual evidence | Result and limit |
|---|---|---|
| Overcut2 | form004=2mm, Confirm005 | Red end marker beyond white start; Undo012 removes only Overcut |
| Main measurement2 | 009 start(26,80,-40);010 end(26,82.0174,-40),2.0174mm | Second pick is NOT verified endpoint-snapped; not exact output2mm or producer error |
| Overcut5 | 015 set5, Confirm016 | Red marker farther along same right side; exact traversed path length OPEN |
| Edited Gap Cancel | 018 entry2;019 edit5;020 Cancel;021 reopen2 | Overcut5 retained; edited Gap not committed and dialog value returns2 |
| Gap5 | 022 set5;023 Confirm | Overcut marker removed, opposite-side gap appears; white start retained |
| Main Gap measurement | 025 start(26,80,-40);026 end(26,74.9655,-40),5.0345mm | Second pick not endpoint-qualified; do not replace precise earlier5mm evidence with this free curve probe |
| 2D Measure | 028 editor;030 snap settings inspected/Cancelled;038 start(94,80) with endpoint label;039 endpoint(93.9482,75.0253),length4.9749 | End is free-point, not exact snap; main3D and developed2D frames separately recorded |
| Hover-qualified start | 042 endpoint label at(94,80);045 AX/fresh image confirms accepted start | Hover-only move before click confirmed start; second endpoint still unqualified. Measurement aborted046 |
| Exit editor | 047 Complete menu→Cancel048 | No 2D geometry edit/Save; main Gap retained |
| Seal | 050 direct command | Gap closes, same apparent start; separate Undo051/Redo052/Undo053 restores states |
| Own rollback | 054 UndoGap→Overcut5;055 UndoOvercut→entry closure;056 deselect | All four successful own operations removed: Overcut2/Overcut5/Gap5/Seal. No older Undo |

Three numeric edits via fresh native AX: Overcut5, Gap5-Cancel, Gap5-Confirm.
All extant app PNGs001–056 were individually opened in this continuation;
missing029/035/036/037/043/044 are failed after-capture paths, not images.
Exact counts/hashes/receipts are verified in the run's evidence index.

## Tool limits and remaining gate

Snap dialog030: Enable object snap checked; endpoint/midpoint/node/intersection
checked, feature-point group checkbox blank; settings not changed. Main Measure
uses curve picks. In2D, hovering displays endpoint at start; the gap's other end
was not qualified. Neither input length nor pixel spacing proves path length.
Need a native endpoint/path measurement for Overcut2/5 and Seal coincidence;
keep this as BLOCKED_EVIDENCE while independent W14 proceeds.

Two2D inputs (028→Adsorption and034→start, plus042→start) sent successfully but
their automatic after-capture was refused as occluded. No click replay: fresh
window inventories/AX and pointer relocation recovered images. Tooltip overlap
is a hypothesis; guard was not weakened. Native2D capture timed out once in
this continuation; inherited bounded recovery already marked it UNVERIFIED.
Scoped Pillow/native AX remain usable. No helper/security changes.

Final056: zoomed main view/no selection/modal/Measure; own Undo depth0;
next Undo is older Add from file — DO NOT RUN. Overcut/Gap form memory5 persists
as session parameters, not restored to entry2 or proven disk state. TubeKit kept
for next W14; R51PID22856 untouched. No GUI launch/close/Save/Export/product
build/tests/algorithm/approved changes.
