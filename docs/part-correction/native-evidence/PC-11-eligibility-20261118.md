# PC-11-G01 — R0/R5 eligibility: fixture qualification blocked

## Current pointer — subsequent R0 STEP qualification

[Fresh R0 STEP report](PC-11-R0-STEP-qualification-20261118.md) records accepted
80×80/R0/t2/L200 through import X. This resolves the separate fixture-recognition
question; paired eligibility still OPEN/0 submissions, R5 NOT_RUN. Scratch import
now retained in app; the no-scratch final19 below is historical. Original wizard
attempt and cleanup evidence remain unchanged below.

## Historical outcome — cleanup recorded after user handoff

User confirmed “Đã thấy lại trang nhập kích thước”. Fresh PNG11 verifies the
warning is gone. Radius5 set/Tab committed13, Next14 reached L200/t2/bothZ0,
Cancel15; reopen16–18 verified90/50/R5 remembered, final Cancel19.
**Wizard restoration/closure is verified; eligibility remains OPEN,0 commands.**
[Final19](../../../debug_output/pc11-g01-eligibility-20261118/19-final-clean.png) at13:35:28+07:00,
SHA256 `05C5F942919A57BC47C9B32BEC12C9DBE431F199225A182276CC3C85A77686E3`. Native inventory main only, no input after19.
[Cleanup observations](../../../debug_output/pc11-g01-eligibility-20261118/CLEANUP-OBSERVATIONS-r02.json) and
[DOC-QA-r03](../../../debug_output/pc11-g01-eligibility-20261118/DOC-QA-r03.json). Earlier paused AX and handoff QA are historical.

Date: 2026-11-18, Asia/Bangkok. Status: **ATTEMPTED / FIXTURE_GATED**;
paired command comparison **OPEN**, command submissions **0/2**.

## Scope and authority

User authorized the [finite next-step protocol](../behavior-survey/E1-REMAINING-GAPS-POST-G06-20261118.md), section5.
The task was to compare Quick set special toolpath on two fresh native
Rectangle90×50/t2/L200/Z0 fixtures, R0 control first, then R5. R0 qualification
failure explicitly ends the attempt without a radius/profile sweep.
No algorithm, producer, OCCT, source implementation or Qt acceptance was requested.

Manual [physical/printed59 text](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-059.txt)
and [full page PNG](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-059.png)
were reopened. Section8 describes a four-cut path for zero-radius rectangular
tube corners that ordinary cutting may not penetrate. It does not establish
universal rejection of R>0. PDF SHA256:
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
Edition/build match remains UNKNOWN.

Raw run: [pc11-g01-eligibility-20261118](../../../debug_output/pc11-g01-eligibility-20261118/).
Actual app: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, user-owned PID19852,
main HWND134390; Standard part HWND9965856. No new application process.

## Actual observations

| Step | Evidence class | Result and evidence |
|---|---|---|
| Fresh baseline | OBSERVED / image | [01](../../../debug_output/pc11-g01-eligibility-20261118/01-baseline.png): original Circle D100/L302/X1 nest, three results, second active, first locked; all library/result checks OFF; no scratch/modal/menu/mode |
| Open Add | OBSERVED / image | One guarded click, [02](../../../debug_output/pc11-g01-eligibility-20261118/02-add-menu.png); Add standard part menu item visible |
| Open chooser | OBSERVED / image | One guarded popup-click, [03](../../../debug_output/pc11-g01-eligibility-20261118/03-chooser.png) |
| Choose Rectangle | OBSERVED / image + AX | One guarded click, [04](../../../debug_output/pc11-g01-eligibility-20261118/04-dimensions.png): Long90/Short50/Chamfer r5 mm; radius settable element104 |
| Enter requested R0 | OBSERVED / image + AX | Native `set_value(104,'0')`, AX readback `0.`; [05](../../../debug_output/pc11-g01-eligibility-20261118/05-r0-entered.png) shows selected `0.` |
| Next | OBSERVED / receipt + AX; warning image UNVERIFIED | One guarded Next click was SENT; after-capture06 refused as occluded. Fresh inventory/AX finds wizard disabled by owned dialog469, button470 OK, text471 `半径要小于最小边的一半`; editor now reads `0 mm`, dimensions90/50 retained |
| Recover observation | OBSERVED / tools | Capture07 and activated capture08 also refused as occluded. Window-method09 rejected size509×316 versus511×348. None produced a PNG; no Next replay |
| Bounded modal cleanup attempt | OBSERVED / AX; no success | CUA getApp(path) refused target syntax; inventory→exact wizard binding succeeded. Indexed OK click returned `coordinate input geometry is unavailable`. Fresh AX retained modal. Return returned without dismissing it; Raise on dialog469 exposed focus469, modal still present. One CUA screenshot timed out; no screenshot retry/reset loop |
| Paused read-only AX (before completed handoff) | OBSERVED / AX only | [Final accessibility](../../../debug_output/pc11-g01-eligibility-20261118/final-accessibility.json): warning remains; focused dialog469; wizard disabled,90/50/r0 mm. No fresh final scene PNG |

Warning translation: **“Radius must be less than half of the shortest side.”**
This is an observed warning after this entry path; its wording does not explain
why displayed0 triggered it. Hidden validation state, editor commit behavior,
and a general R0 restriction are **OPEN**. No valid recognized R0 Part was
created; requested/displayed0 is not a confirmed effective geometry radius.

During the initial attempt five raw PNGs01–05 were actually opened; manual59 full PNG/text were inspected.
There is **no warning screenshot**. Capture failures06–09 must not be counted
as viewed images. Native capture remains UNVERIFIED; CUA screenshot also timed out.

## Eligibility comparison

| Probe | Fixture qualification | Command result |
|---|---|---|
| P01 R0 | BLOCKED at dimension-page validation after requested0 | NOT_RUN — no recognized Part/selected near end |
| P02 R5 | NOT_RUN under finite exit | NOT_RUN — no eligibility conclusion |

No Quick set special toolpath invocation, grouping test, mutation, Undo/Redo,
Save/Export or disk round-trip occurred. Neither R0 nor R5 eligibility is
established by this attempt. Historical [PC-11 R0 success](PC-11-special-toolpath-20261116.md)
on an imported retained80×80/R0 fixture remains valid within its earlier scope.
Do not replace that result with a claim that TubeKit cannot process R0.

## Historical pause boundary — resolved by cleanup below

No scratch Add completed and no geometry operation was invoked; **do not Undo**
the older user history. The Standard part wizard is still open at90/50/r0 mm
with the validation modal. **Wizard R5 restoration and Cancel are PENDING**.
The scene behind the wizard was not freshly verified after05. Baseline01 is
the last unobstructed full-scene image, not a final restored screenshot.

User assistance was requested asynchronously to press OK on the existing
warning, then report “đã đóng”; no app close/discard was requested. No further
input should be sent until fresh inventory/capture/view establishes state.

Both pre-existing processes remain: TubeKit19852 and untouched LaserTubeCam
R51 PID22856. No agent-created app needs closing. No launch, app close,
production source/build/test, hardware action or LaserTubeCam QA. Auto settings
were not opened or changed. Exact wizard L/t/Z fields were not revisited here;
their pre-run200/2/Z0 values are inherited from G06, not fresh readbacks.

## Historical resume plan — steps1/2 now completed

1. Resolve only the current warning: user OK handoff, then fresh inventory,
   capture/view. Never reuse this run's coordinates/indexes/receipts.
2. Restore wizard radius5, commit/read back; cancel and reopen to verify90/50/R5,
   then Cancel, final scene capture/view and process inventory. No Undo needed.
3. Re-plan fixture qualification separately: prefer a fresh import of an
   already recognized R0 STEP or investigate the numeric-entry path in a
   bounded fixture-only task. Do not automatically sweep radii/profiles.
4. Resume the paired eligibility comparison only after a true R0 positive
   control is qualified. R5 result and exact threshold remain OPEN.

Exact four-cut geometry/extensions/order, other profiles/angled/internal
contours, metadata/Result/CAM/persistence, and the LaserTubeCam producer remain
later gaps. PC-11 overall stays E1_NATIVE_PARTIAL; Part correction UI target
NOT_REVIEWED per [registry](../../APPROVALS.md).

[DOC-QA](../../../debug_output/pc11-g01-eligibility-20261118/DOC-QA.json)
checks documentation/evidence/protected bytes only; it does not validate eligibility.

## Cleanup action record and final boundary

| Step | Observed action/result | Evidence |
|---|---|---|
| User handoff | Fresh dimensions90/50/r0, no warning | [11](../../../debug_output/pc11-g01-eligibility-20261118/11-after-user-dimensions.png) |
| Restore5 | Native AX set_value104=5, visible5. | [12](../../../debug_output/pc11-g01-eligibility-20261118/12-r5-entered.png) |
| Commit | Native Tab, displayed5 mm | [13](../../../debug_output/pc11-g01-eligibility-20261118/13-r5-committed.png) |
| Dimension acceptance | One Next reaches L200/t2/leftZ0/rightZ0 | [14](../../../debug_output/pc11-g01-eligibility-20261118/14-r5-length-page.png) |
| Cancel | Main original nest, no Add completed | [15](../../../debug_output/pc11-g01-eligibility-20261118/15-cancel-restored.png) |
| Reopen | Add menu→chooser→Rectangle, separate guarded inputs | [16](../../../debug_output/pc11-g01-eligibility-20261118/16-reopen-add-menu.png), [17](../../../debug_output/pc11-g01-eligibility-20261118/17-reopened-chooser.png) |
| Remembered value |90/50/R5 read back after reopening | [18](../../../debug_output/pc11-g01-eligibility-20261118/18-r5-reopen-readback.png) |
| Final Cancel | Original Circle D100/L302/X1 nest; three results/second active/first locked/checks OFF; no scratch/wizard/modal/menu/mode | [19](../../../debug_output/pc11-g01-eligibility-20261118/19-final-clean.png) |

Nine additional raw PNGs11–19 were actually opened,14 total. Six additional
guarded fallback receipts all have inspected after-images (10 receipts total,
9 successful after-images; original06 failed). One native set_value and Tab
in cleanup. No cleanup transport failure or native screenshot retry. Earlier
06–10 failed captures produced no images. Warning itself remains AX-only.

No Add completed/Undo/Save/Export/launch/app close/source/build/test/
LaserTubeCam QA; Auto settings untouched. User-owned TubeKit19852 and R51
PID22856 retained; no agent-created process. Do not Undo older user history.
No input after19; final fresh native inventory exposes only main TubeKit.
Wizard restoration/Cancel debt RESOLVED. Scene inspected, not byte-identical
memory/history restoration; log/focus/pointer differ.

Next proposed task is separately qualifying a fresh recognized R0 STEP, then
revising the matched eligibility protocol. No new fixture import or command
probe was executed in cleanup. PC-11 remains E1_NATIVE_PARTIAL/producer OPEN.
