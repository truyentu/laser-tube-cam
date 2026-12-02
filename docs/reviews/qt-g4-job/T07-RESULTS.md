# Plan27 T07 — immutable CAM/cache and atomic Apply Craft

Status: **T07 / M2 GREEN; G4 PARTIAL / OPEN**. 2026-11-14 16:02 +0700.
Implemented and verified on the existing project; no product capability release.

## Implementation boundary

`CamGenerationRequest` owns CamPart, fixed catalogue, source curve values and the
LayerProject generation/content token. No live document or CAD handle crosses
the new CAM worker boundary. `generateCam` runs raw then Craft only. The separate
`cam_producer` target's generated project dependency graph excludes machine,
postprocessor and the legacy full pipeline. Legacy preview remains separately
gated and is not a new CAM route; no general legacy pipeline acceptance is claimed.

Runtime `CamPathCache` records immutable raw/crafted paths and their exact copied
input identity. Source/profile/topology/geometry/Craft/layers/assignments/curves
participate in validity. Demand and Craft do not change raw geometry; raw can be
shared, while the crafted consumer record receives current demand/Craft stamps.
Exact comparisons are cache identity checks, not numerical geometry predicates.

Controller operations use the existing LayerProject clock and a monotonically
increasing operation ID. GUI completion checks tokens, operation and source input
identity and actual raw/crafted stamps, profiles, signatures, layer revision and
digest. A newer attempted Apply supersedes an older operation even on failure.
Cancel/failure/late/superseded results do not overwrite an old entry;
stale entries remain unusable. Qt queued values are registered, with completion
connected to the controller as receiver so destruction removes pending delivery.

Apply constructs proposed intent/revision/stale reasons in a detached document,
then generates paths and swaps the complete candidate once. Failed generation
leaves authoring and cache intact. Same-value Apply does not increment revision;
if derived data is missing after Open/Restore, it can rebuild without authoring
mutation. `compileCamPaths` is the internal derived-only seam for later output
integration; it does not make the existing review Export executable CAM output.

The cache is absent from project2 serialization and is cleared on replacement.
No Generate/Prepare button, layout or cosmetic change was added. No capability
release or production `RequiredCapabilityMissing` change.

## Verification history

- Bootstrap compile RED: missing `pipeline/CamGeneration.h`, as expected.
- First integration build found a test variable colliding with Qt's `signals`
  macro. Renamed after reading the actual diagnostic.
- `offscreen` test launch could not initialize: only `qwindowsd.dll` is deployed.
  The normal deployed Windows platform ran the tests; no plugin install/config
  or security change was made.
- First runtime17:15 PASS,2 expected review regressions found. Same-value Apply
  after Restore failed to rebuild cache; cached raw bypassed the demand guard.
  Both fixed after the RED assertions; the final suite passes both cases.
- Review runtime19:17 PASS,2 failures exposed missing path-stamp validation and
  completion accepted from an operation superseded by a failed Apply. Added
  stamp consistency and current operation-ID checks; final19/19 GREEN.
- Final four-target Debug build exit0. **239/239 direct tests PASS**: G4 geometry
  105 (CamGeneration19 + CamCurve18 + CamProducer28 + CamCraft40), persistence38,
  layer/Craft/workflow/reports UI93, legacy pipeline3. Focused CTest19/19 overlaps
  direct CamGeneration19; it is not an additional19 unique tests.
- New6 files and34 detected function/test bodies pass the line caps. New wrapper
  and defaulted identity comparisons were inspected inline. Scoped git diff
  whitespace check passed. Existing large legacy files were not refactored.
- Generated transitive project graph: no machine/postprocessor/legacy pipeline.

Receipts: `debug_output/g4-t07-*`. Input/preserved pins: [T07-INPUTS](T07-INPUTS.json).
Final source/executable/log hashes and review: [T07-EVIDENCE](T07-EVIDENCE.json).

## Remaining / limits

T07 is complete; M2 source/Craft/cache exit is GREEN. T08 result consumer,
T09–T10 codec/output and T11–T12 final Qt QA remain. T02 UI-DELTA is still needed
before T11. No new product binary, desktop/native/visual/OEM/hardware acceptance.
No agents, worktree, commit, deletion/cleanup, install or approved package edit.

## Inline review and process lifecycle

Reviewed the request/cache/controller/worker/CMake boundary against T07. The four
reproduced review defects above are fixed and regression-tested. Queued success,
late edit/New/replacement, cancel, duplicate/superseded completion, missing cache
after actual disk Open, source changes without a clock bump and failed Apply
are covered. Save marker, dirty state, authoring, Results freshness and selection
remain under their existing authorities. No independent agent review was used,
in accordance with project/user instructions.

Final inventory contains only user-owned TubeKit PID19852 at
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, retained untouched. All final build/test processes exited normally. The initial
unsuccessful offscreen process also exited (breakpoint status); it did not run
tests or remain open. No retained QA app, pending worker process or desktop input. No app was
manually closed and no user process was killed. Free disk approximately1.65GiB;
existing build tree reused, no cleanup or additional build tree.

The current product remains R43 and does not contain this T07 code. No screenshot
or final-product visual/native parity claim is made from widget tests. The
Windows-plugin test route is an execution requirement of the existing deployed
DLLs, not a desktop permission/configuration change. Next: **T08 - job assembly
and result consumer**, validating qualified order/placement/repeat/layer stamps,
transform-once normals/geometry and stock bounds before output integration.
