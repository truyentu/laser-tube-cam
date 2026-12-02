// Capture the new mutable R02, then build a plan for immutable preparation.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';

const root=process.cwd(),d='docs/drafts/qt-craft-viewport/R02';
const data=JSON.parse(fs.readFileSync(d+'/REVIEW-DATA.json','utf8'));
const reports=[];
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
for(const v of data.variants){
  const actions=[{type:'waitFor',selector:'html[data-ready=true]'}];
  if(v.profile==='F02-B')actions.push({type:'assertText',selector:'#selection-summary',text:'2 source contours'});
  if(v.state==='layers')actions.push({type:'assertText',selector:'#selection-summary',text:'1 selected'});
  if(v.state==='transformed')actions.push({type:'assertText',selector:'#selection-summary',text:'2 source contours'},{type:'assertText',selector:'#parts-list',text:'g4-line-arc-circle'});
  if(v.state==='error')actions.push({type:'waitFor',selector:'#cv-error-dialog'},{type:'assertText',selector:'#cv-error-dialog [role=alert]',text:'Joint count must be a positive integer'},{type:'assertValue',selector:'#cv-joint-count',value:'1.5'});
  const prior=d+'/'+v.draft.image+'.json';
  const result=process.argv.includes('--resume')&&fs.existsSync(prior)?JSON.parse(fs.readFileSync(prior,'utf8')):await capture({project:root,url:d+'/'+v.draft.html,out:d+'/'+v.draft.image,width:1366,height:768,actions});
  reports.push({state:v.state,...result});console.log(v.state+': '+result.status);
  if(result.status!=='PASS')throw Error('Capture failed: '+v.state);
}
const qaSuffix=process.argv.includes('--final')?'-final':'';
const behavior=await capture({project:root,url:d+'/workflow-demo.html',out:d+'/workflow-checks'+qaSuffix+'.png',width:1450,height:1100,actions:[{type:'waitFor',selector:'#run-checks'},{type:'click',selector:'#run-checks'},{type:'waitFor',selector:'#checks[data-complete]'},{type:'assertText',selector:'#checks',text:'ALL 10 PASS'}]});
reports.push({state:'workflow-checks',...behavior});
if(behavior.status!=='PASS')throw Error('Workflow simulation failed');
const cancelled=await capture({project:root,url:d+'/prototype.html?state=error',out:d+'/error-cancel-check'+qaSuffix+'.png',width:1366,height:768,actions:[{type:'waitFor',selector:'#cv-error-cancel'},{type:'click',selector:'#cv-error-cancel'},{type:'assertText',selector:'#message',text:'Committed CAM geometry'},{type:'assertText',selector:'#selection-summary',text:'2 source contours'}]});
reports.push({state:'error-cancel',...cancelled});
if(cancelled.status!=='PASS')throw Error('Error Cancel simulation failed');
fs.writeFileSync(d+'/CAPTURE-REPORT.json',JSON.stringify(reports,null,2)+'\n');
const artifacts=[];
function addTree(base){for(const e of fs.readdirSync(d+'/'+base,{withFileTypes:true})){const p=base+'/'+e.name;if(e.isDirectory())addTree(p);else artifacts.push({source:d+'/'+p,path:p});}}
for(const f of ['prototype.html','prototype.css','flow.css','layers.css','ribbon.js','viewport.css','viewport.js','workflow-demo.html','SPEC.md','UI-DELTA.md','FIXTURES.json','INHERITANCE.json','workflow-checks'+qaSuffix+'.png','error-cancel-check'+qaSuffix+'.png','CAPTURE-REPORT.json'])artifacts.push({source:d+'/'+f,path:f});
addTree('source');addTree(process.argv.includes('--final')?'final-screens':'screens');
const sources=['approved/QT-CRAFT-VIEWPORT-011/CV-R01-P1/BASELINE.json','approved/TK-CRAFT-003/B03-R01-P1/BASELINE.json','approved/TK-MAIN-001/B07-R01-P1/BASELINE.json','approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json','raytools/TubeKit.pdf'].map((p,i)=>({id:'source-'+i,path:p,sha256:sha('docs/'+p)}));
fs.writeFileSync(d+'/PREPARE.json',JSON.stringify({screen_id:'QT-CRAFT-VIEWPORT-011',baseline_id:'CV-R02-P1',name:'Craft / Layer Viewport V1 · supported fixtures R02',review_data:d+'/REVIEW-DATA.json',sources,artifacts},null,2)+'\n');
console.log(JSON.stringify({captures:reports.length,checks:reports.reduce((n,r)=>n+r.checks.length,0),states:data.variants.length,functions:data.functions.length,prepared:false}));
