import fs from 'node:fs';import assert from 'node:assert/strict';
import {freezeSnapshot,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const decision={
 actor:'user',date:'2026-11-10',quote:'ok,approved,chuyển sang next task là gì',
 screen_id:'TK-FILES-006',baseline_id:'TK-FILES-006-B06-R02-P1',layout:true,function_map:true,
 scope:'B06 FILES-R02-P1 as presented: all16 English states and5 target function contracts TK-E01…TK-E05. Preserve SPEC limitations and declared adaptations: proposed New/Open/Save dirty Save/Discard/Cancel, tab-only .review.json deep-copy snapshot, independent current/checked selection, explicit filename/unchecked/empty/stale validation and read-only .ltcp review summary. Native current/all EPF file paths/hashes/logs observed; proprietary payload/membership/round-trip and EEDF generation/reimport remain OPEN. Native project dirty workflow not established. No LTCP serializer/parser/disk output, Qt/CAM implementation, CAD/Craft geometry, solver/hardware acceptance or B01 function approval.'
};
const before=verifyProject(process.cwd());assert.equal(before.status,'PASS');assert.equal(before.checked.length,7);
fs.writeFileSync('docs/approval-decisions/2026-11-10-tubekit-b06-files-r02.json',JSON.stringify(decision,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify(freezeSnapshot(process.cwd(),'docs/drafts/tubekit/B06/review/FILES-R02-P1/REVIEW_SNAPSHOT.json',decision,true)));
const result=verifyProject(process.cwd());assert.equal(result.status,'PASS');assert.equal(result.checked.length,8);console.log(JSON.stringify(result));
