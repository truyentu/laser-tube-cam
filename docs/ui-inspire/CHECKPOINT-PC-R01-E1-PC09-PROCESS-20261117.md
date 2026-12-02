# Checkpoint — PC-R01-E1-PC09 preassigned-process loss / remap

Updated:2026-11-17, Asia/Bangkok. Scope: Part correction only, E1 behavior.
User request: “tiếp theo: PC-09 — process cũ bị mất hay được remap sau Split”.

## Result

[Native evidence](../part-correction/native-evidence/PC-09-split-long-hole-process-20261117.md)
and [behavior card](../part-correction/behavior-survey/PC-09-split-long-hole.md).

Recognized80×80/R0/t2/L200; H135 yellow, both holes with submitted Line90°/3 mm
Lead/Lead-out and manually placed2 mm Microjoints. H135 selected, H145 control;
Equal40/tolerance0.01, current/selected only. Split removes H135's visible gap
and previous Lead/start geometry and makes all four new paths green. H145
retains visible Lead/gap. One Undo restores original process effects/yellow;
Redo repeats reset. Cleanup Set lead Undo independently verifies the original
Lead/start displacement was real. Internal layer IDs, per-field remap/storage,
all other processes, Result/CAM and persistence remain OPEN. This bounded
slice is recorded; PC-09 and E1 remain PARTIAL/active.

## Evidence / tool boundary

- Raw `debug_output/pc09-process-20261117/`:48 native PNG/sidecars,3 derived
  crops,45 receipts (44 after-captures; inherited12 sent-input/after-capture
  occlusion failure preserved, no13 PNG). Continuation24–48 opened.
- [DOC-QA-r02](../../debug_output/pc09-process-20261117/DOC-QA-r02.json) pins
  selected inspected images, hashes, receipts, identity and local links.
- Native capture timeout after one retry and one reset/fresh attempt:
  UNVERIFIED. Authorized exact-app fallback worked. No security/provider changes.
- Manual physical/printed57–58 text/full PNGs reopened; PDF SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- STEP SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.

## Final app / process state — do not replay cleanup

Undo36 Split;37/38 two Manual microjoints;39 Set lead;40 Set layer;
41 Add from file. Stop Undo: older Contour vector edit is next.
Rendering mode on / processing-path display off / Highlight lead off restored
at42–47. Final48: original Circle D100 Result, L302/X1, second Result row active,
scratch absent, no modal. Captured2026-11-17 13:52:19 Asia/Bangkok, SHA256
`C5F22C36D848DDB5307229D8932F52D84A2CB1EA0EE4523A9F4C4F18B7FA49A0`;
no later input. Visible restoration, not history/parameter/disk equality.
Lead cutoff checkbox was unchecked for this experiment; its future-form memory
was not rechecked. No Save/Export or CAM/Result recomputation.

TubeKit19852/main134390 and untouched LaserTubeCam R51 PID22856 retained,
user-owned/open for ongoing surveys. No new GUI process. Fresh inventory and
capture/view required before any next input; historical HWNDs/frames are not
input authority. No production source/build/test/LaserTubeCam QA or Qt capability
upgrade; approved/prepared bytes and registry unchanged.

## Resume

1. Read latest status/CURRENT and this evidence; do not repeat cleanup.
2. Fresh inventory/capture/view, reuse suitable user instance.
3. Keep observed process loss separate from internal IDs/per-field mapping.
4. Recommended next bounded E1: PC-09 application scopes (current / Part list /
   Nest list), not started. Complete outer geometry, CAM and disk stay OPEN.
5. No algorithm/OCCT/producer/TDD phase change is authorized by this checkpoint.
