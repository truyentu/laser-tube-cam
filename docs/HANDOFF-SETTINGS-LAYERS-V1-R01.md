# Settings/Layers V1 — SL-R01-P1 review handoff

**Superseding checkpoint 2026-11-10 23:43:** user báo visual drift; [audit](reviews/ui-fidelity/2026-11-10-R01/AUDIT.md) xác nhận R01 thay shell ngoài scope. **R01 REQUIRES REVISION, chưa approve/freeze; không dùng làm chuẩn Qt.** [Fidelity gate](ui-inspire/UI-FIDELITY.md) bắt buộc; next R02 kế thừa B07. Đã launch pre-existing Qt, capture2lần timeout, không usable Qt image/input/build; main+console được để lại. Historical QA/hashes dưới đây giữ nguyên, không thay visual PASS. Qt binding plan04 đã thêm gate nên original19input pins có intentional doc drift, không regenerate historical hashes.

Updated 2026-11-10 23:28 Asia/Bangkok. User “ok,đồng ý,bắt đầu” authorized HTML authoring/QA/review. **REVIEW_READY / NOT_REVIEWED / UPGRADE_IMPLEMENTATION_NOT_STARTED**. No agents. Nâng cấp chính project Qt hiện có sau exact design review và implementation trace; UI cũ không tự là workflow authority.

## Exact review

- [Entry](../OPEN-REVIEW.html), [source↔draft viewer](drafts/tubekit/settings-layers-v1/review/SL-R01-P1/REVIEW.html?variant=SL-editor), [interactive](drafts/tubekit/settings-layers-v1/review/SL-R01-P1/prototype.html?state=editor).
- Screen `TK-LAYERS-008`, candidate `TK-LAYERS-008-SL-R01-P1`, English 1366×768, 17 states/4 functions SL-01…SL-04. [Exact SPEC](drafts/tubekit/settings-layers-v1/review/SL-R01-P1/SPEC.md), [functions](drafts/tubekit/settings-layers-v1/review/SL-R01-P1/FUNCTIONS.json), [snapshot](drafts/tubekit/settings-layers-v1/review/SL-R01-P1/REVIEW_SNAPSHOT.json).
- 111 pinned artifacts + manifest; manifest SHA256 `d10398cc4a19699990867973411fb058128e835a743e15e151317696a3aa0d52`. Prepared bytes immutable; changes need new revision/package.
- User chose eight fixed layers only; new UI/functions remain NOT_REVIEWED. [Registry](APPROVALS.md) still selects nine prior baselines, B07 APPROVED. No decision/freeze/registry edits in this task.

Review four parts: Project layers staged editor with protected L1/L8; explicit selected/all-current-part Assign and counts; optional preview suggestions mm/min/W/ms; dirty/stale/import/snapshot boundaries. Swatches remain view-only. Whole-contour V1, eight versus B07 ten swatches and conservative suggestions staleness are intentional target deltas. Source context is distinguished from proposed target behavior in every variant.

## Evidence and verification

Mutable authoring: `docs/drafts/tubekit/settings-layers-v1/R01/`. [Authoring QA](drafts/tubekit/settings-layers-v1/R01/FINAL-QA.md), [summary](drafts/tubekit/settings-layers-v1/R01/QA-SUMMARY.json), [fresh final integrity](drafts/tubekit/settings-layers-v1/R01/FINAL-PACKAGE-VERIFICATION.json).

48 model tests PASS after missing-implementation RED. 24 unique browser scenario groups SL-A01…A24 / 318 actions PASS: scenarios-r01 selected except A08 replaced by scenarios-r02. 13 actual pointer/keyboard/focus checks in input-r02 PASS, including SVG pointer and Escape/focus traps. 17 final state PNGs opened individually: screens-r02 except stale/import from screens-r03. No whole-page overflow/broken images/errors in selected state captures; bounded editor scroll in intent/error states keeps footer/counts visible.

After prepare, six captures were opened individually: package-r01 editor/assign/stale (1366×768), final-package viewer (1600×1000, 13 actions), entry (1366×900, 3), assign-action (1366×768, 12). These 28 additional package/entry actions are not extra scenario coverage. Viewer/entry are scrollable review documents. Actual pointer-keyboard capture was also opened. Raw sidecars retain `model_visual_inspection: NOT_RECORDED`; viewing attestations are separate here and in summary, not backfilled into raw capture evidence.

Source reinspection: six existing images, manual text+images physical/printed 13/55/56, historical native Settings04/Layer config09, selected B07 target layer image. No new native observation/input. [Source dossier](ui-reference/tubekit/settings-layers-v1-source/SOURCE-STUDY.md) retains OBSERVED/MANUAL/PROPOSED/OPEN. Original contract SPEC/JSON, source99 artifacts and input19 pins preserved. Prepare verified registry/protected3490 files/31 prior prepared snapshots and selected baselines9/1321; fresh final verifier checks these again.

Failures retained: task-scoped process permission resolved sandbox Chrome GPU access, Chrome sandbox unchanged; DOM helper could not click SVG, corrected A08 uses Select all/Deselect with actual SVG pointer checked separately. Disk exhaustion resolved through lossless NTFS compression of this task's newly created browser profiles; no delete/move. Input-r01 checks passed but cleanup timed out, runner corrected and input-r02 fully PASS. No auto-review rejection or jobs pending. Avoid unnecessary browser runs due low free disk.

Repeatable checks from project root, Node at `C:/Program Files/nodejs/node.exe`:

```powershell
& 'C:/Program Files/nodejs/node.exe' tools/verify-settings-layers-v1.mjs
& 'C:/Program Files/nodejs/node.exe' --test docs/drafts/tubekit/settings-layers-v1/R01/model.test.cjs
& 'C:/Program Files/nodejs/node.exe' docs/skills/inspire/scripts/inspire.mjs verify --project .
```

Verifier is read-only by default. Its optional `--report <new-project-path>` writes a new report with exclusive-create; never overwrite historical reports. Do not rerun one-shot prepare/publish scripts. Capture scripts use new unique attempt directories. Entry backups remain in R01. No product build/tests were needed for HTML/docs changes; no `src/` edits, Qt/CAM/real I/O acceptance, commit or hardware operation.

## Native app and remaining gates

Last observed [frame28](../debug_output/settings-layers-v1-live-r01/28-final-result.png)/[sidecar](../debug_output/settings-layers-v1-live-r01/28-final-result.png.json), 2026-11-10 22:07:09 Asia/Bangkok: EmpowerTubekit stopped/no modal. Current result2parts/span202/stock6000/remnant5798/util3.367%; earlier locked1part/remnant5900/util1.667%; CircleD100/t2/L100 demand3; result checks unchecked, library checked. No input after28. Preserve B06 Documents export per [desktop guide](../tools/TUBEKIT_DESKTOP.md).

Future native input requires current tool capability check and fresh list/capture/view; no reuse handles/coordinates/snapshot. Previous native capture FrameArrived timeout used authorized exact-app Win32/Pillow fallback, 120s/single-attempt guards. No helper/global/provider/security/UAC changes. Historical permission does not establish new-session tool availability.

OPEN: native selected-contour mapping/cardinality/metadata/recipe editor/changed-value rollback/persistence/build match; real engine W versus legacy W/% adapter and capabilities; G0 envelope/version/assets and ADR-002 normal/arc production gates. Fixtures simulate neither real solver nor disk codec. In-tab snapshot is not LTCP. No new research service/NotebookLM operation.

## Resume

1. Read START-HERE → registry/latest status → CURRENT → this handoff and exact candidate SPEC/functions.
2. Present/review SL-R01-P1; do not infer approval from authoring authorization or QA. For requested changes create a new revision. On explicit exact approval, record decision/freeze/registry/verify under runbook.
3. Then Task4 in [active brief](plan-tubekit-settings-layers-v1.md): trace into document model, explicit stages, I/O and Qt plans. Audit existing Qt delta before implementation; preserve useful existing work. Source gaps remain explicit, product gates separate.
4. Reports follow stable Parts/Nest/Results data; advanced authoring/Craft follows verified basic workflow under [roadmap](ROADMAP-tubekit-cam-delivery.md).
