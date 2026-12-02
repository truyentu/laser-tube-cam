# T07 — Basic Craft contract and change sheet

2026-11-13. ACTIVE, implementation/QA pending. Authority: registry selected
`TK-CRAFT-003-B03-R01-P1`, TK-C01…C10, all 18 reviewed states; B07 shell remains
selected. SPEC/FUNCTIONS, craft.js and original start-batch/lead-arc/comp/micro-count
PNGs inspected. Manual physical34–38/40–42 text and full-page images were inspected
in the preceding continuation; source dossier retained. Approval is target intent
and UI, not geometric production. Fonts/equivalent icons ACCEPTED_COSMETIC.

## Ownership and transaction

`LibraryPart::craft` owns optional settings per local contour and its source epoch.
Identity is PartId + LayerPart epoch + local ID. Do not reuse the global legacy
`FeatureOverride` map (cleared by loadSource). Library deep copies already flow
through DocumentSnapshot; validate Craft records before restoring a candidate.
No Craft setting is interpreted as an actual toolpath or fixed schematic marker.

DocumentController captures LayerToken at begin; reject Apply after changes in
generation/content/part/epoch/selection/result context or while busy. All scope is
only current part, never Library. Targets resolve from live source features and
bindings, not IDs or lengths supplied by the form. Selected-empty/no-match/invalid
keeps the dialog open and mutates nothing. Cancel, close and Escape discard staging.
Successful Apply closes. Identical normalized settings are a no-op. A changed
transaction increments project content and affected part Craft revision once and
adds CraftChanged to every dependent result (locked included); unrelated sources
and results remain untouched. Demand, source geometry, selection and counts stay.

## Fields and widgets

| Operation / IDs | Controls and limits | Defaults / conditional behavior |
| --- | --- | --- |
| Starting point batch C03/C10 | Scope selected/all; cutoff/hole; tolerance mm >0; method angle/priority; angle deg 0…360; ordered near/far/long-side/max-Z enabled priorities; corner/vertex avoidance | selected, both types,0.1mm,angle0,near enabled. Angle only active for angle method; require priority when holes or priority method applies |
| Lead C04/C05/C10 | Independent in/out None/Straight/Straight+Arc; length mm ≥0, angle deg0…360, arc radius mm >0; optional cutoff angle and hole near/far/long-side/vertex; scope/type filters | all,both types,Straight90deg/3mm; radius3mm conditional. Inactive numbers are ignored/normalized, not validated as active data |
| Compensation C06/C10 | Distance mm ≥0; scope/type filters; Automatic/Inward/Outward | all,both types,0mm,Automatic. Resolve Auto inward for Hole and outward for Cutoff in stored contour intent |
| Microjoint C08/C09/C10 | Scope/type filters incl pseudo-cutoff; any/below/above/between path range mm; count integer >0 or interval mm >0; width mm >0; move start flag | selected,both types,pseudo off,count5,width1,interval10,move-start on; range any,min0,max999; below/above strict,between inclusive per selected draft |

Micro range uses `CutFeature::boundary3D.totalLength()` only when a non-degenerate
finite sampled path exists. This is measured source polyline length, not bbox size
or exact analytic arc length; reject enabled range if a candidate path lacks this
capability. No pseudo-cutoff producer exists: retain the control with truthful
capability note; do not relabel Mark/engraving as pseudo-cutoff. Stored Micro intent
includes move-start but does not fabricate a picked start point or calculated count.

C01 uses existing per-source contour selection. C02/C07 direct placement require
real picked contour/point; current renderer cannot supply the required verified
point contract. Keep corresponding menu destination with explicit capability reason
and no mutation. Advanced/check-lead/extended offset/production geometry stay OPEN.

## Exact implementation surfaces and regression plan

- New core `craft_intent.h/.cpp`: bounded settings, source-owned records, pure
  preview/apply with copy-before-commit; reuse LayerProject token/revision registry.
- `tube_document.h`: one CraftState in LibraryPart; no second source registry.
- `DocumentController.*`: begin/preview/commit adapter, snapshot validation.
- `BasicCraftDialogs.*`: approved batch forms/menu entry wiring; keep shell unchanged.
- `RibbonToolbar.cpp`, `MainWindow.cpp`: expose only supported Craft in source context;
  busy/result/no-source gate. Existing native selection remains the owner.
- `test_craft_intent.cpp`, `test_layer_ui.cpp`: RED→GREEN on isolation, all/selected,
  invalid/no-match/no-op, token fencing, inactive numbers, path filter provenance,
  revision dedup/locked stale, snapshot/switch retention and UI Cancel/staged fields.
- Existing normalized capture and exact-executable GDI helpers: add R39 only with
  isolation tests. Pin final hash, inspect regional actual/exact baseline, live QA,
  close exact agent-created process. Build/test PASS is not visual/engine acceptance.

Next: regression RED, core/controller, forms, candidate R39 and fresh verification.
