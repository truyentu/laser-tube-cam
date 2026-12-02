# Reports V1 — Source, Contract and HTML Review Plan23

> **For agentic workers:** REQUIRED SUB-SKILL: use `executing-plans` task-by-task
> inline. User authorized writing this plan and sequential execution on2026-11-13.
> No agents/delegation, worktree, commit, deletion or edits to approved/prepared
> packages. Continue routine source/HTML/QA/checkpoint work; stop at exact design
> review package before Reports Qt implementation/freeze without its user decision.

**Goal:** deliver a source-backed Reports V1 contract and exact HTML review
package with complete in-scope buttons/layout/workflows, preserving the approved
workspace and separating native facts, target adaptations and unavailable data.

**Architecture:** reuse TubeKit manual/research/B06 entry evidence and the live
user TubeKit instance. Source dossier is the authority for newly observed report
behavior. A new mutable HTML revision inherits exact selected B07/SL shell assets
read-only; report fixture data/aggregation lives separately. No Qt product code,
new CAM engine, disk project codec, printing or production file output in this plan.

**Tech Stack:** existing Inspire Node CLI/capture/review/prepare tools, existing
Python PyMuPDF/Pillow runtime, authorized TubeKit-only GDI helper, native `sky`
inventory/activation/text/keys where usable; HTML/CSS/JavaScript, English1366×768/DPR1.

Updated2026-11-13 20:36+07. Status: **M1–M4 COMPLETE in bounded scope; RP-R01-P1 APPROVED/FROZEN**.
Registry now selects11baselines, including TK-REPORTS-009-RP-R01-P1. Historical
review-ready notes below retain their original timing; current decision is in
the registry and `docs/decisions/2026-11-13-reports-rp-r01-p1.json`.

## Inputs, paths and scope

- [Capability status](../../QT_CAPABILITY_STATUS.md), [CURRENT](../../ui-inspire/CURRENT.md),
  [registry](../../APPROVALS.md), [UI fidelity](../../ui-inspire/UI-FIDELITY.md),
  [workflow](../../ui-inspire/WORKFLOW.md), [desktop guide](../../../tools/TUBEKIT_DESKTOP.md).
- [Gap checklist RP-G01–06](../../ui-reference/tubekit/REPORTS-EVIDENCE-GAPS.md).
  Reuse existing research; do not redo Plan22/B01–B07/SL QA without changed code.
- Manual `docs/raytools/TubeKit.pdf`, section2.9, physical/printed page76,
  SHA25625c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8.
  Research notes alone do not establish live fields/defaults/pricing formulas.
- Source dossier: `docs/ui-reference/tubekit/reports-v1-20261113/`.
  Raw desktop/capture/action receipts: `debug_output/reports-v1-20261113/`.
- Mutable draft: `docs/drafts/tubekit/reports-v1/R01/`.
  Prepared review: `docs/drafts/tubekit/reports-v1/review/RP-R01-P1/`.
- Proposed report identity: `TK-REPORTS-009`; function IDs `TK-R01…TK-R06`.
  No approval/selected baseline is created merely by reserving IDs.
- V1: read-only quantity/material report, applicable Simple/Detailed presentation,
  source-backed navigation, honest scope and stale/empty behavior. Demand, placed
  with repeats, unplaced, stock count/length, span/gap/tail/remnant/utilization
  have explicit ownership/formulas. A target adaptation is labelled PROPOSED.
- Pricing/currency editing, editable/importable templates, Print/PDF/Excel/report
  disk output remain out of implementation scope. Observe their visible controls
  to avoid missing UI, record navigation/reason when present; do not silently
  remove them or claim their producers work. Conditional RP-G05/06 may be DEFERRED
  with visible destinations and reasons in the review.

## Milestones

| Mốc | Tasks | Exit gate |
| --- | --- | --- |
| M1 Evidence | T01–T03 | RP-G01–04 have observations/images or precise OPEN boundary; text+page image inspected, retained fixture/context and side effects recorded |
| M2 Contract | T04 | Every field/action has provenance, ownership, scope, Cancel/error and data effect; numerical examples and adaptations explicit |
| M3 Review ready | T05–T07 | Inherited shell delta checked; selected states/meaningful flows captured and inspected; exact relocatable package with pinned bytes/working entry |
| M4 User decision/handoff | T08 | Deliver package + scoped review question; record decision/freeze only if user actually approves; Qt implementation plan follows that decision |

## T01 — Preflight and source reuse

- [x] Read latest capability/status/current, registry, fidelity/workflow, Inspire
  desktop/recovery and native integration guidance/confirmations.
- [x] Run `node docs/skills/inspire/scripts/inspire.mjs doctor --python C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe`.
  Actual runtime: Node26.13/PyMuPDF1.28.2/Pillow13/Chrome available; image viewing
  requires actual tool images. Existing TubeKit19852 was minimized; native
  activation restored it. No new app process launched.
- [x] Read existing gap/research/B06 sources; identify exact workspace baseline
  from registry before authoring. No newest-filename inference.
- [x] Pin registry/selected baseline/artifact hashes; record initial inventory and
  source fixture in `SOURCE-STUDY.md`/`OBSERVATIONS.json`.
- [x] Check fresh desktop/context and process ownership; do not discard user data,
  create or alter demand/results just to obtain fixtures if retained data suffices.

## T02 — Bounded manual visual evidence

- [x] Render only physical76 using existing PDF helper into source dossier/manual;
  read its text and open actual full page PNG. Printed76 visibly confirmed.
- [x] Record MANUAL statement, page/image hashes and actual viewed attestation in
  `OBSERVATIONS.json`; keep generated sidecar's NOT_RECORDED distinct.
- [x] Extract/crop report figure only when useful for readable labels; preserve
  full-page link and parent hash. Do not infer live English layout from this image.

## T03 — Live TubeKit Reports gaps

Before each input: new capture → open actual PNG → one guarded action → open after
PNG. Inputs use one snapshot attempt/120s; stale/unknown input results require
fresh observation, never replay. Native capture failure invokes recovery; existing
authorized exact-TubeKit helper is fallback, not a native screenshot fix.

- [x] Open File→Nesting report and observe exact menu or report destination
  (RP-G01). Record labels/order/enabled state/toolbar/sidebar hierarchy.
- [x] Open Simple and Detailed on retained fixture, inspect all visible report
  sections/columns/units/navigation/Close (RP-G02). Capture multiple pages/scroll
  positions as needed without using accessibility text as visual proof.
- [x] Reconcile displayed report rows/totals to known sources/results (RP-G03).
  Distinguish requested versus placed, counts per stock versus repeats, grouping,
  units and rounding. Do not claim a formula from one ambiguous number.
- [x] Establish scope from UI/observations: current versus checked versus all or
  another actual rule (RP-G04). Change only transient checks/current when safe;
  record and restore them. If empty/source-change/repeats branch requires replacing
  user geometry, leave exact branch OPEN and use explicit target fixtures later.
- [x] Inventory pricing/template/output controls and inspect non-mutating dialogs
  if available; Cancel/close without saving config, printing or overwriting files.
  Record RP-G05/06 observation/deferred scope honestly.
- [x] Write `SOURCE-STUDY.md`, `OBSERVATIONS.json`, `SOURCE-MAP.json` and source gap
  dispositions; record exact final context, changes/side effects and app ownership.

## T04 — Reports V1 contract and fixture arithmetic

Files: `docs/drafts/tubekit/reports-v1/R01/SPEC.md`, `FUNCTIONS.json`,
`DATA-CONTRACT.md`, `STATE-MATRIX.json` and `DELTAS.md`.

- [x] Define TK-R01 open/close; R02 template/navigation; R03 scope;
  R04 report sections/aggregation; R05 stale/empty/selection guards;
  R06 deferred pricing/template/output destination boundaries.
- [x] Map native observation versus PROPOSED adaptation for every action/state.
  Do not copy Export current/checked/all into an OEM fact without report evidence.
- [x] Define result-owned summary and source provenance; show unavailable values
  explicitly. No invented time/price/pierce/weight or use of0 for unknown.
- [x] Define target scope/no-selection/no-current/empty/stale/repeats/locked policies
  as proposed review contracts. Preview/navigation never modifies source/result
  geometry, Craft/revision/demand/dirty/locks/order; changing report options remains
  local draft state; Cancel returns prior context.
- [x] Use fixtures: (A100+B200,gap2,stock6000)→span302/remnant5698;
  (2×L100,gap2,stock6000,repeats3)→6placed/3stocks/span202perstock/remnant5798perstock.
  Aggregate ratio uses weighted total used/total stock, not mean percentages.
  Tail remains in remnant but subtracts from placement capacity; prevent double
  counting shared-stock spans by source. Use a0.001 tolerance for numeric assertions.
- [x] List exact inherited shell references/hashes/regions and small allowed delta;
  user ignores fonts/equivalent icons, but missing/clipped controls remain defects.

## T05 — Mutable HTML source-backed review

- [x] Copy selected immutable shell/assets into new mutable R01 paths; do not edit
  source packages. Retain existing groups/panels/Results/playback/layer placement;
  new Reports state changes only declared regions.
- [x] Implement report presentation/fixture aggregation in `reports.js` and
  `reports.css`; keep local fixtures distinct from real TubeKit or Qt results.
- [x] Supply state selectors through a distinct review wrapper; product flow has
  normal report navigation. Deferred visible controls open clear scoped reasons.
- [x] Exercise meaningful Cancel/Close/scope/template/empty/stale/no-selection and
  repeats/grouped/locked cases without model mutation or file/hardware output.

## T06 — Browser and visual QA

- [x] Run meaningful aggregation/assertion checks with fixtures and tolerance;
  cover mixed shared stock, repeats, weighted totals, empty/stale/current/checked.
- [x] Use existing capture helper,1366×768/DPR1, isolated browser, local files:
  `node docs/skills/inspire/scripts/inspire.mjs capture --project . --url <R01-page-and-state> --width 1366 --height 768 --out <new-debug-PNG> --actions <scenario-JSON>`.
  Resolve state URL/output/actions from STATE-MATRIX; no blind rerun overwrites.
- [x] Open every selected actual state/flow PNG beside exact source/approved shell
  images. Record source context mismatch, regional controls/layout, missing data,
  cosmetic exceptions, overflow/errors/broken links separately. Fix→recapture.
- [x] Write `FINAL-QA.md`, capture/inspection manifest and per-state findings with
  real numbers; tests/helper PASS does not establish visual inspection/approval.

## T07 — Exact prepared package and review entry

- [x] Build `REVIEW_DATA.json` + `PLAN.json` listing every source/local dependency,
  SPEC/functions/data-contract/images/checks needed by prepared snapshot. Verify
  no reference escapes intended package or mutates approved sources.
- [x] Run existing Inspire `prepare --project . --plan docs/drafts/tubekit/reports-v1/R01/PLAN.json --out docs/drafts/tubekit/reports-v1/review/RP-R01-P1`.
- [x] Open generated REVIEW.html in actual browser/capture; verify selected variants,
  source/draft/live modes and contract/navigation/open tabs; inspect screenshot.
- [x] Publish `OPEN-REPORTS-REVIEW.html` pointing to exact package; do not replace
  Qt review entry or modify old approval selections. Package status NOT_REVIEWED.
- [x] Verify selected baselines unchanged, package hashes/links, process cleanup
  for agent-created browsers/apps only; user TubeKit remains open with observed
  transient state restored or precise remaining state noted.

## T08 — Decision, checkpoint and conditional handoff

- [x] Deliver exact package and list states/function IDs/deltas/open dependencies.
  No Reports Qt changes/freeze/new approval before the user's package decision.
- [x] Update capability QT-G06 and milestone status (source/review distinct from
  Qt implementation), CURRENT, PROJECT_STATUS and this plan; preserve unfinished
  jobs/source gaps and next action at any interruption.
- [x] If user approves, separately record exact decision/freeze/registry integrity
  using existing workflow, then scope report DTO/Qt implementation and final QA.
  User approval of this execution plan is not approval of future HTML bytes.

## Actual preflight receipts

2026-11-13: native window inventory returned TubeKit19852/HWND134390; helper
inventory confirmed same exact executable minimized, then native activation and
fresh GDI capture001 show main1364×726, no modal. Existing three sources:
D100/L100 demand3, D100/L200 demand2, D80/L200 demand1; three results:
D100 span404/remnant5596 locked; current D100 span302/remnant5698; D80 span200/
remnant5800. All result checks appear unchecked. No new geometry/results created.
Manual76 full PNG/text inspected. These handles/coordinates are historical after
the next action; always observe fresh before input. Native screenshots not
retested; native inventory/activation and scoped GDI currently work.

## Source/contract checkpoint —2026-11-13

SOURCE-STUDY/OBSERVATIONS/SOURCE-MAP written;15selected live PNGs and manual76
opened. RP-G01/02 observed; G03/04 bounded fixture evidence and exact unobserved
branches recorded, not full OEM closure. Pricing/output controls observed, mutation
producers deferred. User TubeKit19852 restored all checks off/current1/no modal at028;
no geometry/demand/result/config/file writes, no agent app launch. Contract6functions,
All-results policy, stale/empty guards and10aggregation checks GREEN. Draft inherits
B07 CSS/ribbon bytes; local read-only seam and report module added. a01 captured20
cases,18PASS/two harness assertions attempted hidden output; actions themselves
succeeded. Table width/row layout reviewed and corrected before a02 final run.
No Qt edits/build/new approval. Exact review package was not yet prepared at this
historical source/contract checkpoint; final delivery below supersedes that cursor.

## Final review delivery —2026-11-13 20:16+07

T01–T07 complete; T08 delivery/checkpoint complete, user decision/freeze pending.
Entry: [OPEN-REPORTS-REVIEW](../../../OPEN-REPORTS-REVIEW.html) → exact
[RP-R01-P1](../../drafts/tubekit/reports-v1/review/RP-R01-P1/REVIEW.html).
Snapshot SHA256 `DEC093782C5F85B8BD9BDCDF34756E9DF3DAE2A2B5FA247BF82EE43820DD2476`.
20review states,6function contracts TK-R01…06,132pinned artifacts. Final a03
23browser scenarios/68actions/assertions PASS; all23actual PNGs opened with source
images,10model checks and9supplemental keyboard/focus/snapshot checks PASS.
Package viewer/live/entry captures029–031 opened. Final audit rerun
`debug_output/reports-v1-20261113/DELIVERY-AUDIT-a02.json`:132artifacts/18local
links/10selected baselines PASS; exact packaged10model checks rerun PASS.
No new browser sweep or Qt build/tests was necessary for checkpoint-only edits.

Only user TubeKit19852 is retained; fresh20:15 process inventory found no Qt QA
or isolated Inspire/Reports browser. Native capture remains UNVERIFIED; authorized
GDI supplied source evidence. Last actual TubeKit image028 showed all checks off,
result1 current and no modal; no desktop input after source restoration. Historical
handles/coordinates must not be reused. Native untested branches remain OPEN and
the corresponding target rules PROPOSED. Pricing/template/output producers remain
deferred. R40 hash and all selected approvals are unchanged; Reports Qt is not
implemented. A matching explicit package decision is the next gate, not a build.

## User decision and handoff —2026-11-13

User replied “ok,đồng ý” directly to RP-R01-P1 delivery. Exact20variants and
TK-R01…06 approved with SPEC limitations/adaptations. Existing helper froze
`docs/approved/TK-REPORTS-009/RP-R01-P1/`; selected manifest SHA256
`FAE1520BD4F3DBDD25CB3A2B0939F9649E47D1CECDF87F340FDAC7B8A01952FB`.
Prepared snapshot unchanged. Official registry verify11/11 PASS. No native-source
claim, implementation acceptance or pricing/output producer is inferred.
Next authorized implementation is [Plan24](24-reports-v1-qt.md), sequential inline.
