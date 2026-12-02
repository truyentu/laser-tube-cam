// One-shot recording of the user's exact 2026-11-15 R02 decision.
import fs from 'node:fs';
import crypto from 'node:crypto';
import {freezeSnapshot, verifyProject} from '../docs/skills/inspire/scripts/project.mjs';

const dir='docs/drafts/qt-craft-viewport/R02/review/CV-R02-P1';
const snapshot=dir+'/REVIEW_SNAPSHOT.json';
const decisionFile='docs/approval-decisions/2026-11-15-qt-craft-viewport-r02.json';
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const expected='46155DDC6C8C566F23A08996D03C9DFB0E5BEE0CD56B4F15D2661A52CB5189E3';
if(sha(snapshot)!==expected)throw Error('Presented R02 snapshot identity changed');
if(fs.existsSync(decisionFile))throw Error('Decision already exists; do not replay this one-shot');
const before=verifyProject(process.cwd());
if(before.status!=='PASS')throw Error(JSON.stringify(before));
const old='docs/approved/QT-CRAFT-VIEWPORT-011/CV-R01-P1/BASELINE.json';
const oldSha=sha(old);
const data=JSON.parse(fs.readFileSync(dir+'/REVIEW_DATA.json','utf8'));
if(data.variants.length!==18)throw Error('Unexpected state count');
const decision={
  actor:'user',date:'2026-11-15',quote:'ok,duyệt,tiếp theo',
  screen_id:'QT-CRAFT-VIEWPORT-011',baseline_id:'CV-R02-P1',
  layout:true,layout_variant_ids:data.variants.map(v=>v.id),
  function_map:true,function_ids:['CV-01','CV-02','CV-03','CV-04','CV-05','CV-06','CV-07','CV-08'],
  scope:'Exact presented CV-R02-P1: 18 states and eight CV-01..08 contracts, English client 1366x768/DPR1. Selects the supported-fixture target inheriting CV-R01/B07/SL: F02-B actual two-contour DXF hole/L2 plus open mark/L8, independent F01 cutoffs/L1, actual F04 analytic DXF loops and one wrap transform, existing Microjoint dialog inline rejection with Apply/Cancel and error-dismissed retained scene. Existing Manual stock control restored in context. Font/equivalent icons ACCEPTED_COSMETIC. This is design/function target approval, not Qt implementation or M4 acceptance. Actual final-binary same-context comparison and rejected-Apply prior-valid-scene/revision/Cancel QA remain required. Picked tools, physical placed Result CAM, timing, native numeric solver parity and Machine/hardware remain outside V1.',
  prepared_manifest:snapshot,prepared_manifest_sha256:expected
};
fs.writeFileSync(decisionFile,JSON.stringify(decision,null,2)+'\n',{flag:'wx'});
const frozen=freezeSnapshot(process.cwd(),snapshot,decision,true);
const after=verifyProject(process.cwd());
if(after.status!=='PASS')throw Error(JSON.stringify(after));
if(sha(old)!==oldSha||sha(snapshot)!==expected)throw Error('Historical/prepared bytes changed');
console.log(JSON.stringify({frozen,verification:after,preparedUnchanged:true,previousBaselineUnchanged:true,decision:decisionFile},null,2));
