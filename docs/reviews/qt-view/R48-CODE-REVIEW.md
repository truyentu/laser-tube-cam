# Plan30 — inline engineering review

Reviewed inline under the user's no-delegation rule. R47 historical evidence
is preserved. Final binary/test/visual/process records belong to R48-EVIDENCE;
this review alone does not establish visual or full-function acceptance.

- ViewInventory retains actual enabled geometry and qualified source refs.
  Result keys retain placement IDs; selected keys cannot be confused with a
  different occurrence of the same source. All data is detached/session-only.
- Similar requires exactly one current seed. Same kind/layer/closure/size and
  the declared sampled shape signature replace selection atomically. No source
  geometry, assignment or revision changes. OEM algorithm/threshold and arbitrary
  resampling parity remain unverified; this is the documented target rule.
- Section samples the actual supported profile through the existing surface
  mapper in normalized +X coordinates. It is unpickable, has a bounded display
  standoff and never clips/corrects source geometry.
- ViewPathScene accepts current validated raw+crafted immutable source caches,
  validates complete ordered contour coverage, retains source+placement identity
  and transforms world positions/normals once. Missing/stale/ambiguous data or
  a total sample budget over1million rejects the entire scene. Repeats do not
  duplicate the displayed single stock. Display toggles never generate paths.
- Placed rendering preflights the full scene before replacing boundary wires.
  Cut/engrave, lead, compensation reference and MicrojointGap remain separate;
  raw references/gaps/leads do not become selectable cutting wires. Picking and
  Result ordinals/selection remain placement-qualified. Travel connects actual
  ordered exit/entry points for display; no rapid/clearance/machine path is
  invented or exported.
- Actual profile/world-plane tests cover the four face filters on accepted DXF
  holes and a90-degree Result rotation. Quarter-turn rectangles swap world
  dimensions; non-axis-aligned planes do not become named world faces.
- Basic display preferences, overlays, appearance, selection, camera and Measure
  leave serialized authoring unchanged. Stale/New clear geometry, marker caches
  and transient measurement state. Existing advanced token/selection race guards
  and mm/signed-delta/finite checks remain in force.
- Fixed-build R48 selection is the only desktop-helper scope extension. Exact
  executable/PID/HWND, foreground/hit, image hash, freshness, held-input and
  one-attempt guards remain unchanged. No installed skill/security change.

## Findings and reproductions

1. Raw Path starting was missing; initial runtime RED retained. Raw boundaries
   now have true entry markers before Craft. Extra audit found the2-point open
   mark skipped by the old `size<3` guard: accepted DXF reported1marker for2
   contours. RED→GREEN changes the minimum to2; closure still requires3points.
2. Travel/placed CAM were absent. New runtime REDs and current-cache producer
   tests now cover ordered source exits/entries and rotated Result paths.
3. Stale Result cleared geometry but left placedPathCount/cache key at4. Reset
   belongs in clearAll; regression now checks0 after stale invalidation.
4. Rotated rectangular Result face selection returned0. World-plane dimension
   mapping now handles quarter turns; positive actual geometry test passes.
5. Result rectangular body dimensions were opposite to the mapper. Actual OCCT
   shape bounds after90degrees were40×60 instead of60×40. BRepBndLib diagnostics
   captured RED; body envelope now uses Y=height / Z=width consistently.
6. Parallel CTest produced a hidden QMenu in an existing workflow test while a
   second UI process took focus. Unchanged assertion passed twice in isolation.
   Final regression runs serially; no test/tolerance/approved bytes were relaxed.
7. Opened R48 result-paths PNG showed the layout-info caption partially hidden
   by the three-line stock summary. Runtime RED measured y60 against summary
   bottom71 and overlapping Measure prompt. Captions now stack below actual
   summary height, update on resize/context/toggles and retain original x offsets.
   Visual recheck also caught QLabel wrapping a short Measure prompt while room
   remained; wrapping is now conditional on available width. Final b03 QA opened
   the changed Result caption/Measure-result and verified short prompt exact bytes
   against the already-opened a03 image. Live source/Result captions also opened;
   no blocking supported UI finding remains. Font/icon changes were not requested.

## Required unresolved function

Pseudo is not implemented. Live TubeKit Auto merge help explicitly defines it
as internal cutoffs after merging parts. The Qt authoring model has no merged
membership/classification producer; Cutoff/Hole/Mark and ordinary neighboring
placements do not supply that evidence. Select Pseudo and Advanced Pseudo remain
disabled with a reason. No color/layer heuristic or empty placeholder closes it.
Full group completion stays OPEN until a real positive Merge→Pseudo workflow is
implemented and accepted. Part correction is not the next implementation track.
