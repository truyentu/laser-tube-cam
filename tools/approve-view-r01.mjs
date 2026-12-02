// One-shot: exact user approval, never replay to resume implementation.
import fs from 'node:fs';
import crypto from 'node:crypto';
import {freezeSnapshot,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const dir='docs/drafts/tubekit-view/R01/review/VW-R01-P1';
const snapshot=dir+'/REVIEW_SNAPSHOT.json';
const expected='F075DF4398F540EC2B52FB5B0385746030CCE5F9AD08C2899BDAEE2B0C116DDF';
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
if(sha(snapshot)!==expected)throw Error('Presented snapshot changed');
const file='docs/approval-decisions/2026-11-15-view-r01.json';
if(fs.existsSync(file))throw Error('Decision exists; do not replay');
const before=verifyProject(process.cwd());if(before.status!=='PASS')throw Error(JSON.stringify(before));
const data=JSON.parse(fs.readFileSync(dir+'/REVIEW_DATA.json','utf8'));
if(data.variants.length!==14||data.functions.length!==6)throw Error('Unexpected scope');
const decision={actor:'user',date:'2026-11-15',quote:'duyệt **UI và 6 contracts của VW-R01-P1** để  triển khai vào Qt',
screen_id:'TK-VIEW-012',baseline_id:'VW-R01-P1',layout:true,layout_variant_ids:data.variants.map(v=>v.id),
function_map:true,function_ids:data.functions.map(f=>f.id),
scope:'Exact VW-R01-P1: 14 UI states and VW-01..06 contracts for Select/Advanced/Display/View/Measure/appearance. Preserve B07/SL-R02/CV-R02 shell, English and eight layers. Compact Select/View popups and staged Advanced are approved deltas. Target path-length Advanced semantics and X-axis camera adaptation approved as target policies, not OEM numeric facts. Implement with real qualified Part/Result selection, available geometry producers and model-space measurement; unavailable pseudo/similar/Section/localization/physical Result dependencies remain explicit. HTML fixtures do not establish Qt implementation, same-context visual, numerical, engine or hardware acceptance. User explicitly authorizes Qt implementation.',
prepared_manifest:snapshot,prepared_manifest_sha256:expected};
fs.writeFileSync(file,JSON.stringify(decision,null,2)+'\n',{flag:'wx'});
const frozen=freezeSnapshot(process.cwd(),snapshot,decision,true);
const after=verifyProject(process.cwd());if(after.status!=='PASS')throw Error(JSON.stringify(after));
if(sha(snapshot)!==expected)throw Error('Prepared bytes changed');
console.log(JSON.stringify({frozen,verification:after,decision:file,preparedUnchanged:true},null,2));
