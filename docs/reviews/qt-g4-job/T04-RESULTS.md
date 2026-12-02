# Plan27 T04 — analytic source curves and qualified provenance

Updated: **2026-11-14 14:10 +07:00**. Status: **T04 GREEN; G4 PARTIAL/OPEN**.
Implemented the user's T04 request in the existing project under the approved
[G4 technical decision](../../decisions/2026-11-14-qt-g4-job.md) and
[Plan27](../../plans/qt-cam/27-g4-job-production.md).
Contract SHA256 remains
`331A30D05AC25BF85B6438A188F43111432B4D598395E177FADA8BA2C1A6A911`.
Exact source/test/receipt hashes and integrity checks are in
[T04-EVIDENCE.json](T04-EVIDENCE.json); API research is in
[GEOMETRY-RESEARCH.md](GEOMETRY-RESEARCH.md).

## Implemented

- DXF retains ordered analytic LINE/ARC/CIRCLE records beside display samples.
  ARC keeps center/radius/signed sweep; CIRCLE stays one canonical +360 primitive.
  Reversal changes endpoint order and sweep sign together. Duplicate removal
  considers interior samples, preventing an arc and its chord from collapsing
  solely because they share endpoints.
- Positive scale/rotation/offset and axial tiling transform analytic endpoints,
  centers and radii together. Existing deterministic feature/copy IDs are retained.
  Keys use the actual DXF handle or a deterministic source-record fallback;
  source layer is separate from qualified contour identity.
- New value-only `SourceCurve` / `SourceCurveChain` records retain
  `(partId, topologyEpoch, localId)`, source entity/edge key and imported source
  digest. Detached snapshots reject mixed/stale/duplicate/missing identities,
  absent curves/keys, missing accepted bytes and mismatched SHA256. The digest
  is recomputed from accepted embedded bytes, not trusted as a string.
- STEP preserves connected, oriented **actual normalized XYZ edge samples**,
  curve parameters/kind and an explicit deflection bound. Installed OCCT7.9 APIs
  split C2 intervals, control actual-curve deflection, partition by arc length,
  enforce segment/point budgets and reject incomplete wire traversal. This does
  not fit analytic chart arcs from tessellation. Parametric cutoffs have analytic
  developed lines; parametric holes retain actual BREP edge records. Parametric
  sources have no fabricated CAD asset digest.
- Open reconstructs runtime records from embedded assets and saved options in
  the existing temporary candidate. It preserves qualified epoch/identity,
  transformed/tiled curves and STEP keys/parameters/bounds. Missing original paths
  are harmless. No project2 schema or serialized runtime path cache was added.
- Unsupported non-reference DXF entities and nonzero polyline bulges reject
  explicitly. They cannot be silently dropped or relabeled as analytic lines.
  Linear closed polylines now retain their closing source segment. Existing
  reference-purpose exclusion and mixed-layer rejection remain in place.

Raw 2D source primitives and XYZ edges are intentionally separate from the T03
surface-aware `ChartCurve`. **T05** supplies chart conversion, face splitting,
normals and complete CAM path validation. The new source records do not claim
that those producer/normal gates are already implemented.

## Observed TDD and verification

All receipts below are under `debug_output/`; names have the `g4-t04-` prefix.

| Stage | Actual result | Receipt stem |
| --- | --- | --- |
| Test-first bootstrap compile | exit1; source_curve.h absent | bootstrap-red-a01.log |
| API/stub build | exit0 | stub-build-a01.log |
| Initial behavior RED | 12/12 failed, exit1 | behavior-red-a01.json/log |
| First implementation | build exit0;12/12 PASS | implementation-build-a01.log; first-green-a01.json/log |
| Additional review tests | 3 failed,1 passed; exit1 | review-red-build-a01.log; review-red-a01.json/log |
| Accepted-byte digest fix | build exit0; targeted1/1 PASS | digest-fix-build-a01.log; digest-fix-green-a01.json/log |
| Real-reader/direct-helper regressions | 4/4 failed, exit1 | reader-red-build-a01.log; reader-red-a01.json/log |
| DXF fixes | build exit0;18/18 PASS | reader-fix-build-a01.log; reader-fix-green-a01.json/log |
| Refactor/final seven-target build | exit0; no compiler warning/error | final-build-a01.log |
| Final direct test runs | 373/373 PASS across7 targets | final-<target>-a01.json/log |
| CTest `^CamCurve\.` | exit0;18/18 PASS | final-focused-a01.log/xml |

Final direct runs: g4_geometry_tests18, geometry_tests28, import_tests9,
unwrap_tests6, recognition_tests3, persistence_ui_tests38 and core_tests271.
The14 G3 portable-source tests are a subset of persistence38. CTest18 overlaps
the direct CamCurve18 and is not added to373. The portable transform/tiling review
test already passed when introduced; its initial pass is not represented as RED.
The final STEP Open assertions also characterize preserved edge keys, parameters,
curve kind, samples and bounds; they did not introduce a new fix.

Independent numeric oracles include DXF center(20,30),R5,0→90 degrees transformed
by scale2/rotate90/offset(100,10) into center(40,50),R10,start(40,60),end(30,50),
plus copy spacing70. STEP uses a real hollow tube/through-hole fixture:
stock `Y²+Z²=625`, cutter `(X−100)²+Y²=25`. Samples satisfy both surfaces;
mid-chord deviation and maximum segment length are checked independently of the
OCCT sampling routine. Fixture provenance/hash is recorded in geometry research.
Original G3 fixtures are preserved.

## Inline review

Reviewed source retention, transform order/signs/units, qualified identity,
accepted-byte hashing, embedded Open, OCCT orientation/C2/bounds and dependency
direction. No subagent or independent reviewer was used.

Observed RED findings fixed before completion:

1. Imported snapshots accepted a forged digest or changed/missing bytes. They now
   require nonempty accepted bytes and compare each chain against recomputed SHA256.
2. Unsupported sampled DXF geometry could become analytic lines, and the actual
   reader could silently skip it in a mixed file. Both boundaries now reject it.
3. LWPOLYLINE bulges were treated as straight segments; unsupported bulges reject.
4. The closed-polyline flag lost the final edge; closure retains its own source key.

New headers/implementations/tests respect file size limits and new functions are
under50 lines. The directly affected parametric builder was split into small
validation/cutoff helpers after GREEN. Existing long controller/reader/import/
recognition/wrap functions were minimally touched, without a broad legacy refactor.
Core records contain no Qt/OCCT/JSON types. Pipeline now uses pure io SHA256;
io's dependency remains core plus the pinned JSON header package, not pipeline,
Qt, OCCT or Machine. Existing project codec and production guard source are unchanged.

## Checkpoint and remaining work

R43 remains current with SHA256
`C1E1F865BD8F7CBED82D6654AC689AA9B251D8A5A7C653A1D9EFE7CA0ACAD320`.
R42, contract and11 selected baseline manifest hashes are unchanged. This task
rebuilt only the seven named test targets in the existing windows-cam tree,
Machine OFF/OCCT ON/UI ON. No R44 or full-product/desktop/visual/native acceptance.
QApplication-based tests created no shown QA window. All test/build processes
exited; final inventory is in evidence. No agent-created GUI retained, pending
desktop input or worker. User TubeKit was not used or closed.

**Next: T05 — CAM-only raw path producer.** T04 is complete; M2 still requires
T05–T07. T02 Craft semantics/UI-delta prerequisites remain before T06/T11.
G3 stays CLOSED in its supported-runtime scope; G4/full R5 remain OPEN.
`RequiredCapabilityMissing` remains in production. No result consumer, full job
codec/output or machine/hardware capability follows from these tests.

No approved/prepared artifact, installed skill, security/provider, credential or
dependency changes; no deletion, new build tree, worktree, commit or agents.
Preflight free C:1,580,601,344 bytes; final measurement is in evidence.
