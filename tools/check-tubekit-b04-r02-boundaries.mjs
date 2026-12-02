import fs from 'node:fs';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';

const base=process.argv[2]||'docs/drafts/tubekit/B04/review/NEST-R01-P1';
const out='debug_output/tubekit-b04-r02-boundaries-'+new Date().toISOString().replace(/[-:.]/g,'');
const C=selector=>({type:'click',selector}), F=(selector,value)=>({type:'fill',selector,value}), T=(selector,text)=>({type:'assertText',selector,text});
const firstCircle=[C('#part-check-0'),C('#tool-nest'),F('#scope','checked'),C('#dialog-confirm')];
const jobs=[
 {name:'native-span-and-locked-rebuild',actions:[...firstCircle,C('#lock-0'),F('#demand-0','3'),C('#tool-nest'),F('#scope','checked'),C('#dialog-confirm'),T('#results tr:nth-child(1) td:nth-child(3)','1'),T('#results tr:nth-child(2) td:nth-child(3)','2'),T('#results tr:nth-child(2) td:nth-child(5)','5798'),T('#results tr:nth-child(2) td:nth-child(6)','3.367%')]},
 {name:'manual-and-outside-scope-warning',actions:[...firstCircle,C('#new-stock'),F('#stock-profile','0'),C('#dialog-confirm'),C('#tool-nest'),F('#scope','checked'),T('#dialog-content','manual stock and results outside the checked scope')]}
];
const results=[];
for(const job of jobs){
 const r=await capture({project:process.cwd(),url:base+'/prototype.html?state=loaded',width:1366,height:768,actions:job.actions,out:out+'/'+job.name+'.png'});
 const row={name:job.name,status:r.status,steps:r.checks.length,failed:r.checks.filter(c=>c.status!=='PASS'),errors:r.errors,image:out+'/'+job.name+'.png'};
 results.push(row);console.log(JSON.stringify(row));
}
const report={candidate:base,status:results.every(r=>r.status==='PASS')?'PASS':'FAIL',steps:results.reduce((n,r)=>n+r.steps,0),results};
fs.writeFileSync(out+'/SUMMARY.json',JSON.stringify(report,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify({status:report.status,report:out+'/SUMMARY.json'}));
if(report.status!=='PASS')process.exitCode=1;
