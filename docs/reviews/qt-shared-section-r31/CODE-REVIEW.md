# R31 scoped self-review

2026-11-13. Inline review under the project's no-delegation instruction.
This is self-review, not an independent reviewer approval.

Contract: `docs/plans/qt-cam/20-shared-section-stock.md`.

- Compatibility excludes source identity/length; includes validated profile
  dimensions, with unsupported/legacy sources isolated. No display-label grouping.
- Controller creates the key at source append; snapshot validates it against the
  authoritative Library profile. Per-source demand and placement/contour identities
  remain intact. No persistence schema or production solver is added.
- Auto validates selected policy, builds on a candidate, retains locked rows,
  counts their repeats once per section pool and their placements per source.
  Stock length conflicts/shortage/stale locks fail before project replacement.
- ManualEdit is separate from Nest/Sort. Fresh locked insertion/move/remove preserve
  lock; stale/busy/fit/demand restrictions remain. Sort lock restriction is retained.
- Follow-up found the mini-toolbar still using the old Nest guard. Corrected both
  toolbar and Current context to one checked compatible source, remaining demand,
  repeat-aware capacity, fresh/stopped state. Checkbox changes refresh availability
  without mutating the model. Placement-strip/menu permit fresh locked edits.
- Follow-up found missing result anchor could bypass compatibility validation for
  modern snapshot records. Validate their members against the first placement
  source as well. Added regression for read/edit rejection without mutation.
- Dialog groups by key and expands row policy to member IDs; Checked scope tests
  include the non-representative second source. Manual combo selects that source's
  group. Groups/columns/geometry and existing action staging remain unchanged.
- Final visual inspection found initial stock editors selecting their contents on
  show. A failing shown-dialog regression preceded the idle-selection correction;
  the final five normalized captures use the rebuilt hash recorded in REVIEW.
- Resume review checked the greedy mixed producer, repeat-aware retained demand,
  snapshot structural checks, manual lock exception and menu/Place enablement.
  Live locked move/remove/reinsert and Auto retention now have desktop evidence.

Verification results and remaining visual/desktop limits are in REVIEW.md and
EVIDENCE.json. Source survey bounds remain in the
contract: material/universal compatibility, multiple stock lengths and native
locked move/remove/rotation are not established by this implementation.
