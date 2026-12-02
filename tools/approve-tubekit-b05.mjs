import fs from 'node:fs';
import assert from 'node:assert/strict';
import {freezeSnapshot,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const decision={
 actor:'user',date:'2026-11-10',quote:'approved B05,next task là gì',
 screen_id:'TK-SORT-005',baseline_id:'TK-SORT-005-B05-R02-P1',
 layout:true,function_map:true,
 scope:'B05 SORT-R02-P1 as presented: all 10 English states and 5 target function contracts TK-S01…TK-S05. Preserve SPEC limitations and declared adaptations: fixed schematic geometry and natural-ID auto ordering, explicit Manual Finish/Cancel and remaining-ID rule, target 1/2/4x timer/ordinal marker, retained stopped percentage, proposed numeric validation/stale/edit guards. Native geometric Y/face optimization, full custom order/cancel semantics, exact speed multipliers/timing, slider drag and arbitrary paths/collision remain OPEN. No Qt/CAM implementation, solver or hardware acceptance, B01 function approval, or B06 Files/Export approval.'
};
fs.writeFileSync('docs/approval-decisions/2026-11-10-tubekit-b05-sort-r02.json',JSON.stringify(decision,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify(freezeSnapshot(process.cwd(),'docs/drafts/tubekit/B05/review/SORT-R02-P1/REVIEW_SNAPSHOT.json',decision,true)));
const result=verifyProject(process.cwd());assert.equal(result.status,'PASS',JSON.stringify(result));assert.equal(result.checked.length,7);console.log(JSON.stringify(result));
