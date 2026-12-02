# Checkpoint — PC-R01-E1 / PC-07 gap / Max distance

Updated:2026-11-17, Asia/Bangkok. User: tiếp PC-07 gap / Max distance behavior.
Scope: Part correction behavior survey; no algorithm/producer implementation.

[Native evidence](../part-correction/native-evidence/PC-07-merge-gap-max-distance-20261117.md) →
[behavior card](../part-correction/behavior-survey/PC-07-merge-connecting-line.md).

Native rectangular80×80/R0/t2/L200, two collinear lines made by Replace as
line from slots with **nominal axial gap5 mm**: Max4.9 gives no merge/Cancel;
Max5.0 and5.1 give one start and a visibly continuous line through the gap.
Whole-chain selection and one-step Undo/Redo observed. Inclusive nominal
boundary is INFERRED; exact native endpoints, epsilon, metric and non-collinear
gap construction remain OPEN. Cancel of an unconfirmed0.1 edit reopens5.1;
entry0.1/selected/checked restored by no-op Confirm.

51 PNGs opened/rehashed,42 guarded fallback receipts plus5 AX distance edits;
native screenshots UNVERIFIED after bounded recovery. Scratch merges,
Replace as line and import undone; final50 restores original Circle Result,
SHA256 `BBE26F05D49965BB370E6711170F813EBDC6DBE207EA7BBF2D1EA2F3EE909961`. No Save/Export or production
source/build/CTest/LaserTubeCam QA, Qt capability/approval/package change.
TubeKit19852 and untouched R51 PID22856 retained; no GUI launched/closed;
one successful headless DRAW fixture job exited. **Next E1: PC-08 recognized I-section successful branch** (proposed, not started).
Algorithms/producer design remain deferred.

## Last app and resume boundary

Final50 at UTC2026-11-16T19:02:59 (Bangkok17-Nov02:02:59),1364×726,
TubeKit19852/main134390/[6,0,1370,726]. Original Circle D100 Thickness2_Nest_Nest1,
D100/L302/X1, second Result row active, scratch absent, no modal/menu/edit mode.
No input after50. Do not Undo further: tooltip after import Undo named older
Contour vector edit. Logs/focus/history/import-axis preferences may differ;
exact memory/disk restoration not claimed. No Save/Export; STEP/TCL retained.
Native screenshot recovery exhausted; exact-app authorized fallback worked.
No failed fallback after-capture or replay. All51 PNGs opened;42 receipts;
five AX distance edits. Existing LaserTubeCam R51 PID22856/main43519580 untouched.
Both user apps retained; no GUI launch/close, no headless DRAW left running.

## Artifacts / authority

- Raw: `debug_output/part-correction-pc07-gap-r01/`; original sidecars/receipts
  preserved. [Index](../../debug_output/part-correction-pc07-gap-r01/EVIDENCE-INDEX.json).
- [Docs/evidence QA](../../debug_output/part-correction-pc07-gap-r01/DOC-QA-r03.json).
- Manual physical/printed55–56 text + full PNGs opened; PDF hash in evidence.
- [APPROVALS](../APPROVALS.md) remains approval authority; PC-R01 NOT_REVIEWED.
  [Qt status](../QT_CAPABILITY_STATUS.md) QT-G07 producers remain OPEN.
- Prior checkpoint: [PC-01 nonzero-R](CHECKPOINT-PC-R01-E1-PC01-NONZERO-20261117.md).

## Resume

1. Read current PROJECT_STATUS/QT_CAPABILITY_STATUS/CURRENT and registry.
2. Fresh native inventory and fallback capture/view; never replay old handles,
   indexes or coordinates. Preserve original Result/user history.
3. Proposed next behavior slice: PC-08 recognized I-section success; inspect
   its existing card/fixture before preparing a controlled case.
4. Keep PC-07 native coordinates/metric/epsilon/non-collinear geometry, metadata
   and persistence OPEN. No transition to algorithm/producer/TDD without scope.

The one-shot `update_docs.py` must not be replayed. Verification is read-only
apart from new QA/index report files. No source/build/CTest/LaserTubeCam QA.
