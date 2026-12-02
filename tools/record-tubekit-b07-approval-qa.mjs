import fs from 'node:fs';import assert from 'node:assert/strict';
const report='debug_output/tubekit-b07-approved-qa-20261110T122442766Z/SUMMARY.json',q=JSON.parse(fs.readFileSync(report,'utf8'));assert.equal(q.status,'PASS');assert.equal(q.steps,37);assert.equal(q.results.length,5);q.visual_inspection='ALL_SELECTED_PNGS_OPENED';q.visual_method='Entry, three approved baseline viewers and index PNGs actually opened in root session2026-11-10.';
fs.writeFileSync('docs/drafts/tubekit/B07/R01/APPROVAL-QA.json',JSON.stringify(q,null,2)+'\n',{flag:'wx'});
fs.writeFileSync('docs/drafts/tubekit/B07/R01/APPROVAL-QA.md',`# B07 approval QA

2026-11-10. User explicitly approved: “ok,duyệt B07”. Exact three presented packages frozen as TK-MAIN-001-B07-R01-P1, TK-PART-001-B07-R01-P1 and TK-FLOW-007-B07-R01-P1. Main9states/9contracts, Circle6/5, Workflow9/6:24states/20contracts. Each baseline165artifacts including unchanged REVIEW_SNAPSHOT.json; original164artifact prepared package bytes retained. Group decision docs/approval-decisions/2026-11-10-tubekit-b07-workflow-r01.json.

Entry, three approved viewers and index passed37action/assertion steps; all5actual full-page PNGs opened. No browser errors, broken images or horizontal overflow. Exact baseline identities, UI/functions APPROVED, representative contract status and scoped states displayed. Pending list has no remaining presented review; this does not establish full TubeKit coverage. Main exact-empty, advanced scopes and technical source/solver/file dependencies remain OPEN.

Frozen source/target data, old NOT_REVIEWED/PROPOSED wording and Main/Circle “pending functions” historical titles are deliberately unchanged. Current registry, baseline approval metadata and decision establish approval. Nine active baselines; older UI1 baselines remain immutable history. tools/verify-tubekit-b07.mjs checks exact frozen-versus-prepared equality,20prepared inventories/hashes, prior eight baseline bytes and current selected integrity; output PACKAGE-INTEGRITY.json. Cross-batch verifier results are recorded separately in APPROVAL-INTEGRITY.json.

Raw browser report: ${report}. No native TubeKit input, source mutation/export, product code/build, Qt/CAM implementation or hardware action in this approval turn. Next task is Qt/CAM implementation planning from selected references and actual source audit.
`,{flag:'wx'});
fs.appendFileSync('docs/HANDOFF-B07-RESUME.md','\nApproval browser QA complete:37steps/5actual PNGs opened PASS. Mutable evidence drafts/tubekit/B07/R01/APPROVAL-QA.{md,json}. Scope labels and pending-index state checked; historical frozen titles/wording remain unchanged.\n');
console.log(JSON.stringify({status:'APPROVAL_QA_RECORDED',steps:37,images_opened:5}));
