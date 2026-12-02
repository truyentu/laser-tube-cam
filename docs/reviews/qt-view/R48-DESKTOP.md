# R48 — final desktop verification

2026-11-15. Exact R48 SHA256
`6A9D670375E6C35680EC4EB315A864F51B653FB696814FBE5D38238ED5D26E4E`.
Existing guarded `qt_desktop.py --review-build r48` used Pillow/GDI. Native
`node_repl/@oai/sky` first/retry/one-reset failed with os error3 before inventory
or input; [native receipt](R48-NATIVE-CAPTURE.json). No security/provider change.

Prelaunch inventory retained user TubeKitPID19852 and R46PID16104. Each new owned
instance was needed for a distinct source/Result diagnostic and saved its own
editable real-controller fixture. No user app was reused, modified or closed.

| Owned fixture | Actual observations and inputs | Lifecycle |
| --- | --- | --- |
| Source PID15428, `debug_output/view-r48-desktop-b03-source` |14opened PNGs: select one actual cutoff, enabled Similar→2, Section on, two OCCT model points→177.855838194mm, readable tooltip/log, Measure re-entry clears old result, right-click Cancel | Clean serialized hash/revision retained; normal CloseMainWindow, process/window gone |
| Result PID10068, `debug_output/view-r48-desktop-b03-result` |5opened PNGs: real two-placement stock,4placed paths, Section315edges, Travel3links, layout caption below3-line summary, pick one occurrence contour, Travel toggle→0 | Clean serialized hash/revision retained; normal CloseMainWindow, process/window gone |

Source measurement: start `(0,17.1903562389,-0.9716316078)`, end
`(174.3813684083,-7.4462838427,23.8653065544)`mm. Signed delta
`(174.3813684083,-24.6366400815,24.8369381622)`mm; recorded Euclidean distance
agrees within2.85e-14mm. These are actual clicked surface points, not a claim that
the clicks snapped to the two axial endpoints or measured exactly200mm.

Source `13-restart.png` is a historical filename: that click changed ordinary
selection after completed Measure had exited. Actual restart is `14-new-measure.png`
(Measure button re-entry), followed by `15-cancel.png`. The log keeps the completed
measurement after Cancel, while the transient prompt/line/tooltip are cleared.

Fourteen successful guarded inputs had inspected after-frames. One Select-menu
attempt was rejected before SendInput because the transitional popup identity no
longer matched. Its receipt is preserved. Fresh list/capture selected the stable
`Select` window; no old snapshot/input was replayed and no guard was relaxed.

Outer screenshots1382×744 include native frame; actual client1366×705/DPR1 is
recorded by layout reports. They supplement normalized1366×768 captures and do not
claim equal desktop viewport fidelity. Every desktop PNG was opened; data-only
guard tests are separate evidence.

Before Close, exact PID/path, `dirty=false` and serialized hash equality were
checked. Final disk fixture hashes are recorded; this live smoke does not perform
a fresh Save/Open round-trip or infer disk-write invariance from a missing before
file hash. No View action requested Save. Final inventories show no R48 process
or window; user R46/TubeKit remain. Earlier candidatePID17924 was also normally
closed, and is not final-hash evidence.

[Structured desktop evidence](R48-DESKTOP.json) · [Review](R48-REVIEW.md).
