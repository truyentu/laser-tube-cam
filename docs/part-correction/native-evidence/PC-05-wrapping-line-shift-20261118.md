# PC-05-G01 — Shift / wrapping direction return-pass

2026-11-18, Asia/Bangkok. **ATTEMPT RECORDED; direction effect OPEN / input routing UNVERIFIED.**
Scope: Part correction behavior survey only, following the finite
[E1 plan](../behavior-survey/E1-COVERAGE-REVIEW-20261118.md#4-pc-05-g01--ca-khảo-sát-kế-tiếp-not_run).
No algorithm, OCCT, producer or production-code work.

## Sources and actual context

**MANUAL:** physical/printed55, [text](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-055.txt)
and [full image](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-055.png)
opened. Draw a toolpath on the tube surface; Escape/right-click exits.
Page55 does **not** describe Shift. PDF SHA256
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.

**OBSERVED:** fresh Profile/X import of
`debug_output/tubekit-b02/fixtures/pc03-pentagonal-irregular.step`, SHA256
`32A4AB5360E6AE43EA11E6B486B0132767D2E45F523D0E5E79E000B8A8CB0187`,
is recognized as **Free-shaped tube8, Width80 × Height45 × Thickness1.273 × Length200 mm**.
This is not the rotated tube5 from the older PC-05 run. Current Part row
unchecked, camera/display fixed, only original end labels1/2 before each probe.
Exact native build not rechecked. TubeKit PID19852/HWND134390,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, title EmpowerTubekit; outer bounds
`[6,0,1370,726]`, PNG1364×726. DPI/DPR not measured; no DPI parity claim.

Run: [OBSERVATIONS](../../../debug_output/pc05-shift-20261118/OBSERVATIONS.json),
[five native key events](../../../debug_output/pc05-shift-20261118/NATIVE-KEYS.json),
[comparison image](../../../debug_output/pc05-shift-20261118/51-route-comparison.png).
All49 raw app PNGs, the derived comparison and manual55 full PNG were opened.
Raw helper sidecars retain `model_visual_inspection: NOT_RECORDED`; the explicit
view ledger is OBSERVATIONS, not a rewrite of raw capture metadata.

## Tool boundary

Native screenshot failed three times, including one bounded retry and one
runtime reset/reinitialize; **native capture UNVERIFIED**. Native inventory,
AX and `sky.press_key({window: returnedWindow, key: "Shift"})` returned.
Authorized exact-app Pillow/Win32 fallback captured/clicked/Escaped; every
state-changing action had a viewed before-image and viewed after-image.

Five separate **press-and-release** Shift calls returned success. AX before
these calls reported **105 document, RichEdit Control / richTextBox_Log** as
focus, even while surface-picking tips remained visible. A completed route
after the next fallback click does not prove the drawing handler consumed
Shift. No held modifier, Shift+click, arbitrary SendInput or helper change
was attempted. Focus/routing and route visibility remain limitations.
One native key call can move/paint the pointer/halo; preview differences alone
are not used as geometry evidence.

Opening Add from file from fresh03 sent one click, but its main-window
after-capture was refused as occluded. Fresh inventory found the actual **Open**
dialog, captured/viewed05; no click replay. File import then succeeded.
41 guarded fallback receipts:40 captured after-input states and one sent-input
after-capture failure recovered separately. Five native keys are distinct.
No automatic approval rejection occurred.

## Bounded probes and results

Coordinates below are pixels in the fresh1364×726 app images, **not model
coordinates**. Same image picks do not prove mathematically identical3D endpoints.
Pair A: S`(800,300)` on the broad face, E`(900,365)` on the narrow adjacent side.
Pair B: S`(750,400)`, E`(950,280)` on the broad face. These are evidence locators,
not coordinates to replay after resume.

| Probe | Image/action sequence | OBSERVED result and limit |
|---|---|---|
| P01, A/no Shift | mode11 → S12 → E13 → Escape14 → Undo15 | Green route/start3, bends at visible face boundary; picker restarts. Escape retains result, one Undo restores original two ends. This is session control, not proven factory/default direction. |
| P02, A/one Shift | mode17 → S18 → K01/19 → E20 → Escape21 → Undo22 | Same visible route arrangement as P01; no demonstrated direction switch. API success is separate from drawing-handler delivery. |
| P03, A/two Shift | mode24 → S25 → K02/26 → K03/27 → E28 → Escape29 → Undo30 | Same visible completed arrangement; cannot call this a successful toggle-back because no alternate route was established. |
| P04, pending cancel | mode32 → S33 → K04/34 → Escape35 | Pending preview disappears, no completed line/start3 remains; no Undo issued for this no-completed-line case. |
| Alternate B/no Shift | mode37 → S38 → E39 → Escape40 → Undo41 | Separated visible green spans reach opposite broad-face edges; start3 at S. Connectivity behind the tube not observed. |
| Alternate B/one Shift | mode43 → S44 → K05/45 → E46 → Escape47 → Undo48 | Same visible spans as the matched control; direction effect still OPEN. One alternate pair only; no round/seam/profile expansion. |

Fresh menus10/16/23/31/36/42 all select Curve tool → Drawing wrapping line.
No parameter modal or Finish/Confirm was required. No camera or display change
was made between the paired trials. Each successful second pick committed
one retained route; each identified line was removed by its own Undo.

### Raster comparison, deliberately limited

Unscaled crop`[530,190,1110,540]` in comparison51 contains the visible part;
no geometry was reconstructed. Binary green mask is `G>160, R<80, B<80`.
It includes original green contours as well as new paths.

| Exit images compared | Different mask pixels | Interpretation |
|---|---:|---|
| A,14 versus21 |31 | Differences lie in app pixels`x803–839,y301–323`, around S/cursor/halo. Visible route arrangement otherwise comparable; no exact whole-raster identity claim. |
| A,14 versus29 |31 | Same bounded limitation; no observed alternate route/toggle-back. |
| B,40 versus47 |0 | Equal visible green masks within this crop; not exact3D/topology equality or proof of native Shift handling. |

**INFERRED:** B's separated spans are consistent with a route across hidden
faces. Hidden connectivity, length, winding and shortest/longest/geodesic or
developed-space interpolation remain **OPEN**. No OEM algorithm is inferred
from the no-delta key attempts.

## Reversal, final app and next work

Line Undo15/22/30/41/48 restored the visible two-end fixture each time.
Undo49 removed **only the new import**. Its tooltip already identifies the
next history item as older **Contour vector edit**: **do not Undo further**.
[Final50](../../../debug_output/pc05-shift-20261118/50-final.png),
at01:38:35+07:00, restores original Circle D100 Thickness2_Nest_Nest1,
Circle D100 L302 X1, three results/second active/first locked/checks OFF,
no scratch/modal/picking mode. SHA256
`61C72BC3F98891BE1BCEB4BB93F858CC816F1FCACFA539E9FA283CA555CA93B7`.
No app input after49. A pointer/halo remains visible in the final image.

User-owned TubeKit19852 and untouched LaserTubeCam R51 PID22856 retained
for the ongoing user-requested survey. No app launch/close, Save/Export,
production source/build/test or LaserTubeCam QA. No agent-created process.
Registry/approved/prepared bytes are checked by
[DOC-QA](../../../debug_output/pc05-shift-20261118/DOC-QA.json);
Part correction target remains NOT_REVIEWED and Qt capability unchanged.

**PROPOSED next:** PC-04-G04 — Disrupt text (when bridging), one ON/OFF
pair on a qualifying glyph/bridge fixture, then Undo. First establish what
bridging means from manual/app; do not assume it refers to an existing hole
on the tube. PC-06 Ctrl and PC-13 Shift+mouse remain tool-gated because the
documented ClickInput has no held-modifier parameter. Park PC-05 direction
until supported input can demonstrate handler consumption and an alternate
route; do not repeat this same no-delta sequence as new coverage.
