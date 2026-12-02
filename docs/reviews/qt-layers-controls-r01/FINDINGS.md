# Qt Settings/Layers — control appearance correction

2026-11-11, Asia/Bangkok. Existing Qt product code/resources changed and rebuilt.
The requested correction and desktop QA were performed. **No strict whole-dialog
visual PASS is claimed**: small artwork edge/coverage differences and native text
rasterization remain visible in enlarged comparisons. Full workspace is still
**CONTEXT_MISMATCH**, independently of the passing build/behavior checks.

[Five approved/Qt pairs](REVIEW.html) · [Provenance](EVIDENCE.json) ·
[Fresh desktop QA](../qt-layers-desktop-r02/FINDINGS.md).
Authority: [registry](../../APPROVALS.md) selects TK-LAYERS-008-SL-R02-P1,
manifest SHA256 `2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Approved/prepared packages and all earlier evidence are preserved.

## Root cause and product correction

- Old checked-radio QSS filled the indicator and removed its outer colored ring.
  Explicit checked/unchecked13px artwork now retains the blue ring, white gap and
  center dot. Indicator moves1px up; real QRadioButton behavior is retained.
- Old8×6 chevron had a smaller painted footprint. New10×6 artwork and a16px dropdown
  subcontrol restore its footprint and horizontal location. A separate muted artwork
  is selected when disabled, instead of retaining the enabled dark arrow.
- Approved HTML combines disabled input colors with opacity .5 over #f8fafb.
  Qt now uses the resulting #f3f5f6 fill/#d2dce2 border/#c2c9cd foreground, with an
  explicit #b7b8b8 disabled placeholder. Fill pixels match the approved image exactly.
  Normal placeholder gray and disabled primary-button foreground are explicit too.
- Artwork is generated from ellipse/polyline geometry by
  [the local generator](../../../tools/generate-layer-control-artwork.py), with1×/2×
  resources. No screenshot region is used as product artwork. Runtime visual checks
  in this run are DPR1; DPR2 is not claimed verified.

Changes are scoped to LayerDialogs.cpp/resources.qrc and the eight control PNGs plus
generator. Shell, layer model, revision/stale commands and engine are unchanged.
Existing LayerUi tests cover protected controls, validation/Cancel and Assign; no
test merely asserts QSS constants. Historical failing images are the visual repro.

## Build and image verification

Final control-r02 Debug/MachineOFF build exited0; **57/57 relevant CTests passed**.
[Build log](../../../debug_output/qt-workspace-r02/CONTROL-BUILD-r02.log) ·
[CTest log](../../../debug_output/qt-workspace-r02/CONTROL-CTEST-r02.log).
Executable `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`, SHA256
`167c241f41468794b6977b87992d2af29537dbd6bb99abb40d6b2798ecc99a6b`.

All five final client PNGs and five native-size pairs were individually opened
against the five exact approved PNGs: editor, engrave, invalid, assign, no-selection.
Each pair contains the full actual dialog. Capture is real QWidget/dialog grabs
plus OCCT framebuffer at client1366×768/DPR1; no image resizing for evidence.
Initial control-r01 captures and both enlarged-study iterations remain retained.

| Check | Actual result |
| --- | --- |
| Radio | Solid-dot defect corrected; ring/gap/dot and selected/unselected states visible; checked center on target row |
| Chevron | Undersized/left-shifted defect corrected; enabled and disabled artwork now distinct |
| Disabled inputs | Fill/border match sampled target colors; text/placeholder muted; Engrave intent and pierce remain disabled |
| Dialog structure | Existing984×665 Editor and646×502 Assign geometry retained; fields/footer present; no clipping observed |
| Strict whole-dialog visual | FAIL remains for small unaccepted artwork coverage/edge differences and existing fine typography/geometry differences; not hidden by masks/tolerance |
| Full workspace | CONTEXT_MISMATCH: diagnostic fixture/OCCT presentation, source-name punctuation/project state differ from approved production scene |

Enlarged diagnostics (left approved/right actual):
[Radio](../../../debug_output/qt-workspace-r02/control-study-r02/radio-pair.png),
[enabled arrow](../../../debug_output/qt-workspace-r02/control-study-r02/arrow-pair.png),
[disabled arrow](../../../debug_output/qt-workspace-r02/control-study-r02/disabled-arrow-pair.png),
[placeholder](../../../debug_output/qt-workspace-r02/control-study-r02/disabled-placeholder-pair.png).
For example, the new enabled arrow has a slightly different top-edge raster than
the browser native arrow. Controls are not granted a blanket native-rendering exemption.

## Fresh actual desktop behavior

Pillow/GDI screenshots and guarded one-action receipts pin the **same new hash**.
Verified protected Engrave/no popup, editor Cancel, actual DXF import, Selected→All
radio, target dropdown, no-op/ready/disabled Apply, L1→L2 with Craft0→1, reopen BeforeL2,
same-target no-op and Cancel retaining revision1. See the separate desktop findings.
Native Computer Use supplied launch/literal filename typing; native screenshot timeout
was not repaired or rerun. No TubeKit/hardware input, real solver, export or persistence.

Final observed desktop: [28-final-main](../../../debug_output/qt-layers-desktop-r02/28-final-main.png),
2026-11-11 14:00:05 Asia/Bangkok, dirty QA fixture, one contourL2/Craft1, no modal,
no generated paths/results. App left running, no pending job and no input after28.
Do not relink while it is open; fresh-observe on resume.

Inline source/resource review found no model/engine changes. No agents, commits,
worktree, deletion/move/cleanup, global/provider/credential/security/UAC changes.
Remaining strict visual details are in the table above; production context,
persistence/dirty coordinator, adapters/LTCP, Reports/advanced Craft remain separate.
