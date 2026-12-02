# PC-07 — non-collinear gap / max distance

2026-11-18. **RECORDED_BOUNDED**. Manual55–56 text/full PNGs reopened.
Native user-owned TubeKit22932/main528096, no library checks or Results.

Diagnostic source STEP: `debug_output/tubekit-b02/fixtures/pc07-offset3-gap4-z-20261118.step`;
[generator](../../../debug_output/pc-sequential-closure-20261118/create-pc07-offset.tcl).
Shell80×80/t2/L200; two width0.05/length20 slots, transverse offset3 and axial
gap4 mm. Nominal closest centerline-end distance5 mm. Existing source fixture
only, not a LaserTubeCam producer. Z-selected import70 recognized Rectangular
80×80/R0; header71 t2/L200. Select all hole75; Replace0.201 at79 converts both
slots into lines. Top menu81 logs Bottom view and shows offset lines.

| Probe | Native result | Raw image |
|---|---|---|
| Max4.9 / all graphic / path-only checked | No merge; starts2/3 and gap retained; command+Cancel |89|
| Max5.1 / same baseline/settings | One start2; diagonal visible connector bridges offset; far end4→3 |93|
| Click lower original portion | Whole upper/connector/lower chain highlighted |94|
| One Undo | Separate lines/starts2+3 return, log Undo Merge connecting line |95|

**OBSERVED:** tested non-collinear lines can merge; the output retains two
offset straight spans with a visible oblique joining span. It is not a single
straightened axis. **INFERRED:** threshold pair is consistent with nominal
Euclidean endpoint distance5, not just axial gap4 or transverse offset3.
Native endpoint coordinates/connector equation/epsilon and universal metric
are unmeasured; do not elevate source dimensions or pixels into native values.

Preferences restored to0.1 mm/selected/checked at100–101; no additional command
or geometry change. Undo Replace102 and import103 restores two original R0/R5
Parts, R5 current. Next Undo belongs to older Add standard part: do not Undo.

Raw images65–103 in [sequence](../../../debug_output/pc-sequential-closure-20261118/)
opened where present. Expected73/86 absent: guard refused before input due to
popup ownership; fresh74/87 then guarded popup input75/88 succeeds. Expected77
absent: input sent, after-title mismatch; fresh inventory identifies
Form_ReplaceWithLine, recovered78 with no replay. Native numeric AX edits84/92/98
observed; native screenshots inherited UNVERIFIED. Existing exact-app fallback
used. No Save/Export/production source/build/test/Qt QA/hardware/GUI launch/close.
