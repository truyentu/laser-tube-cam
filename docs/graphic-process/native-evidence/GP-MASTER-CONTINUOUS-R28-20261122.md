# GP master R28 — Square Segment location comparison

2026-11-22 Asia/Bangkok. EXECUTING; full survey PARTIAL; Qt UNCHANGED.
[R27](GP-MASTER-CONTINUOUS-R27-20261122.md) establishes the native three-target
reference. R28 tests axial location, not the internal proprietary algorithm.

## Context and provenance

Manual physical/printed45–46 text/full PNG opened in R27 continuous session;
SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
MANUAL45 recommends Segment to avoid long axial travel, without an anchor rule.
Edition/build match UNKNOWN. TubeKit30412/main17238856 reused; executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, visible/not minimized,
rect[-8,-8,1374,736], PNG1382×744. Nativecapture remains UNVERIFIED after bounded
recovery; exact-app Pillow/guarded input/nativeAX work; client/DPI/monitor not
separately verified. No restart/kill/GUI launch. PID24212 permission used R09.

Raw `debug_output/gp-master-continuous-r28-20261122/`: hypothesis before input,
Tcl/runner/log,55 numbered PNGs individually opened, nativeAX035/055.
029 import frame partial (old viewport/new card); fresh030 settles correctly
without replay. No refused/unknown input in this slice.

Source reference is R27 STEP76903bytes/hash in its fixture card. New translated
STEP76922bytes/SHA256
`F1B419F7F3F427E358CD2CA3FF2E9E588D004CB3CCF071EE9C234E09194C8D46`,
path `debug_output/tubekit-b02/fixtures/gp-master-square-three-shifted-r28-20261122.step`.
Only holes translated+20mm sourceZ, tube/ends unchanged80×80/R0/t2/L200.
Offline existing DRAW checkshape valid;volume123360mm³; inherited Tk warning
retained, console exited. No algorithm/producer work.

## Native qualification

Original explicitZ import006:3holes2/3/4,ends1/5; flat008. Shifted explicitZ
028/import030/flat032: same native Rectangular80×80/R0/t2/L200,3holes/2ends.
Bottom menu again logs Top view; no inference from label mismatch.

Shifted native corner snaps034–035:
(-26,170,-40)→(-24,130,-40);Interval40.05mm,ΔX2/ΔY−40/ΔZ0,U−180°.
Original R27 same corners were(-26,150,-40)→(-24,110,-40).
Thus two absolute native coordinates verify axial+20; sourceZ/nativeY mapping
is measured here, not universal. Known nominal complete hole ranges are
original50–70/90–110/130–150 and shifted70–90/110–130/150–170.

## Observed grouping

Select all hole excludes ends; Deviation3/X/SurfaceOFF. Every successful trial
starts from separate holes after its own verified Undo.

| Fixture | Segment | Ready/output | Actual membership | Undo |
|---|---|---|---|---|
|Original|ON80|016/017|Onegroup2/3holes/12labels;end5→3|018|
|Original|ON60|021/022|Lower+middle holes→group2/8labels;upper remains separate3;end5→4|023|
|Shifted+20|ON60|039/040|Same relative lower+middle group2/8labels;upper separate3;end5→4|041|
|Shifted+20|ON80|044/045|Onegroup2/3holes/12labels;end5→3|046|

RECORDED_BOUNDED: translating the array+20 within the same fixed tube does not
change the observed membership at these two lengths. At80 all3 group despite
the complete axial hole extent100mm; at60 only the lower pair groups. A simple
rule that every resulting group must fit in a hard80mm full-contour band does
not describe this observation. Exact anchor, representative point, boundary
tolerance/remainder and global bin algorithm remain OPEN. Do not label this
as proof of a center-based or first-hole-based implementation.

## Restoration and history

024 Undo original own import.047–052 restore Square memory0.1/X/SegmentOFF60/
SurfaceON on shifted original holes. Apply053 gives low route as expected from
the prior Deviation control, then Undo054.055 Undo shifted own import.
Five successful Flycut units/five individual Undos018/023/041/046/054;
two own imports removed024/055. No retained import was Undone.

Final055 originalF05/unselected,12retained sources demands
4/4/1/1/1/2/4/4/4/4/1/1; onlyArcFchecked,Results empty,no modal/Measure.
Own operation edits0;nextUndo retained Add from file DO_NOT_RUN. Session form
restored, not factory/disk persistence. User TubeKit30412 kept for continued
master survey; no new GUI process remains. No Save/Export/product/helper/
approved/security changes or product tests.16/36 packages DONE_BOUNDED unchanged.

Next eligible independent branch: Square group placement/source locality
(Arc locality already bounded in R15); record own nest/check/demand ledger and
restore them. Keep unresolved Segment anchor/Surface in W34; no equivalent sweep.
