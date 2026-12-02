# R02 → existing Qt: Q-SHELL-01

2026-11-11, Asia/Bangkok. User approved R02 and authorized the implementation sequence. This milestone edits **the existing C++/Qt project**; HTML below is only an evidence viewer for actual Qt screenshots.

**Scoped shell layout: PASS. Full approved state / workflow: CONTEXT_MISMATCH, not accepted.** Model/editor/Assign/persistence are follow-on work. The Project layers and process commands remain unavailable until their bindings exist.

[Compare reference and actual images / overlay](REVIEW.html) · [provenance and image hashes](EVIDENCE.json) · [implementation plan](../../plans/qt-cam/05-r02-workspace-fidelity.md) · [approval integrity](APPROVAL-INTEGRITY-r01.json).

## Exact implementation and evidence

- Authority: registry selects `TK-LAYERS-008-SL-R02-P1`, BASELINE SHA256 `2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
- Primary reference: frozen `qa/screens-r02/workspace.png`, SHA256 `ce0a8195dff3a2119996700c76c065182963574f5ef486ef55745ecd98d54997`. This is shell context for empty/result captures, not an exact state match. Empty Main is not independently approved. Frozen `result.png` shows the editor open; it was inspected and excluded as the reference for the closed Qt result shell. Supplemental B07 `screens/workspace.png` was inspected for result selection appearance; it retains the historical 10-color strip.
- Existing target: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`, SHA256 `3f35bd5dbae265f774da7a85a4d2a567be2bf3b5b8f8269cdec3b7b11490385a`. Same target/project, optional output name; previous open executable is preserved. No branch/commit claim: Git CLI was unavailable.
- Machine OFF, UI ON, OCCT ON, Debug. Final build exit0: [build log](../../../debug_output/qt-workspace-r02/BUILD-final-r02.log).
- Actual client1366×768/DPR1, using `QWidget::grab` + the actual OCCT `ToPixMap` framebuffer + actual Qt child overlays. No HTML screenshot is substituted. Native window frame, desktop occlusion and external modal windows are excluded; no successful native desktop capture is claimed.
- Selected actual PNGs were **opened individually**: [empty](../../../debug_output/qt-workspace-r02/final-r01-empty/client.png), [part presentation](../../../debug_output/qt-workspace-r02/final-r01-part/client.png), [result presentation](../../../debug_output/qt-workspace-r02/final-r01-result/client.png). No resizing was used to hide a wrong capture size.

## Per-region assessment after recapture

| Region | Actual result / remaining boundary |
| --- | --- |
| Title |27px, blue `#516f97`, Project layers entry in the approved position. Technical review badge excluded from production. Editor entry intentionally disabled pending real binding. Native outer frame excluded. |
| Ribbon |105px, all8groups in order;24buttons, no clipping at1366. Reviewed SVG shapes rendered to27/16px PNG assets with source/hash provenance; no emoji substitution. Disabled controls reflect missing capabilities, rather than pretending to implement Craft/Nest/Sort. |
| Library |296px,38px tools,105px rows as actually rendered in R02, checks, context region and26px footer. Data presentation is separate from the current legacy single-document model. Real demand field disabled until authoritative model binding. Native indicators/fonts and small text glyphs differ from Chromium; no pixel identity claim. |
| Viewport |x299/y132,1037×464; black background restored. Real OCCT tube/axes differ from the reviewed schematic contours/labels/placement strip. Scene and result-context content are not accepted by this shell check. |
| Playback |x310/y545,1015×43, inside viewport, matching spacing/hierarchy. Existing AnimationController connections retained. Disabled without real preview paths; fixture rows do not enable simulation. Actual playback with generated data remains unverified. |
| Results / Log |x299/y600,1037×145, Results674px +3pxgap +Log360px.7approved headers, matching column layout and brown current-row selection. Tabs removed from the main shell; legacy G-code/diagnostics remain reachable via context menus. Fixture values/locks/checks are presentation evidence, not solver output or persisted results. |
| Layer strip / status |27px strip,8swatches22×23, exact reviewed8-color palette, view-only clicks. Status23px with offline context. No Assign or editor gesture bound to swatch. |

The shell geometry/palette/grouping/placement are sufficiently aligned for the next model binding slice. This does **not** close actual-data, result-context, modal/editor, native-control styling, menus, CAD/selection or full-state fidelity gates. Each follow-on slice still needs its own capture and comparison.

## Verification and corrections

- [Pre-change RED report](../../../debug_output/qt-workspace-r02/before-r01/SHELL-CHECKS.json) retained: old ribbon/library/layers/results/playback failed the target structure.
-22actual geometry/structure/interaction checks PASS per final state:66executions,22unique checks. This includes7headers and4interaction checks. Swatch clicks traverse all8actual Qt buttons, verify exclusive view selection and preserve document dirty/features/contour selection, then restore L1. Unsupported Nest/process are disabled and Nest is separate from legacy Generate. These checks do not establish populated document semantics.
-41existing tests PASS, covering SelectionManager, TubeInfoFormat, PipelineState and ImportOptions: [CTest log](../../../debug_output/qt-workspace-r02/CTEST-shell-r01.log). No core engine source changed.
- Approval/source/prepared integrity PASS:10selected baselines/1407artifacts,99source/85prepared/91links. No approved, prepared or source evidence edited.
- First shell image exposed corrupted toolbar symbols, dark-gray viewport, playback spacing and inherited row borders/backgrounds. Source/stylesheet causes were corrected; recaptures retained under `shell-r01-*`, `shell-r02-part` and selected `final-r01-*`.
- A linker attempt failed `LNK1116/error112` while growing `.ilk` on the constrained disk. Review output now uses `/INCREMENTAL:NO`; subsequent final build passed. Existing files were preserved. NTFS compression was limited to the build directory; no cleanup/delete/move occurred. Disk was still about28MB free before final captures; avoid large new profiles/build copies.
- Final selected images are from the same executable SHA256. Review HTML has local image/link checks; it was not browser-exercised in this milestone. The actual PNGs and JSON are primary evidence.

## What is still open

1. `M-LAYERS`: authoritative8-ID catalogue, protected L1/L8, atomic commands, contour refs, metadata/Craft revision and stale rules, meaningful model tests.
2. `Q-LAYERS` / `Q-ASSIGN`: real staged dialogs, Apply/Cancel/validation/context guards and approved17-state capture matrix. Current fixture context text is not an accepted binding.
3. Explicit stage/capability controller, validated `.ltcp` persistence, pending New/Open coordinator and technical normal/arc/assets gates. Legacy G-code remains labeled separately. No machine operation or TubeKit input performed.

Normal app startup stays empty. Diagnostic part/result rows are opt-in; the actual document remains empty/clean and no solver runs. Existing old Qt window was not closed or hot-reloaded; it does not show these source changes automatically. No approval request is pending for routine continuation of the already-authorized sequence.
