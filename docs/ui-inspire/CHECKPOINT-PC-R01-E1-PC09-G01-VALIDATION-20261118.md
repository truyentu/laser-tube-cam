# Checkpoint — PC-09-G01 numeric validation

Updated:2026-11-18, Asia/Bangkok. UI Inspire / Part correction / E1 behavior
survey only. User requested PC-09-G01 — Segment length/Tolerance validation.

## Recorded result

[Native evidence](../part-correction/native-evidence/PC-09-split-long-hole-validation-20261118.md)
and [OBSERVATIONS](../../debug_output/pc09-g01-validation-20261118/OBSERVATIONS.json)
record8/8 probes: Length0/−1 and Tolerance0/−1 in Equal and Max each display
the requested number while focused, then normalize to0.01 mm on Tab. Confirm
remains visually enabled; no error modal observed. This is editor behavior;
invalid length values were restored before Confirm. No length0.01 split was run.
Equal40/0.01 and Max40/normalized-tolerance0.01 each give three dividers/four
visible portions on H135, preserve H145 and reverse with one Undo. Cancel after
entering length0 closes without another Split; next Undo removes only import.

C03 RECORDED BOUNDED; C04/G02 NOT_RUN. PC-09 E1_NATIVE_PARTIAL; long-hole
producer unavailable, no Qt capability/design/implementation acceptance upgrade.

## Evidence and capability

54 app PNG/sidecar pairs opened (01–11 inherited intake reopened,12–54 fresh
resumed survey);31 guarded helper receipts/all after-images;20 native field/key
actions (11 set_value/nine Tab). AX calls are in session transcript; derived
manifest is not a raw action receipt. Manual physical/printed57–58 text and
full PNGs reopened. Manual hash25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8.
Fixture/hash and process inventory are pinned in evidence/manifest.

Three native screenshot attempts time out, including one reset/reinitialize;
native capture UNVERIFIED. Fresh accessibility works; authorized exact-app
Pillow/Win32 images/input work. No transport/installed-skill/security changes.
Frame17 static-label click did not blur; first actual zero-length blur is18.

## Last app state and cleanup

Undo29 Equal,48 Max; Cancel52; Undo53 import. Final54 at00:17:18+07:00:
Circle D100 L302/X1, three original results/second active/first locked/checks
OFF/no scratch/no modal. SHA256
`BAC30C31D67E457AE5CB7A2B633ED7264E53B3D2D70C98506BB32082BCE9D828`.
No app input after53; tooltip53's next Undo is older **Contour vector edit**.
**Cleanup complete; do not Undo further.** Log/history/session memory differs;
no identical internal-state/disk claim. Form50 retained last-confirmed Max,
Current/Selected only40/0.01; after Cancel52 no reopen, numeric persistence OPEN.

TubeKit PID19852/main HWND134390 at1364×726/client1362×725/DPI96/foreground;
no modal in separate final read-only identity audit. User-owned TubeKit and
untouched R51 PID22856 retained open; no app launched/closed. No Save/Export,
production source/build/test/new LaserTubeCam QA or approved/prepared changes.

## Resume

1. Read CURRENT, latest PROJECT_STATUS/QT_CAPABILITY_STATUS, registry and G01
   evidence. Do not pick a historical “next G01” from older entries.
2. Fresh runtime/window inventory and capture/view; do not reuse handles,
   coordinates, screenshot IDs or receipts. Never replay sync scripts.
3. Next proposed bounded task is **PC-09-G02 positive boundary/count**: import
   recognized Z fixture again; select H135 only, Current/Selected, Part/Nest OFF.
4. Equal44.9/45/45.1 at tolerance0.01; then135/136 in both modes. Confirm
   effective inputs/count/no-op; Undo only observed mutations. G02 NOT_RUN.
5. G03–G06/P2 and R01–R05 algorithm/data/CAM remain separate OPEN questions.
   No E2/code/TDD/producer work is authorized by completing this survey slice.

Mutable survey/status/cursor files were synchronized; Part correction target
remains NOT_REVIEWED in [APPROVALS](../APPROVALS.md). See
[DOC-QA](../../debug_output/pc09-g01-validation-20261118/DOC-QA.json).
