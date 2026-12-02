# Checkpoint — Part correction E1 / PC-10-G01

Updated:2026-11-18, Asia/Bangkok. **MEASURED_NATIVE / RECORDED_BOUNDED**.
User request: fresh fixture, four original corners, one selected H-wide Replace
at0.201, actual line endpoints/length/centerline, Undo and behavior-card evidence.
[Native report](../part-correction/native-evidence/PC-10-length-centerline-20261118.md) →
[card](../part-correction/behavior-survey/PC-10-replace-as-line.md) →
[matrix](../part-correction/behavior-survey/FUNCTION-MATRIX.md).

## Recorded

- Fresh original STEP/X recognizes80×80/R0/t2/L200; all checks OFF. BEFORE
  A(280.1,120), B(279.9,120), C(279.9,130), D(280.1,130) mm: widths0.2, long side10.
- H-wide alone selected; dialog already0.201. Confirm **once** at16:54:25;
  actual native2D line(280,120)→(280,130), Length10/ΔX0/ΔY10. Same reference
  before/after(0,0)→(320,200), Length377.3592. Centerline and length retention
  OBSERVED on this fixture at displayed precision; no universal/kernel claim.
- Native object snap: vertices tooltip node; open-line start endpoint. Object
  snap ON, endpoint/midpoint/node/intersection checked, nearest OFF, distance8.
  Inspected/Cancelled unchanged; not Endpoint-only mode. Numeric readback,
  not raster/nominal dimensions, supplies the result.
- One UndoReplace16:57:26; closed rectangle and all four coordinates recovered
  in2D. Then one Undo new Add from file17:00:52 removes only this run's scratch.
  No Redo/second Replace/Save/Export. Next Undo older **Add standard part: STOP**.
- 60 raw app PNGs plus manual58 text/full PNG opened. 46 guarded receipts,
  44 after-images;12 native view-only scroll calls. DOC-QA checks raw/source
  hashes, numeric logs, links/cursors and2330 protected files unchanged.

## Tool and recovery boundary

Native screenshots remain UNVERIFIED from earlier bounded recovery, not retried.
Native AX/list/scroll and existing app-scoped fallback worked.08 Adsorption click
sent but expected-title after-capture failed; fresh actual-title09 recovered,
Cancel10.39 second-end click refused before input due foreground/hit guard;
fresh41 followed by adjacent endpoint pick42. No replay/second conversion/helper
or security edit. Raw receipts retained; detailed qualifications in report.

## Final actual app observation

Final61 at **18-Nov17:01:16.728+07:00**, hash
`993C153165852DD8702AE8F7C767A93292E87C220EC02EA49B52850B1BB82D42`;
TubeKit22932/main528096, exeC:/RayToolSoftWare/TubeKit/TubeKit.exe,
bounds[2,42,1366,768]/PNG1364×726. R5 current/end1+2/no dotted selection;
two older unsaved R0/R5 Parts/checks OFF/no results/modal/menu/2D/pending mode.
No input after cleanup60;61 read-only. User R51 PID22856 untouched/retained.
No agent GUI process, launch or app close. Both user apps retained for continued
survey/unsaved work. Width0.201 and adsorption settings unchanged. Wizard
80/80/R5/L200/t2/bothZ0 inherited, not reopened.

## Scope and resume

No production source edit, build/test, LaserTubeCam QA or hardware operation.
Qt-G07/missing producers unchanged; Part correction target NOT_REVIEWED per
[APPROVALS](../APPROVALS.md). General tolerance/orientation/shape, direction,
metadata/CAM/internal topology/Redo/persistence OPEN. G01 is a bounded behavior
record, not native parity or implementation acceptance.

1. Read CURRENT/latest statuses/card/report and [DOC-QA](../../debug_output/pc10-g01-geometry-20261118/DOC-QA.json).
2. **Proposed next only:** prepare bounded PC-12 unchecked-All protocol with
   qualified collisions/positive controls; native execution has not started.
3. Before future app input, inspect actual tools and fresh inventory/capture/view;
   never reuse old coordinates/handles or Undo older history.
4. Preserve approved/prepared/source/manual/raw bytes. No automatic algorithm/
   OCCT/TDD/code phase. PC-05 routing/PC-06+13 modifier/PC-12-G05 remain OPEN.
