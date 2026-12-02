# PC-01 — fractional radius and negative input

2026-11-18. **RECORDED_BOUNDED**, user-facing numeric slice.

Native fixture90×50/R5/t2/L240, both ends Z0, independent Add05; all library
checks OFF, current Part, no contour selection. L240 differs from earlier L200
and is explicit. Manual51 text and full PNG reopened.

| Before | Input then Confirm | Visible result / fresh reopen |
|---|---|---|
| R5 | 2.5 | Effective R2.5 at10, reopen2.5 at12; nominal/name remains R5 |
| R2.5 | −0.1 | Effective R0 at14, reopen0 at16; no warning visible |
| R0 | 3.001 | R0 retained at18, no added command; reopen0 at20 |
| R0 | 2.999 | Effective R2.999 and new R corner adjust command at22 |

**OBSERVED:** fractional radii work. Submitting the negative entry produced
zero, not a negative effective radius. **INFERRED:** the input is clamped at
zero on commit/focus loss; these captures do not expose the solver's raw input.
The 2.999/3.001 pair supports the ±3 limit around the current effective radius,
alongside the earlier exact integer±3/±4 probes. It does not establish machine
epsilon or a universal source-code comparator.

Undo23→R0, Undo24→R2.5, Undo25→R5, Undo Add26→two original R0/R5 Parts.
Each Undo has its corresponding log. No Undo for the 3.001 no-op. No older
history crossed. No Save/Export/source/build/test/Qt QA/hardware.

Raw: [sequence directory](../../../debug_output/pc-sequential-closure-20261118/).
All existing images01–26 opened. Expected07 is absent: menu input sent but
after-title lacked the actual trailing period; fresh returned window and
capture08 recovered without replay. Native numeric inputs via fresh AX;
authorized exact-app fallback for clicks/captures; native screenshots remain
UNVERIFIED. Wizard90/50/R5/L240 retained pending sequence-end restoration.

Exact arc measurement, wall/section feasibility limits, unsupported geometry,
metadata/CAM/disk persistence remain OPEN for later qualified research. These
are separate from the bounded fractional/negative behavior recorded here.
