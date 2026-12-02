# Checkpoint — PC-R01-E1-PC09 C-edge / coordinate behavior

Updated: 2026-11-17, Asia/Bangkok. Scope: Part correction only, E1 behavior
survey. User steering: “Bước kế tiếp đã chốt: PC-09 C-edge/coordinate behavior”.

## Result and interpretation

[Native evidence](../part-correction/native-evidence/PC-09-split-long-hole-cedge-20261117.md)
and [behavior card](../part-correction/behavior-survey/PC-09-split-long-hole.md).

Recognized80×80/R0/t2/L200, H135 selected, Equal40 and **actual tolerance0.01**
(not the prior Equal-ratio run's0.10). Four independent portions3–6. In developed
selection,3/4/5 each show three C/U sides; terminal6 shows **four sides**,
including its lower divider. Divider ownership by selection:
Y73.75→4,107.5→5,141.25→6. Enlarged crop60 corrects an initial working
interpretation that incorrectly made all four paths C-shaped/last divider→5.

Native snapped endpoints: (125,73.75), (115,73.75), (125,107.5),
(125,141.25), (115,141.25). Width10 and one internal pitch33.75 are measured;
the other internal pitch is33.75 by coordinate subtraction. Complete outer
spans40…175 are source-consistent but not fully snapped in native2D. Main3D
readbacks haveZ−40 and axialY; local `X2D=120−X3D` is INFERRED, not a global
frame rule. Route from markers/arrows is INFERRED; internal topology/closed
flag and actual CAM no-repeat are OPEN.

## Evidence and transport

- Raw: `debug_output/pc09-cedge-20261117/`;58 native PNG/sidecars,54 receipts.
  49 receipts have after-captures; four sent-input after-capture failures and
  one point-outside refusal are retained. Selected inspected images/hash audit:
  [DOC-QA-r01](../../debug_output/pc09-cedge-20261117/DOC-QA-r01.json).
- Native screenshot timeout after bounded recovery remains UNVERIFIED;
  authorized exact-app foreground Pillow fallback worked. Fresh inventory/
  capture followed failures without blind replay. Derived crops59/60 are not
  native captures. Other DPI/occlusion/minimized cases remain unverified.
- Manual physical/printed57–58 text and full images opened again; PDF SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- Source/open-copy STEP SHA256
  `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.

## Final app and process state

- Titlebar Close exits the read-only2D inspection at56; no geometry edit,
  Save or Complete submission. Side-X at53 had left editor open;55 verified
  that before titlebar Close. No replay of the uncertain outcome.
- Undo57 removes one split, Undo58 removes one scratch import. Original
  Circle D100 Result, L302/X1, second Result row active, scratch absent.
- Final58 captured at2026-11-17 12:55:20 Asia/Bangkok; SHA256
  `224B960519AEFCCB10286662FC8CF4018CC3AE0006F8D5115522D55850A1A275`.
  No later input. Tooltip names older Contour vector edit; do not Undo further.
- Inventory confirms TubeKit19852/main134390 remains open without2D modal,
  and existing LaserTubeCam R51 PID22856 remains untouched. No new GUI process
  launched; existing user instances kept for ongoing authorized surveys.
- Visible session restoration only; log/history/parameter memory/disk equality
  not claimed. No Save/Export or production source/build/test/LaserTubeCam QA.

## Capability / approval

No Qt capability upgrade or producer implementation. Behavior QA is partial
TubeKit evidence, separate from engine acceptance. Registry/approved/prepared
packages unchanged; [APPROVALS](../APPROVALS.md) remains the approval authority.
[Qt capability status](../QT_CAPABILITY_STATUS.md) records no upgrade.

## Resume

1. Read current status, this checkpoint and evidence; do not replay Undo cleanup.
2. Fresh inventory/capture/view before input; old handles/frames are not authority.
3. Preserve corrected three-C-plus-terminal-four-side finding. Keep exact outer
   spans/global frame/internal representation/CAM no-repeat OPEN.
4. Recommended next bounded behavior survey: PC-09 preassigned-process loss/
   remap; not started or automatically treated as producer authorization.
5. E1 stays active. Algorithm/OCCT/producer/TDD remains a later separate phase.
