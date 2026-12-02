# Part correction execution workspace

## Latest — survey other TubeKit groups before PoC

2026-11-19. User clarified: preliminary feasibility is enough to continue
surveying other TubeKit groups; PC-10 PoC is not the immediate next task.
[Survey sequence](../plans/2026-11-19-tubekit-behavior-survey-sequence.md) /
[current checkpoint](../ui-inspire/CHECKPOINT-TUBEKIT-SURVEY-FIRST-20261119.md).
**DOCS_ONLY / SURVEY_FIRST / INVENTORY_NEXT**.

Next: Graphic Process inventory and existing-evidence audit, then survey its
missing behavior slices. Chop/Flycut/Bridge and other advanced commands are
candidates; verify current manual/app entries before claiming new coverage.
Special Process and advanced authoring are proposed later groups. Reuse B03
and subsequent evidence; UI approval is separate from source behavior coverage.

OCCT7.9 source/API findings retained; F01/F02/F03 PoCs DEFERRED. Part correction
13cards/14commands retained, PC-06 Ctrl and PC-12 Deviation still OPEN. No new
native/manual-image/Qt/test/PoC run, production/helper/SDK or approval change.
Qt-G07/missing producers/Part correction target NOT_REVIEWED unchanged.
No GUI input/capture/launch/close this turn; prior final165 is historical,
fresh observe before input. Broader survey is authorized by latest steering;
implementation/design/code is a later phase, not a prerequisite for next survey.

## Historical — preliminary OCCT feasibility reviewed

2026-11-18. User steered to library feasibility before further native survey.
[13-function/API assessment](research/OCCT-PRELIMINARY-FEASIBILITY-20261118.md) /
[checkpoint](../ui-inspire/CHECKPOINT-PC-R01-OCCT-FEASIBILITY-20261118.md).
**DOCUMENTATION_REVIEWED / CANDIDATES_IDENTIFIED / RUNTIME_NOT_TESTED**.
Installed SDK7.9.0/cache USE_OCCT=ON confirmed;34 header snapshots,12 official
sources at V7_9_0, nine remote headers match installed ignoring CRLF. OCCT is a
reasonable geometry foundation with application/CAM logic; full wrap routing
and automatic collision correction are not established by API availability.

No new native/Qt/GUI/build/test/PoC run or production/helper/SDK changes.
Qt-G07/missing producers/Part correction target NOT_REVIEWED unchanged.
E1 remains BASELINE_RECORDED/PARTIAL_GATED,13/13 cards/14 commands; PC-06 Ctrl
and PC-12 Deviation still OPEN. Last native final165 remains historical;
no UI input/capture/launch/close in this research. User TubeKit/R51 retained.
Next proposed: PC-10 contract/design and offline feasibility probe, then
representative PC-05 route and PC-12 detection/head-envelope probes. None run;
no new design/code approval. Only resume native to answer a specific design
question; no equivalent Ctrl/Deviation replay. Prior latest sections below
are historical. Engineering report does not prove TubeKit's internal kernel.

## Historical — sequential baseline recorded; remaining branches gated

2026-11-18. **BASELINE_RECORDED / PARTIAL_GATED**.
[13-function summary](behavior-survey/SURVEY-CLOSURE-20261118.md) / [matrix](behavior-survey/FUNCTION-MATRIX.md) /
[checkpoint](../ui-inspire/CHECKPOINT-PC-R01-E1-SEQUENTIAL-CLOSURE-20261118.md). 13/13 cards,14 visible commands; PC-14 is a
target boundary. New PC-01/02/03/07/08/12 reports are indexed in the summary.
PC-05 routing, PC-06/13 modifier input and PC-12 natural Deviation/same-group
isolation remain gated; G08 attempted, zero Auto, not NOT_RUN. No qualified
independent probe remains in the finite queue. Next reopen only with changed
input/fixture/ownership evidence; no automatic algorithm/OCCT/TDD/code.
Qt-G07/producers/approval unchanged, target NOT_REVIEWED. Final184 restores
two original R0/R5 and wizard80/80/R5/L200/t2/Z0; next older Undo prohibited.
Auto now Current/head1/1/20; user TubeKit/R51 retained. Final sync docs-only,
no new Qt/build/test. Older current/next labels below are historical.

## Historical E1 survey — G05

2026-11-18 [PC-12-G05 comparison](native-evidence/PC-12-deviation-rcorner-20261118.md)
ATTEMPTED: pristine R5 Deviation1/20mm gives same visible vector, default/
post-Auto No interference; R2 default also No interference. Natural collision
and early-swing onset OPEN. All scratch changes undone, original Circle and
session settings restored. [Checkpoint](../ui-inspire/CHECKPOINT-PC-R01-E1-PC12-G05-DEVIATION-20261118.md).
**Next proposed PC-12-G06 Current versus All groups**, NOT_RUN. PC-04 grouping
recorded; PC-05 direction/routing OPEN; PC-06/PC-13 tool-gated; PC-09 core parked.
13 bounded native cards, PC-14 separate boundary. No producer/code/Qt or
approval upgrade; target NOT_REVIEWED. Engineering gates below apply to
advancement to VERIFIED, not prerequisites for recording behavior slices.

This is the mutable execution workspace for turning the TubeKit Part correction
contracts into verified LaserTubeCam producers. It is separate from the
prepared Inspire package and from `docs/approved`.

## Authority and boundaries

- TubeKit manual pages 51-62 and the native source dossier are the reference
  evidence for user intent and observed controls.
- `docs/drafts/tubekit-part-correction/R01/review/PC-R01-P1` is a prepared,
  `NOT_REVIEWED` UI/contract target. It is not changed by this workspace.
- `docs/approved` remains immutable. A new revision is required for any target
  design change.
- A manual or native observation never proves the OEM algorithm. Successful
  geometry, toolpath, persistence and dependency behavior require separate
  evidence.
- No Machine/CNC command is part of this workspace. All producers are offline
  and must be validated before any hardware-facing work is considered.

## Folder map

- `ROADMAP.md` - phase order, function order and exit gates.
- `STATUS.md` - current state for every PC-01...PC-14 function.
- `research/` - focused algorithm and library research, one topic per file.
- `native-evidence/` - fresh TubeKit before/after fixtures and receipts.
- `contracts/` - reviewed producer contracts and coordinate/tolerance rules.
- `plans/` - function-level implementation plans.
- `fixtures/` - deterministic geometry and project fixtures.
- `verification/` - test, hash, runtime and persistence evidence.

## Working rule

One function is active at a time. A function advances only when its native
evidence, contract, producer tests, implementation, and offline runtime check
are recorded. If evidence is missing, the function stays `OPEN` and code must
not guess the OEM behavior.

Current scope decision: [DECISIONS.md](DECISIONS.md) PC-R01-SCOPE-001/002. The
active survey is limited to PC-01...PC-14 and starts with PC-10.
