# Plan27 T03 — typed chart path, surface evaluator và validation

Updated: **2026-11-14 13:26 +07:00**. Status: **T03 GREEN; G4 PARTIAL/OPEN**.
User requested T03 implementation with TDD, under the approved
[G4 technical decision](../../decisions/2026-11-14-qt-g4-job.md) and
[Plan27](../../plans/qt-cam/27-g4-job-production.md).
Exact contract SHA256 remains
`331A30D05AC25BF85B6438A188F43111432B4D598395E177FADA8BA2C1A6A911`.

## Implemented

- Value-only `ChartPoint`, `SurfaceNode`, `ChartLine`, `ChartArc`, `ChartCurve`,
  `CamFace` and typed `CamPathError`; chart x/s and radius in mm, sweep in deg.
  Legacy CLPoint and preview payloads are unchanged.
- Pure stock-surface evaluator for Circle and sharp Square/Rectangle: Round
  outward radial normals with seam; Rectangle width along Z, height along Y,
  explicit incident face at sharp corners, distinct one-sided normals at the
  same position. Negative/multiple chart winding is retained in `aDeg`.
  Axial lead extension is evaluated without clamping x to part length.
- Primitive validation checks finite geometry, section/wall/perimeter, outward
  unit endpoint normals, nondegenerate lines, positive arc radius, signed sweep,
  start/end circle radii and rotated unwrapped endpoint. Major arcs, seam crossings
  and canonical +360 remain analytic; -360 rejects and two -180 arcs are valid.
- Rectangle primitives require explicit matching faces and must remain inside
  one unwrapped face interval. Arc interior extrema are checked, so valid endpoints
  alone cannot allow a bulge through another face. Errors include field paths.
- Unsupported profiles, rounded features, rectangular seam and angled ends reject
  rather than being coerced. New central tolerances are `unitNormal=1e-6` and
  `angleDeg=1e-9`; existing tolerance values were not changed.

Files: `src/core/cam_path.h`, `cam_surface.*`, `cam_path_validation.*`,
`src/core/tolerances.h`, core/test CMake and `tests/g4_path_fixtures.h`,
`test_cam_surface.cpp`, `test_cam_path.cpp`. Exact hashes are in
[T03-EVIDENCE.json](T03-EVIDENCE.json).

## TDD and verification actually run

| Stage | Observed result | Receipt under debug_output |
| --- | --- | --- |
| Test-first bootstrap build | exit1, new API headers absent | g4-t03-bootstrap-red-a01.log |
| API declarations/stub build | exit0 | g4-t03-stub-build-a01.log |
| Stub behavior RED | 30 tests,28 failed,2 passed; exit1 | g4-t03-behavior-red-a01.json/log |
| First real implementation build/tests | exit0;30/30 PASS | g4-t03-green-build-a01.log; g4-t03-green-a01.json/log |
| Additional edge tests before fixes | 2/2 failed; exit1 | g4-t03-edge-red-build-a01.log; g4-t03-edge-red-a01.json/log |
| Rounded-feature fix | build exit0;1/1 PASS | g4-t03-corner-green-build-a01.log; g4-t03-corner-green-a01.json/log |
| Final implementation build | exit0; no compiler warning/error | g4-t03-final-build-a01.log |
| CTest `^Cam(Surface|Path)\.` | exit0;32/32 PASS | g4-t03-final-focused-a01.log/xml |
| Full `core_tests` | exit0;271/271 PASS,34 suites | g4-t03-final-core-a01.json/log |

Focused32 tests are a subset of271, not303 independent tests. The two stub RED
passes were existing unsupported-profile rejection behavior, not evidence that
every negative test first failed. Full core includes affected math/profile,
project/codec/file and6 JobExport tests, including the production guard.
No full G3/all-target/Qt regression or desktop QA was rerun for this core-only task.

## Inline code review

Reviewed actual sources against contract sections2–3: frame/signs, units, normal
checks, signed arc orientation, seam/full turns, corner-side identity, analytic
interior range, input mutation and dependency boundaries. No agent delegated.

Two review findings were reproduced with failing tests and fixed separately:

1. `cornerRadiusMm` used coincidence tolerance as a feature-support gate and
   silently accepted a declared radius of0.0005mm as sharp. Every positive
   declared rounded feature now rejects; geometric coincidence tolerance is
   unchanged.
2. Arc radius tolerance admitted an endpoint located exactly at the circle center
   for a very small positive radius, leaving the radial direction undefined.
   Both endpoint radial distances must now be positive. A correctly defined
   0.0005mm circle still validates; no new minimum arc radius was imposed.

New headers/implementations/tests respect file/function size limits. New code has
no Qt/OCCT/Machine/JSON dependency, exception throwing, persistent cache, live UI
access or coordinate normalization that mutates input. core_tests references
core/io/GTest plus CMake ZERO_CHECK; no Qt/OCCT/Machine linkage. This is an inline
review, not an independent reviewer or engine/producer acceptance.

## Preserved state and remaining work

R43 remains the current UI binary, SHA256
`C1E1F865BD8F7CBED82D6654AC689AA9B251D8A5A7C653A1D9EFE7CA0ACAD320`.
Only core_tests was built; no R44, app launch, GUI input or screenshot. Matching
project Qt/core_tests/cmake/MSBuild processes were absent in preflight and final
inventory. No QA app process was created or retained; user TubeKit was not used.
Existing build tree reused with Machine OFF, OCCT ON; no second tree or cleanup.
Preflight free C:1,726,758,912 bytes; final measurement is recorded in evidence.

**T04 is next:** preserve analytic source curves and qualified provenance through
DXF/STEP import, transforms and portable Open. T05–T12 remain pending. T02 Craft
semantics and exact UI-delta prerequisites remain before T06/T11. Production
`RequiredCapabilityMissing` stays in place. No raw/Craft producer, result consumer,
full job codec/export, native parity, visual acceptance or hardware acceptance
follows from these core tests. G3 stays CLOSED only in its previously verified
supported-runtime scope; full R5/G4 remain OPEN.

No approved/prepared artifacts, selected baselines, installed skills, security,
credentials or dependencies changed. No deletion, worktree, commit or agents.
