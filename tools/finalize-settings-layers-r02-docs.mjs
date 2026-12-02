import fs from 'node:fs';const files=['docs/ui-inspire/CURRENT.md','docs/PROJECT_STATUS.md','docs/HANDOFF-SETTINGS-LAYERS-V1-R02.md'];
for(const p of files){let s=fs.readFileSync(p,'utf8').replaceAll('FINAL-PACKAGE-VERIFICATION.json','FINAL-PACKAGE-VERIFICATION-r02.json');fs.writeFileSync(p,s);}
const base='docs/drafts/tubekit/settings-layers-v1/R02';let plan=fs.readFileSync(base+'/AUTHORING-PLAN.md','utf8');plan=plan.replaceAll('- [ ]','- [x]');fs.writeFileSync(base+'/AUTHORING-PLAN.md',plan);
fs.writeFileSync(base+'/POST-PREPARE-QA.md',`# R02 post-prepare QA

Prepared SL-R02-P1 is immutable; no edits after prepare. Exact candidate remains NOT_REVIEWED.

Package smoke r03:12checks PASS;6captures(entry/fidelity/overlay/viewer/editor/assigned) opened individually. r01/r02 were QA assertion bugs: viewer filters functions by state(3editor functions,4total) and embeds data in an envelope; no package bug or package change. Raw failures preserved.

First final integrity report found2links to the not-yet-written R02 handoff. Checkpoint write failed syntax check before writes; fixed helper, created handoff/current/status, then reran verifier into FINAL-PACKAGE-VERIFICATION-r02.json. Original failed report kept. No source/approved/prepared pin drift was reported.

R02 inherited-shell review is scoped. Full-state CONTEXT_MISMATCH remains due fixture differences. Qt source/widget map and actual screenshot gate are ready for future approved implementation; no Qt edit/build/capture/product acceptance claimed.
`,{flag:'wx'});
let current=fs.readFileSync('docs/ui-inspire/CURRENT.md','utf8');current=current.replace('No job pending; no agents.','Post-prepare first integrity report caught2links to the not-yet-created handoff after checkpoint-helper syntax failure; helper fixed before document writes, handoff created, fresh r02 report is selected. Original failure retained.\n\nNo job pending; no agents.');fs.writeFileSync('docs/ui-inspire/CURRENT.md',current);
console.log('Checkpoint links and post-prepare evidence finalized');
