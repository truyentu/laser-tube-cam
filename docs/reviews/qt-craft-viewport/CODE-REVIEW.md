# Plan28 — inline implementation review

## R46 / R02 follow-up — 2026-11-15

Inline review, no delegation. R02 is now selected by APPROVALS; historical R01
fixture findings below are retained as history. Final evidence belongs to the
latest T05/EVIDENCE, not the older hashes referenced below.

- Typed normals use the outward-surface convention. A camera direction points
  into the scene, so visibility requires a negative dot; the legacy convention
  remains isolated. The original front/back regression failed before that fix.
- A second failure was visible in the R46 start pair: closed cutoff serials
  disappeared because only the first cut node was used for culling. A new real
  Circle/Start180 regression failed for top/front/rear before the fix. Typed
  labels now choose a camera-facing real cut/engrave sample across all segments
  of their qualified contour. Lead/raw/gap samples cannot supply that anchor.
  All candidates retain validated finite unit normals and the existing combined
  1e6-node scene budget. Labels stay mouse-transparent, selected styling is
  retained, and camera/Serial changes do not modify the project or Path Start.
- Focused Craft/viewer13/13 PASS after this change. This covers the closed ring
  in four camera directions, the partial hole/mark front/back case, toggle and
  selection, malformed publication rollback and existing source/Result picking.
- Real invalid-count QA opens BasicCraftDialog over a prior compiled F02-B scene.
  It exercises actual Apply/Cancel and records project hash/revisions/cache
  retention; it does not fabricate a viewport notice or change solver semantics.

Final all-target build exit0, CTest663/663,18 inspected R02 pairs and final GDI
changed/no-op/Cancel/error workflows are recorded in EVIDENCE/T05/DESKTOP.
No unresolved required finding remains in current-part V1. M4 GREEN is scoped;
user implementation/full-product/native/hardware acceptance remain separate.

2026-11-14. Inline review; no subagents were requested. Verification is tracked
separately in T04/T05 results. This file is not a user implementation approval.

## Findings handled during T04

1. **Wrong assigned layer/intent accepted by detached adapter.** RED in
   `craft-viewport-t04-core-a02.log`. Check both raw and crafted paths against the
   current qualified contour binding and the captured catalogue. Targeted scene
   tests passed after this fix; final regression follows the later hardening.
2. **Inventory/provenance/role validation gaps.** New independent negative test
   `RejectsSharedWrongInventoryDigestAndUnknownCraftedRole` failed all four cases
   before the fix (`craft-viewport-t04-scene-red-a04.log`). Reject shared wrong
   inventory stamps, mismatched digests, duplicate part IDs and unknown/mismatched
   roles before scene allocation. Preserve the existing raw demand/Craft reuse.
3. **Incremental UI object mismatch at destruction.** Native assertion stack
   reached `MainWindow::~MainWindow`/`vector<string>` destruction. Caller and
   constructor each reported808 bytes; rebuilding every translation unit that
   includes the changed header removed the crash without an ownership workaround.
   The remaining test failure concerned picking, not destruction. Logs retain
   the failed and subsequent runs. Do not edit a shared header while its targets
   are compiling; final tests must follow a completed build.
4. **Unsupported composite review fixture.** See [fixture reality](FIXTURE-REALITY.md).
   Keep the approved package immutable and F02 full-state parity open. Do not
   forge a controller cache or append contours without a reconstructible source.

## Boundaries reviewed

- `camPathPresentation` checks current source context and `matchesCamInputs`
  before resolving a cached scene. Its memo uses validated immutable cache
  identity. It does not generate, Apply, Nest, Sort, Save or Export.
- Cache publication occurs only after existing candidate/token validation or
  atomic Craft intent/cache commit. The presentation signal cannot publish a
  half-committed draft; failed/cancelled candidates keep existing state.
- Shared chart sampling preserves analytic DTOs, face transitions and endpoint
  inclusion. Raw+crafted budgets are checked together before materialization.
- OCCT constructs role objects before publishing, rolls back on failed publish,
  and keeps raw/Lead/gap decorations unselectable. Qualified actual cutting/
  engraving contours own picking. Path markers and labels ignore mouse input.
- Source/Result dispatch clears old objects. Display/selection/swatch refresh
  preserves the camera and authoring state; recipe/timed playback remains
  independently gated. No Machine/hardware code was enabled.
- Diagnostics are explicit `cv-*` opt-in and use actual imports/controller/raw
  and Craft producers. Normal startup has no fixture. Output stays in fresh
  `debug_output` directories. App-owned captures and GDI input are distinct.

Final build/tests, picking result, capture inspection and process cleanup are
not implied by this review text. See the latest checkpoint and evidence.

## Resume findings (2026-11-14)

5. Picking trace showed no contour/tube hit because the old viewer object omitted
   the `pixel` diagnostic key; the test implicitly clicked0,0. Assert the key's
   two-coordinate shape before input and retain hit-category assertions. A source
   recompile restored projected coordinates and actual OCCT picking4/4 PASS.
   Source/constructor/destructor objects must come from one completed build.
6. Actual capture showed the source model behind playback/status overlays. RED
   test measured entryY426 against safe maximum357 in a1036x462 viewer. Source
   Fit All now reserves top36/bottom105 pixels, scales the camera projection and
   pans into that usable region. Result-bound fitting retains its own branch.
   Installed OCCT headers document Camera::SetScale and V3d_View::Pan semantics.
7. Current typed geometry still carried legacy unavailable labels. RED tested
   both context and playback-scope copy; now the existing regions distinguish
   geometry from recipe/timing. The old legacy availability gate alone still
   controls simulation. No new button or generation action was added.
8. Transformed diagnostic supplied MARK mapping although its accepted DXF only
   has CUT. The real final-binary capture rejected it before publication (a12).
   Restrict that fixture's explicit mapping to CUT; do not relax import guards.

Affected viewer5/5 PASS in a11 after findings6/7. Final all-target build a13 is
exit0; final capture/regression/desktop results follow in T05 evidence. No F02
composite adapter or new CAD/source behavior was added. Fonts were not tuned.

## Final R45 correction (a20/a21)

9. Desktop a18 exposed a missing **Rendering mode** entry in Display. The
   existing View action already called `setShowTube`; the ribbon inventory and
   synchronization list omitted it. RED `craft-viewport-display-red-a20.log`
   asserted the missing action. Add it first in the dropdown and share the
   existing view preference in both directions. Final viewer7/7 and
   controller8/8 PASS in a21. The menu header is a QWidgetAction, so the test
   counts four checkable choices rather than counting the decorative header.
10. Source-only boundaries previously advertised Craft path starts without a
    committed cache. The regression now requires no `pathStart-*` markers on
    that branch; boundary serials remain. Typed markers retain actual first
    motion-node semantics. Final visual/desktop evidence is in T05; a17/a18
    screenshots belong to the earlier executable hash and are historical.

No new source/composite producer, picked operation, recipe readiness, physical
Result path, Machine or hardware output was introduced. Exact F02 parity is
still a required OPEN gate, separately from controller/rendering correctness.

11. Full a20 image comparison exposed the inherited centered Display surface:
    correct choices alone did not satisfy the approved popup layout. RED a22
    measured the wrong anchor,250px width,189px height, QWidgetAction header and
    visible workspace shade. A Display-only `RibbonDisplayMenu` now uses the
    under-button230px/compact surface without changing other menu scopes. New
    layout regression and all viewer8/8 PASS in a23. Final a23 recapture and
    desktop are required; a20/a21 visual evidence is historical.

Final source resolution lives in `CamGenerationFlow.cpp`; `CamViewportFlow.cpp`
was a proposed plan split, not an actual file. No extra interface is implied by
that historical proposed name. Inline review only; user prohibited delegation.
