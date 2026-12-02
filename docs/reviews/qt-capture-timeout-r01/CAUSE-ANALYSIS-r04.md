# Native Computer Use capture — cross-app cause analysis

Recorded 2026-11-11 03:50 Asia/Bangkok. This supplements the retained r01/r02/r03
receipts; it supersedes their unresolved comparison-app boundary. No product fix
or native screenshot recovery is claimed.

## OBSERVED locally

- The actual Qt main window fails native screenshots after reload and Windows
  reboot, while its accessibility tree returns. See [r03](REBOOT-CHECK-r03.json).
- A separate Windows Calculator was launched once through the supported Computer
  Use API. Foreground capture failed in 6391 ms; fresh-selection retry failed in
  5472 ms with the same channel timeout. Accessibility returned in 465 ms and
  showed the Calculator tree/result 0. This establishes an independent cross-app
  reproduction; the error cannot be attributed solely to Qt/OCCT/Layers.
- The alternate supported `cua.getApp` route timed out without an initial state.
  Its kernel reset is recorded separately; a shared internal cause is unproven.
- Windows is 10 IoT Enterprise LTSC 2021, 21H2, build 19044.7807; local Console
  session 1, UserInteractive true. CaptureService was Running/Manual. The observed
  Intel HD Graphics 620 driver is 26.20.100.7372 (2019-10-25). These are context,
  not causal proof. No usable graphics-capture event log was found; absence of a
  System/Display event in the bounded query does not exclude a graphics fault.

Structured results: [CROSS-APP-CHECK-r04.json](CROSS-APP-CHECK-r04.json).

## Why earlier screenshots worked

The historical TubeKit image [28-final-result receipt](../../../debug_output/settings-layers-v1-live-r01/28-final-result.png.json)
explicitly records `Pillow.ImageGrab.screen`, not `@oai/sky` capture.
The PNG hash was rechecked as
`9528ec3e696b6672ae70d82530634b29f236a6e4694636dea49826ace55ba63a`.
[Capture code](../../../tools/tubekit_desktop.py) line 471 uses ImageGrab with a
screen bbox. [Desktop guide](../../../tools/TUBEKIT_DESKTOP.md) records the exact
TubeKit-only GDI/Pillow fallback authorized on 2026-11-09 and says that it does
not repair the native Computer Use screenshot API.

The pinned historical [B01 R02 source study](../../ui-reference/tubekit/B01-R02-source/SOURCE-STUDY.md)
already calls native screenshots unfixed; [B07 source study](../../ui-reference/tubekit/B07-source/SOURCE-STUDY.md)
records native capture/coordinates NOT_FIXED. These documents were read, not edited.
The prior Qt review used actual QWidget grabs, OCCT framebuffer and Qt modal
compositing, also a different route. Successful image reading in either workflow
therefore does not demonstrate that the currently failing native path once worked.

## External primary reports actually opened

These are affected-user reports on the official repository, not maintainer-confirmed
diagnoses for this PC. No executable, patch or attached diagnostic was downloaded.

| Source | Relevant evidence/status at retrieval |
| --- | --- |
| [openai/codex #35446](https://github.com/openai/codex/issues/35446) | OPEN. Author reports a frame arriving, followed by a synchronous SoftwareBitmap conversion wait inside FrameArrived; moving conversion out of that callback succeeded in their probe. This is a specific candidate mechanism, not a local trace. |
| [#59422](https://github.com/openai/codex/issues/59422) | OPEN. Windows 10 / Sky 0.7.17 reports reproduce screenshot timeout in Bambu Studio and blank Notepad, with successful accessibility. Later comments include callback-release controls and multiple GPU vendors. No supported fixed release identified in the retrieved discussion. |
| [#59164](https://github.com/openai/codex/issues/59164) | OPEN. Windows 10/NVIDIA report with discovery/accessibility success and screenshot failure across apps after restart/reboot. Matching symptoms are not unique to this Intel driver. |
| [#57149](https://github.com/openai/codex/issues/57149) | Affected users report successful independent WGC/OBS capture on the same computer while Computer Use fails. We did not run OBS or independent WGC on this PC. |
| [#57380](https://github.com/openai/codex/issues/57380) | CLOSED by its author as duplicate; closure is not evidence of a fix. |
| [#49383](https://github.com/openai/codex/issues/49383) | OPEN. Related screenshot failures; includes an additional E_INVALIDARG symptom not observed locally. Do not import that separate error into this diagnosis. |

The previously consulted [OpenAI Computer Use documentation](https://learn.chatgpt.com/docs/computer-use)
and [Microsoft capture documentation](https://learn.microsoft.com/en-us/windows/apps/develop/media-authoring-processing/screen-capture)
describe the workflow/API, but do not establish this installation's exact failed stage.

## INFERRED / OPEN

**Leading explanation:** a native Computer Use capture/helper compatibility defect,
consistent with the upstream Windows 10 failure pattern. Local evidence narrows
the failure to screenshot retrieval across independent apps. It does not distinguish
frame delivery from a callback/conversion/encoding/response stall. In particular,
`FrameArrived timed out` must not be rewritten as proof that no frame ever arrived.

**Still OPEN:** the exact native stack/dependency on this PC and a supported signed
fix with verified component/version. The opened reports do not establish one.
An old driver is not proof of driver causality; neither a driver update nor an OS
upgrade is justified as a proven repair by these checks. Increasing an outer JS
timeout does not address the candidate native callback dependency.

## Practical continuation

Use the existing app-owned Qt capture path for the already authorized UI comparison,
retaining its native-frame/desktop-occlusion exclusions and state-context limits.
Native screenshot acceptance remains UNVERIFIED. A future official capture repair
must return a correct image of Calculator (and then the actual Qt main), including
a fresh image after harmless observed interaction; accessibility alone is insufficient.

No code/build/test rerun was needed for this read-only diagnosis. Qt executable
hash still matches the retained r08 binary. Qt and Calculator were left running;
no document input, TubeKit/hardware input, helper patch, install, driver/service/
registry/security/UAC/provider change, process termination, cleanup or external
message/report submission. No job pending. Do not reuse historical window IDs or
relink the running Qt executable.
