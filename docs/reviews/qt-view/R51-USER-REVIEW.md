# R51 — user launch and View comparison

2026-11-15. User requested launching LaserTubeCAM and explaining what matches
and differs from TubeKit View. This is a desktop observation and explanation;
no product code, new build, CTest run or implementation acceptance in this turn.
R51's prior verification remains in [R51 verification](R51-VERIFICATION.md).

## Observed desktop state

- Pre-launch inventory: only user TubeKit PID19852 at
  `C:/RayToolSoftWare/TubeKit/TubeKit.exe`.
- Launched the fixed R51 executable with `QT_SCALE_FACTOR=1` and
  `LTC_UI_REVIEW_STATE=vw-workspace`; PID22856. SHA256
  `C07C9F45B4C61289CFA91C4C0ABDD097DC7F047DA86586A4C61049113B169947`.
- **Retained at the user's explicit request**, visible and foreground at final
  capture. Main title `laser_asking *`; sample Circle D100/t2/L100, two source
  contours, no Result, no committed Craft scene, modified/unsaved. This is an
  in-memory review sample, not a saved project or native fixture match. A console
  window belonging to the same executable/PID was also returned by inventory.
- Final Qt image opened:
  [user-r51-view-final.png](../../../debug_output/user-r51-view-final.png),
  SHA256 `4484B43DFAC350A7DBA75B6619C3A23B8663A97820766AB22A9ED9BCBDFFDC90`.
  Outer capture 1382x744; this desktop observation does not repeat the normalized
  1366x768/DPR1 all-state matrix.
- User TubeKit PID19852 retained. Opened its View menu, observed all seven presets
  in matching order, then Escape closed the menu. Restored image opened:
  [user-tubekit-view-restored.png](../../../debug_output/user-tubekit-view-restored.png).
  Existing Result/geometry remained displayed; no source/Craft/Nest/Save/Export
  command was invoked. This does not prove native disk-byte invariance.
- Native `node_repl` and CUA initialization each returned kernel-assets OS error3.
  Existing exact-executable Pillow/GDI helpers supplied the captures/input.
  Native transport remains UNVERIFIED; no security/configuration change.

## Comparison and scope

| Area | Supported Qt behavior following the approved TubeKit target | Differences / limits |
| --- | --- | --- |
| Select | All/Reverse/Deselect; face/type/layer filters; Similar; staged Advanced; Pseudo on real Manual Merge membership | Eight target layers versus ten observed native layer entries; Similar bounded congruence rule, OEM algorithm unknown. Advanced empty group=any differs from native empty Type=no match; target size metric is actual 3D contour length |
| Display | Rendering, serials, starts, normals, processing/travel paths, Section, axes, unclosed contours, lead highlight, Result information, Fit and Light/Dark | Path/normal/travel overlays require current committed CAM data; general OEM travel/clearance and arbitrary CAD equivalence unverified. English-only target |
| View | Front/Rear/Left/Right/Top/Bottom/Full, Fit and navigation gestures | Target tube axis normalized +X; native source gesture uses Y. OCCT shading, camera framing and sample scene differ; no same-fixture full-scene parity |
| Measure | Real OCCT two-point picking, mm distance and signed deltas, stage prompts and cancellation | Shared observed workflow reproduced; no general OEM precision/algorithm equivalence claim from the bounded source examples |
| Pseudo dependency | Bounded Manual Merge, qualified internal refs, Select/Advanced consumers, Undo/Redo and persistence supported | Auto Merge and optional layer override excluded; grouped Result export intentionally rejects with warning/no write |

Font differences and equivalent icons remain ACCEPTED_COSMETIC. Current fresh
comparison covers workspace and the View menu; other behavior conclusions reuse
the R51 test/matrix evidence and approved contracts, not a new all-command native
run. Supporting sources: [ledger](R51-MISMATCH-LEDGER.md),
[source study](../../ui-reference/tubekit/VIEW-R51-source/SOURCE-STUDY.md),
[approved target](../../approved/TK-VIEW-012/VW-R01-P1/SPEC.md).

No next function cluster started. Re-inventory before any future input; preserve
the open modified sample and do not close/discard the retained app implicitly.
