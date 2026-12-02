# PC-12-G08 — same-group fixture isolation gate

2026-11-18. **ATTEMPTED / ISOLATION_GATED**. Zero Auto submissions.

**OBSERVED:** native Add created independent cards A90×50/R5/t2/L200 and
B90×50/R5/t2/L240, both ends Z0. [Grouping21](../../../debug_output/pc12-g08-same-group-20261118/21-b-added-same-group.png)
shows one header, Part type2 / Un-nested2 / Total count2, two distinct cards.
Original R0/R5 checks and new checks remained OFF; planned both-checked Auto
setup was not reached.

A plain node drag12, detector14 Interference and Confirm15 committed one vector
edit. First B editor25/26 already showed A's rotated/distorted vector and
Interference, before any B drag. Explicit B detector27 retained that state.
One distinct B node drag28 and Confirm29 produced a second deformation.
After A was genuinely activated (header Length200 at32), selected near end33,
reopened editor36 and explicit detector37 showed **both deformations**.

**INFERRED / OPEN:** section-vector sharing or retained editor state can explain
this observation; independent Part vector storage and the exact cause are not
proven. It would be unsound to attribute identical A/B readbacks after Auto to
group traversal. The pre-Auto isolation gate therefore stopped this protocol.
G06/G07 results stand; G08 Current traversal remains OPEN. This is a new
behavior observation, not a successful scope comparison.

The bounded [adaptation](../../../debug_output/pc12-g08-same-group-20261118/PROTOCOL-ADAPTATION.md)
was recorded before the distinct B drag. No Restore default or head changes.
Head BC.BM03E.1002 / Follow1 / allowance1 was inspected. Manual60 text and full
PNG reopened; manual does not specify per-Part vector storage.

## Reversal and tool boundary

Four commands were committed: AddA08 / manualA15 / AddB21 / manualB29.
Undo manualB39, AddB42, manualA43, AddA44 each has the corresponding native log;
two original R0/R5 remain, R5 current, no dotted selection/modal at44. Do not
Undo further: next command belongs to older work. No exact vector-byte reversal
claim; no detector readback after cleanup.

Expected images24/35 are absent: menu clicks were SENT_NOT_YET_VERIFIED then
after-capture missed the not-yet-visible editor. Fresh inventories/captures25/36
recovered the actual editors without replay. All existing PNGs in this run
were opened. Native screenshot route remains inherited UNVERIFIED; native
AX/numeric/plain drag and authorized exact-app fallback were used.

Wizard currently90/50/R5/L240/t2/Z0; restore80/80/R5/L200/t2/Z0 is **pending at
the end of the authorized sequential survey**, not claimed complete here.
Auto preferences were not opened/changed. User TubeKit22932/main528096 retained;
no launch/close, Save/Export, source/build/test/LaserTubeCam QA or hardware.

Raw [interim ledger](../../../debug_output/pc12-g08-same-group-20261118/INTERIM-RESULT.json)
and PNG/sidecars/receipts preserve the run. Continue the
[closure checklist](../behavior-survey/SURVEY-CLOSURE-CHECKLIST.md); user has
authorized sequential surveys, so a gated slice does not stop independent work.
