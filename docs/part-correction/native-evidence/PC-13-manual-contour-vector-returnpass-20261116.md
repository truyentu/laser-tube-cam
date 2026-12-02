# PC-13 — Manual modify contour vector — node/collision return-pass

Date: 2026-11-16, Asia/Bangkok. Track: E1 behavior survey only.

## Scope and source identity

- Native target: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, user-owned PID
  `19852`, main HWND `134390`, modal HWND `54593920` (`Edit contour vector`).
- Fixture: retained `pc10-narrow-wide`, rectangular tube 80×80×200 mm, R0,
  thickness 2 mm; head `BC.BM03E.1002`.
- Manual physical/printed page 61, §2.5.3 item 2. Manual text states:
  left-drag a node, Shift+left-click adds a node, Shift+right-click deletes a
  node, then run Interference detection or Restore default.
- Native screenshot transport remained **UNVERIFIED** after the one recovery
  retry. The authorized exact-app Pillow/GDI fallback captured and visually
  inspected every PNG below. CUA AX was used for the modal and one plain drag;
  no hardware/controller action, Save or Export was issued.

## Return-pass sequence

| Evidence | Action | Observed result |
|---|---|---|
| `02-editor-fresh.png` | Fresh editor baseline | Circular contour/vector canvas with green nodes; Follow 1 mm; allowance was unexpectedly 50 mm on reopen |
| `03-after-drag-top.png` | Plain left-drag of top node | Canvas repainted; vector response visible, but the small displacement was not used for geometry measurement |
| `04-after-drag-right.png` | Plain left-drag of right node inward | Right-side blue vector boundary visibly pinched inward and the green node moved with the edited contour |
| `06-detection-settled.png` | Interference detection after the inward drag | Head envelope appears over the canvas; inner contour is red and the result reads `Interference: check contour vector` |
| `07-after-restore.png` | Restore default | Red collision contour/result and head overlay clear; default circular vector returns |
| `08-restored-allowance1.png` | Set cutting-head allowance back to 1 mm | Field displays `1.`/1 mm; no collision result remains |
| `09-final-main.png` | Close editor | Main TubeKit returns with no modal; log records the contour-vector command and close/cancel branch |

## Behavior findings

### OBSERVED

1. A plain left-drag on a green node changes the displayed contour-vector
   geometry. The right-node inward drag produces a clear local inward pinch,
   proving the editor is not a static illustration.
2. `Interference detection` evaluates the edited vector against the cutting
   head. On the inward-drag state it draws the head envelope, marks the inner
   contour red and reports exactly `Interference: check contour vector`.
3. `Restore default` is a visual reset for the vector and detection result: it
   removes the red collision state and restores the default vector. It does not
   reset the numeric allowance field automatically.
4. The editor reopened with allowance 50 mm even though the prior checkpoint
   had restored 1 mm. The value was explicitly set back to 1 mm and verified in
   the final editor capture before closing.

### MANUAL

- Left-drag adjusts a contour-vector node.
- Shift+left-click adds a node.
- Shift+right-click deletes a node.
- Interference detection checks the edited vector; Restore default returns the
  default vector.

### OPEN

- Shift+left add-node and Shift+right delete-node remain unverified. The
  available fallback has no guarded held-modifier mouse API; the CUA Windows
  wrapper rejects held clicks, so no unguarded modifier replay was attempted.
- Exact node coordinates, interpolation, vector frame, head sweep/clearance
  formula, tolerance and successful non-interfering correction remain open.
- Confirm/Cancel persistence, Undo/Redo, Result/CAM invalidation, provenance,
  Save/Open disk persistence and current/all selection scope remain open for
  the producer phase. This run closed through the log's `Cancel` branch after
  restoring the default, so it is not a persistence acceptance test.

## Evidence hashes

| PNG | SHA-256 |
|---|---|
| `02-editor-fresh.png` | `8f07776dc139b03f5f0cb31cdc9ade74ad1792bdfef598d9acbf6b07ce380b08` |
| `03-after-drag-top.png` | `04f75f64eb2ca2e12d21bbf23ffea17763461b28e91771f91cf8b7076a68d3b2` |
| `04-after-drag-right.png` | `dde87f81746b820eede97d9499f73a296537543e8e5ad966be385d1841e87c15` |
| `06-detection-settled.png` | `c9fe9661c478678e96fc59ff178a1cc4f602e15856433ee72cb677c834838b4e` |
| `07-after-restore.png` | `be4fa3e983d3af1b087125e871183e46cbb338003ccc194d06bc50ce8f6d6a0d` |
| `08-restored-allowance1.png` | `75307d86cf7d754f2f4d34576158bba9cad6249b0c6a0957858f7e5f3d067907` |
| `09-final-main.png` | `f68699c7fa23f43cde0e257083a81a44c8947911cf30fac303cd2adad919abd0` |

## Cleanup boundary

- Allowance and vector were returned to the displayed defaults before closing;
  main TubeKit remained user-owned/open with no modal.
- No file, source, build, test, approved package, LaserTubeCam instance or
  hardware state was changed.

