# Qt GDI/Pillow fallback — actual desktop capture succeeded

2026-11-11 03:57:54 Asia/Bangkok. User asked whether Qt can use the same Pillow/GDI
fallback as TubeKit. One bounded feasibility check succeeded on the running Qt app.

- Exact executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`.
  SHA256 `cf02d3c54cad8e9e63c1b31234172f59524655235c14e972a16dfc188044e233`.
- Fresh Win32 enumeration returned actual main `laser_asking` and a separate
  executable-title console/startup window. Only the uniquely selected main was
  activated/captured. Historical HWND329322/PID5544 are evidence, never reusable handles.
- [Actual PNG](../../../debug_output/qt-desktop-fallback-r01/01-qt-main.png),
  [capture receipt](../../../debug_output/qt-desktop-fallback-r01/01-qt-main.png.json).
  Method `Pillow.ImageGrab.screen`; capture call89ms; image1296×703; hash
  `47abc26e8965afd143b1790430e6e5d24bd366be121e8309d773c46b6364b876`.
- The image was actually opened with `view_image`. Visible: native title/frame,
  inherited ribbon, Project layers entry, empty parts library, empty black OCCT
  viewport with axes, playback controls, empty Results table, eight-color strip,
  bottom status showing No project loaded / English / Offline preview. No modal.
- This is real desktop evidence. The native-window dimensions include the frame;
  client size/DPR were not measured or normalized. No approved full-state visual
  PASS is implied; baseline comparison still requires1366×768 client/DPR1 and the
  same fixture/state. The image does not test populated OCCT geometry or dialogs.

## Route and limits

[One-shot diagnostic](../../../debug_output/qt-desktop-fallback-r01/capture-once.py)
reuses the existing TubeKit helper's Win32 identity/foreground/occlusion primitives.
Its `ALLOWED_EXE` binding is changed only inside this short-lived diagnostic process
to the exact Qt executable. The original TubeKit helper file, its fixed CLI scope,
installed Computer Use package and product source remain unchanged. The diagnostic
has no input commands and refuses replay/overwrite if its PNG or receipt exists.
It is not a general-purpose Qt control helper.

The first sandbox attempt failed at EnumWindows before foreground activation or
capture (WinError0). The same prepared script then ran successfully through the
approved unsandboxed desktop route, with no UAC elevation/security setting change.
Window/process/title/bounds were checked; five sampled hit tests before/after
capture passed. These checks cannot prove absence of every possible occluding pixel.
The window must be visible, restored and foreground; a changed identity/bounds or
sampled occlusion refuses capture. An independent fresh capture/output name is
required after any UI action; this original image is not input authority forever.

Only foreground activation was performed. No app launch, click, typing, resize,
project import/save, TubeKit/hardware action, process termination, build/relink,
driver/service/security/provider change or approved-package edit. Qt left running
at empty startup; no job pending. Native Computer Use capture remains NOT_FIXED.

## Continuation

Qt can use GDI/Pillow for live visible-desktop visual inspection on this machine.
Keep app-owned Qt captures for repeatable1366×768 state fixtures; use the desktop
route to check what is actually on screen. A reusable Qt input/capture utility
would be a separate implementation from this one-shot feasibility diagnostic.
