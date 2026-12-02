# B07 authoring verification

2026-11-10. PASS:240 interaction/assertion steps in10 meaningful scenarios;24 state captures plus10 scenario captures,34 unique selected PNGs. Every selected PNG actually opened at1366×768; no browser errors, broken images or page overflow. See CAPTURE-REPORT.json for exact report paths/overrides. Reruns are not added to coverage counts.

Scenarios: Circle→Craft→Nest→Sort/Simulation→Export48; wizard Back/error/Cancel23; Craft selected/all/filter/error/Cancel25; locked Craft revision22; locked demand12; snapshot Craft/order31; static import append/Cancel22; current/checks/view separation23; canceled pending New/Open after Craft16; stable identity after Sort18.

Locked-demand regression reproduced failing RED then passing GREEN in debug_output/tubekit-b07-red-20261110T115545360Z and ...115854065Z, both PNGs opened. Native helper double-left missing-feature regression also failed first;23 pure helper tests passed. No native input is performed by these browser checks.

Source evidence:23 actual native PNGs and manual text/full images physical5/13/38/77 inspected. Final source25 stopped/no modal, existing demand3 and locked1/current2 results unchanged. No B07 source create/Apply/Nest/export. Compensation canceled. Build/edition match remains UNKNOWN.

Eight selected baseline manifest/contract identities are pinned in BASELINE-AUDIT.json. CODE-AUDIT.json pins six actually inspected product source files; no product build, Qt/CAM code or real file-format acceptance claimed. Final package/inventory/link verification is recorded separately after preparation; this authoring report does not predict its result.

All B07 scopes NOT_REVIEWED: Main9states/9contracts; Circle6/5; Workflow9/6. Previously approved scopes stay selected. No CAD geometry/solver/parser/serializer/disk persistence/hardware verification.
