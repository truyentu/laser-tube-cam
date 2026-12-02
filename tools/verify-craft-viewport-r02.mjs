// Read-only integrity check + final prepared-viewer exercise; no approval.
import fs from 'node:fs';
import crypto from 'node:crypto';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
const d='docs/drafts/qt-craft-viewport/R02/review/CV-R02-P1';
const manifest=JSON.parse(fs.readFileSync(d+'/REVIEW_SNAPSHOT.json','utf8'));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
for(const a of manifest.artifacts){if(sha(d+'/'+a.path)!==a.sha256.toUpperCase())throw Error('Snapshot drift: '+a.path);}
const result=await capture({project:process.cwd(),url:d+'/REVIEW.html',out:'debug_output/craft-viewport-r02-prepared-viewer-a02.png',width:1500,height:1100,actions:[
 {type:'waitFor',selector:'#select-profile'},
 {type:'fill',selector:'#select-profile',value:'F02-B'},
 {type:'fill',selector:'#select-state',value:'error'},
 {type:'assertText',selector:'#source-label',text:'APPROVED CV-R01-P1 target'},
 {type:'assertText',selector:'#title',text:'CV-R02-P1'},
 {type:'click',selector:'#show-live'},
 {type:'waitFor',selector:'#draft-frame'},
 {type:'click',selector:'#show-image'},
]});
if(result.status!=='PASS')throw Error('Prepared viewer failed');
console.log(JSON.stringify({status:'PASS',artifacts:manifest.artifacts.length,checks:result.checks.length,snapshotSha256:sha(d+'/REVIEW_SNAPSHOT.json')}));
