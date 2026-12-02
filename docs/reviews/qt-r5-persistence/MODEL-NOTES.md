# R5 authoring model — implementation notes

Scope: implementation of the approved G0 contract, not a new UI approval or G4
decision. Core records contain values only and do not include Qt, OCCT or JSON.

- `CamProfile` retains section kind/dimensions, length, wall, seam and the two
  end-plane angles at each end. Unsupported engine section kinds remain distinct.
- `CamSourceRecipe` distinguishes parametric / STEP / DXF, binds imported sources
  to an embedded asset ID, and retains import options, parametric holes and DXF
  wrap/tiling values. An original filesystem path is never an input authority.
- Contour identity remains `(partId, topologyEpoch, localId)`. Each contour has a
  stable layer ID and enabled state. Craft reuses the existing `CraftState` and
  its validator, including retained operation defaults.
- The eight catalogue rows are copied from the existing `defaultLayers()`;
  the persistence model does not introduce a second palette or ID vocabulary.
- Results own stock/repeats, placements, a section anchor, input stamps and a
  complete qualified order. An order entry is `(placementId, ContourRef)`;
  the placement's own contour inventory determines the required permutation.
  `CamResult.partIds` is the unique source set, unlike the legacy per-placement
  `LayerResult.partIds` list. An adapter must convert explicitly.
- Input stamps keep their captured contour inventory and epoch. A stale result
  may keep old-epoch order; it must never be rebound to a same-numbered contour
  in the current topology. A fresh result requires matching current stamps.
- A project owns the monotonic ID allocation cursor. Allocation skips existing
  identities and checks exhaustion before changing that cursor.
- Missing auxiliary metadata uses neutral defaults. The approved G0 minimal
  empty envelope with `layers: []` initializes the existing eight-row catalogue;
  canonical Save writes all rows. Nonempty projects require an explicit catalogue.
- Runtime `DocumentClock` is separate from persisted content. Content replacement
  validates a temporary candidate, checks the expected token, recognizes exact
  no-ops, and increments the revision only after a successful commit. New/Open
  check the next generation before replacing content.

These records alone do not restore runtime geometry, connect the Qt File actions,
write an atomic file or establish restart persistence. Those remain T04/T05 and
final-binary QA gates. Linear-only job fixtures remain behind G4.
