# PC-13 — Manual modify contour vector — native behavior evidence

Date: 2026-11-16, Asia/Bangkok. Track: E1 behavior survey only.

## Sources and transport

- Manual physical/printed page **61**, §2.5.3 item 2. TXT and full PNG were
  opened: `docs/ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-061.{txt,png}`.
  PDF SHA256: `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- Native target: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID19852,
  main HWND134390, title `EmpowerTubekit`, outer bounds `[6,0,1370,726]`.
  The editor was returned by fresh inventory as `Edit contour vector`; modal
  HWNDs were not reconstructed from memory.
- Native AX inventory/read worked. Native screenshot timed out on the initial
  attempt, one retry and one reset/reinventory attempt; native capture remains
  **UNVERIFIED**. No native coordinate mutation was sent.
- Authorized exact-app `tools/tubekit_desktop.py` supplied guarded Pillow/GDI
  captures and clicks. The raw run is
  `debug_output/part-correction-pc13-20261116/`; 21 PNGs were opened and 16
  fallback action receipts were recorded, plus AX-only field edits. One
  menu-to-modal attempt hit an occlusion refusal;
  fresh inventory found the actual modal and the action was not replayed.

## Manual findings

The manual says to use manual editing when automatic modification fails or is
unsatisfactory. The displayed instructions are: left click-drag a node to
adjust the contour vector; `Shift + left-click` adds a node; `Shift +
right-click` deletes a node. `Interference detection` checks the edited vector,
and `Restore default` returns the contour vector to its default state. The page
also shows cutting-head, follow-height and allowance fields plus Confirm/Cancel.
These are source statements; node edit gestures were not successfully exercised
in this run because the documented fallback has no guarded drag/modifier API.

## One-action sequence

| PNG | Action | Inspected result |
|---|---|---|
| `00-baseline.png` | Fresh main capture | Purple `pc10-narrow-wide`, rectangular 80×80×200, R0, thickness2; no modal |
| `01-collision-menu.png` | Open Toolpath anti-collision | Auto and Manual entries; Manual is the second item |
| `02-empty-form.png` | Invoke Manual modify contour vector | `Edit contour vector` modal; rectangular vector display with green nodes and blue/green contours |
| `03-baseline-detection.png` | Click Interference detection | `No interference` appears below the vector view |
| `04-follow5-edit.png` | Set Follow height to 5 mm | Field displays 5 mm; vector display unchanged |
| `05-follow5-detection.png` | Run detection | `No interference` remains; no visible vector delta |
| `06-restore-follow5.png` | Restore default | Detection label clears; field remains 5 mm; vector display returns to the displayed default geometry |
| `07-cancel-follow5.png` | Cancel | Modal closes; main Part remains visible |
| `08-end-selected.png` | Select near end | End contour becomes dotted/selected, ordinal 1 shown |
| `09-selected-menu.png` | Reopen collision menu | Selection retained; Manual item available |
| `10-selected-form.png` | Invoke Manual | Editor opens for selected context; Follow5 mm is visible |
| `11-follow1-edit.png` | Set Follow height back to 1 mm | Field displays 1 mm; allowance remains 1 mm |
| `12-confirm-default-vectors.png` | Confirm | Modal closes; log adds `Command: Contour vector edit` and `Complete`; no visible contour change |
| `13-confirm-reopen-menu.png` | Reopen collision menu | Manual item remains available |
| `14-reopen-after-confirm.png` | Reopen editor | Follow1 mm and allowance1 mm; vector display visible; no detection label until detection is run |
| `15-allowance2.png` | Set allowance to 2 mm | Field displays 2 mm |
| `16-cancel-allowance2.png` | Cancel | Modal closes without a new contour-edit completion entry |
| `17-menu-after-allowance.png` | Reopen collision menu | Manual item available |
| `18-reopen-allowance2.png` | Reopen editor | Allowance2 mm persists across Cancel/reopen; Follow1 mm |
| `19-restored-default.png` | Set allowance back to 1 mm | Both fields display 1 mm |
| `20-confirm-restored.png` | Confirm | Modal closes; log adds another `Contour vector edit` + `Complete`; main context remains visible |

The screenshots above are exact-app fallback evidence and are not native CUA
screenshots. Every PNG listed was visually inspected after capture. No save,
export, machine command or LaserTubeCam action was performed.

## Findings and limits

- `OBSERVED`: the function is a modal editor titled **Edit contour vector**,
  with a vector/contour canvas, green node markers, blue/green contour lines,
  cutting-head identifier `BC.BM03E.1002`, Follow height and Cutting head
  allowance fields, Interference detection, Restore default, Confirm and Cancel.
- `OBSERVED`: on the retained R0 fixture, detection reports `No interference`.
  This is a fixture/head result, not proof of the collision solver.
- `OBSERVED`: changing Follow height or allowance is reflected immediately in
  the editor and survives Cancel/reopen. This suggests the fields are not a
  purely modal draft, but disk persistence and global-vs-part scope remain OPEN.
- `OBSERVED`: Restore default clears the detection label and restores the
  displayed default vector geometry; it does not reset the edited numeric field
  in the tested Follow5 case.
- `OBSERVED`: Confirm closes the modal and appends `Contour vector edit` plus
  `Complete` to the log. No visible vector mutation was established because no
  node was moved/added/deleted.
- `OPEN`: left-drag node geometry, Shift+left add, Shift+right delete, detection
  on an actual interference, detection failure/clearance output, selected/all
  scope, vector coordinates, head sweep, metadata/Result/CAM invalidation,
  Undo/Redo and Save/Open persistence.

## Cleanup and process boundary

Follow height and allowance were restored to 1 mm and confirmed. The final
visible main context is the original user-owned TubeKit process PID19852 with
no modal open; no GUI process was launched or closed. LaserTubeCam R51 was not
touched. The retained Part and library/history context may have changed focus;
exact memory/disk restoration is not claimed.

No source/build/test, producer, capability, approval or immutable package
changed. This evidence closes only the bounded form/configuration workflow;
manual node-edit behavior remains OPEN.

## Key image pins

| PNG | SHA256 |
|---|---|
| `00-baseline.png` | `948daee6527227412926667b302e27b748d5da54a8172cb396abd0368619d45b` |
| `03-baseline-detection.png` | `3adcac273d12ec620b4dbfcb756a91cba0e7af41f42570cccd3dd9c28cc25c35` |
| `10-selected-form.png` | `bb6f9a405b60a4303439636e354d2b6812edee991e9b7f5e6c4c1d86e18beb9d` |
| `18-reopen-allowance2.png` | `f00a7cc36672d21225700ba1912ce042c597b8e3e1259a6eb02841c72bcdfd7d` |
| `20-confirm-restored.png` | `7217b0e92cd3782cf952c3cf3da88e01cf9180780a1a894dc2151170bac4ad23` |

