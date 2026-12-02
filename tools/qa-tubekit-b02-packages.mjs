import fs from 'node:fs';
import assert from 'node:assert/strict';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
const root=process.cwd(),base='docs/drafts/tubekit/B02/review',imp=base+'/IMPORT-R01-P1',pr=base+'/PROFILES-R01-P1';
const out='debug_output/tubekit-b02-package-qa-'+new Date().toISOString().replace(/[-:.]/g,''),results=[];
const c=(type,selector,extra={})=>({type,selector,...extra}),text=(s,text)=>c('assertText',s,{text}),fill=(s,value)=>c('fill',s,{value}),click=s=>c('click',s),wait=s=>c('waitFor',s),hidden=s=>c('assertHidden',s);
const jobs=[
 {name:'entry',url:'OPEN-REVIEW.html',full:true,actions:[text('h1','Craft'),text('#b02','đã duyệt'),text('#b03','NOT_REVIEWED'),text('main','UI cơ bản đã duyệt')]},
 {name:'import-viewer',url:imp+'/REVIEW.html',full:true,actions:[text('#source-label','Open, no selection'),fill('#select-state','import-preview'),text('#source-label','Circle D50'),click('#function-list [data-function-id="TK-I03"]'),text('#function-detail','section steel'),click('[data-tab="data"]'),text('#data-panel','staged_profile'),click('[data-tab="navigation"]'),text('#navigation-panel','Craft'),click('[data-tab="open"]'),text('#open-panel','eedf'),click('#show-live'),wait('#draft-frame'),hidden('#draft-stage'),click('#show-image'),hidden('#live-stage'),click('[data-tab="functions"]')]},
 {name:'profiles-viewer',url:pr+'/REVIEW.html',full:true,actions:[text('#source-label','five-profile'),fill('#select-profile','square'),fill('#select-state','square-ends'),text('#source-label','square ends'),click('#function-list [data-function-id="TK-P23"]'),text('#function-detail','X/Z'),fill('#select-profile','stadium'),fill('#select-state','stadium-section'),text('#source-label','stadium section'),click('#show-live'),wait('#draft-frame'),click('#show-image'),hidden('#live-stage')]}
];
const checks=JSON.parse(fs.readFileSync(imp+'/CHECKS.json','utf8'));
for(const [name,state,actions]of [['profile-flow','loaded',checks.profileFlow],['import-flow','import-empty',checks.importFlow],['stadium-flow','stadium-section',checks.stadiumFlow],['ellipse-flow','ellipse-section',checks.ellipseFlow]])jobs.push({name,url:(name==='import-flow'?imp:pr)+'/prototype.html?state='+state,actions});
for(const job of jobs){const r=await capture({project:root,...job,width:1366,height:768,out:out+'/'+job.name+'.png'});const item={name:job.name,status:r.status,checks:r.checks.length,failed:r.checks.filter(x=>x.status!=='PASS'),errors:r.errors,image:out+'/'+job.name+'.png',metrics:r.metrics};results.push(item);console.log(JSON.stringify(item));assert.equal(r.status,'PASS');}
fs.mkdirSync(out,{recursive:true});fs.writeFileSync(out+'/SUMMARY.json',JSON.stringify({status:'PASS',results,steps:results.reduce((n,r)=>n+r.checks,0)},null,2));
fs.writeFileSync('docs/drafts/tubekit/B02/R01/FINAL-QA-REPORT.json',JSON.stringify({status:'PASS',report:out+'/SUMMARY.json',results,steps:results.reduce((n,r)=>n+r.checks,0)},null,2));
