// One-shot exact decision; never edits prepared or previous approved bytes.
import fs from 'node:fs';
import crypto from 'node:crypto';
import {freezeSnapshot,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const dir='docs/drafts/tubekit-manual-merge/R02/review/MM-R02-P2';
const snapshot=dir+'/REVIEW_SNAPSHOT.json';
const file='docs/approval-decisions/2026-11-15-manual-merge-r02.json';
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const expected='F856EDBDF5AECD6ADE25C6DAAC3993F421ED2847118769C67A7C458C5B4E9D97';
if(fs.existsSync(file)||sha(snapshot)!==expected)throw Error('Replay or presented snapshot drift');
if(verifyProject(process.cwd()).status!=='PASS')throw Error('Baseline integrity failed');
const data=JSON.parse(fs.readFileSync(dir+'/REVIEW_DATA.json','utf8'));
if(data.variants.length!==20)throw Error('State count changed');
const decision={actor:'user',date:'2026-11-15',quote:'ok,duyệt và triển khai Qt',
 screen_id:'TK-MERGE-014',baseline_id:'MM-R02-P2',layout:true,
 layout_variant_ids:data.variants.map(v=>v.id),function_map:true,
 function_ids:['MM-01','MM-02','MM-03','MM-04','MM-05','MM-06'],
 scope:'Exact presented MM-R02-P2:20 states and MM-01..06. Nest compact Merge dropdown, in-place first/last body/chip range, modifiers, guarded commit/Exit, history and View Pseudo consumers. Reuse approved MP producer and selected VW shell. Auto Merge and optional layer override unavailable. Source layer styling retained; font/equivalent icons accepted cosmetic. User authorizes Qt implementation; final-binary behavioral/visual, persistence/output verification and implementation acceptance remain separate. Part correction deferred; no hardware authorization.',
 prepared_manifest:snapshot,prepared_manifest_sha256:expected};
fs.writeFileSync(file,JSON.stringify(decision,null,2)+'\n',{flag:'wx'});
const frozen=freezeSnapshot(process.cwd(),snapshot,decision,true);
const verification=verifyProject(process.cwd());
if(verification.status!=='PASS'||sha(snapshot)!==expected)throw Error('Post-freeze verification failed');
console.log(JSON.stringify({frozen,verification},null,2));
