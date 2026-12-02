# PC-09 — Split long hole — Nest Lock eligibility

Updated: 2026-11-17, Asia/Bangkok. E1 behavior survey only. PC-09 remains PARTIAL.

## Question and bounded result

Does Nest Lock prevent Split long hole on an otherwise eligible nesting result?

**OBSERVED:** it does not in the three controlled cases below. The same scratch
nest splits when locked/checked with Nest Selected and when unlocked/checked
with the same parameters. After restoring whole holes and locking it again,
Nest All also splits it while its result-row checkbox is off. Lock remains
checked after both locked submissions and their Undo. This is a visible
geometry/checkbox result, not a universal permission or internal-data contract.

## Sources and context

- Manual: `docs/raytools/TubeKit.pdf`, SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Physical/printed57–58 section6, text and full PNGs reopened. MANUAL: long OEM-Y
  hole segmentation, C-type common-edge strategy, application scopes, segment
  length/tolerance and previous-process-loss warning. These pages do not specify
  Lock eligibility or propagation.
- Earlier [shared-stock study](../../ui-reference/tubekit/shared-stock-20261113/SOURCE-STUDY.md)
  E-005/E-006 records locked insertion and protection from Auto replacement.
  Those are historical, distinct behaviors; this run isolates Split.
- User-owned `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852/main HWND134390,
  title `EmpowerTubekit`, visible/nonminimized, rect[6,0,1370,726], PNG1364×726.
  Native window inventory refreshed; build/edition match not rechecked.
- Fixture: `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-equal-ratio-135-145-20261117.step`,
  SHA256 `F809252C302C4FCEB79AC2A1474BA416405C1EEA8D5DEF966197D19ECBC56868`.
  One import, Tube extension **Z**: recognized rectangular80×80/R0/t2/L200,
  nominal10 mm-wide H135/H145. Auto nest **Part only**, stock6000/interval2/tail0,
  one placement in one scratch result. Original Circle results preserved by Undo.
- Raw run: [pc09-nest-lock-20261117](../../../debug_output/pc09-nest-lock-20261117/).
  View menu label Top view produced log `Bottom view`; no frame transform inferred.

## Controlled sequence

All Split submissions: **equal parts, segment length40 mm, tolerance0.01 mm**;
Currently displayed and Part list scopes off, only Nest list on. No direct
contour selection was required. Result-row checked state and Lock are separate.

| Case | Before / form | After / Undo | OBSERVED |
|---|---|---|---|
| Locked + checked, Nest Selected | [15](../../../debug_output/pc09-nest-lock-20261117/15-locked-checked.png), [18](../../../debug_output/pc09-nest-lock-20261117/18-locked-form.png) | [19](../../../debug_output/pc09-nest-lock-20261117/19-locked-selected-result.png), [20](../../../debug_output/pc09-nest-lock-20261117/20-undo-locked-split.png) | Both whole holes gain three internal dividers each and expanded starts/labels; Lock stays checked. One Undo restores whole holes and retains Lock |
| Same nest unlocked + checked, Nest Selected | [21](../../../debug_output/pc09-nest-lock-20261117/21-unlocked.png), [23](../../../debug_output/pc09-nest-lock-20261117/23-unlocked-form.png) | [24](../../../debug_output/pc09-nest-lock-20261117/24-unlocked-selected-result.png), [25](../../../debug_output/pc09-nest-lock-20261117/25-undo-control.png) | Matching visible segmentation; Lock stays off. One Undo restores whole holes |
| Same nest relocked + unchecked, Nest All | [27](../../../debug_output/pc09-nest-lock-20261117/27-locked-unchecked.png), [33](../../../debug_output/pc09-nest-lock-20261117/33-locked-all-set.png) | [34](../../../debug_output/pc09-nest-lock-20261117/34-locked-all-result.png), [35](../../../debug_output/pc09-nest-lock-20261117/35-undo-all.png) | Both holes split despite no result-row checks. Lock stays checked; one Undo restores whole holes |

The log records `Command: Split long rectangular holes` for each successful
submission and `Undo: Split long rectangular holes` for each restoration.
Visible split labels span1–10. No independent-fragment pick or native coordinate
measurement was repeated here; previous C-edge evidence remains its own source.
Do not derive internal path count/IDs or exact vector equality from these pixels.

**INFERRED:** Lock is not a blanket read-only gate for Part correction. The
tested Split eligibility is compatible with the operation-specific Lock
behavior seen in the earlier Auto/insertion study. Other commands, locked
Current scope, stale/busy results and all profile classes are not established.

## Transport and recovery

Native capture remains **UNVERIFIED** after the session's initial timeout,
fresh-inventory/activate retry and reset/fresh retry recorded in the preceding
same-source run. No repeat native-capture loop was started here. Actual PNGs
used authorized foreground Pillow screen capture through the exact-app helper.
Client-area/DPI parity, minimized/occluded/other-monitor behavior remain unverified.
Inspire doctor confirms Node26.13.0, PyMuPDF1.28.2/Pillow13.0.0; image viewing
was performed through the image-returning tool, separately from helper success.

36 PNG/sidecars inspected across this continuation,33 guarded action receipts:
30 have immediate after-images, two sent inputs have failed after-capture due
to wrong expected titles, and one ordinary dropdown click was refused before
input. Specifically:

- Source08 successfully opened `Auto nesting para`; expected `Auto nest` failed
  capture. Fresh inventory and10 established the dialog, with no click replay.
- Source16 opened `Long hole segmentation`; expected `Split long hole` failed
  capture. Fresh inventory and18 established the dialog, with no click replay.
- Source30 ordinary click was refused at the separate dropdown surface. Fresh32
  was inspected; the documented guarded popup-click selected All at33. No guard
  was bypassed. Files09/17/31 were never created.

[DOC-QA](../../../debug_output/pc09-nest-lock-20261117/DOC-QA-r01.json) records
fresh image hashes, source/after receipt links and the image-review list. This
does not convert native capture into PASS or prove unobserved branches.

## Cleanup and final application

Undo20 locked Split;25 control Split;35 All Split. Unlock scratch at36;
Undo37 Auto nest; Undo38 single import. **Do not repeat cleanup.** Final
[39](../../../debug_output/pc09-nest-lock-20261117/39-final-restored.png),
19:18:05 Asia/Bangkok, restores original Circle D100 L302/X1 Result, three
original result rows, second active, first locked, checks off, scratch absent,
no modal. SHA256 `E3CDF51F897B7EEEAD3EA1E9CD3C05D6B52363FD7F1FB42666292C9DB254607A`.
No input after38;39 is capture-only. Next Undo is the older `Contour vector edit`
as shown at38: **do not Undo further**. Log/focus/Undo–Redo history changed.

Last submitted Split form: Nest/All only40/0.01, entry Nest/Selected40/0.01.
No Save/Export or future form/disk-persistence claim. TubeKit19852 and untouched
LaserTubeCam R51 PID22856 remain user-owned/open for continuing survey. No GUI
process launched/closed, production source/build/test, new LaserTubeCam QA,
Qt capability upgrade, registry approval or approved/prepared-byte change.

## Remaining scope

This Lock slice is recorded; PC-09 overall remains PARTIAL. Recommended next
bounded behavior question: **Split the original source part with Part list only
after nesting; do existing nests update or retain their prior paths?** This
reverse direction has not been tested. Multiple/transformed placements,
combined scopes, hidden eligibility, other Lock contexts, exact geometry/general
numeric policy, internal process/provenance, CAM and persistence remain OPEN.
Algorithm/OCCT/producer/TDD remains a later phase.
