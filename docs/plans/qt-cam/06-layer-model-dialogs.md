# Settings/Layers implementation slice

Selected authority: TK-LAYERS-008-SL-R02-P1 (registry); no new design decision.
Execute inline, no agents. Preserve approved/prepared bytes and existing shell.

1. RED/GREEN core command tests: eight stable IDs, protected intents, atomic validation,
   metadata/content versus per-part Craft revisions, retained stale result snapshots,
   scoped references, captured context, no-op, optional en-US numbers.
2. Add the authoritative layer state to the existing TubeDocument/controller. Its part
   registry stores contour bindings/revisions only, not a second geometry/part library.
   Bridge the legacy single-document feature inventory at an explicit topology epoch;
   do not infer stable identity across recognition. Keep real capability unavailable.
3. ProjectLayersDialog: staged whole catalogue, Apply/Cancel, protected roles and optional
   values. AssignLayerDialog: captured selection/all/filter/counts/guarded atomic Apply.
4. Actual Qt interactions and captures, build Debug/Machine OFF, relevant CTests,
   image inspection against frozen editor/assign/invalid/engrave/all/mixed states.
5. Record exact limits, update CURRENT/status. LTCP and real engine adapter stay separate.

## Geometry/control map (client 1366 x 768, DPR 1)

| Approved region | Qt widget/objectName | Client bounds |
|---|---|---|
| Editor | ProjectLayersDialog / projectLayersDialog | 191,54,984,665 |
| Header / units / footer | dialogHeader / projectUnits / dialogFooter | heights 66 / 36 / 58 |
| Catalogue | layerCatalogue, layerRow1..8 | x192..429, width238; rows36, gap4 |
| Fields | layerName, layerColor, layerIntent | x452,y228/295; height32 |
| Suggestions | layerFeed, layerPower, layerPierce | x452/690/928,y430; height32 |
| Preview / impact | layerReadiness / layerImpact | y471 / 518 (Engrave adds note) |
| Assign | AssignLayerDialog / assignLayerDialog | 360,135,646,502 |
| Scope | assignSelected / assignAll | x385,y258,596x58 |
| Filter / target | assignFilter / assignTarget | x385/718,y353; height32 |
| Counts / notice / footer | assignCounts / assignImpact / dialogFooter | y402 / 488 / 579 |

Modal is an actual frameless Qt WindowModal QDialog with a Qt child shade. Capture
composites the actual dialog grab after the actual OCCT framebuffer and shade. It
blocks workspace input; native QDialog Escape/close discard.
Native outer frame/OS occlusion remains outside app-owned capture evidence.

## Progress

- [x] Core model and command verification:9new core tests PASS.
- [x] Controller bridge and UI interaction verification:7Qt/controller tests PASS.
- [x] Fresh build/captures and visual findings:57relevant CTests PASS;12r08dialog/state
  images and empty startup opened; scoped layout PASS / full-state CONTEXT_MISMATCH.
- [x] Checkpoint: [findings](../../reviews/qt-layers-v1-r01/FINDINGS.md), CURRENT/status.
- [x] Actual desktop follow-up via user-authorized Pillow/GDI: protected Engrave,
  invalid/Cancel/reopen, real one-contour DXF import, Assign L1→L2/Craft0→1 and
  reopen/no-op/final Cancel. [Desktop evidence](../../reviews/qt-layers-desktop-r01/FINDINGS.md).
  Full-state remains CONTEXT_MISMATCH; typography/copy and real result context gates
  are recorded separately. No product rebuild in this follow-up; helper30/30tests.
- [x] Subsequent [plan07 typography/copy follow-up](07-layer-dialog-fidelity.md)
  rebuilt the existing Qt project and reran57/57tests with5normalized states.
  [Final evidence](../../reviews/qt-layers-fidelity-r05/FINDINGS.md). Whole visual
  acceptance remains FAIL for known control appearances; full-state CONTEXT_MISMATCH.
