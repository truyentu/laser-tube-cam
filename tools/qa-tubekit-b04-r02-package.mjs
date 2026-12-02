import fs from 'node:fs';
import assert from 'node:assert/strict';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
const base='docs/drafts/tubekit/B04/review/NEST-R02-P1',out='debug_output/tubekit-b04-r02-package-qa-'+new Date().toISOString().replace(/[-:.]/g,'');
const C=selector=>({type:'click',selector}),F=(selector,value)=>({type:'fill',selector,value}),T=(selector,text)=>({type:'assertText',selector,text}),H=selector=>({type:'assertHidden',selector}),W=selector=>({type:'waitFor',selector});
const jobs=[
 {name:'entry',url:'OPEN-REVIEW.html',full:true,actions:[T('#pending-notice','28 states'),T('#b04','R02-P1'),T('#b04','11 states'),T('#b05','7 states'),T('#b06','10 states'),T('#b03','APPROVED')]},
 {name:'viewer',url:base+'/REVIEW.html',full:true,actions:[T('#footer','NOT_REVIEWED'),F('#select-page','Results'),F('#select-profile','Circle D100 · source-derived fixture'),F('#select-state','lock-rebuild'),T('#source-label','locked1 + rebuilt2'),C('#function-list [data-function-id="TK-N06"]'),T('#function-detail','Show current stock'),C('[data-tab="data"]'),T('#data-panel','used_span'),C('[data-tab="navigation"]'),T('#navigation-panel','B04'),C('[data-tab="open"]'),T('#open-panel','OPEN'),C('#show-live'),W('#draft-frame'),H('#draft-stage'),C('#show-image'),H('#live-stage'),F('#select-page','Manual stock'),F('#select-profile','3-part fixture · schematic adaptation'),F('#select-state','placement-menu'),T('#source-label','native placement menu')]},
 {name:'review-toolbar',url:base+'/prototype.html?state=loaded',actions:[C('#review-states'),T('#menu-content button:nth-child(11)','placement-menu'),T('#menu-content','lock-rebuild')]}
];
const checks=JSON.parse(fs.readFileSync('docs/drafts/tubekit/B04-B06/R01/CHECKS.json','utf8'));
for(const name of ['nest','manual','stale-manual-placement']){const[state,actions]=checks[name];jobs.push({name,url:base+'/prototype.html?state='+state,actions});}
const first=[C('#part-check-0'),C('#tool-nest'),F('#scope','checked'),C('#dialog-confirm')];
jobs.push({name:'locked-span',url:base+'/prototype.html?state=loaded',actions:[...first,C('#lock-0'),F('#demand-0','3'),C('#tool-nest'),F('#scope','checked'),C('#dialog-confirm'),T('#results tr:nth-child(2) td:nth-child(5)','5798'),T('#results tr:nth-child(2) td:nth-child(6)','3.367%')]});
jobs.push({name:'replace-warning',url:base+'/prototype.html?state=loaded',actions:[...first,C('#new-stock'),F('#stock-profile','0'),C('#dialog-confirm'),C('#tool-nest'),F('#scope','checked'),T('#dialog-content','manual stock and results outside the checked scope')]});
const results=[];
for(const job of jobs){const r=await capture({project:process.cwd(),width:1366,height:768,...job,out:out+'/'+job.name+'.png'});const row={name:job.name,status:r.status,checks:r.checks.length,errors:r.errors,metrics:r.metrics,image:out+'/'+job.name+'.png'};results.push(row);console.log(JSON.stringify(row));assert.equal(r.status,'PASS');if(!job.full){assert.equal(r.metrics.scrollWidth,1366);assert.equal(r.metrics.scrollHeight,768);}}
const report={status:'PASS',steps:results.reduce((n,r)=>n+r.checks,0),results,report:out+'/SUMMARY.json'};
fs.writeFileSync(out+'/SUMMARY.json',JSON.stringify(report,null,2)+'\n',{flag:'wx'});fs.writeFileSync('docs/drafts/tubekit/B04/R02/FINAL-PACKAGE-QA.json',JSON.stringify(report,null,2)+'\n');
console.log(JSON.stringify({status:report.status,steps:report.steps,scenarios:results.length,report:report.report}));
