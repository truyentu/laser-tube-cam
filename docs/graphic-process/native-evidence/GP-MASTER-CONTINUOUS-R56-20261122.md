# GP master continuous R56 — Batch starting point on a native R3 corner

22-Nov-2026. **RECORDED_BOUNDED; W04 and full GP-01 remain PARTIAL.**
Raw evidence: `debug_output/gp-master-continuous-r56-20261122/`.
TubeKit.exe PID30412, main HWND17238856; exact-app scoped Pillow/guarded input
and native AX used. Native capture inherited UNVERIFIED. No process restart.

## Sources and question

TubeKit manual physical/printed34 text read and full PNG opened. It defines
Near/Far relative to Y=0 and Batch starting point, but does not specify the
Corner avoidance construction. Manual SHA256 is pinned in the master plan.
Existing sourceC/F04 is `gp06-corner-manual-r0-20261119`, 80×80/R0/t2/L200.
R55 qualified reversible native R corner adjust3; R56 repeats that supporting
edit to place an end start on an actual rounded corner instead of a flat midpoint.
The finite hypothesis and its revision are recorded in HYPOTHESIS.md.

## OBSERVED

- 005 native R corner adjust3, 006 only end1 selected. 009 records initial form
  memory: Selected/accuracy0.1; cutoffOFF/Angle90, all cutoff criteria and
  avoidanceOFF; holeON/NearON/other criteriaOFF, both hole avoidance flagsON.
- 010–012 cutoffON/holeOFF/Angle45. Corner avoidance and Avoid vertices are
  disabled in Angle mode; they become available in Sort priority. This is an
  actual UI dependency, not a disabled LaserTubeCam implementation finding.
- Confirm013 changes end1 start; native Measure017 reads
  **(39.1213,0,39.1213), U-axis45°**, on the R3 corner.
- Sort priority/all three cutoff criteriaOFF/CornerOFF/Avoid verticesOFF,
  holeOFF: Confirm029 logs Batch set toolpath starting; marker remains on corner.
- 032–034 same settings with **only Corner avoidanceON**. No visible movement.
  Native Measure036 repeats **(39.1213,0,39.1213), U-axis45°**. The tooltip also
  shows start=end and interval0. This establishes no displacement in this
  all-criteriaOFF case; it does not establish that avoidance is ineffective when
  a priority criterion is active.
- 038 and039 Undo Batch twice; first retains apparent45° marker, second restores
  pre-Batch marker. Next tooltip is R corner adjust. Thus the three Batch
  submissions together retained **two** Undo units; Angle45 is one known change.
  Which individual Sort submission retained the other unit was not isolated.
  Do not label both OFF and ON as separate history units from command logs alone.
- 040 Undo R corner adjust restores native R0. 042–047 restore original Batch
  parameters; Confirm048 logs a Batch command, leaves geometry unchanged. Fresh
  AX button shows Undo Add from file / Can't Redo; no retained own unit remains.
  Older import is protected **DO_NOT_RUN**.

## Navigation and evidence limits

020/021 accidentally entered Manual starting mode; no geometry pick occurred;
Escape022 canceled. Additive selection023 was cleared024 and end1-only verified025.
No algorithm, nominal-radius equivalence, general priority tie-break or accuracy
rule follows from this case. Current run reopened manual34 and viewed031–048;
001–030 are inherited from the immediately preceding continuous intake.
Native AX document text includes stale/truncated historical log; fresh PNG logs
and actual toolbar button identity are the evidence for this boundary.

## Boundary048 and next

SourceC/current/R0; Results empty; no modal; own geometry/process edits0.
Batch form memory restored as009. Compensation0/extendedON was restored inR55.
Nest402+600/count1 still pending restoration to6000/count999 before final exit.
TubeKit30412 retained for continuous survey. No Save/Export/new CAD/product/helper/
algorithm/approved/security changes or product builds/tests.

Next finite discriminator: sourceC corner-crossing hole2, an active Near criterion,
Corner avoidanceOFF/ON with Avoid verticesOFF. Use a fresh full view and qualify
the target before acting. Other independent missing queue cases remain eligible.
