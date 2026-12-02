# View Inspire R01 — bàn giao exact review

2026-11-15, Asia/Bangkok. Screen `TK-VIEW-012`, candidate `VW-R01-P1`,
**REVIEW_READY / UI + functions NOT_REVIEWED**. Yêu cầu user: vùng đầu tiên cần
inspire là View; kiểm manual/approved, thiếu nguồn thì thao tác TubeKit đang mở
bằng computer-use/GDI fallback. Không có design approval mới hoặc Qt View mới.

## Artifacts và authority

- [Review nguồn ↔ đích](drafts/tubekit-view/R01/review/VW-R01-P1/REVIEW.html),
  [HTML tương tác](drafts/tubekit-view/R01/review/VW-R01-P1/prototype.html).
- [SPEC](drafts/tubekit-view/R01/review/VW-R01-P1/SPEC.md),
  [FUNCTIONS](drafts/tubekit-view/R01/review/VW-R01-P1/FUNCTIONS.json),
  [audit/design](drafts/tubekit-view/R01/review/VW-R01-P1/DESIGN.md),
  [visual QA](drafts/tubekit-view/R01/review/VW-R01-P1/VISUAL-QA.md).
- [Source study](ui-reference/tubekit/VIEW-R01-source/SOURCE-STUDY.md),
  [registry](APPROVALS.md), [capability](QT_CAPABILITY_STATUS.md).

Snapshot SHA256 `F075DF4398F540EC2B52FB5B0385746030CCE5F9AD08C2899BDAEE2B0C116DDF`.
129prepared artifacts +4source references verified against pinned hashes. Registry
still selects13approved baselines; new screen has no selected approved baseline.
Prepared bytes are immutable; revision requires a new package.

## Source và coverage

Manual `docs/raytools/TubeKit.pdf`, SHA256
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
Physical/printed9–10 text +full PNGs inspected;11 adjacent context only.
Source intake inspected27TubeKit screenshots +1current R46 empty screenshot.

OBSERVED: Select13entries, native10-layer submenu/layer1selection/background
clear; Advanced form/Cancel; Display14entries/theme/language submenus; View
Front/Full;2-point Measure/log80.0021mm and signed ΔXYZ; right-click Zoom/View all.
MANUAL: MMB orbit, Ctrl+MMB pan, Shift+MMB rotation about native Y-axis.

Target14states: workspace/select/layer/advanced/invalid/display/theme/language/
view/front/measure-ready/measure-first/measure-result/empty. ContractsVW-01…06:
selection, Advanced, overlays, camera/fit/navigation, Measure, appearance/language.
Selected B07/SL-R02/CV-R02 shell preserved; target8layers and English. Compact
Select/View menus and expanded Display/Advanced/Measure are explicit deltas.

PROPOSED/OPEN: Advanced uses target3D path length, boolean groups/bounds and
atomic context fencing; OEM metric/Confirm/filter semantics untested. Section,
pseudo/similar, native non-front directions, actual overlay producers/physical
Result/picking and localization outside English remain unverified/dependent.
HTML diagrams/camera/measurement are local fixtures, not actual Qt geometry.

## Verification và transport

Authoring final QA64/64,14final state images inspected. Initial Advanced layout
failed visually despite browser PASS; corrected scoped inputs/text, recaptured;
final package pins corrected screens-r2. Historical captures preserved.

Handoff added21/21 prepared-viewer/HTML checks: all14source/target images load,
exact pending identity, live-frame link, Advanced containment/Cancel,14Display
entries, no browser exception. Report `debug_output/view-r01-handoff-20261115/VERIFY.json`;
2newPNG screenshots opened. Also reopened manual9/10,3native menu/dialog images
and3matching target images. This is not a rerun of the64authoring checks.

No src/ui edit, product build, CTest or native input in handoff verification.
R46 remains final product hash
`7C983CD51AA001217A89D38CFA6174E1ADB4EC8A23935B2206401877094E7DCE`;
existing663/663CTest belongs to Plan28, not View coverage.

Native Computer Use capture timed out on first/retry/reset in source intake;
UNVERIFIED. Exact-app Pillow/GDI route worked. One Advanced after-capture was
occluded; action was SENT once, fresh exact dialog inventory/capture recovered,
no replay. Never reuse historical handles, coordinates or source screenshots for
new input. Read tools/TUBEKIT_DESKTOP.md and recovery skill on capture problems.

## Process / side effects

Fresh read-only inventory at handoff: TubeKitPID19852, exact
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, EmpowerTubekit visible/not minimized;
QtPID16104 exact projectR46 exe, laser_asking visible/not minimized. TubeKit is
user-owned; Qt retained under prior explicit preview request. Native final
inspected frame restored Full, playback stopped/no selection/modal/Measure;
camera/log session changed. No create/Craft/Nest/save/export or file mutation
was performed in source intake. Inventory alone does not verify current pixels.
New task-owned headless browser was closed; no pending build/test/QA jobs.
No delete/install/commit/worktree/security/provider/skill changes.

## Resume

1. Read CURRENT/registry and exact candidate SPEC/functions; do not reopen B01–B07.
2. Record explicit user decision for VW-R01-P1 UI/functions or revise in a new
   revision. Viewing/testing is not approval. Do not replay author/prepare scripts.
3. After approval freeze/select exact bytes, plan qualified selection queries,
   real overlays/camera/gestures/model-space Measure with producer availability.
4. Implement bounded supported Part/Result/empty/stale/context behavior; then
   build and capture actual final Qt at same fixture/client1366×768/DPR1, inspect
   against selected approved images. Numerical/engine/native acceptance separate.

QT-W01 remains bounded, QT-G10 OPEN. Fonts/equivalent icons ACCEPTED_COSMETIC;
missing controls/clipping/layout/workflow errors still require correction.
