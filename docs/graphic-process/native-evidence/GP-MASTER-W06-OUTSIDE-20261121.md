# GP master W06 — Outside-plate on native Angle/U steel

2026-11-21, Asia/Bangkok. **CORE_RECORDED_BOUNDED / HISTORY_RETURN_GATE_OPEN**.
Full GP survey remains PARTIAL. W06's positive/eligibility questions have bounded
native results; the history discrepancy is explicitly registered under W27.

## Source and environment

MANUAL: §2.3.2, physical/printed37, [text](../behavior-survey/manual/TK-MANUAL-pdf-037.txt)
read and [full image](../behavior-survey/manual/TK-MANUAL-pdf-037.png) opened in this
continuation. Outside-in cuts from outside the plate without piercing; Angle/Channel
are examples. The manual image depicts separate face paths, not an arbitrary closed hole.

OBSERVED: existing TubeKit PID23776/main8064638, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`; foreground main rect[20,0,1384,726],
Pillow1364×726. Native capture initial/retry/reset-fresh each timed out; native
capture UNVERIFIED. Existing scoped helper and native AX/set_value worked, unchanged.
Draw part rect[-8,-8,1374,736] is separately captured; client/DPI/monitor mapping
remains unverified. Existing LaserTubeCamR51 PID22856 untouched; no GUI process
launched/closed. Draw is an owned window in the existing TubeKit process.

Fresh001 matches the preceding [W04b/W05 boundary059](GP-MASTER-W04B-W05-20261121.md):
capsule current, no Lead edit/modal/Measure/selection, four sources/checksOFF,
Result1 two placements. CURRENT176 was stale and no historical action was replayed.

## Fixture qualification and workflow

[F07 native fixtures](../fixtures/GP-MASTER-native-angle-channel.md) were created
through Add → Draw part → Main tube → Angle steel/U steel → Apply → Confirm.
Standard part was inspected first: only Circle/Square/Rectangle/Ellipse/Stadium
visible (003); Cancel004. No Angle/Channel there. Draw's visible menu008/048
provides both profiles. No Break operation was used or assumed necessary.

- Angle: native parameters W50/H50/t5/L100mm (009); confirmed011, native header
  recognizes Angle steel. End1 comprises visible branches1_1/1_2; end2 is control.
- U: W80/H40/t5/L100mm (049), confirmed051; header Left/Right height40;
  end1 comprises1_1/1_2/1_3; end2 control2_1/2_2/2_3.
- Drawing Confirm logs **Save**, then Complete, for each fixture. No explicit
  task Save As/Export was invoked; output path/bytes/disk round-trip were not
  established. Do not describe this run as having no native Save event.
- RenderingOFF, Path starting/SerialON; Highlight lead initiallyOFF, enabled020.
  Form examples are session values, not factory defaults.

## Results

Each command selected one end group by clicking one branch. Dotted selection
covered the entire end and its branch labels; checkbox in the library stayedOFF.
Outside dialogs contain one Lead length field and Confirm/Cancel, with description
"external lead of selected graphic"; no All/Cutoff/Hole controls in these dialogs.

| Case | OBSERVED | Frames in raw run |
|---|---|---|
| Angle end1 Outside-in10mm | Both start markers moved beyond prior endpoints along their face paths; end2 remains visually stable. Highlight shows cyan incoming portions |012–021 |
| Native free-start measurement | At new marker, native pick **(−25,0,35)mm**, U−90°. After Undo, original marker pick **(−25,0,28)mm** |023/028 |
| Attempt at junction length | Second pick at old marker location returned(−25,0,27.9518), interval7.0482mm. It is an interior curve pick, **not a snapped material junction and not measured lead length10mm** |024 |
| Undo Outside-in | Log names Introduced outside the plate; initial marker location returns |026/028 |
| Angle end1 Outside-out10mm | Visible pink extension from the inner/bend-side endpoint of branch1_1; start markers stay at baseline. End2 stable. Do not claim both branches changed |030–035 |
| Ordinary Lead control | Selected end1; Line-in90°/6mm/outN/A, Selected, cutoffON/holeOFF, section-positionOFF. Logs Set lead then Cancel; no visible ordinary lead mutation |040–045 |
| U end1 Outside-in10mm | All three start markers move outward along their face paths, including web1_3; end2 stays stable |052–055 |
| U Undo Outside-in | Three start markers return to prior positions |056 |
| U end1 Outside-out10mm | Web1_3 gets longer pink extension past its right/bend-side end. Other branches have no separately established new exit extension; end2 stable |057–060 |
| U Undo Outside-out | Pink web extension disappears |061 |

These are positive Outside-plate results on native authored open profiles. Earlier
imported-Angle/no-discernible-extension remains a different bounded context; it
does not prove a producer failure or a universal native-authoring prerequisite.
The apparent input10/newZ35 and input3/originalZ28 are consistent with a nominal
material edgeZ25, but Z25 was **not independently snapped**. No pixel-to-mm conversion,
exact10mm metrology or internal algorithm claim is made. W14 retains those metrics.

## History discrepancy — return gate

Angle Outside-out035 → Undo036 removes the extension. It also removes the tiny
exit mark that existed before this command. Redo037 logs **Redo: Out-lead of the
plate** but does not visibly restore the10mm extension; fresh settled038 confirms
the same image. Undo039 logs the same command and leaves the absent-exit state.
Do not label this a successful geometric Undo/Redo restoration. U Outside-out
similarly loses the prior short web exit mark on Undo061. Native data/cache versus
display persistence is unresolved; no source code conclusion follows.

Register `GP-02-OUTSIDE-HISTORY` under W27 preserves the discriminator: re-enter
this qualified context, check rendered/processing path and selected/unselected
state before diagnosing display versus process rollback. Do not redo blindly.

## Transport and evidence

Raw: [gp-master-w06-20261121](../../../debug_output/gp-master-w06-20261121/).
59 actual app PNGs (001–061 except006/014), all individually opened.54 fallback
receipts:52 after-capture successes +2 input-sent/after-capture failures. Both failed
captures targeted the main window after an owned dialog opened (Draw and Outside-in);
fresh inventory/dialog capture007/015 recovered without replaying the menu command.
Two successful native numeric changes to10, each visually captured017/033.
One JS binding error occurred before any numeric input; fresh AX observation
recovered it. No helper, security, product, algorithm or approved-package edits.
No product build/tests were run. Evidence QA is offline hash/link/accounting only.

## Boundary061 and next

U current, no selection/modal/Measure, Highlight leadON; RenderingOFF and
Path starting/SerialON. Six source parts total (original four + native Angle/U);
all checksOFF; existing Result1 two placements retained. No Outside operation
remains applied by the own-history ledger, **but initial tiny exit marks were
not restored**; do not claim exact fixture restoration. Own DrawU and DrawAngle
remain above capsuleImport/cornerImport/Auto nest/sourceAImport; preexisting
Manual microjoint is below the original boundary. Never Undo for cleanup.

W05 is DONE_BOUNDED by its prior report; W04 still IN_PROGRESS (Same accuracy,
cutoff Sort priority, discriminating Corner avoidance/ties). Continue W07 as the
next independent package; exact outside metrics W14 and history W27 remain OPEN.
TubeKit is retained for continuing the authorized survey; R51 remains untouched.
