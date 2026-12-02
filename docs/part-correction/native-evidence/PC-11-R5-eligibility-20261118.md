# PC-11-G01 — selected R5 end gives no-op

Date:2026-11-18, Asia/Bangkok. **R5_NOOP_OBSERVED / G01_RECORDED_BOUNDED**.
User authorized one Quick set special toolpath invocation on the prepared R5 end.
Exactly one R5 invocation made; **command + Cancel**, no visible special path
and no warning dialog. No Undo: no identified mutation to reverse.

## Sources and preconditions

- [R0 positive control/R5 preparation](PC-11-R0-control-R5-ready-20261118.md):
  prior imported80×80/R0/t2/L200 selected end succeeded once, four sublabels,
  grouped side pick, one exact Undo. Native R5 created with80/80/R5, L200/t2,
  left/rightZ0. Existing prepared fixture reused, not recreated in this probe.
- Manual physical/printed59 §8 text and full PNG reopened in this run: four-cut
  use case for zero-radius rectangular tube. PDF SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Manual does not itself prove that every R>0 is rejected.
- R0 source STEP remains `debug_output/tubekit-b02/fixtures/pc10-narrow-wide.step`,
  SHA256 `AB7D4B02D44840E47D48FE0B80AFF9ABCC804FC1E181C1E1ECFB9BFCED18F1E8`.
- Raw evidence: [pc11-g01-r5-probe-20261118](../../../debug_output/pc11-g01-r5-probe-20261118/).
  Five app PNGs01–05 actually opened; three guarded inputs, no failed/replayed input.
  Native AX/inventory worked; native screenshots remain UNVERIFIED/not retried.
  Authorized exact-executable Pillow/guarded-click fallback used.

## Observed sequence

Fresh native/fallback inventory identifies user TubeKit **PID22932/main528096**,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, title `EmpowerTubekit`, visible/not
minimized, bounds[-8,-8,1374,736], captures1382×744. Client dimensions/DPR not
independently measured; no other-DPI or native visual-parity claim.

| Evidence | Action/outcome — OBSERVED |
|---|---|
| 01 | R5 current header80×80/R5/t2/L200 mm, green unselected near end1/far2. Both R0/R5 Parts retained, all checks OFF, empty result table; no modal/menu/mode. Native before-log contains only earlier R0 command/Undo and R5 Add. |
| 01→02 | One guarded right-edge click selects the entire dotted near end, parent1 purple. Header remains R5; no library checking. |
| 02→03 | Curve tool menu opens; selected end retained, Quick set special toolpath visible as first item. |
| 03→04 | One guarded popup-click invokes PC-11. Menu closes, selected end remains; no1_1…1_4/corner markers, no warning/parameter dialog. Log adds `(11/18 16:10:24) Command: Quick set special toolpath` then same-time `Cancel`. |
| 05 | Read-only fresh final capture identical hash to04; no intervening input. Same selected R5 end1/far2 and no special labels/modal/menu/mode. Native final inventory exposes main only for TubeKit. |

[Before AX/log](../../../debug_output/pc11-g01-r5-probe-20261118/native-before.json),
[after-command AX/log](../../../debug_output/pc11-g01-r5-probe-20261118/native-after-command.json),
[final AX/inventory](../../../debug_output/pc11-g01-r5-probe-20261118/native-final.json).
The `Cancel` line is the app's direct command outcome; the agent did not press
Cancel/Escape or dismiss a dialog. No second PC-11 attempt, Redo or Undo.

## Comparison and limits

| Tested fixture | Selected near-end result | Reversal |
|---|---|---|
| Imported80×80/R0/t2/L200, unchecked library | Four yellow1_1…1_4 and corner markers; one side selects whole end | Prior exact PC-11 Undo verified |
| Native standard80×80/R5/t2/L200/bothZ0, unchecked library | Command+Cancel, no visible special-path result/warning | No mutation identified; no Undo |

**OBSERVED:** tested R5 branch is a no-op. Selected-end viewport pixels before
and after are compared in DOC-QA; whole screenshot changes because log appends.
Near/far contours remain visually unchanged. No successful R5 output exists for
a post-command grouping test; it would add no evidence to treat the already
selected input contour as output grouping. Hidden data/transaction effects remain
unmeasured; do not claim exact memory/BRep identity from raster equality.

**INFERRED:** this result is consistent with the manual's R0 use case and an
eligibility distinction in the tested pair. **OPEN:** strict causal radius rule,
near-zero threshold, all R>0 profiles, exact geometry/extension/order, metadata,
process/Result/CAM effects and persistence. R0 was imported with side features;
R5 was generated as a native standard part without them. Nominal dimensions and
same selection type do not remove source/construction/representation confounds.

G01's finite two-probe slice is **RECORDED BOUNDED**: one R0 success and one R5
no-op. No radius sweep/extra profiles needed to record this question's outcome.
Overall PC-11 stays **E1_NATIVE_PARTIAL**; no algorithm/OCCT/producer/code or
target acceptance claim.

## Final boundary and process lifetime

Final05 **2026-11-18 16:10:55.455+07:00**, SHA256
`C9CD3C6E02E71A9DDEA8E30D9D5D230EDF0783941248FCC89FB35BE6E77E5112`.
Last input was03→04. Both unsaved scratch Parts retained; R5 current/selected,
all checks OFF/no results/modal/menu/mode. No scratch Add removal or setting edit.
Wizard80/80/R5/L200/t2/bothZ0 and importX are inherited from preparation, not
reopened here. Before/after Undo label and disabled Redo unchanged in AX, but
tooltip is historically stale and not authority for a safe cleanup operation.

User TubeKit22932 kept for ongoing authorized Part correction survey; untouched
user LaserTubeCam R51 PID22856 retained. Old19852/agent8912 absent. No launch/
close/agent-created app, Save/Export, source edit/build/tests/LaserTubeCam QA or
hardware action in this run. Qt-G07/producers/approval unchanged; Part correction
target NOT_REVIEWED. [DOC-QA](../../../debug_output/pc11-g01-r5-probe-20261118/DOC-QA.json)
checks source/protected bytes, images/receipts/log delta, links/processes, not Qt/CAM.

Next proposed: docs-only remaining-gap review to choose the next bounded E1
behavior question. Do not automatically extend G01 into numeric sweeps or code.
