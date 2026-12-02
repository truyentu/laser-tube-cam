# PC-07 — Merge connecting line — gap / Max distance return-pass

Date: 2026-11-17, Asia/Bangkok. Phase: E1 behavior survey only.
This adds the bounded nonzero-gap slice to the
[earlier same/mixed-layer run](PC-07-merge-connecting-line-20261116.md).

## Source and actual transport

- User-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852,
  main HWND134390, title EmpowerTubekit, visible/not minimized, bounds
  [6,0,1370,726], image1364×726. Modals selected from fresh inventory.
- Manual `docs/raytools/TubeKit.pdf`, SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`;
  physical/printed55–56: text read and both full PNGs opened this continuation.
  Edition/build match remains unknown. Manual says end-to-end merge and
  path-only process preservation; it does not specify a numerical gap rule.
- Native Computer Use inventory/AX worked. Screenshot timed out, one retry
  timed out, one runtime reset/fresh attempt timed out: native capture UNVERIFIED.
  Previously authorized exact-app `tools/tubekit_desktop.py` fallback was used.
  All42 receipts have successful after-captures, each opened; no uncertain
  input was replayed. Five numeric edits used native AX set_value with fresh
  indexed observation and immediate AX refresh, then fallback capture/view.
- Raw run: [part-correction-pc07-gap-r01](../../../debug_output/part-correction-pc07-gap-r01/),
  [image/action index](../../../debug_output/part-correction-pc07-gap-r01/EVIDENCE-INDEX.json).
  00 was the prior model's non-mutating baseline;01–50 are this continuation.
  All51 PNGs including00 were actually opened in this continuation.

## Controlled fixture and measurement boundary

Headless installed OCCT DRAWEXE generated a diagnostic STEP only:
[create-gap5.tcl](../../../debug_output/part-correction-pc07-gap-r01/create-gap5.tcl).
Source shell is80×80 mm, wall2, length200 along Z. Two through-wall slots at
Y37…43 have X[−0.025,+0.025], Z[60,80] and[85,105]. Each axial length20,
width0.05, with nominal face gap5 mm. Source STEP preserved:
[pc07-gap5-slots-z.step](../../../debug_output/tubekit-b02/fixtures/pc07-gap5-slots-z.step),
62009 bytes, SHA256 `41CB6562B478E51A0BD614D3D9673F7A4B8878E865D6FA7195F85192D9CEFEE1`.

Auto preview said Flat steel Width200 (06); choosing Tube extension Z recognized
Rectangular80×80/R0 (07), native header adds t2/L200 after import (08).
Select all hole (12) then Replace as line with remembered0.201 mm (14–15)
produced two separated green lines with starts2/3. The slot face is visible
at18: clicked menu Top view; native log says Bottom view. Earlier10 (clicked
Bottom view, log Top view) showed the opposite face; do not identify that
frame as proof of the line gap. Other library rows and Result rows unchecked.

**Boundary:** the5 mm value is exact by source-fixture construction. Native
Replace as line endpoint coordinates were not exported/measured. The numerical
distance between resulting native line endpoints is therefore not separately
verified. Raster pixels are not millimetre measurements. This run is evidence
of parameter-dependent native behavior, not proof of the proprietary comparator.

## OBSERVED matrix

All three threshold trials: current scratch Part, Apply to all graphic,
Only merge the cutting path checked, same-layer collinear lines. Each successful
merge undone before the next threshold trial; far end contours stay separate.
Numbers below are filename prefixes within the raw run.

| Trial | Before / input | Actual native result | Evidence |
|---|---|---|---|
| Below nominal gap | Two lines, starts2/3; Max4.9 mm | Still two lines, visible gap, starts2/3; command then Cancel; no warning |18,20–24 |
| At nominal gap | Same two-line state; Max5.0 (normalized5 mm on reopen) | One start2; continuous green locus through prior gap; far end ordinal4→3; command without Cancel |26–28,34 |
| Whole-chain selection | Click lower portion of merged line | Entire line highlights, one magenta start2 |29 |
| Undo | One successful5 mm merge | Two independent-looking lines/start2/3 and visible gap return; log Undo: Merge connecting line |30 |
| Redo | Undone5 mm merge | One selected chain/start2 and continuous locus restored; log Redo: Merge connecting line |31 |
| Reset for next trial | Redone chain | One Undo restores two lines again |32 |
| Above nominal gap | Same two-line state; Max5.1 mm | One start2; continuous green locus through gap; far end remains separate; no Cancel |34–36 |
| Undo above trial | Merged chain | Two lines/start2/3 restored |37 |
| Cancel edited value | Reopen5.1; type0.1; Cancel | Two-line geometry and log unchanged; reopening shows5.1 again |39–43 |
| Restore entry settings |0.1 mm/selected graphic/checked; no selected graphic | Confirm closes without new merge/log or extra Undo ahead of Replace as line |44–48 |

Successful merge creates one Undo entry; no-match4.9 creates none ahead of
the next successful operation. Undo tooltips name the *next* available Undo
(e.g. Replace as line after undoing merge); native log identifies the operation
just undone. Do not treat the tooltip as a failed Undo.

## Interpretation and OPEN rules

**OBSERVED:** Max distance controls acceptance for separated open lines in this
fixture.4.9 no-op versus5/5.1 merge; the output is selectable as one chain and
visibly covers the earlier gap, with original far outer ends appearing retained.
This is more than reducing ordinals: a new continuous green locus is visible.

**INFERRED:** the nominal5 mm boundary is inclusive for this collinear case.
It is consistent with endpoint distance ≤ Max distance, potentially with a
numerical tolerance. That formula is not promoted to universal native fact:
3D Euclidean versus surface/unwrapped metric cannot be distinguished here.

**OPEN:** exact native endpoints/lengths, epsilon/comparator precision,
non-collinear/angled/offset and cross-face gaps, whether a bridge is inserted
or spans extended/snapped internally, closed seams, reversed direction,
branches/crossings, negative/zero/invalid numeric range. No claim that the
collinear result establishes arbitrary gap geometry or exact endpoint conservation.
Layer/process objects, unchecked-mode gap policy, provenance/CAM, Save/Open and
disk persistence remain OPEN; prior mixed-layer evidence is retained separately.
No algorithm, OCCT producer or implementation acceptance is derived here.

## Cleanup and final state

- Both successful merges undone (including5 mm Redo→Undo); Replace as line
  undone48; import undone49. Undo tooltip then names older Contour vector edit.
  No further Undo into user history.
- Frame50 returns original `Circle D100 Thickness2_Nest_Nest1`,
  header D100/L302/X1, second Result row active, scratch row absent,
  no modal/menu/edit mode. Final SHA256 `BBE26F05D49965BB370E6711170F813EBDC6DBE207EA7BBF2D1EA2F3EE909961`.
  No input after50. This is visible session restoration; log, focus,
  selection/Undo-Redo history and import-dialog axis setting may differ;
  byte-exact memory/disk restoration is not claimed. No Save/Export.
- Entry merge settings0.1/selected/checked restored via no-op Confirm46–47.
  Replace as line value0.201 was reused without editing. Source STEP/TCL retained.
- Initial and final process inventory: TubeKit19852 and LaserTubeCam R51 PID22856
  (main HWND43519580, `laser_asking *`) retained for ongoing user work. R51 untouched.
  No GUI launched/closed. First two headless DRAW attempts produced no file due
  to unresolved third-party environment; after setting existing THIRDPARTY_DIR,
  one batch job wrote the fixture and exited. No DRAW process remains.
- No production source/build/CTest/LaserTubeCam QA, Qt capability upgrade,
  approval registry or immutable approved/prepared artifact change.

**Next E1: PC-08 recognized I-section successful branch** (proposed, not started). E1 remains active; algorithm/producer phases deferred.
