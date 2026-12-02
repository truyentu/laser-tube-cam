# Plan28 T03 — typed sampler and source scene

Updated: 2026-11-14 (Asia/Bangkok).

## TDD evidence

- RED: the new tests were added to `core_tests`; the first build failed because
  `cam_path_sampling.h/.cpp` and `cam_path_scene.h/.cpp` did not exist.
- GREEN: implemented the checked sampler and detached scene adapter, then routed
  `evaluateCamJob` through the shared sampler.
- Focused `CamPath*`: 23/23 PASS (3 sampler, 3 scene, 17 existing path tests).
- Full `core_tests`: **324/324 PASS**.
- `g4_geometry_tests`: **108/108 PASS**, including CamGeneration, raw producer,
  Craft and actual producer/consumer suites.

## Implementation

- `src/core/cam_path_sampling.h/.cpp`: checked count/evaluation with endpoint
  inclusion, finite/unit surface values, analytic line/arc preservation and
  bounded sample budgets.
- `src/core/cam_path_scene.h/.cpp`: validates qualified current-part identity,
  raw/crafted stamps, complete enabled-contour coverage and eight-layer snapshot;
  preflights the combined raw+crafted budget before allocating scene output.
- `src/core/cam_job_consumer.cpp`: uses the shared sampler without changing the
  existing transform/order/repeat semantics.
- `tests/test_cam_path_sampling.cpp` and `tests/test_cam_path_scene.cpp`: RED→GREEN
  numeric, invalid-geometry, stale-stamp and detached-layer tests.

## Limits

This milestone is headless typed presentation only. No Qt viewport binding,
OCCT scene, desktop capture, visual fidelity or machine/hardware acceptance is
claimed. T04 must bind only the frozen CV-R01-P1 contracts and keep view-only
presentation separate from authoring/Results mutations.
