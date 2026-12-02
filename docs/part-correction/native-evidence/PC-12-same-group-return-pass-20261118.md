# PC-12-G08 — Current on two Parts in one group, return-pass

2026-11-18. **RECORDED_BOUNDED** for user-visible group effect.
This supersedes the scope blocker in the [earlier isolation attempt](PC-12-same-group-isolation-20261118.md).
Internal ownership/traversal remains OPEN. Exactly **one Auto**, at70.

## Manual and fixture

Manual physical/printed60 text and full PNG reopened in this resume:
[text](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-060.txt),
[image](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-060.png).
MANUAL: Current/All section groups, follow normally1mm, Deviation anticipates
swing near R corners. It does not specify vector storage per Part/group.
Edition/build match UNKNOWN. Manual SHA25625C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8.

Native scratch A90×50/R5/t2/L200 and B90×50/R5/t2/L240, both ends Z0, share
one visible header (Part type2 / Un-nested2 / Total count2 at23).
C100×50/R5/t2/L200/Z0 is a separate group. Two original unsaved R0/R5 retained.
All library/group checkboxes OFF throughout this protocol; no Results/nests.
HeadBC.BM03E.1002 / Follow1 / allowance1 / Deviation20 / Current at69.

## OBSERVED before Auto

- A drag14 → detector16 Interference → Confirm17 committed manualA.
  AddB23 shows B genuinely current by Width90/Length240.
- Highlight and active Part are distinct. In44/45 B is highlighted but viewport
  still Width100/Length200 (C). Native indexed thumbnail double-click timed out;
  recovery47 showed C still current. Text double-click48 switches to B240;
  Escape49 exits the name editor without typing. No rename command occurred.
- B editor53 and explicit fresh detector54 show A-like distortion/Interference.
  C activated58 shows default vector61 (also earlier39/40 No interference).
  This separates observed group contexts; a stale universal editor view alone
  does not explain the full C→B readback sequence.
- One plain C node drag62 → explicit detector63 Interference → Confirm64.
  The new C distortion is distinct from A/B. B highlighted65 still leaves C
  current;66 verifies B current90/50/Length240. B near end selected67.
- [Protocol adaptation](../../../debug_output/pc-remaining-branches-20261118-r01/PROTOCOL-ADAPTATION.md)
  was written before Auto: compare group-visible effects, not independent Part
  vector traversal. Maximum one Auto; no head/Deviation sweep.

## OBSERVED result and reversal

Raw evidence: [run directory](../../../debug_output/pc-remaining-branches-20261118-r01/).

| Context | Identity before readback | Fresh detector | Result |
|---|---|---|---|
| B, after Current70 | B90/50/L240 current66; selected near end67 | [73](../../../debug_output/pc-remaining-branches-20261118-r01/73-b-after-detect.png) | No interference; regular vector display |
| A, same group | A90/50/L200 current76; near end77 | [80](../../../debug_output/pc-remaining-branches-20261118-r01/80-a-after-detect.png) | No interference; regular vector display |
| C, other group | C100/50/L200 current83 | [87](../../../debug_output/pc-remaining-branches-20261118-r01/87-c-after-detect.png) | Interference; its distinct distortion remains |
| B, after one UndoAuto89 | Undo returns viewport to B240 | [92](../../../debug_output/pc-remaining-branches-20261118-r01/92-b-undo-detect.png) | Interference returns |
| A, after same Undo | A90/50/L200 current95 | [98](../../../debug_output/pc-remaining-branches-20261118-r01/98-a-undo-detect.png) | Interference returns |

70 logs Auto anti-collision + Complete. Undo89 logs Contour vector edit.
No second Auto or Redo. Post-Undo samples are visibly sparse, so no exact
vector-byte/point-count restoration claim. C was not redetected after Undo;
its post-Auto control87 is the bounded cross-group evidence.

**Bounded conclusion:** Current on B affects the vector state read through both
A and B in the same section group, despite A unchecked/unselected, while C's
collision in another group remains. One Undo reverses A/B collision results.
This is sufficient for this user-visible same-group scope question.

**INFERRED:** A/B may share section-vector configuration. **OPEN:** actual
object ownership, shared storage versus copied values, number of producer
invocations and whether Auto iterates individual Parts. This report does not
claim independent A/B vector objects. Selection variants, mixed failures,
nests/locks, general geometry/solver/metadata/CAM/disk remain OPEN.
Natural Deviation G05 is unaffected by this controlled manual-collision case.

## Cleanup, errors and final state

Readback dialogs canceled, not Confirmed. Undo89 Auto; then100 manualC,
101 AddC,102 AddB,103 manualA,104 AddA, each identified by native log.
Two original R0/R5 remain. **Next Undo is older Add standard part: DO NOT UNDO.**
Wizard107 had100/50/R5; native set_value108/109 restored80/80; Next110 verified
L200/t2/bothZ0, Back111 verified80/80/R5, Cancel112 returned main.
Auto remains Current/head1/1/20; no other preference edit in this resume.
No explicit project Save/Export, source geometry export, app launch/termination,
LaserTubeCam input/build/CTest/QA, producer/helper modification or hardware.

Native indexed click timeout46 had unknown input result; no blind replay.
First subsequent capture was occluded and refused; fresh inventory/activate47
recovered. Missing after-frames26/52/85 were sent-input capture failures,
recovered by fresh inventory/captures27/53/86, without command replay.52 used
the wrong expected dialog title, corrected from live list. No input was sent
through a guessed window. Native screenshots remain UNVERIFIED; native AX,
numeric/plain drag and authorized exact-app fallback worked.

Final [112](../../../debug_output/pc-remaining-branches-20261118-r01/112-final-workspace.png):
18-Nov20:47:42.021+07, SHA256
83091832DEC654B7311E6CFE3092F2FE5141595F81774E7AD9556B94098E08DB.
TubeKit22932/main528096, rect[2,42,1366,768], PNG1364×726, visible/not minimized;
R5 current, checks OFF, no dotted selection/Results/editor/menu/modal/mode.
No input after112. User TubeKit and untouched R51 PID22856 kept open; no agent
GUI processes created. DPI/client size not freshly measured separately.

Actual image inspection in this resume includes45/47–51/53–84/86–112 plus
critical inherited16/23/39/40/44 and manual60. Other inherited frames belong
to the continuous interrupted run, not new visual retests. QA inventory/hashes
are separate from viewed-image claims; sidecars remain unchanged.

[Doc/evidence QA](../../../debug_output/pc-remaining-branches-20261118-r01/DOC-QA.json):
107 raw PNG/sidecars,91 guarded receipts (88 immediate after-images, three
sent-input capture failures),14 historical reference hashes and109 local links
PASS.70 unique app PNGs actually reopened/viewed in this resume; remaining37
are inherited continuous-run evidence, not fresh visual retests.15 selected
approved baselines passed the read-only Inspire verifier. These checks do not
upgrade full branch completion, native screenshot reliability or Qt capability.
