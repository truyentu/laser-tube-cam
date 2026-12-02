import fs from 'node:fs';
import assert from 'node:assert/strict';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';

// Read-only against the selected candidate. Captures/reports go to a fresh debug directory.
const base=process.argv[2] || 'docs/drafts/tubekit/B04/review/NEST-R01-P1';
const checks=JSON.parse(fs.readFileSync('docs/drafts/tubekit/B04-B06/R01/CHECKS.json','utf8'));
const data=JSON.parse(fs.readFileSync(base+'/REVIEW_DATA.json','utf8'));
assert.equal(data.screen_id,'TK-NEST-004');
const out='debug_output/tubekit-b04-focused-qa-'+new Date().toISOString().replace(/[-:.]/g,'');
const jobs=data.variants.map(v=>({name:'state-'+v.state,url:base+'/'+v.draft.html,actions:[]}));
for(const name of ['nest','manual','stale-manual-placement']){
  const [state,actions]=checks[name];
  jobs.push({name:'flow-'+name,url:base+'/prototype.html?state='+state,actions});
}
const results=[];
for(const job of jobs){
  const result=await capture({project:process.cwd(),width:1366,height:768,...job,out:out+'/'+job.name+'.png'});
  const row={name:job.name,status:result.status,checks:result.checks.length,errors:result.errors,
    metrics:result.metrics,image:out+'/'+job.name+'.png'};
  results.push(row);
  console.log(JSON.stringify(row));
  assert.equal(result.status,'PASS');
  assert.equal(result.metrics.scrollWidth,1366);
  assert.equal(result.metrics.scrollHeight,768);
}
const report={candidate:base,status:'PASS',steps:results.reduce((n,r)=>n+r.checks,0),results,
  visual_inspection:'NOT_RECORDED: PNGs must be opened separately',source_app_verification:false};
fs.writeFileSync(out+'/SUMMARY.json',JSON.stringify(report,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify({status:report.status,steps:report.steps,captures:results.length,report:out+'/SUMMARY.json'}));
