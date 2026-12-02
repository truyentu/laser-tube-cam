# Qt native capture timeout investigation

2026-11-11, Asia/Bangkok. User requested diagnosis of the Computer Use timeout.
No product source/build/approved-package change; no new app launch or document input.

## Findings

The failure is reproducible in the screenshot branch of `@oai/sky.get_window_state`.
The running Qt main window is selectable, accepts foreground activation and returns
an accessibility tree. Screenshot requests on that same window time out. This
isolates the failing operation, but does not prove the lower-level cause is a Qt
bug, GPU driver issue, Windows.Graphics.Capture failure or helper-channel problem.

The previous handoff selected the window whose title was the executable path
(returned id5769950), rather than the Qt main title `laser_asking` (id1379178).
That selection error is confirmed by the retained tool calls. It is not the sole
cause: fresh captures of the actual Qt main window also fail in this investigation.
Do not reuse these historical IDs; select a fresh returned window by exact app and
main title, and require a unique match before acting.

| Check | Result |
|---|---|
| Fresh window inventory | Main `laser_asking` plus executable-title startup/console window returned |
| Correct Qt main, screenshot only | `window capture timed out: timed out waiting on channel`,6027ms |
| Fresh main selection, activate then screenshot | Activation returned; same capture error,6471ms total |
| Same Qt main, accessibility only | Returned tree/title/focus in453ms |
| Process observation |27156main and22640startup both reported Responding; this alone does not prove rendered pixels |
| Explorer comparison | `Computer Use app approval timed out`,300074ms; no screenshot test executed, so it cannot establish a global capture failure |
| WMI process query | `Get-CimInstance` denied, HRESULT0x80041003; no usable process metadata from WMI |
| Historical older Qt binary | Same native capture error recorded before the Layers implementation; see historical audit below |
| App-owned Qt screenshots | Prior selected r08captures succeeded via QWidget/OCCT rendering; a different route, not a native desktop capture fix |

## Interpretation and limits

- Confirmed: failure at native screenshot retrieval; window enumeration, activation
  and accessibility work. The foreground test did not resolve it.
- Confirmed: previous console/startup selection was wrong. Correct main-window
  selection is necessary, but did not repair this screenshot failure.
- Unproven: whether the screenshot helper receives no frame, loses a channel
  response, or hits another Windows capture/driver condition. The supported public
  API returned no finer diagnostic in these checks.
- Separate failures: Explorer app-approval timeout, WMI Access denied and the prior
  duplicate-process stop denial. None proves the cause of the Qt screenshot timeout.
- No root-cause product fix is claimed. Increasing the outer JavaScript timeout
  would not by itself explain the repeatable roughly6second inner capture error.

No UAC/security/provider/helper configuration changes, no helper executable search,
no elevation, no process termination in this investigation, no agents, file cleanup
or hardware/TubeKit input. Explorer received no navigation/input. The WMI query was
slow and denied; do not repeat it as a routine probe. No usable native PNG was produced.

## Next diagnostic boundary

Further attribution needs supported capture-helper diagnostics or a permitted
comparison screenshot from another app. The Explorer approval timeout leaves that
comparison unresolved; do not label this a system-wide WGC failure. Existing
app-owned capture remains the verified route for the requested Qt visual review,
with its recorded native-frame/occlusion limits. Do not change production Qt or
security settings merely to experiment with an unproven cause.

Evidence: [structured results](EVIDENCE.json),
[previous launch receipt](../../../debug_output/qt-workspace-r02/LAYERS-NORMAL-LAUNCH-r01.json),
[older-binary audit](../ui-fidelity/2026-11-10-R01/AUDIT.md),
[Qt r08capture findings](../qt-layers-v1-r01/FINDINGS.md).

## Recheck after user reload of VS Code

2026-11-11 03:20:36 Asia/Bangkok. Fresh inventory and exact actual Qt main selection;
screenshot failed5646ms, then fresh selection and one retry failed5639ms with the same
channel timeout. Accessibility-only returned in669ms. No new launch, app input,
product/build/security changes or usable native screenshot. Reload did not resolve
the capture failure. [Recheck receipt](RELOAD-CHECK-r02.json).

## Recheck after Windows reboot

2026-11-11 03:37:26 Asia/Bangkok. Computer Use package26.1103.60933; reset only
the ephemeral JavaScript session and initialized the documented API. No Qt window
initially, so launched the existing r02executable once. Fresh actual main selection
returned `FrameArrived timed out: timed out waiting on channel` in2768ms. Fresh
selection+foreground retry returned the generic window capture timeout in6032ms.
Accessibility returned338ms. No usable native PNG. FrameArrived identifies a frame
wait failure more specifically, but does not establish why a frame was not delivered.
No document input/source/build/security change or termination. App left running.
Pre-reboot process/window IDs are historical. [Reboot receipt](REBOOT-CHECK-r03.json).

## Cross-app diagnosis and historical route comparison — r04

2026-11-11 03:50 Asia/Bangkok. [Cause analysis](CAUSE-ANALYSIS-r04.md) and
[structured results](CROSS-APP-CHECK-r04.json). A permitted Calculator control now
actually ran: screenshots failed6391ms/5472ms; accessibility returned465ms, result0.
This supersedes the earlier unresolved comparison-app boundary. Failure is not
specific to Qt/Layers. Calculator was launched once and left running with no input.

Earlier successful TubeKit images explicitly used Pillow/GDI fallback; the native
path was already recorded NOT_FIXED in B01/B07. Existing Qt images used app-owned
QWidget/OCCT capture. Native screenshot retrieval across apps is the observed
failure. Upstream Windows10 reports match; callback/bitmap-conversion deadlock is
a candidate mechanism, not locally proven. No supported fixed version was identified
in the opened reports; the closed issue was a duplicate, not evidence of repair.
CaptureService is running. Driver age alone is not causal evidence. Native capture
remains NOT_FIXED; no source/build/security changes, external report or pending job.
