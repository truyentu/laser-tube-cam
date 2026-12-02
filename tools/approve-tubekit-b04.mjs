import fs from 'node:fs';
import assert from 'node:assert/strict';
import {freezeSnapshot,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';

const decision={
  actor:'user',date:'2026-11-10',
  quote:'approved B04 và tiếp tục,app tubekit vẫn đang ready',
  screen_id:'TK-NEST-004',baseline_id:'TK-NEST-004-B04-R02-P1',
  layout:true,function_map:true,
  scope:'B04 NEST-R02-P1 as presented: all 11 English states and 6 target function contracts TK-N01…TK-N06. Preserve SPEC limitations: schematic geometry and length-only fixture calculation, no production solver; native move/remove/rotation outcomes, general numeric ranges/errors, repeats>1 and multi-profile behavior remain OPEN. General replacement outside checked scope is PROPOSED. No OEM algorithm validation, Qt/CAM implementation, hardware acceptance, B01 R02 function approval, or B05/B06 destination approval.'
};
fs.writeFileSync('docs/approval-decisions/2026-11-10-tubekit-b04-nest-r02.json',JSON.stringify(decision,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify(freezeSnapshot(process.cwd(),'docs/drafts/tubekit/B04/review/NEST-R02-P1/REVIEW_SNAPSHOT.json',decision,true)));
const result=verifyProject(process.cwd());
assert.equal(result.status,'PASS',JSON.stringify(result));
assert.equal(result.checked.length,6);
console.log(JSON.stringify(result));
