# PC-09-G01 — Segment length / Tolerance validation

2026-11-18, Asia/Bangkok. **G01 bounded editor-validation survey RECORDED,
8/8 probes. PC-09 remains E1_NATIVE_PARTIAL.** This is a native TubeKit
behavior survey, not a LaserTubeCam implementation or an algorithm contract.

## Scope and sources

- **MANUAL:** TubeKit.pdf physical/printed57–58, section6; text and both full
  page PNGs reopened and inspected. The manual describes length, tolerance,
  remainder merging and process loss; these pages do **not** specify a policy
  for zero/negative values. Manual SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Full images: [57](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-057.png),
  [58](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-058.png).
- **OBSERVED fixture:** existing STEP
  `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
  Import with Tube extension Z; native description rectangular80×80/R0/t2/L200.
  Bottom view, H135 selected; H145 remains an unsplit control.
- Current/Selected only; Part and Nest OFF throughout the eight probes and
  both submissions. Intake11/resume12 had Current/All + Nest/Selected:13–15
  isolate scope before the first probe. After Cancel22, form24 restores the
  previous confirmed scope;25–27 isolate it again before Confirm28.
- [Raw run / images](../../../debug_output/pc09-g01-validation-20261118/),
  [OBSERVATIONS](../../../debug_output/pc09-g01-validation-20261118/OBSERVATIONS.json),
  [final identity audit](../../../debug_output/pc09-g01-validation-20261118/FINAL-INVENTORY.json).
  Manifest includes image hashes, eight entered→blurred pairs and action counts.

## Eight probes

Each value was replaced through supported `sky.set_value`, with fresh
accessibility observation, actual entered-image inspection, one Tab, and a
fresh inspected after-image. Entered `0`/`-1` appears as `0.`/`-1.` while
focused. The **displayed field value after Tab** is what the table calls
effective; it is not an internal backend-value readback.

The counterpart stays Tolerance0.01 for length probes, or Segment length40
for tolerance probes. Geometry starts whole and no Split is submitted between
the field probes. Negative length replaces the previous normalized length in
the same form; the counterpart is unchanged. Both lengths are restored to40
before any submission.

| Probe | Mode | Requested field/value | Entered image | After Tab | Observed outcome |
|---|---|---|---|---|---|
| G01-01 | Equal | Length0 | [16](../../../debug_output/pc09-g01-validation-20261118/16-equal-length-zero-entered.png) | [18](../../../debug_output/pc09-g01-validation-20261118/18-equal-length-zero-tab.png) | 0.01 mm |
| G01-02 | Equal | Length−1 | [19](../../../debug_output/pc09-g01-validation-20261118/19-equal-length-minus-entered.png) | [20](../../../debug_output/pc09-g01-validation-20261118/20-equal-length-minus-blur.png) | 0.01 mm |
| G01-03 | Equal | Tolerance0 | [32](../../../debug_output/pc09-g01-validation-20261118/32-equal-tol-zero-entered.png) | [33](../../../debug_output/pc09-g01-validation-20261118/33-equal-tol-zero-blur.png) | 0.01 mm |
| G01-04 | Equal | Tolerance−1 | [34](../../../debug_output/pc09-g01-validation-20261118/34-equal-tol-minus-entered.png) | [35](../../../debug_output/pc09-g01-validation-20261118/35-equal-tol-minus-blur.png) | 0.01 mm |
| G01-05 | Max | Length0 | [37](../../../debug_output/pc09-g01-validation-20261118/37-max-length-zero-entered.png) | [38](../../../debug_output/pc09-g01-validation-20261118/38-max-length-zero-blur.png) | 0.01 mm |
| G01-06 | Max | Length−1 | [39](../../../debug_output/pc09-g01-validation-20261118/39-max-length-minus-entered.png) | [40](../../../debug_output/pc09-g01-validation-20261118/40-max-length-minus-blur.png) | 0.01 mm |
| G01-07 | Max | Tolerance0 | [43](../../../debug_output/pc09-g01-validation-20261118/43-max-tol-zero-entered.png) | [44](../../../debug_output/pc09-g01-validation-20261118/44-max-tol-zero-blur.png) | 0.01 mm |
| G01-08 | Max | Tolerance−1 | [45](../../../debug_output/pc09-g01-validation-20261118/45-max-tol-minus-entered.png) | [46](../../../debug_output/pc09-g01-validation-20261118/46-max-tol-minus-blur.png) | 0.01 mm |

**OBSERVED for all eight:** entered text is temporarily visible; Tab replaces
it with0.01 mm, no error modal is shown, and Confirm remains visually enabled.
There is no observed invalid-value error/no-op command: the invalid requested
number is normalized before submission. In particular, no Split was run with
Segment length0,−1 or0.01. Frame17's filename says “blur”, but clicking the
static label did not move focus; only Tab18 establishes the first blur result.

**INFERRED:** a lower-bound clamp consistent with0.01 mm for these inputs.
Do not generalize it to all decimals, edit routes, numeric range/precision or
backend constraints. Direct Confirm/Enter while invalid text is still focused
was not tested; that does not prevent recording this planned after-Tab slice.

## Controls, Cancel and reversal

| Case | Before / submission | After | Reversal / outcome |
|---|---|---|---|
| Valid Equal | Whole selected H135 at22; isolated Equal40/0.01 at27 | [28](../../../debug_output/pc09-g01-validation-20261118/28-equal-control-split.png): three dividers/four visible portions with labels3–6; H145 whole | [29](../../../debug_output/pc09-g01-validation-20261118/29-equal-control-undo.png): one Undo restores whole H135 |
| Max after tolerance normalization | Whole selected H135 restored29; no Split during the intervening field probes; Max40 and displayed tolerance0.01 after `−1`→Tab46 | [47](../../../debug_output/pc09-g01-validation-20261118/47-max-normalized-control-split.png): three dividers/four visible portions, H145 whole | [48](../../../debug_output/pc09-g01-validation-20261118/48-max-control-undo.png): one Undo restores whole H135 |
| Cancel after numeric edit | [50](../../../debug_output/pc09-g01-validation-20261118/50-cancel-entry.png) reopens Max40/0.01, Current/Selected only; [51](../../../debug_output/pc09-g01-validation-20261118/51-cancel-zero-edit.png) enters length0 without Tab | [52](../../../debug_output/pc09-g01-validation-20261118/52-cancel-after-edit.png): Cancel closes, H135/H145 whole, no additional Split log | Next Undo53 removes scratch import, confirming no extra geometry command before it |

Both controls confirm with displayed **40/0.01**, not with zero/negative
parameters. Equal and Max divider positions visibly differ; no exact lengths
or new general count formula are inferred from their raster positions.
Reopen50 records session retention after the Max submission. After Cancel52,
parameter retention was not reopened; no disk-persistence claim is made.

## Transport and evidence accounting

Native screenshot attempts failed three times: initial capture; fresh
inventory/activate/retry; one runtime reset/reinitialize and fresh retry. Exact
error: `window capture timed out: timed out waiting on channel`. Native capture
is **UNVERIFIED**. Fresh native inventory/accessibility and field/key actions
work. No screenshot failure is treated as an uncertain numeric mutation.

The authorized exact-TubeKit Pillow/Win32 helper provided54 PNG/sidecar pairs,
all opened: inherited intake01–11 reopened, resumed survey12–54 inspected.
There are31 guarded helper receipts, all with inspected after-images, plus
20 supported native field/key actions (11 set_value, nine Tab). Native AX
action results remain in the session transcript; OBSERVATIONS is a derived
record, not a fabricated raw AX receipt. Existing helper/installed skills and
Windows security/settings were not modified. Manual57–58 text/full images
were reopened separately. File/hash checks do not replace those inspections.

## Cleanup and exact resume boundary

Undo29 removes Equal Split; Undo48 removes Max Split; Cancel52 adds no Split;
Undo53 removes the scratch import. Tooltip53 now says **Undo Contour vector
edit**: stop here, do not Undo older work. [Final54](../../../debug_output/pc09-g01-validation-20261118/54-final.png),
2026-11-18 **00:17:18 +07:00**, SHA256
`BAC30C31D67E457AE5CB7A2B633ED7264E53B3D2D70C98506BB32082BCE9D828`,
shows original Circle D100 L302/X1, three original results, second active,
first locked, result checks OFF, no scratch/no modal. No app input after53.
Visible canvas is restored; log/history/form-session memory are not a
byte-identical rollback of the application's internal state.

Final read-only audit: TubeKit PID19852/main HWND134390, executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`; window1364×726 at[6,0,1370,726],
client1362×725, DPI96, monitor handle65537, foreground main, no modal.
Audit timestamp is later than the final image; it is a separate identity check.
TubeKit and untouched user-owned LaserTubeCam R51 PID22856 remain open for the
survey/user session. No GUI launch/close, Save/Export, production source/build/
test, LaserTubeCam QA, approval/prepared-byte changes or machine action.

## Next bounded task

**PC-09-G02 — Positive boundary/count**, NOT_RUN: same H135, tolerance0.01,
Current/Selected only; Equal44.9/45/45.1 then135/136 in Equal and Max, with
effective-value, visible count/no-op and one Undo per mutation. C03 is now
RECORDED BOUNDED; C04 remains OPEN. G03–G06/P2 and R01–R05 research remain OPEN.
No algorithm/producer/TDD phase was started; no Qt capability upgrade.
