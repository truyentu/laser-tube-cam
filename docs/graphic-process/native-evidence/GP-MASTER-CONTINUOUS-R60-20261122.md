# GP master continuous R60 — recovery and Bridge EEDF import

22-Nov-2026. **GEOMETRY_PERSISTED / SELECTED_CLEAR_CANCEL_RECORDED_BOUNDED.**
User explicitly approved forced close of exact PID30412 and relaunch. Fresh001
initially showed it responsive with Open absent, so it was reused. NewOpen003
and one guarded filename attempt timed out (`WM_SETTEXT failed/timed out`).
Fresh005 still showed Open/blank filename; no retry of that input. Main AX null.

Exact path/PID verified, then only PID30412 force-closed under that approval.
Immediate process output still listed it; a separate fresh process/window
inventory verified both gone before launch. Previous unsaved workspace lost.
Launched existing `C:/RayToolSoftWare/TubeKit/TubeKit.exe` with its install
working directory. New **PID18940/mainHWND16779300**, responsive/empty006.
Executable SHA256 **608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba**.
Permission for PID30412 is consumed; it does not authorize another PID's discard.
Native capture inherited UNVERIFIED, scopedPillow/guarded inputs work; native
main AX becomes usable again by017. No security/helper changes.

## Saved data verification

Input: R59 scratch EEDF `debug_output/tubekit-b06-live-r02/files/gp-master-bridge-r59-20261122.eedf`,
12535bytes/SHA256c8825749719d7d85e512ed28c194d14fedb3ade95f89366ff15999605d4ff0e7.
Add from file007, one scoped filename entry008 succeeded; Open click009 imported
it. Requested aftercapture still targeted Open and failed because modal closed;
fresh inventory/main010 verifies import success without replay. Native log
Add from file/Complete. Header rectangular80×80/R0/t2/L200, one source/count1,
Results empty. Right view012 retains merged D4 with diagonal Bridge, far end5,
and original corner-hole/flat-hole/end controls. Geometry/grouping survived
Save→process restart→import; exact numeric equality/recipe decoding not checked.

## Selected Clear and history discriminator

Click outer D013 selects the entire merged glyph dotted4. Clear menu014→
Clear bridge015 logs **Command: Clear bridge / Cancel**. D stays merged with
diagonal strip; no separate outer/inner contours return. One Undo016 removes
the import and returns empty workspace; actual log **Undo: Add from file** and
toolbar Can't Undo. Thus this Clear attempt retained no Undo unit.
Redo017 restores the imported D/bridge; native log Redo:Add from file.

**OBSERVED:** saved bridge-shaped geometry persists, but selected ClearBridge
does not reverse it in this imported context. **INFERRED, NOT PROVEN:** export
may preserve constructed curves without an editable Bridge recipe. This run
does not decode EEDF or establish a universal native limitation. Do not claim
full editable Bridge persistence. Next controlled test: author fresh D and
Bridge on this same imported tube, then selected Clear; distinguish imported
recipe behavior from command/selection eligibility. No duplicate export needed.

Boundary018: imported R59 source current/unselected/Right view/RenderingOFF,
own import1, own process0, Results empty/no modal. New process retained for
immediate continuation. Old workspace memories are historical; reopened form
values must be reobserved, not assumed restored across restart. No new Save,
product/helper/algorithm/approved changes or product builds/tests. Full survey
PARTIAL, Qt capability UNCHANGED.
