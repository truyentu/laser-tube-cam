# GP master W11 — Arc segment / Surface

2026-11-21. **SEGMENT60_4_PLUS_4_RECORDED / SURFACE_EFFECT_OPEN**.
Native behavior survey; full GP-08 PARTIAL, Qt capability unchanged.

## Sources and findings

Manual physical/printed45–46 text and full-page PNGs opened during this return.
Manual45 explains Segment for limiting long Y travel; it does not explain the
Surface checkbox. Existing F02/F03 diagnostic STEP definitions remain unchanged.

Raw evidence: `debug_output/gp-master-w11-20261121/`.

| Trial | Settings / result | Rollback |
|---|---|---|
| One-face Arc | 010: Max50, accuracy0.001, X, SegmentON60, SurfaceOFF. 011: two groups, four upper holes and four lower holes, end10→4. Prior Segment100 gave6+2. | 012 Undo Flycut; 013 Undo own Arc import |
| Two-face Arc OFF | ExplicitZ import017, 80×80/R0/t2/L200, 16 holes. 025: Max200, X, SegmentOFF, SurfaceOFF. 026–028: two groups, cyan connectors traverse holes visible on both adjacent faces. | 029 Undo Flycut;030 deselected baseline |
| Two-face Arc ON | Same imported fixture and settings;035 SurfaceON. 036–037: same two groups and apparent routes as OFF. | 038 Undo Flycut;039 fresh return confirms16 separate holes/end18 |

Opened in this return:010/011/025/028/035/037/038/039, plus manual45–46 full
PNGs. Other prior images/receipts are supporting files, not claimed newly viewed.
OFF028 vs ON037 viewport comparison is recorded separately in evidence-index.json;
pixel equality is only a display fact, not proof of identical native metadata.

## Remaining questions

Segment60 vs100 distinguishes membership, but exact bin anchor/boundary remains
OPEN. Surface50 prior and200 here both give an indistinguishable pair on F03.
Surface purpose is still OPEN; do not call the control ineffective. A second
geometry counterexample with staggered candidates across adjacent faces is needed.
W11 remains IN_PROGRESS while independent W12 proceeds.

## Ledger and live boundary

Three successful Flycut edits (one Segment, two Surface) each independently
undone. The W10 Arc import was also undone exactly once; one new two-face Import
is retained. Do not Undo older Draw edits or the retained import for cleanup.
039 contains no modal/Measure/selection;16 holes and two ends remain. Parameters
remember Max200/SegmentOFF(length60)/SurfaceON; Undo does not reset form memory.

TubeKit PID23776/exact `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, main HWND8064638.
Native screenshot failed initial/retry/reset-fresh in this return; UNVERIFIED.
Existing guarded Pillow capture/input and native AX remain the routes used.
Native activation moved/resized the window; fresh bounds are always taken from
each snapshot. Client rectangle/monitor/DPI remain unverified.
R51 PID22856 untouched; no GUI launch/close/Save/Export/product/helper/approved
artifact changes or product tests. Kept TubeKit for continued master survey.
