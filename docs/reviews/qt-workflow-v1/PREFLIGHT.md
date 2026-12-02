# Plan22 T01 — preflight receipt

Timestamp: 2026-11-13 09:34 +07:00  
Status: **PASS_WITH_BUILD_CAPACITY_WARNING / T01 CLOSED**  
Scope: read-only preflight; no source edit, build, desktop input or process launch.

## Pinned starting artifact

- Executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r32.exe`
- SHA256: `4961939120141498e699b5a416ce8c7cce1bbb5cd483cb107a34823936e4b8cc`
- Configuration: windows-cam Debug, Machine OFF
- R32 receipt remains authoritative for the previous closed slice; this hash was
  re-read in T01 and is not a new R32 QA run.

## Runtime and verification

| Check | Command/result |
| --- | --- |
| Inspire doctor | PASS — Node v26.13.0; PyMuPDF 1.28.2; Pillow 13.0.0; Chrome available; image viewing requires the host image tool |
| Baseline integrity | PASS — 10 selected baselines; no errors; artifact counts 86, 96, 140, 164, 137, 203, 165, 165, 165 and 86 |
| CTest discovery | PASS — `ctest --test-dir out/build/windows-cam -C Debug -N`; 250 registered tests |
| Qt GDI helper | PASS — `tools/qt_desktop.py --review-build r32 list` returned `[]`; no Qt target to reuse |
| Required paths | PASS — Node, CMake, CTest, Inspire Python, doctor, Qt helper and capture helper exist |

The full CTest execution and a new binary are intentionally deferred until a code
change exists. R32's prior CTest250/250 remains historical evidence, not a T01 rerun.

## Process/window inventory

At 09:34 +07 the scoped inventory contained no `laser-tube-cam-ui-r31/r32/r33`
process. The GDI helper also returned no Qt window. TubeKit is user-owned and was
left untouched:

- Executable: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`
- PID: `19852`
- HWND: `134390` (`EmpowerTubekit`)
- Responding: true; no input sent in T01

Several long-lived Node/Python processes belong to the Codex/NotebookLM runtime;
they were inventory-only and were not closed. No agent-created QA process or job
was launched. No stale handle or coordinate was reused.

## Capacity and constraints

At the final T01 read, C: had **692,166,656 bytes (~660 MiB) free**. This is enough
for documentation and read-only audit, but is a constraint for a fresh Qt build
with Qt/OCCT artifacts. T02 therefore remains read-only. Before T04–T12 build work,
check capacity again and record any exact build failure; do not delete build/temp/
debug artifacts or run overlapping builds without a separate user-authorized
cleanup decision.

Native screenshot capture was not retried. The authorized exact-executable GDI
fallback remains available; native capture remains the prior `UNVERIFIED` state.
No UAC, Windows security, provider, credentials or installed skills were changed.

## T01 disposition

**Passed:** pinned R32 start hash, tool/runtime availability, baseline integrity,
test inventory and process hygiene.  
**Open:** low disk headroom for future builds; native screenshot route remains
UNVERIFIED; full workspace fixture remains CONTEXT_MISMATCH.  
**Next:** T02 reconcile the historical R09 coverage ledger with R11–R32 receipts,
without rebuilding or changing approved/prepared bytes.
