import fs from 'node:fs';import assert from 'node:assert/strict';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
const out='debug_output/tubekit-b06-approved-qa-'+new Date().toISOString().replace(/[-:.]/g,'');
const T=(selector,text)=>({type:'assertText',selector,text}),W=selector=>({type:'waitFor',selector});
const jobs=[
 {name:'entry',url:'OPEN-REVIEW.html',actions:[T('#pending-notice','B04, B05 và B06 R02 APPROVED'),T('#b06','APPROVED'),W('#b06-review[href="docs/approved-view/TK-FILES-006.html"]'),W('#b07-plan[href="docs/plan-tubekit-b07-workflow-handoff.md"]')]},
 {name:'approved-viewer',url:'docs/approved-view/TK-FILES-006.html',actions:[T('#kind','TK-FILES-006-B06-R02-P1'),T('#scope','UI: APPROVED'),T('#scope','Functions: APPROVED'),T('#function-detail','APPROVED')]},
 {name:'index',url:'docs/drafts/INDEX.html',actions:[W('a[href="../approved-view/TK-FILES-006.html"]'),T('body','TK-FILES-006-B06-R02-P1'),T('body','Functions NOT_REVIEWED')]}
];
const results=[];for(const j of jobs){const r=await capture({project:process.cwd(),width:1366,height:768,full:true,...j,out:out+'/'+j.name+'.png'});assert.equal(r.status,'PASS');results.push({name:j.name,status:r.status,checks:r.checks.length,errors:r.errors,image:out+'/'+j.name+'.png'});}
const report={status:'PASS',steps:results.reduce((n,r)=>n+r.checks,0),results,visual_inspection:'NOT_RECORDED'};fs.writeFileSync(out+'/SUMMARY.json',JSON.stringify(report,null,2)+'\n',{flag:'wx'});console.log(JSON.stringify({...report,report:out+'/SUMMARY.json'}));
