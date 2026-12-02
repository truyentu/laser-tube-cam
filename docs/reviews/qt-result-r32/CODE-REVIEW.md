# Inline code review — R32 result viewport

Review against plan21, inline as requested; no delegated/independent reviewer.

- Ownership: core adapter consumes const TubeDocument and builds a new scene.
  It never activates a source, edits source points or writes LayerProject.
- Identity: stock section anchor and each placement resolve independently of
  active workset; repeated stocks render one pattern. Qualified contour IDs map
  to result order, preserving identity through moves and manual sort.
- Atomic failure: missing stock, source, layer, contour, usable points, section
  consistency or order rejects the complete scene. MainWindow clears old source
  geometry and presents the reason, including stale state.
- Numeric review found a NaN length could evade abs(difference)>tolerance.
  Added a regression, observed FAIL in result-scene-nan-red.log, then explicitly
  checked finite source/anchor lengths. Fresh full CTest250/250 passes.
- Picking: result bodies and wires emit result/placement IDs; source feature
  selection and Assign routes are guarded in result context. Dialog commands
  retain existing generation/revision/context/busy/stale guards.
- Refresh: cache includes generation/content revision/ResultId; selecting/checking
  without content changes does not repeatedly rebuild/reset camera. Returning
  to source context redraws the source workset, never transforms its data.
- Representation limit: bodies are profile envelopes; wires are actual normalized
  source boundary3D plus placement transform. Visible remnant is explicitly a
  continuation; accounting keeps full stock/remnant/tail. Arbitrary CAD solid
  reconstruction, rounded corners, collision/production solver remain OPEN.
- UI scope: shell, Results/Library columns, Pn strip and three-action dialog
  unchanged. Fonts/equivalent icons follow ACCEPTED_COSMETIC.

Runtime visual/picking/process-lifetime verification is tracked in REVIEW.md;
this review alone does not establish those outcomes or full V1 acceptance.

Final desktop review found the semi-transparent tubeInfoOverlay retained previous
caption pixels on the WA_PaintOnScreen/WA_NoSystemBackground OCCT surface. Failing
frames are preserved in r32-desktop/24,30,31,34. Only its background changed to
opaque black; final native/GDI frames17,24–26,29–30 in r32-desktop-final demonstrate
clean context replacement, shrink and stale messages. Final build exit0 and
CTest250/250 pass. No new test merely mirrors this stylesheet literal; live
before/after reproduction verifies the native repaint symptom.
