# PC-11 — R0 positive control / R5 preparation

Date:2026-11-18, Asia/Bangkok. **APP_EXIT_OBSERVED / USER_HANDOFF_PENDING**.
Requested: selected-end R0 command once, result/grouping/Undo, then prepare matched
R5. **0 Quick set submissions; result/grouping/Undo NOT_RUN; R5 NOT_PREPARED.**

## Sources and scope

[R0 qualification](PC-11-R0-STEP-qualification-20261118.md) remains valid historical
classification evidence: fresh pc10-narrow-wide.step through X recognized
80×80/R0/t2/L200 mm. Source SHA256
`AB7D4B02D44840E47D48FE0B80AFF9ABCC804FC1E181C1E1ECFB9BFCED18F1E8`.
Manual physical/printed59 §8 text and full PNG reopened in this run: R0 rectangular
tube four-cut special path, no universal R>0 exclusion inferred. PDF hash
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
No target/producer/algorithm/source implementation or hardware action.

Raw run: [pc11-g01-r0-control-r5-prep-20261118](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/).

## Actual sequence

1. Fresh native/fallback inventory identified user TubeKit19852/main134390 and
   untouched LaserTubeCam R51 PID22856. Initial capture01 refused occlusion.
   Fresh native selection/activate then [02](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/02-r0-before-recovered.png)
   shows the retained new R0 import/current row7, checks OFF, end1/far4, no modal.
2. One guarded viewport click on near-end right edge (722,488) produced
   [03](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/03-r0-end-selected.png),
   **identical SHA256 to02**: no visible selected/dotted end. No command submitted.
   Do not call this a successful selection or replay the click.
3. Read-only refresh04 found0 visible matching windows. Fresh native inventory
   and process query confirmed **PID19852 no longer present**. Cause OPEN:
   app crash versus external/user close not established; no matching recent
   Windows Application1000/1001/1026 events were returned by the diagnostic query.
   The old session/scratch cannot be assumed still available; no Save was done.
4. One `sky.launch_app` recovery launched clean agent PID8912/main721350. Main
   capture05/06 refused occlusion, one native screenshot timed out. Fresh AX and
   inventory then located owned **Microsoft .NET Framework** dialog30804240.
5. [07](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/07-recovery-exception.png)
   shows `External component has thrown an exception`. Guarded Details click →
   [08](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/08-exception-details.png),
   fresh [09](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/09-before-clean-quit.png).
   [AX details](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/exception-accessibility.json):
   `System.Runtime.InteropServices.SEHException (0x80004005)` at
   `AnyCAD.Foundation.AnyCADPINVOKE.BaseApplication_InternalLoadResources`,
   `BaseApplication.InternalLoadResources`, `GlobalInstance.DoInitialize` during
   main OnLoad/renderer initialization. Assembly TubeKit2.0.0.53437. This diagnoses
   the recovery startup failure, **not the cause of old PID19852 exiting**.
6. Read-only [shortcut](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/shortcut-readonly.json)
   confirms Public Desktop TubeKit.lnk targets the installed exe with working
   directory `C:/RayToolSoftWare/TubeKit/`. Direct launch working directory was
   not measured; a cwd cause remains a hypothesis, not an established diagnosis.
7. One guarded Quit click was SENT. After10 capture failed because exception
   title disappeared; fresh AX found untitled `Confirm to close?`, clean app
   behind it, no part/result rows. Blank-title fallback11 found0 matching windows.
   CUA current AX: Tab moves No→Yes; Return closes. Fresh inventory eventually
   lost the modal/main and process query confirmed **PID8912 exited**. No kill.
   AX-only confirmation/keyboard recovery; no image of untitled confirmation.
   Explorer launcher route was not entered: binding existing This PC reported
   minimized. No Explorer input, file launch, settings or security change.
8. User handoff requested: open TubeKit using existing desktop shortcut, report
   workspace or startup error. Do not relaunch repeatedly or bypass resource,
   security or capture limits. No further mutation while waiting.

Five app PNGs02/03/07/08/09 actually opened; manual59 full PNG reopened.
Three guarded receipts (selection, Details, Quit); only two after-images.
Failed captures01/04/05/06/10/11 are not viewed images. One native timeout;
native screenshots UNVERIFIED. Fallback exception images worked; blank modal
and occluded main did not. No claim of native/geometry parity.

## Current boundary and resume

- User PID19852 exited unexpectedly; agent recovery PID8912 closed/verified.
  User R51 PID22856 retained untouched; no agent process to retain.
- Last original-scene PNG03 predates exit and is **not current app state**.
  Old R0 import is historical recognition evidence, no longer a live fixture claim.
- 0 PC-11 submissions/mutations/Undo/Redo; no R5 fixture created; no Save/Export,
  source/build/test/LaserTubeCam QA or hardware action. Qt/producers/approval
  unchanged; PC-11 E1_NATIVE_PARTIAL, target NOT_REVIEWED.
- After user launch: fresh inventory/capture/view; check actual recovered scene.
  If blank, import original STEP with X, verify80×80/R0/t2/L200 and checks OFF.
  Then select near end, verify selection, submit PC-11 once, record result/grouping
  and exact command Undo. Prepare R5 at80×80/t2/L200/Z0; record import/wizard and
  side-feature confounds. Do not assume history from an exited process or Undo
  older user operations. No automatic radius/profile sweep or algorithm/code.

[Checkpoint](../../ui-inspire/CHECKPOINT-PC-R01-E1-PC11-CONTROL-HANDOFF-20261118.md).
[DOC-QA](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/DOC-QA.json)
checks docs/evidence/protected bytes only, not native success.
