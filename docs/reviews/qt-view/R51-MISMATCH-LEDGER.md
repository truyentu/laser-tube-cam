# R51 View mismatch ledger

Revision: R51, 2026-11-15. Authority: `VW-R01-P1`, `MP-R01`, `MM-R02-P2`,
R50 A13 evidence. Approved packages and R50 bytes remain immutable.

Target context: Qt client `1366x768`, DPR1, exact state and recorded fixture.
Font rasterization and equivalent icons are accepted cosmetic differences.

| ID | Class | Scope | Source / manual | Manual page | Observed | Expected | Qt delta / evidence needed | Acceptance | Status |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| R51-UI-01 | UI | Select / Display / View menu order and labels | VW-R01-P1; TubeKit ribbon/menu; fresh R51 capture | 9–10 | TubeKit and Qt expose the same approved groups/order | Same approved groups, controls and order | Fresh ribbon compared with target and Qt controls | `ViewToolsUi.ApprovedMenusExposeCompleteOrderedControls` PASS | APPROVED |
| R51-UI-02 | UI | Enabled/disabled, selected, stale and locked states | VW-R01-P1; MP-R01; MM-R02-P2 | 9–10; 70–71 | R50 matrix and R51 receipts preserve state meaning/reasons | Same state meaning and reason text | Focused R51 rerun and state receipts | 52 focused View/Merge/CamViewer tests PASS | APPROVED |
| R51-UI-03 | UI | Measure and overlay captions/clipping | View manual; R49 actual | 9–10 | Captions, tooltip and overlays remain readable | Readable controls at target client size | Native-size image inspection and Fit regression | `ResultLayoutAndMeasureCaptionsRemainReadableBelowSummary` PASS | APPROVED |
| R51-STATE-01 | STATE | Cancel/no-op/error/stale behavior | MP-01…06; View contracts | 9–10; 70–71 | Cancel/error/stale paths preserve document and approved selection | No document write; preserve selection where approved | Before/after receipts and focused tests | Focused tests and desktop receipt | APPROVED |
| R51-SCENE-01 | SCENE | Tube geometry, camera, units and fixture | TubeKit live capture; manual View | 9–10 | Native and Qt claims require the same reproducible fixture | Same fixture/context before scene parity claim | Native source bytes unavailable; source capture retained with hash | Explicit `CONTEXT_MISMATCH`; no transform/tolerance change | OPEN |
| R51-SCENE-02 | SCENE | ViewPathScene transforms and stale cache | R49 ViewPathScene; TubeKit path display | 10 | Qt applies transform once and clears stale overlays | No partial stale overlay | Token/cache/axis/camera invariants | `ViewPathScene` fixture tests PASS | APPROVED |
| R51-PROD-01 | PRODUCER | Similar selection | TubeKit Similar; View matrix | View source study | One-seed congruent selection observed; OEM algorithm unavailable | One seed; explicit unsupported OEM rule | Supported contract tests; native OEM algorithm unverified | Bounded Qt PASS; OEM remains OPEN | OPEN |
| R51-PROD-02 | PRODUCER | Section profile | TubeKit Section; View matrix | 9–10 | Yellow/profile loop is display-only | Supported profile loop; no authoring write | Circle/rounded-rectangle and Clear/New tests | `ViewCompletion` geometry tests PASS | APPROVED |
| R51-PROD-03 | PRODUCER | Travel / processing presentation | TubeKit Travel; ViewPathScene | 10 | Dashed links use current committed entries only | No motion/clearance claim | Link and stale invalidation tests | `ViewPathScene` tests and visual pair PASS | APPROVED |
| R51-PROD-04 | PRODUCER | Nest / Y-Face Sort / OEM geometry | TubeKit/manual intent; no Qt producer contract | 70–71 | No approved producer/fixture exists for OEM geometry | Do not infer OEM algorithm from UI | Record required contract and fixture | Explicit OPEN until contract/fixture exists | OPEN |
| R51-EXPORT-01 | EXPORT | Grouped Result presentation/output | MM-06; R50 receipt | 71 | Grouped Result shows deterministic warning/no-write | Inline warning/no-write unless writer approved | Current warning and File Export dialog tests | `MergeUi` + `JobExportUi` PASS | APPROVED |
| R51-NATIVE-01 | NATIVE | Native Computer Use transport | Inspire recovery record | n/a | Native initialization returned OS error 3; GDI worked in exact scope | No security/provider changes | Recovery ladder and fallback receipt | Mark UNVERIFIED if unavailable | UNVERIFIED |
| R51-NATIVE-02 | NATIVE | OEM/full-workspace/Machine/hardware parity | TubeKit app/manual; project gates | n/a | No hardware/OEM acceptance was performed | Separate acceptance gate | No claim from UI/test pass | Capability status remains OPEN | OPEN |

## Closure rule

R51 can freeze the supported View scope only after every included UI/state/scene
item has current evidence, supported producer tests pass, and each remaining
producer/native/OEM item has an explicit `OPEN`, `DEFERRED`, or `EXCLUDED` reason.
No schematic fixture may be used as proof of native scene parity.
