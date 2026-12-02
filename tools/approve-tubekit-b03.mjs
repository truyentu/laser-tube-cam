import fs from 'node:fs';import assert from 'node:assert/strict';
import {freezeSnapshot,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const decision={actor:'user',date:'2026-11-09',quote:'đồng ý duyệt, tiếp theo là **B04 Nest → B05 Sort/Simulation → B06 Files/Export**.',screen_id:'TK-CRAFT-003',baseline_id:'TK-CRAFT-003-B03-R01-P1',layout:true,function_map:true,scope:'B03 CRAFT-R01-P1 as presented: all18 English visual states and10 target function contracts TK-C01…TK-C10. Preserve SPEC source gaps, proposed ranges/errors/staging, fixed illustrative geometry and page-local metadata. No source/OEM validation, CAM solver/implementation, hardware acceptance, R02 function or B04/B05/B06 destination approval.'};
fs.writeFileSync('docs/approval-decisions/2026-11-09-tubekit-b03-craft.json',JSON.stringify(decision,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify(freezeSnapshot(process.cwd(),'docs/drafts/tubekit/B03/review/CRAFT-R01-P1/REVIEW_SNAPSHOT.json',decision,true)));
const result=verifyProject(process.cwd());assert.equal(result.status,'PASS',JSON.stringify(result));console.log(JSON.stringify(result));
