# Shared-section stock — implementation contract and plan

2026-11-13. User authorized finalizing the contract and editing actual Qt.
Execute inline with executing-plans/TDD; no agents, worktree or commit.

**Goal:** compatible sources share stock without losing per-source demand or identity.
**Architecture:** validated profile section key in the existing LayerPart registry;
section-grouped dialog policy and bounded mixed length-only producer. Existing result
anchor/placements, controller transactions and approved shell remain authoritative.
**Tech stack:** C++20, Qt6, GoogleTest, existing Windows CAM build and GDI QA.

## Authority and evidence

Registry: `docs/APPROVALS.md`; selected B04-R02-P1 TK-N01..N06, B07 shell,
SL-R02-P1 revision/stale. Source dossier:
`docs/ui-reference/tubekit/shared-stock-20261113/SOURCE-STUDY.md`, E-001..E-006.
OBSERVED: D100/t2 L100+L200 share one stock row and mixed Auto/manual stock;
D80/t2 separates; compatible locked insertion works and stays locked; Auto retains
that row. MANUAL: physical/printed63–65 section selection/insertion. Approved B04
already permits manual locked-row editing. No new frozen UI approval is recorded.

## Bounded V1 contract

1. Source PartId/epoch/contour IDs and requested demand remain independent. A
   section key excludes source name, PartId and axial length. Round key includes
   radius/wall; rectangular/square key conservatively includes exact type,
   width/height/corner/wall, without axis swaps or rounding. All included dimensions
   must be finite and physically valid. Unknown/invalid profile is source-isolated,
   never grouped by a label. No material field exists: material compatibility and
   universal OEM compatibility remain OPEN. Rectangular/different-wall separation
   is conservative target policy, not newly observed OEM behavior.
2. One dialog row and manual Section option per key; same approved columns,
   groups, bounds and buttons. Row policy expands to its member IDs. Checked scope
   chooses source demand, independently of active source/current result.
3. One stock length and Available0..9999 per selected section. In Auto, Available is the
   total offered pool **including retained locked repeats of that section**. All
   selected sources must agree on policy. Retained stock with another length in
   that section is unsupported: explicit atomic error, no silent new pool.
   These inventory semantics are a bounded target choice; native evidence did not
   establish multi-length/repeats pool semantics. Manual Confirm retains B04's
   one-new-repeat rule (Available>=1), without a persistent inventory ledger;
   later Auto's offered pool accounts for any retained locked manual repeats.
4. Auto retains locked rows byte-for-byte, rejects stale/invalid retained rows,
   replaces all unlocked rows per existing approved target policy. Subtract demand
   per source and repeats, then fill section stock deterministically in source
   registry order, trying each remaining source that fits. Adjacent identical
   full patterns use repeats; partial patterns remain separate. This is length-only
   accounting, not geometric optimization. Gap between placements only;
   span=sum(lengths)+gap*(n-1); remnant=stock-span including reserved tail.
5. Manual insertion accepts one checked compatible source into fresh current
   stock, including locked stock. Demand across all rows/repeats, fit, contour
   identity, busy and stale guards still apply. Empty stock retains its section
   anchor after the last removal. Move/remove also permit fresh locked target rows
   under B04; native move/remove/rotation on locked rows remains OPEN. Sort's lock
   restriction is unchanged. Rotation UI remains deferred.
6. Mutation commits atomically once (+1 contentRevision); Cancel, failed fit,
   insufficient pool, incompatible section, busy, stale/context-change preserve
   project/demand/order/locks. Existing no-op revision rules remain.
   Snapshot restore validates profile/key agreement and result section membership.

## Control delta map / fidelity gate

| Approved state/region | Actual Qt mapping | Delta |
| --- | --- | --- |
| B04 nest/nest-selected | NestDialog/nestPartsTable (15,210,538,138), Section/Stock length/Available | Coalesce compatible members; preserve columns/editors |
| B04 manual-stock | manualStockSection in Applied to (scope combo368,29,160,24) | One option per section; choose representative anchor |
| B04 nest-invalid/insufficient | nestError, existing expanded dialog/footer | Explain conflicts/pool failures; no commit |
| B04 manual-placed/lock-rebuild | contextPlacePart, placementStrip, placementMenuDialog | Permit fresh locked manual edit; retain lock |
| B07/R02 shell | ribbon, Library/Current, viewport, Results/Log, layers | No layout change |

Exact PNG/hash/geometry evidence will be pinned in the R31 review; no font work.
Equivalent icons/fonts are ACCEPTED_COSMETIC. Same-state regional comparison only;
full workspace/real3D remain CONTEXT_MISMATCH where fixture differs.

## Execution checklist

- [x] RED existing APIs: real Circle L100/L200 Auto yields mixed row; grouped
  dialog/manual option; locked compatible insertion and incompatible rejection.
- [x] Add key/model/controller/snapshot wiring; core pool/mixed producer and
  manual guard; dialog coalescing without shell redesign.
- [x] GREEN plus regressions: shared availability/conflicts/retained repeats,
  per-source demand, different OD/wall, stale/busy/Cancel/context/revision, removal
  to empty/reinsert, snapshot corruption and lock retention.
- [x] Sequential configure/build R31 preserving R30; relevant then full CTest.
- [x] Actual exact-binary normalized captures beside selected B04/R02 PNGs;
  final desktop GDI smoke, process exit verification, evidence/current/status.

Build uses installed VS CMake, windows-cam Debug, machine mode OFF. Check disk
before build; no artifact deletion authorized. No production engine, persistence,
export bytes, hardware or full-V1 acceptance in this contract.

## Execution receipt

R31 SHA256 `dc176d5ac289d28c5dc31f9e8c765d09194cca22732fa86a6db72e3e1671a97f`.
CTest246/246, desktop policy42/42. Five normalized captures individually viewed;
five shell checks PASS;33 desktop PNGs individually viewed. Shared Auto, Cancel,
locked move/remove/reinsert and Auto retention verified in the actual desktop app.
Fresh inventory confirms agent PID15452/main+console exited after native Alt+F4.
Full workspace/result3D CONTEXT_MISMATCH, advanced engine/compatibility gates OPEN.
See [R31 review](../../reviews/qt-shared-section-r31/REVIEW.md) and its evidence.
