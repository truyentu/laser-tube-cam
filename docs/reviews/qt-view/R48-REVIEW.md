# Qt R48 — Select / Display / View / Measure

2026-11-15. **Supported functions verified; full View remains incomplete because
Pseudo has no real Merge producer.** Part correction remains prepared/unreviewed
and is not the next implementation track.

[Actual Qt ↔ approved](R48-REVIEW.html) · [Every command/manual/test](FUNCTION-MATRIX-R02.md) ·
[Evidence](R48-EVIDENCE.json) · [Desktop](R48-DESKTOP.md) · [Inline code review](R48-CODE-REVIEW.md).

Final executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r48.exe`,
Debug / Machine OFF. SHA256
`6A9D670375E6C35680EC4EB315A864F51B653FB696814FBE5D38238ED5D26E4E`.
User's retained R46 window is an older executable, not this verified build.

## What changed

- Similar now consumes exactly one selected seed and compares actual contour
  geometry, type/layer/closure/size. Translation, reversed/cyclic traversal and
  result occurrence identities are handled by the declared target rule.
- Section draws the actual supported tube profile as a detached read-only overlay.
  Raw Path starting now includes two-point open Mark contours before Craft Apply.
- Travel draws directed dashed connectors between current ordered committed
  exits/entries. These are display connectors, not exported rapid trajectories.
- Placed Result CAM consumes validated current source caches and retains qualified
  source/placement identities. World positions and normals transform once; stale,
  missing or ambiguous coverage is rejected atomically.
- Rectangle face filters and body dimensions now agree after a 90-degree placement
  rotation. Result layout caption and Measure prompt stack below the actual
  summary height without overlap or unnecessary short-line wrapping.

The command matrix inventories **13 Select, 14 Display, 7 View and Measure**, plus
the eight layers, Advanced fields/actions, themes and camera gestures. Positive,
empty, invalid, Cancel, late-context/stale and view-only data contracts are tested
where supported. Menu presence alone does not count as a completed function.

## Verification and visual limits

Final all-target build exit0; serial **CTest694/694 PASS**; data-only desktop
helpers **59/59 PASS**; selected baseline integrity **14 packages PASS**. Relevant
source hashes are pinned in [R48-SOURCE-HASHES](R48-SOURCE-HASHES.json).

Final normalized captures use the exact executable, client1366×768/DPR1:
14 approved pairs and12 supplementary actual states. All26 were visually inspected:
21 actual images equal already-opened a03 bytes exactly; the five changed b03
images (Measure-result, Result-paths, mixed, raw-mixed, rotated Rectangle Result)
were opened directly. Per-state provenance, hashes, findings and scoped statuses
are in [PAIRS](comparisons-r48b03/PAIRS.json).

Scoped controls/layout/states are PASS_SCOPED_UI. Font and equivalent icon
differences are ACCEPTED_COSMETIC per user2026-11-12. Actual OCCT geometry,
projection/fit/occlusion, real controller summaries/logs and SVG fixture decoration
are assessed separately; no full-workspace pixel or OEM algorithm parity is claimed.
Supplementary states have no exact approved geometry fixture.

Final GDI desktop QA opened19PNGs across two owned clean fixtures. It verified
one-seed Similar→2, actual Section, model-point Measure177.855838mm with signed
components, restart/right-click Cancel, real placed4paths/Travel3→0 and individual
Result contour picking. Serialized authoring hashes/revisions stayed unchanged;
both owned apps closed normally and process/window exit was verified. Native
Computer Use remains UNVERIFIED after the recorded initialization recovery failure.

## Remaining work inside View

**Select pseudo-cutting line and Advanced → Pseudo remain disabled/OPEN.** Actual
TubeKit help defines pseudo as internal cutting lines after Merge. The current Qt
model has no persisted Merge membership/internal-cutoff producer; ordinary adjacent
placements, layer or color cannot supply it.

[MP-01…06 technical proposal](PSEUDO-MERGE-CONTRACT.md) presents a real bounded
Manual Merge producer, Result-owned membership, strict Save/Open/Undo and read-only
Pseudo consumers, with grouped Export explicitly rejected until supported. It is
PROPOSED / NOT APPROVED / NOT IMPLEMENTED. A new Manual Merge authoring UI still
needs its own exact source-to-target review; VW-R01-P1 and its six approved read-only
View contracts are preserved. Full Auto Merge is separate.

English-only remains an approved exclusion. Exact OEM Advanced metric/empty-group
semantics, Similar algorithm, arbitrary CAD, native/full-product and Machine/hardware
acceptance remain separate. User implementation acceptance has not been recorded.
