# Qt Settings/Layers — typography and validation follow-up

2026-11-11, Asia/Bangkok. **Existing Qt product code changed and rebuilt.**
The authorized typography/copy slice is verified. Full dialog visual acceptance is
still **FAIL / known control appearance differences**; full workspace remains
**CONTEXT_MISMATCH**. These are separate from the successful build/tests.

[Compare five states](REVIEW.html) · [provenance/hashes](EVIDENCE.json).
Authority remains [registry](../../APPROVALS.md) → TK-LAYERS-008-SL-R02-P1,
manifest SHA256 `2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
No approved/prepared files changed. R01 remains unsuitable as implementation authority.

## Changes and evidence

- Browser CDP inspection of the frozen HTML establishes that CSS weight500 counts
  use **Segoe UI Semibold**, while initial Qt weight500 resolves to **Regular**.
  Qt now uses Segoe UI/600, which resolves to Semibold with exactMatch=true.
  The [font probe](../../../debug_output/qt-workspace-r02/baseline-font-probe-r02/FONTS.json)
  records the actual browser platform face; final layout reports record Qt fonts.
- Headings/catalogue labels use approved foreground colors; unit values and layer
  IDs follow the HTML bold700 markup. The Color suffix has its muted11px style.
  PreferNoHinting brings fractional text advances closer to the browser target.
  This does not make native glyph rasterization identical.
- Count values moved4px upward. Intent description moved10px up; helper/catalogue
  help5px up; Preview heading2px up; scope radio captions5px down. Header text moved1px
  up. Existing dialog/panel/field hierarchy and dimensions are retained.
- Before Apply invalid state now repeats the detailed validation and retains the
  small metadata/process help. Validation is HTML-escaped; the visible name range
  uses1–40. Normal and invalid impact use fixed17px Qt rich-text lines with measured
  offsets. Browser160% and Qt160% did not produce the same baseline spacing.
- Assign wording/punctuation and Editor readiness/no-pierce punctuation match the
  approved target. Layer model, revision/stale commands, shell and engine gates were
  not changed by this follow-up.

The regression extended the existing invalid Apply test: modal stays open, revision
stays0, both guidance strings are visible, then a valid metadata edit commits once
without Craft change. [RED log](../../../debug_output/qt-workspace-r02/FIDELITY-RED-r01.log)
failed for both missing strings before the product fix. Final relevant suite:
**57/57 PASS**, [log](../../../debug_output/qt-workspace-r02/FIDELITY-CTEST-r08.log).

Final [build log](../../../debug_output/qt-workspace-r02/FIDELITY-BUILD-r08.log), exit0,
Debug, BUILD_UI/OCCT ON, BUILD_MACHINE_MODE OFF. Exact executable:
`out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`, SHA256
`3cf174f190a6da14857af5c626f91fb9678bd6c1226d1bf5d727501e7e079441`.
This is fidelity-r08, distinct from the historical layers-r08 build/hash.

## Selected image review

Opened all5final actual client PNGs,5actual dialog PNGs and5comparison pairs, against
the5exact frozen references: editor, engrave, invalid, assign, no-selection.
These are **five states**, not15independent scenarios. Capture uses real QWidget/
WindowModal grabs plus actual OCCT framebuffer, client1366×768/DPR1. Native frame
and desktop occlusion are excluded; PNGs were not resized to create evidence.
Reference crops are comparison aids; original approved bytes remain linked.

| Region/check | Result |
| --- | --- |
| Editor structure | Scoped layout PASS:984×665 at191,54;8rows;66header/36units/238catalogue/58footer; fields, warnings, error and footer present; no clipping observed |
| Engrave | L8 selected; protected intent/pierce disabled; no-pierce note and two-field readiness visible; no changes disabled |
| Invalid | Empty name/red outline/error bar; full repeated detail/help; Apply stays available for validation; no truncation observed |
| Assign structure/counts | Scoped layout PASS:646×502 at360,135;596×76counts with3columns;1/1/L1 and0/0/None; count placement corrected |
| Assign state | Selected scope, targetL2; ready state Apply enabled; no-selection footer and disabled Apply correct |
| Typography/copy correction | Verified against source markup, browser actual face, effective Qt font reports and opened images |
| Whole dialog visual gate | FAIL remains: checked-radio ring/dot, chevron raster/disabled arrow, disabled input fill/placeholder appearance still differ; not accepted as native exemptions |
| Full workspace/context | CONTEXT_MISMATCH: actual OCCT tube and review presentation, no real solver run; filename has hyphens instead of fixture middle dots; project status and geometry/context are not the approved full production state |

Native font pixels have colored/subpixel fringes and slightly different stroke
coverage from the browser grayscale reference, despite matching family/face/size.
This comparison excludes glyph antialiasing from pixel identity, **not controls or
their placement**. No large masks, tolerance increases, screenshot replacement or
full visual PASS. Real OCCT geometry is separately visible in the full client images;
its correctness/solver acceptance is not established by the diagnostic fixture.

## Retained iterations and operating limits

[R02/r05](../qt-layers-fidelity-r02/FINDINGS.md),
[R03/r06](../qt-layers-fidelity-r03/FINDINGS.md) and
[R04/r07](../qt-layers-fidelity-r04/FINDINGS.md) remain as captured. Earlier direct
font-family `Segoe UI Semibold` unexpectedly fell back to Tahoma; it was rejected,
and no such family override remains. Initial sandbox browser probe failed before
Page.enable (GPU process failure); the scoped unsandboxed headless local probe
succeeded without security/provider changes. No native screenshot-timeout fix claimed.

Approval integrity:10baselines/1407artifacts PASS,
[read-only verification log](../../../debug_output/qt-workspace-r02/FIDELITY-APPROVAL-INTEGRITY-r05.log).
Use `tools/verify-qt-layer-fidelity.py docs/reviews/qt-layers-fidelity-r05/EVIDENCE.json`
to check current hashes/links; it does not rerun build/tests or grant visual acceptance.
Old implementation evidence/verifiers remain historical and pin the old binary/source.
Do not rewrite them or rerun one-shot preparation/checkpoint scripts.

No desktop/TubeKit/hardware input in this follow-up; fresh Qt test interactions and
app-owned captures are separate from prior Pillow/GDI desktop QA. All capture children
exited0; no Qt process remained at final process check. No job pending. No deletion,
move/cleanup, commit/worktree, persistence/export or global/provider/security changes.

Next fidelity slice: correct the listed control artwork/disabled appearances, then
capture/compare again and recheck actual desktop Editor/Assign with the new binary.
Real full production context, persistence, adapters/LTCP, Reports and advanced Craft
remain separate gates/roadmap; this task does not implement them.
