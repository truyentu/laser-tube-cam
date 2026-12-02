# Plan28 T05 — final R46 / approved R02 verification

2026-11-15, Asia/Bangkok. **T05/T06 and M4 GREEN in the approved current-part
V1 scope; Qt implementation ready for user review.** Design approval does not
automatically grant user implementation acceptance.

Final executable `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r46.exe`,
SHA256 `7C983CD51AA001217A89D38CFA6174E1ADB4EC8A23935B2206401877094E7DCE`.
Debug / Machine OFF / OCCT ON; final all-target build exit0. Earlier R46
`530824...` is superseded evidence, not this final binary.

- Full final CTest **663/663 PASS**, zero failures,302.55s. Focused Craft/viewer
  **13/13 PASS**, overlapping the full suite. Desktop guard suite **57/57 PASS**;
  selected **13 baselines** verify PASS.
- Closed-loop serial bug reproduced RED: first sample could face away despite
  a visible portion of the contour. Labels now use a real camera-facing cut/
  engrave sample. Four camera views, partial-hole back-face hiding, Serial
  toggle, selected style, unchanged project and fixed Path Start are verified.
- **18 actual Qt/R02 pairs opened**, client1366×768/DPR1, actual supported F01,
  F02-B/F03/F04/F05 sources. R02 manifest
  `9069E1A76657E2E26A344B999F1F8384CA57690BE0E20EADCDA917DF9F287FE5`.
  [Pairs](comparisons-r02b27/PAIRS.json), [viewer](REVIEW.html).
- Real Microjoint form over prior valid F02-B rejects count1.5; actual Apply/
  Cancel diagnostics independently check unchanged project/revisions/scene.
  Final live GDI Apply keeps the inline error and Cancel reveals the scene.
- Final desktop changed Apply content1→2/Craft0→1, one qualified contour,
  Rendering toggle, unchanged Apply and staged Cancel PASS. All23 successful
  desktop PNGs opened. Saved owned QA fixture; both PIDs17696/26124 closed
  normally and verified gone. User TubeKit19852 untouched.

R02 resolves the required unsupported F02/F04 illustration and error-presentation
gates without adding a composite producer or changing approved bytes. SVG
projection/shading and review-only identity/log text remain declared differences;
Result presentation is audited for source-overlay clearing and retained controls,
not physical placed CAM. Font/equivalent icons ACCEPTED_COSMETIC.

Native CUA UNVERIFIED/os error3 before/after one reset. Desktop client1366×705
with native frame is separate from normalized captures. Picked Start/Microjoint,
physical placed Result CAM, timing, untested full-workspace contexts, OEM numeric
parity/full product/Machine/hardware and user implementation acceptance remain
OPEN. [Evidence](EVIDENCE.json), [desktop](DESKTOP.md), [visual scope](VISUAL-QA.md).

## Historical R45 result — superseded final-binary evidence

Updated: 2026-11-15, Asia/Bangkok. **M3/T04 GREEN; M4 remains PARTIAL.**

Final R45 binary:
`out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r45.exe`, SHA256
`4426749F3CC02069B669F7B9752C2272F2036458EEEC9D835D07DAF7342471F1`.
Debug; Machine OFF; OCCT ON. All-target build a23 exit0.

## Verified engineering behavior

- Final viewer8/8 and controller8/8 PASS. Actual immutable raw/crafted cache
  resolves to a detached validated scene, with complete source identity/stamps,
  layer styles and role geometry. No view action generates or applies work.
- Full final CTest **660/660 PASS**, zero failures,249.99seconds. This includes
  core/source/consumer/persistence/UI regressions; focused counts overlap.
- Helper guards56/56 and Inspire Node25PASS/2SKIP from a21; no helper code changed
  during the final Display-only correction. Final selected13 baseline verify PASS.
- Qualified OCCT picking, source/Result/source/New isolation, stale clearing,
  failed Apply retention, view-only selection/swatches, source Fit All, genuine
  first-motion markers and source-only marker suppression are regression-green.
- Display fixes used RED→GREEN: missing Rendering mode (a20), then the wrong
  centered/header/shaded layout (a22). Final menu retains four ordered choices,
  shares the View rendering preference and uses the compact under-button anchor.

## Actual images and desktop

Final a23 capture/inspection and desktop receipts are recorded in
[EVIDENCE.json](EVIDENCE.json), [VISUAL-QA](VISUAL-QA.md),
[DESKTOP](DESKTOP.md) and the [review viewer](REVIEW.html). Read those exact
final records; historical a17/a20/a21 captures are not final-binary evidence.

App-owned captures use client1366×768/DPR1 with real OCCT framebuffer. Desktop
native frame/client dimensions, guarded interactions and cleanup are separate.
Build/test/serializer hashes do not establish visual or OEM numeric parity.

## Required remaining gates

1. **F02 exact context:** current single-source model cannot reconstruct the
   four-contour parametric+chart+open-mark composite in the approved illustration.
   Actual F02-B uses an imported circle and open mark with real L2/L8 bindings.
   Review a concrete supported-source target revision or separately authorize a
   composite producer. [Details](FIXTURE-REALITY.md).
2. **F04 target alignment:** actual transformed analytic DXF/STEP is valid but
   uses different source curves from the illustration. Do not mark whole-state
   equality from sampler/provenance tests.
3. **Exact rejected-Apply presentation:** controller diagnostic proves retention,
   but does not show the target viewport notice. Existing dialog error workflow
   and that exact target state must remain separately traceable.
4. User implementation acceptance and untested full-workspace contexts remain
   OPEN. Picked tools, physical placed Result CAM paths, machining timing,
   unsupported sources and native TubeKit solver parity are outside this V1.

No approved/prepared bytes, Machine/hardware settings, installed skills, security
or user source data were changed. No deletion/commit/worktree/install was needed.
This is a concrete implementation and review delivery with explicit open gates;
it is not a claim that M4 or the entire product is complete.

Final review viewer:7 browser checks PASS, no errors/broken images; rendered screenshot opened. Browser/QA processes exited.
