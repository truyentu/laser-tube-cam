# Settings/Layers — context R03 implementation review

Design authority: [registry](../../APPROVALS.md) → [SL-R02-P1](../../approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json).
Manifest SHA256 `2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Candidate Debug/Machine OFF executable SHA256
`0c9cf0ec1b64e9b0ced75fbb64afebd3ccb89c84fb4e0172b4499f5e88c4b305`.
Approved/prepared bytes unchanged. No implementation acceptance recorded.

## Direct product changes

`LayerContextWidget` replaces the previous combined rich-text context label with
live text blocks. Explicit line boxes/margins follow measured frozen HTML geometry;
body/heading use #222 and muted content #777. Binding rows have bordered10px color
swatches and18px spacing. Identity is a keyboard-capable checkable QToolButton;
its collapse state survives context refresh. The scoped scrollbar retains native
QScrollBar behavior and restores end markers/10px thumb. Current-result actions
remain disabled because their engine adapters are unavailable.

This is a direct Qt code change, with source hashes in [EVIDENCE](EVIDENCE.json).
Inline review covered wrapping/resize, lifetime/refresh, disclosure, selection guards,
result/source separation and capability guards; no additional behavior blocker found.
No product source edits followed final02 build/capture.

## Verification and actual inspection

- Sequential final02 build exit0;60/60 relevant CTests PASS in the ongoing run.
  Identity collapse/refresh regression was observed RED before implementation, then GREEN.
- Nine same-hash actual clients at1366×768/DPR1 opened, plus five exact frozen dialog
  pairs, two context triplets and two full-workspace pairs. Individual OCCT framebuffer
  PNGs were not separately opened; actual OCCT full clients were opened.
- Four diagnostic workspace states verified with the same D100/t2/L100, pA/pB,
  c1L1/c2L2/c3L8, partselectionc1 or resultnone/rB, viewL1, clean revisions and
  Fresh results placements1/2/2/rAlocked. No fake imported geometry/solver result.
- Final-hash desktop smoke: editor/Cancel, existing QA DXF import, collapse identity,
  Selected0/All1/8targets, L1 no-op/disabledApply, ApplyL1→L2/Craft0→1, retained collapse
  through refresh and reopening identity. See [desktop images](DESKTOP.html) and
  [action evidence](DESKTOP-EVIDENCE.json). Pending Assign Cancel, post-Apply reopen/
  disabled-click and positive selection/filter/stale/locked branches were not repeated
  in this smoke; earlier hashes/tests remain separate evidence.

## Visual findings and limits

| Region | Observed result | Gate |
| --- | --- | --- |
| Context text/colors | Blue body text corrected to black; muted counts and descriptions restored | Improved; fine glyph raster remains |
| Context rows/spacing | Swatches, paragraph positions, identity origin and scrollbar/end arrows closer to exact R02 | Fine subpixel/line rounding residuals remain |
| Five dialogs | Hierarchy, dimensions, controls and reviewed radio/chevron assets retained | Strict fine glyph/control-edge FAIL remains; no waiver |
| Full shell | Ribbon/groups, panels, results columns and layer strip retained | Small inherited font/edge/rounding differences remain |
| Part fixture/context | Exact frozen workspace is authority; common diagnostic data verified | Data PASS does not grant visual PASS |
| Closed result rB | Supplementary rendering from unchanged frozen source; frozen result.png contains editor modal | Not a newly approved PNG/state |
| Schematic/OCCT | Core-bound capture-only schematic inspected separately from real OCCT full clients | SVG/Qt edge differences and actual OCCT renderer/scene not pixel parity |
| Capabilities | Unsupported Craft/Nest/Sort/playback/export remain disabled | Engine acceptance open |

Whole unmasked context meanRGBdelta decreased from9.976→5.713 (part) and
9.732→6.676 (result). These are diagnostics, without an acceptance threshold or masks.
See [metrics](../../../debug_output/qt-layers-context-r02/pairs02/METRICS.json).
**Strict whole-dialog/full-workspace fidelity remains FAIL for disclosed residuals.**
Do not replace approved screenshots, increase tolerance or claim engine/native parity.

Production's single-document import still lacks authoritative multi-part/demand/
persistence/result adapters. Save/Open, dirty coordinator, LTCP, normal-arc, Reports
and advanced Craft remain separate scopes. No solver, machine or export run here.

## Desktop recovery and handoff

Open11 was sent but no expected main after-image existed. Fresh list revealed a
duplicate-title Windows notice; capture12 showed "The file name is not valid" for
the slash-form filename. Dismiss13, replace the selected path with Windows separators14,
Open15 succeeded. No blind replay, guard bypass, ACL or security change.
The native screenshot timeout is NOT_FIXED; existing Pillow/GDI works.

Last desktop23: dirty QAtriangle,1checkedpart/demand1,1holeL2,0selected,viewL1,
Craft1,0results,identity expanded,stopped/no modal/job/preview data. App left open,
no input after23. Fresh list/capture/view before any later input. Do not relink
while running. Prior d811/source and intermediate c8ec binaries were copied to
archives without deleting/moving user data. One-shot writers must not be replayed.

Next within scope: use the exact R02 regional pairs to isolate remaining fine glyph/
control edges and inherited shell rounding. Any new binary needs fresh hash/capture/
targeted desktop verification. Production/engine acceptance remains a separate gate.
