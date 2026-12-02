import fs from 'node:fs';
import assert from 'node:assert/strict';
import {freezeSnapshot,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const quote='duyệt,Batch tiếp theo là **B03 Craft**, rồi Nest → Sort/Simulation → Files/Export.';
for(const [name,id,count] of [['IMPORT','TK-IMPORT-001',7],['PROFILES','TK-PROFILES-002',12]]){
 const dir=`docs/drafts/tubekit/B02/review/${name}-R01-P1`;
 const snapshot=JSON.parse(fs.readFileSync(dir+'/REVIEW_SNAPSHOT.json','utf8'));
 const decision={actor:'user',date:'2026-11-09',quote,screen_id:id,baseline_id:snapshot.baseline_id,layout:true,function_map:true,scope:`B02 R01-P1 as presented: ${count} English visual variants and five target function contracts (${snapshot.functions.map(x=>x.id).join(', ')}). Preserve SPEC proposals, source gaps, fixture/schematic-only demo and implementation dependencies; no OEM algorithm/validation, Qt/CAM implementation, hardware acceptance, R02 function approval or future batch/destination approval.`};
 const file=`docs/approval-decisions/2026-11-09-tubekit-b02-${name.toLowerCase()}.json`;
 fs.writeFileSync(file,JSON.stringify(decision,null,2)+'\n',{flag:'wx'});
 console.log(JSON.stringify(freezeSnapshot(process.cwd(),dir+'/REVIEW_SNAPSHOT.json',decision,true)));
}
const result=verifyProject(process.cwd());assert.equal(result.status,'PASS',JSON.stringify(result));console.log(JSON.stringify(result,null,2));
