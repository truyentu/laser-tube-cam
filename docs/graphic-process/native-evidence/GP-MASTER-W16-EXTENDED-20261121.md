# GP master W16 — Max/Min + kerf composition

2026-11-21, Asia/Bangkok. **F05_NATIVE_REFERENCES_AND_SIX_CASE_COMPOSITION_RECORDED_BOUNDED / W16_DONE_BOUNDED / NEXT_W17**.
[Queue](../behavior-survey/MASTER-QUEUE.md) / [card](../behavior-survey/functions/GP-04-compensation-extended-style.md) / [locator](../behavior-survey/evidence/E-GP-MASTER-W16.md).
Manual/native behavior survey; no LaserTubeCam implementation or recovered algorithm.

## Source, fixture and context

- MANUAL: TubeKit.pdf physical/printed38–39, text and full-page PNGs reopened. Max described as Boolean sum; Min as Boolean difference. These are OEM intent descriptions, not proof of internal Boolean/projection/kerf order. Physical/printed49 text/full PNG also opened: import defaults to outer-wall contour; **Inner contour** changes it to an inner-wall toolpath. This separate command is used here only as a W16 measurement dependency, not a completed Special Process survey.
- PDF SHA256 `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`; edition/build correspondence UNKNOWN.
- Existing user-opened `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID24212/main HWND48369402. Same instance as W15; no launch/close/kill. Fresh001 agrees with W15 circle-array boundary.
- F05 [construction record](../fixtures/GP-04-oblique45-r0-t6.md); STEP `debug_output/tubekit-b02/fixtures/gp04-oblique45-r0-t6-20261119.step`, SHA256 `de43523a8da042cb66c18d2eb536e6bb8a14ca8190a4d389dfd48636ca8df65d`.
- First filename-only import under Auto007 incorrectly produces Flat steel Width200/Thickness80/Length80. Own Import Undo008 restores W15 sources. Second import explicitly selects extensionZ011 before Open013; settled013/header confirms **Rectangular80×80/R0/t6/L200**. No second fixture generated. ProfileON/leads3mm/nestedOFF/outer-wall-onlyOFF inherited.
- Top-view menu014→015 logs **Bottom view**, same historical discrepancy. RenderingOFF; serial/start marks visible. Two native zoom inputs016/017, then fixed view throughout the matrix. One selected hole2; library checkboxesOFF, Results empty. Two older W15 sources retained.
- Main screen capture1382×744/rect[-8,-8,1374,736]. Separate client size/monitor/DPI UNVERIFIED. Native screenshot prior W15 timeout/retry/reset-fresh failure remains UNVERIFIED; W16 does not retry that exhausted route. Existing scoped Pillow/nativeAX/scroll/set_value used.

## Native measurements

All coordinates below are **native reported XYZ in mm**, U-axis−180°. They are selected curve points near the long-axis extrema (X≈−0.06), **not endpoint/cardinal-qualified exact extrema**. Native Interval is the straight chord between those points, not contour length or a certified ellipse major axis. Source CAD coordinates are not substituted for native measurements.

Every compensation trial starts from the same original outer contour and is independently undone. Fixed flags: Selected graphic, cutoffON/holeON, Auto judge, Corner90°. Only Compensation0/0.5 and extendedOFF/Max/Min vary.

| State | Native start XYZ | Native end XYZ | Interval / QuantityY mm | Evidence |
|---|---|---|---|---|
| Outer baseline |(−0.0575,85.8585,−40)|(−0.0599,114.1419,−40)|28.2834|018–020|
| ExtendedOFF / 0 |(−0.0575,85.8585,−40)|(−0.0599,114.1419,−40)|28.2834|024–028; Undo029|
| Max / 0 |(−0.0576,79.8585,−40)|(−0.0599,114.1419,−40)|34.2834|032–036; Undo037|
| Min / 0 |(−0.0575,85.8585,−40)|(−0.0586,108.1419,−40)|22.2834|040–044; Undo045|
| ExtendedOFF / 0.5 |(−0.0589,86.3586,−40)|(−0.0589,113.6418,−40)|27.2832|049–053; Undo054|
| Max / 0.5 |(−0.0576,79.8585,−40)|(−0.0599,114.1419,−40)|34.2834|058–062; Undo063|
| Min / 0.5 |(−0.0575,85.8585,−40)|(−0.0586,108.1419,−40)|22.2834|066–070; Undo071|
| Separate Inner contour reference |(−0.0576,79.8585,−34)|(−0.0586,108.1419,−34)|28.2834|072–076; Undo077|

AX logs: `BASELINE-AX.json`, `MATRIX-AX.json`, `INNER-REFERENCE-AX.json`, `FINAL-LOG-AX.json` under [raw run](../../../debug_output/gp-master-w16-20261121/).

## What this distinguishes

**OBSERVED:** native inner reference is at Z−34; outer reference/output compensation is at Z−40. Inner reference's sampled Y pair is shifted−6mm versus outer, with equal reported chord. Max's sampled Y range takes the lower inner-reference Y and higher outer-reference Y; Min takes the lower outer-reference Y and higher inner-reference Y. Max/Min retain one hole label2, no new Result/group. Viewport is too zoomed to freshly verify the two end contours in these trials.

**OBSERVED:** ordinaryOFF0.5 changes the sampled Y positions inward by about0.5001mm per side, chord28.2834→27.2832. Max0/0.5 have identical displayed paired XYZ/Interval; Min0/0.5 also have identical displayed paired XYZ/Interval. The tested0.5 does **not** add a visible/measured0.5mm inward shift to the extended output at these points. A white original reference becomes visible in the0.5 cases.

**INFERRED:** the sampled ranges and visible Max enlarged/Min lens-shaped paths are consistent with outer/inner projection envelope/overlap behavior. A simple additional uniform0.5mm inward offset of the displayed Max0/Min0 paths is inconsistent with the sampled endpoints in these trials. This does not identify internal operation order, imply an exact recovered Boolean, prove kerf globally ignored, or establish physical branch fit.

[Derived comparison](../../../debug_output/gp-master-w16-20261121/DERIVED-COMPARISON.png) uses opened native crops only. [Raster accounting](../../../debug_output/gp-master-w16-20261121/RASTER-COMPARISON.json), crop[720,200,940,510]: OFF0 versus baseline0 green-mask differences; Min0 versusMin0.5 zero; Max pair5 differences. Four Max differences are white start-marker pixels at X826/832,Y204/205; one is a green/reference antialias threshold crossing at913,344. These raw differences are preserved, not masked into an equality claim. Final079 versus baseline017 green mask0differences. Raster evidence is not mm metrology or proof of complete analytic boundary equality.

## History, boundaries and disposition

- Six Compensate Confirms, six separate own Compensate Undos. OFF0 still logs an undoable command despite matching baseline measurements/display. One Inner contour command and its separate Undo. No Redo/Clear tested in W16; historical GP04 Undo/Redo evidence remains inherited.
- Import accounting: two attempts, first unsuitable Auto import undone; correct Z import retained. Next Undo after077 is **the F05 Import — DO NOT RUN for cleanup**. W15 sources/history remain beneath it.
- Final079 original outer ellipse/no selection/modal/Measure, F05 active, checksOFF/Results empty.078 blank click did not deselect; fresh Esc079 visibly did. Last committed form memory **0.5mm / Selected / Auto / 90° / extendedON / Min**; not restored or represented as factory defaults.
- 72 fallback action receipts;002/006 are absent after-images after sent inputs with wrong expected titles. Reobserved003/007 without replay.77 actual app PNGs individually opened, plus one derived comparison opened. Four native state-changing inputs (two scroll/two set_value) captured and inspected. No input after079.
- User-owned TubeKit24212 kept for authorized W17. Final inventory no LaserTubeCam/DRAW; no agent GUI launch/close/kill. No Save/Export/editor geometry edit, helper/security/SDK/product/approved-package/algorithm change or product build/tests. Qt capability unchanged; disk persistence unverified.

**W16 DONE_BOUNDED** covers the declared F05 six-case observable composition and sampled native reference/output matrix. Exact extrema, complete envelope/junction topology and tolerance remain **OPEN** under GP-04-EXACT-BOUNDARY/W34; no exact equality or tolerance acceptance claimed. A second angle/thickness is conditional in W16 and not triggered for this bounded observation: no internal-order proof or cross-profile invariance is being attempted. Other angle/thickness/curved/seam eligibility remains W30. Full GP04 and full GP survey remain PARTIAL.9/36 packages now DONE_BOUNDED; W14/W15 and prior blockers retained. Next eligible **W17 — Conner/Grid/Manual remaining controls**.
