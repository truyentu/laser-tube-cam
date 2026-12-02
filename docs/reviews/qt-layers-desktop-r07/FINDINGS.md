# Qt Settings/Layers desktop QA — r07

**Final binary behavior QA completed for the recorded scope.** Executable SHA256
`18dc5f97c50dca2131766769e7b53b1af779c7aa3b5b1f12008e4cbb25582822`;
Debug/Machine OFF. No product source edits after final build.

[All41 actual PNGs](REVIEW.html) · [Hashes/actions](EVIDENCE.json) ·
[Five final R02/Qt pairs](../qt-layers-raster-r01/REVIEW.html).

## Observed on the final executable

| Branch | Actual result |
| --- | --- |
| Editor validation | Name focused/selected/emptied; invalid Apply keeps modal open and displays error; Cancel discards draft. Reopen shows original Layer2 name. |
| Protected Engrave | L8 retains protected intent and no-pierce state. Disabled intent click creates no popup/state change; images09/10 have identical SHA256. Editor Cancel closes. |
| Import | Existing host-readable137-byte QA triangle imported as one contourL1; Craft0. Fixture hash is pinned in manifest. |
| Selected | Zero selected:0matching/0changing/BeforeNone; Apply disabled. |
| All / catalogue | All current-part contours:1matching/0changing/BeforeL1. Target popup contains8layers. |
| Pending Cancel | SelectL2:1matching/1changing/BeforeL1; Apply enabled. Cancel leaves main contourL1/Craft0. Reopen confirms original state. |
| Apply | All→L2→Apply changes main contourL1→L2 and Craft0→1. |
| Reopen / no-op | Reopen All reads BeforeL2. Same targetL2 gives1matching/0changing and disabledApply. Click disabled Apply leaves images41/42 identical, SHA25624887225b51acc574ce0c0dba780925b2e92df47f9d034aea0b3236b9f451b08. |
| Final Cancel | Main retains contourL2/Craft1 after Cancel. No solver/results or preview generated. |

41 actual PNGs and34 guarded GDI action receipts. All successful PNGs were opened
across this ongoing QA run; the resumed final section32–43 was observed afresh.
Counts include menus/import/reopen and are not independent scenarios. Native
Computer Use complemented GDI for literal text/key/focus attempts; those are not
counted as guarded GDI receipts. Source snapshots/receipts remain unchanged.

## Retained failures and recovery

- **After-image15 does not exist.** Literal filename entry had not produced
  verified visible text before Open was clicked. The after-title capture failed;
  input had already occurred. Fresh observation was taken; the click was not
  blindly replayed. This was an automation sequence error, not an import failure.
- Native modal was not separately returned. UIA set_value reported not settable,
  indexed click reported unavailable coordinate geometry, and Alt+n did not
  establish a natively verified edit focus. No helper/security changes were made
  and no fake modal Window was constructed.
- Recovery used mouse navigation in the observed Open dialog: Quick access
  qt-layers-desktop-r01→triangle-host-readable→Open, verified in images18–21.
  Native activation had restored main1296×703; observed maximize22 restored desktop
  presentation. It does not prove normalized client1366×768.
- **After-image23 does not exist.** Process popup109×28 was below capture guard32px.
  The guard was retained. Fresh main capture24 pinned the popup; guarded popup-click
  opened Assign25. Both failed action receipts remain in the inventory.
- Desktop screenshots can include cursor/glow from the input integration. They
  are not product pixels and are not used for exact normalized raster comparisons.

Native screenshot timeout remains **NOT_FIXED**. Pillow/GDI capture/input works;
no Windows/UAC/security changes were used to obtain that result.

## Final state and limits

Last observed image43-final-main: **2026-11-11T17:06:00.607988+07:00**.
App `laser_asking *`, dirty agent-created QA triangle, one checked part/demand1,
one contourL2, zero selected, active viewL1, Craft1, zero results; stopped/no preview
data/no modal/job. Left running. **No input after43.** Fresh list/capture/view
before any next input; do not reuse HWND/PID/snapshot/coordinates or relink while open.

Desktop scope is the editor branches above and one-contour Assign path.
Positive selected/filter/stale/locked/context branches have separate meaningful
LayerUi/LayerAssign/ProjectLayers/PipelineState tests and normalized captures;
this run does not claim newly observed desktop coverage for those branches.
57/57 relevant post-build CTests passed. Actual generated result/stale presentation,
same-context full-workspace fidelity, runtimeDPR2, engine, Save/Open/persistence,
export and hardware remain separate gates. No user design/implementation approval
is created by this QA evidence. No agents, commit/worktree, deletion/move/cleanup,
approved/prepared-byte changes or global/provider/credential changes.
