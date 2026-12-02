# R5 T03 — Authoring foundation results

**Status:** `PARTIAL_FOUNDATION` — completion claim superseded by review  
**Date:** 2026-11-13 (Asia/Bangkok)

## Implemented

- `src/core/cam_ids.h`: stable project/part/layer/result/asset ID aliases and
  control-character validation.
- `src/core/cam_project.h`: value-only `CamProject`, `CamPart`, `CamContour`,
  `CamLayer`, `CamResult`, profile-kind vocabulary, deterministic eight-layer
  catalogue, and finite/reference validation.
- `src/core/document_state.h/.cpp`: monotonic content revision, saved revision,
  runtime generation, dirty marker, exact Save token fencing, and New/Open
  generation invalidation.
- `tests/test_cam_project.cpp` and `tests/test_document_state.cpp`: stable
  identity, row reorder, profile-kind preservation, eight-layer catalogue,
  finite/reference validation, dirty/derived separation, old-revision Save
  fencing, and New/Open generation rejection.

## Verification

- Focused command: `core_tests.exe --gtest_filter=CamProject.*:DocumentState.*`
  → **9/9 PASS**.
- Full core command: `core_tests.exe --gtest_color=no` → **180/180 PASS**.
- Build: `cmake --build out/build/windows-cam --config Debug --target core_tests`
  → exit 0; `out/build/windows-cam/bin/Debug/core_tests.exe` rebuilt.
- Existing core/project-layer/craft/report tests remain green in the 180-test
  run. No Qt widget, approved package, or R41 binary was changed.

## Gate and next step

The original completion wording was too broad. Model/transaction coverage and
real overflow tests are incomplete; original RED evidence was not recorded.
See [T04 bootstrap review](T04-BOOTSTRAP.md) for the exact missing records and
checks. The 9/9 focused and 180/180 core results above remain historical facts,
not evidence of full authoring persistence.

T03 does not implement serialization. At T03 completion the dependency was
`DEPENDENCY_OPEN`; it is now resolved by the explicitly authorized pinned
single-header receipt in [DEPENDENCY.md](DEPENDENCY.md). RapidJSON remains
non-substitutable under ADR-002. Codec/atomic Save-Open and production job output
are still not enabled by this model milestone.
